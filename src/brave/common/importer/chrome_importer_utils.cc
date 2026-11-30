/* Copyright (c) 2019 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/common/importer/chrome_importer_utils.h"

#include <memory>
#include <optional>
#include <utility>

#include "base/check.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/json/json_file_value_serializer.h"
#include "base/json/json_reader.h"
#include "base/types/expected.h"
#include "base/values.h"
#include "brave/common/importer/importer_constants.h"
#include "components/user_data_importer/common/importer_data_types.h"
#include "components/webdata/common/webdata_constants.h"

#if BUILDFLAG(ENABLE_EXTENSIONS)
#include "extensions/common/extension.h"
#include "extensions/common/manifest.h"
#endif

#if BUILDFLAG(ENABLE_EXTENSIONS)
using extensions::Extension;
using extensions::Manifest;
#endif

namespace {
#if BUILDFLAG(ENABLE_EXTENSIONS)

base::expected<base::DictValue, int> GetChromeExtensionsListFromFile(
    const base::FilePath& preference_path) {
  JSONFileValueDeserializer deserializer(preference_path);
  int error = JSONFileValueDeserializer::JSON_NO_ERROR;
  auto preference = deserializer.Deserialize(&error, nullptr);
  if (!preference) {
    return base::unexpected(error);
  }
  if (!preference->is_dict()) {
    return base::unexpected(base::ValueDeserializer::kErrorCodeInvalidFormat);
  }
  auto* extensions = preference->GetDict().Find("extensions");
  if (!extensions) {
    return base::DictValue();
  }
  if (!extensions->is_dict()) {
    return base::unexpected(base::ValueDeserializer::kErrorCodeInvalidFormat);
  }
  auto* settings = extensions->GetDict().Find("settings");
  if (!settings) {
    return base::DictValue();
  }
  if (!settings->is_dict()) {
    return base::unexpected(base::ValueDeserializer::kErrorCodeInvalidFormat);
  }
  return std::move(settings->GetDict());
}

bool HasImportableExtensions(const base::FilePath& profile_path) {
  const auto extensions = GetImportableChromeExtensionsList(profile_path);
  return extensions && !extensions->empty();
}

std::vector<std::string> GetImportableListFromChromeExtensionsList(
    const base::DictValue& extensions_list) {
  std::vector<std::string> extensions;
  for (const auto [key, value] : extensions_list) {
    if (!value.is_dict()) {
      continue;
    }
    const base::DictValue& dict = value.GetDict();
    // Only import if type is extension, it's came from webstore and it's not
    // installed by default.
    if (dict.FindBool("was_installed_by_default").value_or(true))
      continue;

    const auto state = dict.FindInt("state");
    if (state.has_value()) {
      // If `state` exists, probably it is an old browser version.
      if (state == 0) {
        // explicit `"state": 0` means disabled state
        continue;
      }
    } else if (const auto* disable_reasons = dict.FindList("disable_reasons");
               disable_reasons && !disable_reasons->empty()) {
      // For new browsers an extension is enabled if there is no disable reason.
      continue;
    }

    if (!dict.FindBool("from_webstore").value_or(false)) {
      continue;
    }

    if (auto* manifest_dict = dict.FindDict("manifest")) {
      if (Manifest::GetTypeFromManifestValue(*manifest_dict) ==
          Manifest::Type::kExtension) {
        extensions.push_back(key);
      }
    }
  }

  return extensions;
}

std::optional<base::DictValue> GetChromeExtensionsList(
    const base::FilePath& profile_path) {
  auto list_from_secure_preference = GetChromeExtensionsListFromFile(
      profile_path.AppendASCII(kChromeSecurePreferencesFile));

  auto list_from_preferences = GetChromeExtensionsListFromFile(
      profile_path.AppendASCII(kChromePreferencesFile));
  // Either file may be absent, but ignoring a damaged companion can silently
  // omit extensions. Every present preference file must be readable.
  if ((!list_from_secure_preference &&
       list_from_secure_preference.error() !=
           JSONFileValueDeserializer::JSON_NO_SUCH_FILE) ||
      (!list_from_preferences &&
       list_from_preferences.error() !=
           JSONFileValueDeserializer::JSON_NO_SUCH_FILE)) {
    return std::nullopt;
  }
  if (!list_from_secure_preference) {
    if (!list_from_preferences) {
      return std::nullopt;
    }
    return std::move(*list_from_preferences);
  }
  if (list_from_preferences) {
    list_from_secure_preference->Merge(std::move(*list_from_preferences));
  }
  return std::move(*list_from_secure_preference);
}
#endif

bool HasPaymentMethods(const base::FilePath& payments_path) {
  // We can't import payment from Chrome due to encryption. See
  // https://github.com/brave/brave-browser/issues/55377
  return false;
}

bool IsLastActiveProfile(const std::string& profile,
                         const base::ListValue& last_active_profiles) {
  for (const auto& it : last_active_profiles) {
    if (it.GetString() == profile) {
      return true;
    }
  }
  return false;
}

bool CanImportPasswordsForType(user_data_importer::ImporterType type) {
#if BUILDFLAG(IS_WIN)
  // Windows has no password handler for Chromium-family sources.
  return false;
#elif BUILDFLAG(IS_LINUX)
  return type != user_data_importer::TYPE_CHROME &&
         type != user_data_importer::TYPE_WHALE;
#else
  return type != user_data_importer::TYPE_CHROME;
#endif
}

}  // namespace

base::ListValue GetChromeSourceProfiles(
    const base::FilePath& local_state_path) {
  base::ListValue profiles;
  if (base::PathExists(local_state_path)) {
    std::string local_state_content;
    base::ReadFileToString(local_state_path, &local_state_content);
    std::optional<base::DictValue> local_state_dict =
        base::JSONReader::ReadDict(local_state_content,
                                   base::JSON_PARSE_CHROMIUM_EXTENSIONS);
    if (!local_state_dict)
      return profiles;

    const auto* profile_dict = local_state_dict->FindDict("profile");
    if (profile_dict) {
      const auto* last_active_profiles =
          profile_dict->FindList("last_active_profiles");

      const auto* info_cache = profile_dict->FindDict("info_cache");
      if (info_cache) {
        for (const auto value : *info_cache) {
          const auto* profile = value.second.GetIfDict();
          if (!profile)
            continue;

          auto* name = profile->FindString("name");
          if (!name) {
            continue;
          }
          base::DictValue entry;
          entry.Set("id", value.first);
          entry.Set("name", *name);
          if (last_active_profiles)
            entry.Set("last_active",
                      IsLastActiveProfile(value.first, *last_active_profiles));

          auto* avatar_icon = profile->FindString("avatar_icon");
          if (avatar_icon) {
            entry.Set("avatar_icon", *avatar_icon);
          }
          auto active_time = profile->FindDouble("active_time");
          if (active_time) {
            entry.Set("active_time", *active_time);
          }
          profiles.Append(std::move(entry));
        }
      }
    }
  }
  if (profiles.empty()) {
    base::DictValue entry;
    entry.Set("id", "");
    entry.Set("name", "Default");
    profiles.Append(std::move(entry));
  }
  return profiles;
}

bool ChromeImporterCanImport(const base::FilePath& profile,
                             user_data_importer::ImporterType type,
                             uint16_t* services_supported) {
  DCHECK(services_supported);
  *services_supported = user_data_importer::NONE;

  base::FilePath bookmarks = profile.Append(
      base::FilePath::StringType(FILE_PATH_LITERAL("Bookmarks")));
  if (base::PathExists(bookmarks)) {
    *services_supported |= user_data_importer::FAVORITES;
  }

  base::FilePath history =
      profile.Append(base::FilePath::StringType(FILE_PATH_LITERAL("History")));
  if (base::PathExists(history)) {
    *services_supported |= user_data_importer::HISTORY;
  }

  if (CanImportPasswordsForType(type)) {
    base::FilePath passwords = profile.Append(
        base::FilePath::StringType(FILE_PATH_LITERAL("Login Data")));
    base::FilePath passwords_for_account =
        profile.Append(base::FilePath::StringType(
            FILE_PATH_LITERAL("Login Data For Account")));
    if (base::PathExists(passwords) ||
        base::PathExists(passwords_for_account)) {
      *services_supported |= user_data_importer::PASSWORDS;
    }
  }

  if (HasPaymentMethods(profile.Append(kWebDataFilename)))
    *services_supported |= user_data_importer::PAYMENTS;

#if BUILDFLAG(ENABLE_EXTENSIONS)
  if (HasImportableExtensions(profile))
    *services_supported |= user_data_importer::EXTENSIONS;
#endif

  return *services_supported != user_data_importer::NONE;
}

#if BUILDFLAG(ENABLE_EXTENSIONS)
std::optional<std::vector<std::string>> GetImportableChromeExtensionsList(
    const base::FilePath& profile_path) {
  if (auto extensions = GetChromeExtensionsList(profile_path)) {
    return GetImportableListFromChromeExtensionsList(extensions.value());
  }
  return std::nullopt;
}
#endif
