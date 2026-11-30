// Copyright 2026 The Luxxle Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef BRAVE_BROWSER_BROWSING_DATA_LUXXLE_DELETE_DATA_FILTER_H_
#define BRAVE_BROWSER_BROWSING_DATA_LUXXLE_DELETE_DATA_FILTER_H_

#include <memory>

#include "content/public/browser/browsing_data_filter_builder.h"

namespace luxxle {

// Only the Luxxle toolbar shortcut preserves this data. Standard clear-data,
// on-exit deletion and private-profile destruction must remain unchanged.
inline std::unique_ptr<content::BrowsingDataFilterBuilder>
CreateDeleteDataFilter() {
  auto filter = content::BrowsingDataFilterBuilder::Create(
      content::BrowsingDataFilterBuilder::Mode::kPreserve,
      content::BrowsingDataFilterBuilder::OriginMatchingMode::
          kOriginInAllContexts);
  filter->AddRegisterableDomain("luxxle.com");
  return filter;
}

}  // namespace luxxle

#endif  // BRAVE_BROWSER_BROWSING_DATA_LUXXLE_DELETE_DATA_FILTER_H_
