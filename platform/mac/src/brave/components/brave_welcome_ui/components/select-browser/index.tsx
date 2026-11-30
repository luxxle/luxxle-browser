// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import * as React from 'react'

import * as S from './style'
import { ImportDestination, useImportTarget } from '../import-destination'
import Button from '@brave/leo/react/button'
import classnames from '$web-common/classnames'
import DataContext from '../../state/context'
import { ViewType } from '../../state/component_types'
import { useViewTypeTransition } from '../../state/hooks'
import { WelcomeBrowserProxyImpl, P3APhase } from '../../api/welcome_browser_proxy'
import { getLocale } from '$web-common/locale'

import ChromeCanarySVG from '../svg/browser-icons/chrome-canary'
import ChromeSVG from '../svg/browser-icons/chrome'
import ChromeBetaSVG from '../svg/browser-icons/chrome-beta'
import ChromeDevSVG from '../svg/browser-icons/chrome-dev'
import ChromiumSVG from '../svg/browser-icons/chromium'
import BraveSVG from '../svg/browser-icons/brave'
import EdgeSVG from '../svg/browser-icons/edge'
import FirefoxSVG from '../svg/browser-icons/firefox'
import OperaSVG from '../svg/browser-icons/opera'
import SafariSVG from '../svg/browser-icons/safari'
import VivaldiSVG from '../svg/browser-icons/vivaldi'
import WhaleSVG from '../svg/browser-icons/whale'
import YandexSVG from '../svg/browser-icons/yandex'
import MicrosoftIE from '../svg/browser-icons/ie'

interface BrowserItemButtonProps {
  browserName: string
  onChange?: (browserName: string) => void
  isActive: boolean
}

const browserIcons: Record<string, React.ReactNode> = {
  'Google Chrome Canary': <ChromeCanarySVG />,
  'Google Chrome': <ChromeSVG />,
  'Google Chrome Dev': <ChromeDevSVG />,
  'Google Chrome Beta': <ChromeBetaSVG />,
  'Chromium': <ChromiumSVG />,
  'Brave': <BraveSVG />,
  'Microsoft Edge': <EdgeSVG />,
  'Firefox': <FirefoxSVG />,
  'Opera': <OperaSVG />,
  'Safari': <SafariSVG />,
  'Vivaldi': <VivaldiSVG />,
  'NAVER Whale': <WhaleSVG />,
  'Yandex': <YandexSVG />,
  'Microsoft Internet Explorer': <MicrosoftIE />,
}

function BrowserItemButton (props: BrowserItemButtonProps) {
  const handleClick = () => {
    props.onChange?.(props.browserName)
  }

  const buttonClass = classnames({
    'browser-item': true,
    'is-selected': props.isActive
  })

  return (
    <button onClick={handleClick}
      aria-pressed={props.isActive}
      className={buttonClass}
    >
      <i className="check-icon-box">
        {props.isActive && (
          <svg viewBox="0 0 16 12" fill="none" xmlns="http://www.w3.org/2000/svg">
            <path d="M14.9558.9327c-.2259-.2134-.5083-.2667-.7907-.2667s-.5648.16-.7907.3733l-7.06 7.68-3.7276-3.4666c-.4518-.4267-1.186-.4267-1.5814 0-.226.2133-.3389.48-.3389.7466 0 .2667.113.5334.3389.7467l4.5748 4.2667c.1695.2133.4519.32.7907.32h.0565c.3389 0 .6213-.16.7907-.3734l7.8507-8.5333c.3953-.4267.3389-1.12-.113-1.4933Z" fill="#0000ad"/>
          </svg>
        )}
      </i>
      <div className="browser-logo-box">
        {browserIcons[props.browserName]}
      </div>
      <p className="browser-name">{props.browserName}</p>
    </button>
  )
}

function SelectBrowser () {
  const destination = useImportTarget(false)
  const {
    browserProfiles,
    currentSelectedBrowserProfiles,
    viewType,
    currentSelectedBrowser,
    setCurrentSelectedBrowser,
    setViewType,
    importProfiles,
    scenes
  } = React.useContext(DataContext)
  const browserTypes = [...new Set((browserProfiles ?? []).map(p => p.browserType ?? p.name))]
  const handleSelectionChange = (browserName: string) => {
    setCurrentSelectedBrowser?.(browserName)
  }

  const { forward, skip } = useViewTypeTransition(viewType)

  const handleImport = () => {
    if (!currentSelectedBrowser || !currentSelectedBrowserProfiles?.length) return

    if (forward === ViewType.ImportSelectProfile) {
      setViewType(ViewType.ImportSelectProfile)
      WelcomeBrowserProxyImpl.getInstance().recordP3A(P3APhase.Import)
      return
    }

    if (forward === ViewType.ImportInProgress) {
      if (destination.target === undefined) return
      importProfiles([currentSelectedBrowserProfiles[0].index], destination.target)
      WelcomeBrowserProxyImpl.getInstance().recordP3A(P3APhase.Consent)
      return
    }

    console.error(`Invalid forward view: ${forward}`)
  }

  const handleSkip = () => {
    scenes?.s2.play() // play the final animation on skip
    setViewType(skip!)
    WelcomeBrowserProxyImpl.getInstance().recordP3A(P3APhase.Consent)
  }

  React.useEffect(() => {
    if (currentSelectedBrowser) return
    let cancelled = false
    WelcomeBrowserProxyImpl.getInstance().getDefaultBrowser().then(
      (name: string) => {
        if (!cancelled) setCurrentSelectedBrowser?.(name)
    })
    return () => { cancelled = true }
  }, [currentSelectedBrowser, setCurrentSelectedBrowser])

  const hasSelectedBrowser =
    currentSelectedBrowserProfiles && currentSelectedBrowserProfiles.length > 0

  return (
    <S.MainBox>
      <div className="view-header-box">
        <div className="view-details">
          <h1 className="view-title">{getLocale('braveWelcomeImportSettingsTitle')}</h1>
          <p className="view-desc">{getLocale('braveWelcomeImportSettingsDesc')}</p>
        </div>
      </div>
      <S.BrowserListBox>
        <div className="browser-list">
          {browserTypes.map(entry => {
            return (
              <BrowserItemButton
                key={entry}
                browserName={entry}
                onChange={handleSelectionChange}
                isActive={entry === currentSelectedBrowser}
              />
            )
          })}
        </div>
        <p className="file-import">
          {getLocale('luxxleWelcomeFileHelp')}{' '}
          <a href="chrome://settings/importData?source=bookmarks" target="_blank" rel="noopener">
            {getLocale('luxxleWelcomeFileLink')}
          </a>
        </p>
      </S.BrowserListBox>
      {forward === ViewType.ImportInProgress && hasSelectedBrowser &&
        <ImportDestination {...destination}
          sourceNames={currentSelectedBrowserProfiles!.map(p => p.profileName || p.name)} />}
      <S.ActionBox>
        <Button
          kind="plain-faint"
          onClick={handleSkip}
          size="large"
        >
          {getLocale('braveWelcomeSkipButtonLabel')}
        </Button>
        {browserTypes.length > 0 && (
          <Button
            kind="filled"
            isDisabled={!hasSelectedBrowser || (forward === ViewType.ImportInProgress && destination.target === undefined)}
            onClick={handleImport}
            size="large"
          >
            {getLocale(forward === ViewType.ImportSelectProfile ? 'braveWelcomeNextButtonLabel' : 'braveWelcomeImportButtonLabel')}
          </Button>
        )}
      </S.ActionBox>
    </S.MainBox>
  )
}

export default SelectBrowser
