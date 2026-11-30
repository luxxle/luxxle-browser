#include "components/crash/core/app/crashpad.h"

#include <windows.h>
#include "base/hash/sha1.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/utf_string_conversions.h"
#include "components/crash/core/app/crash_reporter_client.h"
#include "third_party/crashpad/crashpad/client/crash_report_database.h"
#include "third_party/crashpad/crashpad/client/settings.h"

#define PlatformCrashpadInitialization PlatformCrashpadInitialization_ChromiumImpl
#include <components/crash/core/app/crashpad_win.cc>
#undef PlatformCrashpadInitialization

namespace crash_reporter::internal {
namespace {
// Held until process exit. A short-lived second launch must not switch off
// reporting for the browser that already owns this crash database.
HANDLE g_luxxle_crash_owner = nullptr;
}

bool PlatformCrashpadInitialization(
    bool initial_client, bool browser_process, bool embedded_handler,
    const std::string& user_data_dir, const base::FilePath& exe_path,
    const std::vector<std::string>& initial_arguments,
    const std::vector<base::FilePath>& attachments,
    base::FilePath* database_path) {
  if (initial_client) {
    std::wstring path;
    if (!GetCrashReporterClient()->GetCrashDumpLocation(&path) || path.empty()) {
      return false;
    }
    const auto digest = base::SHA1HashString(base::WideToUTF8(path));
    const auto mutex_name = base::UTF8ToWide(
        "Local\\LuxxleCrashDatabase-" + base::HexEncode(digest));
    HANDLE owner = ::CreateMutexW(nullptr, TRUE, mutex_name.c_str());
    if (!owner) return false;
    if (::GetLastError() == ERROR_ALREADY_EXISTS) {
      ::CloseHandle(owner);
      return false;
    }
    g_luxxle_crash_owner = owner;
    auto db = crashpad::CrashReportDatabase::Initialize(base::FilePath(path));
    // Close the persisted gate before the handler can process any old queue.
    // The browser restores only fresh Luxxle consent after startup.
    if (!db || !db->GetSettings()->SetUploadsEnabled(false)) {
      return false;
    }
  }
  return PlatformCrashpadInitialization_ChromiumImpl(
      initial_client, browser_process, embedded_handler, user_data_dir, exe_path,
      initial_arguments, attachments, database_path);
}
}  // namespace crash_reporter::internal
