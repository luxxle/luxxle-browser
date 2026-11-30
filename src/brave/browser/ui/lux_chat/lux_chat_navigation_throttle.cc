/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/lux_chat/lux_chat_navigation_throttle.h"

#include <memory>
#include <utility>

#include "base/functional/bind.h"
#include "base/supports_user_data.h"
#include "base/task/single_thread_task_runner.h"
#include "brave/browser/ui/lux_chat/lux_chat_keyed_service.h"
#include "content/public/browser/navigation_handle.h"
#include "content/public/browser/navigation_throttle_registry.h"
#include "content/public/browser/web_contents.h"
#include "content/public/common/referrer.h"
#include "url/gurl.h"

namespace lux_chat {
namespace {
const char kSidebarLinkHandlerKey[] = "luxxle-sidebar-link-handler";
struct SidebarLinkHandler : public base::SupportsUserData::Data {
  explicit SidebarLinkHandler(LuxChatNavigationThrottle::OpenLinkCallback value)
      : callback(std::move(value)) {}
  LuxChatNavigationThrottle::OpenLinkCallback callback;
};
}  // namespace

void LuxChatNavigationThrottle::Attach(content::WebContents* contents,
                                       OpenLinkCallback callback) {
  contents->SetUserData(kSidebarLinkHandlerKey,
                       std::make_unique<SidebarLinkHandler>(std::move(callback)));
}

void LuxChatNavigationThrottle::MaybeCreateAndAdd(
    content::NavigationThrottleRegistry& registry) {
  auto& handle = registry.GetNavigationHandle();
  if (!handle.IsInPrimaryMainFrame()) {
    return;
  }
  auto* handler = static_cast<SidebarLinkHandler*>(
      handle.GetWebContents()->GetUserData(kSidebarLinkHandlerKey));
  if (handler) {
    registry.AddThrottle(std::make_unique<LuxChatNavigationThrottle>(
        registry, handler->callback));
  }
}

LuxChatNavigationThrottle::LuxChatNavigationThrottle(
    content::NavigationThrottleRegistry& registry, OpenLinkCallback callback)
    : content::NavigationThrottle(registry), open_link_(std::move(callback)) {}

LuxChatNavigationThrottle::~LuxChatNavigationThrottle() = default;

content::NavigationThrottle::ThrottleCheckResult
LuxChatNavigationThrottle::WillStartRequest() {
  return CheckNavigation();
}

content::NavigationThrottle::ThrottleCheckResult
LuxChatNavigationThrottle::WillRedirectRequest() {
  return CheckNavigation();
}

content::NavigationThrottle::ThrottleCheckResult
LuxChatNavigationThrottle::CheckNavigation() {
  const auto& url = navigation_handle()->GetURL();
  if (LuxChatKeyedService::IsLuxChatUrl(url)) {
    return PROCEED;
  }
  // Keep the conversation in its panel. Forward only normal web GETs, never
  // replay a form POST or dispatch an external protocol from this surface.
  if (url.SchemeIsHTTPOrHTTPS() &&
      navigation_handle()->GetRequestMethod() == "GET") {
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(open_link_, url,
                                 content::Referrer(navigation_handle()->GetReferrer())));
  }
  return CANCEL_AND_IGNORE;
}

const char* LuxChatNavigationThrottle::GetNameForLogging() {
  return "LuxChatNavigationThrottle";
}
}  // namespace lux_chat
