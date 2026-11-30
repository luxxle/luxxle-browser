// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.
import * as React from 'react'
import styled from 'styled-components'
import { getLocale } from '$web-common/locale'

const Box = styled.div`
  display: flex;
  justify-content: center;
  flex-direction: column;
  align-items: center;
  gap: 34px;
  width: 100%;
`

const LuxxleSearchLogoBox = styled.div`
  display: flex;
  flex-direction: column;
  align-items: center;
  gap: 14px;
  width: min(62vw, 300px);
  user-select: none;
`

const LuxxleMarkImage = styled.img`
  width: 47px;
  height: auto;
  display: block;
`

const LuxxleTitleImage = styled.img`
  width: 100%;
  height: auto;
  display: block;
`

const Form = styled.form`
  --bg-color: rgba(37, 37, 37, 0.86);
  --box-shadow: 0px 10px 40px rgba(0, 0, 0, 0.22);

  display: grid;
  grid-template-columns: 1fr 50px;
  align-items: center;
  width: 100%;
  height: 52px;
  font-family: Roboto, "Segoe UI", Arial, sans-serif;
  color: white;
  font-size: 14px;
  font-weight: 400;
  background: var(--bg-color);
  border: 1px solid rgba(255, 255, 255, 0.18);
  border-radius: 26px;
  transition: box-shadow 0.3s ease-in-out;
  overflow: hidden;

  &:focus-within,
  &:hover {
    box-shadow: var(--box-shadow);
  }

  input[type="text"] {
    width: 100%;
    height: 36px;
    border: 0;
    background-color: transparent;
    padding: 5px 16px;

    &:focus {
      outline: 0;
    }

    &::placeholder {
      color: rgba(255,255,255,0.7);
    }
  }
`

const IconButton = styled.button`
  background: transparent;
  padding: 0;
  margin: 0;
  border: 0;
  width: 100%;
  height: 100%;
  cursor: pointer;
  display: flex;
  align-items: center;
  justify-content: center;

  &:hover {
    background: rgba(255, 255, 255, 0.12);

    path {
      fill: white;
    }
  }
`

function LuxxleSearchLogo () {
  return (
    <LuxxleSearchLogoBox aria-label="Luxxle">
      <LuxxleMarkImage
        src="assets/images/LuxxleLogoSvgOptimizedffffff.svg"
        alt=""
        aria-hidden="true"
      />
      <LuxxleTitleImage
        src="assets/images/LuxxleTitleSvgOptimizedffffff.svg"
        alt="Luxxle"
      />
    </LuxxleSearchLogoBox>
  )
}

interface Props {
  onSubmit?: (value: string, openNewTab: boolean) => unknown
}

function Search (props: Props) {
  const [value, setValue] = React.useState('')
  const inputRef = React.useRef<HTMLInputElement>(null)

  const onInputChange = (e: React.ChangeEvent<HTMLInputElement>) => {
    setValue(e.currentTarget.value)
  }

  const handleFormBoxClick = () => {
    inputRef.current && inputRef.current.focus()
  }

  const handleSubmit = (e: React.ChangeEvent<HTMLFormElement>) => {
    e.preventDefault()
    props.onSubmit?.(value, false)
  }

  const handleKeyDown = (e: React.KeyboardEvent<HTMLInputElement>) => {
    if (value === '') return

    if ((e.metaKey || e.ctrlKey) && (e.key === 'Enter')) {
      props.onSubmit?.(value, true)
    }
  }

  return (
    <Box>
      <LuxxleSearchLogo />
      <Form onSubmit={handleSubmit} onClick={handleFormBoxClick} role="search" aria-label="Luxxle">
        <input ref={inputRef} onChange={onInputChange} onKeyDown={handleKeyDown} type="text" placeholder={getLocale('searchPlaceholderLabel')} value={value} autoCapitalize="off" autoComplete="off" autoCorrect="off" spellCheck="false" aria-label="Search" title="Search" aria-autocomplete="none" aria-haspopup="false" maxLength={2048} autoFocus />
        <IconButton data-testid="submit_button" aria-label="Submit">
          <svg width="20" height="20" fill="none" xmlns="http://www.w3.org/2000/svg"><path fillRule="evenodd" clipRule="evenodd" d="M8 16a8 8 0 1 1 5.965-2.67l5.775 5.28a.8.8 0 1 1-1.08 1.18l-5.88-5.375A7.965 7.965 0 0 1 8 16Zm4.374-3.328a.802.802 0 0 0-.201.18 6.4 6.4 0 1 1 .202-.181Z" fill="currentColor"/></svg>
        </IconButton>
      </Form>
    </Box>
  )
}

export default Search
