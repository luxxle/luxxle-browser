/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/luxxle_account/luxxle_account_service.h"

#include <algorithm>
#include <initializer_list>
#include <optional>
#include <utility>
#include <vector>

#include "base/base64.h"
#include "base/base64url.h"
#include "base/containers/span.h"
#include "base/functional/bind.h"
#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/strings/escape.h"
#include "base/strings/string_split.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/time/time.h"
#include "base/uuid.h"
#include "base/values.h"
#include "brave/browser/luxxle_account/luxxle_account_prefs.h"
#include "brave/browser/luxxle_account/luxxle_membership_key.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/image_fetcher/image_fetcher_service_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/profiles/profile_attributes_entry.h"
#include "chrome/browser/profiles/profile_attributes_storage.h"
#include "chrome/browser/profiles/profile_key.h"
#include "chrome/browser/profiles/profile_manager.h"
#include "components/image_fetcher/core/image_fetcher.h"
#include "components/image_fetcher/core/image_fetcher_service.h"
#include "components/image_fetcher/core/image_fetcher_types.h"
#include "components/image_fetcher/core/request_metadata.h"
#include "components/os_crypt/async/browser/os_crypt_async.h"
#include "components/os_crypt/async/common/encryptor.h"
#include "components/prefs/pref_service.h"
#include "crypto/keypair.h"
#include "crypto/sign.h"
#include "net/base/url_util.h"
#include "net/traffic_annotation/network_traffic_annotation.h"
#include "services/network/public/cpp/resource_request.h"
#include "services/network/public/cpp/shared_url_loader_factory.h"
#include "services/network/public/cpp/simple_url_loader.h"
#include "services/network/public/mojom/fetch_api.mojom.h"
#include "ui/gfx/image/image.h"
#include "url/url_constants.h"

namespace luxxle_account {
namespace {

constexpr char kSignedInState[] = "signed_in";
constexpr char kSignedOutState[] = "signed_out";
constexpr char kLoginEndpoint[] = "https://luxxle.com/login";
constexpr char kAuthCompletePath[] = "/browser-auth/complete";
constexpr char kTokenEndpoint[] = "https://luxxle.com/browser-auth/token";
constexpr size_t kMaxAuthResponseBytes = 64 * 1024;

net::NetworkTrafficAnnotationTag GetLuxxleAccountTrafficAnnotation() {
  return net::DefineNetworkTrafficAnnotation("luxxle_account_auth", R"(
    semantics {
      sender: "Luxxle Account Service"
      description:
        "Exchanges a one-time Luxxle browser sign-in code for profile-scoped "
        "Luxxle account tokens and verifies free browser membership."
      trigger:
        "The user signs in to Luxxle from the browser profile menu and the "
        "login page redirects back to the browser-auth completion URL. "
        "Membership is checked once daily after sign-in, or when the user "
        "requests a membership check in Settings. Offline receipts remain "
        "available when a network check fails."
      data:
        "One-time authorization code, or profile refresh token, and a random "
        "browser device identifier. No browsing history is sent."
      destination: WEBSITE
      internal {
        contacts {
          email: "support@luxxle.com"
        }
      }
      user_data {
        type: ACCESS_TOKEN
      }
      last_reviewed: "2026-05-19"
    }
    policy {
      cookies_allowed: NO
      setting:
        "User initiated by selecting Sign in to Luxxle from the profile menu."
      policy_exception_justification:
        "Not implemented."
    })");
}

net::NetworkTrafficAnnotationTag GetLuxxleAvatarTrafficAnnotation() {
  return net::DefineNetworkTrafficAnnotation("luxxle_account_avatar", R"(
    semantics {
      sender: "Luxxle Account Service"
      description:
        "Fetches the signed-in user's Luxxle account profile image for the "
        "browser toolbar and profile menu."
      trigger:
        "The user signs in to Luxxle Browser and their Luxxle account profile "
        "includes an avatar URL."
      data:
        "The avatar image URL returned by the Luxxle browser auth endpoint."
      destination: WEBSITE
      internal {
        contacts {
          email: "support@luxxle.com"
        }
      }
      user_data {
        type: ACCOUNT_INFO
      }
      last_reviewed: "2026-05-19"
    }
    policy {
      cookies_allowed: NO
      setting:
        "User initiated by signing in to Luxxle from the browser profile menu."
      policy_exception_justification:
        "Not implemented."
    })");
}

std::string FindStringOrEmpty(const base::DictValue& dict, const char* key) {
  const std::string* value = dict.FindString(key);
  return value ? *value : std::string();
}

std::string FindFirstStringOrEmpty(const base::DictValue& dict,
                                   std::initializer_list<const char*> keys) {
  for (const char* key : keys) {
    const std::string* value = dict.FindString(key);
    if (!value) {
      continue;
    }

    std::string trimmed(base::TrimWhitespaceASCII(*value, base::TRIM_ALL));
    if (!trimmed.empty()) {
      return trimmed;
    }
  }
  return std::string();
}

bool LooksLikeEmailAddress(const std::string& value) {
  return value.find('@') != std::string::npos;
}

std::string BuildDisplayName(const base::DictValue& user) {
  const std::string explicit_name =
      FindFirstStringOrEmpty(user, {"display_name", "full_name", "name"});
  if (!explicit_name.empty() && !LooksLikeEmailAddress(explicit_name)) {
    return explicit_name;
  }

  const std::string first_name =
      FindFirstStringOrEmpty(user, {"first_name", "firstname", "given_name"});
  const std::string last_name =
      FindFirstStringOrEmpty(user, {"last_name", "lastname", "family_name"});
  const std::string combined_name(
      base::TrimWhitespaceASCII(first_name + " " + last_name, base::TRIM_ALL));
  if (!combined_name.empty()) {
    return combined_name;
  }

  const std::string short_name =
      FindFirstStringOrEmpty(user, {"nickname", "username"});
  if (!short_name.empty() && !LooksLikeEmailAddress(short_name)) {
    return short_name;
  }

  return LooksLikeEmailAddress(explicit_name) ? std::string() : explicit_name;
}

}  // namespace

LuxxleAccountService::LuxxleAccountService(
    Profile* profile,
    scoped_refptr<network::SharedURLLoaderFactory> url_loader_factory)
    : profile_(profile),
      prefs_(profile ? profile->GetPrefs() : nullptr),
      url_loader_factory_(std::move(url_loader_factory)) {
  net::NetworkChangeNotifier::AddNetworkChangeObserver(this);
  if (profile_) {
    profile_observation_.Observe(profile_);
  }
  if (g_browser_process && g_browser_process->os_crypt_async()) {
    g_browser_process->os_crypt_async()->GetInstance(base::BindOnce(
        &LuxxleAccountService::OnEncryptorReady, weak_factory_.GetWeakPtr()));
  }
}

LuxxleAccountService::~LuxxleAccountService() {
  net::NetworkChangeNotifier::RemoveNetworkChangeObserver(this);
}

void LuxxleAccountService::Shutdown() {
  validation_timer_.Stop();
  retry_timer_.Stop();
  validation_loader_.reset();
  logout_loader_.reset();
  profile_observation_.Reset();
  weak_factory_.InvalidateWeakPtrs();
  token_exchange_loader_.reset();
  membership_loader_.reset();
  encryptor_.reset();
  url_loader_factory_.reset();
  prefs_ = nullptr;
  profile_ = nullptr;
}

void LuxxleAccountService::OnProfileInitializationComplete(Profile* profile) {
  if (profile == profile_) {
    profile_observation_.Reset();
    EnsureProfileAttributes();
  }
}

void LuxxleAccountService::OnEncryptorReady(
    scoped_refptr<os_crypt_async::Encryptor> encryptor) {
  encryptor_ = std::move(encryptor);
  if (encryptor_ && url_loader_factory_ && !validation_timer_.IsRunning()) {
    validation_timer_.Start(FROM_HERE, base::Minutes(5), this, &LuxxleAccountService::ValidateSession);
    ValidateSession();
  }
  EnsureProfileAttributes();
  RefreshMembership();
}

void LuxxleAccountService::OnAuthEncryptorReady(
    GURL url,
    AuthCallback callback,
    scoped_refptr<os_crypt_async::Encryptor> encryptor) {
  if (!encryptor || !encryptor->IsEncryptionAvailable()) {
    std::move(callback).Run(false);
    return;
  }
  OnEncryptorReady(std::move(encryptor));
  // Revalidate the state after waiting: sign-out or another login can cancel
  // it.
  HandleAuthCallbackUrl(url, std::move(callback));
}

// static
bool LuxxleAccountService::IsAuthCompleteUrl(const GURL& url) {
  return url.GetWithEmptyPath() == GURL("https://luxxle.com/") &&
         url.path() == kAuthCompletePath;
}

GURL LuxxleAccountService::GetLoginUrl(const std::string& expected_user) {
  token_exchange_loader_.reset();
  prefs_->SetString(prefs::kPendingUser, expected_user);
  const std::string state = base::Uuid::GenerateRandomV4().AsLowercaseString();
  prefs_->SetString(prefs::kPendingAuthState, state);

  const std::string redirect_path =
      std::string(kAuthCompletePath) + "?source=browser&state=" + state;
  const std::string login_url = std::string(kLoginEndpoint) + "?redirect=" +
                                base::EscapeQueryParamValue(redirect_path,
                                                            /*use_plus=*/true);
  GetOrCreateDeviceId();
  return GURL(login_url);
}

bool LuxxleAccountService::IsSignedIn() const {
  return prefs_ && prefs_->GetString(prefs::kAuthState) == kSignedInState &&
         !prefs_->GetString(prefs::kUserId).empty() &&
         !ReadEncryptedPref(prefs::kEncryptedRefreshToken).empty();
}

std::string LuxxleAccountService::GetEmail() const {
  return prefs_ ? prefs_->GetString(prefs::kEmail) : std::string();
}

std::string LuxxleAccountService::GetDisplayName() const {
  return prefs_ ? prefs_->GetString(prefs::kDisplayName) : std::string();
}

std::string LuxxleAccountService::GetAvatarUrl() const {
  return prefs_ ? prefs_->GetString(prefs::kAvatarUrl) : std::string();
}

std::optional<base::DictValue> LuxxleAccountService::VerifyMembershipReceipt(
    const std::string& receipt, const std::string& user_id,
    const std::string& device_id, const std::string& public_key_base64) {
  if (receipt.size() > 4096 || user_id.empty() || device_id.empty()) {
    return std::nullopt;
  }
  const auto parts = base::SplitString(receipt, ".", base::KEEP_WHITESPACE,
                                       base::SPLIT_WANT_ALL);
  if (parts.size() != 3) {
    return std::nullopt;
  }
  std::string header_json, payload_json, signature, public_der;
  if (!base::Base64UrlDecode(parts[0], base::Base64UrlDecodePolicy::DISALLOW_PADDING, &header_json) ||
      !base::Base64UrlDecode(parts[1], base::Base64UrlDecodePolicy::DISALLOW_PADDING, &payload_json) ||
      !base::Base64UrlDecode(parts[2], base::Base64UrlDecodePolicy::DISALLOW_PADDING, &signature) ||
      !base::Base64Decode(public_key_base64, &public_der)) {
    return std::nullopt;
  }
  const auto header = base::JSONReader::ReadDict(header_json, base::JSON_PARSE_RFC);
  if (!header || FindStringOrEmpty(*header, "alg") != "PS256" ||
      FindStringOrEmpty(*header, "typ") != "luxxle-membership+jwt" ||
      FindStringOrEmpty(*header, "kid") != "luxxle-browser-membership-v1") {
    return std::nullopt;
  }
  auto public_key = crypto::keypair::PublicKey::FromSubjectPublicKeyInfo(
      base::as_byte_span(public_der));
  const std::string message = parts[0] + "." + parts[1];
  if (!public_key || !crypto::sign::Verify(crypto::sign::RSA_PSS_SHA256,
      *public_key, base::as_byte_span(message), base::as_byte_span(signature))) {
    return std::nullopt;
  }
  auto claims = base::JSONReader::ReadDict(payload_json, base::JSON_PARSE_RFC);
  if (!claims || FindStringOrEmpty(*claims, "iss") != "https://luxxle.com" ||
      FindStringOrEmpty(*claims, "aud") != "luxxle-desktop-offline" ||
      FindStringOrEmpty(*claims, "sub") != user_id ||
      FindStringOrEmpty(*claims, "device_id") != device_id ||
      FindStringOrEmpty(*claims, "membership") != "exclusive-preview" ||
      claims->FindInt("cost") != 0 || claims->FindBool("offline") != true ||
      FindStringOrEmpty(*claims, "registered_to").empty() ||
      FindStringOrEmpty(*claims, "registered_to").size() > 254 ||
      FindStringOrEmpty(*claims, "email").empty() ||
      FindStringOrEmpty(*claims, "email").size() > 254) {
    return std::nullopt;
  }
  return claims;
}

base::DictValue LuxxleAccountService::GetMembership() const {
  if (prefs_) {
    auto claims = VerifyMembershipReceipt(ReadEncryptedPref(prefs::kEncryptedMembership),
        prefs_->GetString(prefs::kUserId), prefs_->GetString(prefs::kDeviceId),
        kMembershipPublicKeyBase64);
    if (claims) {
      return base::DictValue().Set("state", "approved")
          .Set("registeredTo", FindStringOrEmpty(*claims, "registered_to"))
          .Set("email", FindStringOrEmpty(*claims, "email"))
          .Set("offline", true).Set("free", true);
    }
  }
  return base::DictValue().Set("state", IsSignedIn() ? "invitation_required" : "unregistered")
      .Set("registeredTo", "").Set("email", "").Set("offline", false).Set("free", true);
}

void LuxxleAccountService::RefreshMembership(bool force) {
  if (!prefs_ || !url_loader_factory_ || !IsSignedIn() || membership_loader_ ||
      (!force && base::Time::Now() - prefs_->GetTime(prefs::kMembershipLastChecked) < base::Hours(24))) {
    return;
  }
  std::string json;
  base::JSONWriter::Write(base::DictValue()
      .Set("action", "membership")
      .Set("refresh_token", ReadEncryptedPref(prefs::kEncryptedRefreshToken))
      .Set("device_id", prefs_->GetString(prefs::kDeviceId)), &json);
  auto request = std::make_unique<network::ResourceRequest>();
  request->url = GURL(kTokenEndpoint);
  request->method = "POST";
  request->credentials_mode = network::mojom::CredentialsMode::kOmit;
  membership_loader_ = network::SimpleURLLoader::Create(
      std::move(request), GetLuxxleAccountTrafficAnnotation());
  membership_loader_->SetTimeoutDuration(base::Seconds(15));
  membership_loader_->AttachStringForUpload(json, "application/json");
  membership_loader_->DownloadToString(url_loader_factory_.get(),
      base::BindOnce(&LuxxleAccountService::OnMembershipComplete,
          weak_factory_.GetWeakPtr(), prefs_->GetString(prefs::kUserId)), kMaxAuthResponseBytes);
}

void LuxxleAccountService::OnMembershipComplete(
    std::string user_id, std::optional<std::string> response_body) {
  membership_loader_.reset();
  if (!prefs_ || user_id != prefs_->GetString(prefs::kUserId) || !response_body) {
    return;
  }
  auto response = base::JSONReader::ReadDict(*response_body, base::JSON_PARSE_RFC);
  const auto* membership = response ? response->FindDict("membership") : nullptr;
  if (!membership || response->FindBool("ok") != true) {
    return;
  }
  const auto state = FindStringOrEmpty(*membership, "state");
  if (state == "approved") {
    const auto receipt = FindStringOrEmpty(*membership, "receipt");
    if (!VerifyMembershipReceipt(receipt, user_id, prefs_->GetString(prefs::kDeviceId),
        kMembershipPublicKeyBase64)) {
      return;
    }
    std::string ciphertext;
    if (!encryptor_ || !encryptor_->EncryptString(receipt, &ciphertext)) {
      return;
    }
    prefs_->SetString(prefs::kEncryptedMembership, base::Base64Encode(ciphertext));
  } else if (state == "revoked" || state == "invitation_required") {
    prefs_->SetString(prefs::kEncryptedMembership, "");
  } else {
    return;
  }
  prefs_->SetTime(prefs::kMembershipLastChecked, base::Time::Now());
}

void LuxxleAccountService::EnsureProfileAttributes() {
  if (!profile_ || !IsSignedIn() || profile_attributes_update_started_) {
    return;
  }

  // OSCrypt can complete synchronously while ProfileImpl is still constructing
  // the profile. ImageFetcherService requires the database installed afterward.
  auto* profile_key = profile_->GetProfileKey();
  if (!profile_key || !profile_key->GetProtoDatabaseProvider()) {
    return;
  }

  profile_attributes_update_started_ = true;
  UpdateProfileAttributesFromSignedInState();
}

void LuxxleAccountService::OnNetworkChanged(
    net::NetworkChangeNotifier::ConnectionType type) {
  if (type != net::NetworkChangeNotifier::CONNECTION_NONE) {
    ValidateSession();
  }
}

void LuxxleAccountService::OnWebLogout() {
  validation_loader_.reset();
  ValidateSession();
}

bool LuxxleAccountService::NeedsReauthentication() const {
  return prefs_ && prefs_->GetString(prefs::kAuthState) == "reauth_required";
}

void LuxxleAccountService::ValidateSession() {
  RetryPendingLogout();
  if (validation_loader_ || !url_loader_factory_ || !prefs_) {
    return;
  }
  base::DictValue body;
  if (IsSignedIn()) {
    body.Set("action", "validate");
    const auto now = base::TimeTicks::Now();
    if (now >= next_avatar_check_) {
      body.Set("include_profile_image", true);
      next_avatar_check_ = now + base::Minutes(5);
    }
    body.Set("refresh_access", prefs_->GetTime(prefs::kAccessTokenExpiration) <=
                                   base::Time::Now() + base::Minutes(6));
    body.Set("device_id", GetOrCreateDeviceId());
    body.Set("refresh_token", ReadEncryptedPref(prefs::kEncryptedRefreshToken));
  } else if (NeedsReauthentication()) {
    const auto ticket = ReadEncryptedPref(prefs::kLogoutTicket);
    if (ticket.empty()) {
      return;
    }
    body.Set("action", "check_deleted");
    body.Set("ticket", ticket);
  } else {
    return;
  }
  std::string json;
  if (!base::JSONWriter::Write(base::Value(std::move(body)), &json)) {
    return;
  }
  auto request = std::make_unique<network::ResourceRequest>();
  request->url = GURL(kTokenEndpoint);
  request->method = "POST";
  request->redirect_mode = network::mojom::RedirectMode::kError;
  request->credentials_mode = network::mojom::CredentialsMode::kOmit;
  validation_loader_ = network::SimpleURLLoader::Create(
      std::move(request), GetLuxxleAccountTrafficAnnotation());
  validation_loader_->SetTimeoutDuration(base::Seconds(20));
  validation_loader_->AttachStringForUpload(std::move(json),
                                            "application/json");
  validation_loader_->DownloadToString(
      url_loader_factory_.get(),
      base::BindOnce(&LuxxleAccountService::OnSessionValidated,
                     weak_factory_.GetWeakPtr()),
      kMaxAuthResponseBytes);
}

void LuxxleAccountService::OnSessionValidated(
    std::optional<std::string> body) {
  validation_loader_.reset();
  if (!body) {
    retry_timer_.Start(FROM_HERE, retry_delay_, this,
                       &LuxxleAccountService::ValidateSession);
    retry_delay_ = std::min(retry_delay_ * 2, base::Minutes(5));
    return;
  }
  retry_timer_.Stop();
  retry_delay_ = base::Seconds(5);
  auto result = base::JSONReader::Read(*body, base::JSON_PARSE_RFC);
  if (result && result->is_dict() &&
      result->GetDict().FindBool("active") == false) {
    if (result->GetDict().FindBool("account_deleted").value_or(false)) {
      prefs_->ClearPref(prefs::kLogoutTicket);
      SignOut();
      return;
    }
    prefs_->SetString(prefs::kEncryptedAccessToken, "");
    prefs_->SetString(prefs::kEncryptedRefreshToken, "");
    prefs_->SetString(prefs::kAuthState, "reauth_required");
  } else if (result && result->is_dict() &&
             result->GetDict().FindBool("active") == true) {
    const auto& data = result->GetDict();
    const auto* photo = data.FindDict("profile_image");
    if (photo && IsSignedIn()) {
      const auto* subject = photo->FindString("user_id");
      const auto* image_url = photo->FindString("url");
      const GURL url(image_url ? *image_url : std::string());
      if (subject && *subject == prefs_->GetString(prefs::kUserId) &&
          url.is_valid() && url.SchemeIs(url::kHttpsScheme)) {
        next_avatar_check_ = base::TimeTicks::Now() + base::Hours(6);
        if (*image_url != GetAvatarUrl()) {
          prefs_->SetString(prefs::kAvatarUrl, *image_url);
          profile_attributes_update_started_ = false;
        }
      }
    }
    if (avatar_fetch_failed_) {
      profile_attributes_update_started_ = false;
      avatar_fetch_failed_ = false;
    }
    EnsureProfileAttributes();
    const auto* access = data.FindString("access_token");
    const auto seconds = data.FindInt("expires_in");
    if (access && seconds && *seconds > 0 &&
        StoreEncryptedPref(prefs::kEncryptedAccessToken, *access)) {
      prefs_->SetTime(prefs::kAccessTokenExpiration,
                      base::Time::Now() + base::Seconds(*seconds));
    }
  }
}

GURL LuxxleAccountService::GetLogoutUrl() const {
  return net::AppendQueryParameter(GURL("https://luxxle.com/logout"), "linked",
                                   prefs_->GetString(prefs::kWebSession));
}

void LuxxleAccountService::RetryPendingLogout() {
  if (!encryptor_ || logout_loader_ || !prefs_ || !url_loader_factory_) {
    return;
  }
  const auto& pending = prefs_->GetList(prefs::kPendingLogouts);
  if (pending.empty()) {
    return;
  }
  std::string bytes;
  std::string ticket;
  if (!pending.front().is_string() ||
      !base::Base64Decode(pending.front().GetString(), &bytes) ||
      !encryptor_->DecryptString(bytes, &ticket)) {
    return;
  }
  base::DictValue body;
  body.Set("action", "revoke");
  body.Set("ticket", std::move(ticket));
  std::string json;
  if (!base::JSONWriter::Write(base::Value(std::move(body)), &json)) {
    return;
  }
  auto request = std::make_unique<network::ResourceRequest>();
  request->url = GURL(kTokenEndpoint);
  request->method = "POST";
  request->redirect_mode = network::mojom::RedirectMode::kError;
  request->credentials_mode = network::mojom::CredentialsMode::kOmit;
  logout_loader_ = network::SimpleURLLoader::Create(
      std::move(request), GetLuxxleAccountTrafficAnnotation());
  logout_loader_->SetTimeoutDuration(base::Seconds(20));
  logout_loader_->AttachStringForUpload(std::move(json), "application/json");
  logout_loader_->DownloadToString(
      url_loader_factory_.get(),
      base::BindOnce(&LuxxleAccountService::OnLogoutComplete,
                     weak_factory_.GetWeakPtr()),
      kMaxAuthResponseBytes);
}

void LuxxleAccountService::OnLogoutComplete(std::optional<std::string> body) {
  logout_loader_.reset();
  auto result =
      body ? base::JSONReader::Read(*body, base::JSON_PARSE_RFC) : std::nullopt;
  if (!result || !result->is_dict() ||
      !result->GetDict().FindBool("complete").value_or(false)) {
    return;
  }
  auto pending = prefs_->GetList(prefs::kPendingLogouts).Clone();
  if (!pending.empty()) {
    pending.erase(pending.begin());
    prefs_->SetList(prefs::kPendingLogouts, std::move(pending));
    RetryPendingLogout();
  }
}

bool LuxxleAccountService::StoreEncryptedPref(const char* pref_name,
                                              const std::string& value) {
  std::string encrypted;
  if (!encryptor_ || !encryptor_->EncryptString(value, &encrypted)) {
    return false;
  }

  prefs_->SetString(pref_name, base::Base64Encode(encrypted));
  return true;
}

void LuxxleAccountService::SignOut() {
  if (!prefs_) {
    return;
  }

  const auto& ticket = prefs_->GetString(prefs::kLogoutTicket);
  if (!ticket.empty()) {
    auto pending = prefs_->GetList(prefs::kPendingLogouts).Clone();
    pending.Append(ticket);
    prefs_->SetList(prefs::kPendingLogouts, std::move(pending));
  }
  prefs_->ClearPref(prefs::kWebSession);
  prefs_->ClearPref(prefs::kLogoutTicket);
  RetryPendingLogout();
  validation_loader_.reset();
  token_exchange_loader_.reset();
  prefs_->ClearPref(prefs::kPendingUser);
  membership_loader_.reset();
  prefs_->SetString(prefs::kEncryptedMembership, "");
  prefs_->SetTime(prefs::kMembershipLastChecked, base::Time());
  profile_attributes_update_started_ = false;
  prefs_->SetString(prefs::kAuthState, kSignedOutState);
  prefs_->SetString(prefs::kPendingAuthState, "");
  prefs_->SetString(prefs::kUserId, "");
  prefs_->SetString(prefs::kEmail, "");
  prefs_->SetString(prefs::kDisplayName, "");
  prefs_->SetString(prefs::kAvatarUrl, "");
  prefs_->SetString(prefs::kEncryptedRefreshToken, "");
  prefs_->SetString(prefs::kEncryptedAccessToken, "");
  prefs_->SetTime(prefs::kAccessTokenExpiration, base::Time());

  if (profile_ && g_browser_process && g_browser_process->profile_manager()) {
    ProfileAttributesEntry* entry =
        g_browser_process->profile_manager()
            ->GetProfileAttributesStorage()
            .GetProfileAttributesWithPath(profile_->GetPath());
    if (entry) {
      entry->SetIsUsingGAIAPicture(false);
      entry->SetGAIAName(std::u16string());
      entry->SetGAIAGivenName(std::u16string());
      entry->SetGAIAPicture(std::string(), gfx::Image());
    }
  }
}

void LuxxleAccountService::HandleAuthCallbackUrl(const GURL& url,
                                                 AuthCallback callback) {
  if (!prefs_ || !url_loader_factory_ || !IsAuthCompleteUrl(url)) {
    std::move(callback).Run(false);
    return;
  }

  std::string code;
  std::string state;
  if (!net::GetValueForKeyInQuery(url, "code", &code) ||
      !net::GetValueForKeyInQuery(url, "state", &state) || code.empty() ||
      state.empty() || state != prefs_->GetString(prefs::kPendingAuthState)) {
    std::move(callback).Run(false);
    return;
  }

  if (!encryptor_) {
    if (!g_browser_process || !g_browser_process->os_crypt_async()) {
      std::move(callback).Run(false);
      return;
    }
    g_browser_process->os_crypt_async()->GetInstance(
        base::BindOnce(&LuxxleAccountService::OnAuthEncryptorReady,
                       weak_factory_.GetWeakPtr(), url, std::move(callback)));
    return;
  }
  if (!encryptor_->IsEncryptionAvailable()) {
    std::move(callback).Run(false);
    return;
  }

  base::DictValue request_body;
  request_body.Set("code", code);
  request_body.Set("device_id", GetOrCreateDeviceId());
  request_body.Set("source", "browser");

  std::string request_json;
  if (!base::JSONWriter::Write(base::Value(std::move(request_body)),
                               &request_json)) {
    std::move(callback).Run(false);
    return;
  }

  auto resource_request = std::make_unique<network::ResourceRequest>();
  resource_request->url = GURL(kTokenEndpoint);
  resource_request->method = "POST";
  resource_request->credentials_mode = network::mojom::CredentialsMode::kOmit;

  token_exchange_loader_ = network::SimpleURLLoader::Create(
      std::move(resource_request), GetLuxxleAccountTrafficAnnotation());
  token_exchange_loader_->AttachStringForUpload(std::move(request_json),
                                                "application/json");
  token_exchange_loader_->DownloadToString(
      url_loader_factory_.get(),
      base::BindOnce(&LuxxleAccountService::OnTokenExchangeComplete,
                     weak_factory_.GetWeakPtr(), std::move(callback)),
      kMaxAuthResponseBytes);
}

std::string LuxxleAccountService::GetOrCreateDeviceId() {
  std::string device_id = prefs_->GetString(prefs::kDeviceId);
  if (device_id.empty()) {
    device_id = base::Uuid::GenerateRandomV4().AsLowercaseString();
    prefs_->SetString(prefs::kDeviceId, device_id);
  }
  return device_id;
}

std::string LuxxleAccountService::ReadEncryptedPref(
    const char* pref_name) const {
  if (!prefs_ || !encryptor_) {
    return std::string();
  }
  const std::string encoded = prefs_->GetString(pref_name);
  if (encoded.empty()) {
    return std::string();
  }

  std::string encrypted;
  if (!base::Base64Decode(encoded, &encrypted)) {
    return std::string();
  }

  std::string decrypted;
  if (!encryptor_->DecryptString(encrypted, &decrypted)) {
    return std::string();
  }
  return decrypted;
}

bool LuxxleAccountService::StoreSignedInState(const base::DictValue& response) {
  if (!prefs_ || !encryptor_) {
    return false;
  }
  const std::string* access_token = response.FindString("access_token");
  const std::string* refresh_token = response.FindString("refresh_token");
  const base::DictValue* user = response.FindDict("user");
  if (!access_token || access_token->empty() || !refresh_token ||
      refresh_token->empty() || !user) {
    return false;
  }

  const std::string user_id = FindStringOrEmpty(*user, "id");
  const auto& expected = prefs_->GetString(prefs::kPendingUser);
  if ((!expected.empty() && user_id != expected) || user_id.empty() ||
      (NeedsReauthentication() && user_id != prefs_->GetString(prefs::kUserId))) {
    return false;
  }

  // Encrypt both tokens before changing prefs; never persist a partial session.
  std::string encrypted_membership;
  const auto* membership = response.FindDict("membership");
  if (membership && FindStringOrEmpty(*membership, "state") == "approved") {
    const auto receipt = FindStringOrEmpty(*membership, "receipt");
    if (!VerifyMembershipReceipt(receipt, user_id, GetOrCreateDeviceId(),
            kMembershipPublicKeyBase64) ||
        !encryptor_->EncryptString(receipt, &encrypted_membership)) {
      return false;
    }
  }
  std::string encrypted_logout;
  const auto ticket = FindStringOrEmpty(response, "logout_ticket");
  if (!ticket.empty() && !encryptor_->EncryptString(ticket, &encrypted_logout)) {
    return false;
  }
  std::string encrypted_access_token;
  std::string encrypted_refresh_token;
  if (!encryptor_->EncryptString(*access_token, &encrypted_access_token) ||
      !encryptor_->EncryptString(*refresh_token, &encrypted_refresh_token)) {
    return false;
  }
  prefs_->SetString(prefs::kEncryptedAccessToken,
                    base::Base64Encode(encrypted_access_token));
  prefs_->SetString(prefs::kEncryptedRefreshToken,
                    base::Base64Encode(encrypted_refresh_token));
  validation_loader_.reset();
  prefs_->ClearPref(prefs::kPendingUser);
  prefs_->SetString(prefs::kLogoutTicket, base::Base64Encode(encrypted_logout));
  prefs_->SetString(prefs::kWebSession, FindStringOrEmpty(response, "web_session"));
  membership_loader_.reset();
  prefs_->SetTime(prefs::kMembershipLastChecked, base::Time::Now());

  const int expires_in_seconds = response.FindInt("expires_in").value_or(900);
  prefs_->SetString(prefs::kUserId, user_id);
  prefs_->SetString(prefs::kEmail,
                    FindFirstStringOrEmpty(*user, {"email", "email_address"}));
  prefs_->SetString(prefs::kDisplayName, BuildDisplayName(*user));
  prefs_->SetString(
      prefs::kAvatarUrl,
      FindFirstStringOrEmpty(*user, {"avatar_url", "image_url", "picture",
                                     "profile_image_url", "profile_pic"}));
  next_avatar_check_ = base::TimeTicks();
  avatar_fetch_failed_ = false;
  prefs_->SetString(prefs::kAuthState, kSignedInState);
  prefs_->SetString(prefs::kPendingAuthState, "");
  prefs_->SetTime(prefs::kAccessTokenExpiration,
                  base::Time::Now() + base::Seconds(expires_in_seconds));
  prefs_->SetString(prefs::kEncryptedMembership, base::Base64Encode(encrypted_membership));

  profile_attributes_update_started_ = false;
  EnsureProfileAttributes();
  return true;
}

void LuxxleAccountService::UpdateProfileAttributesFromSignedInState() {
  if (!profile_ || !g_browser_process ||
      !g_browser_process->profile_manager()) {
    return;
  }

  ProfileAttributesEntry* entry =
      g_browser_process->profile_manager()
          ->GetProfileAttributesStorage()
          .GetProfileAttributesWithPath(profile_->GetPath());
  if (!entry) {
    return;
  }

  const std::string display_name = GetDisplayName();
  const std::string email = GetEmail();
  if (!display_name.empty()) {
    entry->SetGAIAName(base::UTF8ToUTF16(display_name));
    const std::vector<std::string> parts = base::SplitString(
        display_name, " ", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY);
    entry->SetGAIAGivenName(parts.empty() ? base::UTF8ToUTF16(display_name)
                                          : base::UTF8ToUTF16(parts.front()));
  } else if (!email.empty()) {
    entry->SetGAIAName(base::UTF8ToUTF16(email));
    entry->SetGAIAGivenName(
        base::UTF8ToUTF16(email.substr(0, email.find('@'))));
  }

  const std::string avatar_url = GetAvatarUrl();
  if (!avatar_url.empty()) {
    FetchAvatarImage(avatar_url);
  }
}

void LuxxleAccountService::FetchAvatarImage(const std::string& avatar_url) {
  if (!profile_) {
    return;
  }

  GURL url(avatar_url);
  if (!url.is_valid() && base::StartsWith(avatar_url, "/")) {
    url = GURL("https://luxxle.com" + avatar_url);
  }
  if (!url.is_valid() || !url.SchemeIsHTTPOrHTTPS()) {
    return;
  }

  auto* image_fetcher_service =
      ImageFetcherServiceFactory::GetForKey(profile_->GetProfileKey());
  if (!image_fetcher_service) {
    return;
  }

  image_fetcher::ImageFetcher* image_fetcher =
      image_fetcher_service->GetImageFetcher(
          image_fetcher::ImageFetcherConfig::kInMemoryWithDiskCache);
  if (!image_fetcher) {
    return;
  }

  image_fetcher->FetchImage(
      url,
      base::BindOnce(&LuxxleAccountService::OnAvatarImageFetched,
                     weak_factory_.GetWeakPtr(),
                     prefs_->GetString(prefs::kUserId), avatar_url),
      image_fetcher::ImageFetcherParams(GetLuxxleAvatarTrafficAnnotation(),
                                        "LuxxleAccountAvatar"));
}

void LuxxleAccountService::OnAvatarImageFetched(
    std::string user_id,
    std::string avatar_url,
    const gfx::Image& image,
    const image_fetcher::RequestMetadata& request_metadata) {
  if (!profile_ || !IsSignedIn() || user_id != prefs_->GetString(prefs::kUserId) ||
      avatar_url != GetAvatarUrl() || !g_browser_process ||
      !g_browser_process->profile_manager()) {
    return;
  }
  avatar_fetch_failed_ = image.IsEmpty();
  if (avatar_fetch_failed_) {
    return;
  }

  ProfileAttributesEntry* entry =
      g_browser_process->profile_manager()
          ->GetProfileAttributesStorage()
          .GetProfileAttributesWithPath(profile_->GetPath());
  if (!entry) {
    return;
  }

  entry->SetGAIAPicture(avatar_url, image);
  entry->SetIsUsingGAIAPicture(true);
}

void LuxxleAccountService::OnTokenExchangeComplete(
    AuthCallback callback,
    std::optional<std::string> response_body) {
  token_exchange_loader_.reset();

  if (!response_body || response_body->empty()) {
    std::move(callback).Run(false);
    return;
  }

  std::optional<base::Value> response =
      base::JSONReader::Read(*response_body, base::JSON_PARSE_RFC);
  if (!response || !response->is_dict()) {
    std::move(callback).Run(false);
    return;
  }

  const base::DictValue& response_dict = response->GetDict();
  if (!response_dict.FindBool("ok").value_or(true)) {
    std::move(callback).Run(false);
    return;
  }

  std::move(callback).Run(StoreSignedInState(response_dict));
}

}  // namespace luxxle_account
