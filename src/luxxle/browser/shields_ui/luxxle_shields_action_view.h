// Copyright 2026 Luxxle Inc. All rights reserved.
// Copied from brave/browser/ui/views/brave_actions/brave_shields_action_view.h
// with minimal changes for Luxxle (no badge image source, no l10n strings).

#ifndef LUXXLE_BROWSER_SHIELDS_UI_LUXXLE_SHIELDS_ACTION_VIEW_H_
#define LUXXLE_BROWSER_SHIELDS_UI_LUXXLE_SHIELDS_ACTION_VIEW_H_

#include <memory>
#include <optional>

#include "base/memory/raw_ptr.h"
#include "base/memory/raw_ref.h"
#include "brave/browser/brave_shields/brave_shields_tab_helper.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "chrome/browser/ui/views/bubble/webui_bubble_manager.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/controls/button/label_button.h"
#include "url/gurl.h"

class BrowserWindowInterface;
class Profile;
class TabStripModel;

namespace views {
class MenuButtonController;
}

// Copied from Brave's BraveShieldsActionView.
// Changes from Brave original:
// - Uses simple vector icon instead of BraveIconWithBadgeImageSource
// - Uses hardcoded strings instead of l10n IDS_BRAVE_SHIELDS
class LuxxleShieldsActionView
    : public views::LabelButton,
      public brave_shields::BraveShieldsTabHelper::Observer,
      public TabStripModelObserver {
  METADATA_HEADER(LuxxleShieldsActionView, views::LabelButton)
 public:
  explicit LuxxleShieldsActionView(
      BrowserWindowInterface* browser_window_interface);
  LuxxleShieldsActionView(const LuxxleShieldsActionView&) = delete;
  LuxxleShieldsActionView& operator=(const LuxxleShieldsActionView&) = delete;
  ~LuxxleShieldsActionView() override;

  void Init();
  void Update();
  views::Widget* GetBubbleWidget();

  // views::LabelButton:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override;
  std::unique_ptr<views::LabelButtonBorder> CreateDefaultBorder()
      const override;
  std::u16string GetRenderedTooltipText(const gfx::Point& p) const override;
  void OnThemeChanged() override;

 private:
  void ButtonPressed(BrowserWindowInterface* browser_window_interface);
  bool ShouldShowBubble(content::WebContents* web_contents);
  void UpdateIconState();
  void ShowBubble(GURL webui_url);
  gfx::ImageSkia GetIconImage(bool is_enabled);

  // brave_shields::BraveShieldsTabHelper::Observer
  void OnResourcesChanged() override;
  void OnShieldsEnabledChanged() override;

  // TabStripModelObserver
  void OnTabStripModelChanged(
      TabStripModel* tab_strip_model,
      const TabStripModelChange& change,
      const TabStripSelectionChange& selection) override;

  raw_ptr<BrowserWindowInterface> browser_window_interface_ = nullptr;
  raw_ptr<views::MenuButtonController> menu_button_controller_ = nullptr;
  raw_ref<Profile> profile_;
  raw_ref<TabStripModel> tab_strip_model_;
  std::unique_ptr<WebUIBubbleManager> webui_bubble_manager_;
  std::optional<GURL> last_webui_url_;
};

#endif  // LUXXLE_BROWSER_SHIELDS_UI_LUXXLE_SHIELDS_ACTION_VIEW_H_
