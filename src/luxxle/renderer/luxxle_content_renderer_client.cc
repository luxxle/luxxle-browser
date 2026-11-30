// Copyright 2026 Luxxle Inc. All rights reserved.

#include "luxxle/renderer/luxxle_content_renderer_client.h"

#include "content/public/renderer/render_frame.h"

namespace luxxle {

LuxxleContentRendererClient::LuxxleContentRendererClient() = default;
LuxxleContentRendererClient::~LuxxleContentRendererClient() = default;

void LuxxleContentRendererClient::RenderFrameCreated(
    content::RenderFrame* render_frame) {
  // Cosmetic filters disabled temporarily to stop renderer crashes.
  // Will re-enable once the browser is stable.
}

void LuxxleContentRendererClient::RunScriptsAtDocumentStart(
    content::RenderFrame* render_frame) {
}

}  // namespace luxxle
