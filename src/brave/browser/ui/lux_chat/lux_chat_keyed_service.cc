/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/lux_chat/lux_chat_keyed_service.h"

#include <utility>

#include "base/json/json_writer.h"
#include "base/strings/strcat.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/values.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/side_panel/side_panel_entry_id.h"
#include "chrome/browser/ui/side_panel/side_panel_enums.h"
#include "chrome/browser/ui/side_panel/side_panel_ui.h"
#include "chrome/common/chrome_isolated_world_ids.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/web_contents.h"

namespace lux_chat {
namespace {

constexpr char kLuxChatBrowserContextUrl[] =
    "https://luxxle.com/luxchat?source=browser";
constexpr char kLuxChatSidePanelUrl[] =
    "https://luxxle.com/luxchat?source=browser_panel";
constexpr size_t kLuxChatMaxPageContentBytes = 160 * 1024;

std::string TruncateLuxChatPageContent(std::string content) {
  base::TrimWhitespaceASCII(content, base::TRIM_ALL, &content);
  if (content.size() <= kLuxChatMaxPageContentBytes) {
    return content;
  }
  content.resize(kLuxChatMaxPageContentBytes);
  return content;
}

}  // namespace

LuxChatKeyedService::LuxChatKeyedService(Profile* profile)
    : profile_(profile) {}

LuxChatKeyedService::~LuxChatKeyedService() = default;

// static
GURL LuxChatKeyedService::GetBrowserContextUrl() {
  return GURL(kLuxChatBrowserContextUrl);
}

// static
GURL LuxChatKeyedService::GetSidePanelUrl(std::string_view chat_id) {
  return GURL(base::StrCat({kLuxChatSidePanelUrl, "&id=", chat_id}));
}

// static
bool LuxChatKeyedService::IsLuxChatUrl(const GURL& url) {
  return url.SchemeIs("https") && url.host() == "luxxle.com" &&
         url.EffectiveIntPort() == 443 && !url.has_username() &&
         !url.has_password() &&
         (url.path() == "/luxchat" || url.path() == "/luxchat.php" ||
          base::StartsWith(url.path(), "/luxchat/c/"));
}

void LuxChatKeyedService::OpenPanel(
    BrowserWindowInterface* browser_window_interface) {
  if (!browser_window_interface ||
      browser_window_interface->GetProfile()->IsOffTheRecord()) {
    return;
  }

  if (auto* side_panel_ui = SidePanelUI::From(browser_window_interface)) {
    side_panel_ui->Show(SidePanelEntryId::kChatUI,
                        SidePanelOpenTrigger::kToolbarButton);
  }
}

void LuxChatKeyedService::BuildContextPayloadForTab(
    content::WebContents* web_contents,
    std::u16string prompt,
    ContextPayloadCallback callback) {
  if (callback.is_null()) {
    return;
  }

  if (!web_contents || profile_->IsOffTheRecord()) {
    std::move(callback).Run(std::string());
    return;
  }

  const GURL page_url = web_contents->GetLastCommittedURL();
  if (!page_url.SchemeIsHTTPOrHTTPS()) {
    std::move(callback).Run(std::string());
    return;
  }

  content::RenderFrameHost* primary_frame =
      web_contents->GetPrimaryMainFrame();
  if (!primary_frame) {
    std::move(callback).Run(std::string());
    return;
  }

  primary_frame->ExecuteJavaScriptInIsolatedWorld(
      u"(document.body && document.body.innerText) ? "
      u"document.body.innerText : ''",
      base::BindOnce(&LuxChatKeyedService::OnPageContentExtracted,
                     weak_factory_.GetWeakPtr(), std::move(callback), page_url,
                     web_contents->GetTitle(), std::move(prompt)),
      ISOLATED_WORLD_ID_CHROME_INTERNAL);
}

void LuxChatKeyedService::SetSharedTab(content::WebContents* web_contents) {
  content::WebContents* old_shared_tab = shared_tab_.get();
  if (old_shared_tab == web_contents) {
    return;
  }

  if (web_contents) {
    shared_tab_ = web_contents->GetWeakPtr();
  } else {
    shared_tab_.reset();
  }
  shared_tab_callback_list_.Notify(shared_tab_.get());
}

void LuxChatKeyedService::ClearSharedTab(content::WebContents* web_contents) {
  if (!web_contents || shared_tab_.get() == web_contents) {
    SetSharedTab(nullptr);
  }
}

void LuxChatKeyedService::SetContextAccessIndicator(bool show) {
  if (is_context_access_indicator_enabled_ == show) {
    return;
  }
  is_context_access_indicator_enabled_ = show;
  context_access_indicator_callback_list_.Notify(show);
}

bool LuxChatKeyedService::IsContextAccessIndicatorShown(
    const content::WebContents* web_contents) const {
  return is_context_access_indicator_enabled_ && web_contents &&
         shared_tab_.get() == web_contents;
}

base::CallbackListSubscription
LuxChatKeyedService::AddContextAccessIndicatorStatusChangedCallback(
    ContextAccessIndicatorChangedCallback callback) {
  return context_access_indicator_callback_list_.Add(std::move(callback));
}

base::CallbackListSubscription
LuxChatKeyedService::AddSharedTabChangedCallback(
    SharedTabChangedCallback callback) {
  return shared_tab_callback_list_.Add(std::move(callback));
}

void LuxChatKeyedService::OnPageContentExtracted(
    ContextPayloadCallback callback,
    const GURL& page_url,
    const std::u16string& page_title,
    std::u16string prompt,
    base::Value page_content_value) {
  std::string page_content;
  if (page_content_value.is_string()) {
    page_content = page_content_value.GetString();
  }

  base::DictValue tab;
  tab.Set("url", page_url.spec());
  tab.Set("title", base::UTF16ToUTF8(page_title));
  tab.Set("content", TruncateLuxChatPageContent(std::move(page_content)));
  tab.Set("is_video", false);

  base::DictValue payload;
  payload.Set("schema", "luxxle.browser_context.v1");
  payload.Set("scope", "current_tab");
  payload.Set("prompt", base::UTF16ToUTF8(prompt));
  payload.Set("tab", std::move(tab));

  std::string payload_json;
  if (!base::JSONWriter::Write(payload, &payload_json)) {
    std::move(callback).Run(std::string());
    return;
  }

  std::move(callback).Run(std::move(payload_json));
}

}  // namespace lux_chat
