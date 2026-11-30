/* Copyright (c) 2020 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

document.addEventListener('DOMContentLoaded', function () {
  const flagsApp = document.querySelector('flags-app')
  if (flagsApp) {
    flagsApp.shadowRoot.querySelectorAll(
      '#channel-promo-beta, #channel-promo-dev').forEach((node, index) => {
       const text1 = document.createTextNode('Interested in testing Luxxle features? Try our ')
       const text2 = document.createTextNode('.')
       const link = document.createElement('a')
       node.textContent = ''
       node.appendChild(text1)
       node.appendChild(link)
       node.appendChild(text2)
       if (index === 0) {
         link.setAttribute('href', 'https://luxxle.com/download')
         link.textContent = 'beta channel'
       } else {
         link.setAttribute('href', 'https://luxxle.com/download')
         link.textContent = 'nightly channel'
       }
     })
    flagsApp.shadowRoot.querySelector('div.blurb-container').after(
      (() => {
        const p = document.createElement('p')
        p.textContent = '* Overridden by active variations or a command line.'
        return p
      })()
    )
  }
});
