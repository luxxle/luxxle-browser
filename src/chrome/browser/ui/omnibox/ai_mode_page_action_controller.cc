// Copyright 2025 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/omnibox/ai_mode_page_action_controller.h"

#include "base/check.h"
#include "base/feature_list.h"
#include "base/metrics/histogram_functions.h"
#include "base/types/to_address.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/actions/chrome_action_id.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/layout_constants.h"
#include "chrome/browser/ui/location_bar/location_bar.h"
#include "chrome/browser/ui/omnibox/omnibox_controller.h"
#include "chrome/browser/ui/omnibox/omnibox_edit_model.h"
#include "chrome/browser/ui/omnibox/omnibox_next_features.h"
#include "chrome/browser/ui/page_action/page_action_controller.h"
#include "chrome/browser/ui/page_action/page_action_icon_type.h"
#include "chrome/browser/ui/page_action/page_action_observer.h"
#include "chrome/browser/ui/search/omnibox_utils.h"
#include "chrome/browser/ui/tabs/public/tab_features.h"
#include "components/omnibox/browser/autocomplete_match.h"
#include "components/omnibox/browser/autocomplete_result.h"
#include "components/omnibox/browser/omnibox_triggered_feature_service.h"
#include "components/omnibox/browser/page_classification_functions.h"
#include "components/omnibox/browser/vector_icons.h"
#include "components/omnibox/common/omnibox_features.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/web_contents.h"
#include "third_party/metrics_proto/omnibox_event.pb.h"
#include "ui/base/models/image_model.h"
#include "ui/base/ui_base_features.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/image/image.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/image/image_skia_operations.h"
#include "ui/gfx/paint_vector_icon.h"
#include "ui/views/focus/focus_manager.h"
#include "ui/views/view.h"
#include "url/gurl.h"

namespace {

const char kIconSourceHistogram[] = "Omnibox.AiModePageAction.IconSource";

page_actions::PageActionController* GetPageActionController(
    BrowserWindowInterface& bwi) {
  tabs::TabInterface* tab_interface = bwi.GetActiveTabInterface();
  if (!tab_interface || !tab_interface->GetTabFeatures()) {
    return nullptr;
  }

  return tab_interface->GetTabFeatures()->page_action_controller();
}

}  // namespace

namespace omnibox {

DEFINE_USER_DATA(AiModePageActionController);

AiModePageActionController::AiModePageActionController(
    BrowserWindowInterface& bwi,
    Profile& profile,
    LocationBar& location_bar)
    : page_actions::PageActionObserver(kActionAiMode),
      bwi_(bwi),
      profile_(profile),
      location_bar_(location_bar),
      scoped_data_(bwi.GetUnownedUserDataHost(), *this) {
  if (auto* omnibox_controller = location_bar.GetOmniboxController()) {
    omnibox_edit_model_observation_.Observe(omnibox_controller->edit_model());
  }
}

AiModePageActionController::~AiModePageActionController() = default;

void AiModePageActionController::OnContentsChanged() {
  UpdatePageAction();
}

void AiModePageActionController::UpdatePageAction() {
  page_actions::PageActionController* page_action_controller =
      GetPageActionController(*bwi_);
  if (!page_action_controller) {
    return;
  }

  // Register as observer for first time or update for tab change.
  RegisterAsPageActionObserver(*page_action_controller);

  const bool is_visible =
      ShouldShowPageAction(base::to_address(profile_), *location_bar_);

  if (is_visible) {
    NotifyOmniboxTriggeredFeatureService(
        *location_bar_->GetOmniboxController());
  }
  UpdatePageActionUi(is_visible);
}

// static
AiModePageActionController* AiModePageActionController::From(
    BrowserWindowInterface* bwi) {
  return bwi ? Get(bwi->GetUnownedUserDataHost()) : nullptr;
}

// static
void AiModePageActionController::OpenAiMode(
    OmniboxController& omnibox_controller,
    bool /*via_keyboard*/) {
  omnibox_controller.edit_model()->EnterLuxChatMode();
}

// static
void AiModePageActionController::NotifyOmniboxTriggeredFeatureService(
    const OmniboxController& omnibox_controller) {
  const auto* client = omnibox_controller.autocomplete_controller()
                           ->autocomplete_provider_client();
  auto* triggered_feature_service = client->GetOmniboxTriggeredFeatureService();
  triggered_feature_service->FeatureTriggered(
      ::metrics::OmniboxEventProto_Feature::
          OmniboxEventProto_Feature_AIM_PAGE_ACTION_OMNIBOX_ENTRYPOINT);
}

// static
bool AiModePageActionController::ShouldShowPageAction(
    Profile* profile,
    LocationBar& location_bar) {
  // LuxChat has a single persistent entry point in the tab strip. Keep the
  // omnibox command available, but do not duplicate the assistant button here.
  return false;
}

void AiModePageActionController::OnPageActionIconShown(
    const page_actions::PageActionState& page_action) {
  CHECK_EQ(page_action.action_id, kActionAiMode, base::NotFatalUntil::M162);
  is_visible_ = true;
}

void AiModePageActionController::OnPageActionIconHidden(
    const page_actions::PageActionState& page_action) {
  CHECK_EQ(page_action.action_id, kActionAiMode, base::NotFatalUntil::M162);
  is_visible_ = false;
}

void AiModePageActionController::UpdatePageActionUi(bool is_visible) {
  if (!is_visible) {
    Hide(IconSource::kInvisible);
    return;
  }

  auto* controller = GetPageActionController(*bwi_);
  CHECK(controller);
  controller->OverrideText(kActionAiMode, u"Ask LuxChat");
  controller->OverrideTooltip(kActionAiMode, u"Ask LuxChat");
  controller->OverrideAccessibleName(kActionAiMode, u"Ask LuxChat");
  controller->OverrideImage(
      kActionAiMode,
      ui::ImageModel::FromVectorIcon(
          omnibox::kLuxChatSparkleIcon, kColorOmniboxResultsIcon,
          GetLayoutConstant(LayoutConstant::kLocationBarChipIconSize)));
  controller->Show(kActionAiMode);
  controller->ShowSuggestionChip(kActionAiMode, {.should_animate = false});
}

void AiModePageActionController::Hide(IconSource source) {
  base::UmaHistogramEnumeration(kIconSourceHistogram, source);
  if (page_actions::PageActionController* page_action_controller =
          GetPageActionController(*bwi_)) {
    page_action_controller->HideSuggestionChip(kActionAiMode);
    page_action_controller->Hide(kActionAiMode);
  }
}

}  // namespace omnibox
