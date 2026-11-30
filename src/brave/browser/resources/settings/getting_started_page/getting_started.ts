// Copyright (c) 2020 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import {PolymerElement} from 'chrome://resources/polymer/v3_0/polymer/polymer_bundled.min.js'
import {assert} from 'chrome://resources/js/assert.js'
import {loadTimeData} from 'chrome://resources/js/load_time_data.js'
import {sendWithPromise} from 'chrome://resources/js/cr.js'
import {WebUiListenerMixin} from 'chrome://resources/cr_elements/web_ui_listener_mixin.js'
import 'chrome://resources/cr_elements/cr_icon_button/cr_icon_button.js'
import 'chrome://resources/cr_elements/icons.html.js'

import '../brave_account_row.js'
import {AccountState} from '../brave_account.mojom-webui.js'
import {
  BraveAccountRowBrowserProxy,
  BraveAccountRowBrowserProxyImpl,
} from '../brave_account_row_browser_proxy.js'
import {BraveAccountSettingsStrings} from '../brave_components_webui_strings.js'
import '../people_page/people_page.js'
import '../settings_page/settings_section.js'
import '../default_browser_page/default_browser_page.js'
import '../on_startup_page/on_startup_page.js'
import {getTemplate} from './getting_started.html.js'

import {SettingsViewMixin, SettingsViewMixinInterface} from '../settings_page/settings_view_mixin.js'

// <if expr="enable_pin_shortcut">
import '../pin_shortcut_page/pin_shortcut_page.js'
// </if>


const WEB_SIGNIN_PREF = 'luxxle.account.web_signin_preference'

type LuxxleMembership = {state: string, registeredTo: string}

export class BraveSettingsGettingStarted extends WebUiListenerMixin(SettingsViewMixin(PolymerElement)) {
  static get is() {
    return 'brave-settings-getting-started'
  }

  static get template() {
    return getTemplate()
  }

  static get properties() {
    return {
      webSigninChoice_: {type: String, value: 'ask'},
      registeredTo_: {type: String, value: ''},
      membershipStatus_: {type: String, value: ''},
      isMember_: {type: Boolean, value: false},
      accountState_: {
        type: Object,
        value: null,
      },
    }
  }

  declare private webSigninChoice_: string

  private readonly onWebSigninPrefs_ = (prefs: chrome.settingsPrivate.PrefObject[]) => {
    const pref = prefs.find(item => item.key === WEB_SIGNIN_PREF)
    if (pref) this.webSigninChoice_ = pref.value
  }

  private onWebSigninChoiceChanged_(event: Event) {
    const choice = (event.target as HTMLSelectElement).value
    chrome.settingsPrivate.setPref(WEB_SIGNIN_PREF, choice)
  }

  declare private registeredTo_: string
  declare private membershipStatus_: string
  declare private isMember_: boolean

  private updateMembership_(value: LuxxleMembership) {
    this.isMember_ = value.state === 'approved'
    this.registeredTo_ = this.isMember_ ? value.registeredTo : ''
    this.membershipStatus_ = loadTimeData.getString(this.isMember_ ? 'luxxleMembershipApproved' :
      value.state === 'invitation_required' ? 'luxxleMembershipInvitation' : 'luxxleMembershipUnregistered')
  }

  private signInToLuxxle_() { chrome.send('signInToLuxxle') }
  private checkInvitation_() { chrome.send('refreshLuxxleMembership') }
  declare private accountState_: AccountState|null
  private accountBrowserProxy_: BraveAccountRowBrowserProxy|null = null
  private accountStateListenerId_: number|null = null

  override connectedCallback() {
    super.connectedCallback()
    chrome.settingsPrivate.onPrefsChanged.addListener(this.onWebSigninPrefs_)
    chrome.settingsPrivate.getPref(WEB_SIGNIN_PREF).then(pref => this.onWebSigninPrefs_([pref]))
    this.addWebUiListener('luxxle-membership-changed', (value: LuxxleMembership) => this.updateMembership_(value))
    sendWithPromise<LuxxleMembership>('getLuxxleMembership').then(value => this.updateMembership_(value))

    if (!loadTimeData.getBoolean('isBraveAccountEnabled')) {
      return
    }

    this.accountBrowserProxy_ = new BraveAccountRowBrowserProxyImpl()
    this.accountStateListenerId_ =
        this.accountBrowserProxy_.authenticationObserverCallbackRouter
            .onAccountStateChanged.addListener((state: AccountState) => {
              this.accountState_ = state
            })
  }

  override disconnectedCallback() {
    super.disconnectedCallback()
    chrome.settingsPrivate.onPrefsChanged.removeListener(this.onWebSigninPrefs_)

    if (!this.accountBrowserProxy_) {
      return
    }

    assert(this.accountStateListenerId_)
    this.accountBrowserProxy_.authenticationObserverCallbackRouter
        .removeListener(this.accountStateListenerId_)
    this.accountBrowserProxy_.authenticationObserverCallbackRouter.$.close()
  }

  private getBraveAccountDetailsTitle_() {
    return loadTimeData.getString(
        BraveAccountSettingsStrings.SETTINGS_BRAVE_ACCOUNT_DETAILS_SECTION_TITLE)
  }

  override getAssociatedControlFor(childViewId: string): HTMLElement {
    switch (childViewId) {
      case 'manageProfile':
        return this.shadowRoot!.querySelector('settings-people-page')!.shadowRoot.querySelector('#edit-profile')!;
      default:
        throw new Error(`Unknown child view id: ${childViewId}`)
    }
  }
}

customElements.define(BraveSettingsGettingStarted.is, BraveSettingsGettingStarted);
