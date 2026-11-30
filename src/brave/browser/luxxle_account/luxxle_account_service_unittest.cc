/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/luxxle_account/luxxle_account_service.h"

#include <memory>
#include <utility>

#include "base/base64.h"
#include "base/base64url.h"
#include "base/containers/span.h"
#include "base/json/json_writer.h"
#include "crypto/keypair.h"
#include "crypto/sign.h"
#include "base/test/task_environment.h"
#include "base/test/test_future.h"
#include "brave/browser/luxxle_account/luxxle_account_prefs.h"
#include "chrome/browser/browser_process.h"
#include "components/os_crypt/async/browser/test_utils.h"
#include "components/prefs/testing_pref_service.h"
#include "services/network/public/cpp/weak_wrapper_shared_url_loader_factory.h"
#include "services/network/test/test_url_loader_factory.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace luxxle_account {

class LuxxleAccountServiceTest : public testing::Test {
 protected:
  void SetUp() override {
    prefs::RegisterProfilePrefs(prefs_.registry());
    if (g_browser_process && g_browser_process->os_crypt_async()) {
      base::test::TestFuture<scoped_refptr<os_crypt_async::Encryptor>> ready;
      g_browser_process->os_crypt_async()->GetInstance(ready.GetCallback());
      ASSERT_TRUE(ready.Wait());
    }
    service_ = std::make_unique<LuxxleAccountService>(
        nullptr, url_loader_factory_.GetSafeWeakWrapper());
    service_->prefs_ = &prefs_;
    service_->OnEncryptorReady(encryptor_);
  }

  void TearDown() override {
    if (service_) {
      service_->Shutdown();
    }
  }

  base::DictValue Response() {
    return base::DictValue()
        .Set("access_token", "test-access-token")
        .Set("refresh_token", "test-refresh-token")
        .Set("user", base::DictValue().Set("id", "test-user"));
  }

  bool Store(const base::DictValue& response) {
    return service_->StoreSignedInState(response);
  }

  bool VerifyReceipt(const std::string& receipt, const std::string& key,
                     const std::string& user = "user_Synthetic",
                     const std::string& device = "synthetic-device") {
    return LuxxleAccountService::VerifyMembershipReceipt(receipt, user, device, key).has_value();
  }

  std::string Receipt(const crypto::keypair::PrivateKey& key,
                      std::string audience = "luxxle-desktop-offline") {
    std::string header, payload, encoded_header, encoded_payload, signature;
    base::JSONWriter::Write(base::DictValue().Set("alg", "PS256")
        .Set("typ", "luxxle-membership+jwt").Set("kid", "luxxle-browser-membership-v1"), &header);
    base::JSONWriter::Write(base::DictValue().Set("iss", "https://luxxle.com")
        .Set("aud", audience).Set("sub", "user_Synthetic")
        .Set("device_id", "synthetic-device").Set("membership", "exclusive-preview")
        .Set("registered_to", "Avery Sample").Set("email", "member@example.test")
        .Set("cost", 0).Set("offline", true).Set("iat", 1), &payload);
    base::Base64UrlEncode(header, base::Base64UrlEncodePolicy::OMIT_PADDING, &encoded_header);
    base::Base64UrlEncode(payload, base::Base64UrlEncodePolicy::OMIT_PADDING, &encoded_payload);
    const std::string message = encoded_header + "." + encoded_payload;
    const auto bytes = crypto::sign::Sign(crypto::sign::RSA_PSS_SHA256, key, base::as_byte_span(message));
    base::Base64UrlEncode(bytes, base::Base64UrlEncodePolicy::OMIT_PADDING, &signature);
    return message + "." + signature;
  }

  void ValidateWith(const char* response) {
    service_->OnSessionValidated(std::string(response));
  }

  void SetEncryptor(scoped_refptr<os_crypt_async::Encryptor> encryptor) {
    service_->OnEncryptorReady(std::move(encryptor));
  }

  void CompleteEncryptorWait(const GURL& url,
                             LuxxleAccountService::AuthCallback callback) {
    service_->OnAuthEncryptorReady(url, std::move(callback), encryptor_);
  }

  base::test::TaskEnvironment task_environment_;
  TestingPrefServiceSimple prefs_;
  network::TestURLLoaderFactory url_loader_factory_;
  scoped_refptr<os_crypt_async::TestEncryptor> encryptor_ =
      os_crypt_async::GetTestEncryptorForTesting();
  std::unique_ptr<LuxxleAccountService> service_;
};

TEST_F(LuxxleAccountServiceTest, StoresOnlyCiphertextAndRestoresSignIn) {
  ASSERT_TRUE(Store(Response()));
  EXPECT_TRUE(service_->IsSignedIn());
  const std::string encoded = prefs_.GetString(prefs::kEncryptedRefreshToken);
  std::string ciphertext;
  ASSERT_TRUE(base::Base64Decode(encoded, &ciphertext));
  EXPECT_NE(ciphertext, "test-refresh-token");
  std::string plaintext;
  ASSERT_TRUE(encryptor_->DecryptString(ciphertext, &plaintext));
  EXPECT_EQ(plaintext, "test-refresh-token");

  SetEncryptor(nullptr);
  EXPECT_FALSE(service_->IsSignedIn());
  EXPECT_EQ(prefs_.GetString(prefs::kEncryptedRefreshToken), encoded);
  SetEncryptor(encryptor_);
  EXPECT_TRUE(service_->IsSignedIn());
}

TEST_F(LuxxleAccountServiceTest, ValidationReplacesLegacyPhotoForCurrentUser) {
  ASSERT_TRUE(Store(Response()));
  const std::string placeholder = "https://luxxle.com/assets/images/defaultuser.png";
  prefs_.SetString(prefs::kAvatarUrl, placeholder);
  ValidateWith(R"({"active":true,"profile_image":{"user_id":"other","url":"https://img.clerk.com/other"}})");
  EXPECT_EQ(service_->GetAvatarUrl(), placeholder);
  ValidateWith(R"({"active":true,"profile_image":{"user_id":"test-user","url":"https://img.clerk.com/photo"}})");
  EXPECT_EQ(service_->GetAvatarUrl(), "https://img.clerk.com/photo");
  ValidateWith(R"({"active":true})");
  EXPECT_EQ(service_->GetAvatarUrl(), "https://img.clerk.com/photo");
}

TEST_F(LuxxleAccountServiceTest, EncryptionFailureDoesNotChangeStoredTokens) {
  ASSERT_TRUE(Store(Response()));
  const std::string old_access = prefs_.GetString(prefs::kEncryptedAccessToken);
  const std::string old_refresh =
      prefs_.GetString(prefs::kEncryptedRefreshToken);
  SetEncryptor(os_crypt_async::GetTestEncryptorWithoutKeysForTesting());
  EXPECT_FALSE(Store(Response()));
  EXPECT_EQ(prefs_.GetString(prefs::kEncryptedAccessToken), old_access);
  EXPECT_EQ(prefs_.GetString(prefs::kEncryptedRefreshToken), old_refresh);
}

TEST_F(LuxxleAccountServiceTest, RejectsEmptyTokensAndCorruptCiphertext) {
  auto response = Response();
  response.Set("refresh_token", "");
  EXPECT_FALSE(Store(response));
  EXPECT_TRUE(prefs_.GetString(prefs::kEncryptedAccessToken).empty());
  ASSERT_TRUE(Store(Response()));
  prefs_.SetString(prefs::kEncryptedRefreshToken, "not valid base64!");
  EXPECT_FALSE(service_->IsSignedIn());
}

TEST_F(LuxxleAccountServiceTest, SignOutWhileWaitingCannotRestartLogin) {
  prefs_.SetString(prefs::kPendingAuthState, "test-state");
  service_->SignOut();
  base::test::TestFuture<bool> result;
  CompleteEncryptorWait(GURL("https://luxxle.com/browser-auth/"
                             "complete?code=test&state=test-state"),
                        result.GetCallback());
  EXPECT_FALSE(result.Get());
  EXPECT_EQ(url_loader_factory_.NumPending(), 0);
  EXPECT_FALSE(service_->IsSignedIn());
  EXPECT_TRUE(prefs_.GetString(prefs::kEncryptedRefreshToken).empty());
}

TEST_F(LuxxleAccountServiceTest, ShutdownRejectsAuthAndStorage) {
  service_->Shutdown();
  EXPECT_FALSE(Store(Response()));
  base::test::TestFuture<bool> result;
  service_->HandleAuthCallbackUrl(GURL("https://luxxle.com/browser-auth/"
                                       "complete?code=test&state=test-state"),
                                  result.GetCallback());
  EXPECT_FALSE(result.Get());
  EXPECT_FALSE(service_->IsSignedIn());
}

TEST_F(LuxxleAccountServiceTest, MembershipVerifiesOfflineWithoutTokenExpiry) {
  const auto key = crypto::keypair::PrivateKey::GenerateRsa2048();
  const auto public_key = base::Base64Encode(key.ToSubjectPublicKeyInfo());
  EXPECT_TRUE(VerifyReceipt(Receipt(key), public_key));
  EXPECT_EQ(url_loader_factory_.NumPending(), 0);
}

TEST_F(LuxxleAccountServiceTest, MembershipRejectsCopiedTamperedAndWrongPurposeReceipts) {
  const auto key = crypto::keypair::PrivateKey::GenerateRsa2048();
  const auto public_key = base::Base64Encode(key.ToSubjectPublicKeyInfo());
  const auto receipt = Receipt(key);
  EXPECT_FALSE(VerifyReceipt(receipt, public_key, "different-user"));
  EXPECT_FALSE(VerifyReceipt(receipt, public_key, "user_Synthetic", "different-device"));
  EXPECT_FALSE(VerifyReceipt(Receipt(key, "other-purpose"), public_key));
  auto tampered = receipt;
  tampered[10] = tampered[10] == 'a' ? 'b' : 'a';
  EXPECT_FALSE(VerifyReceipt(tampered, public_key));
  EXPECT_FALSE(VerifyReceipt(receipt, base::Base64Encode(
      crypto::keypair::PrivateKey::GenerateRsa2048().ToSubjectPublicKeyInfo())));
}

TEST_F(LuxxleAccountServiceTest, InvalidMembershipCannotChangeAnExistingSession) {
  ASSERT_TRUE(Store(Response()));
  const auto before = prefs_.GetString(prefs::kEncryptedRefreshToken);
  auto response = Response();
  response.Set("membership", base::DictValue().Set("state", "approved").Set("receipt", "forged"));
  EXPECT_FALSE(Store(response));
  EXPECT_EQ(prefs_.GetString(prefs::kEncryptedRefreshToken), before);
  EXPECT_EQ(*service_->GetMembership().FindString("state"), "invitation_required");
}

TEST_F(LuxxleAccountServiceTest, SignOutRemovesMembershipAndOfflineFailureDoesNot) {
  ASSERT_TRUE(Store(Response()));
  prefs_.SetString(prefs::kEncryptedMembership, "synthetic-ciphertext");
  service_->RefreshMembership(true);
  EXPECT_EQ(prefs_.GetString(prefs::kEncryptedMembership), "synthetic-ciphertext");
  service_->SignOut();
  EXPECT_TRUE(prefs_.GetString(prefs::kEncryptedMembership).empty());
  EXPECT_EQ(url_loader_factory_.NumPending(), 0);
}

}  // namespace luxxle_account
