/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_LUX_CHAT_LUX_CHAT_NAVIGATION_THROTTLE_H_
#define BRAVE_BROWSER_UI_LUX_CHAT_LUX_CHAT_NAVIGATION_THROTTLE_H_

#include "base/functional/callback.h"
#include "content/public/browser/navigation_throttle.h"

class GURL;
namespace content {
class WebContents;
struct Referrer;
}

namespace lux_chat {

class LuxChatNavigationThrottle : public content::NavigationThrottle {
 public:
  using OpenLinkCallback =
      base::RepeatingCallback<void(const GURL&, const content::Referrer&)>;
  static void Attach(content::WebContents* contents, OpenLinkCallback callback);
  static void MaybeCreateAndAdd(content::NavigationThrottleRegistry& registry);

  LuxChatNavigationThrottle(content::NavigationThrottleRegistry& registry,
                            OpenLinkCallback callback);
  ~LuxChatNavigationThrottle() override;
  ThrottleCheckResult WillStartRequest() override;
  ThrottleCheckResult WillRedirectRequest() override;
  const char* GetNameForLogging() override;

 private:
  ThrottleCheckResult CheckNavigation();
  OpenLinkCallback open_link_;
};

}  // namespace lux_chat
#endif  // BRAVE_BROWSER_UI_LUX_CHAT_LUX_CHAT_NAVIGATION_THROTTLE_H_
