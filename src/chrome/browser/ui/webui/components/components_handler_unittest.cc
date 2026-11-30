// Copyright 2019 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/webui/components/components_handler.h"

#include <string>
#include <utility>
#include <vector>

#include "components/component_updater/mock_component_updater_service.h"
#include "components/update_client/crx_update_item.h"
#include "content/public/test/test_web_ui.h"
#include "testing/gtest/include/gtest/gtest.h"

class TestComponentsHandler : public ComponentsHandler {
 public:
  explicit TestComponentsHandler(
      component_updater::ComponentUpdateService* component_update_service)
      : ComponentsHandler(component_update_service) {
    set_web_ui(&test_web_ui_);
  }

  const content::TestWebUI& test_web_ui() const { return test_web_ui_; }

 private:
  content::TestWebUI test_web_ui_;
};

TEST(ComponentsHandlerTest, RemovesObserver) {
  testing::NiceMock<component_updater::MockComponentUpdateService> mock_service;
  EXPECT_CALL(mock_service, AddObserver(testing::_)).Times(1);
  EXPECT_CALL(mock_service, RemoveObserver(testing::_)).Times(1);

  {
    TestComponentsHandler handler(&mock_service);
    base::ListValue args;
    args.Append("unused");
    handler.HandleRequestComponentsData(args);
  }
}

TEST(ComponentsHandlerTest, LuxxleLabelsPreserveComponentIdentity) {
  testing::NiceMock<component_updater::MockComponentUpdateService> mock_service;
  const std::vector<std::pair<std::string, std::string>> names = {
      {"Brave Ad Block List Catalog", "Luxxle Ad Block List Catalog"},
      {"Brave Ad Block Resources Library", "Luxxle Ad Block Resources Library"},
      {"Brave Local Data Updater", "Luxxle Local Data Updater"},
      {"CRLSet", "CRLSet"},
      {"Not Brave", "Not Brave"},
      {"Bravely named", "Bravely named"},
  };
  std::vector<std::string> ids;
  for (size_t i = 0; i < names.size(); ++i) {
    ids.emplace_back(32, 'a' + i);
    update_client::CrxUpdateItem item;
    item.id = ids.back();
    item.state = update_client::ComponentState::kUpToDate;
    item.component.emplace();
    item.component->name = names[i].first;
    item.component->version = base::Version("1.2.3.4");
    EXPECT_CALL(mock_service, GetComponentDetails(ids.back(), testing::_))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(item),
                                 testing::Return(true)));
  }
  EXPECT_CALL(mock_service, GetComponentIDs()).WillOnce(testing::Return(ids));

  TestComponentsHandler handler(&mock_service);
  base::ListValue args;
  args.Append("components-callback");
  handler.HandleRequestComponentsData(args);
  const auto& calls = handler.test_web_ui().call_data();
  ASSERT_EQ(1u, calls.size());
  EXPECT_EQ("cr.webUIResponse", calls[0]->function_name());
  ASSERT_TRUE(calls[0]->arg3());
  const auto* components = calls[0]->arg3()->GetDict().FindList("components");
  ASSERT_TRUE(components);
  ASSERT_EQ(names.size(), components->size());
  for (size_t i = 0; i < names.size(); ++i) {
    const auto& entry = (*components)[i].GetDict();
    ASSERT_TRUE(entry.FindString("id"));
    ASSERT_TRUE(entry.FindString("name"));
    ASSERT_TRUE(entry.FindString("version"));
    EXPECT_EQ(ids[i], *entry.FindString("id"));
    EXPECT_EQ(names[i].second, *entry.FindString("name"));
    EXPECT_EQ("1.2.3.4", *entry.FindString("version"));
  }
}
