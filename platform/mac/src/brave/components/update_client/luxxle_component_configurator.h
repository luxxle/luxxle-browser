// Copyright 2026 The Luxxle Authors. All rights reserved.
// This Source Code Form is subject to the Mozilla Public License, v. 2.0.

#ifndef BRAVE_COMPONENTS_UPDATE_CLIENT_LUXXLE_COMPONENT_CONFIGURATOR_H_
#define BRAVE_COMPONENTS_UPDATE_CLIENT_LUXXLE_COMPONENT_CONFIGURATOR_H_

#include <string_view>

#include "components/update_client/configurator.h"

namespace update_client {

class PingManager;

inline constexpr char kChromiumSecurityUpdateUrl[] =
    "https://update.googleapis.com/service/update2/json";
bool IsMacChromiumSecurityComponent(std::string_view id);
scoped_refptr<Configurator> ForMacChromiumSecurityUpdates(
    scoped_refptr<Configurator> config);

bool IsLuxxleComponentId(std::string_view id);
bool IsLuxxleHostedComponentId(std::string_view id);
scoped_refptr<Configurator> ForLuxxleComponentUpdates(
    scoped_refptr<Configurator> config);
scoped_refptr<PingManager> CreateLuxxleComponentPingManager(
    scoped_refptr<Configurator> config);

}  // namespace update_client

#endif  // BRAVE_COMPONENTS_UPDATE_CLIENT_LUXXLE_COMPONENT_CONFIGURATOR_H_
