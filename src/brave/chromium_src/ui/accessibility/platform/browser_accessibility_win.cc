/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "ui/accessibility/platform/browser_accessibility_win.h"

#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/accessibility/ax_node.h"

#include <ui/accessibility/platform/browser_accessibility_win.cc>

namespace ui {

bool BrowserAccessibilityWin::IsLeaf() const {
  // UIA can retain a button provider after the view becomes hidden. The base
  // button shortcut queries unignored children, which is invalid on that node.
  if (IsIgnored() && GetRole() == ax::mojom::Role::kButton) {
    return node()->IsLeaf();
  }
  return BrowserAccessibility::IsLeaf();
}

}  // namespace ui
