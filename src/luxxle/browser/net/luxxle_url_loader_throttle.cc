// Copyright 2026 Luxxle Inc. All rights reserved.
// Async ad-block checking copied from Brave's patterns:
// - ShouldBlockRequestOnTaskRunner (brave_ad_block_tp_network_delegate_helper.cc)
// - OnShouldBlockRequestResult (result handling on UI thread)
// - DispatchBlockedEventForWebContents (reporting to BraveShieldsTabHelper)

#include "luxxle/browser/net/luxxle_url_loader_throttle.h"

#include <string>

#include "base/task/sequenced_task_runner.h"
#include "brave/browser/brave_shields/brave_shields_tab_helper.h"
#include "brave/components/brave_shields/content/browser/ad_block_service.h"
#include "brave/components/brave_shields/core/common/brave_shield_constants.h"
#include "content/public/browser/web_contents.h"
#include "net/base/net_errors.h"
#include "services/network/public/cpp/resource_request.h"
#include "third_party/blink/public/mojom/loader/resource_load_info.mojom-shared.h"
#include "url/gurl.h"

namespace luxxle {

LuxxleURLLoaderThrottle::LuxxleURLLoaderThrottle(
    brave_shields::AdBlockService* ad_block_service,
    WebContentsGetter wc_getter)
    : ad_block_service_(ad_block_service),
      wc_getter_(std::move(wc_getter)) {}

LuxxleURLLoaderThrottle::~LuxxleURLLoaderThrottle() = default;

// Copied from Brave's DispatchBlockedEventForWebContents pattern.
void LuxxleURLLoaderThrottle::NotifyItemBlocked(const GURL& url) {
  if (!wc_getter_) {
    return;
  }
  auto* web_contents = wc_getter_.Run();
  if (!web_contents) {
    return;
  }
  auto* helper =
      brave_shields::BraveShieldsTabHelper::FromWebContents(web_contents);
  if (!helper) {
    return;
  }
  helper->HandleItemBlocked(brave_shields::kAds, url.spec());
}

// Static: runs on AdBlockService's task runner.
// Copied from Brave's ShouldBlockRequestOnTaskRunner in
// brave_ad_block_tp_network_delegate_helper.cc
LuxxleURLLoaderThrottle::BlockResult
LuxxleURLLoaderThrottle::CheckOnTaskRunner(
    brave_shields::AdBlockService* service,
    GURL url,
    std::string tab_host,
    blink::mojom::ResourceType resource_type) {
  BlockResult result;

  // Copied from Brave's ShouldBlockRequestOnTaskRunner — pass the actual
  // resource type so filter rules like $script, $image, $xmlhttprequest match.
  auto adblock_result = service->ShouldStartRequest(
      url,
      resource_type,
      tab_host,
      /*aggressive_blocking=*/false,
      /*previously_matched_rule=*/false,
      /*previously_matched_exception=*/false,
      /*previously_matched_important=*/false);

  result.should_block = adblock_result.matched && !adblock_result.has_exception;
  if (result.should_block) {
    LOG(ERROR) << "LUXXLE: BLOCKED " << url.spec()
               << " type=" << static_cast<int>(resource_type)
               << " tab=" << tab_host;
  }
  return result;
}

// Runs on UI thread after background check completes.
// Copied from Brave's OnShouldBlockRequestResult pattern.
void LuxxleURLLoaderThrottle::OnCheckComplete(GURL url, BlockResult result) {
  if (result.should_block) {
    NotifyItemBlocked(url);
    delegate_->CancelWithError(net::ERR_BLOCKED_BY_CLIENT);
  } else {
    delegate_->Resume();
  }
}

void LuxxleURLLoaderThrottle::WillStartRequest(
    network::ResourceRequest* request,
    bool* defer) {
  if (!ad_block_service_) {
    return;
  }

  const GURL& url = request->url;

  // Skip internal URLs — copied from Brave's AdBlockTPPreWork checks
  if (!url.SchemeIsHTTPOrHTTPS()) {
    return;
  }

  // Get the tab host for 1st/3rd party determination
  std::string tab_host;
  if (request->request_initiator.has_value()) {
    tab_host = request->request_initiator->host();
  }

  // Map request destination to ResourceType — copied from Brave's url_context.cc
  auto resource_type =
      static_cast<blink::mojom::ResourceType>(request->resource_type);

  // Defer the request while we check on the background thread.
  // Copied from Brave's pattern: return ERR_IO_PENDING, post to task runner,
  // resume/cancel in callback.
  *defer = true;

  ad_block_service_->GetTaskRunner()->PostTaskAndReplyWithResult(
      FROM_HERE,
      base::BindOnce(&LuxxleURLLoaderThrottle::CheckOnTaskRunner,
                     ad_block_service_.get(), url, tab_host, resource_type),
      base::BindOnce(&LuxxleURLLoaderThrottle::OnCheckComplete,
                     weak_factory_.GetWeakPtr(), url));
}

void LuxxleURLLoaderThrottle::WillRedirectRequest(
    net::RedirectInfo* redirect_info,
    const network::mojom::URLResponseHead& response_head,
    bool* defer,
    std::vector<std::string>* to_be_removed_headers,
    net::HttpRequestHeaders* modified_headers,
    net::HttpRequestHeaders* modified_cors_exempt_headers) {
  // Redirect checking is synchronous-only in throttles.
  // Skip for now — the initial request check catches most ads.
}

}  // namespace luxxle
