// Copyright 2026 Luxxle Inc. All rights reserved.

#ifndef LUXXLE_BROWSER_LUXXLE_CONTENT_BROWSER_CLIENT_H_
#define LUXXLE_BROWSER_LUXXLE_CONTENT_BROWSER_CLIENT_H_

#include <memory>
#include <vector>

#include "chrome/browser/chrome_content_browser_client.h"
#include "content/public/browser/frame_tree_node_id.h"

namespace brave_shields {
class AdBlockService;
}

namespace luxxle {

class LuxxleContentBrowserClient : public ChromeContentBrowserClient {
 public:
  LuxxleContentBrowserClient();
  ~LuxxleContentBrowserClient() override;

  LuxxleContentBrowserClient(const LuxxleContentBrowserClient&) = delete;
  LuxxleContentBrowserClient& operator=(const LuxxleContentBrowserClient&) =
      delete;

  // Returns the global AdBlockService instance.
  brave_shields::AdBlockService* ad_block_service();

  // content::ContentBrowserClient:
  std::vector<std::unique_ptr<blink::URLLoaderThrottle>>
  CreateURLLoaderThrottles(
      const network::ResourceRequest& request,
      content::BrowserContext* browser_context,
      const base::RepeatingCallback<content::WebContents*()>& wc_getter,
      content::NavigationUIData* navigation_ui_data,
      content::FrameTreeNodeId frame_tree_node_id,
      std::optional<int64_t> navigation_id) override;

  void RegisterBrowserInterfaceBindersForFrame(
      content::RenderFrameHost* render_frame_host,
      mojo::BinderMapWithContext<content::RenderFrameHost*>* map) override;

 private:
  void EnsureAdBlockServiceCreated();

  std::unique_ptr<brave_shields::AdBlockService> ad_block_service_;
};

// Global accessor for the LuxxleContentBrowserClient instance.
LuxxleContentBrowserClient* GetLuxxleBrowserClient();

}  // namespace luxxle

#endif  // LUXXLE_BROWSER_LUXXLE_CONTENT_BROWSER_CLIENT_H_
