// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/browser/ui/views/brave_actions/brave_shields_action_view.h"

#include <memory>
#include <utility>

#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "chrome/browser/content_settings/host_content_settings_map_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser.h"
#include "chrome/test/base/in_process_browser_test.h"
#include "chrome/test/base/ui_test_utils.h"
#include "components/content_settings/core/browser/host_content_settings_map.h"
#include "components/content_settings/core/common/content_settings_pattern.h"
#include "components/content_settings/core/common/content_settings_types.h"
#include "content/public/test/browser_test.h"
#include "content/public/test/url_loader_interceptor.h"
#include "ui/gfx/geometry/point.h"

class BraveShieldsActionNavigationBrowserTest : public InProcessBrowserTest {};

IN_PROC_BROWSER_TEST_F(BraveShieldsActionNavigationBrowserTest,
                       HideOnlyWhileLuxxleSiteIsExempt) {
  content::URLLoaderInterceptor interceptor(base::BindRepeating(
      [](content::URLLoaderInterceptor::RequestParams* params) {
        if (!params->url_request.url.SchemeIsHTTPOrHTTPS()) {
          return false;
        }
        content::URLLoaderInterceptor::WriteResponse(
            "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n",
            "<!doctype html><title>Shields fixture</title>",
            params->client.get());
        return true;
      }));
  auto button =
      std::make_unique<BraveShieldsActionView>(browser(), base::NullCallback());
  button->Init();
  for (const auto& [url, visible] : {std::pair{"https://luxxle.com/", false},
                                     {"https://clerk.luxxle.com/", false},
                                     {"https://one.two.luxxle.com/", false},
                                     {"https://luxxle.com.evil.test/", true},
                                     {"https://notluxxle.com/", true},
                                     {"https://cnn.com/", true},
                                     {"https://luxxle.com/", false}}) {
    SCOPED_TRACE(url);
    ASSERT_TRUE(ui_test_utils::NavigateToURL(browser(), GURL(url)));
    button->Update();
    EXPECT_EQ(visible, button->GetVisible());
    EXPECT_EQ(!visible, button->GetRenderedTooltipText(gfx::Point()).empty());
    EXPECT_EQ(nullptr, button->GetBubbleWidget());
  }
  auto* map =
      HostContentSettingsMapFactory::GetForProfile(browser()->GetProfile());
  map->SetContentSettingCustomScope(
      ContentSettingsPattern::FromString("[*.]luxxle.com"),
      ContentSettingsPattern::Wildcard(), ContentSettingsType::BRAVE_SHIELDS,
      CONTENT_SETTING_ALLOW);
  button->Update();
  EXPECT_TRUE(button->GetVisible());
  EXPECT_FALSE(button->GetRenderedTooltipText(gfx::Point()).empty());
}
