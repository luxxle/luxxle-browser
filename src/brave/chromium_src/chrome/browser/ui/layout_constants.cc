/* Copyright (c) 2018 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "chrome/browser/ui/layout_constants.h"

#include <algorithm>
#include <optional>

#include "brave/browser/ui/tabs/brave_tab_prefs.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/ui/tabs/features.h"
#include "components/prefs/pref_service.h"
#include "ui/base/pointer/touch_ui_controller.h"
#include "ui/gfx/geometry/insets.h"

namespace {

using tabs::HorizontalTabsUpdateEnabled;
using tabs::UseCompactHorizontalTabs;

std::optional<gfx::Insets> GetBraveLayoutInsets(LayoutInset inset) {
  const bool touch_ui = ui::TouchUiController::Get()->touch_ui();
  switch (inset) {
    case AVATAR_CHIP_PADDING:
      return touch_ui ? gfx::Insets::VH(8, 12) : gfx::Insets::TLBR(4, 8, 4, 8);
    case LOCATION_BAR_PAGE_INFO_ICON_PADDING:
      return touch_ui ? gfx::Insets::VH(5, 10) : gfx::Insets::VH(4, 4);
    case LOCATION_BAR_PAGE_ACTION_ICON_PADDING:
      return touch_ui ? gfx::Insets::VH(5, 10) : gfx::Insets::VH(2, 2);
    case TOOLBAR_BUTTON:
      return gfx::Insets(touch_ui ? 12 : 7);
    case TOOLBAR_INTERIOR_MARGIN:
      return touch_ui ? gfx::Insets::VH(4, 0) : gfx::Insets::VH(6, 5);
    default:
      break;
  }
  return std::nullopt;
}

// Returns a |nullopt| if the UI color is not handled by Brave.
std::optional<int> GetBraveLayoutConstant(LayoutConstant constant) {
  const bool touch = ui::TouchUiController::Get()->touch_ui();
  switch (constant) {
    case LayoutConstant::kTabHeight: {
      if (HorizontalTabsUpdateEnabled()) {
        return tabs::GetHorizontalTabHeight();
      }
      return std::nullopt;
    }
    case LayoutConstant::kTabStripHeight: {
      if (HorizontalTabsUpdateEnabled()) {
        return tabs::GetHorizontalTabStripHeight() +
               GetLayoutConstant(LayoutConstant::kTabstripToolbarOverlap);
      }
      return std::nullopt;
    }
    case LayoutConstant::kTabStripPadding: {
      if (HorizontalTabsUpdateEnabled()) {
        return tabs::GetHorizontalTabVerticalSpacing();
      }
      return std::nullopt;
    }
    case LayoutConstant::kTabstripToolbarOverlap: {
      // Upstream extends tabs 1px into the toolbar to hide a fractional-scale
      // gap at the tab/toolbar seam. Brave's tabs are free-floating pills with
      // a deliberate gap below them, so there is no seam and no need for an
      // overlap.
      if (HorizontalTabsUpdateEnabled()) {
        return 0;
      }
      return std::nullopt;
    }
    case LayoutConstant::kLocationBarChildCornerRadius:
      return 12;
    case LayoutConstant::kLocationBarChipPadding:
      return UseCompactHorizontalTabs() ? 4 : 6;
    case LayoutConstant::kTabSeparatorHeight: {
      return touch ? 24 : 20;
    }
    case LayoutConstant::kToolbarButtonHeight: {
      return touch ? 48 : 34;
    }
    case LayoutConstant::kToolbarCornerRadius:
      return 8;

    case LayoutConstant::kLocationBarHeight:
      return touch ? 36 : 34;
    case LayoutConstant::kLocationBarTrailingIconSize:
      return 20;
    case LayoutConstant::kLocationBarIconSize:
      return 16;
    case LayoutConstant::kLocationBarElementPadding:
      return touch ? 3 : 2;
    case LayoutConstant::kLocationBarPageInfoIconVerticalPadding:
      return touch ? 3 : 5;
    case LayoutConstant::kLocationBarTrailingDecorationEdgePadding:
      return touch ? 3 : 12;
    default:
      break;
  }
  return std::nullopt;
}

}  // namespace

// Forward declaration
gfx::Insets GetLayoutInsets_ChromiumImpl(LayoutInset inset);

#define LayoutInset LayoutInset inset) {           \
    const std::optional<gfx::Insets> braveOption = \
        GetBraveLayoutInsets(inset);               \
    if (braveOption) {                             \
      return braveOption.value();                  \
    }                                              \
                                                   \
    return GetLayoutInsets_ChromiumImpl(inset);    \
  }                                                \
                                                   \
  gfx::Insets GetLayoutInsets_ChromiumImpl(LayoutInset

// Use our own version of GetLayoutConstant to include Brave values.
#define GetLayoutConstant GetLayoutConstant_ChromiumImpl
#include <chrome/browser/ui/layout_constants.cc>
#undef GetLayoutConstant
#undef LayoutInset

int GetLayoutConstant(LayoutConstant constant) {
  const std::optional<int> brave_option = GetBraveLayoutConstant(constant);
  if (brave_option) {
    return brave_option.value();
  }
  return GetLayoutConstant_ChromiumImpl(constant);
}

namespace tabs {

int GetHorizontalTabHeight() {
  return UseCompactHorizontalTabs() ? 26 : 32;
}

int GetHorizontalTabVerticalSpacing() {
  return UseCompactHorizontalTabs() ? 2 : 4;
}

int GetHorizontalTabStripHeight() {
  return GetHorizontalTabHeight() + (GetHorizontalTabVerticalSpacing() * 2);
}

int GetHorizontalTabPadding() {
  return UseCompactHorizontalTabs() ? 4 : 8;
}

int GetTabGroupTitleVerticalInset() {
  return std::max(0, (GetHorizontalTabHeight() - kTabGroupLineHeight) / 2);
}

int GetTabGroupTitleHorizontalInset() {
  return UseCompactHorizontalTabs() ? 6 : 10;
}

int GetDragHandleExtensionHeight() {
  return UseCompactHorizontalTabs() ? 2 : 4;
}

bool UseCompactHorizontalTabs() {
  if (ui::TouchUiController::Get()->touch_ui()) {
    return false;
  }
  if (g_browser_process && g_browser_process->local_state()) {
    return g_browser_process->local_state()->GetBoolean(
        brave_tabs::kCompactHorizontalTabs);
  }
  return false;
}

}  // namespace tabs
