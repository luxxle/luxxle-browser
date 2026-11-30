// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.
import * as React from 'react'
import styled from 'styled-components'

interface BoxProps {
  isTor?: boolean
}

const Box = styled.div<BoxProps>`
  display: flex;
  align-items: center;
  justify-content: center;
  flex-direction: column;
  font-family: Roboto, "Segoe UI", Arial, sans-serif;
  font-weight: 400;
  color: white;
  width: 100%;
  height: 100%;
  min-height: 100vh;
  position: relative;
  background: #212121;
`

interface Props {
  children: React.ReactNode | React.ReactNode[]
  isTor?: boolean
}

function BackgroundView (props: Props) {
  return (
    <Box isTor={props.isTor}>
      {props.children}
    </Box>
  )
}

export default BackgroundView
