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

void AppSpaceCompConfigReaderTest::TearDown() {}

namespace {

/**
 * @tc.name: AppSpaceCompConfigReaderTest_GetConfigPerf01
 * @tc.desc: get property value map performance benchmark test with mock data
 * @tc.type: FUNC
 */
HWTEST_F(AppSpaceCompConfigReaderTest, AppSpaceCompConfigReaderTest_GetConfigPerf01, TestSize.Level1)
{
    Impl::beginInit.store(true);
    Impl::initDone.store(true);

    std::string strPerf(100, 'a');
    Impl::data = std::make_shared<PropertyValueMap>(
        PropertyValueMap{{"key1", "value1"}, {"key2", "value2"}, {"key3", "value3"},
        {"keyPerf", strPerf}});
    
    auto [ret1, val1] = AppSpaceCompConfigReader::GetConfig("key1");
    EXPECT_EQ(
        ret1,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    
    EXPECT_EQ(
        val1,
        "value1");
    
    const int32_t times = 1000;
    auto start = std::chrono::high_resolution_clock::now();
    int32_t retPerf;
    std::string valPerf;
    for (int32_t i = 0; i < times; i++) {
        std::tie(retPerf, valPerf) = AppSpaceCompConfigReader::GetConfig("keyPerf");
    }
    auto end = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double, std::milli>(end - start).count();

    printf("[ PERF     ] AppSpaceCompConfigReader::GetConfig runs %d times in %f ms, "
        "avg %.3f ms/op, returns %lu bytes/op\n",
        times, elapsed, elapsed / times, valPerf.size());
    printf("[ CHECK    ] %.3f may < 0.01\n", elapsed / times);

    if (HiLogIsLoggable(CLABEL.domain, CLABEL.tag, LOG_DEBUG)) {
        printf("[ CARE     ] debug level hilog is on !\n\n");
    }
}

/**
 * @tc.name: AppSpaceCompConfigReaderTest_GetConfigPerf02
 * @tc.desc: get property value map performance benchmark test with on-disk dataset
 * @tc.type: FUNC
 */
HWTEST_F(AppSpaceCompConfigReaderTest, AppSpaceCompConfigReaderTest_GetConfigPerf02, TestSize.Level1)
{
    std::string targetApp = "com.sina.weibo.stage";
    std::string targetKey = "modeOptions";
    Impl::beginInit.store(true);
    Impl::initDone.store(false);
    Impl::bundleName = targetApp;
    auto retInit = AppSpaceCompConfigReader::Init(targetApp);

    EXPECT_EQ(
        retInit,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    
    auto [retGetConfig, valGetConfig] = AppSpaceCompConfigReader::GetConfig(targetKey);
    printf("[ CHECK    ] %d may == 0\n", retGetConfig);
    printf("[ CHECK    ] %lu may > 0\n", valGetConfig.size());

    const int32_t times = 1000;
    auto start = std::chrono::high_resolution_clock::now();
    int32_t retPerf;
    std::string valPerf;
    for (int32_t i = 0; i < times; i++) {
        std::tie(retPerf, valPerf) = AppSpaceCompConfigReader::GetConfig(targetKey);
    }
    auto end = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double, std::milli>(end - start).count();

    printf("[ PERF     ] AppSpaceCompConfigReader::GetConfig runs %d times in %f ms, "
        "avg %.3f ms/op, returns %lu bytes/op with status %d\n",
        times, elapsed, elapsed / times, valPerf.size(), retPerf);
    printf("[ CHECK    ] %.3f may < 0.01\n", elapsed / times);

    if (HiLogIsLoggable(CLABEL.domain, CLABEL.tag, LOG_DEBUG)) {
        printf("[ CARE     ] debug level hilog is on !\n\n");
    }
}

/**
 * @tc.name: AppSpaceCompConfigReaderTest_InitPerf01
 * @tc.desc: Init performance benchmark test with on-disk dataset
 * @tc.type: FUNC
 */
HWTEST_F(AppSpaceCompConfigReaderTest, AppSpaceCompConfigReaderTest_InitPerf01, TestSize.Level1)
{
    std::string targetApp = "com.sina.weibo.stage";
    Impl::beginInit.store(true);
    Impl::initDone.store(false);
    Impl::bundleName = targetApp;
    auto ret1 = AppSpaceCompConfigReader::Init(targetApp);
    EXPECT_EQ(
        ret1,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    
    const int32_t times = 1000;
    auto start = std::chrono::high_resolution_clock::now();
    for (int32_t i = 0; i < times; i++) {
        Impl::beginInit.store(true);
        Impl::initDone.store(false);
        Impl::initRetryTimes = 0;
        AppSpaceCompConfigReader::Init(targetApp);
    }
    auto end = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double, std::milli>(end - start).count();

    printf("[ PERF     ] AppSpaceCompConfigReader::Init runs %d times in %f ms "
        "avg %.3f ms/op, %lu items loaded\n",
        times, elapsed, elapsed/times, (*AppSpaceCompConfigReader_::Impl::data).size());
    EXPECT_TRUE(elapsed / times < 10);
    
    if (HiLogIsLoggable(CLABEL.domain, CLABEL.tag, LOG_DEBUG)) {
        printf("[ CARE     ] debug level hilog is on !\n\n");
    }
}

}
} // namespace CompConfigClient
} // namespace OHOS