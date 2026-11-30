/* Copyright (c) 2025 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "components/regional_capabilities/regional_capabilities_service.h"

#include "brave/components/search_engines/brave_prepopulated_engines.h"
#include "build/build_config.h"

#include <components/regional_capabilities/regional_capabilities_service.cc>

namespace regional_capabilities {

TemplateURLPrepopulateData::BravePrepopulatedEngineID
RegionalCapabilitiesService::GetRegionalDefaultEngine() {
#if BUILDFLAG(IS_WIN) || BUILDFLAG(IS_MAC) || BUILDFLAG(IS_LINUX)
  // Desktop profiles without a chosen provider use Luxxle, including profiles
  // initialized with a legacy Brave regional-default version.
  return TemplateURLPrepopulateData::PREPOPULATED_ENGINE_ID_BRAVE;
#else
  return GetDefaultEngine(GetCountryIdInternal(), profile_prefs_.get());
#endif
}

}  // namespace regional_capabilities
