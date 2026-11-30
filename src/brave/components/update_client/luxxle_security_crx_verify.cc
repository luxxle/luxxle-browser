// Copyright 2026 The Luxxle Authors
// SPDX-License-Identifier: MPL-2.0

#include <iostream>
#include <string>
#include <vector>

#include "base/command_line.h"
#include "base/files/file_path.h"
#include "base/strings/string_number_conversions.h"
#include "components/crx_file/crx_verifier.h"

int main(int argc, char** argv) {
  base::CommandLine::Init(argc, argv);
  const auto* command = base::CommandLine::ForCurrentProcess();
  if (!command->GetArgs().empty()) {
    return 1;
  }
  const std::string id = command->GetSwitchValueASCII("component-id");
  // Same immutable identities as Chromium's component installer policies.
  std::string pin;
  if (id == "hfnkpimlhhgieaddgfemjhofmfblmnib") {
    pin = "75daf8cb77684033654c97e5c51bcd817b1eeb112ce1a4338cf5725eedb84397";
  } else if (id == "khaoiebndkojlmppeemjhbpbandiljpe") {
    pin = "a70e841d3ae9bcff44c971f10d38b9f465923101473f1b7c11b0850fa3fde1e5";
  } else {
    return 1;
  }
  std::vector<uint8_t> key_hash, file_hash;
  if (!base::HexStringToBytes(pin, &key_hash) ||
      !base::HexStringToBytes(command->GetSwitchValueASCII("sha256"),
                              &file_hash) ||
      file_hash.size() != 32 || command->GetSwitchValuePath("package").empty()) {
    return 1;
  }
  std::string verified_id;
  const auto result = crx_file::Verify(
      command->GetSwitchValuePath("package"),
      crx_file::VerifierFormat::CRX3_WITH_PUBLISHER_PROOF, {key_hash}, file_hash,
      nullptr, &verified_id, nullptr);
  if (result != crx_file::VerifierResult::OK_FULL || verified_id != id) {
    std::cerr << "Rejected security component: " << static_cast<int>(result)
              << '\n';
    return 2;
  }
  std::cout << "Verified original component and publisher proofs: " << id
            << '\n';
  return 0;
}
