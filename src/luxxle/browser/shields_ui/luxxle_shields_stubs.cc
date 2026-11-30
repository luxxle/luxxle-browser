// Copyright 2026 Luxxle Inc. All rights reserved.
// Stubs for Brave dependencies that we don't need for the shields UI panel.

#include <memory>
#include <string>
#include <vector>

#include "base/no_destructor.h"
#include "brave/browser/brave_browser_process.h"
#include "brave/components/constants/pref_names.h"
#include "brave/components/brave_shields/core/common/pref_names.h"
#include "components/pref_registry/pref_registry_syncable.h"
#include "brave/browser/brave_shields/brave_shields_settings_service_factory.h"
#include "brave/browser/ephemeral_storage/ephemeral_storage_service_factory.h"
#include "brave/browser/ui/brave_browser_window.h"
#include "brave/browser/ui/webui/webcompat_reporter/webcompat_reporter_dialog.h"
#include "brave/components/brave_shields/core/browser/brave_shields_p3a.h"
#include "brave/components/brave_shields/core/browser/brave_shields_settings_service.h"
#include "chrome/browser/content_settings/host_content_settings_map_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "components/content_settings/core/browser/host_content_settings_map.h"
#include "components/keyed_service/content/browser_context_dependency_manager.h"
#include "content/public/browser/web_contents.h"
#include "luxxle/browser/luxxle_adblock_globals.h"
#include "ui/gfx/geometry/rect.h"

// =============================================================================
// BraveShieldsSettingsServiceFactory
// =============================================================================

// static
BraveShieldsSettingsServiceFactory*
BraveShieldsSettingsServiceFactory::GetInstance() {
  static base::NoDestructor<BraveShieldsSettingsServiceFactory> instance;
  return instance.get();
}

// static
brave_shields::BraveShieldsSettingsService*
BraveShieldsSettingsServiceFactory::GetForProfile(Profile* profile) {
  return static_cast<brave_shields::BraveShieldsSettingsService*>(
      GetInstance()->GetServiceForBrowserContext(profile, true));
}

BraveShieldsSettingsServiceFactory::BraveShieldsSettingsServiceFactory()
    : ProfileKeyedServiceFactory("BraveShieldsSettingsService") {}

BraveShieldsSettingsServiceFactory::~BraveShieldsSettingsServiceFactory() =
    default;

std::unique_ptr<KeyedService>
BraveShieldsSettingsServiceFactory::BuildServiceInstanceForBrowserContext(
    content::BrowserContext* context) const {
  auto* profile = Profile::FromBrowserContext(context);
  auto* map = HostContentSettingsMapFactory::GetForProfile(profile);
  return std::make_unique<brave_shields::BraveShieldsSettingsService>(
      *map, nullptr, profile->GetPrefs());
}

// =============================================================================
// EphemeralStorageServiceFactory — returns nullptr (feature not needed)
// NOTE: This class is NOT in the ephemeral_storage namespace.
// =============================================================================

// static
EphemeralStorageServiceFactory*
EphemeralStorageServiceFactory::GetInstance() {
  static base::NoDestructor<EphemeralStorageServiceFactory> instance;
  return instance.get();
}

// static
ephemeral_storage::EphemeralStorageService*
EphemeralStorageServiceFactory::GetForContext(
    content::BrowserContext* context) {
  return nullptr;  // Luxxle: ephemeral storage not supported yet
}

EphemeralStorageServiceFactory::EphemeralStorageServiceFactory()
    : BrowserContextKeyedServiceFactory(
          "EphemeralStorageService",
          BrowserContextDependencyManager::GetInstance()) {}

EphemeralStorageServiceFactory::~EphemeralStorageServiceFactory() = default;

void EphemeralStorageServiceFactory::RegisterProfilePrefs(
    user_prefs::PrefRegistrySyncable* registry) {}

std::unique_ptr<KeyedService>
EphemeralStorageServiceFactory::BuildServiceInstanceForBrowserContext(
    content::BrowserContext* context) const {
  return nullptr;
}

content::BrowserContext*
EphemeralStorageServiceFactory::GetBrowserContextToUse(
    content::BrowserContext* context) const {
  return context;
}

bool EphemeralStorageServiceFactory::ServiceIsCreatedWithBrowserContext()
    const {
  return false;
}

// =============================================================================
// BraveShieldsWebContentsObserver — stub methods
// FromWebContents comes from WebContentsUserData and returns nullptr since we
// never create the observer. But the linker needs the method implementations.
// =============================================================================

#include "brave/browser/brave_shields/brave_shields_web_contents_observer.h"
#include "brave/components/ephemeral_storage/ephemeral_storage_service.h"

void brave_shields::BraveShieldsWebContentsObserver::BlockAllowedScripts(
    const std::vector<std::string>& origins) {}

void brave_shields::BraveShieldsWebContentsObserver::AllowScriptsOnce(
    const std::vector<std::string>& origins) {}

// =============================================================================
// EphemeralStorageService::CleanupTLDFirstPartyStorage — stub
// =============================================================================

namespace ephemeral_storage {

void EphemeralStorageService::CleanupTLDFirstPartyStorage(
    const GURL& url,
    const content::StoragePartitionConfig& storage_partition_config,
    bool enforced) {}

}  // namespace ephemeral_storage

// =============================================================================
// BraveBrowserWindow — stub for GetShieldsBubbleRect
// Cannot instantiate directly (abstract), so return nullptr.
// The shields_panel_handler.cc checks for nullptr from From().
// =============================================================================

// static
BraveBrowserWindow* BraveBrowserWindow::From(BrowserWindow* window) {
  return nullptr;
}

gfx::Rect BraveBrowserWindow::GetShieldsBubbleRect() {
  return gfx::Rect();
}

bool BraveBrowserWindow::IsInTabDragging() const {
  return false;
}

// =============================================================================
// BraveBrowserProcess
// =============================================================================

BraveBrowserProcess::BraveBrowserProcess() = default;
BraveBrowserProcess::~BraveBrowserProcess() = default;

class LuxxleBraveBrowserProcessImpl : public BraveBrowserProcess {
 public:
  void StartBraveServices() override {}
  brave_shields::AdBlockService* ad_block_service() override {
    return luxxle::GetAdBlockService();
  }
  https_upgrade_exceptions::HttpsUpgradeExceptionsService*
  https_upgrade_exceptions_service() override {
    return nullptr;
  }
  debounce::DebounceComponentInstaller*
  debounce_component_installer() override {
    return nullptr;
  }
#if BUILDFLAG(ENABLE_REQUEST_OTR)
  request_otr::RequestOTRComponentInstallerPolicy*
  request_otr_component_installer() override {
    return nullptr;
  }
#endif
  brave::URLSanitizerComponentInstaller*
  URLSanitizerComponentInstaller() override {
    return nullptr;
  }
  brave_component_updater::LocalDataFilesService*
  local_data_files_service() override {
    return nullptr;
  }
#if BUILDFLAG(ENABLE_TOR)
  tor::BraveTorClientUpdater* tor_client_updater() override { return nullptr; }
  tor::BraveTorPluggableTransportUpdater*
  tor_pluggable_transport_updater() override {
    return nullptr;
  }
#endif
  p3a::P3AService* p3a_service() override { return nullptr; }
  brave::BraveReferralsService* brave_referrals_service() override {
    return nullptr;
  }
  brave_stats::BraveStatsUpdater* brave_stats_updater() override {
    return nullptr;
  }
#if BUILDFLAG(ENABLE_BRAVE_ADS)
  brave_ads::BraveStatsHelper* ads_brave_stats_helper() override {
    return nullptr;
  }
  brave_ads::ResourceComponent* resource_component() override {
    return nullptr;
  }
#endif
  ntp_background_images::NTPBackgroundImagesService*
  ntp_background_images_service() override {
    return nullptr;
  }
#if BUILDFLAG(ENABLE_SPEEDREADER)
  speedreader::SpeedreaderRewriterService*
  speedreader_rewriter_service() override {
    return nullptr;
  }
#endif
#if BUILDFLAG(ENABLE_BRAVE_VPN)
  brave_vpn::BraveVPNConnectionManager*
  brave_vpn_connection_manager() override {
    return nullptr;
  }
#endif
  misc_metrics::ProcessMiscMetrics* process_misc_metrics() override {
    return nullptr;
  }
};

BraveBrowserProcess* g_brave_browser_process = nullptr;

namespace {

void InitBraveBrowserProcess() {
  static base::NoDestructor<LuxxleBraveBrowserProcessImpl> instance;
  g_brave_browser_process = instance.get();
}

// Use a static initializer to set up g_brave_browser_process
struct BraveBrowserProcessInitializer {
  BraveBrowserProcessInitializer() { InitBraveBrowserProcess(); }
};

BraveBrowserProcessInitializer g_initializer;

}  // namespace

// =============================================================================
// P3A telemetry stubs — all no-ops
// =============================================================================

namespace brave_shields {

void MaybeRecordShieldsUsageP3A(ShieldsIconUsage usage,
                                 PrefService* local_state) {}
void RecordShieldsAdsSetting(ControlType setting) {}
void RecordShieldsFingerprintSetting(ControlType setting) {}
void RecordForgetFirstPartySetting(HostContentSettingsMap* map) {}
void RecordShieldsDomainSettingCounts(PrefService* profile_prefs,
                                      bool is_fingerprint,
                                      ControlType global_setting) {}
void RecordShieldsDomainSettingCountsWithChange(PrefService* profile_prefs,
                                                bool is_fingerprint,
                                                ControlType global_setting,
                                                ControlType* prev_setting,
                                                ControlType new_setting) {}
void RegisterShieldsP3ALocalPrefs(PrefRegistrySimple* local_state) {}
void RegisterShieldsP3AProfilePrefs(PrefRegistrySimple* registry) {}
void RegisterShieldsP3AProfilePrefsForMigration(PrefRegistrySimple* registry) {}
void MigrateObsoleteProfilePrefs(PrefService* profile_prefs) {}
void MaybeRecordInitialShieldsSettings(PrefService* profile_prefs,
                                        HostContentSettingsMap* map,
                                        ControlType cosmetic_filtering,
                                        ControlType fingerprinting) {}

}  // namespace brave_shields

// =============================================================================
// Locale utils stubs
// =============================================================================

namespace brave_shields {

std::string GetLanguageCodeFromLocale(const std::string& locale) {
  return locale.substr(0, 2);
}

bool IsAdblockOnlyModeSupportedForLocale(const std::string& locale) {
  return false;
}

void ManageAdBlockOnlyModeByLocale(PrefService* local_state,
                                    const std::string& locale) {}

}  // namespace brave_shields

// =============================================================================
// Webcompat reporter dialog stub
// =============================================================================

namespace webcompat_reporter {

void OpenReporterDialog(content::WebContents* initiator,
                        webcompat_reporter::UISource source) {}

}  // namespace webcompat_reporter
