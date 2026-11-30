/* Copyright (c) 2023 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_WEBUI_SETTINGS_BRAVE_IMPORT_BULK_DATA_HANDLER_H_
#define BRAVE_BROWSER_UI_WEBUI_SETTINGS_BRAVE_IMPORT_BULK_DATA_HANDLER_H_

#include <string>

#include "base/memory/weak_ptr.h"
#include "brave/browser/ui/webui/settings/brave_import_data_handler.h"

namespace settings {

// Welcome imports selected sources sequentially into the chosen destination.
class BraveImportBulkDataHandler : public BraveImportDataHandler {
 public:
  BraveImportBulkDataHandler();
  ~BraveImportBulkDataHandler() override;

 private:
  void RegisterMessages() override;
  void HandleWelcomeImport(const base::ListValue& args);
  void StartImport(const user_data_importer::SourceProfile& source,
                   uint16_t items) override;
  void PrepareDestination(user_data_importer::SourceProfile source,
                          uint16_t items);
  void OnDestinationReady(user_data_importer::SourceProfile source,
                          uint16_t items,
                          Profile* profile);
  void OnImportEnded(const user_data_importer::SourceProfile& source,
                     bool succeeded) override;
  void Complete(bool succeeded);
  void OnJavascriptDisallowed() override;

  std::string callback_id_;
  std::string destination_id_;
  bool dispatched_ = false;
  base::WeakPtrFactory<BraveImportBulkDataHandler> weak_factory_{this};
};

}  // namespace settings

#endif  // BRAVE_BROWSER_UI_WEBUI_SETTINGS_BRAVE_IMPORT_BULK_DATA_HANDLER_H_
