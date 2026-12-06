/*
 * Copyright (C) 2026 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "vendor_tag_utils.h"

#include <gtest/gtest.h>
#include <system/camera_metadata.h>

namespace android {
namespace google_camera_hal {
namespace {

constexpr uint32_t kTestVendorTagId1 = 0x80000000;
constexpr uint32_t kTestVendorTagId2 = 0x80000001;

class VendorTagUtilsTest : public ::testing::Test {
 protected:
  VendorTagUtilsTest() {
    VendorTagManager::GetInstance().Reset();
  }
  ~VendorTagUtilsTest() override {
    VendorTagManager::GetInstance().Reset();
  }
};

TEST_F(VendorTagUtilsTest,
       AddTagsRegistersVendorTagsInManagerAndCameraMetadata) {
  std::vector<VendorTagSection> sections = {
      {.section_name = "com.google.nexus.experimental.test_section",
       .tags =
           {
               {.tag_id = kTestVendorTagId1,
                .tag_name = "test_tag_1",
                .tag_type = CameraMetadataType::kByte},
               {.tag_id = kTestVendorTagId2,
                .tag_name = "test_tag_2",
                .tag_type = CameraMetadataType::kInt32},
           }},
  };

  EXPECT_EQ(VendorTagManager::GetInstance().AddTags(sections), OK);

  // Verify VendorTagManager methods return correct results
  EXPECT_EQ(VendorTagManager::GetInstance().GetCount(), 2);

  std::vector<uint32_t> tags(2);
  VendorTagManager::GetInstance().GetAllTags(tags.data());
  EXPECT_EQ(tags.size(), 2u);

  EXPECT_STREQ(VendorTagManager::GetInstance().GetSectionName(kTestVendorTagId1),
               "com.google.nexus.experimental.test_section");
  EXPECT_STREQ(VendorTagManager::GetInstance().GetTagName(kTestVendorTagId1),
               "test_tag_1");
  EXPECT_EQ(VendorTagManager::GetInstance().GetTagType(kTestVendorTagId1),
            static_cast<int>(CameraMetadataType::kByte));

  EXPECT_STREQ(VendorTagManager::GetInstance().GetSectionName(kTestVendorTagId2),
               "com.google.nexus.experimental.test_section");
  EXPECT_STREQ(VendorTagManager::GetInstance().GetTagName(kTestVendorTagId2),
               "test_tag_2");
  EXPECT_EQ(VendorTagManager::GetInstance().GetTagType(kTestVendorTagId2),
            static_cast<int>(CameraMetadataType::kInt32));

  VendorTagInfo tag_info;
  EXPECT_EQ(
      VendorTagManager::GetInstance().GetTagInfo(kTestVendorTagId1, &tag_info),
      OK);
  EXPECT_EQ(tag_info.tag_id, kTestVendorTagId1);
  EXPECT_EQ(tag_info.section_name,
            "com.google.nexus.experimental.test_section");
  EXPECT_EQ(tag_info.tag_name, "test_tag_1");
  EXPECT_EQ(tag_info.tag_type, static_cast<int>(CameraMetadataType::kByte));

  uint32_t queried_tag_id = 0;
  EXPECT_EQ(VendorTagManager::GetInstance().GetTag(
                "com.google.nexus.experimental.test_section", "test_tag_1",
                &queried_tag_id),
            OK);
  EXPECT_EQ(queried_tag_id, kTestVendorTagId1);

  // Verify libcamera_metadata functions return corresponding results
  EXPECT_STREQ(get_camera_metadata_section_name(kTestVendorTagId1),
               "com.google.nexus.experimental.test_section");
  EXPECT_STREQ(get_camera_metadata_tag_name(kTestVendorTagId1), "test_tag_1");
  EXPECT_EQ(get_camera_metadata_tag_type(kTestVendorTagId1), TYPE_BYTE);

  EXPECT_STREQ(get_camera_metadata_section_name(kTestVendorTagId2),
               "com.google.nexus.experimental.test_section");
  EXPECT_STREQ(get_camera_metadata_tag_name(kTestVendorTagId2), "test_tag_2");
  EXPECT_EQ(get_camera_metadata_tag_type(kTestVendorTagId2), TYPE_INT32);
}

TEST_F(VendorTagUtilsTest, ResetClearsAllVendorTags) {
  std::vector<VendorTagSection> sections = {
      {.section_name = "com.google.nexus.experimental.test_section",
       .tags =
           {
               {.tag_id = kTestVendorTagId1,
                .tag_name = "test_tag_1",
                .tag_type = CameraMetadataType::kByte},
           }},
  };

  EXPECT_EQ(VendorTagManager::GetInstance().AddTags(sections), OK);
  EXPECT_EQ(VendorTagManager::GetInstance().GetCount(), 1);

  VendorTagManager::GetInstance().Reset();

  // Verify VendorTagManager methods return reset state
  EXPECT_EQ(VendorTagManager::GetInstance().GetCount(), 0);
  EXPECT_STREQ(VendorTagManager::GetInstance().GetSectionName(kTestVendorTagId1),
               "unknown");
  EXPECT_STREQ(VendorTagManager::GetInstance().GetTagName(kTestVendorTagId1),
               "unknown");
  EXPECT_EQ(VendorTagManager::GetInstance().GetTagType(kTestVendorTagId1), -1);

  VendorTagInfo tag_info;
  EXPECT_NE(
      VendorTagManager::GetInstance().GetTagInfo(kTestVendorTagId1, &tag_info),
      OK);

  uint32_t queried_tag_id = 0;
  EXPECT_NE(VendorTagManager::GetInstance().GetTag(
                "com.google.nexus.experimental.test_section", "test_tag_1",
                &queried_tag_id),
            OK);

  // Verify libcamera_metadata functions return null/error after reset
  EXPECT_EQ(get_camera_metadata_section_name(kTestVendorTagId1), nullptr);
  EXPECT_EQ(get_camera_metadata_tag_name(kTestVendorTagId1), nullptr);
  EXPECT_EQ(get_camera_metadata_tag_type(kTestVendorTagId1), -1);
}

}  // namespace
}  // namespace google_camera_hal
}  // namespace android
