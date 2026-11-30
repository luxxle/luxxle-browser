/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/utility/importer/firefox_database_snapshot_win.h"

#include <memory>

#include "base/files/file_path.h"
#include "sql/initialization.h"
#include "third_party/sqlite/sqlite3.h"

namespace {

using Connection = std::unique_ptr<sqlite3, decltype(&sqlite3_close)>;

Connection OpenDatabase(const base::FilePath& path, int flags) {
  sqlite3* handle = nullptr;
  int result = sqlite3_open_v2(path.AsUTF8Unsafe().c_str(), &handle, flags,
                               /*zVfs=*/nullptr);
  Connection db(handle, sqlite3_close);
  if (result != SQLITE_OK) {
    db.reset();
  }
  return db;
}

}  // namespace

bool SnapshotFirefoxDatabase(const base::FilePath& source,
                             const base::FilePath& destination) {
  sql::EnsureSqliteInitialized();
  auto reader = OpenDatabase(source, SQLITE_OPEN_READONLY);
  if (!reader || sqlite3_exec(reader.get(), "PRAGMA locking_mode=NORMAL",
                              nullptr, nullptr, nullptr) != SQLITE_OK) {
    return false;
  }

  auto writer = OpenDatabase(destination,
                             SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE);
  if (!writer) {
    return false;
  }

  // The online backup reads one committed view, including pages in Firefox's
  // WAL. A file copy can miss recent bookmarks or span two transactions.
  sqlite3_busy_timeout(reader.get(), 1500);
  sqlite3_backup* backup =
      sqlite3_backup_init(writer.get(), "main", reader.get(), "main");
  if (!backup) {
    return false;
  }
  int result = sqlite3_backup_step(backup, -1);
  int finished = sqlite3_backup_finish(backup);
  return result == SQLITE_DONE && finished == SQLITE_OK;
}
