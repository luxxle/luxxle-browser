// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import { css } from 'styled-components'

export const stepLayout = css`
  width: 100%;
  max-width: 800px;
  min-width: 0;
  min-height: calc(100vh - 64px);
  color: white;
  font-family: Roboto, "Segoe UI", Arial, sans-serif;
  display: flex;
  align-items: center;
  justify-content: center;
  flex-direction: column;

  .view-header-box {
    display: grid;
    grid-template-columns: 80px minmax(0, 1fr) 80px;
    width: 100%;
    padding: 24px 0;
    margin-bottom: 24px;
    text-align: center;
  }

  .view-details {
    grid-column: 2;
    min-width: 0;
  }

  .view-title {
    font-family: Roboto, "Segoe UI", Arial, sans-serif;
    font-weight: 500;
    font-size: 36px;
    line-height: 1.2;
    margin: 0 0 18px;
    overflow-wrap: anywhere;
  }

  .view-desc {
    font-family: Roboto, "Segoe UI", Arial, sans-serif;
    font-weight: 400;
    font-size: 16px;
    line-height: 1.5;
    margin: 0;
  }

  @media (max-width: 680px) {
    .view-header-box {
      grid-template-columns: minmax(0, 1fr);
      row-gap: 16px;
    }

    .view-details {
      grid-column: 1;
    }

    .view-title {
      font-size: 30px;
    }
  }
`
