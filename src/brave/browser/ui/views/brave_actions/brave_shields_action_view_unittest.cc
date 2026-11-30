// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/browser/ui/views/brave_actions/brave_shields_action_view.h"

#include <memory>
#include <utility>

#include "base/functional/callback_helpers.h"
#include "chrome/browser/ui/browser_window/test/mock_browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/test_tab_strip_model_delegate.h"
#include "chrome/test/base/testing_profile.h"
#include "chrome/test/views/chrome_views_test_base.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/geometry/rrect_f.h"
#include "ui/gfx/geometry/size.h"
#include "ui/gfx/geometry/size_f.h"
#include "ui/views/controls/highlight_path_generator.h"

class BraveShieldsActionViewTest : public ChromeViewsTestBase {
 public:
  void SetUp() override {
    ChromeViewsTestBase::SetUp();
    profile_ = std::make_unique<TestingProfile>();
    tabs_ = std::make_unique<TabStripModel>(&delegate_, profile_.get());
    ON_CALL(browser_, GetProfile())
        .WillByDefault(testing::Return(profile_.get()));
    ON_CALL(browser_, GetTabStripModel())
        .WillByDefault(testing::Return(tabs_.get()));
    button_ = std::make_unique<BraveShieldsActionView>(&browser_,
                                                       base::NullCallback());
    button_->Init();
  }

  void TearDown() override {
    button_.reset();
    tabs_.reset();
    profile_.reset();
    ChromeViewsTestBase::TearDown();
  }

 protected:
  std::unique_ptr<TestingProfile> profile_;
  TestTabStripModelDelegate delegate_;
  std::unique_ptr<TabStripModel> tabs_;
  testing::NiceMock<MockBrowserWindowInterface> browser_;
  std::unique_ptr<BraveShieldsActionView> button_;
};

TEST_F(BraveShieldsActionViewTest, HighlightFollowsActualBounds) {
  const gfx::Size preferred = button_->GetPreferredSize();
  EXPECT_EQ(gfx::Size(32, 32), preferred);
  for (const auto& size : {gfx::Size(32, 24), gfx::Size(32, 28),
                           gfx::Size(32, 32), gfx::Size(40, 30)}) {
    SCOPED_TRACE(size.ToString());
    button_->SetBoundsRect(gfx::Rect(size));
    const auto highlight =
        views::HighlightPathGenerator::GetRoundRectForView(button_.get());
    ASSERT_TRUE(highlight);
    gfx::RectF expected(button_->GetLocalBounds());
    const float diameter = size.height();
    expected.ClampToCenteredSize(gfx::SizeF(diameter, diameter));
    EXPECT_EQ(gfx::RRectF(expected, diameter / 2.f), *highlight);
    EXPECT_EQ(preferred, button_->GetPreferredSize());
  }
}

TEST_F(BraveShieldsActionViewTest, HoverAndPressKeepIconAndHighlightStable) {
  button_->SetBounds(0, 0, 32, 24);
  const auto image = button_->GetImageModel(views::Button::STATE_NORMAL);
  ASSERT_TRUE(image);
  const gfx::Size image_size = image->Size();
  for (const auto state :
       {views::Button::STATE_NORMAL, views::Button::STATE_HOVERED,
        views::Button::STATE_PRESSED}) {
    SCOPED_TRACE(state);
    button_->SetState(state);
    const auto highlight =
        views::HighlightPathGenerator::GetRoundRectForView(button_.get());
    ASSERT_TRUE(highlight);
    EXPECT_EQ(gfx::RRectF(gfx::RectF(4, 0, 24, 24), 12), *highlight);
    const auto state_image =
        button_->GetImageModel(views::Button::STATE_NORMAL);
    ASSERT_TRUE(state_image);
    EXPECT_EQ(image_size, state_image->Size());
    EXPECT_EQ(gfx::Size(32, 32), button_->GetPreferredSize());
  }
}
