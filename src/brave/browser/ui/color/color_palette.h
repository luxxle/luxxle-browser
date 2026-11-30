/* Copyright (c) 2022 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_COLOR_COLOR_PALETTE_H_
#define BRAVE_BROWSER_UI_COLOR_COLOR_PALETTE_H_

#include "third_party/skia/include/core/SkColor.h"

// Although most of colors are only used at brave_color_mixer.cc,
// test also needs some colors. So, defined all here.
inline constexpr SkColor kPrivateColorForTest = SkColorSetRGB(0xFF, 0x00, 0x00);
inline constexpr SkColor kLightColorForTest = SkColorSetRGB(0xFF, 0xFF, 0xFF);
inline constexpr SkColor kDarkColorForTest = SkColorSetRGB(0x11, 0x11, 0x11);
inline constexpr SkColor kDarkerColorForTest = SkColorSetRGB(0x00, 0x00, 0x00);

inline constexpr SkColor kPrivateFrame = SkColorSetRGB(0x25, 0x25, 0x25);

inline constexpr SkColor kBraveNewTabBackgroundDark =
    SkColorSetRGB(0x33, 0x36, 0x39);
inline constexpr SkColor kBraveNewTabBackgroundLight =
    SkColorSetRGB(0x6B, 0x70, 0x84);

inline constexpr SkAlpha kBraveDisabledControlAlpha = 0x66;  // 40%

inline constexpr SkColor kLuxxleWhite = SkColorSetRGB(0xFF, 0xFF, 0xFF);
inline constexpr SkColor kLuxxleOffWhite = SkColorSetRGB(0xF8, 0xF8, 0xFA);
inline constexpr SkColor kLuxxleSystemLightGrey =
    SkColorSetRGB(0xEB, 0xEB, 0xEB);
inline constexpr SkColor kLuxxleSystemGrey =
    SkColorSetRGB(0xCC, 0xCC, 0xCC);
inline constexpr SkColor kLuxxleLighterGrey =
    SkColorSetRGB(0x54, 0x54, 0x54);
inline constexpr SkColor kLuxxleLightGrey = SkColorSetRGB(0x66, 0x66, 0x66);
inline constexpr SkColor kLuxxleLightMiddleGrey =
    SkColorSetRGB(0xA9, 0xA9, 0xA9);
inline constexpr SkColor kLuxxleLightMiddleGreyAccent =
    SkColorSetRGB(0xCB, 0xCB, 0xCB);
inline constexpr SkColor kLuxxleMiddleGrey =
    SkColorSetRGB(0x6B, 0x6C, 0x71);
inline constexpr SkColor kLuxxleDarkLightGrey =
    SkColorSetRGB(0x5F, 0x5F, 0x5F);
inline constexpr SkColor kLuxxleDarkGrey = SkColorSetRGB(0x3F, 0x3F, 0x3F);
inline constexpr SkColor kLuxxleLightestBlack =
    SkColorSetRGB(0x32, 0x32, 0x32);
inline constexpr SkColor kLuxxleLightBlack =
    SkColorSetRGB(0x1E, 0x1E, 0x1E);
inline constexpr SkColor kLuxxleBlack = SkColorSetRGB(0x25, 0x25, 0x25);
inline constexpr SkColor kLuxxleDarkBlack = SkColorSetRGB(0x21, 0x21, 0x21);
inline constexpr SkColor kLuxxleTrueBlack = SkColorSetRGB(0x00, 0x00, 0x00);
inline constexpr SkColor kLuxxleBlue = SkColorSetRGB(0x00, 0x00, 0xAD);
inline constexpr SkColor kLuxxleBlueOnDark =
    SkColorSetRGB(0x4D, 0x7D, 0xFF);
inline constexpr SkColor kLuxxleTorPurpleOnDark =
    SkColorSetRGB(0xB7, 0x9C, 0xFF);

#endif  // BRAVE_BROWSER_UI_COLOR_COLOR_PALETTE_H_
