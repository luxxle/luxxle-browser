// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import * as React from 'react'
import { fireEvent, render, screen } from '@testing-library/react'
import DataContext from '../../state/context'
import { ViewType } from '../../state/component_types'
import ImportFailed from './index'

jest.mock('../../state/hooks', () => ({
  useViewTypeTransition: () => ({
    back: ViewType.ImportSelectBrowser, forward: ViewType.HelpImprove,
  }),
}))
jest.mock('$web-common/locale', () => ({ getLocale: (key: string) => key }))
jest.mock('@brave/leo/react/button', () => ({
  __esModule: true,
  default: (props: { children: React.ReactNode, onClick: () => void }) =>
    <button onClick={props.onClick}>{props.children}</button>,
}))

test('announces the failure and offers retry and skip without importing', () => {
  const setViewType = jest.fn()
  render(
    <DataContext.Consumer>{(store) => (
      <DataContext.Provider value={{ ...store, viewType: ViewType.ImportFailed, setViewType }}>
        <ImportFailed />
      </DataContext.Provider>
    )}</DataContext.Consumer>,
  )
  expect(screen.getByRole('alert')).toHaveTextContent('braveWelcomeImportFailedTitle')
  fireEvent.click(screen.getByRole('button', { name: 'braveWelcomeImportRetryLabel' }))
  expect(setViewType).toHaveBeenLastCalledWith(ViewType.ImportSelectBrowser)
  fireEvent.click(screen.getByRole('button', { name: 'braveWelcomeSkipButtonLabel' }))
  expect(setViewType).toHaveBeenLastCalledWith(ViewType.HelpImprove)
})
