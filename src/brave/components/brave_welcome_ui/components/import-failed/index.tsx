// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import * as React from 'react'
import Button from '@brave/leo/react/button'
import { getLocale } from '$web-common/locale'
import DataContext from '../../state/context'
import { useViewTypeTransition } from '../../state/hooks'
import { MainBox, ActionBox } from '../select-browser/style'

export default function ImportFailed() {
  const { viewType, setViewType } = React.useContext(DataContext)
  const { back, forward } = useViewTypeTransition(viewType)

  return (
    <MainBox>
      <div className='view-header-box' role='alert'>
        <div className='view-details'>
          <h1 className='view-title'>
            {getLocale('braveWelcomeImportFailedTitle')}
          </h1>
          <p className='view-desc'>
            {getLocale('braveWelcomeImportFailedDesc')}
          </p>
        </div>
      </div>
      <ActionBox>
        <Button kind='plain-faint' size='large'
          onClick={() => setViewType(forward)}>
          {getLocale('braveWelcomeSkipButtonLabel')}
        </Button>
        <Button kind='filled' size='large'
          onClick={() => setViewType(back!)}>
          {getLocale('braveWelcomeImportRetryLabel')}
        </Button>
      </ActionBox>
    </MainBox>
  )
}
