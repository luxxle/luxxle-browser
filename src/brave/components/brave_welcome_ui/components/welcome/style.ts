// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import styled from 'styled-components'

export const Box = styled.main`
  --paper: #fafaf8;
  --ink: #19191d;
  --secondary: #54545c;
  --accent: #0000ad;
  --on-accent: white;
  @media (prefers-color-scheme: dark) {
    --paper: #19191b;
    --ink: #f8f8f5;
    --secondary: #c2c2ca;
    --accent: #ffffff;
    --on-accent: #0000ad;
  }

  box-sizing: border-box;
  width: 100%;
  min-height: 100vh;
  background: var(--paper);
  color: var(--ink);
  text-align: center;
  font-family: Roboto, "Segoe UI", Arial, sans-serif;
  display: grid;
  align-content: center;
  justify-items: center;
  padding: 40px 20px;

  .intro { width: min(100%, 700px); }
  .mark { display: block; width: 52px; height: 34px; object-fit: contain; margin: 0 auto 18px; filter: brightness(0); }
  @media (prefers-color-scheme: dark) { .mark { filter: brightness(0) invert(1); } }
  .view-title {
    font: 500 56px/1.08 Roboto, "Segoe UI", Arial, sans-serif;
    letter-spacing: 0;
    overflow-wrap: anywhere;
    margin: 0;
  }
  .view-desc { max-width: 44ch; margin: 16px auto 0; font-size: 18px; line-height: 1.5; color: var(--secondary); }
  .actions { display: flex; gap: 12px; flex-wrap: wrap; align-items: center; justify-content: center; margin-top: 24px; }
  button {
    font: 500 16px/1.25 Roboto, "Segoe UI", Arial, sans-serif;
    max-width: 100%; padding: 13px 26px; color: var(--on-accent); background: var(--accent);
    border: 1px solid transparent; border-radius: 24px; cursor: pointer;
  }
  .skip { color: var(--ink); background: transparent; border-color: currentColor; }
  button:hover { text-decoration: underline; text-underline-offset: 3px; }
  button:focus-visible { outline: 3px solid currentColor; outline-color: var(--ink); outline-offset: 4px; }
  @media (max-width: 640px) {
    .view-title { font-size: 38px; }
    .view-desc { font-size: 16px; }
  }
`
