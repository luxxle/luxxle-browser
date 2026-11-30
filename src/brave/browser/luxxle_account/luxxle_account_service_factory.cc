/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/luxxle_account/luxxle_account_service_factory.h"

#include "brave/browser/luxxle_account/luxxle_account_service.h"
#include "chrome/browser/profiles/profile.h"
#include "content/public/browser/browser_context.h"
#include "content/public/browser/storage_partition.h"

namespace luxxle_account {

// static
LuxxleAccountServiceFactory* LuxxleAccountServiceFactory::GetInstance() {
  static base::NoDestructor<LuxxleAccountServiceFactory> instance;
  return instance.get();
}

// static
LuxxleAccountService* LuxxleAccountServiceFactory::GetForProfile(
    Profile* profile) {
  if (!profile) {
    return nullptr;
  }

  return static_cast<LuxxleAccountService*>(
      GetInstance()->GetServiceForBrowserContext(profile, true));
}

LuxxleAccountServiceFactory::LuxxleAccountServiceFactory()
    : ProfileKeyedServiceFactory(
          "LuxxleAccountService",
          ProfileSelections::Builder()
              .WithRegular(ProfileSelection::kOriginalOnly)
              .Build()) {}

LuxxleAccountServiceFactory::~LuxxleAccountServiceFactory() = default;

bool LuxxleAccountServiceFactory::ServiceIsCreatedWithBrowserContext() const {
  return true;
}

bool LuxxleAccountServiceFactory::ServiceIsNULLWhileTesting() const {
  return true;
}

std::unique_ptr<KeyedService>
LuxxleAccountServiceFactory::BuildServiceInstanceForBrowserContext(
    content::BrowserContext* context) const {
  return std::make_unique<LuxxleAccountService>(
      Profile::FromBrowserContext(context),
      context->GetDefaultStoragePartition()
          ->GetURLLoaderFactoryForBrowserProcess());
}

}  // namespace luxxle_account
