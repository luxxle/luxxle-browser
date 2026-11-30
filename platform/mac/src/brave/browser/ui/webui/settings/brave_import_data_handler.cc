/* Copyright (c) 2020 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/webui/settings/brave_import_data_handler.h"

#include "base/auto_reset.h"
#include "base/json/json_reader.h"
#include "base/strings/escape.h"
#include "chrome/browser/bookmarks/bookmark_model_factory.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile_attributes_entry.h"
#include "chrome/browser/profiles/profile_attributes_storage.h"
#include "chrome/browser/profiles/profile_manager.h"
#include "chrome/browser/profiles/profile_window.h"
#include "chrome/browser/profiles/profiles_state.h"
#include "chrome/browser/ui/chrome_pages.h"
#include "components/bookmarks/browser/bookmark_model.h"
#include "components/bookmarks/common/bookmark_constants.h"
#include "base/files/file_util.h"
#include "base/task/thread_pool.h"
#include <memory>
#include <string>
#include <utility>

#include "base/check.h"
#include "base/logging.h"
#include "brave/browser/importer/brave_external_process_importer_host.h"
#include "chrome/browser/importer/importer_list.h"
#include "chrome/browser/importer/profile_writer.h"
#include "chrome/browser/profiles/profile.h"
#include "content/public/browser/browser_task_traits.h"
#include "content/public/browser/browser_thread.h"
#include "content/public/browser/web_contents.h"

#if BUILDFLAG(IS_MAC)
#include "base/apple/foundation_util.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/task/thread_pool.h"
#include "brave/browser/ui/webui/settings/brave_full_disk_access_confirm_dialog_delegate.h"
#include "chrome/browser/ui/browser_window/public/global_browser_collection.h"
#include "chrome/browser/ui/tab_modal_confirm_dialog.h"
#endif  // BUILDFLAG(IS_MAC)

namespace {
bool HasBookmarkUrl(const base::DictValue& node) {
  if (node.FindString("url")) {
    return true;
  }
  const auto* children = node.FindList("children");
  if (children) {
    for (const auto& child : *children) {
      if (child.is_dict() && HasBookmarkUrl(child.GetDict())) {
        return true;
      }
    }
  }
  return false;
}

bool StoredProfileHasBookmarks(const base::FilePath& path) {
  for (const auto* name : {bookmarks::kLocalOrSyncableBookmarksFileName,
                           bookmarks::kAccountBookmarksFileName}) {
    std::string contents;
    if (!base::ReadFileToString(path.Append(name), &contents)) {
      continue;
    }
    auto data = base::JSONReader::ReadDict(contents, base::JSON_PARSE_RFC);
    const auto* roots = data ? data->FindDict("roots") : nullptr;
    if (roots) {
      for (const auto [key, root] : *roots) {
        if (root.is_dict() && HasBookmarkUrl(root.GetDict())) {
          return true;
        }
      }
    }
  }
  return false;
}

bool CanOfferProfile(ProfileAttributesEntry* entry) {
  return !entry->IsOmitted() && !entry->IsSigninRequired();
}

#if BUILDFLAG(IS_MAC)
bool HasProperDiskAccessPermission(uint16_t imported_items) {
  DCHECK(imported_items);

  const base::FilePath& library_dir = base::apple::GetUserLibraryPath();
  const base::FilePath safari_dir = library_dir.Append("Safari");

  if (imported_items & user_data_importer::FAVORITES) {
    const base::FilePath bookmarks_path = safari_dir.Append("Bookmarks.plist");
    if (!base::PathIsReadable(bookmarks_path)) {
      LOG(ERROR) << __func__ << " " << bookmarks_path << " is not accessible."
                 << " Please check full disk access permission.";
      return false;
    }
  }

  if (imported_items & user_data_importer::HISTORY) {
    const base::FilePath history_path = safari_dir.Append("History.plist");
    if (!PathIsWritable(history_path)) {
      LOG(ERROR) << __func__ << " " << history_path << " is not accessible."
                 << " Please check full disk access permission.";
      return false;
    }
  }

  return true;
}
#endif  // BUILDFLAG(IS_MAC)
constexpr char kImportStatusSucceeded[] = "succeeded";
constexpr char kImportStatusFailed[] = "failed";
}  // namespace

namespace settings {

BraveImportDataHandler::BraveImportDataHandler() = default;
BraveImportDataHandler::~BraveImportDataHandler() = default;

void BraveImportDataHandler::RegisterMessages() {
  ImportDataHandler::RegisterMessages();
  web_ui()->RegisterMessageCallback(
      "importAsProfile",
      base::BindRepeating(&BraveImportDataHandler::HandleImportAsProfile,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "getImportDestinations",
      base::BindRepeating(&BraveImportDataHandler::GetImportDestinations,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "openImportProfile",
      base::BindRepeating(&BraveImportDataHandler::OpenImportProfile,
                          base::Unretained(this)));
}

void BraveImportDataHandler::GetImportDestinations(
    const base::ListValue& args) {
  AllowJavascript();
  CHECK_EQ(args.size(), 1u);
  auto* manager = g_browser_process->profile_manager();
  auto* current = Profile::FromWebUI(web_ui());
  base::ListValue choices;
  std::vector<std::pair<size_t, base::FilePath>> unloaded;
  for (auto* entry : manager->GetProfileAttributesStorage()
                         .GetAllProfilesAttributesSortedByNameWithCheck()) {
    if (!current->IsRegularProfile() || !CanOfferProfile(entry)) {
      continue;
    }
    const auto path = entry->GetPath();
    base::DictValue choice;
    choice.Set("id", path.BaseName().AsUTF8Unsafe());
    choice.Set("name", entry->GetName());
    choice.Set("canCreate", profiles::IsProfileCreationAllowed());
    choice.Set("current", path == current->GetPath());
    auto* loaded = manager->GetProfileByPath(path);
    auto* model =
        loaded ? BookmarkModelFactory::GetForBrowserContext(loaded) : nullptr;
    if (model && model->loaded()) {
      choice.Set("hasBookmarks", model->HasBookmarks());
    } else {
      unloaded.emplace_back(choices.size(), path);
    }
    choices.Append(std::move(choice));
  }
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, {base::MayBlock()},
      base::BindOnce(
          [](base::ListValue choices,
             std::vector<std::pair<size_t, base::FilePath>> unloaded) {
            for (const auto& [index, path] : unloaded) {
              choices[index].GetDict().Set("hasBookmarks",
                                           StoredProfileHasBookmarks(path));
            }
            return choices;
          },
          std::move(choices), std::move(unloaded)),
      base::BindOnce(&BraveImportDataHandler::SendDestinations,
                     weak_factory_.GetWeakPtr(), args[0].GetString()));
}

void BraveImportDataHandler::SendDestinations(const std::string& callback_id,
                                              base::ListValue choices) {
  ResolveJavascriptCallback(base::Value(callback_id), choices);
}

void BraveImportDataHandler::OpenImportProfile(const base::ListValue& args) {
  CHECK(args.size() == 3u || args.size() == 4u);
  AllowJavascript();
  const auto& callback_id = args[0];
  const auto& action = args[2].GetString();
  if (Profile::FromWebUI(web_ui())->IsRegularProfile() &&
      (action == "switch" || action == "bookmarks" || action == "import" ||
       action == "file")) {
    for (auto* entry : g_browser_process->profile_manager()
                           ->GetProfileAttributesStorage()
                           .GetAllProfilesAttributes()) {
      if (!CanOfferProfile(entry) ||
          entry->GetPath().BaseName().AsUTF8Unsafe() != args[1].GetString()) {
        continue;
      }
      std::string subpage = "importData";
      if (action == "file") {
        subpage += "?source=bookmarks";
      } else if (action == "import" && args.size() == 4u) {
        subpage += "?browser=" +
                   base::EscapeQueryParamValue(args[3].GetString(), false);
      }
      profiles::SwitchToProfile(
          entry->GetPath(), false,
          base::BindOnce(
              [](base::WeakPtr<BraveImportDataHandler> self,
                 std::string callback_id, std::string action,
                 std::string subpage, BrowserWindowInterface* browser) {
                if (browser) {
                  if (action == "bookmarks") {
                    chrome::ShowBookmarkManager(browser);
                  } else if (action != "switch") {
                    chrome::ShowSettingsSubPage(browser, subpage);
                  }
                }
                if (self) {
                  self->ResolveJavascriptCallback(
                      base::Value(callback_id),
                      base::Value(browser != nullptr));
                }
              },
              weak_factory_.GetWeakPtr(), callback_id.GetString(), action,
              std::move(subpage)));
      return;
    }
  }
  ResolveJavascriptCallback(callback_id, base::Value(false));
}

void BraveImportDataHandler::HandleImportAsProfile(
    const base::ListValue& args) {
  if (creating_profile_ || !import_observers_.empty()) {
    return;
  }
  if (!Profile::FromWebUI(web_ui())->IsRegularProfile() ||
      !profiles::IsProfileCreationAllowed()) {
    FireWebUIListener("import-data-status-changed",
                      base::Value(kImportStatusFailed));
    return;
  }
  base::AutoReset<bool> scope(&import_as_profile_, true);
  HandleImportData(args);
}

void BraveImportDataHandler::AllocateImportProfile(
    const std::u16string& name, base::OnceCallback<void(Profile*)> callback) {
  auto& storage =
      g_browser_process->profile_manager()->GetProfileAttributesStorage();
  ProfileManager::CreateMultiProfileAsync(
      name, storage.ChooseAvatarIconIndexForNewProfile(), false, std::move(callback));
}

void BraveImportDataHandler::CreateImportProfile(
    user_data_importer::SourceProfile source,
    uint16_t items) {
  const auto name =
      source.profile.empty() ? source.importer_name : source.profile;
  AllocateImportProfile(
      name,
      base::BindOnce(
          [](base::WeakPtr<BraveImportDataHandler> self,
             user_data_importer::SourceProfile source, uint16_t items,
             Profile* profile) {
            if (!self) {
              return;
            }
            self->creating_profile_ = false;
            if (!profile) {
              self->FireWebUIListener("import-data-status-changed",
                                      base::Value(kImportStatusFailed));
              return;
            }
            self->FireWebUIListener(
                "import-profile-created",
                base::Value(profile->GetPath().BaseName().AsUTF8Unsafe()));
            self->StartImportImpl(source, items, profile);
          },
          weak_factory_.GetWeakPtr(), std::move(source), items));
}

void BraveImportDataHandler::StartImport(
    const user_data_importer::SourceProfile& source_profile,
    uint16_t imported_items) {
  if (!imported_items) {
    return;
  }
  if (import_as_profile_) {
    if (source_profile.importer_type ==
        user_data_importer::TYPE_BOOKMARKS_FILE) {
      return;
    }
    creating_profile_ = true;
    FireWebUIListener("import-data-status-changed", base::Value("inProgress"));
#if BUILDFLAG(IS_MAC)
    CheckDiskAccess(imported_items, source_profile.source_path,
                    source_profile.importer_type,
                    base::BindOnce(&BraveImportDataHandler::CreateImportProfile,
                                   weak_factory_.GetWeakPtr(), source_profile,
                                   imported_items));
#else
    CreateImportProfile(source_profile, imported_items);
#endif
    return;
  }
  Profile* profile = Profile::FromWebUI(web_ui());
#if BUILDFLAG(IS_MAC)
  CheckDiskAccess(imported_items, source_profile.source_path,
                  source_profile.importer_type,
                  base::BindOnce(&BraveImportDataHandler::StartImportImpl,
                                 weak_factory_.GetWeakPtr(), source_profile,
                                 imported_items, profile));
#else
  StartImportImpl(source_profile, imported_items, profile);
#endif
}

void BraveImportDataHandler::StartImportImpl(
    const user_data_importer::SourceProfile& source_profile,
    uint16_t imported_items,
    Profile* profile) {
  // If another import is already ongoing, let it finish silently.
  if (import_observers_.count(source_profile.source_path)) {
    import_observers_.erase(source_profile.source_path);
  }

  import_did_succeed_ = false;

  FireWebUIListener("import-data-status-changed", base::Value("inProgress"));

  // Using weak pointers because it destroys itself when finshed.
  auto* importer_host = new BraveExternalProcessImporterHost();
  import_observers_[source_profile.source_path] =
      std::make_unique<BraveImporterObserver>(
          importer_host, source_profile, imported_items,
          base::BindRepeating(&BraveImportDataHandler::NotifyImportProgress,
                              weak_factory_.GetWeakPtr()));

  importer_host->set_parent_window(
      web_ui()->GetWebContents()->GetTopLevelNativeWindow());
  importer_host->set_parent_view(web_ui()->GetWebContents()->GetNativeView());

  importer_host->StartImportSettings(source_profile, profile, imported_items,
                                     new ProfileWriter(profile));
}

void BraveImportDataHandler::NotifyImportProgress(
    const user_data_importer::SourceProfile& source_profile,
    const base::DictValue& info) {
  const std::string* event = info.FindString("event");
  if (!event) {
    return;
  }
  if (*event == "ImportEnded") {
    content::GetUIThreadTaskRunner({})->PostTask(
        FROM_HERE, base::BindOnce(&BraveImportDataHandler::FinishImport,
                                  weak_factory_.GetWeakPtr(), source_profile,
                                  info.FindBool("succeeded").value_or(false)));
  }
}

void BraveImportDataHandler::HandleImportData(const base::ListValue& args) {
  ImportDataHandler::HandleImportData(args);
}

void BraveImportDataHandler::FinishImport(
    const user_data_importer::SourceProfile& source_profile,
    bool succeeded) {
  import_observers_.erase(source_profile.source_path);
  OnImportEnded(source_profile, succeeded);
}

void BraveImportDataHandler::OnImportEnded(
    const user_data_importer::SourceProfile& source_profile,
    bool succeeded) {
  FireWebUIListener(
      "import-data-status-changed",
      base::Value(succeeded ? kImportStatusSucceeded : kImportStatusFailed));
}

void BraveImportDataHandler::OnJavascriptDisallowed() {
  ImportDataHandler::OnJavascriptDisallowed();

  // When the WebUI is unloading, we ignore all further updates from the host as
  // ImportDataHandler does.
  import_observers_.clear();
  weak_factory_.InvalidateWeakPtrs();
}

const user_data_importer::SourceProfile&
BraveImportDataHandler::GetSourceProfileAt(int browser_index) {
  return importer_list_->GetSourceProfileAt(browser_index);
}

#if BUILDFLAG(IS_MAC)
void BraveImportDataHandler::CheckDiskAccess(
    uint16_t imported_items,
    base::FilePath source_path,
    user_data_importer::ImporterType importer_type,
    ContinueImportCallback callback) {
  DCHECK_CURRENTLY_ON(content::BrowserThread::UI);

  guide_dialog_is_requested_ = false;

  if (importer_type == user_data_importer::TYPE_SAFARI) {
    // Start import if Brave has full disk access permission.
    // If not, show dialog that has infos about that permission.
    base::ThreadPool::PostTaskAndReplyWithResult(
        FROM_HERE, {base::MayBlock()},
        base::BindOnce(&HasProperDiskAccessPermission, imported_items),
        base::BindOnce(&BraveImportDataHandler::OnGetDiskAccessPermission,
                       weak_factory_.GetWeakPtr(), std::move(callback),
                       source_path));
    return;
  }
  std::move(callback).Run();
}

void BraveImportDataHandler::OnGetDiskAccessPermission(
    ContinueImportCallback callback,
    base::FilePath source_path,
    bool allowed) {
  if (!allowed) {
    // Notify to webui to finish import process and launch tab modal dialog
    // to guide full disk access information to users.
    // Guide dialog will be opened after import dialog is closed.
    FireWebUIListener("import-data-status-changed", base::Value("failed"));
    if (import_observers_.count(source_path)) {
      import_observers_[source_path]->ImportEnded();
    }
    // Observing web_contents is started here to know the closing timing of
    // import dialog.
    Observe(web_ui()->GetWebContents());

    guide_dialog_is_requested_ = true;
    return;
  }

  std::move(callback).Run();
}

void BraveImportDataHandler::DidStopLoading() {
  Observe(nullptr);

  if (!guide_dialog_is_requested_) {
    return;
  }

  guide_dialog_is_requested_ = false;

  auto* web_contents = web_ui()->GetWebContents();
  TabModalConfirmDialog::Create(
      std::make_unique<FullDiskAccessConfirmDialogDelegate>(
          web_contents,
          GlobalBrowserCollection::GetInstance()->FindBrowserWithTab(
              web_contents)),
      web_contents);
}
#endif
}  // namespace settings
