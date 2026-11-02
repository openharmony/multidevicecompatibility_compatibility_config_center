/*
 * Copyright (c) 2026-2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gtest/gtest.h>
#include <fstream>
#include <filesystem>
#include "device_helper.h"
#include "comp_cfg_utils.h"
#include "version_utils.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigCommon;

namespace {

const std::string TEST_CONFIG_DIR = "/data/test/config/";

class DeviceHelperTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static std::string testDir_;
    static std::string foldStatusPath_;
};

std::string DeviceHelperTest::testDir_ = "";
std::string DeviceHelperTest::foldStatusPath_ = "";

void DeviceHelperTest::SetUpTestCase()
{
    testDir_ = TEST_CONFIG_DIR;
    foldStatusPath_ = testDir_ + VersionUtils::FOLD_STATUS_FILENAME;
    std::filesystem::create_directories(testDir_);
}

void DeviceHelperTest::TearDownTestCase()
{
    std::filesystem::remove_all(testDir_);
}

void DeviceHelperTest::SetUp()
{
    OHOS::system::g_mockGetParameterReturnValue = "";
}

void DeviceHelperTest::TearDown()
{
    if (std::filesystem::exists(foldStatusPath_)) {
        std::filesystem::remove(foldStatusPath_);
    }
    OHOS::system::ClearMockParameters();
}

}

HWTEST_F(DeviceHelperTest, GetFoldScreenStatus_EmptyParameter, TestSize.Level1)
{
    OHOS::system::g_mockGetParameterReturnValue = "";
    auto result = DeviceHelper::GetFoldScreenStatus(TEST_CONFIG_DIR);
    EXPECT_EQ(result, "NO_FOLD");
}

HWTEST_F(DeviceHelperTest, GetFoldScreenStatus_RealpathFail, TestSize.Level1)
{
    OHOS::system::g_mockGetParameterReturnValue = "foldType1";
    auto result = DeviceHelper::GetFoldScreenStatus("/nonexistent/path/");
    EXPECT_EQ(result, "NO_FOLD");
}

HWTEST_F(DeviceHelperTest, GetFoldScreenStatus_FileNotFound, TestSize.Level1)
{
    OHOS::system::g_mockGetParameterReturnValue = "foldType1";
    auto result = DeviceHelper::GetFoldScreenStatus("/data/test/");
    EXPECT_EQ(result, "NO_FOLD");
}

HWTEST_F(DeviceHelperTest, GetFoldScreenStatus_FileEmpty, TestSize.Level1)
{
    OHOS::system::g_mockGetParameterReturnValue = "foldType1";
    std::ofstream file(foldStatusPath_);
    file.close();
    auto result = DeviceHelper::GetFoldScreenStatus(testDir_);
    EXPECT_EQ(result, "NO_FOLD");
}

HWTEST_F(DeviceHelperTest, GetFoldScreenStatus_InvalidJson, TestSize.Level1)
{
    OHOS::system::g_mockGetParameterReturnValue = "foldType1";
    std::ofstream file(foldStatusPath_);
    file << "invalid json content";
    file.close();
    auto result = DeviceHelper::GetFoldScreenStatus(testDir_);
    EXPECT_EQ(result, "NO_FOLD");
}

HWTEST_F(DeviceHelperTest, GetFoldScreenStatus_TypeCodeNotFound, TestSize.Level1)
{
    OHOS::system::g_mockGetParameterReturnValue = "unknownType";
    std::ofstream file(foldStatusPath_);
    file << "{\"otherType\": \"folded\"}";
    file.close();
    auto result = DeviceHelper::GetFoldScreenStatus(testDir_);
    EXPECT_EQ(result, "NO_FOLD");
}

HWTEST_F(DeviceHelperTest, GetFoldScreenStatus_NormalWithDotInType, TestSize.Level1)
{
    OHOS::system::g_mockGetParameterReturnValue = "foldType1,extra";
    std::ofstream file(foldStatusPath_);
    file << "{\"foldType1\": \"unfolded\"}";
    file.close();
    auto result = DeviceHelper::GetFoldScreenStatus(testDir_);
    EXPECT_EQ(result, "unfolded");
}

HWTEST_F(DeviceHelperTest, GetFoldScreenStatus_Normal, TestSize.Level1)
{
    OHOS::system::g_mockGetParameterReturnValue = "innerFold";
    std::ofstream file(foldStatusPath_);
    file << "{\"innerFold\": \"folded\"}";
    file.close();
    auto result = DeviceHelper::GetFoldScreenStatus(testDir_);
    EXPECT_EQ(result, "folded");
}

// NOTE: DeviceHelper::GetDeviceType/GetAlternateModeDeviceType read the mocked
// system parameter on every call (no static cache). Each test sets the mock
// value it needs and verifies the current parameter is reflected. The
// fold-screen tests above use a different key (const.window.foldscreen.type),
// so there is no interference.

HWTEST_F(DeviceHelperTest, GetDeviceType_DefaultUnknown, TestSize.Level1)
{
    OHOS::system::g_mockGetParameterReturnValue = "";
    auto result = DeviceHelper::GetDeviceType();
    EXPECT_EQ(result, "unknown");
}

HWTEST_F(DeviceHelperTest, GetDeviceType_WithValue, TestSize.Level1)
{
    OHOS::system::g_mockGetParameterReturnValue = "tablet";
    auto result = DeviceHelper::GetDeviceType();
    EXPECT_EQ(result, "tablet");
}

HWTEST_F(DeviceHelperTest, GetAlternateModeDeviceType_DefaultEmpty, TestSize.Level1)
{
    OHOS::system::g_mockGetParameterReturnValue = "";
    auto result = DeviceHelper::GetAlternateModeDeviceType();
    EXPECT_EQ(result, "");
}

HWTEST_F(DeviceHelperTest, HasAlternateMode_BothValid, TestSize.Level1)
{
    OHOS::system::SetMockParameter("persist.sceneboard.ispcmode", DeviceHelper::PERSIST_SCENEBOARD_ISPCMODE_TRUE);
    OHOS::system::SetMockParameter("const.sceneboard.mainmode", DeviceHelper::MAIN_MODE_TABLET);
    auto result = DeviceHelper::HasAlternateMode_();
    EXPECT_TRUE(result);
    OHOS::system::ClearMockParameters();
}

HWTEST_F(DeviceHelperTest, HasAlternateMode_BothValid_FalseAndOne, TestSize.Level1)
{
    OHOS::system::SetMockParameter("persist.sceneboard.ispcmode", DeviceHelper::PERSIST_SCENEBOARD_ISPCMODE_FALSE);
    OHOS::system::SetMockParameter("const.sceneboard.mainmode", DeviceHelper::MAIN_MODE_2IN1);
    auto result = DeviceHelper::HasAlternateMode_();
    EXPECT_TRUE(result);
    OHOS::system::ClearMockParameters();
}

HWTEST_F(DeviceHelperTest, HasAlternateMode_EmptyPersistSceneboardIspcmode, TestSize.Level1)
{
    OHOS::system::SetMockParameter("persist.sceneboard.ispcmode", "");
    OHOS::system::SetMockParameter("const.sceneboard.mainmode", DeviceHelper::MAIN_MODE_TABLET);
    auto result = DeviceHelper::HasAlternateMode_();
    EXPECT_FALSE(result);
    OHOS::system::ClearMockParameters();
}

HWTEST_F(DeviceHelperTest, HasAlternateMode_EmptyMainmode, TestSize.Level1)
{
    OHOS::system::SetMockParameter("persist.sceneboard.ispcmode", DeviceHelper::PERSIST_SCENEBOARD_ISPCMODE_TRUE);
    OHOS::system::SetMockParameter("const.sceneboard.mainmode", "");
    auto result = DeviceHelper::HasAlternateMode_();
    EXPECT_FALSE(result);
    OHOS::system::ClearMockParameters();
}

HWTEST_F(DeviceHelperTest, HasAlternateMode_InvalidPersistSceneboardIspcmode, TestSize.Level1)
{
    OHOS::system::SetMockParameter("persist.sceneboard.ispcmode", "invalid");
    OHOS::system::SetMockParameter("const.sceneboard.mainmode", DeviceHelper::MAIN_MODE_TABLET);
    auto result = DeviceHelper::HasAlternateMode_();
    EXPECT_FALSE(result);
    OHOS::system::ClearMockParameters();
}

HWTEST_F(DeviceHelperTest, HasAlternateMode_InvalidMainmode, TestSize.Level1)
{
    OHOS::system::SetMockParameter("persist.sceneboard.ispcmode", DeviceHelper::PERSIST_SCENEBOARD_ISPCMODE_TRUE);
    OHOS::system::SetMockParameter("const.sceneboard.mainmode", "invalid");
    auto result = DeviceHelper::HasAlternateMode_();
    EXPECT_FALSE(result);
    OHOS::system::ClearMockParameters();
}

HWTEST_F(DeviceHelperTest, HasAlternateMode_MainmodeOutOfRange, TestSize.Level1)
{
    OHOS::system::SetMockParameter("persist.sceneboard.ispcmode", DeviceHelper::PERSIST_SCENEBOARD_ISPCMODE_TRUE);
    OHOS::system::SetMockParameter("const.sceneboard.mainmode", "2");
    auto result = DeviceHelper::HasAlternateMode_();
    EXPECT_FALSE(result);
    OHOS::system::ClearMockParameters();
}