// Copyright 2026 The Luxxle Authors
// SPDX-License-Identifier: MPL-2.0

#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "base/base64.h"
#include "base/command_line.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/json/json_reader.h"
#include "base/strings/string_number_conversions.h"
#include "brave/chromium_src/components/crx_file/luxxle_browser_release_keys.h"
#include "chrome/updater/updater_branding.h"
#include "components/crx_file/crx_verifier.h"

int main(int argc, char** argv) {
  base::CommandLine::Init(argc, argv);
  const auto args = base::CommandLine::ForCurrentProcess()->GetArgs();
  if (args.size() != 1) {
    return 1;
  }
  const base::FilePath root(args.front());
  std::string contents;
  if (!base::ReadFileToStringWithMaxSize(root.AppendASCII("fixture.json"),
                                         &contents, 4096)) {
    return 1;
  }
  const auto fixture =
      base::JSONReader::ReadDict(contents, base::JSON_PARSE_RFC);
  if (!fixture) {
    return 1;
  }
  std::vector<uint8_t> package, publisher, other, file_hash;
  for (const auto& [name, destination] : {std::pair{"packageHash", &package},
                                          {"publisherHash", &publisher},
                                          {"otherHash", &other},
                                          {"fileHash", &file_hash}}) {
    const auto* value = fixture->FindString(name);
    if (!value || !base::HexStringToBytes(*value, destination) ||
        destination->size() != 32) {
      return 1;
    }
  }
  const auto* command = base::CommandLine::ForCurrentProcess();
  const bool commissioned = command->HasSwitch("require-commissioned-keys");
  if (commissioned) {
    const auto updater_pin = base::Base64Decode(CRX_PKHASH);
    if (!updater_pin || *updater_pin != package ||
        base::span(package) != base::span(kLuxxleBrowserPackageKeyHash) ||
        base::span(publisher) != base::span(kLuxxleBrowserPublisherKeyHash)) {
      std::cerr << "Fixture does not match compiled release pins\n";
      return 1;
    }
  } else {
    crx_file::SetBravePublisherKeyHashForTesting(publisher);
  }
  const auto format = crx_file::VerifierFormat::CRX3_WITH_PUBLISHER_PROOF;
  const auto verify = [&](const char* file,
                          const std::vector<std::vector<uint8_t>>& hashes,
                          const std::vector<uint8_t>& expected_file_hash) {
    return crx_file::Verify(root.AppendASCII(file), format, hashes,
                            expected_file_hash, nullptr, nullptr, nullptr);
  };
  bool passed = true;
  const auto check = [&](const char* name, crx_file::VerifierResult actual,
                         crx_file::VerifierResult expected) {
    const bool ok = actual == expected;
    std::cout << (ok ? "PASS: " : "FAIL: ") << name << '\n';
    passed &= ok;
  };
  using Result = crx_file::VerifierResult;
  check("two-proof CRX with exact file hash",
        verify("valid.crx3", {package, publisher}, file_hash), Result::OK_FULL);
  check("wrong package key", verify("valid.crx3", {other, publisher}, {}),
        Result::ERROR_REQUIRED_PROOF_MISSING);
  check("wrong publisher pin", verify("valid.crx3", {package, other}, {}),
        Result::ERROR_REQUIRED_PROOF_MISSING);
  check("missing publisher proof",
        verify("no-publisher.crx3", {package, publisher}, {}),
        Result::ERROR_REQUIRED_PROOF_MISSING);
  check("publisher required independently of package hash",
        verify("no-publisher.crx3", {package}, {}),
        Result::ERROR_REQUIRED_PROOF_MISSING);
  check("missing package proof",
        verify("no-package.crx3", {package, publisher}, {}),
        Result::ERROR_REQUIRED_PROOF_MISSING);
  check("tampered payload", verify("tampered.crx3", {package, publisher}, {}),
        Result::ERROR_SIGNATURE_VERIFICATION_FAILED);
  check("truncated envelope",
        verify("truncated.crx3", {package, publisher}, {}),
        Result::ERROR_HEADER_INVALID);
  check("wrong whole-file hash",
        verify("valid.crx3", {package, publisher}, other),
        Result::ERROR_FILE_HASH_FAILED);
  if (!commissioned) {
    crx_file::SetBravePublisherKeyHashForTesting(other);
    check("unrecognized publisher rejected",
          verify("valid.crx3", {package, publisher}, {}),
          Result::ERROR_REQUIRED_PROOF_MISSING);
    return passed ? 0 : 1;
  }

  check("compiled updater package pin implies both proofs",
        verify("valid.crx3", {package}, file_hash), Result::OK_FULL);
  check("browser publisher not trusted for components",
        verify("valid.crx3", {}, {}), Result::ERROR_REQUIRED_PROOF_MISSING);
  check("plain CRX3 cannot bypass browser publisher requirement",
        crx_file::Verify(root.AppendASCII("no-publisher.crx3"),
                         crx_file::VerifierFormat::CRX3, {package}, {}, nullptr,
                         nullptr, nullptr),
        Result::ERROR_REQUIRED_PROOF_MISSING);
  // Simulate a proof also recognized by an upstream publisher path. The
  // separate mandatory Luxxle publisher hash must still reject it.
  crx_file::SetBravePublisherKeyHashForTesting(package);
  check("upstream publisher recognition cannot replace dedicated proof",
        verify("no-publisher.crx3", {package}, {}),
        Result::ERROR_REQUIRED_PROOF_MISSING);
  crx_file::SetBravePublisherKeyHashForTesting(other);

  const auto component_root = command->GetSwitchValuePath("component-fixtures");
  if (component_root.empty()) {
    return 1;
  }
  std::vector<uint8_t> component_hash;
  if (!base::HexStringToBytes(
          "216aa38daa282ca80f5b0c2b78e1a860e01af2a5fd0204e460e2a32ddb6a4d63",
          &component_hash)) {
    return 1;
  }
  for (const auto& [name, expected] :
       {std::pair{"catalog.crx", Result::OK_FULL},
        {"catalog_without_publisher.crx",
         Result::ERROR_REQUIRED_PROOF_MISSING}}) {
    check(name,
          crx_file::Verify(component_root.AppendASCII(name), format,
                           {component_hash}, {}, nullptr, nullptr, nullptr),
          expected);
  }
  check("component CRX3 behavior unchanged",
        crx_file::Verify(
            component_root.AppendASCII("catalog_without_publisher.crx"),
            crx_file::VerifierFormat::CRX3, {component_hash}, {}, nullptr,
            nullptr, nullptr),
        Result::OK_FULL);
  check("component proof cannot satisfy browser package pin",
        crx_file::Verify(component_root.AppendASCII("catalog.crx"), format,
                         {package}, {}, nullptr, nullptr, nullptr),
        Result::ERROR_REQUIRED_PROOF_MISSING);
  if (command->HasSwitch("package")) {
    std::vector<uint8_t> expected;
    if (!base::HexStringToBytes(command->GetSwitchValueASCII("package-sha256"),
                                &expected) ||
        expected.size() != 32) {
      return 1;
    }
    check("real signed installer CRX with compiled pins and full-file hash",
          crx_file::Verify(command->GetSwitchValuePath("package"), format,
                           {package}, expected, nullptr, nullptr, nullptr),
          Result::OK_FULL);
  }
  return passed ? 0 : 1;
}
