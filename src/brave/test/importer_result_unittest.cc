// Copyright 2026 The Luxxle Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include <string>
#include <utility>
#include <vector>

#include "base/files/file_util.h"
#include "base/files/scoped_temp_dir.h"
#include "base/functional/bind.h"
#include "base/path_service.h"
#include "base/test/bind.h"
#include "base/test/test_future.h"
#include "base/values.h"
#include "brave/browser/importer/brave_external_process_importer_client.h"
#include "brave/browser/importer/brave_external_process_importer_host.h"
#include "brave/browser/ui/webui/settings/brave_import_bulk_data_handler.h"
#include "brave/browser/ui/webui/settings/brave_importer_observer.h"
#include "brave/components/constants/brave_paths.h"
#include "brave/utility/importer/brave_external_process_importer_bridge.h"
#include "brave/utility/importer/chrome_importer.h"
#include "chrome/browser/importer/in_process_importer_bridge.h"
#include "chrome/browser/importer/profile_writer.h"
#include "components/user_data_importer/common/imported_bookmark_entry.h"
#include "content/public/browser/browser_task_traits.h"
#include "content/public/browser/browser_thread.h"
#include "content/public/test/browser_task_environment.h"
#include "content/public/test/test_web_ui.h"
#include "mojo/public/cpp/bindings/receiver.h"
#include "mojo/public/cpp/bindings/shared_remote.h"
#include "sql/database.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace {

class LegacyObserverForTest : public importer::ImporterProgressObserver {
 public:
  explicit LegacyObserverForTest(base::OnceClosure finished)
      : finished_(std::move(finished)) {}
  void ImportStarted() override {}
  void ImportItemStarted(user_data_importer::ImportItem) override {}
  void ImportItemEnded(user_data_importer::ImportItem) override {}
  void ImportEnded() override { std::move(finished_).Run(); }

 private:
  base::OnceClosure finished_;
};

class RecordingWriter : public ProfileWriter {
 public:
  RecordingWriter() : ProfileWriter(nullptr) {}
  void AddBookmarks(
      const std::vector<user_data_importer::ImportedBookmarkEntry>& entries,
      const std::u16string&) override {
    bookmarks = entries;
  }
  void AddHistoryPage(const history::URLRows& rows,
                      history::VisitSource) override {
    history = rows;
  }
  void AddFavicons(const favicon_base::FaviconUsageDataList&) override {}

  std::vector<user_data_importer::ImportedBookmarkEntry> bookmarks;
  history::URLRows history;

 private:
  ~RecordingWriter() override = default;
};

// Only worker lifecycle acknowledgments are faked. Data, item notifications,
// and the final result travel through the production Mojo bridge and client.
class ImportControl : public brave::mojom::ProfileImport {
 public:
  void StartImport(
      const user_data_importer::SourceProfile&,
      uint16_t,
      const base::flat_map<uint32_t, std::string>&,
      mojo::PendingRemote<chrome::mojom::ProfileImportObserver>,
      mojo::PendingRemote<brave::mojom::ProfileImportObserver>) override {}
  void CancelImport() override {}
  void ReportImportItemFinished(user_data_importer::ImportItem item) override {
    acknowledged |= item;
  }
  uint16_t acknowledged = 0;
};

}  // namespace

class BraveImportResultTest : public testing::Test {
 protected:
  void SetUp() override {
    ASSERT_TRUE(source_dir_.CreateUniqueTempDir());
    base::FilePath test_data;
    ASSERT_TRUE(base::PathService::Get(brave::DIR_TEST_DATA, &test_data));
    ASSERT_TRUE(
        base::CopyDirectory(test_data.AppendASCII("import/chrome/default"),
                            source_dir_.GetPath().AppendASCII("source"), true));
    source_.source_path = source_dir_.GetPath().AppendASCII("source");
    source_.importer_type = user_data_importer::TYPE_CHROME;
    source_.importer_name = u"Chrome";
  }

  void WriteBookmarks(const std::string& json) {
    ASSERT_TRUE(
        base::WriteFile(source_.source_path.AppendASCII("Bookmarks"), json));
  }

  bool Import(uint16_t items, bool cancelled = false) {
    base::test::TestFuture<bool> result;
    auto* host = new BraveExternalProcessImporterHost();
    BraveImporterObserver observer(
        host, source_, items,
        base::BindLambdaForTesting([&](const user_data_importer::SourceProfile&,
                                       const base::DictValue& info) {
          if (*info.FindString("event") == "ImportEnded") {
            result.SetValue(info.FindBool("succeeded").value_or(false));
          }
        }));
    auto in_process_bridge = base::MakeRefCounted<InProcessImporterBridge>(
        writer_.get(), host->weak_ptr_factory_.GetWeakPtr());
    auto client = base::MakeRefCounted<BraveExternalProcessImporterClient>(
        host->weak_ptr_factory_.GetWeakPtr(), source_, items,
        in_process_bridge.get());
    // Start() normally retains the client until its existing Cleanup() runs.
    client->AddRef();
    ImportControl control;
    mojo::Receiver<brave::mojom::ProfileImport> control_receiver(
        &control, client->brave_profile_import_.BindNewPipeAndPassReceiver());
    mojo::Receiver<chrome::mojom::ProfileImportObserver> receiver(client.get());
    auto bridge = base::MakeRefCounted<BraveExternalProcessImporterBridge>(
        base::flat_map<uint32_t, std::string>(),
        mojo::SharedRemote<chrome::mojom::ProfileImportObserver>(
            receiver.BindNewPipeAndPassRemote()),
        mojo::SharedRemote<brave::mojom::ProfileImportObserver>());
    auto importer = base::MakeRefCounted<ChromeImporter>();
    if (cancelled) {
      importer->Cancel();
    }
    importer->StartImportWithResult(
        source_, items, bridge.get(),
        base::BindOnce(
            &BraveExternalProcessImporterBridge::NotifyEndedWithResult,
            bridge));
    const bool succeeded = result.Get();
    control_receiver.FlushForTesting();
    EXPECT_EQ(control.acknowledged, items);
    return succeeded;
  }

  content::BrowserTaskEnvironment task_environment_;
  base::ScopedTempDir source_dir_;
  user_data_importer::SourceProfile source_;
  scoped_refptr<RecordingWriter> writer_ =
      base::MakeRefCounted<RecordingWriter>();
};

TEST_F(BraveImportResultTest, ValidDataDeliveredBeforeSuccess) {
  EXPECT_TRUE(
      Import(user_data_importer::HISTORY | user_data_importer::FAVORITES));
  ASSERT_EQ(writer_->bookmarks.size(), 3u);
  EXPECT_EQ(writer_->bookmarks[0].url, GURL("https://www.nytimes.com/"));
  EXPECT_EQ(writer_->bookmarks[1].title, u"Empty");
  EXPECT_EQ(writer_->history.size(), 3u);
}

TEST_F(BraveImportResultTest, PlainUpstreamHostAcceptsResultWithoutDowncast) {
  base::test::TestFuture<void> finished;
  auto* host = new ExternalProcessImporterHost();
  base::WeakPtrFactory<ExternalProcessImporterHost> weak_host(host);
  LegacyObserverForTest observer(base::BindLambdaForTesting([&] {
    // The plain host owns its deletion; invalidate the test's weak pointers
    // before its ImportEnded callback returns and that deletion happens.
    weak_host.InvalidateWeakPtrsAndDoom();
    finished.SetValue();
  }));
  host->set_observer(&observer);
  auto bridge = base::MakeRefCounted<InProcessImporterBridge>(
      writer_.get(), weak_host.GetWeakPtr());
  auto client = base::MakeRefCounted<BraveExternalProcessImporterClient>(
      weak_host.GetWeakPtr(), source_, user_data_importer::FAVORITES,
      bridge.get());
  client->AddRef();  // Balanced by the existing OnImportFinished -> Cleanup.
  client->OnImportFinished(true, "");
  EXPECT_TRUE(finished.Wait());
}

TEST_F(BraveImportResultTest, ReadableEmptyBookmarksSucceedWithoutFavicons) {
  WriteBookmarks(R"({"roots":{"other":{"children":[]}}})");
  ASSERT_TRUE(base::DeleteFile(source_.source_path.AppendASCII("Favicons")));
  EXPECT_TRUE(Import(user_data_importer::FAVORITES));
  EXPECT_TRUE(writer_->bookmarks.empty());
}

TEST_F(BraveImportResultTest, ReadableEmptyHistorySucceeds) {
  {
    sql::Database db(sql::Database::Tag("History"));
    ASSERT_TRUE(db.Open(source_.source_path.AppendASCII("History")));
    ASSERT_TRUE(db.Execute("DELETE FROM visits"));
  }
  EXPECT_TRUE(Import(user_data_importer::HISTORY));
  EXPECT_TRUE(writer_->history.empty());
}

TEST_F(BraveImportResultTest, MissingHistoryFailsButKeepsBookmarks) {
  ASSERT_TRUE(base::DeleteFile(source_.source_path.AppendASCII("History")));
  EXPECT_FALSE(
      Import(user_data_importer::HISTORY | user_data_importer::FAVORITES));
  EXPECT_EQ(writer_->bookmarks.size(), 3u);
  EXPECT_TRUE(writer_->history.empty());
}

TEST_F(BraveImportResultTest, MalformedBookmarksFailButKeepHistory) {
  WriteBookmarks("{broken");
  EXPECT_FALSE(
      Import(user_data_importer::HISTORY | user_data_importer::FAVORITES));
  EXPECT_TRUE(writer_->bookmarks.empty());
  EXPECT_EQ(writer_->history.size(), 3u);
}

TEST_F(BraveImportResultTest, MissingBookmarksFileFails) {
  ASSERT_TRUE(base::DeleteFile(source_.source_path.AppendASCII("Bookmarks")));
  EXPECT_FALSE(Import(user_data_importer::FAVORITES));
  EXPECT_TRUE(writer_->bookmarks.empty());
}

TEST_F(BraveImportResultTest, InvalidHistoryUrlFailsButKeepsValidRows) {
  {
    sql::Database db(sql::Database::Tag("History"));
    ASSERT_TRUE(db.Open(source_.source_path.AppendASCII("History")));
    ASSERT_TRUE(db.Execute(
        "UPDATE urls SET url='not a URL' WHERE url='https://brave.com/'"));
  }
  EXPECT_FALSE(Import(user_data_importer::HISTORY));
  EXPECT_EQ(writer_->history.size(), 2u);
}

TEST_F(BraveImportResultTest, SkippedRecordsFailButKeepValidSiblings) {
  WriteBookmarks(R"({"roots":{"other":{"children":[null,
    {"type":"url","name":"Original Brave title","url":"https://brave.com/"}
  ]}}})");
  EXPECT_FALSE(Import(user_data_importer::FAVORITES));
  ASSERT_EQ(writer_->bookmarks.size(), 1u);
  EXPECT_EQ(writer_->bookmarks[0].title, u"Original Brave title");
  EXPECT_EQ(writer_->bookmarks[0].url, GURL("https://brave.com/"));
}

TEST_F(BraveImportResultTest, MissingRootIsNotAnEmptySuccessfulImport) {
  WriteBookmarks(R"({"roots":{}})");
  EXPECT_FALSE(Import(user_data_importer::FAVORITES));
}

TEST_F(BraveImportResultTest, RepairedDateDoesNotReportLostData) {
  WriteBookmarks(R"({"roots":{"other":{"children":[
    {"type":"url","name":"Keep","url":"https://example.com/","date_added":"bad"}
  ]}}})");
  EXPECT_TRUE(Import(user_data_importer::FAVORITES));
  EXPECT_EQ(writer_->bookmarks.size(), 1u);
}

TEST_F(BraveImportResultTest, CancelledWorkerAcknowledgesItemsButFails) {
  EXPECT_FALSE(Import(
      user_data_importer::HISTORY | user_data_importer::FAVORITES, true));
  EXPECT_TRUE(writer_->bookmarks.empty());
  EXPECT_TRUE(writer_->history.empty());
}

namespace {

template <typename Base>
class ImportHandlerForTest : public Base {
 public:
  explicit ImportHandlerForTest(content::TestWebUI* web_ui) {
    this->set_web_ui(web_ui);
    this->AllowJavascript();
  }
  ~ImportHandlerForTest() override { this->set_web_ui(nullptr); }
  using Base::NotifyImportProgress;
};

template <typename Handler>
class BraveImportHandlerResultTest : public testing::Test {
 protected:
  void FlushCompletions() {
    base::test::TestFuture<void> barrier;
    content::GetUIThreadTaskRunner({})->PostTask(FROM_HERE,
                                                 barrier.GetCallback());
    ASSERT_TRUE(barrier.Wait());
  }
  std::vector<std::string> Statuses() {
    std::vector<std::string> statuses;
    for (const auto& call : web_ui_.call_data()) {
      if (call->function_name() == "cr.webUIListenerCallback" && call->arg1() &&
          call->arg1()->GetString() == "import-data-status-changed") {
        statuses.push_back(call->arg2()->GetString());
      }
    }
    return statuses;
  }
  content::BrowserTaskEnvironment task_environment_;
  content::TestWebUI web_ui_;
  ImportHandlerForTest<Handler> handler_{&web_ui_};
};

using ImportHandlers = testing::Types<settings::BraveImportDataHandler,
                                      settings::BraveImportBulkDataHandler>;
TYPED_TEST_SUITE(BraveImportHandlerResultTest, ImportHandlers);

TYPED_TEST(BraveImportHandlerResultTest,
           PerProfileResultsDoNotOverwriteEachOther) {
  user_data_importer::SourceProfile first;
  first.source_path = base::FilePath(FILE_PATH_LITERAL("first"));
  user_data_importer::SourceProfile second;
  second.source_path = base::FilePath(FILE_PATH_LITERAL("second"));
  this->handler_.NotifyImportProgress(
      first,
      base::DictValue().Set("event", "ImportEnded").Set("succeeded", true));
  this->handler_.NotifyImportProgress(
      second, base::DictValue().Set("event", "ImportItemEnded"));
  this->handler_.NotifyImportProgress(
      second,
      base::DictValue().Set("event", "ImportEnded").Set("succeeded", false));
  this->FlushCompletions();
  EXPECT_EQ(this->Statuses(),
            (std::vector<std::string>{"succeeded", "failed"}));
}

TYPED_TEST(BraveImportHandlerResultTest,
           MissingResultFailsDespiteItemCompletion) {
  user_data_importer::SourceProfile source;
  this->handler_.NotifyImportProgress(
      source, base::DictValue().Set("event", "ImportItemEnded"));
  this->handler_.NotifyImportProgress(
      source, base::DictValue().Set("event", "ImportEnded"));
  this->FlushCompletions();
  EXPECT_EQ(this->Statuses(), (std::vector<std::string>{"failed"}));
}

}  // namespace
