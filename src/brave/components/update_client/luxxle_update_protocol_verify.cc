// Copyright 2026 The Luxxle Authors
// SPDX-License-Identifier: MPL-2.0

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "base/command_line.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/json/json_reader.h"
#include "base/strings/string_number_conversions.h"
#include "brave/chromium_src/components/update_client/luxxle_browser_update_key.h"
#include "brave/components/update_client/luxxle_request_cup.h"
#include "components/update_client/protocol_parser_json.h"

namespace {
int VerifyLiveResponse(const std::string& request) {
  client_update_protocol::LuxxleRequestCup cup(
      client_update_protocol::LuxxleRequestCup::BrowserKey{},
      update_client::luxxle::kBrowserCupKeyVersion,
      update_client::luxxle::kBrowserCupPublicKey);
  std::cout << cup.PrepareRequestParameters(request) << std::endl;
  std::string response_path;
  if (!std::getline(std::cin, response_path) || response_path.size() > 4096) {
    return 1;
  }
  std::string contents;
  if (!base::ReadFileToStringWithMaxSize(
          base::FilePath::FromUTF8Unsafe(response_path), &contents, 64 * 1024)) {
    return 1;
  }
  const auto fixture =
      base::JSONReader::ReadDict(contents, base::JSON_PARSE_RFC);
  if (!fixture) {
    return 1;
  }
  const auto* response = fixture->FindString("response");
  const auto* proof = fixture->FindString("proof");
  if (!response || !proof || !cup.ValidateResponse(*response, *proof) ||
      cup.ValidateResponse(*response + " ", *proof) ||
      cup.ValidateResponse(*response, "malformed")) {
    std::cerr << "Live CUP proof or tamper check failed\n";
    return 1;
  }
  client_update_protocol::LuxxleRequestCup other_request(
      client_update_protocol::LuxxleRequestCup::BrowserKey{},
      update_client::luxxle::kBrowserCupKeyVersion,
      update_client::luxxle::kBrowserCupPublicKey);
  other_request.PrepareRequestParameters(request + " ");
  if (other_request.ValidateResponse(*response, *proof)) {
    return 1;
  }
  update_client::ProtocolParserJSON parser;
  if (!parser.Parse(*response) || !parser.errors().empty() ||
      parser.results().apps.size() != 1 ||
      parser.results().apps[0].status != "noupdate" ||
      !parser.results().apps[0].pipelines.empty()) {
    std::cerr << "Expected a signed response to an explicitly disabled check\n";
    return 1;
  }
  std::cout << "PASS: live compiled-pin CUP, tamper rejection, disabled check\n";
  return 0;
}

bool Verify(const std::vector<uint8_t>& key,
            const std::string& request,
            const std::string& response,
            const std::string& proof,
            int version = 8,
            uint32_t nonce = 12345) {
  client_update_protocol::LuxxleRequestCup cup(
      client_update_protocol::LuxxleRequestCup::BrowserKey{}, version, key);
  cup.PrepareRequestParameters(request);
  cup.OverrideNonceForTesting(version, nonce);
  return cup.ValidateResponse(response, proof);
}
}  // namespace

int main(int argc, char** argv) {
  base::CommandLine::Init(argc, argv);
  const auto arguments = base::CommandLine::ForCurrentProcess()->GetArgs();
  std::string contents;
  if (arguments.size() != 1 ||
      !base::ReadFileToStringWithMaxSize(base::FilePath(arguments.front()),
                                         &contents, 64 * 1024)) {
    std::cerr << "Expected a bounded, synthetic test fixture\n";
    return 1;
  }
  if (base::CommandLine::ForCurrentProcess()->HasSwitch("live-probe")) {
    return VerifyLiveResponse(contents);
  }
  const auto fixture =
      base::JSONReader::ReadDict(contents, base::JSON_PARSE_RFC);
  if (!fixture) {
    return 1;
  }
  const auto* key_hex = fixture->FindString("public_key");
  const auto* other_hex = fixture->FindString("other_key");
  const auto* request = fixture->FindString("request");
  const auto* response = fixture->FindString("response");
  const auto* proof = fixture->FindString("proof");
  const int version = fixture->FindInt("key_version").value_or(8);
  std::vector<uint8_t> key;
  std::vector<uint8_t> other_key;
  if (version <= 0 || version >= 2147483647 || !key_hex || !other_hex ||
      !request || !response || !proof ||
      !base::HexStringToBytes(*key_hex, &key) ||
      !base::HexStringToBytes(*other_hex, &other_key)) {
    return 1;
  }
  if (base::CommandLine::ForCurrentProcess()->HasSwitch(
          "require-commissioned-key") &&
      (version != update_client::luxxle::kBrowserCupKeyVersion ||
       !std::ranges::equal(key, update_client::luxxle::kBrowserCupPublicKey))) {
    std::cerr << "Fixture differs from the compiled production pin\n";
    return 1;
  }
  if (!Verify(key, *request, *response, *proof, version) ||
      Verify(key, *request + " ", *response, *proof, version) ||
      Verify(key, *request, *response + " ", *proof, version) ||
      Verify(key, *request, *response, *proof, version, 12346) ||
      Verify(key, *request, *response, *proof, version + 1) ||
      Verify(other_key, *request, *response, *proof, version) ||
      Verify(key, *request, *response, "malformed", version)) {
    std::cerr << "Native CUP compatibility or tamper check failed\n";
    return 1;
  }
  update_client::ProtocolParserJSON parser;
  if (!parser.Parse(*response) || !parser.errors().empty() ||
      parser.results().apps.size() != 1) {
    std::cerr << "Native update-response parsing failed\n";
    return 1;
  }
  const auto& app = parser.results().apps[0];
  if (app.status != "ok" || app.nextversion.GetString() != "152.1.94.122" ||
      app.pipelines.size() != 1 || app.pipelines[0].operations.size() != 2) {
    return 1;
  }
  const auto& operations = app.pipelines[0].operations;
  if (operations[0].type != "download" || operations[1].type != "crx3" ||
      operations[0].sha256_out != operations[1].sha256_in ||
      operations[1].path != "LuxxleSetup.exe" ||
      operations[1].arguments != "--do-not-launch-chrome") {
    return 1;
  }
  std::cout << "PASS: native CUP, six tamper checks, and installer pipeline\n";
  return 0;
}
