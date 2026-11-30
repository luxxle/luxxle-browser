// Copyright 2026 The Luxxle Authors. All rights reserved.
// This Source Code Form is subject to the Mozilla Public License, v. 2.0.

#include "brave/components/update_client/luxxle_component_configurator.h"

#include "base/functional/bind.h"
#include "base/test/bind.h"
#include "base/test/task_environment.h"
#include "base/test/test_future.h"
#include "base/version.h"
#include "brave/components/update_client/luxxle_component_ids.h"
#include "build/build_config.h"
#include "components/update_client/ping_manager.h"
#include "components/update_client/test_configurator.h"
#include "components/update_client/update_client.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "url/gurl.h"

namespace update_client {

TEST(LuxxleComponentConfiguratorTest, ExactOwnedIdsOnly) {
  for (const auto id : kLuxxleComponentIds) {
    EXPECT_EQ(IsLuxxleComponentId(id), BUILDFLAG(IS_WIN) || BUILDFLAG(IS_MAC));
    EXPECT_FALSE(IsLuxxleComponentId(std::string(id) + "a"));
  }
  EXPECT_FALSE(IsLuxxleComponentId(""));
  EXPECT_FALSE(IsLuxxleComponentId("mfddibmblmbccpadfndgakiopmmhebop"));
  EXPECT_FALSE(IsLuxxleComponentId("gkboaolpopklhgplhaaiboijnklogmbc"));
  EXPECT_FALSE(IsLuxxleComponentId("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"));
}

TEST(LuxxleComponentConfiguratorTest, IsolatesEndpointWithoutChangingSecurity) {
  base::test::TaskEnvironment task_environment;
  auto upstream = base::MakeRefCounted<TestConfigurator>(nullptr);
  const std::vector<GURL> upstream_urls = {
      GURL("https://go-updater.brave.com/extensions")};
  upstream->SetUpdateCheckUrls(upstream_urls);
  auto luxxle = ForLuxxleComponentUpdates(upstream);
  EXPECT_EQ(
      luxxle->UpdateUrl(),
      std::vector<GURL>({GURL("https://go-updater.luxxle.com/extensions")}));
  EXPECT_EQ(upstream->UpdateUrl(), upstream_urls);
  EXPECT_TRUE(luxxle->PingUrl().empty());
  for (const bool enabled : {false, true}) {
    upstream->SetEnabledCupSigning(enabled);
    EXPECT_EQ(luxxle->EnabledCupSigning(), enabled);
  }
  EXPECT_EQ(luxxle->GetPersistedData(), upstream->GetPersistedData());
  EXPECT_EQ(luxxle->GetBrowserVersion(), upstream->GetBrowserVersion());
  EXPECT_EQ(luxxle->GetDeviceFormFactor(), upstream->GetDeviceFormFactor());
  EXPECT_EQ(luxxle->OnDemandDelay(), upstream->OnDemandDelay());
  EXPECT_EQ(luxxle->EnabledBackgroundDownloader(),
            upstream->EnabledBackgroundDownloader());
  upstream->SetIsNetworkConnectionMetered(true);
  EXPECT_TRUE(luxxle->IsConnectionMetered());
  task_environment.RunUntilIdle();
}

TEST(LuxxleComponentConfiguratorTest, HostsOnlyTwoOriginalSecurityComponents) {
  for (const auto id : kLuxxleComponentIds) {
    EXPECT_EQ(IsLuxxleHostedComponentId(id), BUILDFLAG(IS_WIN) || BUILDFLAG(IS_MAC));
  }
  for (const auto* id : {"hfnkpimlhhgieaddgfemjhofmfblmnib",
                         "khaoiebndkojlmppeemjhbpbandiljpe"}) {
    EXPECT_EQ(IsLuxxleHostedComponentId(id), BUILDFLAG(IS_WIN));
    EXPECT_EQ(IsMacChromiumSecurityComponent(id), BUILDFLAG(IS_MAC));
    EXPECT_FALSE(IsLuxxleComponentId(id));
    EXPECT_FALSE(IsLuxxleHostedComponentId(std::string(id) + "a"));
  }
  for (const auto* id : {"", "mfddibmblmbccpadfndgakiopmmhebop",
                         "gkboaolpopklhgplhaaiboijnklogmbc",
                         "efniojlnjndmcbiieegkicadnoecjjef",
                         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"}) {
    EXPECT_FALSE(IsLuxxleHostedComponentId(id));
  }
}

#if BUILDFLAG(IS_WIN)
TEST(LuxxleComponentConfiguratorTest, SuppressesHostedPingsOnly) {
  base::test::TaskEnvironment task_environment;
  auto config = base::MakeRefCounted<TestConfigurator>(nullptr);
  auto manager = CreateLuxxleComponentPingManager(config);
  const auto url = config->PingUrl().front();
  config->test_url_loader_factory()->AddResponse(url.spec(), "{}");
  bool sent = false;
  config->test_url_loader_factory()->SetInterceptor(base::BindLambdaForTesting(
      [&sent](const network::ResourceRequest&) { sent = true; }));
  for (const auto* id : {"cbgkkdinkkcicmkiapflamclhiobkiga",
                         "hfnkpimlhhgieaddgfemjhofmfblmnib",
                         "khaoiebndkojlmppeemjhbpbandiljpe",
                         "gkboaolpopklhgplhaaiboijnklogmbc"}) {
    sent = false;
    CrxComponent component;
    component.app_id = id;
    component.version = base::Version("1.0.0.1");
    std::vector<base::DictValue> events;
    base::DictValue event;
    event.Set("eventtype", 3);
    events.push_back(std::move(event));
    base::test::TestFuture<void> done;
    manager->SendPing("{92d23561-7588-4a21-b9d3-9c8444baf592}", component,
                      std::move(events), done.GetCallback());
    ASSERT_TRUE(done.Wait());
    EXPECT_EQ(sent, !IsLuxxleHostedComponentId(id));
  }
  task_environment.RunUntilIdle();
}
#endif

}  // namespace update_client
