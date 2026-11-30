/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_LUX_CHAT_LUX_CHAT_TAB_UNDERLINE_VIEW_H_
#define BRAVE_BROWSER_UI_LUX_CHAT_LUX_CHAT_TAB_UNDERLINE_VIEW_H_

#include "base/callback_list.h"
#include "base/memory/raw_ptr.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/view.h"

class Profile;
class Tab;

namespace content {
class WebContents;
}  // namespace content

namespace lux_chat {

class LuxChatKeyedService;

class LuxChatTabUnderlineView : public views::View {
  METADATA_HEADER(LuxChatTabUnderlineView, views::View)

 public:
  LuxChatTabUnderlineView(Profile* profile, Tab* tab);
  LuxChatTabUnderlineView(const LuxChatTabUnderlineView&) = delete;
  LuxChatTabUnderlineView& operator=(const LuxChatTabUnderlineView&) = delete;
  ~LuxChatTabUnderlineView() override;

  void UpdateVisibility();

 private:
  void OnServiceStateChanged();
  void OnContextAccessIndicatorChanged(bool enabled);
  void OnSharedTabChanged(content::WebContents* web_contents);

  bool ShouldShow() const;

  // views::View:
  void OnPaint(gfx::Canvas* canvas) override;

  raw_ptr<Tab> tab_ = nullptr;
  raw_ptr<LuxChatKeyedService> service_ = nullptr;
  base::CallbackListSubscription context_access_indicator_subscription_;
  base::CallbackListSubscription shared_tab_subscription_;
};

}  // namespace lux_chat

#endif  // BRAVE_BROWSER_UI_LUX_CHAT_LUX_CHAT_TAB_UNDERLINE_VIEW_H_
