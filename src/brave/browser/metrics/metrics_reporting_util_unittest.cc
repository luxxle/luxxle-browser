/* Copyright (c) 2021 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include <memory>

#include "brave/browser/metrics/buildflags/buildflags.h"
#include "brave/browser/metrics/metrics_reporting_util.h"
#include "build/build_config.h"
#include "chrome/test/base/testing_browser_process.h"
#include "components/metrics/metrics_pref_names.h"
#include "components/prefs/pref_service.h"
#include "testing/gtest/include/gtest/gtest.h"

TEST(MetricsUtilTest, CrashReportPermissionAskDialogTest) {
#if BUILDFLAG(ENABLE_CRASH_DIALOG) && !BUILDFLAG(IS_WIN)
  g_browser_process->local_state()->SetBoolean(
      metrics::prefs::kMetricsReportingEnabled, false);
  EXPECT_TRUE(ShouldShowCrashReportPermissionAskDialog());

  g_browser_process->local_state()->SetBoolean(
      metrics::prefs::kMetricsReportingEnabled, true);
  EXPECT_FALSE(ShouldShowCrashReportPermissionAskDialog());
#else
  EXPECT_FALSE(ShouldShowCrashReportPermissionAskDialog());
#endif
}

#if BUILDFLAG(IS_WIN)
TEST(MetricsUtilTest, UncommissionedDiagnosticsNeverPrompts) {
  auto* prefs = g_browser_process->local_state();
  const bool previous = prefs->GetBoolean(metrics::prefs::kMetricsReportingEnabled);
  for (bool enabled : {false, true}) {
    prefs->SetBoolean(metrics::prefs::kMetricsReportingEnabled, enabled);
    EXPECT_FALSE(ShouldShowCrashReportPermissionAskDialog());
  }
  prefs->SetBoolean(metrics::prefs::kMetricsReportingEnabled, previous);
}
#endif
