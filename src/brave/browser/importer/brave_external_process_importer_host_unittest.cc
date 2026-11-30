/* Copyright (c) 2022 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "brave/browser/importer/brave_external_process_importer_host.h"

#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "base/command_line.h"
#include "base/files/file.h"
#include "base/files/file_util.h"
#include "base/files/scoped_temp_dir.h"
#include "base/functional/callback.h"
#include "base/path_service.h"
#include "base/test/bind.h"
#include "base/test/metrics/histogram_tester.h"
#include "base/test/test_file_util.h"
#include "base/test/test_future.h"
#include "base/threading/thread_restrictions.h"
#include "brave/browser/importer/extensions_import_helpers.h"
#include "brave/common/importer/importer_constants.h"
#include "brave/components/constants/brave_paths.h"
#include "build/build_config.h"
#include "chrome/browser/extensions/test_extension_system.h"
#include "chrome/browser/importer/importer_progress_observer.h"
#include "chrome/browser/password_manager/factories/profile_password_store_factory.h"
#include "chrome/test/base/testing_browser_process.h"
#include "chrome/test/base/testing_profile.h"
#include "components/keyed_service/core/service_access_type.h"
#include "components/os_crypt/async/browser/os_crypt_async.h"
#include "components/os_crypt/async/common/encryptor.h"
#include "components/password_manager/core/browser/password_manager_test_utils.h"
#include "components/password_manager/core/browser/password_store/login_database.h"
#include "components/password_manager/core/browser/password_store/test_password_store.h"
#include "components/user_data_importer/common/importer_data_types.h"
#include "components/user_data_importer/common/importer_type.h"
#include "components/value_store/test_value_store_factory.h"
#include "components/value_store/value_store.h"
#include "content/public/browser/browser_context.h"
#include "content/public/test/browser_task_environment.h"
#include "extensions/browser/extension_registrar.h"
#include "extensions/browser/extension_system.h"
#include "extensions/browser/load_error_reporter.h"
#include "extensions/common/constants.h"
#include "extensions/common/extension_builder.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "url/gurl.h"

namespace {

constexpr const char* kExtensions[] = {
    "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",
    "cccccccccccccccccccccccccccccccc", "dddddddddddddddddddddddddddddddd"};

class ImportEndedObserver : public importer::ImporterProgressObserver {
 public:
  ImportEndedObserver() = default;
  explicit ImportEndedObserver(base::OnceClosure callback)
      : callback_(std::move(callback)) {}
  ~ImportEndedObserver() override = default;

  void set_quit_closure(base::OnceClosure callback) {
    callback_ = std::move(callback);
  }

  // Invoked when the import begins.
  void ImportStarted() override {}

  // Invoked when data for the specified item is about to be collected.
  void ImportItemStarted(user_data_importer::ImportItem item) override {
    ++item_started_count_[item];
  }

  // Invoked when data for the specified item has been collected from the
  // source profile and is now ready for further processing.
  void ImportItemEnded(user_data_importer::ImportItem item) override {
    ++item_ended_count_[item];
    completed_items |= item;
  }

  // Invoked when the source profile has been imported.
  void ImportEnded() override {
    ++import_ended_count_;
    if (callback_) {
      std::move(callback_).Run();
    }
  }

  int import_ended_count() const { return import_ended_count_; }
  int item_started_count(user_data_importer::ImportItem item) {
    return item_started_count_[item];
  }
  int item_ended_count(user_data_importer::ImportItem item) {
    return item_ended_count_[item];
  }

  uint16_t completed_items = 0;

 protected:
  base::OnceClosure callback_;
  int import_ended_count_ = 0;
  std::map<user_data_importer::ImportItem, int> item_started_count_;
  std::map<user_data_importer::ImportItem, int> item_ended_count_;
};

void CreateTestingStore(const base::FilePath& path, const std::string& id) {
  auto store_factory =
      base::MakeRefCounted<value_store::TestValueStoreFactory>(path);
  auto source_store = store_factory->CreateValueStore(
      base::FilePath(extensions::kLocalExtensionSettingsDirectoryName), id);
  source_store->Set(value_store::ValueStore::DEFAULTS, "id", base::Value(id));
}

std::string ReadStore(const base::FilePath& path, const std::string& id) {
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

}  // namespace

class BraveExternalProcessImporterHostUnitTest : public testing::Test {
 public:
  BraveExternalProcessImporterHostUnitTest() = default;

  void SetUp() override {
    TestingProfile::Builder profile_builder;
    EXPECT_TRUE(brave_profile_dir_.CreateUniqueTempDir());
    profile_builder.SetPath(GetProductProfilePath("Brave"));
    profile_ = profile_builder.Build();
    base::CreateDirectory(profile_->GetPath().AppendASCII("IndexedDB"));

    base::FilePath test_data_dir;
    base::PathService::Get(brave::DIR_TEST_DATA, &test_data_dir);
    base::CopyDirectory(test_data_dir.AppendASCII("extensions")
                            .AppendASCII("import")
                            .AppendASCII("Chrome"),
                        GetProductProfilePath("Chrome"), true);
    for (const char* id : kExtensions) {
      CreateTestingStore(GetExtensionLocalSettingsPath("Chrome", id), id);
    }

    extensions::LoadErrorReporter::Init(false);
    extensions::TestExtensionSystem* extension_system =
        static_cast<extensions::TestExtensionSystem*>(
            extensions::ExtensionSystem::Get(GetProfile()));
    extension_system->CreateExtensionService(
        base::CommandLine::ForCurrentProcess(), base::FilePath(), false);
  }

  base::FilePath GetProductProfilePath(const std::string& product) {
    return brave_profile_dir_.GetPath()
        .AppendASCII("extensions")
        .AppendASCII("import")
        .AppendASCII(product);
  }

  base::FilePath GetExtensionLocalSettingsPath(const std::string& product,
                                               const std::string& id) {
    return GetProductProfilePath(product)
        .Append(extensions::kLocalExtensionSettingsDirectoryName)
        .AppendASCII(id);
  }

  void AddExtension(const std::string& id) {
    auto extension = extensions::ExtensionBuilder()
                         .SetManifest(base::DictValue()
                                          .Set("name", "ext")
                                          .Set("version", "0.1")
                                          .Set("manifest_version", 2))
                         .SetID(id)
                         .Build();
    ASSERT_TRUE(extension);
    extensions::ExtensionRegistrar::Get(GetProfile())
        ->AddExtension(extension.get());
  }

  Profile* GetProfile() { return profile_.get(); }

  bool LaunchExtensionsImportAndWait(
      user_data_importer::SourceProfile source_profile,
      bool worker_succeeded = true) {
    base::RunLoop loop;
    // BraveExternalProcessImporterHost uses `delete this`.
    auto* external_process_host = new BraveExternalProcessImporterHost();
    external_process_host->SetImportSucceeded(worker_succeeded);
    bool succeeded = false;
    ImportEndedObserver observer(base::BindLambdaForTesting([&] {
      succeeded = external_process_host->GetImportSucceeded().value_or(false);
      loop.Quit();
    }));

    external_process_host->DoNotLaunchImportForTesting();
    external_process_host->set_observer(&observer);
    external_process_host->StartImportSettings(
        source_profile, GetProfile(), user_data_importer::EXTENSIONS, nullptr);
    loop.Run();
    EXPECT_EQ(observer.completed_items, user_data_importer::EXTENSIONS);
    return succeeded;
  }

  std::string ReadTargetStore(const std::string& id) {
    return ReadStore(GetExtensionLocalSettingsPath("Brave", id), id);
  }

#if BUILDFLAG(IS_MAC) || BUILDFLAG(IS_LINUX)
  // Installs a TestPasswordStore on the target profile and writes a source
  // `Login Data` file (encrypted with the same OSCryptAsync the importer will
  // decrypt with) into the given source profile directory.
  void SetUpPasswordImport(const base::FilePath& source_path) {
    ProfilePasswordStoreFactory::GetInstance()->SetTestingFactoryAndUse(
        GetProfile(),
        base::BindRepeating(
            &password_manager::BuildPasswordStore<
                content::BrowserContext, password_manager::TestPasswordStore>));

    base::test::TestFuture<scoped_refptr<os_crypt_async::Encryptor>> future;
    TestingBrowserProcess::GetGlobal()->os_crypt_async()->GetInstance(
        future.GetCallback());
    scoped_refptr<os_crypt_async::Encryptor> encryptor = future.Take();

    ASSERT_TRUE(base::CreateDirectory(source_path));
    password_manager::LoginDatabase database(
        source_path.Append(FILE_PATH_LITERAL("Login Data")),
        password_manager::IsAccountStore(false));
    ASSERT_TRUE(database.Init(base::NullCallback(), std::move(encryptor)));
    password_manager::StoredCredential cred;
    cred.url = GURL("https://example.com/");
    cred.signon_realm = "https://example.com/";
    cred.username_value = u"alice";
    cred.password_value = password_manager::PasswordString(u"secret");
    cred.in_store = password_manager::PasswordForm::Store::kProfileStore;
    ASSERT_FALSE(database.AddLogin(std::move(cred)).empty());
  }

  // Drives a password import to completion, populating `observer`.
  void LaunchPasswordImportAndWait(
      user_data_importer::SourceProfile source_profile,
      ImportEndedObserver* observer) {
    base::RunLoop loop;
    observer->set_quit_closure(loop.QuitClosure());

    // BraveExternalProcessImporterHost uses `delete this`.
    auto* external_process_host = new BraveExternalProcessImporterHost();
    external_process_host->DoNotLaunchImportForTesting();
    external_process_host->set_observer(observer);
    external_process_host->StartImportSettings(
        source_profile, GetProfile(), user_data_importer::PASSWORDS, nullptr);
    loop.Run();
  }
#endif  // BUILDFLAG(IS_MAC) || BUILDFLAG(IS_LINUX)
  base::FilePath IndexedDBPath(const std::string& product,
                               const std::string& id,
                               const std::string& type) {
    return GetProductProfilePath(product)
        .AppendASCII("IndexedDB")
        .AppendASCII(base::StrCat({"chrome-extension_", id, "_0.indexeddb"}))
        .AddExtensionASCII(type);
  }

  bool ImportAllExtensions(const std::string& product = "Chrome") {
    user_data_importer::SourceProfile source;
    source.source_path = GetProductProfilePath(product);
    source.importer_type = user_data_importer::TYPE_CHROME;
    auto installer = base::BindLambdaForTesting([this](const std::string& id) {
      AddExtension(id);
      return extensions_import::ExtensionImportStatus::kOk;
    });
    auto installer_override = extensions_import::ExtensionsImporter::
        OverrideExtensionInstallerForTesting(&installer);
    return LaunchExtensionsImportAndWait(source);
  }

  std::string ReadTargetIndexedDB(const std::string& id,
                                  const std::string& type) {
    base::ScopedAllowBlockingForTesting allow_io;
    const auto base_path = GetProductProfilePath("Brave")
                               .AppendASCII("IndexedDB")
                               .AppendASCII(base::StrCat(
                                   {"chrome-extension_", id, "_0.indexeddb"}));
    std::string contents;
    base::ReadFileToString(
        base_path.AddExtensionASCII(type).AppendASCII("data.txt"), &contents);
    return contents;
  }

 private:
  content::BrowserTaskEnvironment task_environment_;
  base::ScopedTempDir brave_profile_dir_;

  std::unique_ptr<TestingProfile> profile_;
};

TEST_F(BraveExternalProcessImporterHostUnitTest, ImportEtensionsSettings) {
  user_data_importer::SourceProfile source_profile;
  source_profile.source_path = GetProductProfilePath("Chrome");
  source_profile.importer_type = user_data_importer::TYPE_CHROME;
  source_profile.services_supported = user_data_importer::EXTENSIONS;

  auto extension_installer = base::BindLambdaForTesting(
      [this](
          const std::string& id) -> extensions_import::ExtensionImportStatus {
        if (id == kExtensions[0]) {
          return extensions_import::ExtensionImportStatus::kFailedToInstall;
        }
        AddExtension(id);
        return extensions_import::ExtensionImportStatus::kOk;
      });

  auto installer_override = extensions_import::ExtensionsImporter::
      OverrideExtensionInstallerForTesting(&extension_installer);

  EXPECT_FALSE(LaunchExtensionsImportAndWait(source_profile));

  EXPECT_TRUE(ReadTargetStore(kExtensions[0]).empty());  // failed to install
  EXPECT_EQ(kExtensions[1], ReadTargetStore(kExtensions[1]));
  EXPECT_EQ(kExtensions[2], ReadTargetStore(kExtensions[2]));
  EXPECT_EQ(kExtensions[3], ReadTargetStore(kExtensions[3]));

  EXPECT_TRUE(ReadTargetIndexedDB(kExtensions[0], "blob").empty());
  EXPECT_TRUE(ReadTargetIndexedDB(kExtensions[0], "leveldb").empty());
  EXPECT_EQ(ReadTargetIndexedDB(kExtensions[1], "blob"), "id1");
  EXPECT_EQ(ReadTargetIndexedDB(kExtensions[1], "leveldb"), "id1");
  // no data in the source profile:
  EXPECT_TRUE(ReadTargetIndexedDB(kExtensions[2], "blob").empty());
  EXPECT_TRUE(ReadTargetIndexedDB(kExtensions[2], "leveldb").empty());
  EXPECT_TRUE(ReadTargetIndexedDB(kExtensions[3], "blob").empty());
  EXPECT_TRUE(ReadTargetIndexedDB(kExtensions[3], "leveldb").empty());
}

#if BUILDFLAG(IS_MAC) || BUILDFLAG(IS_LINUX)
// Exercises the browser-process password import lifecycle: `ImportEnded` must
// fire exactly once and the item start/end notifications must each fire once
// for PASSWORDS, and P3A must be recorded once (the guard against the
// NotifyImportEnded() re-entry).
TEST_F(BraveExternalProcessImporterHostUnitTest, ImportPasswordsLifecycle) {
  base::HistogramTester histogram_tester;

  user_data_importer::SourceProfile source_profile;
  source_profile.source_path = GetProductProfilePath("Brave");
  source_profile.importer_type = user_data_importer::TYPE_BRAVE;
  source_profile.services_supported = user_data_importer::PASSWORDS;
  ASSERT_NO_FATAL_FAILURE(SetUpPasswordImport(source_profile.source_path));

  ImportEndedObserver observer;
  LaunchPasswordImportAndWait(source_profile, &observer);

  EXPECT_EQ(1, observer.import_ended_count());
  EXPECT_EQ(1, observer.item_started_count(user_data_importer::PASSWORDS));
  EXPECT_EQ(1, observer.item_ended_count(user_data_importer::PASSWORDS));
  histogram_tester.ExpectTotalCount("Brave.Importer.ImporterSource.2", 1);
}
#endif  // BUILDFLAG(IS_MAC) || BUILDFLAG(IS_LINUX)
TEST_F(BraveExternalProcessImporterHostUnitTest,
       AlreadyInstalledExtensionsFinishWithoutReentrantDestruction) {
  user_data_importer::SourceProfile source;
  source.source_path = GetProductProfilePath("Chrome");
  source.importer_type = user_data_importer::TYPE_CHROME;
  for (const char* id : kExtensions) {
    AddExtension(id);
  }
  EXPECT_TRUE(LaunchExtensionsImportAndWait(source));
}

TEST_F(BraveExternalProcessImporterHostUnitTest,
       SuccessfulExtensionsDoNotEraseWorkerFailure) {
  user_data_importer::SourceProfile source;
  source.source_path = GetProductProfilePath("Chrome");
  source.importer_type = user_data_importer::TYPE_CHROME;
  for (const char* id : kExtensions) {
    AddExtension(id);
  }
  EXPECT_FALSE(LaunchExtensionsImportAndWait(source, false));
}

TEST_F(BraveExternalProcessImporterHostUnitTest,
       EmptyExtensionListStillCompletesSuccessfully) {
  user_data_importer::SourceProfile source;
  source.source_path = GetProductProfilePath("EmptyChrome");
  source.importer_type = user_data_importer::TYPE_CHROME;
  ASSERT_TRUE(base::CreateDirectory(source.source_path));
  ASSERT_TRUE(base::WriteFile(source.source_path.AppendASCII("Preferences"),
                              R"({"extensions":{"settings":{}}})"));
  EXPECT_TRUE(LaunchExtensionsImportAndWait(source));
}

TEST_F(BraveExternalProcessImporterHostUnitTest,
       ExtensionPreparationRejectsMissingPreferences) {
  const auto source = GetProductProfilePath("MissingChrome");
  ASSERT_TRUE(base::CreateDirectory(source));
  extensions_import::ExtensionsImporter importer(source, GetProfile());
  base::test::TestFuture<bool> ready;
  importer.Prepare(ready.GetCallback());
  EXPECT_FALSE(ready.Get());
}

TEST_F(BraveExternalProcessImporterHostUnitTest,
       ExtensionPreparationRejectsCorruptPreferencesAndAllowsRetry) {
  const auto source = GetProductProfilePath("Chrome");
  std::string original;
  ASSERT_TRUE(base::ReadFileToString(
      source.AppendASCII(kChromeSecurePreferencesFile), &original));
  ASSERT_TRUE(
      base::WriteFile(source.AppendASCII(kChromeSecurePreferencesFile), "{"));
  extensions_import::ExtensionsImporter importer(source, GetProfile());
  base::test::TestFuture<bool> failed;
  importer.Prepare(failed.GetCallback());
  ASSERT_FALSE(failed.Get());

  ASSERT_TRUE(base::WriteFile(source.AppendASCII(kChromeSecurePreferencesFile),
                              original));
  base::test::TestFuture<bool> retried;
  importer.Prepare(retried.GetCallback());
  EXPECT_TRUE(retried.Get());
  EXPECT_NE(importer.GetExtension(kExtensions[0]), nullptr);
}

TEST_F(BraveExternalProcessImporterHostUnitTest,
       ExtensionPreparationAcceptsReadablePreferencesWithoutExtensions) {
  const auto source = GetProductProfilePath("EmptyChrome");
  ASSERT_TRUE(base::CreateDirectory(source));
  ASSERT_TRUE(
      base::WriteFile(source.AppendASCII(kChromePreferencesFile), "{}"));
  extensions_import::ExtensionsImporter importer(source, GetProfile());
  base::test::TestFuture<bool> ready;
  importer.Prepare(ready.GetCallback());
  EXPECT_TRUE(ready.Get());
  EXPECT_FALSE(importer.IsImportInProgress());
}

TEST_F(BraveExternalProcessImporterHostUnitTest,
       IndexedDBWithoutLocalSettingsIsImported) {
  base::FilePath test_data;
  ASSERT_TRUE(base::PathService::Get(brave::DIR_TEST_DATA, &test_data));
  ASSERT_TRUE(base::CopyDirectory(test_data.AppendASCII("extensions")
                                      .AppendASCII("import")
                                      .AppendASCII("Chrome"),
                                  GetProductProfilePath("IndexedDBOnlyChrome"),
                                  true));
  EXPECT_TRUE(ImportAllExtensions("IndexedDBOnlyChrome"));
  EXPECT_EQ(ReadTargetIndexedDB(kExtensions[1], "blob"), "id1");
  EXPECT_EQ(ReadTargetIndexedDB(kExtensions[1], "leveldb"), "id1");
  EXPECT_FALSE(
      base::PathExists(GetExtensionLocalSettingsPath("Brave", kExtensions[1])));
}

TEST_F(BraveExternalProcessImporterHostUnitTest,
       IndexedDBDestinationCollisionReportsFailure) {
  const auto collision = IndexedDBPath("Brave", kExtensions[1], "leveldb");
  ASSERT_TRUE(base::WriteFile(collision, "existing destination file"));
  EXPECT_FALSE(ImportAllExtensions());
  std::string contents;
  ASSERT_TRUE(base::ReadFileToString(collision, &contents));
  EXPECT_EQ(contents, "existing destination file");
}

TEST_F(BraveExternalProcessImporterHostUnitTest,
       MissingIndexedDBSourceKeepsDestinationData) {
  const auto destination = IndexedDBPath("Brave", kExtensions[2], "leveldb");
  ASSERT_TRUE(base::CreateDirectory(destination));
  ASSERT_TRUE(base::WriteFile(destination.AppendASCII("data.txt"), "keep me"));
  EXPECT_TRUE(ImportAllExtensions());
  EXPECT_EQ(ReadTargetIndexedDB(kExtensions[2], "leveldb"), "keep me");
}

TEST_F(BraveExternalProcessImporterHostUnitTest,
       IndexedDBFilesPersistAndSourceBytesArePreserved) {
  EXPECT_TRUE(ImportAllExtensions());
  for (const char* type : {"blob", "leveldb"}) {
    EXPECT_EQ(ReadTargetIndexedDB(kExtensions[1], type), "id1");
    std::string source;
    ASSERT_TRUE(base::ReadFileToString(
        IndexedDBPath("Chrome", kExtensions[1], type).AppendASCII("data.txt"),
        &source));
    EXPECT_EQ(source, "id1");
  }
}

TEST_F(BraveExternalProcessImporterHostUnitTest,
       EmptyIndexedDBDirectoryIsImported) {
  ASSERT_TRUE(base::CreateDirectory(
      IndexedDBPath("Chrome", kExtensions[2], "leveldb")));
  EXPECT_TRUE(ImportAllExtensions());
  EXPECT_TRUE(
      base::DirectoryExists(IndexedDBPath("Brave", kExtensions[2], "leveldb")));
}

TEST_F(BraveExternalProcessImporterHostUnitTest,
       IndexedDBHierarchyAndUnrelatedDataArePreserved) {
  const auto source = IndexedDBPath("Chrome", kExtensions[1], "leveldb");
  ASSERT_TRUE(
      base::CreateDirectory(source.AppendASCII("nested").AppendASCII("empty")));
  ASSERT_TRUE(base::WriteFile(source.AppendASCII("nested").AppendASCII("value"),
                              "nested data"));
  const auto unrelated =
      IndexedDBPath("Brave", "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee", "leveldb");
  ASSERT_TRUE(base::CreateDirectory(unrelated));
  ASSERT_TRUE(
      base::WriteFile(unrelated.AppendASCII("data.txt"), "unrelated data"));
  EXPECT_TRUE(ImportAllExtensions());
  const auto destination = IndexedDBPath("Brave", kExtensions[1], "leveldb");
  EXPECT_TRUE(base::DirectoryExists(
      destination.AppendASCII("nested").AppendASCII("empty")));
  for (const auto& root : {source, destination}) {
    std::string contents;
    ASSERT_TRUE(base::ReadFileToString(
        root.AppendASCII("nested").AppendASCII("value"), &contents));
    EXPECT_EQ(contents, "nested data");
  }
  std::string contents;
  ASSERT_TRUE(
      base::ReadFileToString(unrelated.AppendASCII("data.txt"), &contents));
  EXPECT_EQ(contents, "unrelated data");
}

#if BUILDFLAG(IS_WIN)
TEST_F(BraveExternalProcessImporterHostUnitTest,
       UnreadableIndexedDBDirectoryFailsBeforeDeletingDestination) {
  const auto destination = IndexedDBPath("Brave", kExtensions[1], "leveldb");
  ASSERT_TRUE(base::CreateDirectory(destination));
  ASSERT_TRUE(base::WriteFile(destination.AppendASCII("data.txt"), "keep me"));
  const auto source = IndexedDBPath("Chrome", kExtensions[1], "leveldb");
  {
    base::FilePermissionRestorer restore(source);
    ASSERT_TRUE(base::MakeFileUnreadable(source));
    EXPECT_FALSE(ImportAllExtensions());
  }
  EXPECT_EQ(ReadTargetIndexedDB(kExtensions[1], "leveldb"), "keep me");
}

TEST_F(BraveExternalProcessImporterHostUnitTest,
       LockedIndexedDBSourceFailsBeforeDeletingDestination) {
  const auto destination = IndexedDBPath("Brave", kExtensions[1], "leveldb");
  ASSERT_TRUE(base::CreateDirectory(destination));
  ASSERT_TRUE(base::WriteFile(destination.AppendASCII("data.txt"), "keep me"));
  const auto source = IndexedDBPath("Chrome", kExtensions[1], "leveldb")
                          .AppendASCII("data.txt");
  base::File lock(source, base::File::FLAG_OPEN | base::File::FLAG_READ |
                              base::File::FLAG_WIN_EXCLUSIVE_READ |
                              base::File::FLAG_WIN_EXCLUSIVE_WRITE);
  ASSERT_TRUE(lock.IsValid());
  EXPECT_FALSE(ImportAllExtensions());
  lock.Close();
  EXPECT_EQ(ReadTargetIndexedDB(kExtensions[1], "leveldb"), "keep me");
  std::string contents;
  ASSERT_TRUE(base::ReadFileToString(source, &contents));
  EXPECT_EQ(contents, "id1");
}

TEST_F(BraveExternalProcessImporterHostUnitTest,
       LockedIndexedDBDestinationReportsFailure) {
  const auto destination = IndexedDBPath("Brave", kExtensions[1], "leveldb");
  ASSERT_TRUE(base::CreateDirectory(destination));
  ASSERT_TRUE(base::WriteFile(destination.AppendASCII("data.txt"), "keep me"));
  base::File lock(destination.AppendASCII("data.txt"),
                  base::File::FLAG_OPEN | base::File::FLAG_READ |
                      base::File::FLAG_WIN_EXCLUSIVE_READ |
                      base::File::FLAG_WIN_EXCLUSIVE_WRITE);
  ASSERT_TRUE(lock.IsValid());
  EXPECT_FALSE(ImportAllExtensions());
  lock.Close();
  EXPECT_EQ(ReadTargetIndexedDB(kExtensions[1], "leveldb"), "keep me");
}
#endif
