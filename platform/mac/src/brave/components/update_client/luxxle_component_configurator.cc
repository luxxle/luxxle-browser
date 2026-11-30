// Copyright 2026 The Luxxle Authors. All rights reserved.
// This Source Code Form is subject to the Mozilla Public License, v. 2.0.

#include "brave/components/update_client/luxxle_component_configurator.h"

#include <algorithm>
#include <utility>

#include "base/check.h"
#include "base/functional/callback.h"
#include "base/task/sequenced_task_runner.h"
#include "base/version.h"
#include "brave/components/update_client/luxxle_component_ids.h"
#include "build/build_config.h"
#include "components/update_client/crx_cache.h"
#include "components/update_client/crx_downloader_factory.h"
#include "components/update_client/network.h"
#include "components/update_client/patcher.h"
#include "components/update_client/ping_manager.h"
#include "components/update_client/protocol_handler.h"
#include "components/update_client/unzipper.h"
#include "components/update_client/update_client.h"
#include "url/gurl.h"

namespace update_client {
namespace {

// Only the destination changes. Keep upstream verification, factories, timing,
// privacy serialization and persisted state identical for both routes.
class LuxxleComponentConfigurator final : public Configurator {
 public:
  LuxxleComponentConfigurator(scoped_refptr<Configurator> config, GURL url)
      : config_(std::move(config)), url_(std::move(url)) {
    CHECK(config_);
  }

  base::TimeDelta InitialDelay() const override {
    return config_->InitialDelay();
  }
  base::TimeDelta NextCheckDelay() const override {
    return config_->NextCheckDelay();
  }
  base::TimeDelta OnDemandDelay() const override {
    return config_->OnDemandDelay();
  }
  base::TimeDelta UpdateDelay() const override {
    return config_->UpdateDelay();
  }
  std::vector<GURL> UpdateUrl() const override {
    return {url_};
  }
  std::vector<GURL> PingUrl() const override { return {}; }
  std::string GetProdId() const override { return config_->GetProdId(); }
  base::Version GetBrowserVersion() const override {
    return config_->GetBrowserVersion();
  }
  std::string GetChannel() const override { return config_->GetChannel(); }
  std::string GetLang() const override { return config_->GetLang(); }
  std::string GetOSLongName() const override {
    return config_->GetOSLongName();
  }
  std::string GetDeviceFormFactor() const override {
    return config_->GetDeviceFormFactor();
  }
  base::flat_map<std::string, std::string> ExtraRequestParams() const override {
    return config_->ExtraRequestParams();
  }
  std::string GetDownloadPreference() const override {
    return config_->GetDownloadPreference();
  }
  scoped_refptr<NetworkFetcherFactory> GetNetworkFetcherFactory() override {
    return config_->GetNetworkFetcherFactory();
  }
  scoped_refptr<CrxDownloaderFactory> GetCrxDownloaderFactory() override {
    return config_->GetCrxDownloaderFactory();
  }
  scoped_refptr<UnzipperFactory> GetUnzipperFactory() override {
    return config_->GetUnzipperFactory();
  }
  scoped_refptr<PatcherFactory> GetPatcherFactory() override {
    return config_->GetPatcherFactory();
  }
  bool EnabledBackgroundDownloader() const override {
    return config_->EnabledBackgroundDownloader();
  }
  bool EnabledCupSigning() const override {
    return config_->EnabledCupSigning();
  }
  PrefService* GetPrefService() const override {
    return config_->GetPrefService();
  }
  PersistedData* GetPersistedData() const override {
    return config_->GetPersistedData();
  }
  bool IsPerUserInstall() const override { return config_->IsPerUserInstall(); }
  std::unique_ptr<ProtocolHandlerFactory> GetProtocolHandlerFactory()
      const override {
    return config_->GetProtocolHandlerFactory();
  }
  std::optional<bool> IsMachineExternallyManaged() const override {
    return config_->IsMachineExternallyManaged();
  }
  UpdaterStateProvider GetUpdaterStateProvider() const override {
    return config_->GetUpdaterStateProvider();
  }
  scoped_refptr<CrxCache> GetCrxCache() const override {
    return config_->GetCrxCache();
  }
#if BUILDFLAG(CHROME_FOR_TESTING)
  std::vector<std::string> GetRequiredComponents() const override {
    return config_->GetRequiredComponents();
  }
#endif
  bool IsConnectionMetered() const override {
    return config_->IsConnectionMetered();
  }

 private:
  ~LuxxleComponentConfigurator() override = default;
  const scoped_refptr<Configurator> config_;
  const GURL url_;
};

class LuxxleComponentPingManager final : public PingManager {
 public:
  explicit LuxxleComponentPingManager(scoped_refptr<Configurator> config)
      : PingManager(std::move(config)) {}

  void SendPing(const std::string& session_id,
                const CrxComponent& component,
                std::vector<base::DictValue> events,
                base::OnceClosure callback) override {
    if (IsLuxxleHostedComponentId(component.app_id) ||
        IsMacChromiumSecurityComponent(component.app_id)) {
      base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
          FROM_HERE, std::move(callback));
      return;
    }
    PingManager::SendPing(session_id, component, std::move(events),
                          std::move(callback));
  }

 private:
  ~LuxxleComponentPingManager() override = default;
};

}  // namespace

bool IsMacChromiumSecurityComponent(std::string_view id) {
#if BUILDFLAG(IS_MAC)
  return id == "hfnkpimlhhgieaddgfemjhofmfblmnib" ||
         id == "khaoiebndkojlmppeemjhbpbandiljpe";
#else
  return false;
#endif
}

bool IsLuxxleComponentId(std::string_view id) {
#if BUILDFLAG(IS_WIN) || BUILDFLAG(IS_MAC)
  return std::ranges::contains(kLuxxleComponentIds, id);
#else
  return false;
#endif
}

bool IsLuxxleHostedComponentId(std::string_view id) {
#if BUILDFLAG(IS_WIN)
  // Original Chromium packages are mirrored unchanged, not Luxxle-signed.
  return IsLuxxleComponentId(id) ||
         id == "hfnkpimlhhgieaddgfemjhofmfblmnib" ||
         id == "khaoiebndkojlmppeemjhbpbandiljpe";
#else
  return IsLuxxleComponentId(id);
#endif
}

scoped_refptr<Configurator> ForMacChromiumSecurityUpdates(
    scoped_refptr<Configurator> config) {
  return base::MakeRefCounted<LuxxleComponentConfigurator>(
      std::move(config), GURL(kChromiumSecurityUpdateUrl));
}

scoped_refptr<Configurator> ForLuxxleComponentUpdates(
    scoped_refptr<Configurator> config) {
  return base::MakeRefCounted<LuxxleComponentConfigurator>(
      std::move(config), GURL("https://go-updater.luxxle.com/extensions"));
}

scoped_refptr<PingManager> CreateLuxxleComponentPingManager(
    scoped_refptr<Configurator> config) {
  return base::MakeRefCounted<LuxxleComponentPingManager>(std::move(config));
}

}  // namespace update_client
