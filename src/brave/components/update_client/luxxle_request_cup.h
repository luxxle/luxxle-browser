// Copyright 2026 The Luxxle Authors
// SPDX-License-Identifier: MPL-2.0

#ifndef BRAVE_COMPONENTS_UPDATE_CLIENT_LUXXLE_REQUEST_CUP_H_
#define BRAVE_COMPONENTS_UPDATE_CLIENT_LUXXLE_REQUEST_CUP_H_

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "base/containers/span.h"
#include "components/client_update_protocol/cup.h"
#include "crypto/hash.h"
#include "crypto/keypair.h"

namespace client_update_protocol {

// Upstream component requests retain Chromium's ML-DSA implementation. Only
// the exact Luxxle browser route selects its commissioned ECDSA protocol.
class LuxxleRequestCup {
 public:
  struct BrowserKey {};
  LuxxleRequestCup(int version, base::span<const uint8_t> spki);
  LuxxleRequestCup(BrowserKey, int version, base::span<const uint8_t> spki);
  ~LuxxleRequestCup();
  LuxxleRequestCup(const LuxxleRequestCup&) = delete;
  LuxxleRequestCup& operator=(const LuxxleRequestCup&) = delete;

  static bool IsBrowserKey(base::span<const uint8_t> spki);
  std::string PrepareRequestParameters(std::string_view body);
  bool ValidateResponse(std::string_view body, std::string_view proof);
  void OverrideNonceForTesting(int version, uint32_t nonce);

 private:
  std::unique_ptr<Cup> upstream_;
  std::optional<crypto::keypair::PublicKey> browser_key_;
  int version_ = 0;
  std::array<uint8_t, crypto::hash::kSha256Size> request_hash_ = {};
  std::string key_nonce_;
};

}  // namespace client_update_protocol

#endif  // BRAVE_COMPONENTS_UPDATE_CLIENT_LUXXLE_REQUEST_CUP_H_
