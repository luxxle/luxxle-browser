// Copyright (c) 2024 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/browser/ui/brave_scheme_utils.h"

#include <string_view>

#include "base/strings/string_util.h"
#include "url/third_party/mozilla/url_parse.h"

namespace brave_utils {

bool ReplaceChromeToBraveScheme(std::u16string& url_string) {
  url::Component scheme;
  if (!url::ExtractScheme(url_string, &scheme) || !scheme.is_valid()) {
    return false;
  }
  const std::u16string_view scheme_view = scheme.AsViewOn(url_string);
  if (!base::EqualsCaseInsensitiveASCII(scheme_view, u"chrome") &&
      !base::EqualsCaseInsensitiveASCII(scheme_view, u"brave")) {
    return false;
  }

  const auto parsed = url::ParseStandardUrl(url_string);
  if (parsed.host.is_valid()) {
    const auto host = parsed.host.AsViewOn(url_string);
    if (base::EqualsCaseInsensitiveASCII(host, u"new-tab-page") ||
        base::EqualsCaseInsensitiveASCII(host, u"new-tab-page-third-party")) {
      url_string.replace(parsed.host.begin, parsed.host.len, u"newtab");
    }
  }
  url_string.replace(scheme.begin, scheme.len, u"luxxle");
  return true;
}

}  // namespace brave_utils
