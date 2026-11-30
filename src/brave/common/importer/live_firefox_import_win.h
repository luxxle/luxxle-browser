/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_COMMON_IMPORTER_LIVE_FIREFOX_IMPORT_WIN_H_
#define BRAVE_COMMON_IMPORTER_LIVE_FIREFOX_IMPORT_WIN_H_

#include <cstdint>

#include "components/user_data_importer/common/importer_data_types.h"

inline constexpr uint16_t kLiveFirefoxImportItems =
    user_data_importer::FAVORITES | user_data_importer::HISTORY |
    user_data_importer::AUTOFILL_FORM_DATA;

#endif  // BRAVE_COMMON_IMPORTER_LIVE_FIREFOX_IMPORT_WIN_H_
