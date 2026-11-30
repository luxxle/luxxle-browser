// Copyright (c) 2024 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/browser/ui/brave_scheme_utils.h"

#include "base/strings/utf_string_conversions.h"
#include "components/url_formatter/elide_url.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "url/gurl.h"
#include "url/origin.h"

TEST(BraveSchemeUtilsTest, ReplaceChromeToBraveScheme) {
  std::u16string url_string = u"chrome://settings";
  EXPECT_TRUE(brave_utils::ReplaceChromeToBraveScheme(url_string));
  EXPECT_EQ(url_string, u"luxxle://settings");

  url_string = u"chrome://flags";
  EXPECT_TRUE(brave_utils::ReplaceChromeToBraveScheme(url_string));
  EXPECT_EQ(url_string, u"luxxle://flags");

  url_string = u"brave://settings";
  EXPECT_TRUE(brave_utils::ReplaceChromeToBraveScheme(url_string));
  EXPECT_EQ(url_string, u"luxxle://settings");

  url_string = u"chrome://new-tab-page/";
  EXPECT_TRUE(brave_utils::ReplaceChromeToBraveScheme(url_string));
  EXPECT_EQ(url_string, u"luxxle://newtab/");

  url_string = u"chrome://new-tab-page-third-party/";
  EXPECT_TRUE(brave_utils::ReplaceChromeToBraveScheme(url_string));
  EXPECT_EQ(url_string, u"luxxle://newtab/");

  url_string = u"https://search.brave.com";
  EXPECT_FALSE(brave_utils::ReplaceChromeToBraveScheme(url_string));
  EXPECT_EQ(url_string, u"https://search.brave.com");
}

TEST(BraveSchemeUtilsTest, LuxxleDisplayUsesExactHostAndPreservesSuffix) {
  std::u16string url_string = u"ChRoMe://NeW-TaB-PaGe/?q=test#section";
  EXPECT_TRUE(brave_utils::ReplaceChromeToBraveScheme(url_string));
  EXPECT_EQ(url_string, u"luxxle://newtab/?q=test#section");

  url_string = u"chrome://new-tab-page-not-an-ntp/path";
  EXPECT_TRUE(brave_utils::ReplaceChromeToBraveScheme(url_string));
  EXPECT_EQ(url_string, u"luxxle://new-tab-page-not-an-ntp/path");

  url_string = u"chrome-untrusted://new-tab-page/";
  EXPECT_FALSE(brave_utils::ReplaceChromeToBraveScheme(url_string));
  EXPECT_EQ(url_string, u"chrome-untrusted://new-tab-page/");

  url_string = u"https://example.com/?next=chrome://new-tab-page/";
  EXPECT_FALSE(brave_utils::ReplaceChromeToBraveScheme(url_string));
  EXPECT_EQ(url_string, u"https://example.com/?next=chrome://new-tab-page/");

  url_string = u"luxxle://newtab/";
  EXPECT_FALSE(brave_utils::ReplaceChromeToBraveScheme(url_string));
  EXPECT_EQ(url_string, u"luxxle://newtab/");
}

TEST(BraveSchemeUtilsTest, WelcomeAliasesDisplayLuxxle) {
  for (const auto* scheme : {u"chrome", u"brave"}) {
    std::u16string display = std::u16string(scheme) + u"://welcome/?qa=1#intro";
    EXPECT_TRUE(brave_utils::ReplaceChromeToBraveScheme(display));
    EXPECT_EQ(display, u"luxxle://welcome/?qa=1#intro");
  }
}

TEST(BraveSchemeUtilsTest, SecurityOriginsDisplayLuxxle) {
  for (const auto* url :
       {"chrome://welcome/", "brave://welcome/", "luxxle://welcome/"}) {
    SCOPED_TRACE(url);
    EXPECT_EQ(u"luxxle://welcome",
              url_formatter::FormatOriginForSecurityDisplay(
                  url::Origin::Create(GURL(url))));
  }
}

TEST(BraveSchemeUtilsTest, SecurityOriginsPreserveWebIdentity) {
  for (const auto* url :
       {"https://brave.com", "https://luxxle.com", "https://clerk.luxxle.com",
        "http://example.com:8080", "chrome-untrusted://welcome"}) {
    SCOPED_TRACE(url);
    const auto origin = url::Origin::Create(GURL(url));
    EXPECT_EQ(origin.Serialize(),
              base::UTF16ToUTF8(
                  url_formatter::FormatOriginForSecurityDisplay(origin)));
  }
}
