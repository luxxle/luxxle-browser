#ifndef BRAVE_COMPONENTS_LUXXLE_DIAGNOSTICS_UPLOAD_GATE_H_
#define BRAVE_COMPONENTS_LUXXLE_DIAGNOSTICS_UPLOAD_GATE_H_

#include <cstdint>
#include <vector>
#include "base/files/file_path.h"
#include "base/time/time.h"
#include "third_party/crashpad/crashpad/client/crash_report_database.h"
#include "third_party/crashpad/crashpad/client/settings.h"
#include "third_party/crashpad/crashpad/util/misc/metrics.h"

namespace luxxle_diagnostics {
inline bool ApplyUploadConsent(const base::FilePath& path, int64_t since) {
  if (path.empty()) return false;
  auto db = crashpad::CrashReportDatabase::Initialize(path);
  if (!db || !db->GetSettings()->SetUploadsEnabled(false)) return false;
  if (since == 0) return true;
  if (since < 0 || since > base::Time::Now().ToTimeT()) return false;
  std::vector<crashpad::CrashReportDatabase::Report> reports;
  if (db->GetPendingReports(&reports) != crashpad::CrashReportDatabase::kNoError)
    return false;
  // Crashpad timestamps have second precision; exclude the consent second too.
  for (const auto& report : reports) {
    if (report.creation_time <= since &&
        db->SkipReportUpload(report.uuid,
                             crashpad::Metrics::CrashSkippedReason::kUploadsDisabled) !=
            crashpad::CrashReportDatabase::kNoError) {
      return false;
    }
  }
  return db->GetSettings()->SetUploadsEnabled(true);
}
}  // namespace luxxle_diagnostics
#endif
