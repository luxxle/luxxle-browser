/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include <string_view>

#include "content/common/content_export.h"
#include "content/public/common/url_constants.h"

#define HasWebUIOrigin HasWebUIOrigin_ChromiumImpl
#define HasWebUIScheme HasWebUIScheme_ChromiumImpl
#define IsWebUIScheme IsWebUIScheme_ChromiumImpl
#include <content/public/common/url_utils.cc>
#undef IsWebUIScheme
#undef HasWebUIScheme
#undef HasWebUIOrigin

namespace content {

namespace {

bool IsWebUIScheme(std::string_view scheme) {
  return IsWebUIScheme_ChromiumImpl(scheme) ||
         scheme == content::kBraveUIScheme ||
         scheme == content::kLuxxleUIScheme;
}

}  // namespace

CONTENT_EXPORT bool HasWebUIScheme(const GURL& url) {
  return IsWebUIScheme(url.scheme());
}

CONTENT_EXPORT bool HasWebUIOrigin(const url::Origin& origin) {
  return IsWebUIScheme(origin.scheme());
}

}  // namespace content
