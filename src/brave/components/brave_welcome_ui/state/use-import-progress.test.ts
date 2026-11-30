import { act, renderHook } from '@testing-library/react'
import { ImportDataBrowserProxyImpl, defaultImportTypes } from '../api/welcome_browser_proxy'
import { ViewType } from './component_types'
import { useImportProgress } from './use-import-progress'

const importData = jest.fn()
beforeEach(() => {
  ImportDataBrowserProxyImpl.setInstance({
    initializeImportDialog: jest.fn(), importData, importFromBookmarksFile: jest.fn(),
  })
})

test('waits for each source and keeps the chosen destination', async () => {
  const setView = jest.fn()
  const { result } = renderHook(() => useImportProgress(setView))
  let finish!: (value: boolean) => void
  importData.mockReturnValueOnce(new Promise(resolve => { finish = resolve }))
    .mockResolvedValueOnce(true)
  const completion = result.current([11, 42], 'Profile 2')
  await result.current([11], 'Default')
  expect(setView).toHaveBeenLastCalledWith(ViewType.ImportInProgress)
  expect(importData).toHaveBeenCalledTimes(1)
  finish(false)
  await act(() => completion)
  expect(importData.mock.calls).toEqual([
    [11, defaultImportTypes, 'Profile 2'], [42, defaultImportTypes, 'Profile 2'],
  ])
  expect(setView).toHaveBeenLastCalledWith(ViewType.ImportFailed)
})

test('completes a named-profile import and permits retry after failure', async () => {
  const setView = jest.fn()
  const { result } = renderHook(() => useImportProgress(setView))
  importData.mockRejectedValueOnce(new Error('failed')).mockResolvedValueOnce(true)
  await act(() => result.current([11], ''))
  expect(setView).toHaveBeenLastCalledWith(ViewType.ImportFailed)
  await act(() => result.current([11], ''))
  expect(setView).toHaveBeenLastCalledWith(ViewType.ImportSucceeded)
})
