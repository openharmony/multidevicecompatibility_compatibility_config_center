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

#include "napi_app_space_comp_config_reader.h"
#include "napi_comp_config_read_util.h"
#include "napi_system_comp_config_reader.h"
#include "napi_test_env.h"

namespace OHOS {
namespace CompConfigClient {
namespace {
using namespace testing;
using namespace testing::ext;

class NapiCompConfigModuleInitTest : public testing::Test {
protected:
    void SetUp() override
    {
        ASSERT_TRUE(CreateNapiTestEnv(env_));
    }

    void TearDown() override
    {
        DestroyNapiTestEnv(env_);
        env_ = nullptr;
    }

    napi_env env_ = nullptr;
};

/**
 * @tc.name: NapiCompConfigModuleInitTest_RegistersAllExports
 * @tc.desc: Same registration sequence as napi_comp_config_center_reader_module registers named exports
 * @tc.type: FUNC
 */
HWTEST_F(NapiCompConfigModuleInitTest, NapiCompConfigModuleInitTest_RegistersAllExports, TestSize.Level1)
{
    napi_env env = env_;
    napi_value exports = nullptr;
    ASSERT_EQ(napi_create_object(env, &exports), napi_ok);

    ASSERT_NE(NapiSystemCompConfigReader::SystemCompConfigReaderInit(env, exports), nullptr);
    ASSERT_NE(NapiAppSpaceCompConfigReader::AppSpaceCompConfigReaderInit(env, exports), nullptr);
    ASSERT_NE(NapiCompConfigReadUtil::CompConfigReadUtilInit(env, exports), nullptr);

    auto assertHas = [env, exports](const char *name) {
        bool has = false;
        EXPECT_EQ(napi_has_named_property(env, exports, name, &has), napi_ok);
        EXPECT_TRUE(has) << name;
    };

    assertHas("SystemCompConfigReader");
    assertHas("AppSpaceCompConfigReader");
    assertHas("CompConfigReadUtil");
}

}  // namespace
}  // namespace CompConfigClient
}  // namespace OHOS
