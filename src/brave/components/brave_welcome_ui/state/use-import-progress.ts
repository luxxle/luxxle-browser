import * as React from 'react'
import { ImportDataBrowserProxyImpl, defaultImportTypes } from '../api/welcome_browser_proxy'
import { ViewType } from './component_types'

export function useImportProgress (setViewType: (view: ViewType) => void) {
  const busy = React.useRef(false)
  return React.useCallback(async (indices: number[], destination: string) => {
    if (busy.current || !indices.length) return
    busy.current = true
    setViewType(ViewType.ImportInProgress)
    let succeeded = true
    try {
      for (const index of indices) {
        if (!await ImportDataBrowserProxyImpl.getInstance().importData(
          index, defaultImportTypes, destination)) succeeded = false
      }
    } catch {
      succeeded = false
    } finally {
      busy.current = false
      setViewType(succeeded ? ViewType.ImportSucceeded : ViewType.ImportFailed)
    }
  }, [setViewType])
}
