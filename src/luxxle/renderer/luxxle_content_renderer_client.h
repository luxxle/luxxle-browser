// Copyright 2026 Luxxle Inc. All rights reserved.

#ifndef LUXXLE_RENDERER_LUXXLE_CONTENT_RENDERER_CLIENT_H_
#define LUXXLE_RENDERER_LUXXLE_CONTENT_RENDERER_CLIENT_H_

#include "content/public/renderer/content_renderer_client.h"

namespace luxxle {

class LuxxleContentRendererClient : public content::ContentRendererClient {
 public:
  LuxxleContentRendererClient();
  ~LuxxleContentRendererClient() override;

  LuxxleContentRendererClient(const LuxxleContentRendererClient&) = delete;
  LuxxleContentRendererClient& operator=(const LuxxleContentRendererClient&) =
      delete;

  // content::ContentRendererClient:
  void RenderFrameCreated(content::RenderFrame* render_frame) override;
  void RunScriptsAtDocumentStart(content::RenderFrame* render_frame) override;
};

}  // namespace luxxle

#endif  // LUXXLE_RENDERER_LUXXLE_CONTENT_RENDERER_CLIENT_H_
