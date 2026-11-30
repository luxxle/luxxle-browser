// Copyright 2026 Luxxle Inc. All rights reserved.

#include "luxxle/app/luxxle_main_delegate.h"

#include "luxxle/browser/luxxle_content_browser_client.h"

namespace luxxle {

LuxxleMainDelegate::LuxxleMainDelegate(const StartupTimestamps& timestamps)
    : ChromeMainDelegate(timestamps) {}

LuxxleMainDelegate::~LuxxleMainDelegate() = default;

content::ContentBrowserClient*
LuxxleMainDelegate::CreateContentBrowserClient() {
  // Use Chrome's default browser client — patched directly for ad-block mojo
  return ChromeMainDelegate::CreateContentBrowserClient();
}

content::ContentRendererClient*
LuxxleMainDelegate::CreateContentRendererClient() {
  // Just use Chrome's default renderer client
  return ChromeMainDelegate::CreateContentRendererClient();
}

}  // namespace luxxle
