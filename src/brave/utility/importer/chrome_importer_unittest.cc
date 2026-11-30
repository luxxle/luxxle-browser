/* Copyright (c) 2019 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "brave/utility/importer/chrome_importer.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/files/scoped_temp_dir.h"
#include "base/json/json_writer.h"
#include "base/path_service.h"
#include "base/strings/utf_string_conversions.h"
#include "base/test/bind.h"
#include "base/test/values_test_util.h"
#include "base/time/time.h"
#include "base/values.h"
#include "brave/components/constants/brave_paths.h"
#include "build/build_config.h"
#include "chrome/common/chrome_paths.h"
#include "chrome/common/importer/mock_importer_bridge.h"
#include "components/favicon_base/favicon_usage_data.h"
#include "components/user_data_importer/common/imported_bookmark_entry.h"
#include "components/user_data_importer/common/importer_data_types.h"
#include "components/user_data_importer/common/importer_url_row.h"
#include "testing/gtest/include/gtest/gtest.h"

using base::UTF16ToASCII;
using ::testing::_;

// In order to test the Chrome import functionality effectively, we store a
// simulated Chrome profile directory containing dummy data files with the
// same structure as ~/Library/Application Support/Google/Chrome in the Brave
// test data directory. This function returns the path to that directory.
base::FilePath GetTestChromeProfileDir(const std::string& profile) {
  base::FilePath test_dir;
  base::PathService::Get(brave::DIR_TEST_DATA, &test_dir);

  return test_dir.AppendASCII("import").AppendASCII("chrome").AppendASCII(
      profile);
}

class ChromeImporterTest : public ::testing::Test {
 protected:
  void SetUpChromeProfile() {
    // Creates a new profile in a new subdirectory in the temp directory.
    ASSERT_TRUE(temp_dir_.CreateUniqueTempDir());
    base::FilePath test_path =
        temp_dir_.GetPath().AppendASCII("ChromeImporterTest");
    base::DeletePathRecursively(test_path);
    base::CreateDirectory(test_path);
    profile_dir_ = test_path.AppendASCII("profile");

    base::FilePath data_dir = GetTestChromeProfileDir("default");
    ASSERT_TRUE(base::DirectoryExists(data_dir));
    ASSERT_TRUE(base::CopyDirectory(data_dir, profile_dir_, true));

    profile_.source_path = profile_dir_;
  }

  void SetUp() override {
    SetUpChromeProfile();
    importer_ = new ChromeImporter;
    bridge_ = new MockImporterBridge;
  }

  void WriteBookmarks(base::DictValue bookmarks) {
    const auto json = base::WriteJson(bookmarks);
    ASSERT_TRUE(json);
    ASSERT_TRUE(base::WriteFile(profile_dir_.AppendASCII("Bookmarks"), *json));
  }

  std::vector<user_data_importer::ImportedBookmarkEntry> ReadBookmarks() {
    const auto source = profile_dir_.AppendASCII("Bookmarks");
    const bool exists = base::PathExists(source);
    std::string before;
    if (exists) {
      EXPECT_TRUE(base::ReadFileToString(source, &before));
    }
    std::vector<user_data_importer::ImportedBookmarkEntry> bookmarks;
    EXPECT_CALL(*bridge_, NotifyStarted());
    EXPECT_CALL(*bridge_, NotifyItemStarted(user_data_importer::FAVORITES));
    EXPECT_CALL(*bridge_, AddBookmarks(_, _))
        .Times(::testing::AtMost(1))
        .WillOnce(::testing::SaveArg<0>(&bookmarks));
    EXPECT_CALL(*bridge_, SetFavicons(_)).Times(::testing::AtMost(1));
    EXPECT_CALL(*bridge_, NotifyItemEnded(user_data_importer::FAVORITES));
    EXPECT_CALL(*bridge_, NotifyEnded());
    importer_->StartImport(profile_, user_data_importer::FAVORITES,
                           bridge_.get());
    if (exists) {
      std::string after;
      EXPECT_TRUE(base::ReadFileToString(source, &after));
      EXPECT_TRUE(before == after);
    } else {
      EXPECT_FALSE(base::PathExists(source));
    }
    return bookmarks;
  }

  base::ScopedTempDir temp_dir_;
  base::FilePath profile_dir_;
  user_data_importer::SourceProfile profile_;
  scoped_refptr<ChromeImporter> importer_;
  scoped_refptr<MockImporterBridge> bridge_;
};

TEST_F(ChromeImporterTest, ImportHistory) {
  std::vector<user_data_importer::ImporterURLRow> history;

  EXPECT_CALL(*bridge_, NotifyStarted());
  EXPECT_CALL(*bridge_, NotifyItemStarted(user_data_importer::HISTORY));
  EXPECT_CALL(*bridge_, SetHistoryItems(_, _))
      .WillOnce(::testing::SaveArg<0>(&history));
  EXPECT_CALL(*bridge_, NotifyItemEnded(user_data_importer::HISTORY));
  EXPECT_CALL(*bridge_, NotifyEnded());

  importer_->StartImport(profile_, user_data_importer::HISTORY, bridge_.get());

  ASSERT_EQ(3u, history.size());
  // These URLs are fixture data, not product branding to rewrite.
  EXPECT_EQ("https://brave.com/", history[0].url.spec());
  EXPECT_EQ("https://github.com/brave", history[1].url.spec());
  EXPECT_EQ("https://www.nytimes.com/", history[2].url.spec());
}

TEST_F(ChromeImporterTest, ImportBookmarks) {
  std::vector<user_data_importer::ImportedBookmarkEntry> bookmarks;

  EXPECT_CALL(*bridge_, NotifyStarted());
  EXPECT_CALL(*bridge_, NotifyItemStarted(user_data_importer::FAVORITES));
  EXPECT_CALL(*bridge_, AddBookmarks(_, _))
      .WillOnce(::testing::SaveArg<0>(&bookmarks));
  EXPECT_CALL(*bridge_, NotifyItemEnded(user_data_importer::FAVORITES));
  EXPECT_CALL(*bridge_, NotifyEnded());

  importer_->StartImport(profile_, user_data_importer::FAVORITES,
                         bridge_.get());

  ASSERT_EQ(3u, bookmarks.size());

  EXPECT_EQ("https://www.nytimes.com/", bookmarks[0].url.spec());
  EXPECT_TRUE(bookmarks[0].in_toolbar);

  // Test importing an empty folder
  EXPECT_EQ("", bookmarks[1].url.spec());
  EXPECT_TRUE(bookmarks[1].in_toolbar);
  EXPECT_TRUE(bookmarks[1].is_folder);
  EXPECT_EQ(u"Empty", bookmarks[1].title);

  EXPECT_EQ("https://luxxle.com/", bookmarks[2].url.spec());
  EXPECT_FALSE(bookmarks[2].in_toolbar);
}

TEST_F(ChromeImporterTest, ImportFavicons) {
  favicon_base::FaviconUsageDataList favicons;

  EXPECT_CALL(*bridge_, NotifyStarted());
  EXPECT_CALL(*bridge_, NotifyItemStarted(user_data_importer::FAVORITES));
  EXPECT_CALL(*bridge_, SetFavicons(_))
      .WillOnce(::testing::SaveArg<0>(&favicons));
  EXPECT_CALL(*bridge_, NotifyItemEnded(user_data_importer::FAVORITES));
  EXPECT_CALL(*bridge_, NotifyEnded());

  importer_->StartImport(profile_, user_data_importer::FAVORITES,
                         bridge_.get());

  ASSERT_EQ(4u, favicons.size());
  EXPECT_EQ("https://www.google.com/favicon.ico",
            favicons[0].favicon_url.spec());
  EXPECT_EQ("https://brave.com/images/cropped-brave_appicon_release-32x32.png",
            favicons[1].favicon_url.spec());
  EXPECT_EQ("https://assets-cdn.github.com/favicon.ico",
            favicons[2].favicon_url.spec());
  EXPECT_EQ("https://static.nytimes.com/favicon.ico",
            favicons[3].favicon_url.spec());
}

TEST_F(ChromeImporterTest, ImportPreservesSourceFiles) {
  std::map<base::FilePath, std::string> source_contents;
  for (const auto* name : {"Bookmarks", "History", "Favicons"}) {
    const auto path = profile_dir_.AppendASCII(name);
    ASSERT_TRUE(base::ReadFileToString(path, &source_contents[path]));
  }

  EXPECT_CALL(*bridge_, NotifyStarted());
  EXPECT_CALL(*bridge_, NotifyItemStarted(user_data_importer::HISTORY));
  EXPECT_CALL(*bridge_, SetHistoryItems(_, _));
  EXPECT_CALL(*bridge_, NotifyItemEnded(user_data_importer::HISTORY));
  EXPECT_CALL(*bridge_, NotifyItemStarted(user_data_importer::FAVORITES));
  EXPECT_CALL(*bridge_, AddBookmarks(_, _));
  EXPECT_CALL(*bridge_, SetFavicons(_));
  EXPECT_CALL(*bridge_, NotifyItemEnded(user_data_importer::FAVORITES));
  EXPECT_CALL(*bridge_, NotifyEnded());

  importer_->StartImport(
      profile_, user_data_importer::HISTORY | user_data_importer::FAVORITES,
      bridge_.get());

  for (const auto& [path, before] : source_contents) {
    std::string after;
    ASSERT_TRUE(base::ReadFileToString(path, &after));
    EXPECT_TRUE(before == after) << path.BaseName().AsUTF8Unsafe();
  }
}

TEST_F(ChromeImporterTest, CancellationBetweenItemsReportsFailure) {
  EXPECT_CALL(*bridge_, NotifyStarted());
  EXPECT_CALL(*bridge_, NotifyItemStarted(user_data_importer::HISTORY));
  EXPECT_CALL(*bridge_, SetHistoryItems(_, _));
  EXPECT_CALL(*bridge_, NotifyItemEnded(user_data_importer::HISTORY))
      .WillOnce([&] { importer_->Cancel(); });
  EXPECT_CALL(*bridge_, NotifyItemStarted(user_data_importer::FAVORITES));
  EXPECT_CALL(*bridge_, AddBookmarks(_, _)).Times(0);
  EXPECT_CALL(*bridge_, NotifyItemEnded(user_data_importer::FAVORITES));
  EXPECT_CALL(*bridge_, NotifyEnded()).Times(0);
  int completions = 0;
  importer_->StartImportWithResult(
      profile_, user_data_importer::HISTORY | user_data_importer::FAVORITES,
      bridge_.get(), base::BindLambdaForTesting([&](bool succeeded) {
        EXPECT_FALSE(succeeded);
        ++completions;
      }));
  EXPECT_EQ(completions, 1);
}

TEST_F(ChromeImporterTest, FinalAcknowledgmentCleanupDoesNotEraseSuccess) {
  EXPECT_CALL(*bridge_, NotifyStarted());
  EXPECT_CALL(*bridge_, NotifyItemStarted(user_data_importer::HISTORY));
  EXPECT_CALL(*bridge_, SetHistoryItems(_, _));
  EXPECT_CALL(*bridge_, NotifyItemEnded(user_data_importer::HISTORY))
      .WillOnce([&] { importer_->Cancel(); });
  EXPECT_CALL(*bridge_, NotifyEnded()).Times(0);
  int completions = 0;
  importer_->StartImportWithResult(
      profile_, user_data_importer::HISTORY, bridge_.get(),
      base::BindLambdaForTesting([&](bool succeeded) {
        EXPECT_TRUE(succeeded);
        ++completions;
      }));
  EXPECT_EQ(completions, 1);
}

TEST_F(ChromeImporterTest, MissingBookmarkDatesDoNotLoseEntries) {
  WriteBookmarks(base::test::ParseJsonDict(R"({"roots":{"bookmark_bar":{
    "name":"Bookmarks Bar","children":[
      {"type":"url","name":"Keep this title","url":"https://example.com/"},
      {"type":"folder","name":"Empty folder","children":[]}
    ]}}})"));
  const auto before = base::Time::Now();
  const auto bookmarks = ReadBookmarks();
  ASSERT_EQ(bookmarks.size(), 2u);
  EXPECT_EQ(bookmarks[0].url, GURL("https://example.com/"));
  EXPECT_EQ(bookmarks[0].title, u"Keep this title");
  EXPECT_TRUE(bookmarks[1].is_folder);
  for (const auto& bookmark : bookmarks) {
    EXPECT_GE(bookmark.creation_time, before);
    EXPECT_LE(bookmark.creation_time, base::Time::Now());
  }
}

TEST_F(ChromeImporterTest, MissingBookmarksFileDoesNotCrash) {
  ASSERT_TRUE(base::DeleteFile(profile_dir_.AppendASCII("Bookmarks")));
  EXPECT_TRUE(ReadBookmarks().empty());
}

TEST_F(ChromeImporterTest, InvalidBookmarksJsonDoesNotCrash) {
  ASSERT_TRUE(
      base::WriteFile(profile_dir_.AppendASCII("Bookmarks"), "{invalid"));
  EXPECT_TRUE(ReadBookmarks().empty());
}

class ChromeImporterMalformedDateTest
    : public ChromeImporterTest,
      public testing::WithParamInterface<const char*> {};

TEST_P(ChromeImporterMalformedDateTest, KeepsValidBookmarkAndEmptyFolder) {
  auto data = base::test::ParseJsonDict(R"({"roots":{"other":{
    "name":"Other Bookmarks","children":[
      {"type":"url","name":"Keep","url":"https://example.com/"},
      {"type":"folder","name":"Empty","children":[]}
    ]}}})");
  for (auto& child :
       *data.FindDict("roots")->FindDict("other")->FindList("children")) {
    child.GetDict().Set("date_added", GetParam());
  }
  WriteBookmarks(std::move(data));
  const auto before = base::Time::Now();
  const auto bookmarks = ReadBookmarks();
  ASSERT_EQ(bookmarks.size(), 2u);
  for (const auto& bookmark : bookmarks) {
    EXPECT_GE(bookmark.creation_time, before);
    EXPECT_LE(bookmark.creation_time, base::Time::Now());
  }
}

INSTANTIATE_TEST_SUITE_P(InvalidDate,
                         ChromeImporterMalformedDateTest,
                         testing::Values("",
                                         "not-a-date",
                                         "9223372036854775808",
                                         "12trailing",
                                         "-1"));

TEST_F(ChromeImporterTest, SkipsMissingAndInvalidBookmarkUrls) {
  WriteBookmarks(base::test::ParseJsonDict(R"({"roots":{"other":{
    "name":"Other Bookmarks","children":[
      {"type":"url","name":"Missing","date_added":"13165370632450724"},
      {"type":"url","name":"Wrong type","url":42,"date_added":"13165370632450724"},
      {"type":"url","name":"Invalid","url":"not a URL","date_added":"13165370632450724"},
      {"type":"url","name":"Keep","url":"https://example.com/keep","date_added":"13165370632450724"}
    ]}}})"));
  const auto bookmarks = ReadBookmarks();
  ASSERT_EQ(bookmarks.size(), 1u);
  EXPECT_EQ(bookmarks[0].url, GURL("https://example.com/keep"));
}

TEST_F(ChromeImporterTest, ImportsMobileBookmarksWithHierarchy) {
  WriteBookmarks(base::test::ParseJsonDict(R"({"roots":{"synced":{
    "name":"Mobile Bookmarks","children":[
      {"type":"folder","name":"Saved on phone","children":[
        {"type":"url","name":"Original Brave title","url":"https://brave.com/","date_added":"13165370632450725"}
      ]}
    ]}}})"));
  const auto bookmarks = ReadBookmarks();
  ASSERT_EQ(bookmarks.size(), 1u);
  EXPECT_FALSE(bookmarks[0].in_toolbar);
  EXPECT_EQ(bookmarks[0].path, (std::vector<std::u16string>{
                                   u"Mobile Bookmarks", u"Saved on phone"}));
  EXPECT_EQ(bookmarks[0].title, u"Original Brave title");
  EXPECT_EQ(bookmarks[0].url, GURL("https://brave.com/"));
  EXPECT_EQ(bookmarks[0].creation_time,
            base::Time::FromDeltaSinceWindowsEpoch(
                base::Microseconds(13165370632450725)));
}

TEST_F(ChromeImporterTest, IgnoresMalformedEntriesAndKeepsValidSiblings) {
  WriteBookmarks(base::test::ParseJsonDict(R"({"roots":{"bookmark_bar":{
    "name":"Bookmarks Bar","children":[null,17,[],
      {"type":"folder","name":"Broken","children":"not a list"},
      {"type":"unknown","name":"Unknown"},
      {"type":"url","name":"Keep","url":"https://example.com/keep","date_added":"13165370632450724"}
    ]}}})"));
  const auto bookmarks = ReadBookmarks();
  ASSERT_EQ(bookmarks.size(), 1u);
  EXPECT_EQ(bookmarks[0].url, GURL("https://example.com/keep"));
  EXPECT_TRUE(bookmarks[0].in_toolbar);
}
