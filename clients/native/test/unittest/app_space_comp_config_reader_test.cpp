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
#include <chrono>
#include "ut_proxy_mock_helper.h"
#include "comp_config_read_util.h"
#include "service_table_info.h"
#include "common_event_manager.h"
#include "app_space_comp_config_reader_internal.h"
#include "device_helper.h"

namespace OHOS {
namespace CompConfigClient {
using namespace CompConfigUT;
using namespace testing;
using namespace testing::ext;
using Impl = AppSpaceCompConfigReader_::Impl;

class AppSpaceCompConfigReaderTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
};

void AppSpaceCompConfigReaderTest::SetUpTestCase() {}

void AppSpaceCompConfigReaderTest::TearDownTestCase() {}

void AppSpaceCompConfigReaderTest::SetUp() {}

void AppSpaceCompConfigReaderTest::TearDown()
{
    Impl::beginInit.store(false);
    Impl::initDone.store(false);
    Impl::initRetryTimes = 0;
}

namespace {

// Public tests showcase API usage, while private access enables granular verification
// of complex internal logic and edge-case states.
// Direct access to private members enables isolated testing of internal states and
// complex logic paths without redundant external dependencies.

/**
 * @tc.name: AppSpaceCompConfigReaderTest_GetConfig01
 * @tc.desc: get property value map ret value
 * @tc.type: FUNC
 */
HWTEST_F(AppSpaceCompConfigReaderTest, AppSpaceCompConfigReaderTest_GetConfig01, TestSize.Level0)
{
    auto [ret1, val1] = AppSpaceCompConfigReader::GetConfig("key1");
    EXPECT_EQ(
        ret1,
        static_cast<int32_t>(CompConfigClientStatus::NO_INIT_CALLED_BEFORE));
    Impl::beginInit.store(true);
    Impl::initDone.store(true);
    Impl::data = std::make_shared<PropertyValueMap>(
        PropertyValueMap{{"key1", "value1"}, {"key2", "value2"}, {"key3", "value3"}});

    auto [ret2, val2] = AppSpaceCompConfigReader::GetConfig("key1");
    EXPECT_EQ(
        ret2,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    EXPECT_EQ(
        val2,
        "value1");
    
    auto [ret3, val3] = AppSpaceCompConfigReader::GetConfig("key4");
    EXPECT_EQ(
        ret3,
        static_cast<int32_t>(CompConfigClientStatus::INVALID_KEY));
}

/**
 * @tc.name: AppSpaceCompConfigReaderTest_SubscribeEvent01
 * @tc.desc: subscribe event
 * @tc.type: FUNC
 */
HWTEST_F(AppSpaceCompConfigReaderTest, AppSpaceCompConfigReaderTest_SubscribeEvent01, TestSize.Level0)
{
    EventCallback cb = [](const AAFwk::Want& want, const std::string& data) {};
    MockGuard guardSubscribe(Impl::SubscribeCommonEvent, [](auto&&...) { return 1;});
    auto ret1 = Impl::SubscribeEvent("test", cb);
    EXPECT_EQ(ret1, CompConfigClientStatus::OK);

    guardSubscribe.Update([](auto&&...) { return 0;});
    auto ret2 = Impl::SubscribeEvent("test", cb);
    EXPECT_EQ(ret2, CompConfigClientStatus::OK); // subscribe should success as cacheUpdateEventHandler is not null

    Impl::cacheUpdateEventHandler.reset();
    guardSubscribe.Update([](auto&&...) { return 0;});
    auto ret3 = Impl::SubscribeEvent("test", cb);
    EXPECT_EQ(ret3, CompConfigClientStatus::SUBSCRIBE_FAILED);
}

/**
 * @tc.name: AppSpaceCompConfigReaderTest_OnReceiveUpdate01
 * @tc.desc: receive event and update data
 * @tc.type: FUNC
 */
HWTEST_F(AppSpaceCompConfigReaderTest, AppSpaceCompConfigReaderTest_OnReceiveUpdate01, TestSize.Level0)
{
    Impl::data = std::make_shared<PropertyValueMap>(PropertyValueMap{});

    AAFwk::Want want;
    want.SetParam("key1", std::string("value1"));
    want.SetParam("key2", std::string("value2"));
    want.SetParam("key3", std::string("value3"));

    // update fail without hasChange
    Impl::OnReceiveUpdate(want, "");
    PropertyValueMap expected1 = PropertyValueMap{};
    EXPECT_EQ(
        *Impl::data,
        expected1);

    // update fail with hasChange equals to false
    want.SetParam(EVT_UPDATE_CHANGE_KEY, std::string("false"));
    Impl::OnReceiveUpdate(want, "");
    EXPECT_EQ(
        *Impl::data,
        expected1);

    // update success
    want.SetParam(EVT_UPDATE_CHANGE_KEY, std::string("true"));
    Impl::OnReceiveUpdate(want, "");
    PropertyValueMap expected2 = PropertyValueMap{{"key1", "value1"}, {"key2", "value2"},
        {"key3", "value3"}};
    EXPECT_EQ(
        *Impl::data,
        expected2);
}

/**
 * @tc.name: AppSpaceCompConfigReaderTest_OnReceiveUpdate02
 * @tc.desc: receive event with EVT_UPDATE_ERROR_KEY
 * @tc.type: FUNC
 */
HWTEST_F(AppSpaceCompConfigReaderTest, AppSpaceCompConfigReaderTest_OnReceiveUpdate02, TestSize.Level0)
{
    Impl::data = std::make_shared<PropertyValueMap>(PropertyValueMap{});

    AAFwk::Want want;
    want.SetParam(EVT_UPDATE_ERROR_KEY, std::string("error_code"));
    want.SetParam("key1", std::string("value1"));
    want.SetParam(EVT_UPDATE_CHANGE_KEY, std::string("true"));

    Impl::OnReceiveUpdate(want, "");

    PropertyValueMap expected = PropertyValueMap{{"key1", "value1"}};
    EXPECT_EQ(*Impl::data, expected);
}

/**
 * @tc.name: AppSpaceCompConfigReaderTest_EnsureInitialized01
 * @tc.desc: Ensure Initialized
 * @tc.type: FUNC
 */
HWTEST_F(AppSpaceCompConfigReaderTest, AppSpaceCompConfigReaderTest_EnsureInitialized01, TestSize.Level0)
{
    Impl::beginInit.store(false);
    auto ret1 = Impl::EnsureInitialized();
    EXPECT_EQ(
        ret1,
        CompConfigClientStatus::NO_INIT_CALLED_BEFORE);
    
    Impl::beginInit.store(true);
    Impl::initDone.store(true);
    auto ret2 = Impl::EnsureInitialized();
    EXPECT_EQ(
        ret2,
        CompConfigClientStatus::OK);
    
    Impl::initDone.store(false);
    Impl::initRetryTimes = CLIENT_MAX_INIT_RETRY_TIMES;
    auto ret3 = Impl::EnsureInitialized();
    EXPECT_EQ(
        ret3,
        CompConfigClientStatus::INIT_RETRY_EXCEEDED);
    
    const CompConfigClientStatus specialCode = static_cast<CompConfigClientStatus>(314159265);
    Impl::initDone.store(false);
    MockGuard guard(Impl::InitializeCore,
        [specialCode](auto&&...) { return specialCode;});
    Impl::initRetryTimes = 0;
    auto ret4 = Impl::EnsureInitialized();
    EXPECT_EQ(
        ret4,
        specialCode);
    
    EXPECT_EQ(
        Impl::initRetryTimes,
        1);
}

/**
 * @tc.name: AppSpaceCompConfigReaderTest_Init01
 * @tc.desc: Ensure Initialized
 * @tc.type: FUNC
 */
HWTEST_F(AppSpaceCompConfigReaderTest, AppSpaceCompConfigReaderTest_Init01, TestSize.Level0)
{
    Impl::beginInit.store(true);
    Impl::initDone.store(true);
    auto ret1 = AppSpaceCompConfigReader::Init("test");
    EXPECT_EQ(
        ret1,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    
    Impl::initDone.store(false);
    Impl::initRetryTimes = CLIENT_MAX_INIT_RETRY_TIMES;
    auto ret2 = AppSpaceCompConfigReader::Init("test");
    EXPECT_EQ(
        ret2,
        static_cast<int32_t>(CompConfigClientStatus::INIT_RETRY_EXCEEDED));
    
    Impl::initDone.store(false);
    Impl::initRetryTimes = 0;
    MockGuard guardInit(Impl::InitializeCore,
        [](auto&&...) { return CompConfigClientStatus::OK; });
    auto ret3 = AppSpaceCompConfigReader::Init("test");
    EXPECT_EQ(
        ret3,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    EXPECT_EQ(
        Impl::initRetryTimes,
        1);
    EXPECT_EQ(
        Impl::beginInit.load(),
        true);
}

/**
 * @tc.name: AppSpaceCompConfigReaderTest_InitializeCore01
 * @tc.desc: Initialize Core
 * @tc.type: FUNC
 */
HWTEST_F(AppSpaceCompConfigReaderTest, AppSpaceCompConfigReaderTest_InitializeCore01, TestSize.Level0)
{
    const CompConfigClientStatus specialCode = static_cast<CompConfigClientStatus>(314159265);
    Impl::initDone.store(false);
    MockGuard guardGet(Impl::GetConfigByApp,
        [](const std::string& bundleName) {
            return std::pair<int32_t, PropertyValueMap>({static_cast<int32_t>(specialCode), PropertyValueMap{}});
        });
    auto ret1 = Impl::InitializeCore();
    EXPECT_EQ(ret1, CompConfigClientStatus::DATASHARE_FAILED);
    EXPECT_EQ(Impl::initDone.load(), false);

    guardGet.Update([](const std::string& bundleName) {
        return std::pair<int32_t, PropertyValueMap>({
            static_cast<int32_t>(CompConfigClientStatus::OK), PropertyValueMap{}});
    });
    MockGuard guardSubscribe(Impl::SubscribeEvent,
        [](const std::string& EventName, EventCallback cb) { return specialCode; });
    auto ret2 = Impl::InitializeCore();
    EXPECT_EQ(ret2, CompConfigClientStatus::SUBSCRIBE_FAILED);
    EXPECT_EQ(Impl::initDone.load(), false);

    guardSubscribe.Update(
        [](const std::string& EventName, EventCallback cb) { return CompConfigClientStatus::OK; });
    auto ret3 = Impl::InitializeCore();
    EXPECT_EQ(ret3, CompConfigClientStatus::OK);
    EXPECT_EQ(Impl::initDone.load(), true);
}

/**
 * @tc.name: AppSpaceCompConfigReaderTest_Init02
 * @tc.desc: Init with empty bundleName
 * @tc.type: FUNC
 */
HWTEST_F(AppSpaceCompConfigReaderTest, AppSpaceCompConfigReaderTest_Init02, TestSize.Level0)
{
    auto ret1 = AppSpaceCompConfigReader::Init("");
    EXPECT_EQ(ret1, static_cast<int32_t>(CompConfigClientStatus::ERR_EMPTY_APP_NAME));
}

/**
 * @tc.name: AppSpaceCompConfigReaderTest_Init03
 * @tc.desc: Init when feature is disabled
 * @tc.type: FUNC
 */
HWTEST_F(AppSpaceCompConfigReaderTest, AppSpaceCompConfigReaderTest_Init03, TestSize.Level0)
{
    MockGuard guard(DeviceHelper::ShouldEnableFeature, [](auto&&...) { return false; });
    auto ret = AppSpaceCompConfigReader::Init("test_bundle");
    EXPECT_EQ(ret, static_cast<int32_t>(CompConfigClientStatus::OK));
}

/**
 * @tc.name: AppSpaceCompConfigReaderTest_GetConfig02
 * @tc.desc: GetConfig with empty key
 * @tc.type: FUNC
 */
HWTEST_F(AppSpaceCompConfigReaderTest, AppSpaceCompConfigReaderTest_GetConfig02, TestSize.Level0)
{
    Impl::beginInit.store(true);
    Impl::initDone.store(true);
    Impl::data = std::make_shared<PropertyValueMap>(
        PropertyValueMap{{"key1", "value1"}, {"key2", "value2"}});

    auto [ret1, val1] = AppSpaceCompConfigReader::GetConfig("");
    EXPECT_EQ(ret1, static_cast<int32_t>(CompConfigClientStatus::ERR_EMPTY_KEY_NAME));
}

/**
 * @tc.name: AppSpaceCompConfigReaderTest_GetConfig03
 * @tc.desc: GetConfig when feature is disabled
 * @tc.type: FUNC
 */
HWTEST_F(AppSpaceCompConfigReaderTest, AppSpaceCompConfigReaderTest_GetConfig03, TestSize.Level0)
{
    MockGuard guard(DeviceHelper::ShouldEnableFeature, [](auto&&...) { return false; });
    auto [ret, val] = AppSpaceCompConfigReader::GetConfig("key1");
    EXPECT_EQ(ret, static_cast<int32_t>(CompConfigClientStatus::OK));
    EXPECT_EQ(val, "");
}

}
} // namespace CompConfigClient
} // namespace OHOS