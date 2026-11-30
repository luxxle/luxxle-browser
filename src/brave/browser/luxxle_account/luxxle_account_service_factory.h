/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_LUXXLE_ACCOUNT_LUXXLE_ACCOUNT_SERVICE_FACTORY_H_
#define BRAVE_BROWSER_LUXXLE_ACCOUNT_LUXXLE_ACCOUNT_SERVICE_FACTORY_H_

#include <memory>

#include "base/no_destructor.h"
#include "chrome/browser/profiles/profile_keyed_service_factory.h"

class KeyedService;
class Profile;

namespace content {
class BrowserContext;
}  // namespace content

namespace luxxle_account {

class LuxxleAccountService;

class LuxxleAccountServiceFactory : public ProfileKeyedServiceFactory {
 public:
  LuxxleAccountServiceFactory(const LuxxleAccountServiceFactory&) = delete;
  LuxxleAccountServiceFactory& operator=(const LuxxleAccountServiceFactory&) =
      delete;

  static LuxxleAccountServiceFactory* GetInstance();
  static LuxxleAccountService* GetForProfile(Profile* profile);

 private:
  friend base::NoDestructor<LuxxleAccountServiceFactory>;

  LuxxleAccountServiceFactory();
  ~LuxxleAccountServiceFactory() override;

  bool ServiceIsCreatedWithBrowserContext() const override;
  bool ServiceIsNULLWhileTesting() const override;

  std::unique_ptr<KeyedService> BuildServiceInstanceForBrowserContext(
      content::BrowserContext* context) const override;
};

}  // namespace luxxle_account

#endif  // BRAVE_BROWSER_LUXXLE_ACCOUNT_LUXXLE_ACCOUNT_SERVICE_FACTORY_H_
