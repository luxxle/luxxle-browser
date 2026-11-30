/* Copyright (c) 2022 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * you can obtain one at http://mozilla.org/MPL/2.0/. */

#include "components/crx_file/crx_verifier.h"

#include <array>
#include <utility>

#include "base/containers/span.h"
#include "brave/chromium_src/components/crx_file/luxxle_publisher_key.h"
#include "build/build_config.h"

#if BUILDFLAG(IS_MAC)
#include <algorithm>
#include "brave/components/update_client/luxxle_component_ids.h"
#include "components/crx_file/id_util.h"
#endif

#if BUILDFLAG(IS_WIN)
#include "brave/chromium_src/components/crx_file/luxxle_browser_release_keys.h"
#endif

namespace {

// The Brave publisher key that is accepted in addition to upstream's
// kPublisherKeyHash. This key may be used to verify updates of the browser
// itself. If you change this constant, then you will likely also need to change
// the associated file crx-private-key.der, which is not in Git.
// Until May 2024, components were only signed with 0x93, 0x74, 0xd6... Since
// then, they are also signed with this new key. Now, the value here ensures
// that only binaries signed with the new key are accepted.
constexpr uint8_t kBravePublisherKeyHash[] = {
    0xb8, 0xb9, 0xd3, 0x85, 0xd5, 0x1d, 0x37, 0x9d, 0x92, 0x56, 0xa0,
    0xf0, 0xa7, 0xf5, 0x1b, 0xb0, 0x8e, 0x3e, 0xb5, 0x64, 0xab, 0x85,
    0xbd, 0x19, 0xd6, 0xff, 0x49, 0xa7, 0x35, 0x19, 0x84, 0xf7};

auto GetBravePublisherKeyHash() {
  static auto brave_publisher_key = std::to_array(kBravePublisherKeyHash);
  return base::span(brave_publisher_key);
}

// Used in the patch in crx_verifier.cc.
bool IsBravePublisher(base::span<const uint8_t> key_hash) {
#if BUILDFLAG(IS_WIN)
  if (key_hash == base::span(kLuxxlePublisherKeyHash)) {
    return true;
  }
#endif
  return GetBravePublisherKeyHash() == key_hash;
}

#if BUILDFLAG(IS_MAC)
bool IsMacComponentPublisher(base::span<const uint8_t> publisher,
                             const std::vector<std::vector<uint8_t>>& pins,
                             const std::string& id) {
  return publisher == base::span(kLuxxlePublisherKeyHash) &&
         pins.size() == 1 && pins.front().size() == 32 &&
         crx_file::id_util::GenerateIdFromHash(pins.front()) == id &&
         std::ranges::contains(update_client::kLuxxleComponentIds, id);
}
#endif

#if BUILDFLAG(IS_WIN)
bool RequiresLuxxleBrowserProof(
    const std::vector<std::vector<uint8_t>>& required_keys) {
  for (const auto& key : required_keys) {
    if (base::span(key) == base::span(kLuxxleBrowserPackageKeyHash)) {
      return true;
    }
  }
  return false;
}

bool IsScopedLuxxlePublisher(
    base::span<const uint8_t> key_hash,
    const std::vector<std::vector<uint8_t>>& required_keys) {
  if (RequiresLuxxleBrowserProof(required_keys)) {
    return key_hash == base::span(kLuxxleBrowserPublisherKeyHash);
  }
  return IsBravePublisher(key_hash);
}
#endif

}  // namespace

namespace crx_file {

void SetBravePublisherKeyHashForTesting(base::span<const uint8_t> test_key) {
  GetBravePublisherKeyHash().copy_from(test_key);
}

}  // namespace crx_file

#if BUILDFLAG(IS_WIN)
#define Verify Verify_ChromiumImpl
#define IsBravePublisher(key_hash) \
  IsScopedLuxxlePublisher(key_hash, required_key_hashes)
#elif BUILDFLAG(IS_MAC)
#define IsBravePublisher(key_hash) \
  (IsBravePublisher(key_hash) || \
   IsMacComponentPublisher(key_hash, required_key_hashes, declared_crx_id))
#endif
#include <components/crx_file/crx_verifier.cc>
#if BUILDFLAG(IS_MAC)
#undef IsBravePublisher
#endif
#if BUILDFLAG(IS_WIN)
#undef IsBravePublisher
#undef Verify

namespace crx_file {

VerifierResult Verify(
    const base::FilePath& crx_path,
    const VerifierFormat& format,
    const std::vector<std::vector<uint8_t>>& required_key_hashes,
    const std::vector<uint8_t>& required_file_hash,
    std::string* public_key,
    std::string* crx_id,
    std::vector<uint8_t>* compressed_verified_contents) {
  if (!RequiresLuxxleBrowserProof(required_key_hashes)) {
    return Verify_ChromiumImpl(crx_path, format, required_key_hashes,
                               required_file_hash, public_key, crx_id,
                               compressed_verified_contents);
  }
  // Require our second proof even if an upstream publisher is also present.
  auto browser_keys = required_key_hashes;
  browser_keys.emplace_back(std::begin(kLuxxleBrowserPublisherKeyHash),
                            std::end(kLuxxleBrowserPublisherKeyHash));
  return Verify_ChromiumImpl(
      crx_path, VerifierFormat::CRX3_WITH_PUBLISHER_PROOF, browser_keys,
      required_file_hash, public_key, crx_id, compressed_verified_contents);
}

}  // namespace crx_file
#endif
