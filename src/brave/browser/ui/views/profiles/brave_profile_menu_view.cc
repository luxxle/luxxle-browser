/* Copyright (c) 2019 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/views/profiles/brave_profile_menu_view.h"

#include <memory>
#include <optional>
#include <utility>

#include "base/strings/utf_string_conversions.h"
#include "brave/grit/brave_generated_resources.h"
#include "components/prefs/pref_service.h"
#include "brave/browser/luxxle_account/luxxle_account_service.h"
#include "brave/browser/luxxle_account/luxxle_account_service_factory.h"
#include "brave/browser/profiles/profile_util.h"
#include "brave/components/vector_icons/vector_icons.h"
#include "chrome/app/vector_icons/vector_icons.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/profiles/profile_attributes_entry.h"
#include "chrome/browser/profiles/profile_attributes_storage.h"
#include "chrome/browser/profiles/profile_avatar_icon_util.h"
#include "chrome/browser/profiles/profile_manager.h"
#include "chrome/browser/profiles/profile_window.h"
#include "chrome/browser/ui/browser_window/public/profile_browser_collection.h"
#include "chrome/browser/ui/browser.h"
#include "chrome/browser/ui/browser_tabstrip.h"
#include "chrome/browser/ui/profiles/profile_colors_util.h"
#include "chrome/browser/ui/ui_features.h"
#include "chrome/grit/generated_resources.h"
#include "components/vector_icons/vector_icons.h"
#include "ui/base/page_transition_types.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/models/image_model.h"
#include "ui/color/color_id.h"
#include "ui/views/widget/widget.h"

namespace {

constexpr int kSignedOutMenuProfileImagePadding = 14;

ui::ImageModel GetProfileImageForMenu(const ProfileAttributesEntry& entry) {
  profiles::PlaceholderAvatarIconParams icon_params = {
      .has_padding = true, .has_background = false};
  return ui::ImageModel::FromImage(entry.GetAvatarIcon(
      ProfileMenuViewBase::kIdentityInfoImageSize,
      /*use_high_res_file=*/true, icon_params));
}

ui::ImageModel GetSignedOutProfileImageForMenu() {
  return ui::ImageModel::FromVectorIcon(
      kLeoUserCircleIcon, ui::kColorSysPrimary,
      ProfileMenuViewBase::kIdentityInfoImageSize -
          2 * kSignedOutMenuProfileImagePadding);
}

std::u16string GetProfileName(const ProfileAttributesEntry& entry) {
  switch (entry.GetNameForm()) {
    case NameForm::kGaiaName:
    case NameForm::kLocalName:
      return entry.GetName();
    case NameForm::kGaiaAndLocalName:
      return l10n_util::GetStringFUTF16(
          IDS_PROFILE_MENU_PROFILE_IDENTIFIER_WITH_SEPARATOR,
          entry.GetGAIANameToDisplay(), entry.GetLocalProfileName());
  }
}

}  // namespace

void BraveProfileMenuView::MaybeBuildCloseBrowsersButton() {
  Profile* profile = browser().GetProfile();
  int window_count =
      ProfileBrowserCollection::GetForProfile(profile)->GetSize();
  if (!profile->IsOffTheRecord() && profile->HasPrimaryOTRProfile()) {
    window_count +=
        ProfileBrowserCollection::GetForProfile(
            profile->GetPrimaryOTRProfile(/*create_if_needed=*/true))
            ->GetSize();
  }

  int button_title_id = IDS_PROFILE_MENU_CLOSE_PROFILE_X_WINDOWS_BUTTON;
  if (profile->IsGuestSession()) {
    button_title_id = IDS_GUEST_PROFILE_MENU_CLOSE_X_WINDOWS_BUTTON;
  } else {
    if (window_count <= 1) {
      return;
    }
  }

  AddFeatureButton(
      l10n_util::GetPluralStringFUTF16(button_title_id, window_count),
      base::BindRepeating(&ProfileMenuView::OnExitProfileButtonClicked,
                          base::Unretained(this)),
      kLeoCloseIcon);
}

void BraveProfileMenuView::BuildIdentityWithCallToAction() {
  ProfileAttributesEntry* entry =
      g_browser_process->profile_manager()
          ->GetProfileAttributesStorage()
          .GetProfileAttributesWithPath(profile().GetPath());
  if (!entry) {
    return;
  }

  auto* account_service =
      luxxle_account::LuxxleAccountServiceFactory::GetForProfile(&profile());
  const bool is_signed_in =
      account_service && account_service->IsSignedIn();

  IdentitySectionParams params;
  params.profile_image =
      is_signed_in ? GetProfileImageForMenu(*entry)
                   : GetSignedOutProfileImageForMenu();
  params.profile_image_padding =
      is_signed_in ? 0 : kSignedOutMenuProfileImagePadding;
  params.title = GetProfileName(*entry);

  if (is_signed_in) {
    const std::string display_name = account_service->GetDisplayName();
    const std::string email = account_service->GetEmail();
    if (!display_name.empty()) {
      params.title = base::UTF8ToUTF16(display_name);
    }
    if (!email.empty()) {
      params.email_subtitle = base::UTF8ToUTF16(email);
    }
    params.subtitle = u"Signed in to Luxxle";
    params.button_text = l10n_util::GetStringUTF16(IDS_LUXXLE_MANAGE_ACCOUNT);
    params.button_action =
        base::BindRepeating(&BraveProfileMenuView::OnLuxxleAccountButtonClicked,
                            base::Unretained(this));
  } else {
    const bool paused =
        account_service && account_service->NeedsReauthentication();
    params.subtitle = paused ? u"Sync paused" : u"Sign in to Luxxle";
    params.button_text = paused ? u"Sign in again" : u"Sign in";
    params.button_action =
        base::BindRepeating(&BraveProfileMenuView::OnLuxxleSignInButtonClicked,
                            base::Unretained(this));
  }

  SetProfileIdentityWithCallToAction(std::move(params));

  if (GetWidget()) {
    GetWidget()->UpdateAccessibleNameForRootView();
  }
}

void BraveProfileMenuView::BuildFeatureButtons() {
  CHECK(!profile().IsGuestSession());

  BuildAutofillSettingsButton();

  auto* account_service =
      luxxle_account::LuxxleAccountServiceFactory::GetForProfile(&profile());
  const bool is_signed_in =
      account_service && account_service->IsSignedIn();

  if (is_signed_in) {
    AddFeatureButton(
        u"Sign out of Luxxle",
        base::BindRepeating(
            &BraveProfileMenuView::OnLuxxleSignOutButtonClicked,
            base::Unretained(this)),
        kLogoutIcon);
  }
  AddFeatureButton(l10n_util::GetStringUTF16(IDS_LUXXLE_BROWSER_SIGNIN_SETTINGS),
                   base::BindRepeating(&BraveProfileMenuView::OpenWebSigninSettings,
                                       base::Unretained(this)),
                   kLeoSettingsIcon);
  BuildCustomizeProfileButton();
  MaybeBuildCloseBrowsersButton();
}

void BraveProfileMenuView::OpenWebSigninSettings() {
  if (!perform_menu_actions()) {
    return;
  }
  GetWidget()->CloseWithReason(views::Widget::ClosedReason::kUnspecified);
  chrome::AddSelectedTabWithURL(&browser(), GURL("luxxle://settings/getStarted"),
                                ui::PAGE_TRANSITION_LINK);
}

void BraveProfileMenuView::OnLuxxleSignInButtonClicked() {
  OnActionableItemClicked(ActionableItem::kSigninButton);
  if (!perform_menu_actions()) {
    return;
  }

  auto* account_service =
      luxxle_account::LuxxleAccountServiceFactory::GetForProfile(&profile());
  if (!account_service) {
    return;
  }

  GetWidget()->CloseWithReason(views::Widget::ClosedReason::kUnspecified);
  chrome::AddSelectedTabWithURL(&browser(), account_service->GetLoginUrl(),
                                ui::PAGE_TRANSITION_LINK);
}

void BraveProfileMenuView::OnLuxxleAccountButtonClicked() {
  OnActionableItemClicked(ActionableItem::kAccountSettingsButton);
  if (!perform_menu_actions()) {
    return;
  }

  GetWidget()->CloseWithReason(views::Widget::ClosedReason::kUnspecified);
  chrome::AddSelectedTabWithURL(&browser(), GURL("https://accounts.luxxle.com/user"),
                                ui::PAGE_TRANSITION_LINK);
}

void BraveProfileMenuView::OnLuxxleSignOutButtonClicked() {
  OnActionableItemClicked(ActionableItem::kSignoutButton);
  if (!perform_menu_actions()) {
    return;
  }

  if (auto* account_service =
          luxxle_account::LuxxleAccountServiceFactory::GetForProfile(
              &profile())) {
    const GURL logout = account_service->GetLogoutUrl();
    account_service->SignOut();
    chrome::AddSelectedTabWithURL(&browser(), logout, ui::PAGE_TRANSITION_LINK);
  }
  GetWidget()->CloseWithReason(views::Widget::ClosedReason::kUnspecified);
}
