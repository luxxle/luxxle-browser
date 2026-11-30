#include "brave/components/luxxle_diagnostics/upload_gate.h"

#include <iostream>
#include "base/at_exit.h"
#include "base/check.h"
#include "base/files/scoped_temp_dir.h"

int main() {
  base::AtExitManager at_exit;
  base::ScopedTempDir dir;
  CHECK(dir.CreateUniqueTempDir());
  auto db = crashpad::CrashReportDatabase::Initialize(dir.GetPath());
  CHECK(db);
  CHECK(db->GetSettings()->SetUploadsEnabled(true));
  CHECK(luxxle_diagnostics::ApplyUploadConsent(dir.GetPath(), 0));
  bool enabled = true;
  CHECK(db->GetSettings()->GetUploadsEnabled(&enabled));
  CHECK(!enabled);

  std::unique_ptr<crashpad::CrashReportDatabase::NewReport> report;
  CHECK_EQ(db->PrepareNewCrashReport(&report), crashpad::CrashReportDatabase::kNoError);
  CHECK(report->Writer()->Write("MDMP", 4));
  crashpad::UUID id;
  CHECK_EQ(db->FinishedWritingCrashReport(std::move(report), &id), crashpad::CrashReportDatabase::kNoError);
  CHECK(luxxle_diagnostics::ApplyUploadConsent(dir.GetPath(), base::Time::Now().ToTimeT()));
  std::vector<crashpad::CrashReportDatabase::Report> pending;
  CHECK_EQ(db->GetPendingReports(&pending), crashpad::CrashReportDatabase::kNoError);
  CHECK(pending.empty());
  crashpad::CrashReportDatabase::Report old_report;
  CHECK_EQ(db->LookUpCrashReport(id, &old_report), crashpad::CrashReportDatabase::kNoError);
  CHECK(!old_report.uploaded);
  CHECK(db->GetSettings()->GetUploadsEnabled(&enabled));
  CHECK(enabled);

  CHECK_EQ(db->PrepareNewCrashReport(&report), crashpad::CrashReportDatabase::kNoError);
  CHECK(report->Writer()->Write("MDMP", 4));
  CHECK_EQ(db->FinishedWritingCrashReport(std::move(report), &id), crashpad::CrashReportDatabase::kNoError);
  CHECK(luxxle_diagnostics::ApplyUploadConsent(dir.GetPath(), 1));
  CHECK_EQ(db->GetPendingReports(&pending), crashpad::CrashReportDatabase::kNoError);
  CHECK_EQ(pending.size(), 1U);
  CHECK_EQ(pending[0].uuid, id);

  CHECK(luxxle_diagnostics::ApplyUploadConsent(dir.GetPath(), 0));
  CHECK(db->GetSettings()->GetUploadsEnabled(&enabled));
  CHECK(!enabled);
  CHECK(!luxxle_diagnostics::ApplyUploadConsent(dir.GetPath(), -1));
  CHECK(!luxxle_diagnostics::ApplyUploadConsent(dir.GetPath(), base::Time::Now().ToTimeT() + 3600));
  CHECK(db->GetSettings()->GetUploadsEnabled(&enabled));
  CHECK(!enabled);
  CHECK(!luxxle_diagnostics::ApplyUploadConsent(base::FilePath(), 1));
  std::cout << "PASS: default off, old queue excluded, explicit on/off, invalid consent fails closed\n";
  return 0;
}
