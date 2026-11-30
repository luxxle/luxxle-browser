// Copyright 2026 Luxxle Inc. All rights reserved.

#include "luxxle/browser/luxxle_content_browser_client.h"

#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/path_service.h"
#include "base/functional/callback.h"
#include "base/task/sequenced_task_runner.h"
#include "base/task/thread_pool.h"
#include "brave/components/brave_shields/content/browser/ad_block_service.h"
#include "brave/components/brave_shields/content/browser/ad_block_subscription_download_manager.h"
#include "brave/components/cosmetic_filters/browser/cosmetic_filters_resources.h"
#include "brave/components/cosmetic_filters/common/cosmetic_filters.mojom.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile_manager.h"
#include "components/component_updater/component_updater_service.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/browser_context.h"
#include "content/public/browser/web_contents.h"
#include "luxxle/browser/net/luxxle_url_loader_throttle.h"
#include "content/public/browser/render_frame_host.h"
#include "mojo/public/cpp/bindings/binder_map.h"
#include "mojo/public/cpp/bindings/self_owned_receiver.h"
#include "third_party/blink/public/common/loader/url_loader_throttle.h"

namespace luxxle {

namespace {

LuxxleContentBrowserClient* g_luxxle_browser_client = nullptr;

void BindCosmeticFiltersResourcesOnTaskRunner(
    brave_shields::AdBlockService* ad_block_service,
    mojo::PendingReceiver<cosmetic_filters::mojom::CosmeticFiltersResources>
        receiver) {
  mojo::MakeSelfOwnedReceiver(
      std::make_unique<cosmetic_filters::CosmeticFiltersResources>(
          ad_block_service),
      std::move(receiver));
}

void BindCosmeticFiltersResources(
    content::RenderFrameHost* const frame_host,
    mojo::PendingReceiver<cosmetic_filters::mojom::CosmeticFiltersResources>
        receiver) {
  LOG(ERROR) << "LUXXLE: BindCosmeticFiltersResources called!";
  auto* client = GetLuxxleBrowserClient();
  if (!client || !client->ad_block_service()) {
    LOG(ERROR) << "LUXXLE: No client or ad_block_service!";
    return;
  }
  client->ad_block_service()->GetTaskRunner()->PostTask(
      FROM_HERE,
      base::BindOnce(&BindCosmeticFiltersResourcesOnTaskRunner,
                     base::Unretained(client->ad_block_service()),
                     std::move(receiver)));
}

}  // namespace

LuxxleContentBrowserClient::LuxxleContentBrowserClient() {
  g_luxxle_browser_client = this;
  LOG(ERROR) << "LUXXLE: LuxxleContentBrowserClient created";
}

LuxxleContentBrowserClient::~LuxxleContentBrowserClient() {
  g_luxxle_browser_client = nullptr;
}

LuxxleContentBrowserClient* GetLuxxleBrowserClient() {
  return g_luxxle_browser_client;
}

brave_shields::AdBlockService* LuxxleContentBrowserClient::ad_block_service() {
  if (!g_browser_process || !g_browser_process->local_state()) {
    return nullptr;
  }
  EnsureAdBlockServiceCreated();
  return ad_block_service_.get();
}

void LuxxleContentBrowserClient::EnsureAdBlockServiceCreated() {
  if (ad_block_service_) {
    return;
  }

  LOG(ERROR) << "LUXXLE: Creating AdBlockService NOW";

  auto task_runner = base::ThreadPool::CreateSequencedTaskRunner(
      {base::MayBlock(), base::TaskPriority::USER_BLOCKING,
       base::TaskShutdownBehavior::SKIP_ON_SHUTDOWN});

  // Use the user data dir as profile dir (needed by AdBlockCustomResourceProvider)
  base::FilePath profile_dir;
  if (g_browser_process->profile_manager()) {
    profile_dir = g_browser_process->profile_manager()->user_data_dir();
  } else {
    // Fallback to exe dir
    base::PathService::Get(base::DIR_EXE, &profile_dir);
  }

  ad_block_service_ = std::make_unique<brave_shields::AdBlockService>(
      g_browser_process->local_state(),
      g_browser_process->GetApplicationLocale(),
      g_browser_process->component_updater(), task_runner,
      brave_shields::AdBlockSubscriptionDownloadManager::DownloadManagerGetter(),
      profile_dir);

  LOG(ERROR) << "LUXXLE: AdBlockService created successfully, profile_dir="
             << profile_dir.AsUTF8Unsafe();
}

std::vector<std::unique_ptr<blink::URLLoaderThrottle>>
LuxxleContentBrowserClient::CreateURLLoaderThrottles(
    const network::ResourceRequest& request,
    content::BrowserContext* browser_context,
    const base::RepeatingCallback<content::WebContents*()>& wc_getter,
    content::NavigationUIData* navigation_ui_data,
    content::FrameTreeNodeId frame_tree_node_id,
    std::optional<int64_t> navigation_id) {
  // Debug: write marker when throttles are requested
  static bool throttle_marker_written = false;
  if (!throttle_marker_written) {
    base::FilePath exe_dir;
    base::PathService::Get(base::DIR_EXE, &exe_dir);
    base::WriteFile(exe_dir.AppendASCII("luxxle_throttle.txt"),
                    "CreateURLLoaderThrottles called");
    throttle_marker_written = true;
  }
  // Get Chrome's default throttles first.
  auto throttles = ChromeContentBrowserClient::CreateURLLoaderThrottles(
      request, browser_context, wc_getter, navigation_ui_data,
      frame_tree_node_id, navigation_id);

  // Add Luxxle's ad blocker throttle.
  // Pass wc_getter so blocked items are reported to BraveShieldsTabHelper.
  throttles.push_back(
      std::make_unique<LuxxleURLLoaderThrottle>(ad_block_service(), wc_getter));

  return throttles;
}

void LuxxleContentBrowserClient::RegisterBrowserInterfaceBindersForFrame(
    content::RenderFrameHost* render_frame_host,
    mojo::BinderMapWithContext<content::RenderFrameHost*>* map) {
  LOG(ERROR) << "LUXXLE: RegisterBrowserInterfaceBindersForFrame called";
  ChromeContentBrowserClient::RegisterBrowserInterfaceBindersForFrame(
      render_frame_host, map);

  // Bind the cosmetic filters mojo interface so the renderer can request
  // CSS hiding rules and scriptlets from the ad-block service.
  map->Add<cosmetic_filters::mojom::CosmeticFiltersResources>(
      base::BindRepeating(&BindCosmeticFiltersResources));
}

}  // namespace luxxle
