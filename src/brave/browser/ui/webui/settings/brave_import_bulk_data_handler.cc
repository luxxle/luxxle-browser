/* Copyright (c) 2023 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/webui/settings/brave_import_bulk_data_handler.h"

#include <tuple>
#include <utility>

#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "brave/browser/ui/webui/brave_welcome_page/brave_welcome_page_prefs.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/profiles/profile_attributes_entry.h"
#include "chrome/browser/profiles/profile_attributes_storage.h"
#include "chrome/browser/profiles/profile_manager.h"
#include "chrome/browser/profiles/profiles_state.h"
#include "components/prefs/pref_service.h"

namespace settings {

BraveImportBulkDataHandler::BraveImportBulkDataHandler() = default;
BraveImportBulkDataHandler::~BraveImportBulkDataHandler() = default;

void BraveImportBulkDataHandler::RegisterMessages() {
  BraveImportDataHandler::RegisterMessages();
  web_ui()->RegisterMessageCallback(
      "importWelcomeProfile",
      base::BindRepeating(&BraveImportBulkDataHandler::HandleWelcomeImport,
                          base::Unretained(this)));
}

void BraveImportBulkDataHandler::HandleWelcomeImport(
    const base::ListValue& args) {
  CHECK_EQ(args.size(), 4u);
  AllowJavascript();
  if (!callback_id_.empty()) {
    ResolveJavascriptCallback(args[0], base::Value(false));
    return;
  }
  callback_id_ = args[0].GetString();
  destination_id_ = args[3].GetString();
  dispatched_ = false;
  if (Profile::FromWebUI(web_ui())->IsRegularProfile()) {
    base::ListValue selection;
    selection.Append(args[1].Clone());
    selection.Append(args[2].Clone());
    HandleImportData(selection);
  }
  if (!dispatched_ && !callback_id_.empty()) {
    Complete(false);
  }
}

void BraveImportBulkDataHandler::StartImport(
    const user_data_importer::SourceProfile& source,
    uint16_t items) {
  if (callback_id_.empty()) {
    BraveImportDataHandler::StartImport(source, items);
    return;
  }
  dispatched_ = true;
#if BUILDFLAG(IS_MAC)
  CheckDiskAccess(items, source.source_path, source.importer_type,
                  base::BindOnce(
                      [](base::WeakPtr<BraveImportBulkDataHandler> self,
                         user_data_importer::SourceProfile source,
                         uint16_t items, base::ScopedClosureRunner failure) {
                        std::ignore = failure.Release();
                        if (self) {
                          self->PrepareDestination(std::move(source), items);
                        }
                      },
                      weak_factory_.GetWeakPtr(), source, items,
                      base::ScopedClosureRunner(
                          base::BindOnce(&BraveImportBulkDataHandler::Complete,
                                         weak_factory_.GetWeakPtr(), false))));
#else
  PrepareDestination(source, items);
#endif
}

void BraveImportBulkDataHandler::PrepareDestination(
    user_data_importer::SourceProfile source,
    uint16_t items) {
  auto ready = base::BindOnce(&BraveImportBulkDataHandler::OnDestinationReady,
                              weak_factory_.GetWeakPtr(), source, items);
  if (destination_id_.empty()) {
    if (!profiles::IsProfileCreationAllowed()) {
      Complete(false);
      return;
    }
    AllocateImportProfile(
        source.profile.empty() ? source.importer_name : source.profile,
        std::move(ready));
    return;
  }
  auto* manager = g_browser_process->profile_manager();
  for (auto* entry :
       manager->GetProfileAttributesStorage().GetAllProfilesAttributes()) {
    if (entry->GetPath().BaseName().AsUTF8Unsafe() == destination_id_ &&
        !entry->IsOmitted() && !entry->IsSigninRequired()) {
      manager->LoadProfileByPath(entry->GetPath(), false, std::move(ready));
      return;
    }
  }
  Complete(false);
}

void BraveImportBulkDataHandler::OnDestinationReady(
    user_data_importer::SourceProfile source,
    uint16_t items,
    Profile* profile) {
  auto* entry = profile ? g_browser_process->profile_manager()
                              ->GetProfileAttributesStorage()
                              .GetProfileAttributesWithPath(profile->GetPath())
                        : nullptr;
  if (!entry || !profile->IsRegularProfile() || entry->IsOmitted() ||
      entry->IsSigninRequired()) {
    Complete(false);
    return;
  }
  if (destination_id_.empty()) {
    profile->GetPrefs()->SetBoolean(
        brave_welcome_page::prefs::kHasSeenBraveWelcomePage, true);
  }
  StartImportImpl(source, items, profile);
}

void BraveImportBulkDataHandler::OnImportEnded(
    const user_data_importer::SourceProfile& source,
    bool succeeded) {
  BraveImportDataHandler::OnImportEnded(source, succeeded);
  if (!callback_id_.empty()) {
    Complete(succeeded);
  }
}

void BraveImportBulkDataHandler::Complete(bool succeeded) {
  if (callback_id_.empty()) {
    return;
  }
  ResolveJavascriptCallback(base::Value(std::exchange(callback_id_, {})),
                            base::Value(succeeded));
}

void BraveImportBulkDataHandler::OnJavascriptDisallowed() {
  weak_factory_.InvalidateWeakPtrs();
  callback_id_.clear();
  BraveImportDataHandler::OnJavascriptDisallowed();
}

}  // namespace settings
