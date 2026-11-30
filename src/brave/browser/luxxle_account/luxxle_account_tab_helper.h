/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_LUXXLE_ACCOUNT_LUXXLE_ACCOUNT_TAB_HELPER_H_
#define BRAVE_BROWSER_LUXXLE_ACCOUNT_LUXXLE_ACCOUNT_TAB_HELPER_H_

#include <string>

#include "base/memory/weak_ptr.h"
#include "content/public/browser/web_contents_observer.h"
#include "content/public/browser/web_contents_user_data.h"
#include "url/gurl.h"

namespace content {
class NavigationHandle;
}  // namespace content

namespace luxxle_account {

class LuxxleAccountTabHelper
    : public content::WebContentsObserver,
      public content::WebContentsUserData<LuxxleAccountTabHelper> {
 public:
  LuxxleAccountTabHelper(const LuxxleAccountTabHelper&) = delete;
  LuxxleAccountTabHelper& operator=(const LuxxleAccountTabHelper&) = delete;
  ~LuxxleAccountTabHelper() override;

 private:
  friend class content::WebContentsUserData<LuxxleAccountTabHelper>;

  explicit LuxxleAccountTabHelper(content::WebContents* web_contents);

  void DidRedirectNavigation(content::NavigationHandle* handle) override;
  void DidFinishNavigation(
      content::NavigationHandle* navigation_handle) override;
  void StartBrowserSignin(std::string expected_user);
  void OnAuthComplete(GURL destination, bool success);

  int64_t signin_navigation_id_ = -1;
  std::string redirected_user_;
  GURL website_return_url_;
  std::string website_return_state_;

  base::WeakPtrFactory<LuxxleAccountTabHelper> weak_factory_{this};

  WEB_CONTENTS_USER_DATA_KEY_DECL();
};

}  // namespace luxxle_account

#endif  // BRAVE_BROWSER_LUXXLE_ACCOUNT_LUXXLE_ACCOUNT_TAB_HELPER_H_
