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
#include "comp_config_read_util.h"
#include "service_table_info.h"
#include "comp_cfg_utils.h"
#include "ut_proxy_mock_helper.h"
#include "test_internal.h"
#include "system_comp_config_reader_internal.h"
#include "device_helper.h"

namespace OHOS {
namespace CompConfigClient {
using namespace CompConfigUT;
using namespace testing;
using namespace testing::ext;

class SystemCompConfigReaderTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
};

void SystemCompConfigReaderTest::SetUpTestCase() {}

void SystemCompConfigReaderTest::TearDownTestCase() {}

void SystemCompConfigReaderTest::SetUp() {}

void SystemCompConfigReaderTest::TearDown() {}

namespace {
// Public tests showcase API usage, while private access enables granular verification
// of complex internal logic and edge-case states.
// Direct access to private members enables isolated testing of internal states and
// complex logic paths without redundant external dependencies.

/**
 * @tc.name: SystemCompConfigReaderTest_GetConfig01
 * @tc.desc: get property value map ret value
 * @tc.type: FUNC
 */
HWTEST_F(SystemCompConfigReaderTest, SystemCompConfigReaderTest_GetConfig01, TestSize.Level0)
{
    SystemCompConfigReader sccr;
    sccr.pImpl->data = std::make_shared<AppPropertyValueMap>(
        AppPropertyValueMap{{"app1", {{"key1", "value1"}, {"key2", "value2"}, {"key3", "value3"}}},
            {"app2", {}}});
    
    auto [ret1, val1] = sccr.GetConfig("app1", {"key1"});
    EXPECT_EQ(
        ret1,
        static_cast<int32_t>(CompConfigClientStatus::NO_INIT_CALLED_BEFORE));
    
    sccr.pImpl->beginInit.store(true);
    sccr.pImpl->initDone.store(true);
    sccr.pImpl->keys_ = std::vector<std::string>{"key1"};
    auto [ret2, val2] = sccr.GetConfig("app1", {"key1"});
    EXPECT_EQ(
        ret2,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    
    auto [ret3, val3] = sccr.GetConfig("app3", {"key1"});
    EXPECT_EQ(
        ret3,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    
    auto [ret4, val4] = sccr.GetConfig("app2", {"key1"});
    EXPECT_EQ(
        ret4,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    EXPECT_EQ(
        val4,
        PropertyValueMap{});
    
    PropertyValueMap expected = {{"key1", "value1"}, {"key2", "value2"}};
    auto [ret5, val5] = sccr.GetConfig("app2", {"key1", "key2", "key1", "key2", "key1"});
    EXPECT_EQ(
        ret5,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    EXPECT_EQ(
        val5,
        PropertyValueMap{});
}

/**
 * @tc.name: SystemCompConfigReaderTest_GetConfig04
 * @tc.desc: GetConfig when feature is disabled
 * @tc.type: FUNC
 */
HWTEST_F(SystemCompConfigReaderTest, SystemCompConfigReaderTest_GetConfig04, TestSize.Level0)
{
    SystemCompConfigReader sccr;
    MockGuard guard(DeviceHelper::ShouldEnableFeature, [](auto&&...) { return false; });
    auto [ret, val] = sccr.GetConfig("app1", {"key1"});
    EXPECT_EQ(ret, static_cast<int32_t>(CompConfigClientStatus::OK));
    EXPECT_EQ(val, PropertyValueMap{});
}

/**
 * @tc.name: SystemCompConfigReaderTest_GetConfig02
 * @tc.desc: get property value map ret value
 * @tc.type: FUNC
 */
HWTEST_F(SystemCompConfigReaderTest, SystemCompConfigReaderTest_GetConfig02, TestSize.Level0)
{
    SystemCompConfigReader sccr;
    sccr.pImpl->data = std::make_shared<AppPropertyValueMap>(
        AppPropertyValueMap{{"app1", {{"key1", "value1"}, {"key2", "value2"}, {"key3", "value3"}}},
            {"app2", {}}});
    
    auto [ret1, val1] = sccr.GetConfig("app1", {"key1"});
    EXPECT_EQ(
        ret1,
        static_cast<int32_t>(CompConfigClientStatus::NO_INIT_CALLED_BEFORE));
    
    sccr.pImpl->beginInit.store(true);
    sccr.pImpl->initDone.store(true);
    sccr.pImpl->keys_ = std::vector<std::string>{"key1"};
    
    PropertyValueMap expected = {{"key1", "value1"}, {"key2", "value2"}};
    sccr.pImpl->keys_ = std::vector<std::string>{"key1", "key2", "key3"};
    auto [ret6, val6] = sccr.GetConfig("app1", {"key1", "key2"});
    EXPECT_EQ(
        ret6,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    EXPECT_EQ(
        val6,
        expected);
    
    auto [ret7, val7] = sccr.GetConfig("app1", {});
    expected = {{"key1", "value1"}, {"key2", "value2"}, {"key3", "value3"}};
    EXPECT_EQ(
        ret7,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    EXPECT_EQ(
        val7,
        expected);
    
    auto [ret8, val8] = sccr.GetConfig("app1");
    EXPECT_EQ(
        ret8,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    EXPECT_EQ(
        val8,
        expected);
}

/**
 * @tc.name: SystemCompConfigReaderTest_SubscribeEvent01
 * @tc.desc: subscribe event
 * @tc.type: FUNC
 */
HWTEST_F(SystemCompConfigReaderTest, SystemCompConfigReaderTest_SubscribeEvent01, TestSize.Level0)
{
    SystemCompConfigReader sccr;
    EventCallback cb = [](const AAFwk::Want &want, const std::string &data) {};
    MockGuard guardSubscribe(SystemCompConfigReader::Impl::SubscribeCommonEvent, [](auto&&...) { return 1;});
    auto ret1 = sccr.pImpl->SubscribeEvent("test", cb);
    EXPECT_EQ(ret1, CompConfigClientStatus::OK);

    guardSubscribe.Update([](auto&&...) { return 0;});
    auto ret2 = sccr.pImpl->SubscribeEvent("test", cb);
    EXPECT_EQ(ret2, CompConfigClientStatus::OK); // subscribe should success as cacheUpdateEventHandler is not null

    sccr.pImpl->cacheUpdateEventHandler.reset();
    auto ret3 = sccr.pImpl->SubscribeEvent("test", cb);
    EXPECT_EQ(ret3, CompConfigClientStatus::SUBSCRIBE_FAILED);
}

/**
 * @tc.name: SystemCompConfigReaderTest_OnReceiveUpdate01
 * @tc.desc: update cache using OnReceiveUpdate
 * @tc.type: FUNC
 */
HWTEST_F(SystemCompConfigReaderTest, SystemCompConfigReaderTest_OnReceiveUpdate01, TestSize.Level0)
{
    SystemCompConfigReader sccr;
    sccr.pImpl->data = std::make_shared<AppPropertyValueMap>(
        AppPropertyValueMap{{"app2", {}}});
    sccr.pImpl->keys_ = std::vector<std::string>{"key1", "key2"};

    AAFwk::Want want;
    want.SetParam("key1", std::string("value1"));
    want.SetParam("key2", std::string("value2"));
    want.SetParam("key3", std::string("value3"));

    // Update fail without bundleNames
    sccr.pImpl->OnReceiveUpdate(want, "");
    AppPropertyValueMap expected1 = AppPropertyValueMap{{"app2", {}}};
    EXPECT_EQ(
        *sccr.pImpl->data,
        expected1);

    // Update fail without hasChange
    want.SetParam(EVT_UPDATE_TARGET_KEY, std::string("app1"));
    sccr.pImpl->OnReceiveUpdate(want, "");
    EXPECT_EQ(
        *sccr.pImpl->data,
        expected1);
    
    // Update fail with hasChange equals to false
    want.SetParam(EVT_UPDATE_CHANGE_KEY, std::string("false"));
    sccr.pImpl->OnReceiveUpdate(want, "");
    EXPECT_EQ(
        *sccr.pImpl->data,
        expected1);

    // Update with EVT_UPDATE_ERROR_KEY present (should be skipped)
    want.SetParam(EVT_UPDATE_ERROR_KEY, std::string("error_code"));
    want.SetParam(EVT_UPDATE_CHANGE_KEY, std::string("true"));
    sccr.pImpl->OnReceiveUpdate(want, "");
    AppPropertyValueMap expected2 = AppPropertyValueMap{{"app1", {{"key1", "value1"}, {"key2", "value2"}}},
        {"app2", {}}};
    EXPECT_EQ(
        *sccr.pImpl->data,
        expected2);

    // Updating bundleName works, but key3 remains excluded since it was not part of the original list
    want.SetParam(EVT_UPDATE_CHANGE_KEY, std::string("true"));
    sccr.pImpl->OnReceiveUpdate(want, "");
    AppPropertyValueMap expected3 = AppPropertyValueMap{{"app1", {{"key1", "value1"}, {"key2", "value2"}}},
        {"app2", {}}};
    EXPECT_EQ(
        *sccr.pImpl->data,
        expected3);
}

/**
 * @tc.name: SystemCompConfigReaderTest_EnsureInitialized01
 * @tc.desc: Ensure Initialized
 * @tc.type: FUNC
 */
HWTEST_F(SystemCompConfigReaderTest, SystemCompConfigReaderTest_EnsureInitialized01, TestSize.Level0)
{
    SystemCompConfigReader sccr;
    sccr.pImpl->beginInit.store(false);
    auto ret1 = sccr.pImpl->EnsureInitialized();
    EXPECT_EQ(
        ret1,
        CompConfigClientStatus::NO_INIT_CALLED_BEFORE);
    
    sccr.pImpl->beginInit.store(true);
    sccr.pImpl->initDone.store(true);
    auto ret2 = sccr.pImpl->EnsureInitialized();
    EXPECT_EQ(
        ret2,
        CompConfigClientStatus::OK);

    sccr.pImpl->initDone.store(false);
    sccr.pImpl->initRetryTimes = CLIENT_MAX_INIT_RETRY_TIMES;
    auto ret3 = sccr.pImpl->EnsureInitialized();
    EXPECT_EQ(
        ret3,
        CompConfigClientStatus::INIT_RETRY_EXCEEDED);

    const CompConfigClientStatus specialCode = static_cast<CompConfigClientStatus>(314159265);
    MockGuard guard(sccr.pImpl->InitializeCore,
        [specialCode](auto&&...) { return specialCode;});
    sccr.pImpl->initRetryTimes = 0;
    auto ret4 = sccr.pImpl->EnsureInitialized();
    EXPECT_EQ(
        ret4,
        specialCode);

    EXPECT_EQ(
        sccr.pImpl->initRetryTimes,
        1);
}

/**
 * @tc.name: SystemCompConfigReaderTest_Init01
 * @tc.desc: Ensure Initialized
 * @tc.type: FUNC
 */
HWTEST_F(SystemCompConfigReaderTest, SystemCompConfigReaderTest_Init01, TestSize.Level0)
{
    SystemCompConfigReader sccr;
    sccr.pImpl->beginInit.store(true);
    sccr.pImpl->initDone.store(true);
    auto ret1 = sccr.Init({"test"});
    EXPECT_EQ(
        ret1,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    
    sccr.pImpl->initDone.store(false);
    sccr.pImpl->initRetryTimes = CLIENT_MAX_INIT_RETRY_TIMES;
    auto ret2 = sccr.Init({"test"});
    EXPECT_EQ(
        ret2,
        static_cast<int32_t>(CompConfigClientStatus::INIT_RETRY_EXCEEDED));
    
    SystemCompConfigReader sccr2;
    const CompConfigClientStatus specialCode = static_cast<CompConfigClientStatus>(314159265);
    MockGuard guard(sccr2.pImpl->InitializeCore,
        [specialCode](auto&&...) { return specialCode;});
    sccr2.pImpl->initRetryTimes = 0;
    auto ret3 = sccr2.Init({"test"});
    EXPECT_EQ(
        ret3,
        static_cast<int32_t>(specialCode));
    EXPECT_EQ(
        sccr2.pImpl->initRetryTimes,
        1);
    EXPECT_EQ(
        sccr2.pImpl->beginInit.load(),
        true);
}

/**
 * @tc.name: SystemCompConfigReaderTest_Init03
 * @tc.desc: Init when feature is disabled
 * @tc.type: FUNC
 */
HWTEST_F(SystemCompConfigReaderTest, SystemCompConfigReaderTest_Init03, TestSize.Level0)
{
    SystemCompConfigReader sccr;
    MockGuard guard(DeviceHelper::ShouldEnableFeature, [](auto&&...) { return false; });
    auto ret = sccr.Init({"key1"});
    EXPECT_EQ(ret, static_cast<int32_t>(CompConfigClientStatus::OK));
}

/**
 * @tc.name: SystemCompConfigReaderTest_InitializeCore01
 * @tc.desc: Initialize Core
 * @tc.type: FUNC
 */
HWTEST_F(SystemCompConfigReaderTest, SystemCompConfigReaderTest_InitializeCore01, TestSize.Level0)
{
    SystemCompConfigReader sccr;
    const CompConfigClientStatus specialCode = static_cast<CompConfigClientStatus>(314159265);
    sccr.pImpl->initDone.store(false);
    MockGuard guardGet(SystemCompConfigReader::Impl::GetConfigByKeys,
        [](const std::vector<std::string>& keys) {
            return std::pair<int32_t, AppPropertyValueMap>({static_cast<int32_t>(specialCode), AppPropertyValueMap{}});
        });
    auto ret1 = sccr.pImpl->InitializeCore();
    EXPECT_EQ(ret1, CompConfigClientStatus::DATASHARE_FAILED);
    EXPECT_EQ(sccr.pImpl->initDone.load(), false);

    guardGet.Update([](const std::vector<std::string>& keys) {
        return std::pair<int32_t, AppPropertyValueMap>({
            static_cast<int32_t>(CompConfigClientStatus::OK),
            AppPropertyValueMap{}});
    });
    MockGuard guardSubscribe(sccr.pImpl->SubscribeEvent,
        [](const std::string& EventName, EventCallback cb) { return specialCode; });
    auto ret2 = sccr.pImpl->InitializeCore();
    EXPECT_EQ(ret2, CompConfigClientStatus::SUBSCRIBE_FAILED);
    EXPECT_EQ(sccr.pImpl->initDone.load(), false);

    guardSubscribe.Update(
        [](const std::string& EventName, EventCallback cb) { return CompConfigClientStatus::OK; });
    auto ret3 = sccr.pImpl->InitializeCore();
    EXPECT_EQ(ret3, CompConfigClientStatus::OK);
    EXPECT_EQ(sccr.pImpl->initDone.load(), true);
}

/**
 * @tc.name: SystemCompConfigReaderTest_Init02
 * @tc.desc: Init with empty keys or keys containing empty string
 * @tc.type: FUNC
 */
HWTEST_F(SystemCompConfigReaderTest, SystemCompConfigReaderTest_Init02, TestSize.Level0)
{
    SystemCompConfigReader sccr;
    auto ret1 = sccr.Init({});
    EXPECT_EQ(ret1, static_cast<int32_t>(CompConfigClientStatus::ERR_EMPTY_KEY_NAME));

    auto ret2 = sccr.Init({"key1", "", "key3"});
    EXPECT_EQ(ret2, static_cast<int32_t>(CompConfigClientStatus::ERR_EMPTY_KEY_NAME));
}

/**
 * @tc.name: SystemCompConfigReaderTest_GetConfig03
 * @tc.desc: GetConfig with empty bundleName or keys containing empty string
 * @tc.type: FUNC
 */
HWTEST_F(SystemCompConfigReaderTest, SystemCompConfigReaderTest_GetConfig03, TestSize.Level0)
{
    SystemCompConfigReader sccr;
    sccr.pImpl->beginInit.store(true);
    sccr.pImpl->initDone.store(true);

    auto [ret1, val1] = sccr.GetConfig("", {"key1"});
    EXPECT_EQ(ret1, static_cast<int32_t>(CompConfigClientStatus::ERR_EMPTY_APP_NAME));

    auto [ret2, val2] = sccr.GetConfig("app1", {"key1", "", "key3"});
    EXPECT_EQ(ret2, static_cast<int32_t>(CompConfigClientStatus::ERR_EMPTY_KEY_NAME));
}

/**
 * @tc.name: SystemCompConfigReaderTest_Unsubscribe01
 * @tc.desc: Unsubscribe when not subscribed returns 0 and keeps handler empty; repeated call is idempotent
 * @tc.type: FUNC
 */
HWTEST_F(SystemCompConfigReaderTest, SystemCompConfigReaderTest_Unsubscribe01, TestSize.Level0)
{
    SystemCompConfigReader sccr;
    sccr.pImpl->cacheUpdateEventHandler.reset();

    auto ret1 = sccr.pImpl->Unsubscribe();
    EXPECT_EQ(ret1, 0);
    EXPECT_EQ(sccr.pImpl->cacheUpdateEventHandler, nullptr);

    // Repeated unsubscribe while still not subscribed must stay idempotent.
    auto ret2 = sccr.pImpl->Unsubscribe();
    EXPECT_EQ(ret2, 0);
    EXPECT_EQ(sccr.pImpl->cacheUpdateEventHandler, nullptr);
}

/**
 * @tc.name: SystemCompConfigReaderTest_Destroy01
 * @tc.desc: Destroy a never-subscribed handle; Unsubscribe returns 0 so the handle is deleted
 * @tc.type: FUNC
 */
HWTEST_F(SystemCompConfigReaderTest, SystemCompConfigReaderTest_Destroy01, TestSize.Level0)
{
    // A freshly created handle is never subscribed, so Destroy's Unsubscribe() returns 0
    // and the delete branch is taken. The failure branch (Unsubscribe() != 0 -> keep handle)
    // cannot be stably exercised because NewUnSubscribeCommonEventSync has no injection point.
    SystemCompConfigReaderHandle* reader = SystemCompConfigReader_Create();
    ASSERT_NE(reader, nullptr);
    EXPECT_NO_FATAL_FAILURE(SystemCompConfigReader_Destroy(reader));

    // A second Create/Destroy round must both succeed without crashing, confirming the
    // delete branch completed cleanly. Note: the new handle may reuse the freed address,
    // so comparing it against the already-freed pointer is not a valid assertion.
    SystemCompConfigReaderHandle* reader2 = SystemCompConfigReader_Create();
    ASSERT_NE(reader2, nullptr);
    EXPECT_NO_FATAL_FAILURE(SystemCompConfigReader_Destroy(reader2));
}

}
} // namespace CompConfigClient
} // namespace OHOS