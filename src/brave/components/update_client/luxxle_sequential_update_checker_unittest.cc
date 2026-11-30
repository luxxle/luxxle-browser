// Copyright 2026 The Luxxle Authors. All rights reserved.
// This Source Code Form is subject to the Mozilla Public License, v. 2.0.

#include "base/test/task_environment.h"
#include "base/test/test_future.h"
#include "build/build_config.h"
#include "components/update_client/test_configurator.h"
#include "components/update_client/update_checker.h"
#include "testing/gtest/include/gtest/gtest.h"

#if BUILDFLAG(IS_WIN)
namespace update_client {

class LuxxleSequentialUpdateCheckerTest : public testing::Test {
 protected:
  auto FailLaterBatch(std::string app_id, std::string status) {
    auto config = base::MakeRefCounted<TestConfigurator>(nullptr);
    SequentialUpdateChecker checker(config);
    if (!app_id.empty()) {
      ProtocolParser::App app;
      app.app_id = app_id;
      app.status = status;
      checker.results_.apps.push_back(app);
    }
    base::test::TestFuture<std::optional<ProtocolParser::Results>,
                           ErrorCategory, int, int>
        future;
    checker.update_check_callback_ = future.GetCallback();
    checker.UpdateResultAvailable(std::nullopt, ErrorCategory::kUpdateCheck,
                                  403, 60);
    return future.Take();
  }
  base::test::TaskEnvironment task_environment_;
};

TEST_F(LuxxleSequentialUpdateCheckerTest, KeepsSuccessfulLuxxleResults) {
  for (const auto* status : {"ok", "noupdate"}) {
    const auto [results, category, error, retry] =
        FailLaterBatch("cbgkkdinkkcicmkiapflamclhiobkiga", status);
    ASSERT_TRUE(results);
    ASSERT_EQ(results->apps.size(), 1u);
    EXPECT_EQ(results->apps[0].status, status);
    EXPECT_EQ(category, ErrorCategory::kNone);
    EXPECT_EQ(error, 0);
    EXPECT_EQ(retry, 60);
  }
}

TEST_F(LuxxleSequentialUpdateCheckerTest,
       PreservesUpstreamOnlyFailureBehavior) {
  const auto [results, category, error, retry] =
      FailLaterBatch("gkboaolpopklhgplhaaiboijnklogmbc", "ok");
  EXPECT_FALSE(results);
  EXPECT_EQ(category, ErrorCategory::kUpdateCheck);
  EXPECT_EQ(error, 403);
  EXPECT_EQ(retry, 60);
}

TEST_F(LuxxleSequentialUpdateCheckerTest, KeepsOriginalSecurityResults) {
  for (const auto* id : {"hfnkpimlhhgieaddgfemjhofmfblmnib",
                         "khaoiebndkojlmppeemjhbpbandiljpe"}) {
    for (const auto* status : {"ok", "noupdate"}) {
      const auto [results, category, error, retry] = FailLaterBatch(id, status);
      ASSERT_TRUE(results);
      ASSERT_EQ(results->apps.size(), 1u);
      EXPECT_EQ(results->apps[0].app_id, id);
      EXPECT_EQ(category, ErrorCategory::kNone);
      EXPECT_EQ(error, 0);
      EXPECT_EQ(retry, 60);
    }
    const auto [results, category, error, retry] =
        FailLaterBatch(id, "error-unknownApplication");
    EXPECT_FALSE(results);
    EXPECT_EQ(category, ErrorCategory::kUpdateCheck);
    EXPECT_EQ(error, 403);
  }
}

TEST_F(LuxxleSequentialUpdateCheckerTest, NeverTurnsFailedLuxxleIntoSuccess) {
  const auto [results, category, error, retry] = FailLaterBatch(
      "cbgkkdinkkcicmkiapflamclhiobkiga", "error-unknownApplication");
  EXPECT_FALSE(results);
  EXPECT_EQ(category, ErrorCategory::kUpdateCheck);
  EXPECT_EQ(error, 403);
}

}  // namespace update_client
#endif
