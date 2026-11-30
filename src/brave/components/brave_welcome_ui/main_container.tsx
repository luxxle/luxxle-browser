// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import * as React from 'react'

import DataContext from './state/context'
import { ViewType } from './state/component_types'

import HelpImprove from './components/help-improve'
import ImportInProgress from './components/import-in-progress'
import { Box as Background } from './components/background/style'
import Welcome from './components/welcome'
import Loader from './components/loader'
import HelpWDP from './components/help-wdp'

const SelectBrowser = React.lazy(() => import('./components/select-browser'))
const SelectProfile = React.lazy(() => import('./components/select-profile'))
const SelectTheme = React.lazy(() => import('./components/select-theme'))
const SetupComplete = React.lazy(() => import('./components/setup-complete'))
const ImportFailed = React.lazy(() => import('./components/import-failed'))

function MainContainer () {
  const { viewType } = React.useContext(DataContext)

  let mainEl = null

  if (viewType === ViewType.ImportSelectBrowser) {
    mainEl = <SelectBrowser />
  }

  if (viewType === ViewType.ImportSelectProfile) {
    mainEl = <SelectProfile />
  }

  if (viewType === ViewType.ImportSelectTheme) {
    mainEl = <SelectTheme />
  }

  if (viewType === ViewType.ImportInProgress) {
    mainEl = <ImportInProgress />
  }

  if (viewType === ViewType.ImportSucceeded) {
    mainEl = <SetupComplete />
  }

  if (viewType === ViewType.ImportFailed) {
    mainEl = <ImportFailed />
  }

  if (viewType === ViewType.HelpImprove) {
    mainEl = <HelpImprove />
  }

  if (viewType === ViewType.HelpWDP) {
    mainEl = <HelpWDP />
  }

  if (viewType === ViewType.DefaultBrowser) return <Welcome />

  return (
    <Background><div className="content-box">
      <React.Suspense fallback={<Loader />}>{mainEl}</React.Suspense>
    </div></Background>
  )
}

export default MainContainer
