/* Copyright (c) 2018 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "chrome/installer/mini_installer/appid.h"

namespace google_update {

#if defined(OFFICIAL_BUILD)
// Keep these channel IDs aligned with chromium_install_modes.h and the updater.
const wchar_t kAppGuid[] = L"{CCF75832-7AD9-559B-A164-420AA4E8E1A4}";
const wchar_t kBetaAppGuid[] = L"{A6334537-7435-5444-B96A-E37343412EBE}";
const wchar_t kDevAppGuid[] = L"{6CE46DE7-3D44-5BC6-AA77-C63BD7ABF19D}";
const wchar_t kSxSAppGuid[] = L"{C0B4D294-E355-5CE7-83B2-7B2F60C3B6C1}";
#else
const wchar_t kAppGuid[] = L"";
#endif

}  // namespace google_update
