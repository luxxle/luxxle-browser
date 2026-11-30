/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_LUXXLE_ACCOUNT_LUXXLE_ACCOUNT_PREFS_H_
#define BRAVE_BROWSER_LUXXLE_ACCOUNT_LUXXLE_ACCOUNT_PREFS_H_

class PrefRegistrySimple;

namespace luxxle_account::prefs {

inline constexpr char kWebSession[] = "luxxle.account.web_session";
inline constexpr char kLogoutTicket[] = "luxxle.account.logout_ticket";
inline constexpr char kPendingLogouts[] = "luxxle.account.pending_logouts";
inline constexpr char kWebSigninPreference[] =
    "luxxle.account.web_signin_preference";
inline constexpr char kAuthState[] = "luxxle.account.auth_state";
inline constexpr char kPendingUser[] = "luxxle.account.pending_user";
inline constexpr char kPendingAuthState[] = "luxxle.account.pending_auth_state";
inline constexpr char kDeviceId[] = "luxxle.account.device_id";
inline constexpr char kUserId[] = "luxxle.account.user_id";
inline constexpr char kEmail[] = "luxxle.account.email";
inline constexpr char kDisplayName[] = "luxxle.account.display_name";
inline constexpr char kAvatarUrl[] = "luxxle.account.avatar_url";
inline constexpr char kEncryptedMembership[] = "luxxle.account.encrypted_membership";
inline constexpr char kMembershipLastChecked[] = "luxxle.account.membership_last_checked";
inline constexpr char kEncryptedRefreshToken[] =
    "luxxle.account.encrypted_refresh_token";
inline constexpr char kEncryptedAccessToken[] =
    "luxxle.account.encrypted_access_token";
inline constexpr char kAccessTokenExpiration[] =
    "luxxle.account.access_token_expiration";

void RegisterProfilePrefs(PrefRegistrySimple* registry);

}  // namespace luxxle_account::prefs

#endif  // BRAVE_BROWSER_LUXXLE_ACCOUNT_LUXXLE_ACCOUNT_PREFS_H_
