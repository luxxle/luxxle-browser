/* Copyright (c) 2020 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/importer/brave_external_process_importer_client.h"
#include "brave/browser/importer/brave_in_process_importer_bridge.h"
#include "build/build_config.h"

#if BUILDFLAG(IS_WIN)
#include "brave/common/importer/live_firefox_import_win.h"
#endif

#include <chrome/browser/importer/external_process_importer_host.cc>
