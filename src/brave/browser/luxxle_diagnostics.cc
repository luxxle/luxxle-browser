#include "brave/browser/luxxle_diagnostics.h"

#include <optional>
#include <utility>
#include <vector>

#include "base/files/file_path.h"
#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/no_destructor.h"
#include "base/strings/string_number_conversions.h"
#include "base/task/sequenced_task_runner.h"
#include "base/task/thread_pool.h"
#include "base/time/time.h"
#include "brave/components/luxxle_diagnostics/upload_gate.h"
#include "components/crash/core/app/crashpad.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "third_party/crashpad/crashpad/client/crash_report_database.h"
#include "third_party/crashpad/crashpad/client/settings.h"
#include "third_party/crashpad/crashpad/util/misc/metrics.h"

namespace luxxle_diagnostics {
namespace {
constexpr char kConsentSince[] = "luxxle.diagnostics.consent_since_v1";

scoped_refptr<base::SequencedTaskRunner> Worker() {
  static base::NoDestructor<scoped_refptr<base::SequencedTaskRunner>> worker(
      base::ThreadPool::CreateSequencedTaskRunner(
          {base::MayBlock(), base::TaskPriority::USER_VISIBLE,
           base::TaskShutdownBehavior::BLOCK_SHUTDOWN}));
  return *worker;
}

bool Apply(const std::optional<base::FilePath>& path, int64_t since) {
  return path && ApplyUploadConsent(*path, since);
}

bool ReadEnabled(const std::optional<base::FilePath>& path) {
  if (!path || path->empty()) {
    return false;
  }
  auto db = crashpad::CrashReportDatabase::Initialize(*path);
  bool enabled = false;
  return db && db->GetSettings()->GetUploadsEnabled(&enabled) && enabled;
}
}  // namespace

void RegisterPrefs(PrefRegistrySimple* registry) {
  registry->RegisterStringPref(kConsentSince, "");
}

void RestoreConsent(PrefService* prefs) {
  int64_t since = 0;
  if (!base::StringToInt64(prefs->GetString(kConsentSince), &since)) {
    since = 0;
  }
  Worker()->PostTask(FROM_HERE,
                    base::BindOnce(base::IgnoreResult(&Apply),
                                   crash_reporter::GetCrashpadDatabasePath(), since));
}

void GetEnabled(base::OnceCallback<void(bool)> callback) {
  Worker()->PostTaskAndReplyWithResult(
      FROM_HERE, base::BindOnce(&ReadEnabled,
                               crash_reporter::GetCrashpadDatabasePath()),
      std::move(callback));
}

void SetEnabled(PrefService* prefs, bool enabled,
                base::OnceCallback<void(bool)> callback) {
  const int64_t since = enabled ? base::Time::Now().ToTimeT() : 0;
  // This is a new, unsynced permission. Legacy metrics consent is never read.
  prefs->SetString(kConsentSince, enabled ? base::NumberToString(since) : "");
  prefs->CommitPendingWrite();
  Worker()->PostTaskAndReplyWithResult(
      FROM_HERE, base::BindOnce(&Apply,
                               crash_reporter::GetCrashpadDatabasePath(), since),
      std::move(callback));
}
}  // namespace luxxle_diagnostics
