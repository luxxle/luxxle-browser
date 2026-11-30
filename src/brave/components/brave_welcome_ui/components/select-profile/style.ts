// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import styled from 'styled-components'
import { stepLayout } from '../step-layout'

export const MainBox = styled.div`
  ${stepLayout}

  .view-header-actions {
    grid-column: 1;
    padding-top: 10px;
  }

  .back-button {
    background: transparent;
    color: white;
    font-family: Roboto, "Segoe UI", Arial, sans-serif;
    font-size: 16px;
    line-height: 20px;
    border: none;
    display: flex;
    align-items: center;
    gap: 15px;

    svg {
      width: 22px;
      height: auto;
    }
  }
`

export const ProfileListBox = styled.div`
  width: min(520px, 100%);
  color: #212529;
  font-family: Roboto, "Segoe UI", Arial, sans-serif;
  font-size: 16px;
  font-weight: 400;
  margin-bottom: 55px;

  p {
    margin: 0;
  }

  .profile-list {
    background: white;
    width: 100%;
    max-height: 420px;
    padding-bottom: 20px;
    border-radius: 16px;
    overflow-y: auto;
  }

  .list-actions {
    padding: 20px 32px;
    display: flex;
    justify-content: flex-end;
    background: white;
    position: sticky;
    top: 0;

    button {
      box-shadow: none;
      color: #0000AD;
      font-family: Roboto, "Segoe UI", Arial, sans-serif;
      background: transparent;
      border: 0;
      padding: 0;
    }
  }

  .item-box {
    background: transparent;

    &:hover {
      background: #F8F9FA;
    }
  }

  .item-grid {
    display: grid;
    grid-template-columns: 1fr 25px;
    padding: 10px 32px;
    align-items: center;
  }

  .item-info {
    display: flex;
    align-items: center;
    grid-gap: 15px;
    min-width: 0;
    overflow-wrap: anywhere;
  }

  .item-action {
    text-align: right;
  }

  .avatar {
    flex-shrink: 0;
    width: 48px;
    height: 48px;
    border-radius: 48px;

    svg {
      width: 100%;
      height: auto;
    }
  }

  input[type="checkbox"] {
    width: 22px;
    height: 22px;
    border-radius: 4px;
    border: 1px solid #AEB1C2;

    &:checked {
      accent-color: #0000AD;
    }
  }
`

export const ActionBox = styled.div`
  display: flex;
  grid-gap: 10px;
  margin-bottom: 40px;

  leo-button {
    --leo-color-button-background: #ffffff;
    --leo-color-button-disabled: #e2e5ee;
    --leo-color-schemes-on-primary: #000000;
    --leo-color-text-primary: #000000;
    --leo-color-text-interactive: #000000;
    --leo-color-text-disabled: #555b68;
    --leo-effect-elevation-01: none;
    --leo-font-components-button-large: 500 16px/20px Roboto, "Segoe UI", Arial, sans-serif;
    --leo-button-radius: 999px;
    --leo-button-padding: 13px 26px;
    background: #ffffff;
    border-radius: 999px;
    color: #000000;
  }

`
