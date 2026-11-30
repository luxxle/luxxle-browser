// Copyright (c) 2026 The Luxxle Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#ifndef BRAVE_BROWSER_UI_WEBUI_LUXXLE_NEW_TAB_LUXXLE_NEW_TAB_UI_H_
#define BRAVE_BROWSER_UI_WEBUI_LUXXLE_NEW_TAB_LUXXLE_NEW_TAB_UI_H_

#include <memory>

#include "components/omnibox/browser/searchbox.mojom.h"
#include "mojo/public/cpp/bindings/pending_receiver.h"
#include "mojo/public/cpp/bindings/pending_remote.h"
#include "mojo/public/cpp/bindings/receiver.h"
#include "ui/webui/mojo_web_ui_controller.h"

namespace contextual_search {
class ContextualSearchSessionHandle;
}  // namespace contextual_search

class RealboxHandler;

class LuxxleNewTabUI : public ui::MojoWebUIController,
                      public searchbox::mojom::PageHandlerFactory {
 public:
  explicit LuxxleNewTabUI(content::WebUI* web_ui);
  ~LuxxleNewTabUI() override;

  LuxxleNewTabUI(const LuxxleNewTabUI&) = delete;
  LuxxleNewTabUI& operator=(const LuxxleNewTabUI&) = delete;

  void BindInterface(
      mojo::PendingReceiver<searchbox::mojom::PageHandlerFactory> receiver);

  void CreatePageHandler(
      mojo::PendingRemote<searchbox::mojom::Page> page,
      mojo::PendingReceiver<searchbox::mojom::PageHandler> receiver) override;

 private:
  // Returns a (possibly null) contextual-search session handle on demand.
  // Realbox uses contextual-search for "search what's on the page" features
  // that we don't surface from the NTP, so returning null is fine.
  contextual_search::ContextualSearchSessionHandle* GetContextualSessionHandle();

  std::unique_ptr<RealboxHandler> realbox_handler_;
  mojo::Receiver<searchbox::mojom::PageHandlerFactory>
      searchbox_factory_receiver_{this};

  WEB_UI_CONTROLLER_TYPE_DECL();
};

#endif  // BRAVE_BROWSER_UI_WEBUI_LUXXLE_NEW_TAB_LUXXLE_NEW_TAB_UI_H_
