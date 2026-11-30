/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_CHROMIUM_SRC_UI_ACCESSIBILITY_PLATFORM_BROWSER_ACCESSIBILITY_WIN_H_
#define BRAVE_CHROMIUM_SRC_UI_ACCESSIBILITY_PLATFORM_BROWSER_ACCESSIBILITY_WIN_H_

#include "ui/accessibility/platform/browser_accessibility.h"
#include "ui/accessibility/platform/browser_accessibility_com_win.h"

#define CanFireEvents()           \
  CanFireEvents() const override; \
  bool IsLeaf()
#include <ui/accessibility/platform/browser_accessibility_win.h>
#undef CanFireEvents

#endif  // BRAVE_CHROMIUM_SRC_UI_ACCESSIBILITY_PLATFORM_BROWSER_ACCESSIBILITY_WIN_H_
