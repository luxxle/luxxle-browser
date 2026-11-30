/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_UTILITY_IMPORTER_FIREFOX_DATABASE_SNAPSHOT_WIN_H_
#define BRAVE_UTILITY_IMPORTER_FIREFOX_DATABASE_SNAPSHOT_WIN_H_

namespace base {
class FilePath;
}

bool SnapshotFirefoxDatabase(const base::FilePath& source,
                             const base::FilePath& destination);

#endif  // BRAVE_UTILITY_IMPORTER_FIREFOX_DATABASE_SNAPSHOT_WIN_H_
