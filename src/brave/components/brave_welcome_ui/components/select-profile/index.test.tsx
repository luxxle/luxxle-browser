// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import * as React from 'react'
import { fireEvent, render, screen } from '@testing-library/react'
import DataContext, { Store } from '../../state/context'
import { ViewType } from '../../state/component_types'
import {
  WelcomeBrowserProxyImpl,
} from '../../api/welcome_browser_proxy'
import SelectProfile from './index'

jest.mock('../../state/hooks', () => ({
  useViewTypeTransition: () => ({ back: ViewType.ImportSelectBrowser }),
}))
jest.mock('$web-common/locale', () => ({ getLocale: (key: string) => key }))
jest.mock('@brave/leo/react/button', () => ({
  __esModule: true,
  default: (props: { children: React.ReactNode, isDisabled: boolean, onClick: () => void }) =>
    <button disabled={props.isDisabled} onClick={props.onClick}>{props.children}</button>,
}))

const importProfiles = jest.fn()
const setViewType = jest.fn()
jest.mock('../import-destination', () => ({
  ImportDestination: () => null,
  useImportTarget: (multiple: boolean) => ({ target: multiple ? '' : 'Default' }),
}))

beforeEach(() => {
  jest.spyOn(WelcomeBrowserProxyImpl, 'getInstance').mockReturnValue({
    recordP3A: jest.fn(), setP3AEnabled: jest.fn(),
    setMetricsReportingEnabled: jest.fn(), openSettingsPage: jest.fn(),
    enableWebDiscovery: jest.fn(), getDefaultBrowser: jest.fn(),
    getWelcomeCompleteURL: jest.fn(),
  })
})

function renderProfiles() {
  const store: Store = {
    setViewType, importProfiles, setCurrentSelectedBrowser: jest.fn(),
    setScenes: jest.fn(), currentSelectedBrowser: 'Firefox',
    browserProfiles: undefined, scenes: undefined,
    viewType: ViewType.ImportSelectProfile,
    currentSelectedBrowserProfiles: [11, 42].map((index) => ({
      index, name: 'Firefox', profileName: `QA ${index}`,
      history: true, favorites: true, passwords: false,
      search: false, autofillFormData: false,
    })),
  }
  return render(<DataContext.Provider value={store}><SelectProfile /></DataContext.Provider>)
}

test('requires an explicit profile selection', () => {
  renderProfiles()
  const submit = screen.getByRole('button', { name: 'braveWelcomeImportProfilesButtonLabel' })
  expect(submit).toBeDisabled()
  fireEvent.click(submit)
  expect(importProfiles).not.toHaveBeenCalled()
})

test('imports only the selected native profile index', () => {
  renderProfiles()
  fireEvent.click(screen.getByRole('checkbox', { name: 'Firefox - QA 42' }))
  fireEvent.click(screen.getByRole('button', { name: 'braveWelcomeImportProfilesButtonLabel' }))
  expect(importProfiles).toHaveBeenCalledWith([42], 'Default')
})

test('select all uses the bulk importer and counts every selected profile', () => {
  renderProfiles()
  fireEvent.click(screen.getByRole('button', { name: 'braveWelcomeSelectAllButtonLabel' }))
  expect(screen.getAllByRole('checkbox').every((box) => (box as HTMLInputElement).checked)).toBe(true)
  fireEvent.click(screen.getByRole('button', { name: 'braveWelcomeImportProfilesButtonLabel' }))
  expect(importProfiles).toHaveBeenCalledWith([11, 42], '')
})

test('back returns to browser selection without importing', () => {
  renderProfiles()
  fireEvent.click(screen.getByRole('button', { name: 'braveWelcomeBackButtonLabel' }))
  expect(setViewType).toHaveBeenCalledWith(ViewType.ImportSelectBrowser)
  expect(importProfiles).not.toHaveBeenCalled()
})
