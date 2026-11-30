/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_LUXXLE_ACCOUNT_LUXXLE_ACCOUNT_SERVICE_H_
#define BRAVE_BROWSER_LUXXLE_ACCOUNT_LUXXLE_ACCOUNT_SERVICE_H_

#include <memory>
#include <optional>
#include <string>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/scoped_refptr.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "base/values.h"
#include "base/timer/timer.h"
#include "net/base/network_change_notifier.h"
#include "chrome/browser/profiles/profile_observer.h"
#include "components/keyed_service/core/keyed_service.h"
#include "url/gurl.h"

class PrefService;
class Profile;

namespace gfx {
class Image;
}  // namespace gfx

namespace image_fetcher {
struct RequestMetadata;
}  // namespace image_fetcher

namespace network {
class SharedURLLoaderFactory;
class SimpleURLLoader;
}  // namespace network

namespace os_crypt_async {
class Encryptor;
}  // namespace os_crypt_async

namespace luxxle_account {

class LuxxleAccountService : public KeyedService, public ProfileObserver,
                             public net::NetworkChangeNotifier::NetworkChangeObserver {
 public:
  using AuthCallback = base::OnceCallback<void(bool)>;

  LuxxleAccountService(
      Profile* profile,
      scoped_refptr<network::SharedURLLoaderFactory> url_loader_factory);
  LuxxleAccountService(const LuxxleAccountService&) = delete;
  LuxxleAccountService& operator=(const LuxxleAccountService&) = delete;
  ~LuxxleAccountService() override;
  void Shutdown() override;

  static bool IsAuthCompleteUrl(const GURL& url);

  GURL GetLoginUrl(const std::string& expected_user = {});

  bool IsSignedIn() const;
  std::string GetEmail() const;
  std::string GetDisplayName() const;
  std::string GetAvatarUrl() const;
  base::DictValue GetMembership() const;
  void RefreshMembership(bool force = false);

  void EnsureProfileAttributes();
  bool NeedsReauthentication() const;
  void OnWebLogout();
  GURL GetLogoutUrl() const;
  void SignOut();
  void HandleAuthCallbackUrl(const GURL& url, AuthCallback callback);

 private:
  friend class LuxxleAccountServiceTest;

  void ValidateSession();
  void OnNetworkChanged(
      net::NetworkChangeNotifier::ConnectionType type) override;
  bool StoreEncryptedPref(const char* pref_name, const std::string& value);
  void RetryPendingLogout();
  void OnLogoutComplete(std::optional<std::string> body);
  void OnSessionValidated(std::optional<std::string> body);

  void OnProfileInitializationComplete(Profile* profile) override;
  void OnEncryptorReady(scoped_refptr<os_crypt_async::Encryptor> encryptor);
  void OnAuthEncryptorReady(GURL url,
                            AuthCallback callback,
                            scoped_refptr<os_crypt_async::Encryptor> encryptor);
  std::string GetOrCreateDeviceId();
  std::string ReadEncryptedPref(const char* pref_name) const;
  bool StoreSignedInState(const base::DictValue& response);
  static std::optional<base::DictValue> VerifyMembershipReceipt(
      const std::string& receipt, const std::string& user_id,
      const std::string& device_id, const std::string& public_key_base64);
  void OnMembershipComplete(std::string user_id,
                            std::optional<std::string> response_body);
  void UpdateProfileAttributesFromSignedInState();
  void FetchAvatarImage(const std::string& avatar_url);
  void OnAvatarImageFetched(
      std::string user_id,
      std::string avatar_url,
      const gfx::Image& image,
      const image_fetcher::RequestMetadata& request_metadata);
  void OnTokenExchangeComplete(AuthCallback callback,
                               std::optional<std::string> response_body);

  raw_ptr<Profile> profile_ = nullptr;
  raw_ptr<PrefService> prefs_ = nullptr;
  scoped_refptr<network::SharedURLLoaderFactory> url_loader_factory_;
  std::unique_ptr<network::SimpleURLLoader> token_exchange_loader_;
  std::unique_ptr<network::SimpleURLLoader> membership_loader_;
  scoped_refptr<os_crypt_async::Encryptor> encryptor_;
  std::unique_ptr<network::SimpleURLLoader> logout_loader_;
  base::RepeatingTimer validation_timer_;
  base::OneShotTimer retry_timer_;
  base::TimeDelta retry_delay_ = base::Seconds(5);
  std::unique_ptr<network::SimpleURLLoader> validation_loader_;
  bool profile_attributes_update_started_ = false;
  bool avatar_fetch_failed_ = false;
  base::TimeTicks next_avatar_check_;
  base::ScopedObservation<Profile, ProfileObserver> profile_observation_{this};

  base::WeakPtrFactory<LuxxleAccountService> weak_factory_{this};
};

}  // namespace luxxle_account

#endif  // BRAVE_BROWSER_LUXXLE_ACCOUNT_LUXXLE_ACCOUNT_SERVICE_H_
