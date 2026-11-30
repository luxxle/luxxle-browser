/* Copyright (c) 2019 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "brave/components/tor/tor_control.h"

#include <memory>
#include <string_view>
#include <utility>

#include "base/compiler_specific.h"
#include "base/containers/span.h"
#include "base/functional/bind.h"
#include "base/run_loop.h"
#include "base/strings/string_view_util.h"
#include "base/task/sequenced_task_runner.h"
#include "base/test/bind.h"
#include "content/public/browser/browser_task_traits.h"
#include "content/public/browser/browser_thread.h"
#include "content/public/test/browser_task_environment.h"
#include "net/base/io_buffer.h"
#include "net/base/net_errors.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace tor {
namespace {
class MockTorControlDelegate final : public TorControl::Delegate {
 public:
  MOCK_METHOD0(OnTorControlReady, void());
  MOCK_METHOD1(OnTorControlClosed, void(bool));
  MOCK_METHOD3(OnTorEvent,
               void(TorControlEvent,
                    const std::string&,
                    const std::map<std::string, std::string>&));
  MOCK_METHOD1(OnTorRawCmd, void(const std::string&));
  MOCK_METHOD2(OnTorRawAsync, void(const std::string&, const std::string&));
  MOCK_METHOD2(OnTorRawMid, void(const std::string&, const std::string&));
  MOCK_METHOD2(OnTorRawEnd, void(const std::string&, const std::string&));

  base::WeakPtr<tor::TorControl::Delegate> AsWeakPtr() override {
    return weak_ptr_factory_.GetWeakPtr();
  }

 private:
  base::WeakPtrFactory<tor::TorControl::Delegate> weak_ptr_factory_{this};
};
}  // namespace

class TorControlRecoveryTest : public testing::Test {
 protected:
  void RunOnIO(base::OnceClosure task) {
    base::RunLoop done;
    ASSERT_TRUE(io_task_runner_->PostTaskAndReply(FROM_HERE, std::move(task),
                                                  done.QuitClosure()));
    done.Run();
  }

  void TearDown() override {
    RunOnIO(base::BindLambdaForTesting([this] { control_.reset(); }));
  }

  content::BrowserTaskEnvironment task_environment_;
  scoped_refptr<base::SequencedTaskRunner> io_task_runner_ =
      content::GetIOThreadTaskRunner({});
  MockTorControlDelegate delegate_;
  std::unique_ptr<TorControl> control_ =
      std::make_unique<TorControl>(delegate_.AsWeakPtr(), io_task_runner_);
};

TEST_F(TorControlRecoveryTest, ErrorResetsSession) {
  EXPECT_CALL(delegate_, OnTorControlClosed(true)).Times(1);
  RunOnIO(base::BindLambdaForTesting([this] {
    control_->running_ = true;
    control_->reading_ = true;
    control_->writing_ = true;
    control_->async_events_[TorControlEvent::STATUS_CLIENT] = 1;
    control_->async_ = std::make_unique<TorControl::Async>();
    int callbacks = 0;
    control_->cmdq_.emplace(
        base::DoNothing(),
        base::BindLambdaForTesting(
            [&](bool error, const std::string&, const std::string&) {
              EXPECT_TRUE(error);
              EXPECT_FALSE(control_->running_);
              ++callbacks;
            }));
    control_->Error();
    EXPECT_EQ(callbacks, 1);
    EXPECT_FALSE(control_->running_);
    EXPECT_FALSE(control_->reading_);
    EXPECT_FALSE(control_->writing_);
    EXPECT_TRUE(control_->async_events_.empty());
    EXPECT_FALSE(control_->async_);
    EXPECT_TRUE(control_->cmdq_.empty());
  }));
}

TEST_F(TorControlRecoveryTest, ConnectionFailureResetsState) {
  EXPECT_CALL(delegate_, OnTorControlClosed(true)).Times(2);
  EXPECT_CALL(delegate_, OnTorControlReady()).Times(0);
  RunOnIO(base::BindLambdaForTesting([this] {
    for (int attempt = 0; attempt < 2; ++attempt) {
      control_->running_ = true;
      control_->Connected({}, net::ERR_CONNECTION_REFUSED);
      EXPECT_FALSE(control_->running_);
    }
  }));
}

TEST_F(TorControlRecoveryTest, RejectedAuthenticationStopsRead) {
  EXPECT_CALL(delegate_, OnTorControlClosed(true)).Times(1);
  EXPECT_CALL(delegate_, OnTorControlReady()).Times(0);
  RunOnIO(base::BindLambdaForTesting([this] {
    control_->running_ = true;
    control_->reading_ = true;
    constexpr std::string_view input =
        "515 Authentication failed\r\n250 OK\r\n";
    control_->readiobuf_ = base::MakeRefCounted<net::GrowableIOBuffer>();
    control_->readiobuf_->SetCapacity(input.size());
    control_->readiobuf_->everything().copy_prefix_from(
        base::as_byte_span(input));
    control_->cmdq_.emplace(
        base::DoNothing(),
        base::BindOnce(&TorControl::Authenticated,
                       control_->weak_ptr_factory_.GetWeakPtr()));
    int callbacks = 0;
    control_->cmdq_.emplace(
        base::DoNothing(),
        base::BindLambdaForTesting(
            [&](bool error, const std::string&, const std::string&) {
              EXPECT_TRUE(error);
              ++callbacks;
            }));
    control_->ReadDone(input.size());
    EXPECT_EQ(callbacks, 1);
    EXPECT_FALSE(control_->running_);
    EXPECT_FALSE(control_->reading_);
    EXPECT_FALSE(control_->readiobuf_);
    EXPECT_TRUE(control_->cmdq_.empty());
  }));
}

TEST_F(TorControlRecoveryTest, TransportErrorDuringAuthentication) {
  EXPECT_CALL(delegate_, OnTorControlClosed(true)).Times(1);
  EXPECT_CALL(delegate_, OnTorControlReady()).Times(0);
  RunOnIO(base::BindLambdaForTesting([this] {
    control_->running_ = true;
    control_->cmdq_.emplace(
        base::DoNothing(),
        base::BindOnce(&TorControl::Authenticated,
                       control_->weak_ptr_factory_.GetWeakPtr()));
    control_->Error();
    EXPECT_FALSE(control_->running_);
    EXPECT_TRUE(control_->cmdq_.empty());
  }));
}

TEST_F(TorControlRecoveryTest, StopClearsPendingSubscription) {
  EXPECT_CALL(delegate_, OnTorControlClosed(false)).Times(1);
  RunOnIO(base::BindLambdaForTesting([this] {
    control_->running_ = true;
    control_->async_events_[TorControlEvent::STATUS_CLIENT] = 1;
    int callbacks = 0;
    control_->cmdq_.emplace(
        base::DoNothing(),
        base::BindOnce(&TorControl::Subscribed,
                       control_->weak_ptr_factory_.GetWeakPtr(),
                       TorControlEvent::STATUS_CLIENT,
                       base::BindLambdaForTesting([&](bool error) {
                         EXPECT_TRUE(error);
                         ++callbacks;
                       })));
    control_->StopOnTaskRunner();
    EXPECT_EQ(callbacks, 1);
    EXPECT_FALSE(control_->running_);
    EXPECT_TRUE(control_->async_events_.empty());
  }));
}

TEST_F(TorControlRecoveryTest, CommandCallbackCanCloseSession) {
  EXPECT_CALL(delegate_, OnTorControlClosed(true)).Times(1);
  RunOnIO(base::BindLambdaForTesting([this] {
    control_->running_ = true;
    control_->reading_ = true;
    constexpr std::string_view input = "250 OK\r\n250 OK\r\n";
    control_->readiobuf_ = base::MakeRefCounted<net::GrowableIOBuffer>();
    control_->readiobuf_->SetCapacity(input.size());
    control_->readiobuf_->everything().copy_prefix_from(
        base::as_byte_span(input));
    control_->cmdq_.emplace(
        base::DoNothing(),
        base::BindLambdaForTesting(
            [this](bool error, const std::string&, const std::string&) {
              EXPECT_FALSE(error);
              control_->Error();
            }));
    int callbacks = 0;
    control_->cmdq_.emplace(
        base::DoNothing(),
        base::BindLambdaForTesting(
            [&](bool error, const std::string&, const std::string&) {
              EXPECT_TRUE(error);
              ++callbacks;
            }));
    control_->ReadDone(input.size());
    EXPECT_EQ(callbacks, 1);
    EXPECT_FALSE(control_->running_);
    EXPECT_FALSE(control_->reading_);
    EXPECT_FALSE(control_->readiobuf_);
    EXPECT_TRUE(control_->cmdq_.empty());
  }));
}

TEST(TorControlTest, ParseQuoted) {
  const struct {
    const char* input;
    const char* output;
    size_t end;
  } cases[] = {
      {"\"127.0.0.1:41159\"", "127.0.0.1:41159", 17},
      {"\"unix:/a b/c\"", "unix:/a b/c", 13},
      {"\"unix:/a\\rb/c\"", "unix:/a\rb/c", 14},
      {"\"unix:/a\\nb/c\"", "unix:/a\nb/c", 14},
      {"\"unix:/a\\tb/c\"", "unix:/a\tb/c", 14},
      {"\"unix:/a\\\\b/c\"", "unix:/a\\b/c", 14},
      {"\"unix:/a\\\"b/c\"", "unix:/a\"b/c", 14},
      {"\"unix:/a\\'b/c\"", "unix:/a'b/c", 14},
      {"\"unix:/a b/c\" \"127.0.0.1:9050\"", "unix:/a b/c", 13},
      {"\"unix:/a b/c", nullptr, static_cast<size_t>(-1)},
      {"\"unix:/a\\fb/c\"", nullptr, static_cast<size_t>(-1)},
  };
  size_t i;

  for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    std::string value;
    size_t end;
    bool ok =
        TorControl::ParseQuoted(UNSAFE_TODO(cases[i]).input, &value, &end);
    if (UNSAFE_TODO(cases[i]).output) {
      EXPECT_TRUE(ok) << i;
      EXPECT_EQ(value, UNSAFE_TODO(cases[i]).output) << i;
      EXPECT_EQ(end, UNSAFE_TODO(cases[i]).end) << i;
    } else {
      EXPECT_FALSE(ok) << i;
    }
  }
}

TEST(TorControlTest, ParseKV) {
  const struct {
    const char* input;
    const char* key;
    const char* value;
    size_t end;
  } cases[] = {
      {"foo=bar", "foo", "bar", 7},
      {"foo=\"bar\"", "foo", "bar", 9},
      {"foo=\"bar baz\"", "foo", "bar baz", 13},
      {"foo=\"bar\\\"baz\"", "foo", "bar\"baz", 14},
      {"foo=\"bar\\\"baz\" quux=\"zot\"", "foo", "bar\"baz", 15},
      {"foo=barbaz quux=zot", "foo", "barbaz", 11},
      {"foo=\"bar", nullptr, nullptr, static_cast<size_t>(-1)},
  };
  size_t i;

  for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    std::string key;
    std::string value;
    size_t end;
    bool ok =
        TorControl::ParseKV(UNSAFE_TODO(cases[i]).input, &key, &value, &end);
    if (UNSAFE_TODO(cases[i]).value) {
      EXPECT_TRUE(ok) << i << ": " << UNSAFE_TODO(cases[i]).input
                      << "\nkey  : " << key << "\nvalue: " << value;
      EXPECT_EQ(key, UNSAFE_TODO(cases[i]).key)
          << i << ": " << UNSAFE_TODO(cases[i]).input << "\nkey  : " << key
          << "\nvalue: " << value;
      EXPECT_EQ(value, UNSAFE_TODO(cases[i]).value)
          << i << ": " << UNSAFE_TODO(cases[i]).input << "\nkey  : " << key
          << "\nvalue: " << value;
      EXPECT_EQ(end, UNSAFE_TODO(cases[i]).end)
          << i << ": " << UNSAFE_TODO(cases[i]).input << "\nkey  : " << key
          << "\nvalue: " << value;
    } else {
      EXPECT_FALSE(ok) << i << ": " << UNSAFE_TODO(cases[i]).input
                       << "\nkey  : " << key << "\nvalue: " << value;
    }
  }
}

TEST(TorControlTest, ReadDone) {
  content::BrowserTaskEnvironment task_environment;
  scoped_refptr<base::SequencedTaskRunner> io_task_runner =
      content::GetIOThreadTaskRunner({});
  MockTorControlDelegate delegate;
  std::unique_ptr<TorControl> control =
      std::make_unique<TorControl>(delegate.AsWeakPtr(), io_task_runner);
  base::RunLoop run_loop;
  io_task_runner->PostTask(
      FROM_HERE, base::BindLambdaForTesting([&run_loop, &control, &delegate] {
        constexpr char test_str[] =
            "250-SOCKSPORT=9050\r\n250 ORPORT=0\r\n250 OK";
        control->reading_ = true;
        // StartRead()
        control->read_start_ = 0u;
        control->async_events_[tor::TorControlEvent::NETWORK_LIVENESS] = 1;
        control->readiobuf_ = base::MakeRefCounted<net::GrowableIOBuffer>();
        control->readiobuf_->SetCapacity(sizeof test_str - 1);
        UNSAFE_TODO(std::memcpy(control->readiobuf_->data(), test_str,
                                sizeof test_str - 1));

        // Not yet seen CRLF
        // Read this time: 250-SOCKSP
        // Read so far: 250-SOCKSP
        control->ReadDone(10);
        EXPECT_EQ(control->readiobuf_->offset(), 10);
        EXPECT_EQ(control->read_start_, 0u);

        // First CRLF
        // Read this time: ORT=9050\r\n
        // Read so far: 250-SOCKSPORT=9050\r\n
        // ReadLine("250-SOCKSPORT=9050")
        EXPECT_CALL(delegate, OnTorRawMid("250", "SOCKSPORT=9050")).Times(1);
        control->ReadDone(10);
        EXPECT_EQ(control->readiobuf_->offset(), 20);
        EXPECT_EQ(control->read_start_, 20u);

        // Second CRLF
        // Read this time: 250 ORPORT=0\r\n2
        // Read so far: 250 ORPORT=0\r\n2
        // ReadLine("250 ORPORT=0")
        EXPECT_CALL(delegate, OnTorRawEnd("250", "ORPORT=0")).Times(1);
        control->ReadDone(15);
        EXPECT_EQ(control->readiobuf_->offset(), 35);
        EXPECT_EQ(control->read_start_, 34u);

        // Buffer will be full
        // Read this time: 50 OK
        // Read so far: 250 OK
        control->ReadDone(5);
        EXPECT_EQ(control->readiobuf_->offset(), 6);
        EXPECT_EQ(control->read_start_, 0u);
        EXPECT_EQ(
            base::as_string_view(control->readiobuf_->everything().first<6>()),
            "250 OK");
        run_loop.Quit();
      }));
  run_loop.Run();
  // Wait for owner sequence
  base::RunLoop().RunUntilIdle();
}

TEST(TorControlTest, ReadLine) {
  content::BrowserTaskEnvironment task_environment;
  scoped_refptr<base::SequencedTaskRunner> io_task_runner =
      content::GetIOThreadTaskRunner({});

  MockTorControlDelegate delegate;
  std::unique_ptr<TorControl> control =
      std::make_unique<TorControl>(delegate.AsWeakPtr(), io_task_runner);

  EXPECT_CALL(delegate, OnTorControlClosed(false)).Times(2);
  io_task_runner->PostTask(FROM_HERE,
                           base::BindOnce(
                               [](std::unique_ptr<TorControl> control) {
                                 EXPECT_FALSE(control->ReadLine("500"));
                                 EXPECT_FALSE(control->ReadLine("500/OK"));
                               },
                               std::move(control)));

  control = std::make_unique<TorControl>(delegate.AsWeakPtr(), io_task_runner);
  EXPECT_CALL(delegate, OnTorRawMid("250", "SOCKSPORT=9050")).Times(1);
  EXPECT_CALL(delegate, OnTorRawEnd("250", "OK")).Times(1);
  io_task_runner->PostTask(
      FROM_HERE, base::BindOnce(
                     [](std::unique_ptr<TorControl> control) {
                       EXPECT_TRUE(control->ReadLine("250-SOCKSPORT=9050"));
                       EXPECT_TRUE(control->ReadLine("250 OK"));
                     },
                     std::move(control)));

  // Test Async:
  control = std::make_unique<TorControl>(delegate.AsWeakPtr(), io_task_runner);
  using tor::TorControlEvent;
  EXPECT_CALL(delegate, OnTorRawAsync("650", "FAKEVENT WHAT")).Times(1);
  EXPECT_CALL(delegate, OnTorRawAsync("650", "NETWORK_LIVENESS UP")).Times(1);
  EXPECT_CALL(delegate, OnTorRawAsync("650", "NETWORK_LIVENESS DOWN")).Times(1);
  EXPECT_CALL(delegate, OnTorRawAsync("650", "FAKEVENT BEGIN")).Times(1);
  EXPECT_CALL(delegate, OnTorRawAsync("650", "CONTINUE=FAKEVENT")).Times(1);
  EXPECT_CALL(delegate, OnTorRawAsync("650", "END=FAKEVENT")).Times(1);
  EXPECT_CALL(delegate, OnTorRawAsync("650", "CIRC 1000 EXTENDED")).Times(1);
  EXPECT_CALL(delegate, OnTorRawAsync("650", "EXTRAMAGIC=99")).Times(1);
  EXPECT_CALL(delegate, OnTorRawAsync("650", "ANONYMITY=high")).Times(1);
  EXPECT_CALL(delegate,
              OnTorEvent(TorControlEvent::NETWORK_LIVENESS, "DOWN", testing::_))
      .Times(1);
  std::map<std::string, std::string> circ_extra = {{"ANONYMITY", "high"},
                                                   {"EXTRAMAGIC", "99"}};
  EXPECT_CALL(delegate,
              OnTorEvent(TorControlEvent::CIRC, "1000 EXTENDED", circ_extra))
      .Times(1);
  io_task_runner->PostTask(
      FROM_HERE,
      base::BindOnce(
          [](std::unique_ptr<TorControl> control) {
            EXPECT_FALSE(control->ReadLine("650 FAKEVENT WHAT"));
            EXPECT_TRUE(control->ReadLine("650 NETWORK_LIVENESS UP"));
            // Emulate subscribe
            control->async_events_[TorControlEvent::NETWORK_LIVENESS] = 1;
            EXPECT_TRUE(control->ReadLine("650 NETWORK_LIVENESS DOWN"));
            // Async skip
            EXPECT_TRUE(control->ReadLine("650-FAKEVENT BEGIN"));
            EXPECT_TRUE(control->async_);
            EXPECT_TRUE(control->async_->skip);
            EXPECT_TRUE(control->ReadLine("650-CONTINUE=FAKEVENT"));
            EXPECT_TRUE(control->ReadLine("650 END=FAKEVENT"));
            EXPECT_FALSE(control->async_);
            // Normal multi async
            control->async_events_[TorControlEvent::CIRC] = 1;
            EXPECT_TRUE(control->ReadLine("650-CIRC 1000 EXTENDED"));
            EXPECT_TRUE(control->async_);
            EXPECT_FALSE(control->async_->skip);
            EXPECT_TRUE(control->ReadLine("650-EXTRAMAGIC=99"));
            EXPECT_TRUE(control->ReadLine("650 ANONYMITY=high"));
            EXPECT_FALSE(control->async_);
          },
          std::move(control)));

  base::RunLoop().RunUntilIdle();
}

TEST(TorControlTest, GetCircuitEstablishedDone) {
  content::BrowserTaskEnvironment task_environment;
  scoped_refptr<base::SequencedTaskRunner> io_task_runner =
      content::GetIOThreadTaskRunner({});

  MockTorControlDelegate delegate;
  std::unique_ptr<TorControl> control =
      std::make_unique<TorControl>(delegate.AsWeakPtr(), io_task_runner);

  io_task_runner->PostTask(
      FROM_HERE, base::BindOnce(
                     [](std::unique_ptr<TorControl> control) {
                       std::unique_ptr<std::string> established =
                           std::make_unique<std::string>("0");
                       bool is_called = false;
                       control->GetCircuitEstablishedDone(
                           std::move(established),
                           base::BindOnce(
                               [](bool* is_called, bool error, bool result) {
                                 *is_called = true;
                                 EXPECT_FALSE(error);
                                 EXPECT_FALSE(result);
                               },
                               &is_called),
                           false, "250", "OK");
                       EXPECT_TRUE(is_called);

                       is_called = false;
                       established = std::make_unique<std::string>("1");
                       control->GetCircuitEstablishedDone(
                           std::move(established),
                           base::BindOnce(
                               [](bool* is_called, bool error, bool result) {
                                 *is_called = true;
                                 EXPECT_FALSE(error);
                                 EXPECT_TRUE(result);
                               },
                               &is_called),
                           false, "250", "OK");
                       EXPECT_TRUE(is_called);

                       // --- Error cases ---
                       is_called = false;
                       established = std::make_unique<std::string>("iambrave");
                       control->GetCircuitEstablishedDone(
                           std::move(established),
                           base::BindOnce(
                               [](bool* is_called, bool error, bool result) {
                                 *is_called = true;
                                 EXPECT_TRUE(error);
                                 EXPECT_FALSE(result);
                               },
                               &is_called),
                           false, "250", "OK");
                       EXPECT_TRUE(is_called);

                       is_called = false;
                       established = std::make_unique<std::string>("");
                       control->GetCircuitEstablishedDone(
                           std::move(established),
                           base::BindOnce(
                               [](bool* is_called, bool error, bool result) {
                                 *is_called = true;
                                 EXPECT_TRUE(error);
                                 EXPECT_FALSE(result);
                               },
                               &is_called),
                           false, "250", "OK");
                       EXPECT_TRUE(is_called);

                       is_called = false;
                       established = std::make_unique<std::string>("1");
                       control->GetCircuitEstablishedDone(
                           std::move(established),
                           base::BindOnce(
                               [](bool* is_called, bool error, bool result) {
                                 *is_called = true;
                                 EXPECT_TRUE(error);
                                 EXPECT_FALSE(result);
                               },
                               &is_called),
                           true, "250", "OK");
                       EXPECT_TRUE(is_called);

                       is_called = false;
                       established = std::make_unique<std::string>("1");
                       control->GetCircuitEstablishedDone(
                           std::move(established),
                           base::BindOnce(
                               [](bool* is_called, bool error, bool result) {
                                 *is_called = true;
                                 EXPECT_TRUE(error);
                                 EXPECT_FALSE(result);
                               },
                               &is_called),
                           false, "500", "OK");
                       EXPECT_TRUE(is_called);

                       is_called = false;
                       established = std::make_unique<std::string>("1");
                       control->GetCircuitEstablishedDone(
                           std::move(established),
                           base::BindOnce(
                               [](bool* is_called, bool error, bool result) {
                                 *is_called = true;
                                 EXPECT_TRUE(error);
                                 EXPECT_FALSE(result);
                               },
                               &is_called),
                           false, "500", "NOT_OK");
                       EXPECT_TRUE(is_called);
                     },
                     std::move(control)));
  base::RunLoop().RunUntilIdle();
}

}  // namespace tor
