/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/components/tor/tor_launcher_factory.h"

#include <vector>

#include "base/memory/raw_ref.h"
#include "base/scoped_observation.h"
#include "brave/components/tor/tor_control_event.h"
#include "brave/components/tor/tor_launcher_observer.h"
#include "content/public/test/browser_task_environment.h"
#include "testing/gtest/include/gtest/gtest.h"

class TorLauncherFactoryTest : public testing::Test {
 protected:
  content::BrowserTaskEnvironment task_environment_;
  TorLauncherFactory factory_;
};

namespace {
class CircuitObserver : public TorLauncherObserver {
 public:
  explicit CircuitObserver(TorLauncherFactory& factory) : factory_(factory) {
    observation_.Observe(&factory);
  }

  void OnTorCircuitEstablished(bool connected) override {
    EXPECT_EQ(factory_->IsTorConnected(), connected);
    states.push_back(connected);
  }

  std::vector<bool> states;

 private:
  const raw_ref<TorLauncherFactory> factory_;
  base::ScopedObservation<TorLauncherFactory, TorLauncherObserver> observation_{
      this};
};
}  // namespace

TEST_F(TorLauncherFactoryTest, CircuitLossClearsConnectedStateBeforeNotifying) {
  CircuitObserver observer(factory_);
  EXPECT_FALSE(factory_.IsTorConnected());
  factory_.OnTorEvent(tor::TorControlEvent::STATUS_CLIENT,
                      "NOTICE CIRCUIT_ESTABLISHED", {});
  EXPECT_TRUE(factory_.IsTorConnected());
  factory_.OnTorEvent(
      tor::TorControlEvent::STATUS_CLIENT,
      "NOTICE CIRCUIT_NOT_ESTABLISHED REASON=NOT_ENOUGH_DIR_INFO", {});
  EXPECT_FALSE(factory_.IsTorConnected());
  factory_.OnTorEvent(tor::TorControlEvent::STATUS_CLIENT,
                      "NOTICE CIRCUIT_ESTABLISHED", {});
  EXPECT_TRUE(factory_.IsTorConnected());
  EXPECT_EQ(observer.states, (std::vector<bool>{true, false, true}));
}

TEST_F(TorLauncherFactoryTest, UnexpectedControlLossClearsConnectedState) {
  CircuitObserver observer(factory_);
  factory_.OnTorEvent(tor::TorControlEvent::STATUS_CLIENT,
                      "NOTICE CIRCUIT_ESTABLISHED", {});
  factory_.OnTorControlClosed(true);
  EXPECT_FALSE(factory_.IsTorConnected());
  EXPECT_EQ(observer.states, (std::vector<bool>{true, false}));

  // Repeated close callbacks must not report another circuit transition.
  factory_.OnTorControlClosed(true);
  EXPECT_EQ(observer.states, (std::vector<bool>{true, false}));
  factory_.OnTorEvent(tor::TorControlEvent::STATUS_CLIENT,
                      "NOTICE CIRCUIT_ESTABLISHED", {});
  EXPECT_TRUE(factory_.IsTorConnected());
  EXPECT_EQ(observer.states, (std::vector<bool>{true, false, true}));
}

TEST_F(TorLauncherFactoryTest, IntentionalControlClosureClearsConnectedState) {
  CircuitObserver observer(factory_);
  factory_.OnTorEvent(tor::TorControlEvent::STATUS_CLIENT,
                      "NOTICE CIRCUIT_ESTABLISHED", {});
  factory_.OnTorControlClosed(false);
  EXPECT_FALSE(factory_.IsTorConnected());
  EXPECT_EQ(observer.states, (std::vector<bool>{true, false}));
}

TEST_F(TorLauncherFactoryTest, ControlClosureBeforeConnectionDoesNotNotify) {
  CircuitObserver observer(factory_);
  factory_.OnTorControlClosed(false);
  factory_.OnTorControlClosed(true);
  EXPECT_FALSE(factory_.IsTorConnected());
  EXPECT_TRUE(observer.states.empty());
}
