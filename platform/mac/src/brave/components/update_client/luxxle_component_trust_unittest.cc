// Copyright 2026 The Luxxle Authors. All rights reserved.
// This Source Code Form is subject to the Mozilla Public License, v. 2.0.

#include "base/base_paths.h"
#include "base/files/file_util.h"
#include "base/files/scoped_temp_dir.h"
#include "base/path_service.h"
#include "base/strings/string_number_conversions.h"
#include "build/build_config.h"
#include "components/crx_file/crx_verifier.h"
#include "testing/gtest/include/gtest/gtest.h"

#if BUILDFLAG(IS_WIN) || BUILDFLAG(IS_MAC)
namespace {

TEST(LuxxleComponentTrustTest,
     RequiresPinnedComponentAndPublisherAndIntactData) {
  base::FilePath root;
  ASSERT_TRUE(base::PathService::Get(base::DIR_SRC_TEST_DATA_ROOT, &root));
  root = root.AppendASCII("brave/test/data/luxxle_component_trust");
  std::vector<uint8_t> hash;
  ASSERT_TRUE(base::HexStringToBytes(
      "216aa38daa282ca80f5b0c2b78e1a860e01af2a5fd0204e460e2a32ddb6a4d63",
      &hash));
  const auto format = crx_file::VerifierFormat::CRX3_WITH_PUBLISHER_PROOF;
  const auto good = root.AppendASCII("catalog.crx");
  const auto no_publisher = root.AppendASCII("catalog_without_publisher.crx");
  std::string id;
  EXPECT_EQ(crx_file::VerifierResult::OK_FULL,
            crx_file::Verify(good, format, {hash}, {}, nullptr, &id, nullptr));
  EXPECT_EQ(id, "cbgkkdinkkcicmkiapflamclhiobkiga");
  EXPECT_EQ(crx_file::VerifierResult::ERROR_REQUIRED_PROOF_MISSING,
            crx_file::Verify(good, format, {std::vector<uint8_t>(32, 0)}, {},
                             nullptr, nullptr, nullptr));
  EXPECT_EQ(crx_file::VerifierResult::OK_FULL,
            crx_file::Verify(no_publisher, crx_file::VerifierFormat::CRX3,
                             {hash}, {}, nullptr, nullptr, nullptr));
  EXPECT_EQ(crx_file::VerifierResult::ERROR_REQUIRED_PROOF_MISSING,
            crx_file::Verify(no_publisher, format, {hash}, {}, nullptr, nullptr,
                             nullptr));

  base::ScopedTempDir temp;
  ASSERT_TRUE(temp.CreateUniqueTempDir());
  std::string bytes;
  ASSERT_TRUE(base::ReadFileToString(good, &bytes));
  ASSERT_FALSE(bytes.empty());
  bytes.back() ^= 1;
  const auto altered = temp.GetPath().AppendASCII("altered.crx");
  ASSERT_TRUE(base::WriteFile(altered, bytes));
  EXPECT_EQ(
      crx_file::VerifierResult::ERROR_SIGNATURE_VERIFICATION_FAILED,
      crx_file::Verify(altered, format, {hash}, {}, nullptr, nullptr, nullptr));
}

}  // namespace
#endif
