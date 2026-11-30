// Copyright 2026 Luxxle Inc. All rights reserved.
// Stubs for Brave shields functions that need chromium_src overrides.

#include "brave/components/brave_shields/core/browser/brave_shields_utils.h"

#include "brave/components/brave_shields/core/common/pref_names.h"
#include "components/prefs/pref_service.h"

namespace brave_shields {

bool IsDeveloperModeEnabled(PrefService* profile_state) {
  if (!profile_state) {
    return false;
  }
  return profile_state->GetBoolean(prefs::kAdBlockDeveloperMode);
}

}  // namespace brave_shields
