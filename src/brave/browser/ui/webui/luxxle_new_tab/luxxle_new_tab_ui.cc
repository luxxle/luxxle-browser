// Copyright (c) 2026 The Luxxle Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/browser/ui/webui/luxxle_new_tab/luxxle_new_tab_ui.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "base/functional/bind.h"
#include "base/json/json_writer.h"
#include "base/scoped_observation.h"
#include "brave/browser/luxxle_account/luxxle_account_service.h"
#include "brave/browser/luxxle_account/luxxle_account_service_factory.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile_attributes_entry.h"
#include "chrome/browser/profiles/profile_attributes_storage.h"
#include "chrome/browser/profiles/profile_attributes_storage_observer.h"
#include "chrome/browser/profiles/profile_avatar_icon_util.h"
#include "chrome/browser/profiles/profile_manager.h"
#include "ui/base/webui/web_ui_util.h"
#include "base/memory/ref_counted_memory.h"
#include "base/strings/escape.h"
#include "base/strings/strcat.h"
#include "base/strings/string_util.h"
#include "base/values.h"
#include "brave/browser/resources/luxxle_new_tab/grit/luxxle_new_tab_generated.h"
#include "brave/browser/resources/luxxle_new_tab/grit/luxxle_new_tab_generated_map.h"
#include "brave/components/brave_private_new_tab_ui/common/pref_names.h"
#include "brave/components/tor/buildflags/buildflags.h"
#include "brave/components/vector_icons/vector_icons.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/webui/favicon_source.h"
#include "components/favicon_base/favicon_url_parser.h"
#include "content/public/browser/url_data_source.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/browser/history/top_sites_factory.h"
#include "chrome/browser/new_tab_page/prefs/ntp_pref_names.h"
#include "chrome/browser/ntp_tiles/chrome_custom_links_manager_factory.h"
#include "components/history/core/browser/top_sites.h"
#include "components/ntp_tiles/custom_links_store.h"
#include "components/ntp_tiles/custom_links_pref_names.h"
#include "chrome/browser/ui/webui/searchbox/realbox_handler.h"
#include "chrome/common/pref_names.h"
#include "chrome/common/webui_url_constants.h"
#include "components/embedder_support/user_agent_utils.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/storage_partition.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_data_source.h"
#include "content/public/browser/web_ui_message_handler.h"
#include "net/base/net_errors.h"
#include "net/cookies/canonical_cookie.h"
#include "net/cookies/cookie_access_result.h"
#include "net/cookies/cookie_options.h"
#include "net/http/http_request_headers.h"
#include "net/traffic_annotation/network_traffic_annotation.h"
#include "services/network/public/mojom/cookie_manager.mojom.h"
#include "services/network/public/cpp/resource_request.h"
#include "services/network/public/cpp/shared_url_loader_factory.h"
#include "services/network/public/cpp/simple_url_loader.h"
#include "services/network/public/mojom/content_security_policy.mojom.h"
#include "services/network/public/mojom/fetch_api.mojom.h"
#include "services/network/public/mojom/url_response_head.mojom.h"
#include "ui/webui/webui_util.h"
#include "ui/gfx/vector_icon_types.h"
#include "url/gurl.h"
#include "url/url_constants.h"

#if BUILDFLAG(ENABLE_TOR)
#include "brave/browser/tor/tor_profile_service_factory.h"
#include "brave/components/tor/tor_launcher_factory.h"
#include "brave/components/tor/tor_profile_service.h"
#endif

namespace {

class LuxxleRealboxHandler : public RealboxHandler {
 public:
  using RealboxHandler::RealboxHandler;

  std::string AutocompleteIconToResourceName(
      const gfx::VectorIcon& icon) const override {
    if (icon.name == kLeoCaratRightIcon.name) {
      return "//resources/brave-icons/carat-right.svg";
    }
    return RealboxHandler::AutocompleteIconToResourceName(icon);
  }
};

constexpr char kLuxxleAutocompletePath[] = "luxxle-autocomplete/";
constexpr char kLuxxleCookiePath[] = "luxxle-cookie/";
constexpr char kLuxxleImagePath[] = "luxxle-image/";
constexpr size_t kMaxAutocompleteResponseSize = 256 * 1024;
constexpr size_t kMaxImageResponseSize = 5 * 1024 * 1024;

constexpr net::NetworkTrafficAnnotationTag kLuxxleAutocompleteAnnotation =
    net::DefineNetworkTrafficAnnotation("luxxle_new_tab_autocomplete", R"(
      semantics {
        sender: "Luxxle New Tab Page"
        description:
          "Fetches Luxxle search autocomplete suggestions for the search box "
          "on the New Tab Page."
        trigger:
          "The user types into the search box on the Luxxle New Tab Page."
        data:
          "The current search text and market code are sent as URL query "
          "parameters."
        internal {
          contacts {
            email: "support@luxxle.com"
          }
        }
        user_data {
          type: USER_CONTENT
        }
        destination: WEBSITE
        last_reviewed: "2026-05-20"
      }
      policy {
        cookies_allowed: NO
        setting:
          "Users can disable search suggestions in browser search settings."
        policy_exception_justification:
          "This request is controlled by the browser's search suggestion "
          "setting and does not require a separate enterprise policy."
      })");

constexpr net::NetworkTrafficAnnotationTag kLuxxleImageAnnotation =
    net::DefineNetworkTrafficAnnotation("luxxle_new_tab_background_image", R"(
      semantics {
        sender: "Luxxle New Tab Page"
        description:
          "Fetches Luxxle-hosted background images for the browser New Tab "
          "Page through the browser process."
        trigger:
          "The New Tab Page loads and applies the user's selected background "
          "or the default Luxxle background."
        data:
          "The URL of a Luxxle-hosted image selected for the New Tab Page."
        internal {
          contacts {
            email: "support@luxxle.com"
          }
        }
        user_data {
          type: NONE
        }
        destination: WEBSITE
        last_reviewed: "2026-05-20"
      }
      policy {
        cookies_allowed: NO
        setting:
          "Users can change the New Tab Page background from Luxxle settings."
        policy_exception_justification:
          "This request only loads the New Tab Page background image selected "
          "for the local browser profile."
      })");

bool ShouldHandleLuxxleRequest(const std::string& path) {
  return base::StartsWith(path, kLuxxleAutocompletePath,
                          base::CompareCase::SENSITIVE) ||
         base::StartsWith(path, kLuxxleCookiePath,
                           base::CompareCase::SENSITIVE) ||
         base::StartsWith(path, kLuxxleImagePath,
                          base::CompareCase::SENSITIVE);
}

void SendStringResponse(
    content::WebUIDataSource::GotDataCallback callback,
    std::string response) {
  std::move(callback).Run(
      base::MakeRefCounted<base::RefCountedString>(std::move(response)));
}

void OnLuxxleAutocompleteResponse(
    std::unique_ptr<network::SimpleURLLoader> loader,
    content::WebUIDataSource::GotDataCallback callback,
    std::optional<std::string> response_body) {
  int response_code = -1;
  if (loader->ResponseInfo() && loader->ResponseInfo()->headers) {
    response_code = loader->ResponseInfo()->headers->response_code();
  }

  if (loader->NetError() != net::OK || response_code < 200 ||
      response_code >= 300 || !response_body) {
    SendStringResponse(std::move(callback), "[]");
    return;
  }

  SendStringResponse(std::move(callback), std::move(*response_body));
}

void HandleLuxxleAutocompleteRequest(
    Profile* profile,
    const std::string& path,
    content::WebUIDataSource::GotDataCallback callback) {
  if (!base::StartsWith(path, kLuxxleAutocompletePath,
                        base::CompareCase::SENSITIVE)) {
    SendStringResponse(std::move(callback), "[]");
    return;
  }
  if (!profile->GetPrefs()->GetBoolean(prefs::kSearchSuggestEnabled)) {
    SendStringResponse(std::move(callback), "[]");
    return;
  }

  const std::string query = base::UnescapeURLComponent(
      path.substr(sizeof(kLuxxleAutocompletePath) - 1),
      base::UnescapeRule::URL_SPECIAL_CHARS_EXCEPT_PATH_SEPARATORS);
  const GURL url(base::StrCat({"https://luxxle.com/autocomplete?", query}));
  if (!url.is_valid()) {
    SendStringResponse(std::move(callback), "[]");
    return;
  }

  auto request = std::make_unique<network::ResourceRequest>();
  request->url = url;
  request->credentials_mode = network::mojom::CredentialsMode::kOmit;
  request->headers.SetHeader(net::HttpRequestHeaders::kUserAgent,
                             embedder_support::GetUserAgent());
  request->headers.SetHeader(net::HttpRequestHeaders::kAccept,
                             "application/json");

  auto loader = network::SimpleURLLoader::Create(
      std::move(request), kLuxxleAutocompleteAnnotation);
  auto* loader_ptr = loader.get();
  loader_ptr->DownloadToString(
      profile->GetURLLoaderFactory().get(),
      base::BindOnce(&OnLuxxleAutocompleteResponse, std::move(loader),
                     std::move(callback)),
      kMaxAutocompleteResponseSize);
}

bool IsAllowedLuxxleCookieName(const std::string& name) {
  return name == "background" || name == "preferences";
}

void SendCookieResponse(content::WebUIDataSource::GotDataCallback callback,
                        const std::string& name,
                        const std::string& value) {
  base::DictValue response;
  response.Set("name", name);
  response.Set("value", value);
  std::string json;
  base::JSONWriter::Write(response, &json);
  SendStringResponse(std::move(callback), std::move(json));
}

void OnLuxxleCookieList(
    const std::string& name,
    content::WebUIDataSource::GotDataCallback callback,
    const std::vector<::net::CookieWithAccessResult>& cookies,
    const std::vector<::net::CookieWithAccessResult>& excluded_cookies) {
  for (const auto& cookie_with_access : cookies) {
    const net::CanonicalCookie& cookie = cookie_with_access.cookie;
    if (cookie.Name() == name && cookie_with_access.access_result.status.IsInclude()) {
      SendCookieResponse(std::move(callback), name, cookie.Value());
      return;
    }
  }

  SendStringResponse(std::move(callback), "{}");
}

void HandleLuxxleCookieRequest(
    Profile* profile,
    const std::string& path,
    content::WebUIDataSource::GotDataCallback callback) {
  const std::string name = base::UnescapeURLComponent(
      path.substr(sizeof(kLuxxleCookiePath) - 1),
      base::UnescapeRule::URL_SPECIAL_CHARS_EXCEPT_PATH_SEPARATORS);
  if (!IsAllowedLuxxleCookieName(name)) {
    SendStringResponse(std::move(callback), "{}");
    return;
  }

  network::mojom::CookieManager* cookie_manager =
      profile->GetDefaultStoragePartition()
          ->GetCookieManagerForBrowserProcess();
  cookie_manager->GetCookieList(
      GURL("https://luxxle.com/"), net::CookieOptions::MakeAllInclusive(), {},
      base::BindOnce(&OnLuxxleCookieList, name, std::move(callback)));
}

bool IsAllowedLuxxleImageUrl(const GURL& url) {
  return url.is_valid() && url.SchemeIs(url::kHttpsScheme) &&
         (url.DomainIs("luxxle.com") || url.DomainIs("luxxle.net") ||
          url.DomainIs("wikimedia.org") || url.DomainIs("wikipedia.org"));
}

void OnLuxxleImageResponse(
    std::unique_ptr<network::SimpleURLLoader> loader,
    content::WebUIDataSource::GotDataCallback callback,
    std::optional<std::string> response_body) {
  int response_code = -1;
  if (loader->ResponseInfo() && loader->ResponseInfo()->headers) {
    response_code = loader->ResponseInfo()->headers->response_code();
  }

  if (loader->NetError() != net::OK || response_code < 200 ||
      response_code >= 300 || !response_body) {
    SendStringResponse(std::move(callback), std::string());
    return;
  }

  SendStringResponse(std::move(callback), std::move(*response_body));
}

void HandleLuxxleImageRequest(
    Profile* profile,
    const std::string& path,
    content::WebUIDataSource::GotDataCallback callback) {
  size_t encoded_url_end = path.rfind('/');
  if (encoded_url_end == std::string::npos ||
      encoded_url_end <= sizeof(kLuxxleImagePath) - 1) {
    SendStringResponse(std::move(callback), std::string());
    return;
  }

  const std::string encoded_url =
      path.substr(sizeof(kLuxxleImagePath) - 1,
                  encoded_url_end - (sizeof(kLuxxleImagePath) - 1));
  const GURL url(base::UnescapeBinaryURLComponent(encoded_url));
  if (!IsAllowedLuxxleImageUrl(url)) {
    SendStringResponse(std::move(callback), std::string());
    return;
  }

  auto request = std::make_unique<network::ResourceRequest>();
  request->url = url;
  request->credentials_mode = network::mojom::CredentialsMode::kOmit;
  request->headers.SetHeader(net::HttpRequestHeaders::kUserAgent,
                             embedder_support::GetUserAgent());
  request->headers.SetHeader(net::HttpRequestHeaders::kAccept,
                             "image/avif,image/webp,image/apng,image/svg+xml,"
                             "image/*,*/*;q=0.8");

  auto loader = network::SimpleURLLoader::Create(
      std::move(request), kLuxxleImageAnnotation);
  auto* loader_ptr = loader.get();
  loader_ptr->DownloadToString(
      profile->GetURLLoaderFactory().get(),
      base::BindOnce(&OnLuxxleImageResponse, std::move(loader),
                     std::move(callback)),
                     kMaxImageResponseSize);
}

void HandleLuxxleRequest(Profile* profile,
                         content::BrowserContext* browser_context,
                         const std::string& path,
                         content::WebUIDataSource::GotDataCallback callback) {
  if (base::StartsWith(path, kLuxxleAutocompletePath,
                       base::CompareCase::SENSITIVE)) {
    HandleLuxxleAutocompleteRequest(profile, path, std::move(callback));
    return;
  }

  if (base::StartsWith(path, kLuxxleCookiePath,
                       base::CompareCase::SENSITIVE)) {
    HandleLuxxleCookieRequest(profile, path, std::move(callback));
    return;
  }

  if (base::StartsWith(path, kLuxxleImagePath,
                       base::CompareCase::SENSITIVE)) {
    HandleLuxxleImageRequest(profile, path, std::move(callback));
    return;
  }

  SendStringResponse(std::move(callback), "{}");
}

class LuxxleSitesHandler : public content::WebUIMessageHandler {
 public:
  explicit LuxxleSitesHandler(Profile* profile) : profile_(profile) {}
  void RegisterMessages() override {
    web_ui()->RegisterMessageCallback("luxxleSites", base::BindRepeating(
        &LuxxleSitesHandler::Handle, base::Unretained(this)));
  }
  void OnJavascriptDisallowed() override { weak_.InvalidateWeakPtrs(); }

 private:
  static bool Valid(const GURL& url) {
    return url.is_valid() && url.SchemeIsHTTPOrHTTPS() &&
           !url.has_username() && !url.has_password();
  }
  static base::DictValue Tile(const GURL& url, const std::u16string& title) {
    base::DictValue tile;
    tile.Set("url", url.spec());
    tile.Set("title", base::UTF16ToUTF8(title));
    return tile;
  }
  void Import(const base::DictValue& input) {
    auto* prefs = profile_->GetPrefs();
    if (prefs->GetBoolean("luxxle.new_tab.sites_migrated")) return;
    ntp_tiles::CustomLinksStore store(prefs);
    auto links = store.RetrieveLinks();
    const auto* old = input.FindList("links");
    if (old) {
      for (const auto& entry : *old) {
        if (!entry.is_dict()) continue;
        const auto* raw = entry.GetDict().FindString("url");
        const auto* title = entry.GetDict().FindString("title");
        if (!raw) continue;
        GURL url(*raw);
        if (!Valid(url) || std::ranges::any_of(links, [&](const auto& item) {
              return item.url == url;
            })) continue;
        links.push_back({url, base::UTF8ToUTF16(title ? *title : url.spec()), false});
      }
      if (!links.empty()) {
        store.StoreLinks(links);
        prefs->SetBoolean(ntp_tiles::prefs::kCustomLinksInitialized, true);
      }
    }
    if (auto visible = input.FindBool("visible")) {
      prefs->SetBoolean(ntp_prefs::kNtpShortcutsVisible, *visible);
    }
    if (!links.empty() || input.FindBool("favorites").value_or(false)) {
      prefs->SetBoolean(ntp_prefs::kNtpCustomLinksVisible, true);
    }
    prefs->SetBoolean("luxxle.new_tab.sites_migrated", true);
  }
  void Handle(const base::ListValue& args) {
    if (args.size() != 3 || !args[0].is_string() || !args[1].is_string() ||
        !args[2].is_dict()) return;
    AllowJavascript();
    if (!profile_->IsRegularProfile()) {
      ResolveJavascriptCallback(args[0], base::Value(false));
      return;
    }
    auto* prefs = profile_->GetPrefs();
    const auto& action = args[1].GetString();
    const auto& data = args[2].GetDict();
    if (action == "init") Import(data);
    if (action == "settings") {
      if (auto value = data.FindBool("visible"))
        prefs->SetBoolean(ntp_prefs::kNtpShortcutsVisible, *value);
      if (auto value = data.FindBool("favorites"))
        prefs->SetBoolean(ntp_prefs::kNtpCustomLinksVisible, *value);
    }
    const bool visible = prefs->GetBoolean(ntp_prefs::kNtpShortcutsVisible);
    bool favorites = prefs->GetBoolean(ntp_prefs::kNtpCustomLinksVisible);
    auto manager = ChromeCustomLinksManagerFactory::NewForProfile(profile_);
    bool ok = true;
    if (action == "dismiss") {
      const auto* raw = data.FindString("url");
      const GURL url(raw ? *raw : "");
      auto top_sites = TopSitesFactory::GetForProfile(profile_);
      ok = !favorites && Valid(url) && top_sites;
      if (ok) {
        top_sites->AddBlockedUrl(url);
      }
    } else if (action == "add" || action == "remove" || action == "move" || action == "edit") {
      const auto* raw = data.FindString("url");
      const auto* title = data.FindString("title");
      GURL url(raw ? *raw : "");
      ok = Valid(url);
      if (ok && action == "add") {
        if (!manager->IsInitialized()) manager->Initialize({});
        ok = title && !title->empty() && manager->AddLink(url, base::UTF8ToUTF16(*title));
        if (ok) {
          favorites = true;
          prefs->SetBoolean(ntp_prefs::kNtpCustomLinksVisible, true);
        }
      } else if (ok && action == "remove") {
        ok = favorites && manager->DeleteLink(url);
      } else if (ok && action == "edit") {
        const auto* replacement = data.FindString("newUrl");
        GURL new_url(replacement ? *replacement : "");
        ok = favorites && title && !title->empty() && Valid(new_url) &&
             manager->UpdateLink(url, new_url == url ? GURL() : new_url,
                                 base::UTF8ToUTF16(*title));
      } else if (ok && action == "move") {
        int pos = data.FindInt("position").value_or(-1);
        ok = favorites && pos >= 0 && static_cast<size_t>(pos) < manager->GetLinks().size() &&
             manager->ReorderLink(url, pos);
      }
    }
    base::DictValue state;
    state.Set("ok", ok);
    state.Set("visible", visible);
    state.Set("favorites", favorites);
    state.Set("canAdd", manager->GetLinks().size() < manager->GetMaxLinks());
    base::ListValue tiles;
    if (visible && favorites) {
      for (const auto& item : manager->GetLinks())
        if (Valid(item.url)) tiles.Append(Tile(item.url, item.title));
    } else if (visible) {
      auto history = TopSitesFactory::GetForProfile(profile_);
      if (history) {
        auto defaults = history->GetPrepopulatedPages();
        history->GetMostVisitedURLs(base::BindOnce(&LuxxleSitesHandler::OnHistory,
            weak_.GetWeakPtr(), args[0].GetString(), std::move(state), std::move(defaults)));
        return;
      }
    }
    state.Set("sites", std::move(tiles));
    ResolveJavascriptCallback(args[0], state);
  }
  void OnHistory(std::string id, base::DictValue state,
                 history::PrepopulatedPageList defaults, const history::MostVisitedURLList& urls) {
    base::ListValue tiles;
    for (const auto& item : urls) {
      if (!Valid(item.url) || std::ranges::any_of(defaults, [&](const auto& entry) {
            return entry.most_visited.url == item.url;
          })) continue;
      tiles.Append(Tile(item.url, item.title));
      if (tiles.size() == 8) break;
    }
    state.Set("sites", std::move(tiles));
    ResolveJavascriptCallback(base::Value(id), state);
  }
  raw_ptr<Profile> profile_;
  base::WeakPtrFactory<LuxxleSitesHandler> weak_{this};
};

class LuxxleNewTabMessageHandler : public content::WebUIMessageHandler,
                                   public ProfileAttributesStorageObserver {
 public:
  LuxxleNewTabMessageHandler(Profile* profile,
                             content::BrowserContext* browser_context)
      : profile_(profile), browser_context_(browser_context) {}
  LuxxleNewTabMessageHandler(const LuxxleNewTabMessageHandler&) = delete;
  LuxxleNewTabMessageHandler& operator=(const LuxxleNewTabMessageHandler&) =
      delete;
  ~LuxxleNewTabMessageHandler() override = default;

  void RegisterMessages() override {
    web_ui()->RegisterMessageCallback(
        "getLuxxleHomeAccount",
        base::BindRepeating(&LuxxleNewTabMessageHandler::HandleGetHomeAccount,
                            base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "getLuxxleTorStatus",
        base::BindRepeating(&LuxxleNewTabMessageHandler::HandleGetTorStatus,
                            base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "dismissLuxxleTorDisclaimer",
        base::BindRepeating(
            &LuxxleNewTabMessageHandler::HandleDismissTorDisclaimer,
            base::Unretained(this)));
  }

 private:
  void OnJavascriptDisallowed() override {
    avatar_observation_.Reset();
    weak_.InvalidateWeakPtrs();
  }

  void OnProfileAvatarChanged(const base::FilePath& path) override {
    if (IsJavascriptAllowed() && path == profile_->GetPath()) {
      CallJavascriptFunction("refreshHomeAccount");
    }
  }

  void OnProfileHighResAvatarLoaded(const base::FilePath& path) override {
    OnProfileAvatarChanged(path);
  }

  void HandleGetHomeAccount(const base::ListValue& args) {
    if (args.size() != 1 || !args[0].is_string()) {
      return;
    }
    AllowJavascript();
    if (!profile_->IsRegularProfile() || profile_->IsOffTheRecord()) {
      ResolveJavascriptCallback(args[0], base::DictValue());
      return;
    }
    if (!avatar_observation_.IsObserving()) {
      avatar_observation_.Observe(
          &g_browser_process->profile_manager()->GetProfileAttributesStorage());
    }
    profile_->GetDefaultStoragePartition()->GetCookieManagerForBrowserProcess()
        ->GetCookieList(GURL("https://luxxle.com/"),
                        net::CookieOptions::MakeAllInclusive(), {},
                        base::BindOnce(&LuxxleNewTabMessageHandler::OnHomeAccount,
                                       weak_.GetWeakPtr(), args[0].GetString()));
  }

  void OnHomeAccount(const std::string& callback_id,
                     const net::CookieAccessResultList& cookies,
                     const net::CookieAccessResultList&) {
    base::DictValue account;
    // A website-only session gets a generic shortcut. Only the website can
    // validate that session. Its credentials never enter the new tab renderer.
    const bool has_web_session = std::any_of(cookies.begin(), cookies.end(), [](const auto& item) {
      return item.access_result.status.IsInclude() &&
             (item.cookie.Name() == "luxxle_user" || item.cookie.Name() == "__session");
    });
    account.Set("websiteAccount", has_web_session);
    auto* service = luxxle_account::LuxxleAccountServiceFactory::GetForProfile(profile_);
    if (service && service->IsSignedIn()) {
      account.Set("signedIn", true);
      account.Set("name", service->GetDisplayName());
      account.Set("email", service->GetEmail());
      auto* entry = g_browser_process->profile_manager()->GetProfileAttributesStorage()
                        .GetProfileAttributesWithPath(profile_->GetPath());
      if (const gfx::Image* photo = entry ? entry->GetGAIAPicture() : nullptr;
          photo && !photo->IsEmpty()) {
        auto avatar = profiles::GetSizedAvatarIcon(*photo, 72, 72, profiles::SHAPE_CIRCLE);
        account.Set("photo", webui::GetBitmapDataUrl(avatar.AsBitmap()));
      }
    }
    ResolveJavascriptCallback(base::Value(callback_id), account);
  }

  base::DictValue BuildTorStatus() {
    base::DictValue response;
    const bool is_tor = browser_context_ && browser_context_->IsTor();
    response.Set("isTor", is_tor);
    response.Set("isDisabled", true);
    response.Set("isConnected", false);
    response.Set("status", is_tor ? "starting" : "regular");
    response.Set("torPid", -1);
    response.Set("disclaimerDismissed", true);

#if BUILDFLAG(ENABLE_TOR)
    if (!profile_ || !browser_context_) {
      return response;
    }

    bool is_disabled = true;
    bool is_connected = false;
    int64_t tor_pid = -1;

    if (is_tor) {
      is_disabled = TorProfileServiceFactory::IsTorDisabled(browser_context_);
      if (!is_disabled) {
        if (auto* service =
                TorProfileServiceFactory::GetForContext(browser_context_)) {
          is_connected = service->IsTorConnected();
        }
        if (auto* factory = TorLauncherFactory::GetInstance()) {
          is_connected = factory->IsTorConnected();
          tor_pid = factory->GetTorPid();
        }
      }
    }

    bool disclaimer_dismissed = true;
    if (is_tor) {
      disclaimer_dismissed =
          profile_->GetOriginalProfile()->GetPrefs()->GetBoolean(
              brave_private_new_tab::prefs::kBraveTorWindowDisclaimerDismissed);
    }

    response.Set("isDisabled", is_disabled);
    response.Set("isConnected", is_connected);
    response.Set("status", is_disabled ? "disabled"
                                       : is_connected ? "connected"
                                                      : tor_pid >= 0
                                                            ? "circuit"
                                                            : "starting");
    response.Set("torPid", static_cast<double>(tor_pid));
    response.Set("disclaimerDismissed", disclaimer_dismissed);
#endif

    return response;
  }

  void HandleGetTorStatus(const base::ListValue& args) {
    if (args.empty() || !args[0].is_string()) {
      return;
    }
    AllowJavascript();
    ResolveJavascriptCallback(args[0], BuildTorStatus());
  }

  void HandleDismissTorDisclaimer(const base::ListValue& args) {
    if (args.empty() || !args[0].is_string()) {
      return;
    }
    AllowJavascript();
#if BUILDFLAG(ENABLE_TOR)
    if (profile_ && browser_context_ && browser_context_->IsTor()) {
      profile_->GetOriginalProfile()->GetPrefs()->SetBoolean(
          brave_private_new_tab::prefs::kBraveTorWindowDisclaimerDismissed,
          true);
    }
#endif
    ResolveJavascriptCallback(args[0], base::Value(true));
  }

  raw_ptr<Profile> profile_;
  raw_ptr<content::BrowserContext> browser_context_;
  base::ScopedObservation<ProfileAttributesStorage, ProfileAttributesStorageObserver>
      avatar_observation_{this};
  base::WeakPtrFactory<LuxxleNewTabMessageHandler> weak_{this};
};

}  // namespace

LuxxleNewTabUI::LuxxleNewTabUI(content::WebUI* web_ui)
    : ui::MojoWebUIController(web_ui, /*enable_chrome_send=*/true) {
  content::BrowserContext* browser_context =
      web_ui->GetWebContents()->GetBrowserContext();
  auto* profile = Profile::FromBrowserContext(browser_context);
  const bool is_tor = browser_context->IsTor();
  content::WebUIDataSource* source = content::WebUIDataSource::CreateAndAdd(
      profile, chrome::kChromeUINewTabHost);

  webui::SetupWebUIDataSource(source, kLuxxleNewTabGenerated,
                              IDR_LUXXLE_NEW_TAB_HTML);
  source->SetRequestFilter(
      base::BindRepeating(&ShouldHandleLuxxleRequest),
      base::BindRepeating(&HandleLuxxleRequest, profile, browser_context));
  web_ui->AddMessageHandler(
      std::make_unique<LuxxleNewTabMessageHandler>(profile, browser_context));

  source->AddBoolean("isWindowTor", is_tor);
  web_ui->AddMessageHandler(std::make_unique<LuxxleSitesHandler>(profile));
  if (profile->IsRegularProfile()) {
    content::URLDataSource::Add(profile, std::make_unique<FaviconSource>(
        profile, chrome::FaviconUrlFormat::kFavicon2));
  }
#if BUILDFLAG(ENABLE_TOR)
  source->AddBoolean("isTorDisabled",
                     is_tor &&
                         TorProfileServiceFactory::IsTorDisabled(
                             browser_context));
  source->AddBoolean(
      "torDisclaimerDismissed",
      !is_tor || profile->GetOriginalProfile()->GetPrefs()->GetBoolean(
                     brave_private_new_tab::prefs::
                         kBraveTorWindowDisclaimerDismissed));
#else
  source->AddBoolean("isTorDisabled", true);
  source->AddBoolean("torDisclaimerDismissed", true);
#endif

  // Default search suggestions to on for the Luxxle NTP. Without this, the
  // AutocompleteController's SearchProvider only emits the verbatim match.
  // Only set if the user hasn't explicitly chosen a value, so we don't clobber
  // a deliberate opt-out.
  PrefService* prefs = profile->GetPrefs();
  if (!prefs->GetUserPrefValue(prefs::kSearchSuggestEnabled)) {
    prefs->SetBoolean(prefs::kSearchSuggestEnabled, true);
  }

  // Image sources for backgrounds and autocomplete result thumbnails.
  source->OverrideContentSecurityPolicy(
      network::mojom::CSPDirectiveName::ConnectSrc,
      "connect-src 'self';");
  source->OverrideContentSecurityPolicy(
      network::mojom::CSPDirectiveName::ImgSrc,
      "img-src 'self' data: chrome://resources luxxle://resources "
      "chrome://theme luxxle://theme chrome://image luxxle://image "
      "chrome://favicon luxxle://favicon chrome://favicon2 luxxle://favicon2 "
      "https://luxxle.com https://*.luxxle.com https://upload.wikimedia.org;");
}

LuxxleNewTabUI::~LuxxleNewTabUI() = default;

void LuxxleNewTabUI::BindInterface(
    mojo::PendingReceiver<searchbox::mojom::PageHandlerFactory> receiver) {
  searchbox_factory_receiver_.reset();
  searchbox_factory_receiver_.Bind(std::move(receiver));
}

void LuxxleNewTabUI::CreatePageHandler(
    mojo::PendingRemote<searchbox::mojom::Page> page,
    mojo::PendingReceiver<searchbox::mojom::PageHandler> receiver) {
  realbox_handler_ = std::make_unique<LuxxleRealboxHandler>(
      std::move(receiver), std::move(page), Profile::FromWebUI(web_ui()),
      web_ui()->GetWebContents(),
      base::BindRepeating(&LuxxleNewTabUI::GetContextualSessionHandle,
                          base::Unretained(this)));
}

contextual_search::ContextualSearchSessionHandle*
LuxxleNewTabUI::GetContextualSessionHandle() {
  return nullptr;
}

WEB_UI_CONTROLLER_TYPE_IMPL(LuxxleNewTabUI)
