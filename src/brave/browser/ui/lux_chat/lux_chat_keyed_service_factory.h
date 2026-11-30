/* Copyright (c) 2026 The Luxxle Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_LUX_CHAT_LUX_CHAT_KEYED_SERVICE_FACTORY_H_
#define BRAVE_BROWSER_UI_LUX_CHAT_LUX_CHAT_KEYED_SERVICE_FACTORY_H_

#include <memory>

#include "chrome/browser/profiles/profile_keyed_service_factory.h"

class Profile;

namespace base {
template <typename T>
class NoDestructor;
}  // namespace base

namespace content {
class BrowserContext;
}  // namespace content

namespace lux_chat {

class LuxChatKeyedService;

class LuxChatKeyedServiceFactory : public ProfileKeyedServiceFactory {
 public:
  LuxChatKeyedServiceFactory(const LuxChatKeyedServiceFactory&) = delete;
  LuxChatKeyedServiceFactory& operator=(const LuxChatKeyedServiceFactory&) =
      delete;

  static LuxChatKeyedServiceFactory* GetInstance();
  static LuxChatKeyedService* GetForProfile(Profile* profile);

 private:
  friend base::NoDestructor<LuxChatKeyedServiceFactory>;

  LuxChatKeyedServiceFactory();
  ~LuxChatKeyedServiceFactory() override;

  std::unique_ptr<KeyedService> BuildServiceInstanceForBrowserContext(
      content::BrowserContext* context) const override;
};

}  // namespace lux_chat

#endif  // BRAVE_BROWSER_UI_LUX_CHAT_LUX_CHAT_KEYED_SERVICE_FACTORY_H_
