// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/browser/ui/views/brave_help_bubble/brave_help_bubble_host_view.h"

#include "base/check.h"
#include "extensions/common/constants.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/ui_base_types.h"
#include "ui/compositor/layer.h"
#include "ui/views/bubble/bubble_dialog_delegate_view.h"
#include "ui/views/bubble/bubble_frame_view.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/view_utils.h"

namespace {
constexpr int kWidth = 60;
constexpr int kHeight = 60;

constexpr base::TimeDelta kBubbleAutoClosingIntervalInSec = base::Seconds(15);

}  // namespace

BraveHelpBubbleHostView::BraveHelpBubbleHostView() {
  // Anchor only: Luxxle keeps the help bubble without an animated attention ring.
  // Disable event handling to interact with the underlying element.
  SetCanProcessEventsWithinSubtree(false);
  SetPaintToLayer();
  layer()->SetFillsBoundsOpaquely(false);
  SetSize({kWidth, kHeight});
}

BraveHelpBubbleHostView::~BraveHelpBubbleHostView() = default;

bool BraveHelpBubbleHostView::Show() {
  if (help_bubble_) {
    return false;
  }

  CHECK(tracked_element_ && !text_.empty());

  auto* brave_help_bubble_delegate_view =
      new BraveHelpBubbleDelegateView(this, text_);
  help_bubble_ = views::BubbleDialogDelegateView::CreateBubble(
      brave_help_bubble_delegate_view);
  auto* frame_view = brave_help_bubble_delegate_view->GetBubbleFrameView();
  frame_view->SetDisplayVisibleArrow(true);
  bubble_widget_observation_.Observe(help_bubble_);

  // Observes tracked element and host widget(browser frame) to know this host
  // view's position update timing.
  tracked_view_observation_.Observe(tracked_element_);
  host_widget_observation_.Observe(GetWidget());

  ui::ElementIdentifier id =
      tracked_element_->GetProperty(views::kElementIdentifierKey);
  CHECK(id);
  // Listen activation state to to hide bubble.(ex, hide bubble when button
  // clicked)
  activated_subscription_ =
      ui::ElementTracker::GetElementTracker()->AddElementActivatedCallback(
          id, views::ElementTrackerViews::GetContextForView(tracked_element_),
          base::BindRepeating(
              &BraveHelpBubbleHostView::OnTrackedElementActivated,
              weak_factory_.GetWeakPtr()));

  // With this inactive launching, bubble will be hidden after activated.
  help_bubble_->ShowInactive();

  UpdatePosition();
  SetVisible(true);

  bubble_auto_closing_timer_.Start(
      FROM_HERE, kBubbleAutoClosingIntervalInSec,
      base::BindOnce(&BraveHelpBubbleHostView::Hide,
                     weak_factory_.GetWeakPtr()));

  return true;
}

void BraveHelpBubbleHostView::Hide() {
  if (!help_bubble_) {
    return;
  }

  // Closing bubble will make this host view hidden.
  help_bubble_->CloseWithReason(views::Widget::ClosedReason::kLostFocus);
}

void BraveHelpBubbleHostView::UpdatePosition() {
  CHECK(tracked_element_);
  auto tracked_element_local_center =
      tracked_element_->GetLocalBounds().CenterPoint();
  views::View::ConvertPointToScreen(tracked_element_,
                                    &tracked_element_local_center);
  auto host_view_origin = views::View::ConvertPointFromScreen(
      this->parent(), tracked_element_local_center);
  host_view_origin.Offset(-kWidth / 2, -kHeight / 2);
  SetPosition(host_view_origin);
}

void BraveHelpBubbleHostView::OnViewBoundsChanged(views::View* observed_view) {
  // Update host view position when |tracked_element_| bounds is changed.
  CHECK(tracked_element_ == observed_view);
  UpdatePosition();
}

void BraveHelpBubbleHostView::OnViewIsDeleting(views::View* observed_view) {
  CHECK(tracked_element_ == observed_view);
  tracked_element_ = nullptr;
  tracked_view_observation_.Reset();
}

void BraveHelpBubbleHostView::OnViewVisibilityChanged(
    views::View* observed_view,
    views::View* starting_view,
    bool visible) {
  // Close help bubble when |tracked_element_| gets hidden.
  // It could be in-visible when its ancestor is hidden.
  if (!visible) {
    Hide();
  }
}

void BraveHelpBubbleHostView::OnWidgetBoundsChanged(views::Widget* widget,
                                                    const gfx::Rect&) {
  // Only update host view position when host widget(browser frame)'s bounds is
  // changed.
  if (help_bubble_ == widget) {
    return;
  }

  UpdatePosition();
}

void BraveHelpBubbleHostView::OnWidgetDestroying(views::Widget* widget) {
  if (help_bubble_ == widget) {
    // Hide this host view when bubble is closed.
    help_bubble_ = nullptr;
    bubble_widget_observation_.Reset();
    tracked_view_observation_.Reset();
    text_ = std::string();
    activated_subscription_ = {};
    tracked_element_ = nullptr;

    SetVisible(false);
  }

  host_widget_observation_.Reset();
}

void BraveHelpBubbleHostView::OnWidgetActivationChanged(views::Widget* widget,
                                                        bool active) {
  if (help_bubble_ != widget) {
    return;
  }

  if (active) {
    // Initially, bubble is launched in inactive state.
    // If user activates it explicitely, we don't need to close it by timer.
    // Instead, bubble will be closed when it goes inactive state later.
    bubble_auto_closing_timer_.Stop();
  }
}

void BraveHelpBubbleHostView::OnTrackedElementActivated(
    ui::TrackedElement* element) {
  Hide();
}

BEGIN_METADATA(BraveHelpBubbleHostView)
END_METADATA
