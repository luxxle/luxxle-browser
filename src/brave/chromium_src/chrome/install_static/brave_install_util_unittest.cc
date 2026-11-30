/* Copyright (c) 2018 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include <objbase.h>

#include <tuple>

#include "base/compiler_specific.h"
#include "base/stl_util.h"
#include "base/test/test_reg_util_win.h"
#include "chrome/chrome_elf/nt_registry/nt_registry.h"
#include "chrome/install_static/install_details.h"
#include "chrome/install_static/install_modes.h"
#include "chrome/install_static/install_util.h"
#include "chrome/install_static/test/scoped_install_details.h"
#include "components/version_info/channel.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"

using ::testing::ElementsAre;
using ::testing::Eq;
using ::testing::Optional;
using ::testing::StrCaseEq;
using version_info::Channel;

namespace install_static {

TEST(InstallStaticTest, GetCommandLineSwitchTestTest) {
  // Simple case with one switch.
  std::optional<std::wstring> opt =
      GetCommandLineSwitch(L"c:\\temp\\bleh.exe --type=bar", L"type");
  EXPECT_THAT(opt, Optional(std::wstring(L"bar")));

  // Multiple switches with trailing spaces between them.
  opt = GetCommandLineSwitch(L"c:\\temp\\bleh.exe --type=bar  --abc=def bleh",
                             L"abc");
  EXPECT_THAT(opt, Optional(std::wstring(L"def")));

  // Multiple switches with trailing spaces and tabs between them.
  opt = GetCommandLineSwitch(
      L"c:\\temp\\bleh.exe --type=bar \t\t\t --abc=def bleh", L"abc");
  EXPECT_THAT(opt, Optional(std::wstring(L"def")));

  // Non existent switch.
  opt = GetCommandLineSwitch(L"c:\\temp\\bleh.exe --foo=bar  --abc=def bleh",
                             L"type");
  EXPECT_THAT(opt, std::nullopt);

  // Non existent switch.
  opt = GetCommandLineSwitch(L"c:\\temp\\bleh.exe", L"type");
  EXPECT_THAT(opt, std::nullopt);

  // Non existent switch.
  opt = GetCommandLineSwitch(L"c:\\temp\\bleh.exe type=bar", L"type");
  EXPECT_THAT(opt, std::nullopt);

  // Trailing spaces after the switch.
  opt =
      GetCommandLineSwitch(L"c:\\temp\\bleh.exe --type=bar      \t\t", L"type");
  EXPECT_THAT(opt, Optional(std::wstring(L"bar")));

  // Multiple switches with trailing spaces and tabs between them.
  opt = GetCommandLineSwitch(
      L"c:\\temp\\bleh.exe --type=bar      \t\t --foo=bleh", L"foo");
  EXPECT_THAT(opt, Optional(std::wstring(L"bleh")));

  // Nothing after a switch.
  opt = GetCommandLineSwitch(L"c:\\temp\\bleh.exe --type=", L"type");
  EXPECT_THAT(opt, Optional(std::wstring()));

  // Whitespace after a switch.
  opt = GetCommandLineSwitch(L"c:\\temp\\bleh.exe --type= ", L"type");
  EXPECT_THAT(opt, Optional(std::wstring()));

  // Just tabs after a switch.
  opt = GetCommandLineSwitch(L"c:\\temp\\bleh.exe --type=\t\t\t", L"type");
  EXPECT_THAT(opt, Optional(std::wstring()));
}

TEST(InstallStaticTest, SpacesAndQuotesInCommandLineArguments) {
  std::vector<std::wstring> tokenized;

  tokenized = TokenizeCommandLineToArray(L"\"C:\\a\\b.exe\"");
  ASSERT_EQ(1u, tokenized.size());
  EXPECT_EQ(L"C:\\a\\b.exe", tokenized[0]);

  tokenized = TokenizeCommandLineToArray(L"x.exe");
  ASSERT_EQ(1u, tokenized.size());
  EXPECT_EQ(L"x.exe", tokenized[0]);

  tokenized = TokenizeCommandLineToArray(L"\"c:\\with space\\something.exe\"");
  ASSERT_EQ(1u, tokenized.size());
  EXPECT_EQ(L"c:\\with space\\something.exe", tokenized[0]);

  tokenized = TokenizeCommandLineToArray(L"\"C:\\a\\b.exe\" arg");
  ASSERT_EQ(2u, tokenized.size());
  EXPECT_EQ(L"C:\\a\\b.exe", tokenized[0]);
  EXPECT_EQ(L"arg", tokenized[1]);

  tokenized = TokenizeCommandLineToArray(L"\"C:\\with space\\b.exe\" \"arg\"");
  ASSERT_EQ(2u, tokenized.size());
  EXPECT_EQ(L"C:\\with space\\b.exe", tokenized[0]);
  EXPECT_EQ(L"arg", tokenized[1]);

  tokenized = TokenizeCommandLineToArray(L"\"C:\\a\\b.exe\" c:\\tmp\\");
  ASSERT_EQ(2u, tokenized.size());
  EXPECT_EQ(L"C:\\a\\b.exe", tokenized[0]);
  EXPECT_EQ(L"c:\\tmp\\", tokenized[1]);

  tokenized =
      TokenizeCommandLineToArray(L"\"C:\\a\\b.exe\" \"c:\\some file path\\\"");
  ASSERT_EQ(2u, tokenized.size());
  EXPECT_EQ(L"C:\\a\\b.exe", tokenized[0]);
  EXPECT_EQ(L"c:\\some file path\"", tokenized[1]);

  tokenized = TokenizeCommandLineToArray(
      L"\"C:\\with space\\b.exe\" \\\\x\\\\ \\\\y\\\\");
  ASSERT_EQ(3u, tokenized.size());
  EXPECT_EQ(L"C:\\with space\\b.exe", tokenized[0]);
  EXPECT_EQ(L"\\\\x\\\\", tokenized[1]);
  EXPECT_EQ(L"\\\\y\\\\", tokenized[2]);

  tokenized = TokenizeCommandLineToArray(
      L"\"C:\\with space\\b.exe\" \"\\\\space quoted\\\\\"");
  ASSERT_EQ(2u, tokenized.size());
  EXPECT_EQ(L"C:\\with space\\b.exe", tokenized[0]);
  EXPECT_EQ(L"\\\\space quoted\\", tokenized[1]);

  tokenized = TokenizeCommandLineToArray(
      L"\"C:\\with space\\b.exe\" --stuff    -x -Y   \"c:\\some thing\\\"    "
      L"weewaa    ");
  ASSERT_EQ(5u, tokenized.size());
  EXPECT_EQ(L"C:\\with space\\b.exe", tokenized[0]);
  EXPECT_EQ(L"--stuff", tokenized[1]);
  EXPECT_EQ(L"-x", tokenized[2]);
  EXPECT_EQ(L"-Y", tokenized[3]);
  EXPECT_EQ(L"c:\\some thing\"    weewaa    ", tokenized[4]);

  tokenized = TokenizeCommandLineToArray(
      L"\"C:\\with space\\b.exe\" --stuff=\"d:\\stuff and things\"");
  EXPECT_EQ(2u, tokenized.size());
  EXPECT_EQ(L"C:\\with space\\b.exe", tokenized[0]);
  EXPECT_EQ(L"--stuff=d:\\stuff and things", tokenized[1]);

  tokenized =
      TokenizeCommandLineToArray(L"\"C:\\with space\\b.exe\" \\\\\\\"\"");
  EXPECT_EQ(2u, tokenized.size());
  EXPECT_EQ(L"C:\\with space\\b.exe", tokenized[0]);
  EXPECT_EQ(L"\\\"", tokenized[1]);
}

// Test cases from
// https://blogs.msdn.microsoft.com/oldnewthing/20100917-00/?p=12833.
TEST(InstallStaticTest, SpacesAndQuotesOldNewThing) {
  std::vector<std::wstring> tokenized;

  tokenized = TokenizeCommandLineToArray(L"program.exe \"hello there.txt\"");
  ASSERT_EQ(2u, tokenized.size());
  EXPECT_EQ(L"program.exe", tokenized[0]);
  EXPECT_EQ(L"hello there.txt", tokenized[1]);

  tokenized =
      TokenizeCommandLineToArray(L"program.exe \"C:\\Hello there.txt\"");
  ASSERT_EQ(2u, tokenized.size());
  EXPECT_EQ(L"program.exe", tokenized[0]);
  EXPECT_EQ(L"C:\\Hello there.txt", tokenized[1]);

  tokenized = TokenizeCommandLineToArray(L"program.exe \"hello\\\"there\"");
  ASSERT_EQ(2u, tokenized.size());
  EXPECT_EQ(L"program.exe", tokenized[0]);
  EXPECT_EQ(L"hello\"there", tokenized[1]);

  tokenized = TokenizeCommandLineToArray(L"program.exe \"hello\\\\\"");
  ASSERT_EQ(2u, tokenized.size());
  EXPECT_EQ(L"program.exe", tokenized[0]);
  EXPECT_EQ(L"hello\\", tokenized[1]);
}

// Test cases from
// http://www.windowsinspired.com/how-a-windows-programs-splits-its-command-line-into-individual-arguments/.
// These are mostly about the special handling of argv[0], which uses different
// quoting than the rest of the arguments.
TEST(InstallStaticTest, SpacesAndQuotesWindowsInspired) {
  std::vector<std::wstring> tokenized;

  tokenized = TokenizeCommandLineToArray(
      L"\"They said \"you can't do this!\", didn't they?\"");
  ASSERT_EQ(5u, tokenized.size());
  EXPECT_EQ(L"They said ", tokenized[0]);
  EXPECT_EQ(L"you", tokenized[1]);
  EXPECT_EQ(L"can't", tokenized[2]);
  EXPECT_EQ(L"do", tokenized[3]);
  EXPECT_EQ(L"this!, didn't they?", tokenized[4]);

  tokenized = TokenizeCommandLineToArray(
      L"test.exe \"c:\\Path With Spaces\\Ending In Backslash\\\" Arg2 Arg3");
  ASSERT_EQ(2u, tokenized.size());
  EXPECT_EQ(L"test.exe", tokenized[0]);
  EXPECT_EQ(L"c:\\Path With Spaces\\Ending In Backslash\" Arg2 Arg3",
            tokenized[1]);

  tokenized = TokenizeCommandLineToArray(
      L"FinalProgram.exe \"first second \"\"embedded quote\"\" third\"");
  ASSERT_EQ(4u, tokenized.size());
  EXPECT_EQ(L"FinalProgram.exe", tokenized[0]);
  EXPECT_EQ(L"first second \"embedded", tokenized[1]);
  EXPECT_EQ(L"quote", tokenized[2]);
  EXPECT_EQ(L"third", tokenized[3]);

  tokenized = TokenizeCommandLineToArray(
      L"\"F\"i\"r\"s\"t S\"e\"c\"o\"n\"d\" T\"h\"i\"r\"d\"");
  ASSERT_EQ(2u, tokenized.size());
  EXPECT_EQ(L"F", tokenized[0]);
  EXPECT_EQ(L"irst Second Third", tokenized[1]);

  tokenized = TokenizeCommandLineToArray(L"F\"\"ir\"s\"\"t \\\"Second Third\"");
  ASSERT_EQ(3u, tokenized.size());
  EXPECT_EQ(L"F\"\"ir\"s\"\"t", tokenized[0]);
  EXPECT_EQ(L"\"Second", tokenized[1]);
  EXPECT_EQ(L"Third", tokenized[2]);

  tokenized = TokenizeCommandLineToArray(L"  Something Else");
  ASSERT_EQ(3u, tokenized.size());
  EXPECT_EQ(L"", tokenized[0]);
  EXPECT_EQ(L"Something", tokenized[1]);
  EXPECT_EQ(L"Else", tokenized[2]);

  tokenized = TokenizeCommandLineToArray(L" Something Else");
  ASSERT_EQ(3u, tokenized.size());
  EXPECT_EQ(L"", tokenized[0]);
  EXPECT_EQ(L"Something", tokenized[1]);
  EXPECT_EQ(L"Else", tokenized[2]);

  tokenized = TokenizeCommandLineToArray(L"\"123 456\tabc\\def\"ghi");
  ASSERT_EQ(2u, tokenized.size());
  EXPECT_EQ(L"123 456\tabc\\def", tokenized[0]);
  EXPECT_EQ(L"ghi", tokenized[1]);

  tokenized = TokenizeCommandLineToArray(L"123\"456\"\tabc");
  ASSERT_EQ(2u, tokenized.size());
  EXPECT_EQ(L"123\"456\"", tokenized[0]);
  EXPECT_EQ(L"abc", tokenized[1]);
}

TEST(InstallStaticTest, BrowserProcessTest) {
  EXPECT_FALSE(IsProcessTypeInitialized());
  InitializeProcessType();
  EXPECT_TRUE(IsBrowserProcess());
}

class InstallStaticUtilTest
    : public ::testing::TestWithParam<
          std::tuple<InstallConstantIndex, const char*>> {
 public:
  InstallStaticUtilTest(const InstallStaticUtilTest&) = delete;
  InstallStaticUtilTest& operator=(const InstallStaticUtilTest&) = delete;

 protected:
  InstallStaticUtilTest()
      : system_level_(std::string(std::get<1>(GetParam())) != "user"),
        scoped_install_details_(system_level_, std::get<0>(GetParam())),
        mode_(&InstallDetails::Get().mode()),
        root_key_(system_level_ ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER),
        nt_root_key_(system_level_ ? nt::HKLM : nt::HKCU) {}

  void SetUp() override {
    ASSERT_TRUE(!system_level_ || mode_->supports_system_level);
    std::wstring path;
    ASSERT_NO_FATAL_FAILURE(
        override_manager_.OverrideRegistry(root_key_, &path));
    nt::SetTestingOverride(nt_root_key_, path);
  }

  void TearDown() override {
    nt::SetTestingOverride(nt_root_key_, std::wstring());
  }

  bool system_level() const { return system_level_; }

  const wchar_t* default_channel() const { return mode_->default_channel_name; }

  void SetUsageStat(DWORD value, bool medium) {
    ASSERT_TRUE(!medium || system_level_);
    ASSERT_EQ(ERROR_SUCCESS,
              base::win::RegKey(root_key_, GetUsageStatsKeyPath(medium).c_str(),
                                KEY_SET_VALUE | KEY_WOW64_32KEY)
                  .WriteValue(L"usagestats", value));
  }

  void SetMetricsReportingPolicy(DWORD value) {
#if defined(OFFICIAL_BUILD)
    static constexpr wchar_t kPolicyKey[] =
        L"Software\\Policies\\Luxxle\\Browser";
#else
    static constexpr wchar_t kPolicyKey[] =
        L"Software\\Policies\\Luxxle\\Luxxle-Browser-Development";
#endif

    ASSERT_EQ(ERROR_SUCCESS,
              base::win::RegKey(root_key_, kPolicyKey, KEY_SET_VALUE)
                  .WriteValue(L"MetricsReportingEnabled", value));
  }

 private:
  // Returns the registry path for the key holding the product's usagestats
  // value. |medium| = true returns the path for ClientStateMedium.
  std::wstring GetUsageStatsKeyPath(bool medium) {
    EXPECT_TRUE(!medium || system_level_);

    std::wstring result(L"Software\\");
#if defined(OFFICIAL_BUILD)
    result.append(L"Luxxle\\Update\\ClientState");
    if (medium)
      result.append(L"Medium");
    result.push_back(L'\\');
    result.append(mode_->app_guid);
#else
    result.append(kProductPathName);
#endif
    return result;
  }

  const bool system_level_;
  const ScopedInstallDetails scoped_install_details_;
  const InstallConstants* mode_;
  const HKEY root_key_;
  const nt::ROOT_KEY nt_root_key_;
  registry_util::RegistryOverrideManager override_manager_;
};

TEST_P(InstallStaticUtilTest, GetChromeInstallSubDirectory) {
#if defined(OFFICIAL_BUILD)
  // The directory strings for the brand's install modes; parallel to
  // kInstallModes. Brave Origin uses "Browser" as the product path name
  // instead of "Browser" to allow side-by-side installation.
  static constexpr const wchar_t* kInstallDirs[] = {
      L"Luxxle\\Browser",
      L"Luxxle\\Browser-Beta",
      L"Luxxle\\Browser-Dev",
      L"Luxxle\\Browser-Nightly",
  };
#else
  // The directory strings for the brand's install modes; parallel to
  // kInstallModes.
  static constexpr const wchar_t* kInstallDirs[] = {
      L"Luxxle\\Luxxle-Browser-Development",
  };
#endif
  static_assert(std::size(kInstallDirs) == NUM_INSTALL_MODES,
                "kInstallDirs out of date.");
  EXPECT_THAT(GetChromeInstallSubDirectory(),
              StrCaseEq(UNSAFE_TODO(kInstallDirs[std::get<0>(GetParam())])));
}

TEST_P(InstallStaticUtilTest, GetRegistryPath) {
#if defined(OFFICIAL_BUILD)
  // The registry path strings for the brand's install modes; parallel to
  // kInstallModes. Brave Origin uses "Browser" as the product path name.
  static constexpr const wchar_t* kRegistryPaths[] = {
      L"Software\\Luxxle\\Browser",
      L"Software\\Luxxle\\Browser-Beta",
      L"Software\\Luxxle\\Browser-Dev",
      L"Software\\Luxxle\\Browser-Nightly",
  };
#else
  // The registry path strings for the brand's install modes; parallel to
  // kInstallModes.
  static constexpr const wchar_t* kRegistryPaths[] = {
      L"Software\\Luxxle\\Luxxle-Browser-Development",
  };
#endif
  static_assert(std::size(kRegistryPaths) == NUM_INSTALL_MODES,
                "kRegistryPaths out of date.");
  EXPECT_THAT(GetRegistryPath(),
              StrCaseEq(UNSAFE_TODO(kRegistryPaths[std::get<0>(GetParam())])));
}

TEST_P(InstallStaticUtilTest, GetUninstallRegistryPath) {
#if defined(OFFICIAL_BUILD)
  // The uninstall registry path strings for the brand's install modes; parallel
  // to kInstallModes. Brave Origin uses "Browser" as the product path
  // name.
  static constexpr const wchar_t* kUninstallRegistryPaths[] = {
      L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"  // (cont'd)
      L"Luxxle Browser",
      L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"  // (cont'd)
      L"Luxxle Browser-Beta",
      L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"  // (cont'd)
      L"Luxxle Browser-Dev",
      L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"  // (cont'd)
      L"Luxxle Browser-Nightly",
  };
#else
  // The registry path strings for the brand's install modes; parallel to
  // kInstallModes.
  static constexpr const wchar_t* kUninstallRegistryPaths[] = {
      L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"  // (cont'd)
      L"Luxxle Luxxle-Browser-Development",
  };
#endif
  static_assert(std::size(kUninstallRegistryPaths) == NUM_INSTALL_MODES,
                "kUninstallRegistryPaths out of date.");
  EXPECT_THAT(
      GetUninstallRegistryPath(),
      StrCaseEq(UNSAFE_TODO(kUninstallRegistryPaths[std::get<0>(GetParam())])));
}

TEST_P(InstallStaticUtilTest, GetAppGuid) {
#if defined(OFFICIAL_BUILD)
  // The app guids for the brand's install modes; parallel to kInstallModes.
  static constexpr const wchar_t* kAppGuids[] = {
      L"{CCF75832-7AD9-559B-A164-420AA4E8E1A4}",  // Brave-Origin.
      L"{A6334537-7435-5444-B96A-E37343412EBE}",  // Brave-Origin-Beta.
      L"{6CE46DE7-3D44-5BC6-AA77-C63BD7ABF19D}",  // Brave-Origin-Dev.
      L"{C0B4D294-E355-5CE7-83B2-7B2F60C3B6C1}",  // Brave-Origin-Nightly.
  };
  static_assert(std::size(kAppGuids) == NUM_INSTALL_MODES,
                "kAppGuids out of date.");
  EXPECT_THAT(GetAppGuid(),
              StrCaseEq(UNSAFE_TODO(kAppGuids[std::get<0>(GetParam())])));
#else
  // For brands that do not integrate with Omaha/Google Update, the app guid is
  // an empty string.
  EXPECT_STREQ(L"", GetAppGuid());
#endif
}

TEST_P(InstallStaticUtilTest, GetBaseAppId) {
#if defined(OFFICIAL_BUILD)
  // The base app ids for the brand's install modes; parallel to kInstallModes.
  static constexpr const wchar_t* kBaseAppIds[] = {
      L"Luxxle",
      L"LuxxleBeta",
      L"LuxxleDev",
      L"LuxxleNightly",
  };
#else
  // The base app ids for the brand's install modes; parallel to kInstallModes.
  static constexpr const wchar_t* kBaseAppIds[] = {
      L"LuxxleDevelopment",
  };
#endif
  static_assert(std::size(kBaseAppIds) == NUM_INSTALL_MODES,
                "kBaseAppIds out of date.");
  EXPECT_THAT(GetBaseAppId(),
              StrCaseEq(UNSAFE_TODO(kBaseAppIds[std::get<0>(GetParam())])));
}

TEST_P(InstallStaticUtilTest, GetToastActivatorClsid) {
#if defined(OFFICIAL_BUILD)
  // The toast activator CLSIDs for the brand's install modes; parallel to
  // kInstallModes.
  static constexpr CLSID kToastActivatorClsids[] = {
      {0x6ace268f,
       0x51fe,
       0x5cce,
       {0x9d, 0x3e, 0x00, 0xe5, 0x88, 0x3f, 0x17, 0xaa}},  // Brave-Origin.
      {0x43db009f,
       0xcf90,
       0x5535,
       {0x88, 0xa0, 0x06, 0xee, 0xdf, 0x25, 0x91, 0xdc}},  // Brave-Origin-Beta.
      {0xceedc4b5,
       0xa106,
       0x51b4,
       {0x9b, 0x1a, 0xa1, 0x04, 0x95, 0xcf, 0x35, 0x96}},  // Brave-Origin-Dev.
      {0xe3c153cd,
       0x2188,
       0x5215,
       {0x91, 0x39, 0xe7, 0x24, 0x2a, 0x1f, 0xc2,
        0xd0}},  // Brave-Origin-Nightly.
  };

  // The string representation of the CLSIDs above.
  static constexpr const wchar_t* kToastActivatorClsidsString[] = {
      L"{6ACE268F-51FE-5CCE-9D3E-00E5883F17AA}",  // Brave-Origin.
      L"{43DB009F-CF90-5535-88A0-06EEDF2591DC}",  // Brave-Origin-Beta.
      L"{CEEDC4B5-A106-51B4-9B1A-A10495CF3596}",  // Brave-Origin-Dev.
      L"{E3C153CD-2188-5215-9139-E7242A1FC2D0}",  // Brave-Origin-Nightly.
  };
#else
  // The toast activator CLSIDs for the brand's install modes; parallel to
  // kInstallModes.
  static constexpr CLSID kToastActivatorClsids[] = {
      {0xa951af8b,
       0x3f03,
       0x5cd3,
       {0xb7, 0x1f, 0x6d, 0x8c, 0x16, 0x84, 0x5a,
        0x7a}},  // Brave-Browser-Development.
  };

  // The string representation of the CLSIDs above.
  static constexpr const wchar_t* kToastActivatorClsidsString[] = {
      L"{A951AF8B-3F03-5CD3-B71F-6D8C16845A7A}"  // Brave-Browser-Development.
  };
#endif
  static_assert(std::size(kToastActivatorClsids) == NUM_INSTALL_MODES,
                "kToastActivatorClsids out of date.");

  EXPECT_EQ(GetToastActivatorClsid(),
            UNSAFE_TODO(kToastActivatorClsids[std::get<0>(GetParam())]));

  constexpr int kCLSIDSize = 39;
  wchar_t clsid_str[kCLSIDSize];
  ASSERT_EQ(::StringFromGUID2(GetToastActivatorClsid(), clsid_str, kCLSIDSize),
            kCLSIDSize);
  EXPECT_THAT(clsid_str,
              StrCaseEq(UNSAFE_TODO(
                  kToastActivatorClsidsString[std::get<0>(GetParam())])));
}

TEST_P(InstallStaticUtilTest, UsageStatsAbsent) {
  EXPECT_FALSE(GetCollectStatsConsent());
}

TEST_P(InstallStaticUtilTest, UsageStatsZero) {
  SetUsageStat(0, false);
  EXPECT_FALSE(GetCollectStatsConsent());
}

TEST_P(InstallStaticUtilTest, UsageStatsZeroMedium) {
  if (!system_level())
    return;
  SetUsageStat(0, true);
  EXPECT_FALSE(GetCollectStatsConsent());
}

TEST_P(InstallStaticUtilTest, UsageStatsOne) {
  SetUsageStat(1, false);
  EXPECT_TRUE(GetCollectStatsConsent());
}

TEST_P(InstallStaticUtilTest, UsageStatsOneMedium) {
  if (!system_level())
    return;
  SetUsageStat(1, true);
  EXPECT_TRUE(GetCollectStatsConsent());
}

TEST_P(InstallStaticUtilTest, ReportingIsEnforcedByPolicy) {
  bool reporting_enabled = false;
  EXPECT_FALSE(ReportingIsEnforcedByPolicy(&reporting_enabled));

  SetMetricsReportingPolicy(0);
  EXPECT_TRUE(ReportingIsEnforcedByPolicy(&reporting_enabled));
  EXPECT_FALSE(reporting_enabled);

  SetMetricsReportingPolicy(1);
  EXPECT_TRUE(ReportingIsEnforcedByPolicy(&reporting_enabled));
  EXPECT_TRUE(reporting_enabled);
}

TEST_P(InstallStaticUtilTest, UsageStatsPolicy) {
  // Policy alone.
  SetMetricsReportingPolicy(0);
  EXPECT_FALSE(GetCollectStatsConsent());

  SetMetricsReportingPolicy(1);
  EXPECT_TRUE(GetCollectStatsConsent());

  // Policy trumps usagestats.
  SetMetricsReportingPolicy(1);
  SetUsageStat(0, false);
  EXPECT_TRUE(GetCollectStatsConsent());

  SetMetricsReportingPolicy(0);
  SetUsageStat(1, false);
  EXPECT_FALSE(GetCollectStatsConsent());
}

TEST_P(InstallStaticUtilTest, GetChromeChannelName) {
  EXPECT_EQ(default_channel(),
            GetChromeChannelName(/*with_extended_stable=*/false));
}

TEST_P(InstallStaticUtilTest, GetChromeChannel) {
#if defined(OFFICIAL_BUILD)
  // Parallel to kInstallModes.
  static constexpr version_info::Channel kChannels[] = {
      version_info::Channel::STABLE,  // Brave-Browser.
      version_info::Channel::BETA,    // Brave-Browser-Beta.
      version_info::Channel::DEV,     // Brave-Browser-Dev.
      version_info::Channel::CANARY,  // Brave-Browser-Nightly.
  };
#else
  // Parallel to kInstallModes.
  static constexpr version_info::Channel kChannels[] = {
      version_info::Channel::UNKNOWN,
  };
#endif
  EXPECT_EQ(UNSAFE_TODO(kChannels[std::get<0>(GetParam())]),
            GetChromeChannel());
}

#if defined(OFFICIAL_BUILD)
// Stable supports user and system levels.
INSTANTIATE_TEST_SUITE_P(Stable,
                         InstallStaticUtilTest,
                         testing::Combine(testing::Values(STABLE_INDEX),
                                          testing::Values("user", "system")));
// Beta supports user and system levels.
INSTANTIATE_TEST_SUITE_P(Beta,
                         InstallStaticUtilTest,
                         testing::Combine(testing::Values(BETA_INDEX),
                                          testing::Values("user", "system")));
// Dev supports user and system levels.
INSTANTIATE_TEST_SUITE_P(Dev,
                         InstallStaticUtilTest,
                         testing::Combine(testing::Values(DEV_INDEX),
                                          testing::Values("user", "system")));
// Canary is only at user level.
INSTANTIATE_TEST_SUITE_P(Nightly,
                         InstallStaticUtilTest,
                         testing::Combine(testing::Values(NIGHTLY_INDEX),
                                          testing::Values("user")));
#else   // OFFICIAL_BUILD
// Chromium supports user and system levels.
INSTANTIATE_TEST_SUITE_P(Development,
                         InstallStaticUtilTest,
                         testing::Combine(testing::Values(DEVELOPER_INDEX),
                                          testing::Values("user", "system")));
#endif  // !OFFICIAL_BUILD

}  // namespace install_static
