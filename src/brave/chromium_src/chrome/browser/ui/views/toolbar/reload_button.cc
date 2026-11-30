// Copyright (c) 2026 The Luxxle Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "chrome/app/vector_icons/vector_icons.h"

// Keep the native button target while using an X with toolbar-sized padding.
#define kNavigateStopChromeRefreshOldIcon kCloseIcon
#define kNavigateStopTouchOldIcon kCloseIcon
#include <chrome/browser/ui/views/toolbar/reload_button.cc>
#undef kNavigateStopTouchOldIcon
#undef kNavigateStopChromeRefreshOldIcon
