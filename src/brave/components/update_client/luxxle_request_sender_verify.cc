// Copyright 2026 The Luxxle Authors
// SPDX-License-Identifier: MPL-2.0

#include <array>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/location.h"
#include "base/run_loop.h"
#include "base/strings/string_number_conversions.h"
#include "base/task/sequenced_task_runner.h"
#include "base/task/single_thread_task_executor.h"
#include "base/time/time.h"
#include "base/timer/timer.h"
#include "base/version.h"
#include "brave/chromium_src/components/update_client/luxxle_browser_update_key.h"
#include "brave/components/constants/brave_services_key.h"
#include "components/update_client/network.h"
#include "components/update_client/protocol_serializer.h"
#include "components/update_client/request_sender.h"
#include "components/update_client/update_client_errors.h"
#include "crypto/hash.h"
#include "crypto/keypair.h"
#include "crypto/sign.h"
#include "net/base/url_util.h"
#include "url/gurl.h"

namespace update_client {

class LuxxleBrowserRequestSenderTestPeer {
 public:
  static base::OnceClosure Send(RequestSender& sender,
                                int version,
                                base::span<const uint8_t> key,
                                const std::vector<GURL>& urls,
                                const base::flat_map<std::string, std::string>& headers,
                                bool signing,
                                RequestSender::RequestSenderCallback callback) {
    return sender.SendWithBrowserKey(version, key, urls, headers,
                                     "synthetic request", signing,
                                     std::move(callback));
  }
};

}  // namespace update_client

namespace {

constexpr char kEndpoint[] = "https://go-updater.luxxle.com/browser/update";
constexpr char kResponse[] = "synthetic response";
enum class Mode {
  kValid,
  kTampered,
  kMissingProof,
  kWrongRequest,
  kWrongNonce,
  kEtag,
  kOutage,
  kHold
};

struct State {
  explicit State(crypto::keypair::PrivateKey private_key)
      : key(std::move(private_key)) {}
  crypto::keypair::PrivateKey key;
  Mode mode = Mode::kValid;
  int posts = 0;
  std::string cup_key;
  base::flat_map<std::string, std::string> headers;
  update_client::NetworkFetcher::PostRequestCompleteCallback held;
};

class Fetcher : public update_client::NetworkFetcher {
 public:
  explicit Fetcher(std::shared_ptr<State> state) : state_(std::move(state)) {}
  void PostRequest(const GURL& url,
                   const std::string& data,
                   const std::string& content_type,
                   const base::flat_map<std::string, std::string>& headers,
                   ResponseStartedCallback started,
                   ProgressCallback progress,
                   PostRequestCompleteCallback complete) override {
    ++state_->posts;
    state_->headers = headers;
    net::GetValueForKeyInQuery(url, "cup2key", &state_->cup_key);
    started.Run(state_->mode == Mode::kOutage ? 503 : 200, -1);
    if (state_->mode == Mode::kHold) {
      state_->held = std::move(complete);
      return;
    }
    std::string proof;
    if (!state_->cup_key.empty() && state_->mode != Mode::kMissingProof) {
      const auto request_hash = crypto::hash::Sha256(
          state_->mode == Mode::kWrongRequest ? "other request" : data);
      const auto response_hash = crypto::hash::Sha256(kResponse);
      crypto::hash::Hasher hash(crypto::hash::kSha256);
      hash.Update(request_hash);
      hash.Update(response_hash);
      hash.Update(state_->cup_key +
                  (state_->mode == Mode::kWrongNonce ? "changed" : ""));
      std::array<uint8_t, crypto::hash::kSha256Size> inner;
      hash.Finish(inner);
      const auto signature =
          crypto::sign::Sign(crypto::sign::ECDSA_SHA256, state_->key, inner);
      proof = base::HexEncode(signature) + ":" + base::HexEncode(request_hash);
    }
    std::string body = kResponse;
    if (state_->mode == Mode::kTampered) {
      body += "changed";
    }
    std::move(complete).Run(
        body, 0, state_->mode == Mode::kEtag ? "\"" + proof + "\"" : "",
        state_->mode == Mode::kEtag ? "" : proof, "", 3600);
  }

  base::OnceClosure DownloadToFile(
      const GURL& url,
      const base::FilePath& path,
      ResponseStartedCallback started,
      ProgressCallback progress,
      DownloadToFileCompleteCallback complete) override {
    std::move(complete).Run(-1, 0);
    return base::DoNothing();
  }

 private:
  const std::shared_ptr<State> state_;
};

class Factory : public update_client::NetworkFetcherFactory {
 public:
  explicit Factory(std::shared_ptr<State> state) : state_(std::move(state)) {}
  std::unique_ptr<update_client::NetworkFetcher> Create() const override {
    return std::make_unique<Fetcher>(state_);
  }

 private:
  ~Factory() override = default;
  const std::shared_ptr<State> state_;
};

struct Outcome {
  int calls = 0;
  int error = -999;
  int retry = -999;
  std::string response;
  base::RepeatingClosure quit;
};

bool Run(const std::string& name,
         const std::vector<GURL>& urls,
         const crypto::keypair::PrivateKey& server_key,
         base::span<const uint8_t> client_key,
         int version,
         bool signing,
         Mode mode,
         int expected_error,
         int expected_posts,
         const std::string& expected_cup,
         bool production = false) {
  auto state = std::make_shared<State>(server_key);
  state->mode = mode;
  auto sender = base::MakeRefCounted<update_client::RequestSender>(
      base::MakeRefCounted<Factory>(state));
  base::RunLoop loop;
  base::OneShotTimer timeout;
  timeout.Start(FROM_HERE, base::Seconds(5), loop.QuitClosure());
  auto outcome = std::make_shared<Outcome>();
  outcome->quit = loop.QuitClosure();
  auto callback = base::BindOnce(
      [](std::shared_ptr<Outcome> output, int result, const std::string& body,
         int retry_after) {
        ++output->calls;
        output->error = result;
        output->retry = retry_after;
        output->response = body;
        output->quit.Run();
      },
      outcome);
  const base::flat_map<std::string, std::string> headers{
      {"BraveServiceKey", "synthetic-service-key"},
      {"braveservicekey", "synthetic-lowercase-key"},
      {"X-Luxxle-QA", "synthetic-marker"}};
  auto expected_headers = headers;
  if (urls.size() == 1 && urls.front() == GURL(kEndpoint)) {
    expected_headers.erase("BraveServiceKey");
    expected_headers.erase("braveservicekey");
  }
  auto cancel = production
                    ? sender->Send(urls, headers, "synthetic request", signing,
                                   std::move(callback))
                    : update_client::LuxxleBrowserRequestSenderTestPeer::Send(
                          *sender, version, client_key, urls, headers, signing,
                          std::move(callback));
  // Exercise ownership after the initiating RequestSender is released.
  sender.reset();
  if (mode == Mode::kHold) {
    std::move(cancel).Run();
  }
  loop.Run();
  outcome->quit = base::DoNothing();
  if (mode == Mode::kHold && state->held) {
    std::move(state->held).Run(kResponse, 0, "", "", "", -1);
    base::RunLoop late;
    base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, late.QuitClosure());
    late.Run();
  }
  const bool passed =
      outcome->calls == 1 && outcome->error == expected_error &&
      state->posts == expected_posts &&
      (expected_posts == 0 || state->headers == expected_headers) &&
      (expected_cup.empty() ? state->cup_key.empty()
                            : state->cup_key.starts_with(expected_cup)) &&
      (outcome->error != 0 || outcome->response == kResponse) &&
      (mode != Mode::kOutage || outcome->retry == 3600);
  std::cout << (passed ? "PASS: " : "FAIL: ") << name << '\n';
  if (!passed) {
    std::cerr << "calls=" << outcome->calls << " error=" << outcome->error
              << " posts=" << state->posts << " retry=" << outcome->retry
              << '\n';
  }
  return passed;
}

}  // namespace

int main() {
  base::SingleThreadTaskExecutor executor;
  const auto key = crypto::keypair::PrivateKey::GenerateEcP256();
  const auto public_key = key.ToSubjectPublicKeyInfo();
  const auto other =
      crypto::keypair::PrivateKey::GenerateEcP256().ToSubjectPublicKeyInfo();
  constexpr int untrusted =
      static_cast<int>(update_client::ProtocolError::RESPONSE_NOT_TRUSTED);
  bool passed = true;
  {
    const auto upstream_key = crypto::keypair::PrivateKey::GenerateMldsa44();
    client_update_protocol::LuxxleRequestCup cup(
        1, upstream_key.ToSubjectPublicKeyInfo());
    const auto query = cup.PrepareRequestParameters("request");
    std::string nonce;
    net::GetValueForKeyInQuery(GURL("https://example.invalid/?" + query),
                              "cup2key", &nonce);
    const auto request_hash = crypto::hash::Sha256("request");
    crypto::hash::Hasher hasher(crypto::hash::kSha256);
    hasher.Update(request_hash);
    hasher.Update(crypto::hash::Sha256(kResponse));
    hasher.Update(nonce);
    std::array<uint8_t, crypto::hash::kSha256Size> inner;
    hasher.Finish(inner);
    const auto signature = crypto::sign::Sign(
        crypto::sign::MLDSA_44, upstream_key, inner);
    const auto proof = base::HexEncode(signature) + ":" +
                       base::HexEncode(request_hash);
    const bool valid = nonce.starts_with("ML-DSA-44-1:") &&
        cup.ValidateResponse(kResponse, proof) &&
        !cup.ValidateResponse("changed", proof) &&
        !cup.ValidateResponse(kResponse, "bad-proof");
    std::cout << (valid ? "PASS" : "FAIL")
              << ": upstream ML-DSA proof and tamper rejection\n";
    passed &= valid;
  }
  const auto headers = update_client::BuildUpdateCheckExtraRequestHeaders(
      "LuxxleUpdater", base::Version("152.1.94.121"), {"synthetic-app"}, true);
  const std::string service_key = BUILDFLAG(BRAVE_SERVICES_KEY);
  const bool header_valid = service_key.empty()
      ? !headers.contains("BraveServiceKey")
      : headers.contains("BraveServiceKey") &&
            headers.at("BraveServiceKey") == service_key;
  std::cout << (header_valid ? "PASS: " : "FAIL: ")
            << "service header omitted when unconfigured" << '\n';
  passed &= header_valid;
  const std::vector<GURL> endpoint{GURL(kEndpoint)};
  for (const auto& [name, mode] : {std::pair{"signed response", Mode::kValid},
                                   {"etag proof", Mode::kEtag},
                                   {"tampered response", Mode::kTampered},
                                   {"missing proof", Mode::kMissingProof},
                                   {"wrong request", Mode::kWrongRequest},
                                   {"wrong nonce", Mode::kWrongNonce},
                                   {"outage backoff", Mode::kOutage},
                                   {"cancel and late reply", Mode::kHold}}) {
    const int expected =
        mode == Mode::kValid || mode == Mode::kEtag ? 0
        : mode == Mode::kOutage                     ? 503
        : mode == Mode::kHold
            ? static_cast<int>(update_client::ServiceError::CANCELLED)
            : untrusted;
    passed &=
        Run(name, endpoint, key, public_key, 8, false, mode, expected, 1, "8:");
  }
  passed &= Run("wrong public key", endpoint, key, other, 8, true, Mode::kValid,
                untrusted, 1, "8:");
  passed &= Run("missing commissioned key", endpoint, key, {}, 0, false,
                Mode::kValid, untrusted, 0, "");
  passed &= Run("missing public key", endpoint, key, {}, 8, true, Mode::kValid,
                untrusted, 0, "");
  passed &= Run("malformed public key", endpoint, key, {0, 1, 2}, 8, true,
                Mode::kValid, untrusted, 0, "");
  passed &= Run("wrong browser algorithm", endpoint, key,
                crypto::keypair::PrivateKey::GenerateMldsa44().ToSubjectPublicKeyInfo(),
                8, true, Mode::kValid, untrusted, 0, "");
  passed &= Run("wrong browser curve", endpoint, key,
                crypto::keypair::PrivateKey::GenerateEcP384().ToSubjectPublicKeyInfo(),
                8, true, Mode::kValid, untrusted, 0, "");
  passed &= Run("missing key version", endpoint, key, public_key, 0, true,
                Mode::kValid, untrusted, 0, "");
  static_assert(update_client::luxxle::kBrowserCupKeyVersion > 0);
  static_assert(!update_client::luxxle::kBrowserCupPublicKey.empty());
  passed &= Run(
      "production pin rejects a different signing key", endpoint, key, {}, 0,
      false, Mode::kValid, untrusted, 1,
      base::NumberToString(update_client::luxxle::kBrowserCupKeyVersion) + ":",
      true);
  for (const char* invalid :
       {"http://go-updater.luxxle.com/browser/update",
        "https://go-updater.luxxle.com:444/browser/update",
        "https://user@go-updater.luxxle.com/browser/update",
        "https://go-updater.luxxle.com/browser/update?x=1",
        "https://go-updater.luxxle.com/browser/update#fragment",
        "https://go-updater.luxxle.com/browser/update/",
        "https://go-updater.luxxle.com/browser/other"}) {
    passed &= Run(invalid, {GURL(invalid)}, key, public_key, 8, false,
                  Mode::kValid, untrusted, 0, "");
  }
  passed &=
      Run("mixed endpoint fallback",
          {GURL(kEndpoint), GURL("https://go-updater.brave.com/extensions")},
          key, public_key, 8, false, Mode::kValid, untrusted, 0, "");
  passed &=
      Run("reversed endpoint fallback",
          {GURL("https://go-updater.brave.com/extensions"), GURL(kEndpoint)},
          key, public_key, 8, true, Mode::kValid, untrusted, 0, "");
  passed &=
      Run("duplicate browser endpoints", {GURL(kEndpoint), GURL(kEndpoint)},
          key, public_key, 8, true, Mode::kValid, untrusted, 0, "");
  passed &= Run("canonical HTTPS port",
                {GURL("https://go-updater.luxxle.com:443/browser/update")}, key,
                public_key, 8, false, Mode::kValid, 0, 1, "8:");
  for (const char* upstream :
       {"https://go-updater.brave.com/extensions",
        "https://go-updater.luxxle.com/extensions",
        "https://go-updater.luxxle.com.evil.invalid/browser/update"}) {
    passed &= Run(upstream, {GURL(upstream)}, key, public_key, 8, true,
                  Mode::kValid, untrusted, 1, "ML-DSA-44-1:");
  }
  passed &= Run("unsigned filter transport unchanged",
                {GURL("https://go-updater.luxxle.com/extensions")}, key,
                public_key, 8, false, Mode::kValid, 0, 1, "");
  passed &= Run("production filter transport unchanged",
                {GURL("https://go-updater.luxxle.com/extensions")}, key, {}, 0,
                false, Mode::kValid, 0, 1, "", true);
  return passed ? 0 : 1;
}
