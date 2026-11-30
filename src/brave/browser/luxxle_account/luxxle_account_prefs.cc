/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/luxxle_account/luxxle_account_prefs.h"

#include "base/time/time.h"
#include "components/prefs/pref_registry_simple.h"

namespace luxxle_account::prefs {

void RegisterProfilePrefs(PrefRegistrySimple* registry) {
  registry->RegisterStringPref(kWebSession, "");
  registry->RegisterStringPref(kLogoutTicket, "");
  registry->RegisterListPref(kPendingLogouts);
  registry->RegisterStringPref(kWebSigninPreference, "ask");
  registry->RegisterStringPref(kAuthState, "signed_out");
  registry->RegisterStringPref(kPendingUser, "");
  registry->RegisterStringPref(kPendingAuthState, "");
  registry->RegisterStringPref(kDeviceId, "");
  registry->RegisterStringPref(kUserId, "");
  registry->RegisterStringPref(kEmail, "");
  registry->RegisterStringPref(kDisplayName, "");
  registry->RegisterStringPref(kAvatarUrl, "");
  registry->RegisterStringPref(kEncryptedMembership, "");
  registry->RegisterTimePref(kMembershipLastChecked, base::Time());
  registry->RegisterStringPref(kEncryptedRefreshToken, "");
  registry->RegisterStringPref(kEncryptedAccessToken, "");
  registry->RegisterTimePref(kAccessTokenExpiration, base::Time());
}

}  // namespace luxxle_account::prefs
