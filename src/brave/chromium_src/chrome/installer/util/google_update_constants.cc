/* Copyright (c) 2021 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "chrome/installer/util/google_update_constants.h"

#define kChromeUpgradeCode kChromeUpgradeCode_Unused
#define kGoogleUpdateUpgradeCode kGoogleUpdateUpgradeCode_Unused
#define kGoogleUpdateSetupExe kGoogleUpdateSetupExe_Unused
#define kRegPathClients kRegPathClients_Unused
#define kRegPathClientState kRegPathClientState_Unused
#define kRegPathClientStateMedium kRegPathClientStateMedium_Unused
#define kRegPathGoogleUpdate kRegPathGoogleUpdate_Unused

#include <chrome/installer/util/google_update_constants.cc>

#undef kChromeUpgradeCode
#undef kGoogleUpdateUpgradeCode
#undef kGoogleUpdateSetupExe
#undef kRegPathClients
#undef kRegPathClientState
#undef kRegPathClientStateMedium
#undef kRegPathGoogleUpdate

namespace google_update {

// kChromeUpgradeCode is browser-specific to allow side-by-side installation.
const wchar_t kChromeUpgradeCode[] = L"{CCF75832-7AD9-559B-A164-420AA4E8E1A4}";

// Match the legacy compatibility identity in luxxle_windows_branding.gni.
const wchar_t kGoogleUpdateUpgradeCode[] =
    L"{1EF0D3F9-5240-55E4-8D21-28EFC11C1026}";
const wchar_t kGoogleUpdateSetupExe[] = L"LuxxleUpdateSetup.exe";
const wchar_t kRegPathClients[] = L"Software\\Luxxle\\Update\\Clients";
const wchar_t kRegPathClientState[] = L"Software\\Luxxle\\Update\\ClientState";
const wchar_t kRegPathClientStateMedium[] =
    L"Software\\Luxxle\\Update\\ClientStateMedium";
const wchar_t kRegPathGoogleUpdate[] = L"Software\\Luxxle\\Update";

}  // namespace google_update
