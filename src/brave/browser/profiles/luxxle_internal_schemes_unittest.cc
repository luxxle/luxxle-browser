// Copyright (c) 2026 The Luxxle Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "chrome/browser/history/history_utils.h"
#include "chrome/browser/profiles/profile_io_data.h"
#include "content/public/common/url_utils.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "url/gurl.h"
#include "url/origin.h"

TEST(LuxxleInternalSchemesTest, InternalPagesAreNotAddedToHistory) {
  for (const char* url : {"luxxle://newtab/", "luxxle://settings/",
                          "brave://settings/", "chrome://settings/"}) {
    SCOPED_TRACE(url);
    EXPECT_FALSE(CanAddURLToHistory(GURL(url)));
    EXPECT_TRUE(ProfileIOData::IsHandledURL(GURL(url)));
    EXPECT_TRUE(content::HasWebUIScheme(GURL(url)));
  }
}

TEST(LuxxleInternalSchemesTest, WebSitesRemainOrdinaryHistoryEntries) {
  for (const char* url : {"https://luxxle.com/", "https://clerk.luxxle.com/",
                          "https://example.com/luxxle://newtab/"}) {
    SCOPED_TRACE(url);
    EXPECT_TRUE(CanAddURLToHistory(GURL(url)));
    EXPECT_TRUE(ProfileIOData::IsHandledURL(GURL(url)));
    EXPECT_FALSE(content::HasWebUIScheme(GURL(url)));
    EXPECT_FALSE(content::HasWebUIOrigin(url::Origin::Create(GURL(url))));
  }
}

TEST(LuxxleInternalSchemesTest, SchemeRecognitionIsExact) {
  EXPECT_TRUE(ProfileIOData::IsHandledProtocol("luxxle"));
  EXPECT_TRUE(ProfileIOData::IsHandledProtocol("brave"));
  EXPECT_FALSE(ProfileIOData::IsHandledProtocol("luxxle-evil"));
  EXPECT_FALSE(content::HasWebUIScheme(GURL("luxxle-evil://settings/")));
  EXPECT_FALSE(CanAddURLToHistory(GURL("javascript:alert(1)")));
  EXPECT_FALSE(CanAddURLToHistory(GURL("chrome-untrusted://test/")));
}
