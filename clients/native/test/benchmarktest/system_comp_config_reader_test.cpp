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

std::vector<std::string> GenerateSystemCompConfigReaderMockData(SystemCompConfigReader& sccr,
    int32_t targetItemCount)
{
    sccr.pImpl->data = std::make_shared<AppPropertyValueMap>(
        AppPropertyValueMap{{"app1", {{"key1", "value1"}, {"key2", "value2"}, {"key3", "value3"}}},
            {"appPerf", {}}});
    
    std::string key0 = "";
    std::vector<std::string> targetKeys = {"key1", "key2"};
    const int32_t maxIterNum = 5000;
    for (int32_t i = 0; i < maxIterNum; i++) {
        key0 = "keyPerf" + std::to_string(i);
        (*sccr.pImpl->data)["appPerf"][key0] = "value" + std::to_string(i);
        if (i < targetItemCount) {
            targetKeys.push_back(key0);
            (*sccr.pImpl->data)["appPerfRVO"][key0] = "value" + std::to_string(i);
        }
    }

    sccr.pImpl->beginInit.store(true);
    sccr.pImpl->initDone.store(true);

    return targetKeys;
}

/**
 * @tc.name: SystemCompConfigReaderTest_GetConfigPerf01
 * @tc.desc: get property value map performance benchmark test by mock data
 * @tc.type: FUNC
 */
HWTEST_F(SystemCompConfigReaderTest, SystemCompConfigReaderTest_GetConfigPerf01, TestSize.Level1)
{
    // remember to disable debug level hilog before run this test
    SystemCompConfigReader sccr;
    int32_t targetItemCount = 12;
    auto targetKeys = GenerateSystemCompConfigReaderMockData(sccr, targetItemCount);
    sccr.pImpl->keys_ = targetKeys;
    sccr.pImpl->initBeforeServiceReady = false;

    auto [ret1, val1] = sccr.GetConfig("app1", {"key1", "key2"});
    PropertyValueMap expected = {{"key1", "value1"}, {"key2", "value2"}};
    EXPECT_EQ(
        ret1,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    EXPECT_EQ(
        val1,
        expected);

    int32_t retPerf;
    PropertyValueMap valPerf;
    const int32_t times = 1000;

    // Normal traversal to return k-v subset by bundleName.
    auto start = std::chrono::high_resolution_clock::now();
    for (int32_t i = 0; i < times; i++) {
        std::tie(retPerf, valPerf) = sccr.GetConfig("appPerf", targetKeys);
    }
    auto end = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double, std::milli>(end - start).count();
    printf("[ PERF     ] SystemCompConfigReader::GetConfig runs %d times in %f ms, "
        "avg %.3f ms/op, returns %zu items/op out of %zu items, retStatus is %d\n",
        times, elapsed, elapsed/times, valPerf.size(), (*sccr.pImpl->data)["appPerf"].size(), retPerf);
    printf("[ CHECK    ] %.3f may < 0.02\n", elapsed / times);

    // Retrieve k-v data subset for a specific bundleName via standard traversal.
    start = std::chrono::high_resolution_clock::now();
    for (int32_t i = 0; i < times; i++) {
        std::tie(retPerf, valPerf) = sccr.GetConfig("appPerfRVO", {});
    }
    end = std::chrono::high_resolution_clock::now();
    elapsed = std::chrono::duration<double, std::milli>(end - start).count();
    printf("[ PERF     ] SystemCompConfigReader::GetConfig with RVO runs %d times in %f ms, "
        "avg %.3f ms/op, returns %zu items/op out of %zu items, retStatus is %d\n",
        times, elapsed, elapsed/times, valPerf.size(), (*sccr.pImpl->data)["appPerf"].size(), retPerf);
    EXPECT_TRUE(elapsed / times < 0.02);

    if (HiLogIsLoggable(CLABEL.domain, CLABEL.tag, LOG_DEBUG)) {
        printf("[ CARE     ] debug level hilog is on !\n\n");
    }

    if (targetItemCount >= sccr.pImpl->GET_CONFIG_MAP_RESERVE_LIMIT) {
        printf("[ CARE     ] GET_CONFIG_MAP_RESERVE_LIMIT not enough, %d < %d !\n\n",
            sccr.pImpl->GET_CONFIG_MAP_RESERVE_LIMIT, targetItemCount);
    }
}

/**
 * @tc.name: SystemCompConfigReaderTest_GetConfigPerf02
 * @tc.desc: get property value map performance benchmark test by real environment data
 * @tc.type: FUNC
 */
HWTEST_F(SystemCompConfigReaderTest, SystemCompConfigReaderTest_GetConfigPerf02, TestSize.Level1)
{
    // remember to disable debug level hilog before run this test
    SystemCompConfigReader sccr;
    std::string targetApp = "com.sina.weibo.stage";
    std::vector<std::string> targetKeys = forceSplitKeys;
    auto retInit = sccr.Init(targetKeys);
    EXPECT_EQ(
        retInit,
        static_cast<int32_t>(CompConfigClientStatus::OK));

    auto [retGetConfig, valGetConfig] = sccr.GetConfig(targetApp, targetKeys);
    printf("[ CHECK    ] %d may == 0\n", retGetConfig);
    EXPECT_EQ(
        retGetConfig,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    printf("[ CHECK    ] %zu may > 0\n", valGetConfig.size());

    int32_t retPerf;
    PropertyValueMap valPerf;
    const int32_t times = 1000;
    auto start = std::chrono::high_resolution_clock::now();
    for (int32_t i = 0; i < times; i++) {
        std::tie(retPerf, valPerf) = sccr.GetConfig(targetApp, targetKeys);
    }
    auto end = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double, std::milli>(end - start).count();

    size_t totalCount = 0;
    for (const auto& [outerKey, innerMap] : *sccr.pImpl->data) {
        totalCount += innerMap.size();
    }
    printf("[ PERF     ] SystemCompConfigReader::GetConfig runs %d times in %f ms, "
        "avg %.3f ms/op, returns %zu items/op out of %zu items, retStatus is %d\n",
        times, elapsed, elapsed/times, valPerf.size(), totalCount, retPerf);
    EXPECT_TRUE(elapsed / times < 0.02);

    if (HiLogIsLoggable(CLABEL.domain, CLABEL.tag, LOG_DEBUG)) {
        printf("[ CARE     ] debug level hilog is on !\n\n");
    }
}

/**
 * @tc.name: SystemCompConfigReaderTest_InitPerf01
 * @tc.desc: Init performance benchmark test
 * @tc.type: FUNC
 */
HWTEST_F(SystemCompConfigReaderTest, SystemCompConfigReaderTest_InitPerf01, TestSize.Level1)
{
    SystemCompConfigReader sccr;
    std::vector<std::string> targetKeys = forceSplitKeys;
    auto ret1 = sccr.Init(targetKeys);
    EXPECT_EQ(
        ret1,
        static_cast<int32_t>(CompConfigClientStatus::OK));

    printf("[ CHECK    ] %zu may > 0\n", (*sccr.pImpl->data).size());

    const int32_t times = 1000;
    auto start = std::chrono::high_resolution_clock::now();
    for (int32_t i = 0; i < times; i++) {
        sccr.pImpl->beginInit.store(true);
        sccr.pImpl->initDone.store(false);
        sccr.pImpl->initRetryTimes = 0;
        sccr.Init(targetKeys);
    }
    auto end = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double, std::milli>(end - start).count();

    size_t totalCount = 0;
    for (const auto& [outerKey, innerMap] : *sccr.pImpl->data) {
        totalCount += innerMap.size();
    }

    printf("[ PERF     ] SystemCompConfigReader::Init runs %d times in %f ms, "
        "avg %.3f ms/op, %zu items loaded among %zu apps\n",
        times, elapsed, elapsed/times, totalCount, (*sccr.pImpl->data).size());

    if (HiLogIsLoggable(CLABEL.domain, CLABEL.tag, LOG_DEBUG)) {
        printf("[ CARE     ] debug level hilog is on !\n\n");
    }
}

}
} // namespace CompConfigClient
} // namespace OHOS