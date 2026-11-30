// Copyright 2026 Luxxle Inc. All rights reserved.

#ifndef LUXXLE_APP_LUXXLE_MAIN_DELEGATE_H_
#define LUXXLE_APP_LUXXLE_MAIN_DELEGATE_H_

#include <memory>
#include <optional>

#include "chrome/app/chrome_main_delegate.h"
#include "content/public/browser/content_browser_client.h"
#include "content/public/renderer/content_renderer_client.h"

namespace luxxle {

class LuxxleMainDelegate : public ChromeMainDelegate {
 public:
  explicit LuxxleMainDelegate(const StartupTimestamps& timestamps);
  ~LuxxleMainDelegate() override;

  LuxxleMainDelegate(const LuxxleMainDelegate&) = delete;
  LuxxleMainDelegate& operator=(const LuxxleMainDelegate&) = delete;

  // content::ContentMainDelegate:
  content::ContentBrowserClient* CreateContentBrowserClient() override;
  content::ContentRendererClient* CreateContentRendererClient() override;
  // PostEarlyInitialization removed - pak loading will be done elsewhere

 private:
  std::unique_ptr<content::ContentBrowserClient> browser_client_;
  std::unique_ptr<content::ContentRendererClient> renderer_client_;
};

}  // namespace luxxle

#endif  // LUXXLE_APP_LUXXLE_MAIN_DELEGATE_H_
