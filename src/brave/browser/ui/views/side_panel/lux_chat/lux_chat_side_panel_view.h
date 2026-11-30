/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_VIEWS_SIDE_PANEL_LUX_CHAT_LUX_CHAT_SIDE_PANEL_VIEW_H_
#define BRAVE_BROWSER_UI_VIEWS_SIDE_PANEL_LUX_CHAT_LUX_CHAT_SIDE_PANEL_VIEW_H_

#include <memory>
#include <cstdint>
#include <string>

#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "ui/base/window_open_disposition.h"
#include "ui/views/controls/webview/webview.h"

class Profile;
class SidePanelEntryScope;
class GURL;

namespace lux_chat {
class LuxChatKeyedService;
}  // namespace lux_chat

namespace blink::mojom {
class WindowFeatures;
}  // namespace blink::mojom

namespace content {
class NavigationHandle;
class RenderFrameHost;
class WebContents;
struct Referrer;
struct OpenURLParams;
}  // namespace content

class LuxChatSidePanelView : public views::WebView {
  METADATA_HEADER(LuxChatSidePanelView, views::WebView)

 public:
  static std::unique_ptr<views::View> CreateView(
      Profile* profile,
      content::WebContents* source_web_contents,
      SidePanelEntryScope& scope);

  LuxChatSidePanelView(Profile* profile,
                       content::WebContents* source_web_contents);
  LuxChatSidePanelView(const LuxChatSidePanelView&) = delete;
  LuxChatSidePanelView& operator=(const LuxChatSidePanelView&) = delete;
  ~LuxChatSidePanelView() override;

  // views::WebView:
  void OnThemeChanged() override;
  void ViewHierarchyChanged(
      const views::ViewHierarchyChangedDetails& details) override;
  void VisibilityChanged(views::View* starting_from, bool is_visible) override;

  // content::WebContentsObserver:
  void RenderFrameCreated(content::RenderFrameHost* render_frame_host) override;
  void DidFinishNavigation(
      content::NavigationHandle* navigation_handle) override;
  void DOMContentLoaded(content::RenderFrameHost* render_frame_host) override;
  void DocumentOnLoadCompletedInPrimaryMainFrame() override;

  // content::WebContentsDelegate:
  content::WebContents* OpenURLFromTab(
      content::WebContents* source,
      const content::OpenURLParams& params,
      base::OnceCallback<void(content::NavigationHandle&)> callback) override;
  content::WebContents* AddNewContents(
      content::WebContents* source,
      std::unique_ptr<content::WebContents> new_contents,
      const GURL& target_url,
      WindowOpenDisposition disposition,
      const blink::mojom::WindowFeatures& window_features,
      bool user_gesture,
      bool* was_blocked) override;

 private:
  class SourceObserver;
  void ApplyPanelBackground();
  void SourceNavigationChanged();
  void SourceDestroyed();
  void ExtractCurrentTabContext();
  void OnContextPayloadBuilt(uint64_t generation, std::string payload_json);
  void MaybePostContextToLuxChat();
  void OpenExternalLink(const GURL& url, const content::Referrer& referrer);
  content::WebContents* NavigateLink(
      const content::OpenURLParams& params,
      base::OnceCallback<void(content::NavigationHandle&)> callback);

  raw_ptr<Profile> profile_ = nullptr;
  raw_ptr<lux_chat::LuxChatKeyedService> lux_chat_service_ = nullptr;
  base::WeakPtr<content::WebContents> source_web_contents_;
  std::unique_ptr<SourceObserver> source_observer_;
  std::string chat_id_;
  std::string pending_payload_json_;
  bool should_focus_ = true;
  uint64_t context_generation_ = 0;

  base::WeakPtrFactory<LuxChatSidePanelView> weak_factory_{this};
};

#endif  // BRAVE_BROWSER_UI_VIEWS_SIDE_PANEL_LUX_CHAT_LUX_CHAT_SIDE_PANEL_VIEW_H_
