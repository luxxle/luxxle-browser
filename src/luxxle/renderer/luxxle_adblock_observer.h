// Copyright 2026 Luxxle Inc. All rights reserved.

#ifndef LUXXLE_RENDERER_LUXXLE_ADBLOCK_OBSERVER_H_
#define LUXXLE_RENDERER_LUXXLE_ADBLOCK_OBSERVER_H_

#include "brave/components/cosmetic_filters/common/cosmetic_filters.mojom.h"
#include "content/public/renderer/render_frame_observer.h"
#include "mojo/public/cpp/bindings/remote.h"
#include "url/gurl.h"

namespace luxxle {

class LuxxleAdblockObserver : public content::RenderFrameObserver {
 public:
  explicit LuxxleAdblockObserver(content::RenderFrame* render_frame);
  ~LuxxleAdblockObserver() override;

  void ReadyToCommitNavigation(
      blink::WebDocumentLoader* document_loader) override;
  void DidCommitProvisionalLoad(ui::PageTransition transition) override;
  void OnDestruct() override;

 private:
  void OnUrlCosmeticResources(base::Value result);
  bool EnsureConnected();

  mojo::Remote<cosmetic_filters::mojom::CosmeticFiltersResources> remote_;
  GURL pending_url_;
  bool pending_youtube_inject_ = false;
};

}  // namespace luxxle

#endif
