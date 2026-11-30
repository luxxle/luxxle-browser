/* Copyright (c) 2020 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

// Windows install identities for Luxxle.

#ifndef BRAVE_CHROMIUM_SRC_CHROME_INSTALL_STATIC_CHROMIUM_INSTALL_MODES_H_
#define BRAVE_CHROMIUM_SRC_CHROME_INSTALL_STATIC_CHROMIUM_INSTALL_MODES_H_

#include <stdlib.h>

#include <array>

#include "chrome/app/chrome_dll_resource.h"
#include "chrome/common/chrome_icon_resources_win.h"
#include "chrome/install_static/install_constants.h"

namespace install_static {

// Freeze these IDs across releases. UUIDv5 namespace:
// https://luxxle.com/browser/windows/installer
// (11c066ce-1b4c-5c74-a38a-af144043fed4), names <channel>.<field>.
// Stable app/Active Setup IDs match browser_appid in the updater branding.
// Sandbox prefixes are the first six little-endian SHA-256 words of
// https://luxxle.com/browser/windows/sandbox/<channel>.

// The brand-specific company name to be included as a component of the install
// and user data directory paths. May be empty if no such dir is to be used.
inline constexpr wchar_t kCompanyPathName[] = L"Luxxle";

// The brand-specific product name to be included as a component of the install
// and user data directory paths.
#if defined(OFFICIAL_BUILD)
// Luxxle must not share an installation or default profile with Brave.
inline constexpr wchar_t kProductPathName[] = L"Browser";
#else
// If you change this, then you also need to change occurrences of this string
// in mini_installer_constants.cc.
inline constexpr wchar_t kProductPathName[] = L"Luxxle-Browser-Development";
#endif

// The brand-specific safe browsing client name.
inline constexpr char kSafeBrowsingName[] = "chromium";

// Note: This list of indices must be kept in sync with the brand-specific
// resource strings in chrome/installer/util/prebuild/create_string_rc.
enum InstallConstantIndex {
#if defined(OFFICIAL_BUILD)
  STABLE_INDEX,
  BETA_INDEX,
  DEV_INDEX,
  NIGHTLY_INDEX,
#else
  DEVELOPER_INDEX,
#endif
  NUM_INSTALL_MODES,
};

#if defined(OFFICIAL_BUILD)

// This is overriding the upstream value and shouldn't be undef'ed
// CHROMIUM_SRC_NOLINT
#define CHROMIUM_INDEX STABLE_INDEX

// Regarding the install switch, use the same values that are in
// chrome/installer/mini_installer/configuration.cc
// Origin feature selection does not change Luxxle's Windows product identity.
inline constexpr auto kInstallModes = std::to_array<InstallConstants>({
    // The primary install mode for stable Luxxle.
    {
        .size = sizeof(InstallConstants),
        .index = STABLE_INDEX,  // The first mode is for stable/beta/dev.
        .install_switch =
            "",  // No install switch for the primary install mode.
        .install_suffix = L"",  // No suffix for the primary install mode.
        .logo_suffix = L"",     // No logo suffix for the primary install mode.
        .app_guid = L"{CCF75832-7AD9-559B-A164-420AA4E8E1A4}",
        .base_app_name = L"Luxxle",               // A distinct base_app_name.
        .base_app_id = L"Luxxle",                 // A distinct base_app_id.
        .browser_prog_id_prefix = L"LuxxleHTML",  // Browser ProgID prefix.
        .browser_prog_id_description =
            L"Luxxle HTML Document",  // Browser ProgID description.
        .direct_launch_url_scheme = "luxxle-browser",
        .pdf_prog_id_prefix = L"LuxxlePDF",  // PDF ProgID prefix.
        .pdf_prog_id_description =
            L"Luxxle PDF Document",  // PDF ProgID description.
        .active_setup_guid =
            L"{CCF75832-7AD9-559B-A164-420AA4E8E1A4}",  // Active Setup GUID.
        .toast_activator_clsid = {0x6ace268f,
                                  0x51fe,
                                  0x5cce,
                                  {0x9d, 0x3e, 0x00, 0xe5, 0x88, 0x3f, 0x17,
                                   0xaa}},  // Toast activator CLSID.
        .elevator_clsid = {0xfa641314,
                           0x27c3,
                           0x5533,
                           {0xbd, 0x50, 0x8e, 0x74, 0xd6, 0x78, 0x7c,
                            0x12}},  // Elevator CLSID.
        .elevator_iid = {0x731902fa,
                         0x4a49,
                         0x56b6,
                         {0x81, 0x0f, 0x81, 0x60, 0x7f, 0xd7, 0xa4, 0xa6}},
        .default_channel_name = L"",  // The empty string means "stable".
        .channel_strategy = ChannelStrategy::FLOATING,
        .supports_system_level = true,  // Supports system-level installs.
        .supports_set_as_default_browser =
            true,  // Supports in-product set as default browser UX.
        .app_icon_resource_index =
            icon_resources::kApplicationIndex,  // App icon resource index.
        .app_icon_resource_id = IDR_MAINFRAME,  // App icon resource id.
        .sandbox_sid_prefix =
            L"S-1-15-2-4113463285-1228022793-1872706811-222840267-225082545-"
            L"1933152440-",  // App container sid prefix for sandbox.
    },
    // A secondary install mode for Luxxle Beta.
    {
        .size = sizeof(InstallConstants),
        .index = BETA_INDEX,  // The mode for the side-by-side beta channel.
        .install_switch = "chrome-beta",  // Install switch.
        .install_suffix = L"-Beta",       // Install suffix.
        .logo_suffix = L"Beta",           // Logo suffix.
        .app_guid =
            L"{A6334537-7435-5444-B96A-E37343412EBE}",  // A distinct app GUID.
        .base_app_name = L"Luxxle Beta",           // A distinct base_app_name.
        .base_app_id = L"LuxxleBeta",              // A distinct base_app_id.
        .browser_prog_id_prefix = L"LuxxleBHTML",  // Browser ProgID prefix.
        .browser_prog_id_description =
            L"Luxxle Beta HTML Document",  // Browser ProgID description.
        .direct_launch_url_scheme = "luxxle-browser-beta",
        .pdf_prog_id_prefix = L"LuxxleBPDF",  // PDF ProgID prefix.
        .pdf_prog_id_description =
            L"Luxxle Beta PDF Document",  // PDF ProgID description.
        .active_setup_guid =
            L"{A6334537-7435-5444-B96A-E37343412EBE}",  // Active Setup GUID.
        .toast_activator_clsid = {0x43db009f,
                                  0xcf90,
                                  0x5535,
                                  {0x88, 0xa0, 0x06, 0xee, 0xdf, 0x25, 0x91,
                                   0xdc}},  // Toast activator CLSID.
        .elevator_clsid = {0xefbaa7f0,
                           0x7659,
                           0x5f00,
                           {0x88, 0x7b, 0xb1, 0x73, 0x5f, 0x73, 0x37,
                            0x37}},  // Elevator CLSID.
        .elevator_iid = {0x196b14a6,
                         0x6dab,
                         0x5a0f,
                         {0x96, 0xb7, 0x06, 0x44, 0x6a, 0x62, 0x26, 0x24}},
        .default_channel_name = L"beta",  // Forced channel name.
        .channel_strategy = ChannelStrategy::FIXED,
        .supports_system_level = true,  // Supports system-level installs.
        .supports_set_as_default_browser =
            true,  // Supports in-product set as default browser UX.
        .app_icon_resource_index =
            icon_resources::kBetaApplicationIndex,  // App icon resource index.
        .app_icon_resource_id = IDR_X005_BETA,      // App icon resource id.
        .sandbox_sid_prefix =
            L"S-1-15-2-3397410361-4061641238-2376872770-3670727786-2181932933-"
            L"338891890-",  // App container sid prefix for sandbox.
    },
    // A secondary install mode for Luxxle Dev.
    {
        .size = sizeof(InstallConstants),
        .index = DEV_INDEX,  // The mode for the side-by-side dev channel.
        .install_switch = "chrome-dev",  // Install switch.
        .install_suffix = L"-Dev",       // Install suffix.
        .logo_suffix = L"Dev",           // Logo suffix.
        .app_guid =
            L"{6CE46DE7-3D44-5BC6-AA77-C63BD7ABF19D}",  // A distinct app GUID.
        .base_app_name = L"Luxxle Dev",            // A distinct base_app_name.
        .base_app_id = L"LuxxleDev",               // A distinct base_app_id.
        .browser_prog_id_prefix = L"LuxxleDHTML",  // Browser ProgID prefix.
        .browser_prog_id_description =
            L"Luxxle Dev HTML Document",  // Browser ProgID description.
        .direct_launch_url_scheme = "luxxle-browser-dev",
        .pdf_prog_id_prefix = L"LuxxleDPDF",  // PDF ProgID prefix.
        .pdf_prog_id_description =
            L"Luxxle Dev PDF Document",  // PDF ProgID description.
        .active_setup_guid =
            L"{6CE46DE7-3D44-5BC6-AA77-C63BD7ABF19D}",  // Active Setup GUID.
        .toast_activator_clsid = {0xceedc4b5,
                                  0xa106,
                                  0x51b4,
                                  {0x9b, 0x1a, 0xa1, 0x04, 0x95, 0xcf, 0x35,
                                   0x96}},  // Toast activator CLSID.
        .elevator_clsid = {0x85a4c6bb,
                           0x00f0,
                           0x59e7,
                           {0xa5, 0x10, 0xf7, 0x25, 0x8d, 0xac, 0xbf,
                            0x3c}},  // Elevator CLSID.
        .elevator_iid = {0x1aa8b26a,
                         0x943e,
                         0x5dd9,
                         {0x87, 0xd9, 0xa5, 0x31, 0xaa, 0x7e, 0x80, 0xb1}},
        .default_channel_name = L"dev",  // Forced channel name.
        .channel_strategy = ChannelStrategy::FIXED,
        .supports_system_level = true,  // Supports system-level installs.
        .supports_set_as_default_browser =
            true,  // Supports in-product set as default browser UX.
        .app_icon_resource_index =
            icon_resources::kDevApplicationIndex,  // App icon resource index.
        .app_icon_resource_id = IDR_X004_DEV,      // App icon resource id.
        .sandbox_sid_prefix =
            L"S-1-15-2-2788715449-1959749983-1783660027-2169347411-1335913178-"
            L"57073875-",  // App container sid prefix for sandbox.
    },
    // A secondary install mode for Luxxle Nightly.
    {
        .size = sizeof(InstallConstants),
        .index =
            NIGHTLY_INDEX,  // The mode for the side-by-side nightly channel.
        .install_switch = "chrome-sxs",  // Install switch.
        .install_suffix = L"-Nightly",   // Install suffix.
        .logo_suffix = L"Canary",        // Logo suffix.
        .app_guid =
            L"{C0B4D294-E355-5CE7-83B2-7B2F60C3B6C1}",  // A distinct app GUID.
        .base_app_name = L"Luxxle Nightly",       // A distinct base_app_name.
        .base_app_id = L"LuxxleNightly",          // A distinct base_app_id.
        .browser_prog_id_prefix = L"LuxxleSHTM",  // Browser ProgID prefix.
        .browser_prog_id_description =
            L"Luxxle Nightly HTML Document",  // Browser ProgID
                                              // description.
        .direct_launch_url_scheme = "luxxle-browser-nightly",
        .pdf_prog_id_prefix = L"LuxxleSPDF",  // PDF ProgID prefix.
        .pdf_prog_id_description =
            L"Luxxle Nightly PDF Document",  // PDF ProgID description.
        .active_setup_guid =
            L"{C0B4D294-E355-5CE7-83B2-7B2F60C3B6C1}",  // Active Setup GUID.
        .toast_activator_clsid = {0xe3c153cd,
                                  0x2188,
                                  0x5215,
                                  {0x91, 0x39, 0xe7, 0x24, 0x2a, 0x1f, 0xc2,
                                   0xd0}},  // Toast activator CLSID.
        .elevator_clsid = {0xc7bd068d,
                           0xb8fe,
                           0x53d2,
                           {0xbd, 0x71, 0x26, 0xdb, 0x84, 0x75, 0x2b,
                            0xf2}},  // Elevator CLSID.
        .elevator_iid = {0xa5d0edc6,
                         0xa836,
                         0x54b8,
                         {0xac, 0xe4, 0xc8, 0x97, 0x26, 0x92, 0x97, 0x53}},
        .default_channel_name = L"nightly",  // Forced channel name.
        .channel_strategy = ChannelStrategy::FIXED,
        .supports_system_level = true,  // Support system-level installs.
        .supports_set_as_default_browser =
            true,  // Support in-product set as default browser UX.
        .app_icon_resource_index =
            icon_resources::kSxSApplicationIndex,  // App icon resource index.
        .app_icon_resource_id = IDR_SXS,           // App icon resource id.
        .sandbox_sid_prefix =
            L"S-1-15-2-768664511-3690664390-2837428007-2026035520-1386289350-"
            L"210943249-",  // App container sid prefix for sandbox.
    },
});
#else

// CHROMIUM_SRC_NOLINT
#define CHROMIUM_INDEX DEVELOPER_INDEX

inline constexpr auto kInstallModes = std::to_array<InstallConstants>({
    // The primary (and only) install mode for a Luxxle development build.
    {
        .size = sizeof(InstallConstants),
        .index = DEVELOPER_INDEX,  // The one and only mode for developer mode.
        .install_switch =
            "",  // No install switch for the primary install mode.
        .install_suffix =
            L"",  // Empty install_suffix for the primary install mode.
        .logo_suffix = L"",  // No logo suffix for the primary install mode.
        .app_guid =
            L"",  // Development builds do not register for automatic updates.
        .base_app_name = L"Luxxle Development",   // A distinct base_app_name.
        .base_app_id = L"LuxxleDevelopment",      // A distinct base_app_id.
        .browser_prog_id_prefix = L"LuxxleXHTM",  // Browser ProgID prefix.
        .browser_prog_id_description =
            L"Luxxle Development HTML Document",  // Browser ProgID description.
        .direct_launch_url_scheme = "luxxle-browser-development",
        .pdf_prog_id_prefix = L"LuxxleXPDF",  // PDF ProgID prefix.
        .pdf_prog_id_description =
            L"Luxxle Development PDF Document",  // PDF ProgID description.
        .active_setup_guid =
            L"{501DBC88-4B01-5286-AC13-DC3763EB4E79}",  // Active Setup GUID.
        .toast_activator_clsid = {0xa951af8b,
                                  0x3f03,
                                  0x5cd3,
                                  {0xb7, 0x1f, 0x6d, 0x8c, 0x16, 0x84, 0x5a,
                                   0x7a}},  // Toast activator CLSID.
        .elevator_clsid = {0x11597485,
                           0x071a,
                           0x54dd,
                           {0x95, 0x44, 0xce, 0xa7, 0xd5, 0xa1, 0x43,
                            0xea}},  // Elevator CLSID.
        .elevator_iid = {0xd7efcf86,
                         0xf1ea,
                         0x5587,
                         {0xb9, 0x69, 0x1d, 0x7c, 0x96, 0x4f, 0x14, 0x65}},
        .default_channel_name =
            L"",  // Empty default channel name since no update integration.
        .channel_strategy = ChannelStrategy::UNSUPPORTED,
        .supports_system_level = true,  // Supports system-level installs.
        .supports_set_as_default_browser =
            true,  // Supports in-product set as default browser UX.
        .app_icon_resource_index =
            icon_resources::kApplicationIndex,  // App icon resource index.
        .app_icon_resource_id = IDR_MAINFRAME,  // App icon resource id.
        .sandbox_sid_prefix =
            L"S-1-15-2-1872445955-1851842344-1725216185-2625934061-4152148818-"
            L"800331686-",  // App container sid prefix for sandbox.
    },
});
#endif

}  // namespace install_static

#endif  // BRAVE_CHROMIUM_SRC_CHROME_INSTALL_STATIC_CHROMIUM_INSTALL_MODES_H_
