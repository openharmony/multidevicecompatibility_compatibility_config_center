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
#include <sys/sysinfo.h>
#include <string>
#include "parameters.h"
#include "comp_cfg_utils.h"
#include "ut_proxy_mock_helper.h"

namespace OHOS {
namespace CompConfigCommon {
using namespace CompConfigUT;
using namespace testing;
using namespace testing::ext;

class DeviceHelperTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
};

void DeviceHelperTest::SetUpTestCase() {}

void DeviceHelperTest::TearDownTestCase() {}

void DeviceHelperTest::SetUp() {}

void DeviceHelperTest::TearDown() {}

namespace {
/**
 * @tc.name: DeviceHelperTest_ShouldEnableFeaturePerf01
 * @tc.desc: ShouldEnableFeature performance benchmark test
 * @tc.type: FUNC
 */
HWTEST_F(DeviceHelperTest, DeviceHelperTest_ShouldEnableFeaturePerf01, TestSize.Level1)
{
    DeviceHelper::isFeatureEnabled.reset();

    const int32_t times = 1000;
    auto start = std::chrono::high_resolution_clock::now();
    for (int32_t i = 0; i < times; i++) {
        DeviceHelper::ShouldEnableFeature();
    }
    auto end = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double, std::milli>(end - start).count();

    printf("[ PERF     ] DeviceHelperTest::ShouldEnableFeature runs %d times in %f ms, "
        "avg %.3f ms/op\n",
        times, elapsed, elapsed / times);
    
    EXPECT_TRUE(elapsed / times < 0.001);
}

/**
 * @tc.name: DeviceHelperTest_ShouldEnableFeaturePerf02
 * @tc.desc: ShouldEnableFeature performance benchmark test without cache
 * @tc.type: FUNC
 */
HWTEST_F(DeviceHelperTest, DeviceHelperTest_ShouldEnableFeaturePerf02, TestSize.Level1)
{
    DeviceHelper::isFeatureEnabled.reset();

    const int32_t times = 1000;
    auto start = std::chrono::high_resolution_clock::now();
    for (int32_t i = 0; i < times; i++) {
        DeviceHelper::isFeatureEnabled.reset();
        DeviceHelper::ShouldEnableFeature();
    }
    auto end = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double, std::milli>(end - start).count();

    printf("[ PERF     ] DeviceHelperTest::ShouldEnableFeature without cache runs %d times in %f ms, "
        "avg %.3f ms/op\n",
        times, elapsed, elapsed / times);
}

}
} // namespace CompConfigCommon
} // namespace OHOS
