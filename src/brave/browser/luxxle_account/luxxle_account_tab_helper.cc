/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/luxxle_account/luxxle_account_tab_helper.h"

#include "base/functional/bind.h"
#include "brave/browser/luxxle_account/luxxle_account_prefs.h"
#include "brave/browser/luxxle_account/luxxle_account_service.h"
#include "brave/browser/luxxle_account/luxxle_account_service_factory.h"
#include "chrome/browser/infobars/confirm_infobar_creator.h"
#include "chrome/browser/profiles/profile.h"
#include "components/infobars/content/content_infobar_manager.h"
#include "components/infobars/core/confirm_infobar_delegate.h"
#include "components/infobars/core/infobar.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/navigation_handle.h"
#include "content/public/browser/web_contents.h"
#include "content/public/common/referrer.h"
#include "net/base/url_util.h"
#include "net/http/http_response_headers.h"
#include "ui/base/page_transition_types.h"

namespace luxxle_account {
namespace {

class BrowserSigninPrompt : public ConfirmInfoBarDelegate {
 public:
  explicit BrowserSigninPrompt(base::OnceClosure accept)
      : accept_(std::move(accept)) {}
  InfoBarIdentifier GetIdentifier() const override {
    return LUXXLE_BROWSER_SIGNIN_INFOBAR;
  }
  std::u16string GetMessageText() const override {
    return u"Sign in to this browser with your Luxxle account?";
  }
  std::u16string GetButtonLabel(InfoBarButton button) const override {
    return button == BUTTON_OK ? u"Sign in" : u"Not now";
  }
  bool Accept() override {
    std::move(accept_).Run();
    return true;
  }

 private:
  base::OnceClosure accept_;
};

}  // namespace

LuxxleAccountTabHelper::LuxxleAccountTabHelper(
    content::WebContents* web_contents)
    : content::WebContentsObserver(web_contents),
      content::WebContentsUserData<LuxxleAccountTabHelper>(*web_contents) {}

LuxxleAccountTabHelper::~LuxxleAccountTabHelper() = default;

void LuxxleAccountTabHelper::DidRedirectNavigation(
    content::NavigationHandle* handle) {
  const auto& chain = handle->GetRedirectChain();
  if (!handle->IsInPrimaryMainFrame() || chain.size() < 2) {
    return;
  }
  const GURL& source = chain[chain.size() - 2];
  if (source.GetWithEmptyPath() != GURL("https://luxxle.com/") ||
      (source.path() != "/login" && source.path() != "/login.php")) {
    return;
  }
  const auto* headers = handle->GetResponseHeaders();
  if (headers) {
    redirected_user_ =
        headers->GetNormalizedHeader("X-Luxxle-Web-Signin").value_or("");
    signin_navigation_id_ = handle->GetNavigationId();
  }
}

void LuxxleAccountTabHelper::DidFinishNavigation(
    content::NavigationHandle* navigation_handle) {
  if (!navigation_handle->HasCommitted() || navigation_handle->IsErrorPage() ||
      !navigation_handle->IsInPrimaryMainFrame()) {
    return;
  }

  const GURL& url = navigation_handle->GetURL();
  const auto* headers = navigation_handle->GetResponseHeaders();
  const bool logout =
      url.GetWithEmptyPath() == GURL("https://luxxle.com/") &&
      (url.path() == "/logout" || url.path() == "/logout.php") && headers &&
      headers->HasHeaderValue("X-Luxxle-Account-Changed", "1");
  std::string expected_user;
  if (navigation_handle->GetNavigationId() == signin_navigation_id_) {
    expected_user.swap(redirected_user_);
    signin_navigation_id_ = -1;
  }
  const bool signin = url.GetWithEmptyPath() == GURL("https://luxxle.com/") &&
                      expected_user.starts_with("user_") &&
                      expected_user.size() <= 105;
  if (!signin && !logout && !LuxxleAccountService::IsAuthCompleteUrl(url)) {
    return;
  }

  auto* profile =
      Profile::FromBrowserContext(web_contents()->GetBrowserContext());
  auto* service = LuxxleAccountServiceFactory::GetForProfile(profile);
  if (profile->IsOffTheRecord() || !service) {
    return;
  }

  if (logout) {
    service->OnWebLogout();
    return;
  }
  if (signin && !LuxxleAccountService::IsAuthCompleteUrl(url)) {
    const auto& choice =
        profile->GetPrefs()->GetString(prefs::kWebSigninPreference);
    if (service->IsSignedIn() || choice == "never") {
      return;
    }
    if (choice == "always") {
      StartBrowserSignin(expected_user);
    } else if (auto* manager = infobars::ContentInfoBarManager::FromWebContents(
                   web_contents())) {
      manager->AddInfoBar(
          CreateConfirmInfoBar(std::make_unique<BrowserSigninPrompt>(
              base::BindOnce(&LuxxleAccountTabHelper::StartBrowserSignin,
                             weak_factory_.GetWeakPtr(), expected_user))));
    }
    return;
  }
  std::string code;
  std::string state;
  GURL destination("luxxle://newtab");
  if (!website_return_state_.empty() &&
      net::GetValueForKeyInQuery(url, "code", &code)) {
    if (net::GetValueForKeyInQuery(url, "state", &state) &&
        state == website_return_state_) {
      destination = website_return_url_;
    }
    website_return_state_.clear();
    website_return_url_ = GURL();
  }
  service->HandleAuthCallbackUrl(
      url, base::BindOnce(&LuxxleAccountTabHelper::OnAuthComplete,
                          weak_factory_.GetWeakPtr(), destination));
}

void LuxxleAccountTabHelper::StartBrowserSignin(std::string expected_user) {
  auto* profile =
      Profile::FromBrowserContext(web_contents()->GetBrowserContext());
  auto* service = LuxxleAccountServiceFactory::GetForProfile(profile);
  if (service && !service->IsSignedIn() &&
      web_contents()->GetLastCommittedURL().GetWithEmptyPath() ==
          GURL("https://luxxle.com/")) {
    const GURL login = service->GetLoginUrl(expected_user);
    website_return_url_ = web_contents()->GetLastCommittedURL();
    website_return_state_ =
        profile->GetPrefs()->GetString(prefs::kPendingAuthState);
    web_contents()->OpenURL(
        content::OpenURLParams(login, content::Referrer(),
                               WindowOpenDisposition::kCurrentTab,
                               ui::PAGE_TRANSITION_LINK, false),
        {});
  }
}

void LuxxleAccountTabHelper::OnAuthComplete(GURL destination, bool success) {
  if (!success || !web_contents()) {
    return;
  }

  web_contents()->OpenURL(
      content::OpenURLParams(
          destination, content::Referrer(), WindowOpenDisposition::kCurrentTab,
          ui::PageTransition::PAGE_TRANSITION_AUTO_TOPLEVEL, false),
      /*navigation_handle_callback=*/{});
}

WEB_CONTENTS_USER_DATA_KEY_IMPL(LuxxleAccountTabHelper);

}  // namespace luxxle_account
