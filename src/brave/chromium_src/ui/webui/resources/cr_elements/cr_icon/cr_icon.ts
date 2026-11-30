// Copyright (c) 2024 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

// <if expr="not is_android and not is_ios">
import { CrIconElement } from './cr_icon-chromium.js'
import { css } from '//resources/lit/v3_0/lit.rollup.js'
import { injectStyle } from '//resources/brave/lit_overriding.js'

import '//resources/brave/leo.bundle.js';

const leoIcons = (window as unknown as {leoIcons: Set<string>}).leoIcons

// Maps Chromium icons to Luxxle's public WebUI icon set.
const iconMap: { [key: string]: string } = {
    'app-management:location': 'location-on',
    'app-management:camera': 'video-camera',
    'app-management:microphone': 'microphone',
    'settings:accessibility': 'accessibility',
    'settings:security': 'lock',
    'settings:search': 'search',
    'settings:palette': 'appearance',
    'settings:password-manager': 'list-checks',
    'settings:language': 'product-translate',
    'settings:build': 'settings',
    'settings:restart-alt': 'backward',
    'settings:location-on': 'location-on',
    'privacy:location-on': 'location-on',
    'privacy:location-off': 'location-off',
    'cr:videocam': 'video-camera',
    'privacy:videocam-off': 'video-camera-off',
    'cr:mic': 'microphone',
    'privacy:mic': 'microphone',
    'privacy:mic-off': 'microphone-off',
    'privacy:sensors': 'motion-sensor',
    'privacy:sensors-off': 'motion-sensor-off',
    'privacy:notifications': 'notification',
    'privacy:notifications-off': 'notification-off',
    'privacy:code': 'code',
    'privacy:code-off': 'code-off',
    'settings:cookie': 'cookie',
    'privacy:cookie': 'cookie',
    'privacy:lock': 'lock',
    'privacy:imagesmode': 'image',
    'privacy:hide-image': 'image-off',
    'cr:open-in-new': 'launch',
    'privacy:open-in-new-off': 'launch-off',
    'settings:ads': '',
    'cr:sync': 'product-sync',
    'privacy:volume-up': 'volume-on',
    'privacy:volume-off': 'volume-off',
    'cr:download': 'download',
    'privacy:protocol-handler': 'protocol-handler',
    'privacy:protocol-handler-off': 'protocol-handler-off',
    'privacy:file-download-off': 'download-off',
    'privacy:piano': 'media-visualizer',
    'privacy:piano-off': 'media-visualizer-off',
    'privacy:usb': 'usb',
    'privacy:usb-off': 'usb-off',
    'privacy:developer-board': 'cpu-chip',
    'privacy:developer-board-off': 'cpu-chip-off',
    'privacy:file-save': 'file-edit',
    'privacy:file-save-off': 'file-corrupted',
    'privacy:videogame-asset': 'sparkles',
    'privacy:videogame-asset-off': 'sparkles-off',
    'privacy:sync-saved-locally': 'key-lock',
    'privacy:web-asset-off': 'key-lock-off',
    'privacy:content-paste': 'copy',
    'privacy:content-paste-off': 'copy-off',
    'privacy:credit-card': 'credit-card',
    'privacy:credit-card-off': 'credit-card-off',
    'settings:bluetooth-searching': 'bluetooth',
    'settings:bluetooth-disabled': 'bluetooth-off',
    'privacy:warning': 'warning-triangle-outline',
    'privacy:federated-identity-api': '',
    'privacy:cardboard': 'virtual-reality',
    'privacy:cardboard-off': 'virtual-reality-off',
    'privacy:select-window': 'windows-open',
    'privacy:select-window-off': 'window-tab-close',
    'privacy:font-download': 'font-size',
    'privacy:font-download-off': 'font-size-off',
    'privacy:zoom-in': 'search-zoom-in',
    'privacy:drive-pdf': 'file',
    'privacy:open-in-browser': 'window',
    'settings20:chrome-product': 'brave-icon-monochrome',
    'settings20:incognito-unfilled': 'user',
    'settings20:incognito': 'user',
    'settings20:lightbulb': 'info-outline',
    'settings20:lightbulb-2': 'info-outline',
    'cr:delete': 'trash',
    'cr:security': 'lock',
    'privacy:page-info': 'settings', // privacy page additional settings
    'cr:fullscreen': 'fullscreen-on', // automatic fullscreen
    'settings:picture-in-picture': 'picture-in-picture', // picture in picture
    'cr:file-download': 'download',
    'cr:history': 'history',
    'cr:info': 'info-outline',
    'cr:location-on': 'location-on',
    'cr:menu': 'hamburger-menu',
    'cr:more-vert': 'more-vertical',
    'cr:person': 'user',
    'cr:print': 'print',
    'cr:add': 'plus-add',
    'cr:expand-more': 'carat-down',
    'cr:chevron-right': 'carat-right',
    'cr:arrow-back': 'arrow-left',
    'cr:clear': 'close',
    'sp:filter-list': 'filter',
    'settings:download': 'download',
    'settings:performance': 'settings',
    'bookmarks:delete': 'trash',
    'bookmarks:move': 'folder-export',
    'bookmarks:bookmarks-bar': 'window',
    'bookmarks:visual-view': 'list-bullet-default',
    'bookmarks:compact-view': 'content-compact',
    'tab-search:auto-tab-groups': 'sparkles',
    'settings:assignment': 'list-checks',
    'settings:person': 'user',
    'settings:web': 'globe',
    'settings:extension': 'browser-extensions',
    'settings:navigation-language': 'product-translate',
    'settings:navigation-performance': 'settings',
    'settings:power-settings': 'settings',
    'settings:system': 'settings',
    'settings:restore': 'backward',
    'settings20:chrome-filled': 'brave-icon-monochrome',
    'settings20:magic': 'sparkles',
    'settings20:person-text': 'user-accounts',
    'settings20:password': 'key',
    'settings20:security': 'lock',
    'settings20:settings': 'settings',
    'settings20:translate': 'product-translate',
    'cr20:menu': 'hamburger-menu',
    'cr20:domain': 'globe',
    'cr20:password': 'key',
    'cr20:cloud-off': 'info-outline',
    'cr20:delete': 'trash',
    'cr20:info': 'info-outline',
    'cr20:search': 'search',
    'cr:arrow-forward': 'arrow-right',
    'cr:bookmark': 'window-bookmark',
    'cr:cancel': 'close',
    'cr:check': 'check-normal',
    'cr:chevron-left': 'carat-left',
    'cr:chrome-product': 'brave-icon-monochrome',
    'cr:close': 'close',
    'cr:computer': 'smartphone-desktop',
    'cr:create': 'edit-pencil',
    'cr:domain': 'globe',
    'cr:extension': 'browser-extensions',
    'cr:schedule': 'history',
    'cr:search': 'search',
    'cr:settings_icon': 'settings',
    'cr:star': 'star-outline',
}

injectStyle(CrIconElement, css`:host {
  --leo-icon-size: var(--iron-icon-width, 24px);
  --leo-icon-color: var(--iron-icon-fill-color, currentColor);
 }`)

interface CrIconInternals {
    updateIcon_: (this: CrIconElement, ...args: unknown[]) => void;
}
const proto = CrIconElement.prototype as unknown as CrIconInternals;
const old = proto.updateIcon_;
proto.updateIcon_ = function (this: CrIconElement, ...args: unknown[]) {
    const removeAllOfType = (type: string) => {
        for (const node of this.shadowRoot.querySelectorAll(type)) node.remove()
    }

    // Upstream's `kWebUIRoundedIcons` rollout picks between a rounded icon name
    // and a legacy "-old" suffixed name at runtime depending on the feature
    // state. Both refer to the same icon, so strip the suffix before mapping to
    // keep overrides working regardless of the feature's enabled state.
    const unroundedIcon = this.icon.replace(/-old$/, '')
    const name = iconMap[this.icon] ?? iconMap[unroundedIcon]
    if (name || leoIcons.has(this.icon)) {
        removeAllOfType('svg')

        let leoIcon = this.shadowRoot.querySelector('leo-icon')
        if (!leoIcon) {
            leoIcon = document.createElement('leo-icon')
            this.shadowRoot.append(leoIcon)
        }
        leoIcon.setAttribute('name', name ?? this.icon)
    } else {
        removeAllOfType('leo-icon')
        old.apply(this, args)
    }
}
// </if>

export * from './cr_icon-chromium.js'
