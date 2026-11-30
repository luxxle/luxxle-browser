// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import * as React from 'react'
import { act, render } from '@testing-library/react'
import DataContext, { Store } from '../../state/context'
import { ViewType } from '../../state/component_types'
import { WelcomeBrowserProxyImpl } from '../../api/welcome_browser_proxy'
import SelectBrowser from './index'

jest.mock('../../state/hooks', () => ({ useViewTypeTransition: () => ({}) }))
jest.mock('$web-common/locale', () => ({ getLocale: (key: string) => key }))
jest.mock('@brave/leo/react/button', () => ({
  __esModule: true,
  default: (props: { children: React.ReactNode, isDisabled: boolean }) =>
    <button disabled={props.isDisabled}>{props.children}</button>,
}))

let resolveDefault: (name: string) => void
const getDefaultBrowser = jest.fn()
const select = jest.fn()

beforeEach(() => {
  getDefaultBrowser.mockReturnValue(new Promise<string>((resolve) => {
    resolveDefault = resolve
  }))
  jest.spyOn(WelcomeBrowserProxyImpl, 'getInstance').mockReturnValue({
    getDefaultBrowser, recordP3A: jest.fn(), setP3AEnabled: jest.fn(),
    setMetricsReportingEnabled: jest.fn(), openSettingsPage: jest.fn(),
    enableWebDiscovery: jest.fn(), getWelcomeCompleteURL: jest.fn(),
  })
})

function view(selected?: string) {
  const store: Store = {
    viewType: ViewType.ImportSelectBrowser, setViewType: jest.fn(),
    importProfiles: jest.fn(), setScenes: jest.fn(), scenes: undefined,
    currentSelectedBrowser: selected, setCurrentSelectedBrowser: select,
    browserProfiles: [], currentSelectedBrowserProfiles: [],
  }
  return <DataContext.Provider value={store}><SelectBrowser /></DataContext.Provider>
}

test('preserves the selected browser when returning from profiles or retry', () => {
  render(view('Firefox'))
  expect(getDefaultBrowser).not.toHaveBeenCalled()
  expect(select).not.toHaveBeenCalled()
})

test('uses the system default before the user chooses', async () => {
  render(view())
  await act(async () => resolveDefault('Microsoft Edge'))
  expect(select).toHaveBeenCalledWith('Microsoft Edge')
})

test('ignores late default discovery after a user selection', async () => {
  const rendered = render(view())
  rendered.rerender(view('Firefox'))
  await act(async () => resolveDefault('Microsoft Edge'))
  expect(select).not.toHaveBeenCalled()
})

test('ignores default discovery after leaving the screen', async () => {
  const rendered = render(view())
  rendered.unmount()
  await act(async () => resolveDefault('Microsoft Edge'))
  expect(select).not.toHaveBeenCalled()
})
