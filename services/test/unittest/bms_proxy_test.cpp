/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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
#include <string>
#include <vector>

#include "bms_proxy.h"
#include "errors.h"
#include "comp_config_service_test_mock.h"

using namespace testing;
using namespace testing::ext;

namespace {
class BmsProxyTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
};

void BmsProxyTest::SetUpTestCase() {}
void BmsProxyTest::TearDownTestCase() {}

void BmsProxyTest::SetUp()
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetAllJsonProfileResult = 0;
    OHOS::CompConfigService::g_mockJsonProfileInfos = {};
}

void BmsProxyTest::TearDown()
{
    OHOS::CompConfigService::g_useMockBundleMgr = false;
    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
}
} // namespace

/**
 * @tc.name: TestGetProxy_MockAvailable
 * @tc.desc: GetProxy returns the mock BundleMgr when the mock is enabled.
 */
HWTEST_F(BmsProxyTest, TestGetProxy_MockAvailable, TestSize.Level1)
{
    auto result = OHOS::CompConfigService::BmsProxy::GetProxy();
    EXPECT_NE(result, nullptr);
}

/**
 * @tc.name: TestGetProxy_MockFailure
 * @tc.desc: GetProxy returns nullptr when the mock reports BMS unavailable.
 */
HWTEST_F(BmsProxyTest, TestGetProxy_MockFailure, TestSize.Level1)
{
    OHOS::CompConfigService::g_mockBundleMgrFailure = true;

    auto result = OHOS::CompConfigService::BmsProxy::GetProxy();
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: TestGetProxy_NotUsingMock
 * @tc.desc: Cover branch: g_useMockBundleMgr == false, i.e. the real SystemAbilityManager path.
 */
HWTEST_F(BmsProxyTest, TestGetProxy_NotUsingMock, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = false;

    EXPECT_NO_FATAL_FAILURE(OHOS::CompConfigService::BmsProxy::GetProxy());
}

/**
 * @tc.name: TestGetApplicationInfoV9_ProxyUnavailableReturnsNullopt
 * @tc.desc: Wrappers return std::nullopt when the proxy is unavailable.
 */
HWTEST_F(BmsProxyTest, TestGetApplicationInfoV9_ProxyUnavailableReturnsNullopt, TestSize.Level1)
{
    OHOS::CompConfigService::g_mockBundleMgrFailure = true;

    OHOS::AppExecFwk::ApplicationInfo applicationInfo;
    const auto errCode{OHOS::CompConfigService::BmsProxy::GetApplicationInfoV9(
        "testBundle", 0, 0, applicationInfo)};
    EXPECT_FALSE(errCode.has_value());
}

/**
 * @tc.name: TestGetApplicationInfoV9_MockSucceeds
 * @tc.desc: Wrappers return the raw ErrCode of the dispatched IPC call.
 */
HWTEST_F(BmsProxyTest, TestGetApplicationInfoV9_MockSucceeds, TestSize.Level1)
{
    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;

    OHOS::AppExecFwk::ApplicationInfo applicationInfo;
    const auto errCode{OHOS::CompConfigService::BmsProxy::GetApplicationInfoV9(
        "testBundle", 0, 0, applicationInfo)};
    ASSERT_TRUE(errCode.has_value());
    EXPECT_EQ(*errCode, OHOS::ERR_OK);
    EXPECT_EQ(applicationInfo.bundleName, "testBundle");
}

/**
 * @tc.name: TestGetAllJsonProfile_ReturnsRawErrCode
 * @tc.desc: GetAllJsonProfile wrapper forwards the mock result and profileInfos.
 */
HWTEST_F(BmsProxyTest, TestGetAllJsonProfile_ReturnsRawErrCode, TestSize.Level1)
{
    OHOS::AppExecFwk::JsonProfileInfo profileInfo;
    profileInfo.bundleName = "testBundle";
    profileInfo.profile = "{}";
    OHOS::CompConfigService::g_mockJsonProfileInfos = {profileInfo};
    OHOS::CompConfigService::g_mockGetAllJsonProfileResult = 0;

    std::vector<OHOS::AppExecFwk::JsonProfileInfo> profileInfos;
    const auto errCode{OHOS::CompConfigService::BmsProxy::GetAllJsonProfile(
        OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE, 0, profileInfos)};
    ASSERT_TRUE(errCode.has_value());
    EXPECT_EQ(*errCode, OHOS::ERR_OK);
    ASSERT_EQ(profileInfos.size(), 1);
    EXPECT_EQ(profileInfos[0].bundleName, "testBundle");

    OHOS::CompConfigService::g_mockJsonProfileInfos = {};
}
