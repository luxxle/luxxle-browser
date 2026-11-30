import * as React from 'react'
import styled from 'styled-components'
import { sendWithPromise } from 'chrome://resources/js/cr.js'
import { getLocale } from '$web-common/locale'

interface Destination {
  id: string
  name: string
  current: boolean
  hasBookmarks: boolean
  canCreate: boolean
}

export function useImportDestinations () {
  const [profiles, setProfiles] = React.useState<Destination[]>([])
  React.useEffect(() => {
    let active = true
    sendWithPromise<Destination[]>('getImportDestinations').then(profiles => {
      if (active) setProfiles(profiles)
    })
    return () => { active = false }
  }, [])
  return profiles
}

export function useImportTarget (multiple: boolean) {
  const profiles = useImportDestinations()
  const current = profiles.find(p => p.current)
  const [chosen, choose] = React.useState<string>()
  const target = current && (chosen ?? (multiple && current.canCreate ? '' : current.id))
  return { profiles, target, choose }
}

const DestinationBox = styled.div`
  display: grid;
  justify-items: center;
  gap: 12px;
  width: min(100%, 420px);
  margin-block: 0 24px;
  font-size: 16px;
  line-height: 1.5;

  label {
    display: grid;
    gap: 8px;
    width: 100%;
    text-align: center;
  }

  select {
    box-sizing: border-box;
    width: 100%;
    min-height: 44px;
    padding: 8px 12px;
    border: 1px solid #dadce0;
    border-radius: 8px;
    background: #fff;
    color: #212529;
    font: inherit;
  }

  button {
    background: transparent;
    border: 0;
    color: inherit;
    cursor: pointer;
    font: inherit;
    text-decoration: underline;
  }
`

export function ImportDestination ({ profiles, target, choose, sourceNames }: {
  profiles: Destination[]
  target: string | undefined
  choose: (value: string) => void
  sourceNames: string[]
}) {
  const [error, setError] = React.useState(false)
  if (target === undefined) return null
  return <DestinationBox>
    <label>
      {getLocale('importDestination')}
      <select value={target} onChange={e => choose(e.target.value)}>
        {profiles.map(p => <option key={p.id} value={p.id}>{p.name}</option>)}
        {profiles.some(p => p.current && p.canCreate) &&
          <option value="">{sourceNames.length === 1
            ? getLocale('importNewNamedProfile').replace('$1', () => sourceNames[0])
            : getLocale('importNewSourceProfiles')}</option>}
      </select>
    </label>
    {profiles.filter(p => !p.current && p.hasBookmarks).map(p =>
      <button key={p.id} onClick={async () =>
        setError(!await sendWithPromise('openImportProfile', p.id, 'bookmarks'))}>
        {getLocale('importSwitchToBookmarks').replace('$1', () => p.name)}
      </button>)}
    {error && <p role="alert">{getLocale('importSwitchFailed')}</p>}
  </DestinationBox>
}
