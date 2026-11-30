// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import * as React from 'react'
import { render, screen } from '@testing-library/react'
import { Box } from './style'
import { MainBox as BrowserBox } from '../select-browser/style'
import { ActionBox as BrowserActions } from '../select-browser/style'
import { MainBox as ProfileBox } from '../select-profile/style'
import { ActionBox as ProfileActions } from '../select-profile/style'
import { Box as ThemeBox } from '../select-theme/style'
import { Box as BackgroundBox } from '../background/style'

jest.mock('gen/brave/components/brave_welcome_ui/hill.webp', () => 'hill.webp')
jest.mock('gen/brave/components/brave_welcome_ui/pyramid.webp', () => 'pyramid.webp')

test.each([Box, BrowserBox, ProfileBox, ThemeBox])('uses Roboto at weight 500 for onboarding headings', (Container) => {
  render(<Container><h1 className='view-title'>Luxxle</h1></Container>)
  const style = getComputedStyle(screen.getByRole('heading'))
  expect(style.fontWeight).toBe('500')
  expect(style.fontFamily).toContain('Roboto')
})

test.each([BrowserBox, ProfileBox, ThemeBox])('fills the available page height without a backdrop panel', (Container) => {
  const { container } = render(<Container />)
  const style = getComputedStyle(container.firstElementChild!)
  expect(style.minHeight).toBe('calc(100vh - 64px)')
  expect(style.width).toBe('100%')
  expect(style.backdropFilter || '').toBe('')
})

test('keeps tall setup content in the document scroll flow', () => {
  const { container } = render(<BackgroundBox><div className='content-box' /></BackgroundBox>)
  const style = getComputedStyle(container.querySelector('.content-box')!)
  expect(style.position).toBe('relative')
  expect(style.minHeight).toBe('100vh')
  expect(style.height).not.toBe('100%')
  expect(getComputedStyle(container.firstElementChild!).overflow).not.toBe('hidden')
})

test('keeps the introductory action large enough for a pointer or touch', () => {
  render(<Box><button>Get started</button></Box>)
  expect(getComputedStyle(screen.getByRole('button')).padding).toBe('13px 26px')
})

test.each([BrowserActions, ProfileActions])('keeps disabled import labels readable without fading the control', (Container) => {
  const { container } = render(<Container>{React.createElement('leo-button', { isdisabled: '' })}</Container>)
  const style = getComputedStyle(container.querySelector('leo-button')!)
  expect(style.getPropertyValue('--leo-color-text-disabled')).toBe('#555b68')
  expect(style.getPropertyValue('--leo-color-button-disabled')).toBe('#e2e5ee')
  expect(style.opacity === '' || style.opacity === '1').toBe(true)
})
