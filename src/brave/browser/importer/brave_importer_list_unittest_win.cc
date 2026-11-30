/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include <algorithm>
#include <vector>

#include "base/base_paths_win.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/test/scoped_path_override.h"
#include "base/test/task_environment.h"
#include "base/test/test_future.h"
#include "brave/common/importer/chrome_importer_utils.h"
#include "chrome/browser/importer/importer_list.h"
#include "components/user_data_importer/common/importer_data_types.h"
#include "components/user_data_importer/common/importer_type.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace {

class BraveImporterListTest : public testing::Test {
 protected:
  std::vector<user_data_importer::SourceProfile> FindProfiles(
      const ImporterList& list,
      user_data_importer::ImporterType type) {
    std::vector<user_data_importer::SourceProfile> result;
    for (size_t index = 0; index < list.count(); ++index) {
      const auto& profile = list.GetSourceProfileAt(index);
      if (profile.importer_type == type) {
        result.push_back(profile);
      }
    }
    return result;
  }

  // Keep discovery away from the developer's actual browser profiles.
  base::ScopedPathOverride local_app_data_{base::DIR_LOCAL_APP_DATA};
  base::ScopedPathOverride roaming_app_data_{base::DIR_ROAMING_APP_DATA};
  base::test::TaskEnvironment task_environment_;
};

TEST_F(BraveImporterListTest, EachBraveProfileIsDetectedExactlyOnce) {
  const auto user_data = GetBraveUserDataFolder();
  const auto personal = user_data.AppendASCII("Default");
  const auto work = user_data.AppendASCII("Profile 1");
  ASSERT_TRUE(base::CreateDirectory(personal));
  ASSERT_TRUE(base::CreateDirectory(work));
  ASSERT_TRUE(base::WriteFile(user_data.AppendASCII("Local State"), R"({
    "profile": {"info_cache": {
      "Default": {"name": "Personal"},
      "Profile 1": {"name": "Work"}
    }}
  })"));
  // Discovery checks presence; parsing bookmark contents belongs to import
  // tests.
  ASSERT_TRUE(base::WriteFile(personal.AppendASCII("Bookmarks"), "{}"));
  ASSERT_TRUE(base::WriteFile(work.AppendASCII("Bookmarks"), "{}"));

  ImporterList list;
  base::test::TestFuture<void> detected;
  list.DetectSourceProfiles("en-US", false, detected.GetCallback());
  ASSERT_TRUE(detected.Wait());
  const auto profiles = FindProfiles(list, user_data_importer::TYPE_BRAVE);
  ASSERT_EQ(2u, profiles.size());
  for (const auto& path : {personal, work}) {
    EXPECT_EQ(
        1, std::ranges::count(profiles, path,
                              &user_data_importer::SourceProfile::source_path));
  }
  for (const auto& profile : profiles) {
    EXPECT_EQ(user_data_importer::FAVORITES, profile.services_supported);
    EXPECT_EQ(
        profile.source_path == personal ? u"Brave Personal" : u"Brave Work",
        profile.importer_name);
  }
}

TEST_F(BraveImporterListTest, EmptyBraveProfileIsNotOffered) {
  const auto user_data = GetBraveUserDataFolder();
  ASSERT_TRUE(base::CreateDirectory(user_data.AppendASCII("Default")));
  ASSERT_TRUE(base::WriteFile(user_data.AppendASCII("Local State"), R"({
    "profile": {"info_cache": {"Default": {"name": "Empty"}}}
  })"));

  ImporterList list;
  base::test::TestFuture<void> detected;
  list.DetectSourceProfiles("en-US", false, detected.GetCallback());
  ASSERT_TRUE(detected.Wait());
  EXPECT_TRUE(FindProfiles(list, user_data_importer::TYPE_BRAVE).empty());
}

TEST_F(BraveImporterListTest, InteractiveDiscoveryOffersBookmarkFileOnce) {
  ImporterList list;
  base::test::TestFuture<void> detected;
  list.DetectSourceProfiles("en-US", true, detected.GetCallback());
  ASSERT_TRUE(detected.Wait());
  const auto profiles =
      FindProfiles(list, user_data_importer::TYPE_BOOKMARKS_FILE);
  ASSERT_EQ(1u, profiles.size());
  EXPECT_EQ(user_data_importer::FAVORITES, profiles.front().services_supported);
  EXPECT_TRUE(profiles.front().source_path.empty());
  EXPECT_TRUE(FindProfiles(list, user_data_importer::TYPE_BRAVE).empty());
}

}  // namespace
