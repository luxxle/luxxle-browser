/* Copyright (c) 2024 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "build/branding_buildflags.h"

namespace chrome_launcher_support {
namespace {

// Luxxle Update registry settings.
#if defined(OFFICIAL_BUILD)
const wchar_t kUpdateClientStateRegKey[] = L"Software\\Luxxle\\Update\\ClientState";
const wchar_t kUpdateClientsRegKey[] = L"Software\\Luxxle\\Update\\Clients";

// Copied from brave/chromium_src/chrome/install_static/chromium_install_modes.h
const wchar_t kBrowserAppGuid[] = L"{CCF75832-7AD9-559B-A164-420AA4E8E1A4}";
const wchar_t kSxSBrowserAppGuid[] = L"{C0B4D294-E355-5CE7-83B2-7B2F60C3B6C1}";
#else
const wchar_t kInstallationRegKey[] = L"Software\\Luxxle-Browser-Development";
#endif

// Copied from util_constants.cc.
const wchar_t kChromeExe[] = L"luxxle.exe";

}  // namespace
}  // namespace chrome_launcher_support

// Official Luxxle uses upstream's registered-app lookup, including version
// checks under Clients. Development builds retain the unregistered lookup.
#if defined(OFFICIAL_BUILD) && !BUILDFLAG(GOOGLE_CHROME_BRANDING)
#undef BUILDFLAG_INTERNAL_GOOGLE_CHROME_BRANDING
#define BUILDFLAG_INTERNAL_GOOGLE_CHROME_BRANDING() (1)
#define LUXXLE_RESTORE_LAUNCHER_BRANDING
#endif

#include <chrome/installer/launcher_support/chrome_launcher_support.cc>

#if defined(LUXXLE_RESTORE_LAUNCHER_BRANDING)
#undef BUILDFLAG_INTERNAL_GOOGLE_CHROME_BRANDING
#define BUILDFLAG_INTERNAL_GOOGLE_CHROME_BRANDING() (0)
#undef LUXXLE_RESTORE_LAUNCHER_BRANDING
#endif
