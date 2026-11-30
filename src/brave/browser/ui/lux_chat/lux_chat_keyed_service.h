/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_LUX_CHAT_LUX_CHAT_KEYED_SERVICE_H_
#define BRAVE_BROWSER_UI_LUX_CHAT_LUX_CHAT_KEYED_SERVICE_H_

#include <string>
#include <string_view>

#include "base/callback_list.h"
#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "components/keyed_service/core/keyed_service.h"
#include "url/gurl.h"

class BrowserWindowInterface;
class Profile;

namespace base {
class Value;
}  // namespace base

namespace content {
class WebContents;
}  // namespace content

namespace lux_chat {

class LuxChatKeyedService : public KeyedService {
 public:
  using ContextPayloadCallback = base::OnceCallback<void(std::string)>;
  using ContextAccessIndicatorChangedCallback =
      base::RepeatingCallback<void(bool)>;
  using SharedTabChangedCallback =
      base::RepeatingCallback<void(content::WebContents*)>;

  explicit LuxChatKeyedService(Profile* profile);
  LuxChatKeyedService(const LuxChatKeyedService&) = delete;
  LuxChatKeyedService& operator=(const LuxChatKeyedService&) = delete;
  ~LuxChatKeyedService() override;

  static GURL GetBrowserContextUrl();
  static GURL GetSidePanelUrl(std::string_view chat_id);
  static bool IsLuxChatUrl(const GURL& url);

  void OpenPanel(BrowserWindowInterface* browser_window_interface);

  void BuildContextPayloadForTab(content::WebContents* web_contents,
                                 std::u16string prompt,
                                 ContextPayloadCallback callback);

  void SetSharedTab(content::WebContents* web_contents);
  void ClearSharedTab(content::WebContents* web_contents);
  content::WebContents* shared_tab() const { return shared_tab_.get(); }

  void SetContextAccessIndicator(bool show);
  bool is_context_access_indicator_enabled() const {
    return is_context_access_indicator_enabled_;
  }
  bool IsContextAccessIndicatorShown(
      const content::WebContents* web_contents) const;

  base::CallbackListSubscription AddContextAccessIndicatorStatusChangedCallback(
      ContextAccessIndicatorChangedCallback callback);
  base::CallbackListSubscription AddSharedTabChangedCallback(
      SharedTabChangedCallback callback);

 private:
  void OnPageContentExtracted(ContextPayloadCallback callback,
                              const GURL& page_url,
                              const std::u16string& page_title,
                              std::u16string prompt,
                              base::Value page_content_value);

  raw_ptr<Profile> profile_ = nullptr;
  base::WeakPtr<content::WebContents> shared_tab_;
  bool is_context_access_indicator_enabled_ = false;
  base::RepeatingCallbackList<void(bool)>
      context_access_indicator_callback_list_;
  base::RepeatingCallbackList<void(content::WebContents*)>
      shared_tab_callback_list_;

  base::WeakPtrFactory<LuxChatKeyedService> weak_factory_{this};
};

}  // namespace lux_chat

#endif  // BRAVE_BROWSER_UI_LUX_CHAT_LUX_CHAT_KEYED_SERVICE_H_
