// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/os_crypt/test_support.h"

#include "chrome/elevation_service/elevator.h"
#include "chrome/install_static/buildflags.h"
#include "chrome/install_static/install_constants.h"
#include "chrome/install_static/install_modes.h"

namespace os_crypt {

FakeInstallDetails::FakeInstallDetails(bool use_old_elevator_interface)
    : constants_(install_static::kInstallModes[0]) {
#if BUILDFLAG(USE_GOOGLE_UPDATE_INTEGRATION)
  constants_.app_guid = L"testguid";
#endif
  constants_.elevator_clsid = {elevation_service::kTestElevatorClsid};
  // Resolve the branded IDL instead of copying upstream interface GUIDs.
  constants_.elevator_iid = use_old_elevator_interface ? __uuidof(IElevator)
                                                    : __uuidof(IElevator2);
  constants_.base_app_name = L"testapp";
  constants_.base_app_id = L"testapp";
  constants_.browser_prog_id_prefix = L"TestHTM";
  constants_.pdf_prog_id_prefix = L"TestPDF";
  set_mode(&constants_);
  set_system_level(true);
}

}  // namespace os_crypt
