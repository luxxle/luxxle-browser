// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import * as React from 'react'
import { render, screen } from '@testing-library/react'

import Loader from './index'

test('exposes an accessible loading status', () => {
  render(<Loader />)
  const status = screen.getByRole('status', { name: 'Loading' })
  expect(status.closest('[aria-busy="true"]')).not.toBeNull()
})
