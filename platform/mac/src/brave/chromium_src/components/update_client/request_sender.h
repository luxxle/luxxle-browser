// Copyright 2026 The Luxxle Authors
// SPDX-License-Identifier: MPL-2.0

#ifndef BRAVE_CHROMIUM_SRC_COMPONENTS_UPDATE_CLIENT_REQUEST_SENDER_H_
#define BRAVE_CHROMIUM_SRC_COMPONENTS_UPDATE_CLIENT_REQUEST_SENDER_H_

#include "base/containers/span.h"
#include "brave/components/update_client/luxxle_request_cup.h"

// Keep upstream transport/cancellation and give only the browser-update request
// a separate Cup instance. The peer supplies ephemeral keys in native tests.
#define Send(...)                                                          \
  Send(__VA_ARGS__);                                                       \
                                                                           \
 private:                                                                  \
  struct ChromiumSecurityKey {};                                          \
  RequestSender(scoped_refptr<NetworkFetcherFactory>, ChromiumSecurityKey); \
  friend class LuxxleBrowserRequestSenderTestPeer;                         \
  RequestSender(scoped_refptr<NetworkFetcherFactory> fetcher_factory,      \
                int key_version, base::span<const uint8_t> public_key);    \
  base::OnceClosure SendWithBrowserKey(                                    \
      int key_version, base::span<const uint8_t> public_key, __VA_ARGS__); \
  base::OnceClosure Send_ChromiumImpl(__VA_ARGS__)

#define Cup LuxxleRequestCup
#include <components/update_client/request_sender.h>  // IWYU pragma: export
#undef Cup
#undef Send

#endif  // BRAVE_CHROMIUM_SRC_COMPONENTS_UPDATE_CLIENT_REQUEST_SENDER_H_
