/* Copyright (c) 2025 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "base/files/file_util.h"
#include "base/files/scoped_temp_dir.h"
#include "base/memory/scoped_refptr.h"
#include "base/path_service.h"
#include "base/run_loop.h"
#include "base/task/sequenced_task_runner.h"
#include "base/test/bind.h"
#include "base/test/test_future.h"
#include "base/threading/thread_restrictions.h"
#include "brave/browser/importer/brave_external_process_importer_host.h"
#include "brave/browser/importer/extensions_import_helpers.h"
#include "brave/common/importer/chrome_importer_utils.h"
#include "chrome/browser/bookmarks/bookmark_model_factory.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/importer/profile_writer.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/profiles/profile_manager.h"
#include "chrome/browser/profiles/profile_test_util.h"
#include "chrome/test/base/in_process_browser_test.h"
#include "components/bookmarks/browser/bookmark_model.h"
#include "components/bookmarks/browser/bookmark_node.h"
#include "components/bookmarks/test/bookmark_test_helpers.h"
#include "components/value_store/test_value_store_factory.h"
#include "components/value_store/value_store.h"
#include "content/public/test/browser_test.h"
#include "extensions/browser/extension_registrar.h"
#include "extensions/browser/extension_system.h"
#include "extensions/common/constants.h"
#include "extensions/common/extension.h"
#include "extensions/common/extension_builder.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace {

constexpr char kExtensionId[] = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
constexpr char kFailExtensionId[] = "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb";

class TestObserver : public importer::ImporterProgressObserver {
 public:
  ~TestObserver() override = default;

  void ImportStarted() override {}
  void ImportItemStarted(user_data_importer::ImportItem item) override {}
  void ImportItemEnded(user_data_importer::ImportItem item) override {}
  MOCK_METHOD(void, ImportEnded, (), (override));
};

}  // namespace

class BraveImporterBrowserTest : public InProcessBrowserTest {
 public:
  Profile* CreateProfile() {
    ProfileManager* profile_manager = g_browser_process->profile_manager();
    base::FilePath profile_path =
        profile_manager->GenerateNextProfileDirectoryPath();
    return &profiles::testing::CreateProfileSync(profile_manager, profile_path);
  }

  void NonBlockingDelay(base::TimeDelta delay) {
    base::RunLoop run_loop(base::RunLoop::Type::kNestableTasksAllowed);
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
        FROM_HERE, run_loop.QuitWhenIdleClosure(), delay);
    run_loop.Run();
  }

  std::string ReadStore(Profile* profile, const extensions::ExtensionId& id) {
    base::ScopedAllowBlockingForTesting allow_io;
    const auto path =
        profile->GetPath()
            .Append(extensions::kLocalExtensionSettingsDirectoryName)
            .AppendASCII(id);

    if (!base::DirectoryExists(path)) {
      return {};
    }
    auto store_factory =
        base::MakeRefCounted<value_store::TestValueStoreFactory>(path);
    auto source_store = store_factory->CreateValueStore(
        base::FilePath(extensions::kLocalExtensionSettingsDirectoryName), id);
    auto setting = source_store->Get();
    if (!setting.status().ok()) {
      return {};
    }
    return *setting.PassSettings().FindString("id");
  }

  std::string ReadIndexedDB(Profile* profile,
                            const extensions::ExtensionId& id) {
    base::ScopedAllowBlockingForTesting allow_io;

    const auto indexeddb_path =
        profile->GetPath()
            .AppendASCII("IndexedDB")
            .AppendASCII(
                base::StrCat({"chrome-extension_", id, "_indexeddb.test"}))
            .AppendASCII("test");
    std::string contents;
    base::ReadFileToString(indexeddb_path, &contents);
    return contents;
  }

  void AddTestExtension(Profile* profile, const extensions::ExtensionId& id) {
    scoped_refptr<const extensions::Extension> extension(
        extensions::ExtensionBuilder("extension")
            .AddFlags(extensions::Extension::FROM_WEBSTORE)
            .SetID(id)
            .AddJSON(R"("manifest_version": 3, "version": "1.0.0")")
            .SetLocation(extensions::mojom::ManifestLocation::kInternal)
            .Build());
    extensions::ExtensionRegistrar::Get(profile)->AddExtension(extension);
    extensions::ExtensionPrefs::Get(profile)->OnExtensionInstalled(
        extension.get(), {}, {}, extensions::Extension::FROM_WEBSTORE, {},
        base::DictValue());

    base::ScopedAllowBlockingForTesting allow_blocking;
    const auto count = GetImportableChromeExtensionsList(profile->GetPath())
                           .value_or(std::vector<std::string>())
                           .size();

    const auto indexeddb_path =
        profile->GetPath()
            .AppendASCII("IndexedDB")
            .AppendASCII(
                base::StrCat({"chrome-extension_", id, "_indexeddb.test"}));
    const auto local_store_path =
        profile->GetPath()
            .Append(extensions::kLocalExtensionSettingsDirectoryName)
            .AppendASCII(id);

    // Simulate pref data. Scope the store so it's destroyed before the polling
    // loop below, preventing memory dump DCHECKs from the LeveldbValueStore.
    {
      auto store_factory =
          base::MakeRefCounted<value_store::TestValueStoreFactory>(
              local_store_path);
      auto source_store = store_factory->CreateValueStore(
          base::FilePath(extensions::kLocalExtensionSettingsDirectoryName), id);
      source_store->Set(value_store::ValueStore::DEFAULTS, "id",
                        base::Value(id));
    }

    base::CreateDirectory(indexeddb_path);
    base::WriteFile(indexeddb_path.AppendASCII("test"), id);

    // Wait for prefs are written on the disk.
    while (GetImportableChromeExtensionsList(profile->GetPath())
               .value_or(std::vector<std::string>())
               .size() != count + 1) {
      NonBlockingDelay(base::Milliseconds(10));
    }
  }
};

class BraveImporterPersistenceBrowserTest : public InProcessBrowserTest {
 protected:
  void VerifyBookmarks() {
    auto* model =
        BookmarkModelFactory::GetForBrowserContext(browser()->GetProfile());
    bookmarks::test::WaitForBookmarkModelToLoad(model);
    const auto nodes =
        model->GetNodesByURL(GURL("https://import-qa.invalid/nested"));
    ASSERT_EQ(nodes.size(), 1u);
    const auto* node = nodes.front().get();
    EXPECT_EQ(node->GetTitle(), u"Synthetic nested bookmark");
    EXPECT_EQ(node->parent()->GetTitle(), u"Synthetic import folder");
    const auto mobile =
        model->GetNodesByURL(GURL("https://import-qa.invalid/mobile"));
    ASSERT_EQ(mobile.size(), 1u);
    EXPECT_EQ((*mobile.begin())->GetTitle(), u"Synthetic mobile bookmark");
  }
};

IN_PROC_BROWSER_TEST_F(BraveImporterPersistenceBrowserTest,
                       PRE_ImportedBookmarksSurviveRestart) {
  base::ScopedAllowBlockingForTesting allow_io;
  base::ScopedTempDir source_dir;
  ASSERT_TRUE(source_dir.CreateUniqueTempDir());
  constexpr char kBookmarks[] = R"({"roots":{
    "bookmark_bar":{"type":"folder","name":"Bookmarks bar","children":[
      {"type":"folder","name":"Synthetic import folder","children":[
        {"type":"url","name":"Synthetic nested bookmark",
         "url":"https://import-qa.invalid/nested","date_added":"13300000000000000"}]}]},
    "other":{"type":"folder","name":"Other bookmarks","children":[]},
    "synced":{"type":"folder","name":"Mobile bookmarks","children":[
      {"type":"url","name":"Synthetic mobile bookmark",
       "url":"https://import-qa.invalid/mobile","date_added":"13300000000000000"}]}
  }})";
  const auto source_file = source_dir.GetPath().AppendASCII("Bookmarks");
  ASSERT_TRUE(base::WriteFile(source_file, kBookmarks));
  user_data_importer::SourceProfile source;
  source.importer_type = user_data_importer::TYPE_CHROME;
  source.source_path = source_dir.GetPath();
  source.services_supported = user_data_importer::FAVORITES;

  // Use the production utility process and destination writer, not the unit
  // test worker/recording-writer substitutes. The host owns its own lifetime.
  auto* host = new BraveExternalProcessImporterHost;
  testing::StrictMock<TestObserver> observer;
  base::test::TestFuture<bool> finished;
  EXPECT_CALL(observer, ImportEnded()).WillOnce([&] {
    finished.SetValue(host->GetImportSucceeded().value_or(false));
  });
  host->set_observer(&observer);
  host->StartImportSettings(source, browser()->GetProfile(),
                            user_data_importer::FAVORITES,
                            new ProfileWriter(browser()->GetProfile()));
  ASSERT_TRUE(finished.Get());
  VerifyBookmarks();
  std::string unchanged;
  ASSERT_TRUE(base::ReadFileToString(source_file, &unchanged));
  EXPECT_EQ(unchanged, kBookmarks);
}

IN_PROC_BROWSER_TEST_F(BraveImporterPersistenceBrowserTest,
                       ImportedBookmarksSurviveRestart) {
  VerifyBookmarks();
}

IN_PROC_BROWSER_TEST_F(BraveImporterBrowserTest, ImportExtensions) {
  auto* source_profile = CreateProfile();
  AddTestExtension(source_profile, kExtensionId);

  for (int i = 0; i < 3; ++i) {
    Profile* target = CreateProfile();

    for (bool reimport : {false, true}) {
      SCOPED_TRACE(testing::Message() << "Reimport: " << reimport);

      // Deletes itself.
      auto* host = new BraveExternalProcessImporterHost;

      testing::NiceMock<TestObserver> observer;

      base::RunLoop run_loop;
      EXPECT_CALL(observer, ImportEnded())
          .WillOnce(
              ::testing::InvokeWithoutArgs(&run_loop, &base::RunLoop::Quit));

      host->set_observer(&observer);

      user_data_importer::SourceProfile source;
      source.importer_type = user_data_importer::TYPE_CHROME;
      source.source_path = source_profile->GetPath();

      bool extension_imported = false;
      auto installer = base::BindLambdaForTesting(
          [&](const std::string& id)
              -> extensions_import::ExtensionImportStatus {
            EXPECT_EQ(id, kExtensionId);
            extension_imported = true;
            return extensions_import::ExtensionImportStatus::kOk;
          });
      auto installer_override = extensions_import::ExtensionsImporter::
          OverrideExtensionInstallerForTesting(&installer);

      host->StartImportSettings(source, target, user_data_importer::EXTENSIONS,
                                new ProfileWriter(target));
      run_loop.Run();
      EXPECT_TRUE(extension_imported);
      EXPECT_EQ(kExtensionId, ReadStore(target, kExtensionId));
      EXPECT_EQ(kExtensionId, ReadIndexedDB(target, kExtensionId));
    }
  }
}

IN_PROC_BROWSER_TEST_F(BraveImporterBrowserTest, ReImportExtensions) {
  auto* source_profile = CreateProfile();
  AddTestExtension(source_profile, kExtensionId);
  AddTestExtension(source_profile, kFailExtensionId);

  Profile* target = CreateProfile();

  auto import = [&]() {
    // Deletes itself.
    auto* host = new BraveExternalProcessImporterHost;

    testing::NiceMock<TestObserver> observer;

    base::RunLoop run_loop;
    EXPECT_CALL(observer, ImportEnded())
        .WillOnce(
            ::testing::InvokeWithoutArgs(&run_loop, &base::RunLoop::Quit));

    host->set_observer(&observer);

    user_data_importer::SourceProfile source;
    source.importer_type = user_data_importer::TYPE_CHROME;
    source.source_path = source_profile->GetPath();

    auto installer = base::BindLambdaForTesting(
        [&](const std::string& id) -> extensions_import::ExtensionImportStatus {
          if (id == kFailExtensionId) {
            return extensions_import::ExtensionImportStatus::kFailedToInstall;
          }
          AddTestExtension(target, id);
          return extensions_import::ExtensionImportStatus::kOk;
        });
    auto installer_override = extensions_import::ExtensionsImporter::
        OverrideExtensionInstallerForTesting(&installer);

    host->StartImportSettings(source, target, user_data_importer::EXTENSIONS,
                              new ProfileWriter(target));
    run_loop.Run();
  };

  // First: on-boarding import.
  import();

  // Second: import from settings. Shouldn't crash.
  import();
}
