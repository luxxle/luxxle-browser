/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/views/side_panel/lux_chat/lux_chat_side_panel_view.h"

#include <utility>

#include "base/check.h"
#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/strings/strcat.h"
#include "base/strings/utf_string_conversions.h"
#include "base/uuid.h"
#include "brave/browser/ui/lux_chat/lux_chat_keyed_service.h"
#include "brave/browser/ui/lux_chat/lux_chat_keyed_service_factory.h"
#include "brave/browser/ui/lux_chat/lux_chat_navigation_throttle.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/themes/theme_service.h"
#include "chrome/browser/themes/theme_service_factory.h"
#include "chrome/browser/ui/browser.h"
#include "chrome/browser/ui/navigator/browser_navigator.h"
#include "chrome/browser/ui/navigator/browser_navigator_params.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/side_panel/side_panel_entry.h"
#include "chrome/browser/ui/side_panel/side_panel_entry_id.h"
#include "chrome/browser/ui/side_panel/side_panel_ui.h"
#include "chrome/common/chrome_isolated_world_ids.h"
#include "content/public/browser/navigation_handle.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/page_navigator.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/render_widget_host_view.h"
#include "content/public/browser/web_contents.h"
#include "third_party/skia/include/core/SkColor.h"
#include "third_party/blink/public/mojom/window_features/window_features.mojom.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/page_transition_types.h"
#include "ui/views/background.h"
#include "ui/views/controls/webview/web_contents_set_background_color.h"
#include "ui/views/focus/focus_manager.h"
#include "ui/views/widget/widget.h"
#include "url/gurl.h"

namespace {

constexpr SkColor kLuxChatDarkPanelBackground = SkColorSetRGB(0x21, 0x21, 0x21);
constexpr SkColor kLuxChatLightPanelBackground = SK_ColorWHITE;

SkColor GetLuxChatPanelBackgroundColor(Profile* profile) {
  auto* theme_service = ThemeServiceFactory::GetForProfile(profile);
  return theme_service && theme_service->BrowserUsesDarkColors()
             ? kLuxChatDarkPanelBackground
             : kLuxChatLightPanelBackground;
}

void ApplyPanelBackgroundToRenderFrame(content::RenderFrameHost* frame,
                                       SkColor color) {
  if (!frame || frame->GetParentOrOuterDocument() || !frame->GetView()) {
    return;
  }

  frame->GetView()->SetBackgroundColor(color);
}

std::u16string BuildLuxChatContextScript(const std::string& payload_json,
                                         const std::string& chat_id) {
  return base::UTF8ToUTF16(base::StrCat({
      R"JS((function(){
const payload=)JS",
      payload_json,
      R"JS(;
const chatId=')JS",
      chat_id,
      R"JS(';
const marker='[Current Browser Tab]';
const tab=(payload&&payload.tab)||{};
const delivery={};
if(window.__luxxleBrowserContextDelivery){
  clearInterval(window.__luxxleBrowserContextDelivery.timer);
}
window.__luxxleBrowserContextDelivery=delivery;
const isCurrent=()=>window.__luxxleBrowserContextDelivery===delivery;
function buildContextText(){
  let content=typeof tab.content==='string'?tab.content.trim():'';
  if(content.length>24000) content=content.slice(0,24000)+'\n...[truncated]';
  let text=marker+'\nTitle: '+((tab.title&&String(tab.title).trim())||'Current tab');
  if(tab.url) text+='\nURL: '+tab.url;
  text+='\nContent:\n'+(content||'(No readable text was available from this tab.)');
  return text;
}
function openChatDb(){
  return new Promise(function(resolve,reject){
    const request=indexedDB.open('chatDB',3);
    request.onupgradeneeded=function(event){
      const db=event.target.result;
      if(!db.objectStoreNames.contains('searchResults')){
        const store=db.createObjectStore('searchResults',{keyPath:'id'});
        store.createIndex('chatId','chatId',{unique:false});
        store.createIndex('timestamp','timestamp',{unique:false});
      }
      if(!db.objectStoreNames.contains('researchSteps')){
        const store=db.createObjectStore('researchSteps',{keyPath:'id'});
        store.createIndex('chatId','chatId',{unique:false});
        store.createIndex('timestamp','timestamp',{unique:false});
      }
      if(!db.objectStoreNames.contains('chatReasoning')){
        const store=db.createObjectStore('chatReasoning',{keyPath:'id'});
        store.createIndex('chatId','chatId',{unique:false});
        store.createIndex('timestamp','timestamp',{unique:false});
      }
      if(!db.objectStoreNames.contains('chats')){
        const store=db.createObjectStore('chats',{keyPath:'chatId'});
        store.createIndex('timestamp','timestamp',{unique:false});
      }
      if(!db.objectStoreNames.contains('chatTitles')){
        const store=db.createObjectStore('chatTitles',{keyPath:'chatId'});
        store.createIndex('timestamp','timestamp',{unique:false});
      }
      if(!db.objectStoreNames.contains('chatMemories')){
        db.createObjectStore('chatMemories',{keyPath:'id'});
      }
      if(!db.objectStoreNames.contains('chatModifiedDates')){
        const store=db.createObjectStore('chatModifiedDates',{keyPath:'chatId'});
        store.createIndex('modifiedDate','modifiedDate',{unique:false});
      }
    };
    request.onsuccess=function(){resolve(request.result);};
    request.onerror=function(){reject(request.error);};
    request.onblocked=function(){reject(new Error('chatDB blocked'));};
  });
}
function requestAsPromise(request){
  return new Promise(function(resolve,reject){
    request.onsuccess=function(){resolve(request.result);};
    request.onerror=function(){reject(request.error);};
  });
}
async function seedIndexedDb(){
  if(!chatId||typeof indexedDB==='undefined') return;
  const key=JSON.stringify([chatId,tab.url||'',tab.title||'',tab.content||'']);
  if(!isCurrent()||delivery.seeding||window.__luxxleBrowserContextSeededKey===key) return;
  delivery.seeding=true;
  const db=await openChatDb();
  try{
    if(!isCurrent()) return;
    const tx=db.transaction(['chats','chatTitles','chatModifiedDates'],'readwrite');
    const chats=tx.objectStore('chats');
    const existing=await requestAsPromise(chats.get(chatId));
    if(!isCurrent()){tx.abort();return;}
    let history=existing&&Array.isArray(existing.history)?existing.history.slice():[];
    if(!history.some(function(message){return message&&message.role==='system';})){
      history.unshift({role:'system',content:'sysInitialization'});
    }
    history=history.filter(function(message){
      return !(message&&message.role==='memories'&&message.luxxleBrowserContext);
    });
    const systemIndex=history.findIndex(function(message){return message&&message.role==='system';});
    history.splice(systemIndex===-1?0:systemIndex+1,0,{
      role:'memories',
      content:buildContextText(),
      luxxleBrowserContext:true,
      timestamp:Date.now()
    });
    const now=new Date();
    chats.put({chatId:chatId,history:history,timestamp:now});
    if(!existing) tx.objectStore('chatTitles').put({
      chatId:chatId,
      title:(tab.title&&String(tab.title).trim())||'Current tab',
      isPermanent:false,
      timestamp:now
    });
    tx.objectStore('chatModifiedDates').put({
      chatId:chatId,
      modifiedDate:now.toISOString(),
      timestamp:now
    });
    await new Promise(function(resolve,reject){
      tx.oncomplete=resolve;
      tx.onerror=function(){reject(tx.error);};
      tx.onabort=function(){reject(tx.error);};
    });
    if(isCurrent()) window.__luxxleBrowserContextSeededKey=key;
    console.info('[Luxxle Browser] seeded tab context for LuxChat',tab.url||'');
  } finally {
    db.close();
    delivery.seeding=false;
  }
}
let attempts=0;
const send=function(){
  if(!isCurrent()) return;
  if(attempts===0){
    console.info('[Luxxle Browser] sending tab context to LuxChat',tab&&tab.url);
  }
  window.postMessage({type:'luxxle-browser-context',version:1,payload:payload},window.location.origin);
  seedIndexedDb().catch(function(error){
    if(attempts===0) console.warn('[Luxxle Browser] failed to seed LuxChat context',error);
  });
};
send();
delivery.timer=setInterval(function(){
  attempts++;
  send();
  if(attempts>=160) clearInterval(delivery.timer);
},250);
})();)JS",
  }));
}

}  // namespace

// WebView observes the chat itself; this observer follows its source tab.
class LuxChatSidePanelView::SourceObserver : public content::WebContentsObserver {
 public:
  SourceObserver(content::WebContents* contents, LuxChatSidePanelView* owner)
      : content::WebContentsObserver(contents), owner_(owner) {}
  void DidFinishNavigation(content::NavigationHandle* handle) override {
    if (handle->IsInPrimaryMainFrame() && handle->HasCommitted()) {
      owner_->SourceNavigationChanged();
    }
  }
  void DocumentOnLoadCompletedInPrimaryMainFrame() override {
    owner_->ExtractCurrentTabContext();
  }
  void DidStopLoading() override { owner_->ExtractCurrentTabContext(); }
  void WebContentsDestroyed() override { owner_->SourceDestroyed(); }
 private:
  raw_ptr<LuxChatSidePanelView> owner_;
};

// static
std::unique_ptr<views::View> LuxChatSidePanelView::CreateView(
    Profile* profile,
    content::WebContents* source_web_contents,
    SidePanelEntryScope& scope) {
  CHECK(profile);
  return std::make_unique<LuxChatSidePanelView>(profile, source_web_contents);
}

LuxChatSidePanelView::LuxChatSidePanelView(
    Profile* profile,
    content::WebContents* source_web_contents)
    : views::WebView(profile),
      profile_(profile),
      lux_chat_service_(
          lux_chat::LuxChatKeyedServiceFactory::GetForProfile(profile)),
      source_web_contents_(source_web_contents->GetWeakPtr()),
      source_observer_(std::make_unique<SourceObserver>(source_web_contents, this)),
      chat_id_(base::Uuid::GenerateRandomV4().AsLowercaseString()) {
  SetAcceleratorHandling(views::WebContentsAcceleratorHandling::kEnabled);
  ApplyPanelBackground();
  lux_chat::LuxChatNavigationThrottle::Attach(
      GetWebContents(), base::BindRepeating(&LuxChatSidePanelView::OpenExternalLink,
                                           weak_factory_.GetWeakPtr()));
  LoadInitialURL(lux_chat::LuxChatKeyedService::GetSidePanelUrl(chat_id_),
                 HttpsUpgradePolicy::kNoUpgrade);
  ApplyPanelBackground();
  ExtractCurrentTabContext();
}

LuxChatSidePanelView::~LuxChatSidePanelView() {
  if (lux_chat_service_) {
    lux_chat_service_->ClearSharedTab(source_web_contents_.get());
    lux_chat_service_->SetContextAccessIndicator(false);
  }
}

void LuxChatSidePanelView::OnThemeChanged() {
  WebView::OnThemeChanged();
  ApplyPanelBackground();
}

void LuxChatSidePanelView::ViewHierarchyChanged(
    const views::ViewHierarchyChangedDetails& details) {
  WebView::ViewHierarchyChanged(details);
  ApplyPanelBackground();
  if (!details.is_add || details.child != this || !web_contents()) {
    return;
  }

  web_contents()->WasShown();
  if (!should_focus_ || !GetWidget() || !IsFocusable()) {
    return;
  }

  GetWidget()->GetFocusManager()->ClearFocus();
  RequestFocus();
  should_focus_ = false;
}

void LuxChatSidePanelView::VisibilityChanged(views::View* starting_from,
                                             bool is_visible) {
  WebView::VisibilityChanged(starting_from, is_visible);
  if (is_visible && IsDrawn()) {
    ExtractCurrentTabContext();
  } else if (starting_from == this && !is_visible && lux_chat_service_) {
    lux_chat_service_->SetContextAccessIndicator(false);
  }
}

void LuxChatSidePanelView::RenderFrameCreated(
    content::RenderFrameHost* render_frame_host) {
  WebView::RenderFrameCreated(render_frame_host);
  ApplyPanelBackgroundToRenderFrame(
      render_frame_host, GetLuxChatPanelBackgroundColor(profile_));
}

void LuxChatSidePanelView::DidFinishNavigation(
    content::NavigationHandle* navigation_handle) {
  if (!navigation_handle->IsInPrimaryMainFrame() ||
      !navigation_handle->HasCommitted() || navigation_handle->IsSameDocument()) {
    return;
  }

  ExtractCurrentTabContext();
}

void LuxChatSidePanelView::DOMContentLoaded(
    content::RenderFrameHost* render_frame_host) {
  if (render_frame_host != web_contents()->GetPrimaryMainFrame()) {
    return;
  }

  MaybePostContextToLuxChat();
}

void LuxChatSidePanelView::DocumentOnLoadCompletedInPrimaryMainFrame() {
  MaybePostContextToLuxChat();
}

content::WebContents* LuxChatSidePanelView::AddNewContents(
    content::WebContents* source,
    std::unique_ptr<content::WebContents> new_contents,
    const GURL& target_url,
    WindowOpenDisposition disposition,
    const blink::mojom::WindowFeatures& window_features,
    bool user_gesture,
    bool* was_blocked) {
  content::OpenURLParams params(target_url, content::Referrer(), disposition,
                                ui::PAGE_TRANSITION_LINK, false);
  params.user_gesture = user_gesture;
  auto* result = NavigateLink(params, {});
  if (was_blocked) {
    *was_blocked = !result;
  }
  return result;
}

content::WebContents* LuxChatSidePanelView::OpenURLFromTab(
    content::WebContents* source,
    const content::OpenURLParams& params,
    base::OnceCallback<void(content::NavigationHandle&)> callback) {
  if (source == web_contents() &&
      params.disposition == WindowOpenDisposition::kCurrentTab &&
      lux_chat::LuxChatKeyedService::IsLuxChatUrl(params.url)) {
    auto handle = source->GetController().LoadURLWithParams(
        content::NavigationController::LoadURLParams(params));
    if (handle && callback) {
      std::move(callback).Run(*handle);
    }
    return source;
  }
  return NavigateLink(params, std::move(callback));
}

void LuxChatSidePanelView::OpenExternalLink(
    const GURL& url, const content::Referrer& referrer) {
  NavigateLink(content::OpenURLParams(url, referrer,
                                     WindowOpenDisposition::kNewBackgroundTab,
                                     ui::PAGE_TRANSITION_LINK, false), {});
}

content::WebContents* LuxChatSidePanelView::NavigateLink(
    const content::OpenURLParams& open_params,
    base::OnceCallback<void(content::NavigationHandle&)> callback) {
  if (!open_params.url.SchemeIsHTTPOrHTTPS() || open_params.post_data) {
    return nullptr;
  }
  auto* browser_view = BrowserView::GetBrowserViewForNativeWindow(
      GetWidget() ? GetWidget()->GetNativeWindow() : gfx::NativeWindow());
  if (!browser_view) {
    return nullptr;
  }

  auto* browser = browser_view->browser();
  auto* side_panel_ui = SidePanelUI::From(browser);
  if (!side_panel_ui ||
      side_panel_ui->GetCurrentEntryId() != SidePanelEntryId::kChatUI) {
    return nullptr;
  }

  NavigateParams params(browser, open_params.url, ui::PAGE_TRANSITION_LINK);
  params.FillNavigateParamsFromOpenURLParams(open_params);
  params.source_contents = source_web_contents_.get();
  if (params.disposition == WindowOpenDisposition::kCurrentTab) {
    params.disposition = WindowOpenDisposition::kNewBackgroundTab;
  }
  params.window_action = NavigateParams::WindowAction::kNoAction;
  auto handle = Navigate(&params);
  if (handle && callback) {
    std::move(callback).Run(*handle);
  }

  return params.navigated_or_inserted_contents;
}

void LuxChatSidePanelView::ApplyPanelBackground() {
  const SkColor background_color = GetLuxChatPanelBackgroundColor(profile_);
  SetBackground(views::CreateSolidBackground(background_color));
  holder()->SetBackgroundColorWhenClipped(background_color);

  if (!web_contents()) {
    return;
  }

  views::WebContentsSetBackgroundColor::CreateForWebContentsWithColor(
      web_contents(), background_color);
  ApplyPanelBackgroundToRenderFrame(web_contents()->GetPrimaryMainFrame(),
                                    background_color);
}

void LuxChatSidePanelView::ExtractCurrentTabContext() {
  if (!source_web_contents_ || !lux_chat_service_ || !IsDrawn()) {
    return;
  }

  const uint64_t generation = ++context_generation_;
  lux_chat_service_->SetSharedTab(source_web_contents_.get());
  lux_chat_service_->SetContextAccessIndicator(
      source_web_contents_->GetLastCommittedURL().SchemeIsHTTPOrHTTPS());
  lux_chat_service_->BuildContextPayloadForTab(
      source_web_contents_.get(), std::u16string(),
      base::BindOnce(&LuxChatSidePanelView::OnContextPayloadBuilt,
                     weak_factory_.GetWeakPtr(), generation));
}

void LuxChatSidePanelView::SourceNavigationChanged() {
  ++context_generation_;
  // Remove the old page immediately, even while the replacement is loading.
  OnContextPayloadBuilt(context_generation_, std::string());
  ExtractCurrentTabContext();
}

void LuxChatSidePanelView::SourceDestroyed() {
  if (lux_chat_service_) {
    lux_chat_service_->ClearSharedTab(source_web_contents_.get());
    lux_chat_service_->SetContextAccessIndicator(false);
  }
  source_web_contents_.reset();
  SourceNavigationChanged();
}

void LuxChatSidePanelView::OnContextPayloadBuilt(uint64_t generation,
                                               std::string payload_json) {
  if (generation != context_generation_) {
    return;
  }
  pending_payload_json_ = payload_json.empty()
      ? R"({"schema":"luxxle.browser_context.v1","scope":"current_tab","prompt":"","tab":{"url":"","title":"No shared page","content":"Previous page context is no longer available."}})"
      : std::move(payload_json);
  MaybePostContextToLuxChat();
}

void LuxChatSidePanelView::MaybePostContextToLuxChat() {
  if (pending_payload_json_.empty() || !web_contents() ||
      !lux_chat::LuxChatKeyedService::IsLuxChatUrl(
          web_contents()->GetLastCommittedURL()) ||
      !web_contents()->GetPrimaryMainFrame()) {
    return;
  }

  std::string payload_json = std::move(pending_payload_json_);
  pending_payload_json_.clear();
  web_contents()->GetPrimaryMainFrame()->ExecuteJavaScriptInIsolatedWorld(
      BuildLuxChatContextScript(payload_json, chat_id_), base::DoNothing(),
      ISOLATED_WORLD_ID_CHROME_INTERNAL);
}

BEGIN_METADATA(LuxChatSidePanelView)
END_METADATA
