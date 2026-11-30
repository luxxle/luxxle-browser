// Copyright 2026 The Chromium Authors
// Copyright 2026 The Luxxle Authors
// ECDSA CUP framing is adapted from Chromium 157's client_update_protocol/cup.cc,
// governed by the BSD-style license in the Chromium LICENSE file.

#include "brave/components/update_client/luxxle_request_cup.h"

#include <algorithm>
#include <vector>

#include "base/base64url.h"
#include "base/check.h"
#include "base/check_op.h"
#include "base/strings/string_number_conversions.h"
#include "crypto/random.h"
#include "crypto/sign.h"

namespace client_update_protocol {

LuxxleRequestCup::LuxxleRequestCup(int version, base::span<const uint8_t> spki)
    : upstream_(std::make_unique<Cup>(version, spki)) {}

LuxxleRequestCup::LuxxleRequestCup(BrowserKey,
                                 int version,
                                 base::span<const uint8_t> spki)
    : browser_key_(crypto::keypair::PublicKey::FromSubjectPublicKeyInfo(spki)),
      version_(version) {
  CHECK_GT(version_, 0);
  CHECK(browser_key_ && browser_key_->IsEcP256());
}

LuxxleRequestCup::~LuxxleRequestCup() = default;

bool LuxxleRequestCup::IsBrowserKey(base::span<const uint8_t> spki) {
  const auto key = crypto::keypair::PublicKey::FromSubjectPublicKeyInfo(spki);
  return key && key->IsEcP256();
}

std::string LuxxleRequestCup::PrepareRequestParameters(std::string_view body) {
  if (upstream_) {
    return upstream_->PrepareRequestParameters(body);
  }
  std::array<uint8_t, 32> nonce;
  crypto::RandBytes(nonce);
  std::string encoded;
  base::Base64UrlEncode(nonce, base::Base64UrlEncodePolicy::OMIT_PADDING,
                        &encoded);
  key_nonce_ = base::NumberToString(version_) + ":" + encoded;
  request_hash_ = crypto::hash::Sha256(base::as_byte_span(body));
  return "cup2key=" + key_nonce_ + "&cup2hreq=" +
         base::HexEncodeLower(request_hash_);
}

void LuxxleRequestCup::OverrideNonceForTesting(int version, uint32_t nonce) {
  if (upstream_) {
    upstream_->OverrideNonceForTesting(version, nonce);
    return;
  }
  CHECK(!key_nonce_.empty());
  key_nonce_ = base::NumberToString(version) + ":" + base::NumberToString(nonce);
}

bool LuxxleRequestCup::ValidateResponse(std::string_view body,
                                       std::string_view proof) {
  if (upstream_) {
    return upstream_->ValidateResponse(body, proof);
  }
  if (key_nonce_.empty() || body.empty() || proof.empty() || proof.size() > 214) {
    return false;
  }
  if (proof.starts_with("W/")) {
    proof.remove_prefix(2);
  }
  if (proof.size() >= 2 && proof.starts_with('"') && proof.ends_with('"')) {
    proof.remove_prefix(1);
    proof.remove_suffix(1);
  }
  const auto separator = proof.find(':');
  if (separator == std::string_view::npos || separator == 0 ||
      separator == proof.size() - 1) {
    return false;
  }
  std::vector<uint8_t> signature;
  std::vector<uint8_t> observed_hash;
  if (!base::HexStringToBytes(proof.substr(0, separator), &signature) ||
      signature.size() < 8 || signature.size() > 72 ||
      !base::HexStringToBytes(proof.substr(separator + 1), &observed_hash) ||
      !std::ranges::equal(observed_hash, request_hash_)) {
    return false;
  }
  crypto::hash::Hasher hasher(crypto::hash::HashKind::kSha256);
  hasher.Update(request_hash_);
  hasher.Update(crypto::hash::Sha256(base::as_byte_span(body)));
  hasher.Update(base::as_byte_span(key_nonce_));
  std::array<uint8_t, crypto::hash::kSha256Size> inner_hash;
  hasher.Finish(inner_hash);
  return crypto::sign::Verify(crypto::sign::SignatureKind::ECDSA_SHA256,
                              *browser_key_, inner_hash, signature);
}

}  // namespace client_update_protocol
