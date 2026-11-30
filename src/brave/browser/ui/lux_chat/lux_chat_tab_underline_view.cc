/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/lux_chat/lux_chat_tab_underline_view.h"

#include "base/functional/bind.h"
#include "brave/browser/ui/lux_chat/lux_chat_keyed_service.h"
#include "brave/browser/ui/lux_chat/lux_chat_keyed_service_factory.h"
#include "cc/paint/paint_flags.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/views/tabs/tab.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/web_contents.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/compositor/layer.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/favicon_size.h"

namespace lux_chat {
namespace {

constexpr int kEffectHeight = 2;
constexpr float kCornerRadius = kEffectHeight / 2.0f;
constexpr int kSmallUnderlineWidth = gfx::kFaviconSize;
constexpr int kMinUnderlineWidth = kSmallUnderlineWidth - 4;
constexpr int kMinimumTabWidthThreshold = 42;
constexpr SkColor kUnderlineColor = SkColorSetRGB(138, 180, 248);

}  // namespace

LuxChatTabUnderlineView::LuxChatTabUnderlineView(Profile* profile, Tab* tab)
    : tab_(tab),
      service_(lux_chat::LuxChatKeyedServiceFactory::GetForProfile(profile)) {
  SetVisible(false);
  SetCanProcessEventsWithinSubtree(false);
  SetPaintToLayer();
  layer()->SetFillsBoundsOpaquely(false);

  if (!service_) {
    return;
  }

  context_access_indicator_subscription_ =
      service_->AddContextAccessIndicatorStatusChangedCallback(
          base::BindRepeating(
              &LuxChatTabUnderlineView::OnContextAccessIndicatorChanged,
              base::Unretained(this)));
  shared_tab_subscription_ = service_->AddSharedTabChangedCallback(
      base::BindRepeating(&LuxChatTabUnderlineView::OnSharedTabChanged,
                          base::Unretained(this)));
  UpdateVisibility();
}

LuxChatTabUnderlineView::~LuxChatTabUnderlineView() = default;

void LuxChatTabUnderlineView::UpdateVisibility() {
  const bool should_show = ShouldShow();
  if (GetVisible() == should_show) {
    return;
  }

  SetVisible(should_show);
  SchedulePaint();
}

void LuxChatTabUnderlineView::OnServiceStateChanged() {
  UpdateVisibility();
}

void LuxChatTabUnderlineView::OnContextAccessIndicatorChanged(bool enabled) {
  OnServiceStateChanged();
}

void LuxChatTabUnderlineView::OnSharedTabChanged(
    content::WebContents* web_contents) {
  OnServiceStateChanged();
}

bool LuxChatTabUnderlineView::ShouldShow() const {
  if (!tab_ || !service_) {
    return false;
  }

  auto* tab_interface = tab_->tab_handle().Get();
  if (!tab_interface) {
    return false;
  }

  return service_->IsContextAccessIndicatorShown(tab_interface->GetContents());
}

void LuxChatTabUnderlineView::OnPaint(gfx::Canvas* canvas) {
  int underline_width = width() - tab_->GetInsets().width();
  if (width() < kMinimumTabWidthThreshold) {
    underline_width = kMinUnderlineWidth;
  } else if (underline_width < gfx::kFaviconSize) {
    underline_width = kSmallUnderlineWidth;
  }

  const int underline_x = (width() - underline_width + 1) / 2;
  const gfx::Rect effect_bounds(underline_x, height() - kEffectHeight,
                                underline_width, kEffectHeight);

  cc::PaintFlags flags;
  flags.setAntiAlias(true);
  flags.setStyle(cc::PaintFlags::kFill_Style);
  flags.setColor(kUnderlineColor);
  canvas->DrawRoundRect(gfx::RectF(effect_bounds), kCornerRadius, flags);
}

BEGIN_METADATA(LuxChatTabUnderlineView)
END_METADATA

}  // namespace lux_chat
