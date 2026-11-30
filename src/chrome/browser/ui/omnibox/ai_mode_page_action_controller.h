// Copyright 2025 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_OMNIBOX_AI_MODE_PAGE_ACTION_CONTROLLER_H_
#define CHROME_BROWSER_UI_OMNIBOX_AI_MODE_PAGE_ACTION_CONTROLLER_H_

#include "base/memory/raw_ref.h"
#include "base/scoped_observation.h"
#include "base/time/time.h"
#include "chrome/browser/ui/omnibox/omnibox_edit_model.h"
#include "chrome/browser/ui/page_action/page_action_observer.h"
#include "ui/base/unowned_user_data/scoped_unowned_user_data.h"

class BrowserWindowInterface;
class LocationBar;
class OmniboxController;
class Profile;

namespace omnibox {

// Controller for the AI mode page action icon. This class is responsible for
// deciding whether the AI mode icon should be shown in the omnibox.
class AiModePageActionController : public OmniboxEditModel::Observer,
                                   public page_actions::PageActionObserver {
 public:
  DECLARE_USER_DATA(AiModePageActionController);
  AiModePageActionController(BrowserWindowInterface& bwi,
                             Profile& profile,
                             LocationBar& location_bar);

  ~AiModePageActionController() override;
  AiModePageActionController(const AiModePageActionController&) = delete;
  AiModePageActionController& operator=(const AiModePageActionController&) =
      delete;

  // OmniboxEditModel::Observer:
  void OnSelectionChanged(OmniboxPopupSelection old_selection,
                          OmniboxPopupSelection new_selection) override {}
  void OnMatchIconUpdated(size_t index) override {}
  void OnContentsChanged() override;
  void OnCharTyped(base::TimeTicks timestamp) override {}

  // Determines whether the AI mode page action should be shown and updates
  // its visibility.
  void UpdatePageAction();

  // Unowned user data.
  static AiModePageActionController* From(BrowserWindowInterface* bwi);

  // Enters LuxChat mode in the omnibox.
  static void OpenAiMode(OmniboxController& omnibox_controller,
                         bool via_keyboard);

  // Notifies the OmniboxTriggeredFeatureService that the AI mode entrypoint has
  // been triggered.
  static void NotifyOmniboxTriggeredFeatureService(
      const OmniboxController& omnibox_controller);

  // Evaluates whether AI mode page action should be shown.
  static bool ShouldShowPageAction(Profile* profile, LocationBar& location_bar);

  // Returns whether AI mode page action is presently shown.
  bool IsVisible() const { return is_visible_; }

  // PageActionObserver:
  void OnPageActionIconShown(
      const page_actions::PageActionState& page_action) override;
  void OnPageActionIconHidden(
      const page_actions::PageActionState& page_action) override;

 private:
  // These values are persisted to logs. Entries should not be renumbered and
  // numeric values should never be reused.
  // LINT.IfChange(AiModePageActionIconSource)
  enum class IconSource {
    // The page action was not shown.
    kInvisible = 0,
    // A built-in vector icon was used.
    kVectorIcon = 1,
    // The icon was loaded from omnibox's in-memory `FaviconCache`.
    kMemoryFaviconCache = 2,
    // The icon was loaded from the on-disk DB cache via `FaviconService`.
    kDiskDbFaviconCache = 3,
    // The icon was loaded from a network request via `BitmapFetcherService`.
    kNetworkFetch = 4,
    // The icon failed to load.
    kFailedIcon = 5,
    kMaxValue = kFailedIcon,
  };
  // LINT.ThenChange(//tools/metrics/histograms/metadata/omnibox/enums.xml:AiModePageActionIconSource)

  void UpdatePageActionUi(bool is_visible);
  void Hide(IconSource source);

  const raw_ref<BrowserWindowInterface> bwi_;
  const raw_ref<Profile> profile_;
  const raw_ref<LocationBar> location_bar_;

  ui::ScopedUnownedUserData<AiModePageActionController> scoped_data_;

  base::ScopedObservation<OmniboxEditModel, OmniboxEditModel::Observer>
      omnibox_edit_model_observation_{this};

  bool is_visible_ = false;
};

}  // namespace omnibox

#endif  // CHROME_BROWSER_UI_OMNIBOX_AI_MODE_PAGE_ACTION_CONTROLLER_H_
