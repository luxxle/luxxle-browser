// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import styled from 'styled-components'
import { stepLayout } from '../step-layout'

export const MainBox = styled.div`
  ${stepLayout}
`

export const BrowserListBox = styled.div`
  width: 100%;
  .browser-list {
    display: flex;
    align-items: center;
    justify-content: center;
    margin-bottom: 24px;
    grid-gap: 15px;
    flex-wrap: wrap;
  }

  .file-import {
    margin: 0 16px 28px;
    text-align: center;
    line-height: 1.5;
  }

  .file-import a {
    color: inherit;
    font-weight: 500;
    text-underline-offset: 3px;
  }

  .browser-item {
    font-family: Roboto, "Segoe UI", Arial, sans-serif;
    --border-color: transparent;
    background: white;
    border-radius: 20px;
    width: 132px;
    height: 155px;
    display: flex;
    justify-content: center;
    align-items: center;
    flex-direction: column;
    color: #212529;
    border: 0;
    box-shadow: 0 0 0 4px var(--border-color);
    position: relative;

    &.is-selected {
      --border-color: #0000ad;
    }
  }

  .browser-name {
    font-weight: 400;
    font-size: 14px;
    margin: 0;
  }

  .browser-logo-box {
    width: 60px;
    height: 60px;
    margin-bottom: 10px;
  }

  .check-icon-box {
    width: 16px;
    height: 16px;
    position: absolute;
    top: 14px;
    right: 14px;
  }
`

export const ActionBox = styled.div`
  display: flex;
  flex-wrap: wrap;
  justify-content: center;
  grid-gap: 10px;
  margin-bottom: 40px;

  leo-button {
    --leo-color-button-background: #ffffff;
    --leo-color-button-disabled: #e2e5ee;
    --leo-color-text-disabled: #555b68;
    --leo-color-schemes-on-primary: #000000;
    --leo-color-text-primary: #000000;
    --leo-color-text-interactive: #000000;
    --leo-effect-elevation-01: none;
    --leo-font-components-button-large: 500 16px/20px Roboto, "Segoe UI", Arial, sans-serif;
    --leo-button-radius: 999px;
    --leo-button-padding: 13px 26px;
    background: #ffffff;
    border-radius: 999px;
    color: #000000;
  }

`
