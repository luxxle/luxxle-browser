// Copyright 2026 Luxxle Inc. All rights reserved.
// Based on Brave's CosmeticFiltersJsRenderFrameObserver

#include "luxxle/renderer/luxxle_adblock_observer.h"

#include <optional>

#include "base/functional/bind.h"
#include "base/logging.h"
#include "base/values.h"
#include "chrome/common/chrome_isolated_world_ids.h"
#include "content/public/renderer/render_frame.h"
#include "third_party/blink/public/platform/browser_interface_broker_proxy.h"
#include "third_party/blink/public/platform/web_isolated_world_info.h"
#include "third_party/blink/public/web/web_document.h"
#include "third_party/blink/public/web/web_document_loader.h"
#include "third_party/blink/public/web/web_local_frame.h"
#include "third_party/blink/public/web/web_script_source.h"

namespace luxxle {

namespace {

// Copied from Brave: empty CSP on isolated world bypasses Trusted Types
void EnsureIsolatedWorldInitialized(int world_id) {
  static std::optional<int> last_used_world_id;
  if (last_used_world_id)
    return;
  last_used_world_id = world_id;

  blink::WebIsolatedWorldInfo info;
  info.security_origin =
      blink::WebSecurityOrigin::Create(GURL("chrome://cosmetic_filters"));
  info.content_security_policy = blink::WebString::FromUTF8("");
  blink::SetIsolatedWorldInfo(world_id, info);
}

}  // namespace

LuxxleAdblockObserver::LuxxleAdblockObserver(
    content::RenderFrame* render_frame)
    : RenderFrameObserver(render_frame) {}

LuxxleAdblockObserver::~LuxxleAdblockObserver() = default;

void LuxxleAdblockObserver::OnDestruct() {
  delete this;
}

bool LuxxleAdblockObserver::EnsureConnected() {
  if (!remote_.is_bound()) {
    render_frame()->GetBrowserInterfaceBroker().GetInterface(
        remote_.BindNewPipeAndPassReceiver());
  }
  return remote_.is_bound();
}

void LuxxleAdblockObserver::ReadyToCommitNavigation(
    blink::WebDocumentLoader* document_loader) {
  EnsureIsolatedWorldInitialized(ISOLATED_WORLD_ID_BRAVE_INTERNAL);
  remote_.reset();  // Reset mojo connection for new navigation

  pending_url_ = GURL();
  pending_youtube_inject_ = false;

  if (!document_loader)
    return;

  GURL url(document_loader->GetUrl());
  if (!url.SchemeIsHTTPOrHTTPS())
    return;

  pending_url_ = url;
  const std::string host(url.host());
  if (host.find("youtube") != std::string::npos) {
    pending_youtube_inject_ = true;
  }
}

void LuxxleAdblockObserver::DidCommitProvisionalLoad(
    ui::PageTransition transition) {
  if (!pending_url_.is_valid() || !pending_url_.SchemeIsHTTPOrHTTPS())
    return;

  if (!render_frame() || !render_frame()->GetWebFrame())
    return;

  if (EnsureConnected()) {
    remote_->UrlCosmeticResources(
        pending_url_.spec(), false,
        base::BindOnce(&LuxxleAdblockObserver::OnUrlCosmeticResources,
                       base::Unretained(this)));
  }
}

void LuxxleAdblockObserver::OnUrlCosmeticResources(base::Value result) {
  if (!render_frame() || !render_frame()->GetWebFrame())
    return;

  if (!result.is_dict())
    return;

  const base::Value::Dict& dict = result.GetDict();

  // Apply CSS hide selectors from AdBlockService (EasyList, etc.)
  const base::Value::List* hide_selectors = dict.FindList("hide_selectors");
  if (hide_selectors && !hide_selectors->empty()) {
    std::string css;
    for (const auto& sel : *hide_selectors) {
      if (sel.is_string()) {
        if (!css.empty())
          css += ",";
        css += sel.GetString();
      }
    }
    if (!css.empty()) {
      // Escape single quotes in CSS selectors
      std::string escaped_css;
      for (char c : css) {
        if (c == '\'') escaped_css += "\\'";
        else escaped_css += c;
      }

      std::string inject =
          "(function(){"
          "var s=document.createElement('style');"
          "s.textContent='" + escaped_css + "{display:none!important}';"
          "(document.head||document.documentElement).appendChild(s);"
          "})();";

      render_frame()->GetWebFrame()->ExecuteScriptInIsolatedWorld(
          ISOLATED_WORLD_ID_BRAVE_INTERNAL,
          blink::WebScriptSource(blink::WebString::FromUTF8(inject)),
          blink::BackForwardCacheAware::kAllow);

      LOG(ERROR) << "LUXXLE: Applied " << hide_selectors->size()
                 << " CSS hide selectors for " << pending_url_.host();
    }
  }

  // Inject scriptlets if any (from AdBlockService, not just YouTube)
  const std::string* injected_script = dict.FindString("injected_script");
  if (injected_script && !injected_script->empty()) {
    LOG(ERROR) << "LUXXLE: Got injected_script from AdBlockService, length="
               << injected_script->length();
  }
}

}  // namespace luxxle
