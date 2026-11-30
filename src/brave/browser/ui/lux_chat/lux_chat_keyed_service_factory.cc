/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/lux_chat/lux_chat_keyed_service_factory.h"

#include <memory>

#include "base/no_destructor.h"
#include "brave/browser/ui/lux_chat/lux_chat_keyed_service.h"
#include "chrome/browser/profiles/profile.h"

namespace lux_chat {

// static
LuxChatKeyedServiceFactory* LuxChatKeyedServiceFactory::GetInstance() {
  static base::NoDestructor<LuxChatKeyedServiceFactory> instance;
  return instance.get();
}

// static
LuxChatKeyedService* LuxChatKeyedServiceFactory::GetForProfile(
    Profile* profile) {
  if (!profile) {
    return nullptr;
  }

  return static_cast<LuxChatKeyedService*>(
      GetInstance()->GetServiceForBrowserContext(profile, true));
}

LuxChatKeyedServiceFactory::LuxChatKeyedServiceFactory()
    : ProfileKeyedServiceFactory(
          "LuxChatKeyedService",
          ProfileSelections::Builder()
              .WithRegular(ProfileSelection::kOriginalOnly)
              .Build()) {}

LuxChatKeyedServiceFactory::~LuxChatKeyedServiceFactory() = default;

std::unique_ptr<KeyedService>
LuxChatKeyedServiceFactory::BuildServiceInstanceForBrowserContext(
    content::BrowserContext* context) const {
  return std::make_unique<LuxChatKeyedService>(
      Profile::FromBrowserContext(context));
}

}  // namespace lux_chat
