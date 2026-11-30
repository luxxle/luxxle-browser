/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include <ui/accessibility/platform/browser_accessibility_win_unittest.cc>

namespace ui {

TEST_F(BrowserAccessibilityWinTest, LuxxleHiddenButtonRetainedUIAReference) {
  AXNodeData root;
  root.id = 1;
  root.role = ax::mojom::Role::kRootWebArea;
  root.child_ids = {2};
  AXNodeData button;
  button.id = 2;
  button.role = ax::mojom::Role::kButton;
  button.SetName("Import profiles");
  button.child_ids = {3};
  AXNodeData text;
  text.id = 3;
  text.role = ax::mojom::Role::kStaticText;
  text.SetName("Import profiles");
  std::unique_ptr<BrowserAccessibilityManager> manager(
      BrowserAccessibilityManager::Create(
          MakeAXTreeUpdateForTesting(root, button, text), node_id_delegate_,
          test_browser_accessibility_delegate_.get()));
  auto* accessible_button = manager->GetFromID(2);
  ASSERT_TRUE(accessible_button->IsLeaf());
  Microsoft::WRL::ComPtr<IRawElementProviderFragment> fragment;
  ASSERT_HRESULT_SUCCEEDED(ToBrowserAccessibilityWin(accessible_button)
                               ->GetCOM()
                               ->QueryInterface(IID_PPV_ARGS(&fragment)));

  // Windows UIA can retain a provider while React hides its outgoing view.
  AXNodeData hidden_button = button;
  hidden_button.AddState(ax::mojom::State::kIgnored);
  hidden_button.AddState(ax::mojom::State::kInvisible);
  AXNodeData hidden_text = text;
  hidden_text.AddState(ax::mojom::State::kIgnored);
  hidden_text.AddState(ax::mojom::State::kInvisible);
  AXTreeUpdate hide;
  hide.nodes = {hidden_button, hidden_text};
  ASSERT_TRUE(manager->ax_tree()->Unserialize(hide));
  ASSERT_TRUE(accessible_button->IsIgnored());
  EXPECT_FALSE(accessible_button->IsLeaf());
  Microsoft::WRL::ComPtr<IRawElementProviderFragment> child;
  EXPECT_EQ(S_OK, fragment->Navigate(NavigateDirection_FirstChild, &child));
  EXPECT_EQ(nullptr, child.Get());
  EXPECT_EQ(S_OK, fragment->Navigate(NavigateDirection_LastChild, &child));
  EXPECT_EQ(nullptr, child.Get());

  AXTreeUpdate show;
  show.nodes = {button, text};
  ASSERT_TRUE(manager->ax_tree()->Unserialize(show));
  EXPECT_FALSE(accessible_button->IsIgnored());
  EXPECT_TRUE(accessible_button->IsLeaf());
  EXPECT_EQ(S_OK, fragment->Navigate(NavigateDirection_FirstChild, &child));
  EXPECT_EQ(nullptr, child.Get());
}

TEST_F(BrowserAccessibilityWinTest,
       LuxxleIgnoredButtonPreservesExposedDescendants) {
  AXNodeData root;
  root.id = 1;
  root.role = ax::mojom::Role::kRootWebArea;
  root.child_ids = {2};
  AXNodeData button;
  button.id = 2;
  button.role = ax::mojom::Role::kButton;
  button.AddState(ax::mojom::State::kIgnored);
  button.child_ids = {3};
  AXNodeData link;
  link.id = 3;
  link.role = ax::mojom::Role::kLink;
  link.SetName("More information");
  std::unique_ptr<BrowserAccessibilityManager> manager(
      BrowserAccessibilityManager::Create(
          MakeAXTreeUpdateForTesting(root, button, link), node_id_delegate_,
          test_browser_accessibility_delegate_.get()));
  auto* accessible_button = manager->GetFromID(2);
  EXPECT_FALSE(accessible_button->IsLeaf());
  EXPECT_EQ(manager->GetFromID(3), accessible_button->PlatformGetFirstChild());
  EXPECT_EQ(manager->GetFromID(3), accessible_button->PlatformGetLastChild());
}

TEST_F(BrowserAccessibilityWinTest, LuxxleIgnoredEmptyButtonRemainsLeaf) {
  AXNodeData root;
  root.id = 1;
  root.role = ax::mojom::Role::kRootWebArea;
  root.child_ids = {2};
  AXNodeData button;
  button.id = 2;
  button.role = ax::mojom::Role::kButton;
  button.AddState(ax::mojom::State::kIgnored);
  std::unique_ptr<BrowserAccessibilityManager> manager(
      BrowserAccessibilityManager::Create(
          MakeAXTreeUpdateForTesting(root, button), node_id_delegate_,
          test_browser_accessibility_delegate_.get()));
  EXPECT_TRUE(manager->GetFromID(2)->IsLeaf());
  EXPECT_EQ(nullptr, manager->GetFromID(2)->PlatformGetFirstChild());
}

}  // namespace ui
