// Copyright 2025 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/omnibox/ai_mode_page_action_controller.h"

#include <memory>
#include <string>
#include <utility>

#include "base/check_deref.h"
#include "base/test/scoped_feature_list.h"
#include "build/build_config.h"
#include "chrome/browser/autocomplete/aim_eligibility_service_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/actions/chrome_action_id.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_element_identifiers.h"
#include "chrome/browser/ui/browser_window.h"
#include "chrome/browser/ui/location_bar/location_bar.h"
#include "chrome/browser/ui/omnibox/omnibox_controller.h"
#include "chrome/browser/ui/omnibox/omnibox_next_features.h"
#include "chrome/browser/ui/ui_features.h"
#include "chrome/browser/ui/views/page_action/page_action_view.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/omnibox/omnibox_popup_presenter_base.h"
#include "chrome/browser/ui/views/page_action/test_support/page_action_interactive_test_mixin.h"
#include "chrome/browser/ui/views/page_action/test_support/page_action_test_accessor.h"
#include "chrome/common/webui_url_constants.h"
#include "chrome/test/interaction/interactive_browser_test.h"
#include "chrome/test/interaction/interactive_browser_window_test.h"
#include "components/omnibox/browser/mock_aim_eligibility_service.h"
#include "content/public/test/browser_test.h"
#include "services/network/public/cpp/shared_url_loader_factory.h"
#include "net/test/embedded_test_server/embedded_test_server.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "ui/base/interaction/interaction_sequence.h"
#include "ui/base/interaction/interactive_test.h"

namespace omnibox {

namespace {

DEFINE_LOCAL_ELEMENT_IDENTIFIER_VALUE(kTabId);

std::unique_ptr<KeyedService> BuildMockAimServiceEligibilityServiceInstance(
    content::BrowserContext* context) {
  Profile* profile = Profile::FromBrowserContext(context);
  std::unique_ptr<MockAimEligibilityService> mock_aim_eligibility_service =
      std::make_unique<MockAimEligibilityService>(
          CHECK_DEREF(profile->GetPrefs()), /*template_url_service=*/nullptr,
          /*url_loader_factory=*/nullptr, /*identity_manager=*/nullptr,
          AimEligibilityService::Configuration{});

  ON_CALL(*mock_aim_eligibility_service, IsAimEligible())
      .WillByDefault(testing::Return(false));
  ON_CALL(*mock_aim_eligibility_service, IsAimLocallyEligible())
      .WillByDefault(testing::Return(false));
  return mock_aim_eligibility_service;
}

}  // namespace

class AiModePageActionControllerInteractiveUiTest
    : public PageActionInteractiveTestMixin<InteractiveBrowserTest> {
 protected:
  void SetUp() override {
    set_open_about_blank_on_browser_launch(true);
    embedded_test_server()->ServeFilesFromSourceDirectory("chrome/test/data");
    ASSERT_TRUE(embedded_test_server()->InitializeAndListen());
    InitializeFeatures();
    InteractiveBrowserTest::SetUp();
  }

  void SetUpOnMainThread() override {
    InteractiveBrowserTest::SetUpOnMainThread();
    embedded_test_server()->StartAcceptingConnections();
  }

  void TearDownOnMainThread() override {
    EXPECT_TRUE(embedded_test_server()->ShutdownAndWaitUntilComplete());
    InteractiveBrowserTest::TearDownOnMainThread();
  }

  void SetUpBrowserContextKeyedServices(
      content::BrowserContext* context) override {
    InteractiveBrowserTest::SetUpBrowserContextKeyedServices(context);

    AimEligibilityServiceFactory::GetInstance()->SetTestingFactory(
        context, base::BindOnce(BuildMockAimServiceEligibilityServiceInstance));
  }

  virtual void InitializeFeatures() {
    features_.InitWithFeaturesAndParameters(
        /*enabled_features*/ {{omnibox::internal::kWebUIOmniboxPopup, {}},
                              {omnibox::internal::kWebUIOmniboxAimPopup, {}}},
        /*disabled_features*/ {});
  }

  InteractiveTestApi::MultiStep OpenTabWithPageUrlAndFocusOmnibox(
      bool is_ntp = false) {
    const GURL url = is_ntp ? chrome::ChromeUINewTabPageURLAsGURL()
                            : embedded_test_server()->GetURL("/empty.html");

    return Steps(
        InteractiveBrowserWindowTestApi::InstrumentTab(kTabId),
        InteractiveBrowserWindowTestApi::NavigateWebContents(kTabId, url),
        InteractiveBrowserWindowTestApi::WaitForWebContentsReady(kTabId),
        ui::test::InteractiveTestApi::FocusElement(kOmniboxElementId));
  }

  ui::InteractionSequence::StepBuilder OpenOmniboxPopupByTypingASingleZero() {
    return ui::test::InteractiveTestApi::SendKeyPress(kOmniboxElementId,
                                                      ui::VKEY_0);
  }

  ui::InteractionSequence::StepBuilder ClosePopupOrBlurOmnibox() {
    return ui::test::InteractiveTestApi::SendKeyPress(kOmniboxElementId,
                                                      ui::VKEY_ESCAPE);
  }

  InteractiveTestApi::MultiStep CheckChipVisible(bool visible) {
    BrowserWindowInterface* bwi = browser();
    return visible
               ? ui::test::InteractiveTestApi::Steps(
                     PageActionInteractiveTestMixin::
                         WaitForPageActionChipVisible(kActionAiMode),
                     Do([bwi]() {
                       EXPECT_TRUE(
                           AiModePageActionController::From(bwi)->IsVisible());
                     }))
               : ui::test::InteractiveTestApi::Steps(
                     ui::test::InteractiveTestApi::WaitForHide(
                         kAiModePageActionIconElementId),
                     Do([bwi]() {
                       EXPECT_FALSE(
                           AiModePageActionController::From(bwi)->IsVisible());
                     }));
  }

  ui::InteractionSequence::StepBuilder CheckLuxChatMode() {
    return Do([this]() {
      auto* location_bar =
          BrowserWindow::FromBrowser(browser())->GetLocationBar();
      ASSERT_TRUE(location_bar->GetOmniboxController()
                      ->edit_model()
                      ->is_luxchat_mode());
    });
  }

  base::test::ScopedFeatureList features_;
};

IN_PROC_BROWSER_TEST_F(AiModePageActionControllerInteractiveUiTest,
                       NtpOmniboxFocusedButPopupClosed) {
  RunTestSequence(OpenTabWithPageUrlAndFocusOmnibox(/*is_ntp=*/true),
                  CheckChipVisible(/*visible=*/false));
}

IN_PROC_BROWSER_TEST_F(AiModePageActionControllerInteractiveUiTest,
                       NonNtpOmniboxFocusedButPopupClosed) {
  RunTestSequence(OpenTabWithPageUrlAndFocusOmnibox(/*is_ntp=*/false),
                  CheckChipVisible(/*visible=*/false));
}

IN_PROC_BROWSER_TEST_F(AiModePageActionControllerInteractiveUiTest,
                       HiddenOnNtpWhenOmniboxBlurred) {
  RunTestSequence(OpenTabWithPageUrlAndFocusOmnibox(/*is_ntp=*/true),
                  ClosePopupOrBlurOmnibox(),
                  CheckChipVisible(/*visible=*/false));
}

IN_PROC_BROWSER_TEST_F(AiModePageActionControllerInteractiveUiTest,
                       HiddenWithOmniboxPopupOpen) {
  RunTestSequence(OpenTabWithPageUrlAndFocusOmnibox(),
                  OpenOmniboxPopupByTypingASingleZero(),
                  CheckChipVisible(/*visible=*/false));
}

IN_PROC_BROWSER_TEST_F(AiModePageActionControllerInteractiveUiTest,
                       LuxChatCommandStillWorksWithoutChip) {
  RunTestSequence(OpenTabWithPageUrlAndFocusOmnibox(/*is_ntp=*/true),
                  CheckChipVisible(/*visible=*/false), Do([this]() {
                    AiModePageActionController::OpenAiMode(
                        *BrowserWindow::FromBrowser(browser())
                             ->GetLocationBar()
                             ->GetOmniboxController(),
                        false);
                  }),
                  CheckLuxChatMode());
}

IN_PROC_BROWSER_TEST_F(AiModePageActionControllerInteractiveUiTest,
                       LuxChatKeyboardCommandStillWorksWithoutChip) {
  RunTestSequence(OpenTabWithPageUrlAndFocusOmnibox(/*is_ntp=*/true),
                  CheckChipVisible(/*visible=*/false), Do([this]() {
                    AiModePageActionController::OpenAiMode(
                        *BrowserWindow::FromBrowser(browser())
                             ->GetLocationBar()
                             ->GetOmniboxController(),
                        true);
                  }),
                  CheckLuxChatMode());
}

IN_PROC_BROWSER_TEST_F(AiModePageActionControllerInteractiveUiTest,
                       GoogleAiPreferenceDoesNotRestoreDuplicateButton) {
  RunTestSequence(
      OpenTabWithPageUrlAndFocusOmnibox(/*is_ntp=*/true),
      CheckChipVisible(/*visible=*/false),

      Do(base::BindLambdaForTesting([&]() {
        chrome::ToggleShowAiModeOmniboxButton(browser());
        AiModePageActionController::From(browser())->UpdatePageAction();
      })),
      CheckChipVisible(/*visible=*/false));
}

IN_PROC_BROWSER_TEST_F(AiModePageActionControllerInteractiveUiTest,
                       HiddenOnWebPageWhenOmniboxBlurred) {
  RunTestSequence(OpenTabWithPageUrlAndFocusOmnibox(),
                  ClosePopupOrBlurOmnibox(),
                  CheckChipVisible(/*visible=*/false));
}

IN_PROC_BROWSER_TEST_F(AiModePageActionControllerInteractiveUiTest,
                       NoLuxChatActionInPrivateWindow) {
  Browser* private_browser = CreateIncognitoBrowser();
  ASSERT_TRUE(private_browser);
  EXPECT_EQ(AiModePageActionController::From(private_browser), nullptr);
  EXPECT_FALSE(AiModePageActionController::ShouldShowPageAction(
      private_browser->profile(),
      *BrowserWindow::FromBrowser(private_browser)->GetLocationBar()));
}

IN_PROC_BROWSER_TEST_F(AiModePageActionControllerInteractiveUiTest,
                       HidesOnUrlSuggestion) {
  RunTestSequence(OpenTabWithPageUrlAndFocusOmnibox(/*is_ntp=*/true),
                  CheckChipVisible(false),
                  // Type a URL.
                  EnterText(kOmniboxElementId, u"https://google.com"),
                  CheckChipVisible(false));
}

class AiModePageActionControllerDynamicAiModeButtonInteractiveUiTest
    : public AiModePageActionControllerInteractiveUiTest {
 protected:
  void InitializeFeatures() override {
    features_.InitWithFeaturesAndParameters(
        /*enabled_features*/ {{kWebUIOmniboxDynamicAiModeButton,
                               {{"Omnibox_DynamicAnimation", "true"},
                                {"Omnibox_DynamicColorScheme", "true"}}},
                              {omnibox::internal::kWebUIOmniboxPopup, {}},
                              {omnibox::internal::kWebUIOmniboxAimPopup, {}}},
        /*disabled_features*/ {});
  }
};

IN_PROC_BROWSER_TEST_F(
    AiModePageActionControllerDynamicAiModeButtonInteractiveUiTest,
    HidesOnUrlSuggestion) {
  RunTestSequence(OpenTabWithPageUrlAndFocusOmnibox(/*is_ntp=*/true),
                  CheckChipVisible(false),
                  // Type a URL.
                  EnterText(kOmniboxElementId, u"https://google.com"),
                  CheckChipVisible(false));
}

IN_PROC_BROWSER_TEST_F(
    AiModePageActionControllerDynamicAiModeButtonInteractiveUiTest,
    DoesNotRestoreDuplicateLuxChatButton) {
  RunTestSequence(OpenTabWithPageUrlAndFocusOmnibox(/*is_ntp=*/true),
                  CheckChipVisible(false));
}

IN_PROC_BROWSER_TEST_F(
    AiModePageActionControllerDynamicAiModeButtonInteractiveUiTest,
    DoesNotShowDuplicateIconWithoutInput) {
  RunTestSequence(
      OpenTabWithPageUrlAndFocusOmnibox(/*is_ntp=*/true),
      CheckChipVisible(false));
}

}  // namespace omnibox
