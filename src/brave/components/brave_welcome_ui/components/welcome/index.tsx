// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import * as React from 'react'
import { loadTimeData } from '$web-common/loadTimeData'
import { getLocale } from '$web-common/locale'
import { DefaultBrowserBrowserProxyImpl, P3APhase, WelcomeBrowserProxyImpl } from '../../api/welcome_browser_proxy'
import { useViewTypeTransition } from '../../state/hooks'
import DataContext from '../../state/context'
import logo from '../images/lion_logo.svg'
import { Box } from './style'

export default function Welcome () {
  const { viewType, setViewType } = React.useContext(DataContext)
  const { forward } = useViewTypeTransition(viewType)
  const [started, setStarted] = React.useState(false)
  const heading = React.useRef<HTMLHeadingElement>(null)
  React.useEffect(() => {
    if (started) heading.current?.focus()
  }, [started])

  const advance = (makeDefault: boolean) => {
    if (makeDefault) DefaultBrowserBrowserProxyImpl.getInstance().setAsDefaultBrowser()
    WelcomeBrowserProxyImpl.getInstance().recordP3A(P3APhase.Import)
    setViewType(forward)
  }

  const start = () => {
    if (loadTimeData.getBoolean('isDefaultBrowserDisabledByPolicy')) advance(false)
    else setStarted(true)
  }

  return (
    <Box aria-labelledby="welcome-title">
      <div className="intro">
        <img className="mark" src={logo} alt="" />
        <h1 id="welcome-title" className="view-title" ref={heading} tabIndex={-1}>
          {getLocale(started ? 'braveWelcomeSetDefaultButtonLabel' : 'braveWelcomeTitle')}
        </h1>
        {!started && <p className="view-desc">{getLocale('braveWelcomeDesc')}</p>}
        <div className="actions">
          <button type="button" onClick={() => started ? advance(true) : start()}>
            {getLocale(started ? 'braveWelcomeSetDefaultButtonLabel' : 'luxxleWelcomeStart')}
          </button>
          {started && <button className="skip" type="button" onClick={() => advance(false)}>
            {getLocale('braveWelcomeSkipButtonLabel')}
          </button>}
        </div>
      </div>
    </Box>
  )
}
