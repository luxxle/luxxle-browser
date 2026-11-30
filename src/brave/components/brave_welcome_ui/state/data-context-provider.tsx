// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import * as React from 'react'

import DataContext, { Store } from '../state/context'
import { ViewType, Scenes } from '../state/component_types'
import { useInitializeImportData } from '../state/hooks'
import { useImportProgress } from './use-import-progress'

interface DataContextProviderProps {
  children: React.ReactNode
}

function DataContextProvider (props: DataContextProviderProps) {
  const [viewType, setViewType] = React.useState<ViewType | undefined>(
    ViewType.DefaultBrowser
  )
  const [currentSelectedBrowser, setCurrentSelectedBrowser] = React.useState<
    string | undefined
  >(undefined)
  const { browserProfiles } = useInitializeImportData()
  const importProfiles = useImportProgress(setViewType)
  const [scenes, setScenes] = React.useState<Scenes | undefined>(undefined)

  const currentSelectedBrowserProfiles = React.useMemo(() => {
    return browserProfiles?.filter(
      (profile) => profile.browserType === currentSelectedBrowser
    )
  }, [browserProfiles, currentSelectedBrowser])

  const store: Store = {
    viewType,
    setViewType,
    importProfiles,
    browserProfiles,
    currentSelectedBrowser,
    setCurrentSelectedBrowser,
    currentSelectedBrowserProfiles,
    scenes,
    setScenes
  }

  return (
    <DataContext.Provider value={store}>{props.children}</DataContext.Provider>
  )
}

export default DataContextProvider
