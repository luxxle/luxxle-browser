/* Copyright (c) 2019 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/utility/importer/chrome_importer.h"

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/json/json_reader.h"
#include "base/logging.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/utf_string_conversions.h"
#include "base/time/time.h"
#include "base/values.h"
#include "brave/common/importer/scoped_copy_file.h"
#include "brave/grit/brave_generated_resources.h"
#include "brave/utility/importer/brave_external_process_importer_bridge.h"
#include "build/build_config.h"
#include "chrome/common/importer/importer_bridge.h"
#include "components/prefs/json_pref_store.h"
#include "components/prefs/pref_filter.h"
#include "components/user_data_importer/common/imported_bookmark_entry.h"
#include "components/user_data_importer/common/importer_data_types.h"
#include "components/user_data_importer/common/importer_url_row.h"
#include "components/user_data_importer/content/favicon_reencode.h"
#include "sql/database.h"
#include "sql/statement.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/page_transition_types.h"
#include "url/gurl.h"

#if BUILDFLAG(IS_LINUX)
#include "chrome/grit/branded_strings.h"
#endif  // BUILDFLAG(IS_LINUX)

using base::Time;

namespace {

// Converts time expressed in microseconds since the Windows epoch (01-01-1601)
// to time expressed in seconds since the Unix epoch (01-01-1970).
double chromeTimeToDouble(int64_t time) {
  // Divide by 1'000'000.0 to convert to seconds,
  // then adjust by the number of seconds between the epochs.
  return time / 1'000'000.0 - 11644473600.0;
}

base::Time ReadBookmarkCreationTime(const base::DictValue& bookmark) {
  const auto* date_added = bookmark.FindString("date_added");
  int64_t microseconds = 0;
  if (date_added && base::StringToInt64(*date_added, &microseconds) &&
      microseconds >= 0) {
    return base::Time::FromDeltaSinceWindowsEpoch(
        base::Microseconds(microseconds));
  }
  // Match BookmarkCodec's fallback without losing an otherwise usable entry.
  return base::Time::Now();
}

}  // namespace

ChromeImporter::ChromeImporter() = default;

ChromeImporter::~ChromeImporter() = default;

void ChromeImporter::StartImport(
    const user_data_importer::SourceProfile& source_profile,
    uint16_t items,
    ImporterBridge* bridge) {
  StartImportWithResult(source_profile, items, bridge,
                        base::BindOnce([](ImporterBridge* bridge,
                                          bool) { bridge->NotifyEnded(); },
                                       base::RetainedRef(bridge)));
}

void ChromeImporter::StartImportWithResult(
    const user_data_importer::SourceProfile& source_profile,
    uint16_t items,
    ImporterBridge* bridge,
    base::OnceCallback<void(bool)> finished) {
  bridge_ = bridge;
  source_path_ = source_profile.source_path;
  importer_name_ = source_profile.importer_name;
  // The order here is important!
  bridge_->NotifyStarted();

  // Extensions are handled by the browser after this worker finishes.
  bool succeeded = !cancelled() && !(items & ~(user_data_importer::HISTORY |
                                               user_data_importer::FAVORITES |
                                               user_data_importer::EXTENSIONS));

  if (items & user_data_importer::HISTORY) {
    bridge_->NotifyItemStarted(user_data_importer::HISTORY);
    succeeded = (!cancelled() && ImportHistory()) && succeeded;
    bridge_->NotifyItemEnded(user_data_importer::HISTORY);
  }

  if (items & user_data_importer::FAVORITES) {
    bridge_->NotifyItemStarted(user_data_importer::FAVORITES);
    succeeded = (!cancelled() && ImportBookmarks()) && succeeded;
    bridge_->NotifyItemEnded(user_data_importer::FAVORITES);
  }

  // The final item acknowledgment may cancel the worker as normal cleanup.
  // Use the result captured before that acknowledgment, not cancelled() now.
  std::move(finished).Run(succeeded);
}

bool ChromeImporter::ImportHistory() {
  base::FilePath history_path = source_path_.Append(
      base::FilePath::StringType(FILE_PATH_LITERAL("History")));
  if (!base::PathExists(history_path)) {
    return false;
  }

  ScopedCopyFile copy_history_file(history_path);
  if (!copy_history_file.copy_success()) {
    return false;
  }

  sql::Database db(sql::Database::Tag("History"));
  if (!db.Open(copy_history_file.copied_file_path())) {
    return false;
  }

  const char query[] =
      "SELECT u.url, u.title, v.visit_time, u.typed_count, u.visit_count "
      "FROM urls u JOIN visits v ON u.id = v.url "
      "WHERE hidden = 0 "
      "AND (transition & ?) != 0 "              // CHAIN_END
      "AND (transition & ?) NOT IN (?, ?, ?)";  // No SUBFRAME or
                                                // KEYWORD_GENERATED

  sql::Statement s(db.GetUniqueStatement(query));
  if (!s.is_valid()) {
    return false;
  }
  s.BindInt64(0, ui::PAGE_TRANSITION_CHAIN_END);
  s.BindInt64(1, ui::PAGE_TRANSITION_CORE_MASK);
  s.BindInt64(2, ui::PAGE_TRANSITION_AUTO_SUBFRAME);
  s.BindInt64(3, ui::PAGE_TRANSITION_MANUAL_SUBFRAME);
  s.BindInt64(4, ui::PAGE_TRANSITION_KEYWORD_GENERATED);

  std::vector<user_data_importer::ImporterURLRow> rows;
  bool succeeded = true;
  while (s.Step() && !cancelled()) {
    GURL url(s.ColumnString(0));
    if (!url.is_valid()) {
      succeeded = false;
      continue;
    }

    user_data_importer::ImporterURLRow row(url);
    row.title = s.ColumnString16(1);
    row.last_visit = base::Time::FromSecondsSinceUnixEpoch(
        chromeTimeToDouble((s.ColumnInt64(2))));
    row.hidden = false;
    row.typed_count = s.ColumnInt(3);
    row.visit_count = s.ColumnInt(4);

    rows.push_back(row);
  }

  if (!s.Succeeded() || cancelled()) {
    return false;
  }
  if (!rows.empty()) {
    bridge_->SetHistoryItems(rows,
                             user_data_importer::VISIT_SOURCE_CHROME_IMPORTED);
  }
  return succeeded;
}

bool ChromeImporter::ImportBookmarks() {
  std::string bookmarks_content;
  base::FilePath bookmarks_path = source_path_.Append(
      base::FilePath::StringType(FILE_PATH_LITERAL("Bookmarks")));
  if (!base::PathExists(bookmarks_path)) {
    return false;
  }
  ScopedCopyFile copy_bookmark_file(bookmarks_path);
  if (!copy_bookmark_file.copy_success()) {
    return false;
  }

  if (!base::ReadFileToString(copy_bookmark_file.copied_file_path(),
                              &bookmarks_content)) {
    return false;
  }
  std::optional<base::DictValue> bookmark_dict = base::JSONReader::ReadDict(
      bookmarks_content, base::JSON_PARSE_CHROMIUM_EXTENSIONS);
  if (!bookmark_dict) {
    return false;
  }

  std::vector<user_data_importer::ImportedBookmarkEntry> bookmarks;
  const base::DictValue* roots = bookmark_dict->FindDict("roots");
  bool succeeded = roots != nullptr;
  bool has_root = false;
  if (roots) {
    for (std::string_view root_name : {"bookmark_bar", "other", "synced"}) {
      const auto* folder = roots->FindDict(root_name);
      if (!folder) {
        if (roots->contains(root_name)) {
          succeeded = false;
        }
        continue;
      }
      has_root = true;
      std::vector<std::u16string> path;
      const auto* name = folder->FindString("name");

      path.push_back(base::UTF8ToUTF16(name ? *name : std::string()));
      succeeded = RecursiveReadBookmarksFolder(
                      folder, path, root_name == "bookmark_bar", &bookmarks) &&
                  succeeded;
    }
  }
  succeeded = succeeded && has_root && !cancelled();
  // Write into profile.
  if (!bookmarks.empty() && !cancelled()) {
    bridge_->AddBookmarks(
        bookmarks, l10n_util::GetStringFUTF16(IDS_IMPORTED_FROM_BOOKMARK_FOLDER,
                                              importer_name_));
  }

  // Import favicons.
  base::FilePath favicons_path = source_path_.Append(
      base::FilePath::StringType(FILE_PATH_LITERAL("Favicons")));
  if (!base::PathExists(favicons_path)) {
    return succeeded;
  }

  ScopedCopyFile copy_favicon_file(favicons_path);
  if (!copy_favicon_file.copy_success()) {
    return succeeded;
  }

  sql::Database db(sql::Database::Tag("Favicons"));
  if (!db.Open(copy_favicon_file.copied_file_path())) {
    return succeeded;
  }

  FaviconMap favicon_map;
  ImportFaviconURLs(&db, &favicon_map);
  // Write favicons into profile.
  if (!favicon_map.empty() && !cancelled()) {
    favicon_base::FaviconUsageDataList favicons;
    LoadFaviconData(&db, favicon_map, &favicons);
    bridge_->SetFavicons(favicons);
  }
  return succeeded && !cancelled();
}

void ChromeImporter::ImportFaviconURLs(sql::Database* db,
                                       FaviconMap* favicon_map) {
  const char query[] = "SELECT icon_id, page_url FROM icon_mapping;";
  sql::Statement s(db->GetUniqueStatement(query));

  while (s.Step() && !cancelled()) {
    int64_t icon_id = s.ColumnInt64(0);
    GURL url = GURL(s.ColumnString(1));
    (*favicon_map)[icon_id].insert(url);
  }
}

void ChromeImporter::LoadFaviconData(
    sql::Database* db,
    const FaviconMap& favicon_map,
    favicon_base::FaviconUsageDataList* favicons) {
  const char query[] =
      "SELECT f.url, fb.image_data "
      "FROM favicons f "
      "JOIN favicon_bitmaps fb "
      "ON f.id = fb.icon_id "
      "WHERE f.id = ?;";
  sql::Statement s(db->GetUniqueStatement(query));

  if (!s.is_valid()) {
    return;
  }

  for (const auto& entry : favicon_map) {
    s.BindInt64(0, entry.first);
    if (s.Step()) {
      favicon_base::FaviconUsageData usage;

      usage.favicon_url = GURL(s.ColumnString(0));
      std::vector<uint8_t> data = s.ColumnBlobAsVector(1);
      std::optional<std::vector<uint8_t>> decoded_data;
      // Skip favicons with invalid URLs, empty data, or that fail to decode.
      // The conditions are nested rather than using `continue` so that every
      // path still reaches `s.Reset(true)` below; skipping the reset would
      // trip a DCHECK when `BindInt64()` is called on the next iteration.
      if (usage.favicon_url.is_valid() && !data.empty() &&
          (decoded_data = importer::ReencodeFavicon(base::span(data)))) {
        usage.urls = entry.second;
        usage.png_data = std::move(decoded_data).value();
        favicons->push_back(usage);
      }
    }
    s.Reset(true);
  }
}

bool ChromeImporter::RecursiveReadBookmarksFolder(
    const base::DictValue* folder,
    const std::vector<std::u16string>& parent_path,
    bool is_in_toolbar,
    std::vector<user_data_importer::ImportedBookmarkEntry>* bookmarks) {
  const base::ListValue* children = folder->FindList("children");
  bool succeeded = children != nullptr;
  if (children) {
    for (const auto& value : *children) {
      if (cancelled()) {
        return false;
      }
      const base::DictValue* dict = value.GetIfDict();
      if (!dict) {
        succeeded = false;
        continue;
      }
      const auto* name_found = dict->FindString("name");
      auto name = base::UTF8ToUTF16(name_found ? *name_found : std::string());
      const auto* type = dict->FindString("type");
      user_data_importer::ImportedBookmarkEntry entry;
      if (type && *type == "folder") {
        // Folders are added implicitly on adding children, so we only
        // explicitly add empty folders.
        const base::ListValue* inner_children = dict->FindList("children");
        if (inner_children && inner_children->empty()) {
          entry.in_toolbar = is_in_toolbar;
          entry.is_folder = true;
          entry.url = GURL();
          entry.path = parent_path;
          entry.title = name;
          entry.creation_time = ReadBookmarkCreationTime(*dict);
          bookmarks->push_back(entry);
        }

        std::vector<std::u16string> path = parent_path;
        path.push_back(name);
        succeeded = RecursiveReadBookmarksFolder(dict, path, is_in_toolbar,
                                                 bookmarks) &&
                    succeeded;
      } else if (type && *type == "url") {
        const auto* url = dict->FindString("url");
        if (!url) {
          succeeded = false;
          continue;
        }
        GURL bookmark_url(*url);
        if (!bookmark_url.is_valid()) {
          succeeded = false;
          continue;
        }
        entry.in_toolbar = is_in_toolbar;
        entry.is_folder = false;
        entry.url = std::move(bookmark_url);
        entry.path = parent_path;
        entry.title = name;
        entry.creation_time = ReadBookmarkCreationTime(*dict);
        bookmarks->push_back(entry);
      } else {
        succeeded = false;
      }
    }
  }
  return succeeded;
}
