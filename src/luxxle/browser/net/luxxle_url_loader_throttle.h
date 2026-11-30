// Copyright 2026 Luxxle Inc. All rights reserved.
// URL loader throttle that checks requests against the adblock-rust engine.
// Copied from Brave's async pattern: PostTaskAndReplyWithResult to the
// AdBlockService task runner, then resume/cancel on the IO thread.

#ifndef LUXXLE_BROWSER_NET_LUXXLE_URL_LOADER_THROTTLE_H_
#define LUXXLE_BROWSER_NET_LUXXLE_URL_LOADER_THROTTLE_H_

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "third_party/blink/public/common/loader/url_loader_throttle.h"
#include "third_party/blink/public/mojom/loader/resource_load_info.mojom-shared.h"

namespace content {
class WebContents;
}

namespace brave_shields {
class AdBlockService;
}

namespace luxxle {

class LuxxleURLLoaderThrottle : public blink::URLLoaderThrottle {
 public:
  using WebContentsGetter =
      base::RepeatingCallback<content::WebContents*()>;

  LuxxleURLLoaderThrottle(
      brave_shields::AdBlockService* ad_block_service,
      WebContentsGetter wc_getter);
  ~LuxxleURLLoaderThrottle() override;

  LuxxleURLLoaderThrottle(const LuxxleURLLoaderThrottle&) = delete;
  LuxxleURLLoaderThrottle& operator=(const LuxxleURLLoaderThrottle&) = delete;

  // blink::URLLoaderThrottle:
  void WillStartRequest(network::ResourceRequest* request,
                        bool* defer) override;
  void WillRedirectRequest(
      net::RedirectInfo* redirect_info,
      const network::mojom::URLResponseHead& response_head,
      bool* defer,
      std::vector<std::string>* to_be_removed_headers,
      net::HttpRequestHeaders* modified_headers,
      net::HttpRequestHeaders* modified_cors_exempt_headers) override;

 private:
  // Result from background thread check
  struct BlockResult {
    bool should_block = false;
  };

  // Runs on AdBlockService task runner — copied from Brave's
  // ShouldBlockRequestOnTaskRunner pattern
  static BlockResult CheckOnTaskRunner(
      brave_shields::AdBlockService* service,
      GURL url,
      std::string tab_host,
      blink::mojom::ResourceType resource_type);

  // Runs on UI thread with result — copied from Brave's
  // OnShouldBlockRequestResult pattern
  void OnCheckComplete(GURL url, BlockResult result);

  void NotifyItemBlocked(const GURL& url);

  raw_ptr<brave_shields::AdBlockService> ad_block_service_;
  WebContentsGetter wc_getter_;
  base::WeakPtrFactory<LuxxleURLLoaderThrottle> weak_factory_{this};
};

}  // namespace luxxle

#endif  // LUXXLE_BROWSER_NET_LUXXLE_URL_LOADER_THROTTLE_H_
