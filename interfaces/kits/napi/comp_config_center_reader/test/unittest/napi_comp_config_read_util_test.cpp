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

#include "napi_comp_config_read_util.h"
#include "napi_test_env.h"

namespace OHOS {
namespace CompConfigClient {
namespace {
using namespace testing;
using namespace testing::ext;

class NapiCompConfigReadUtilTest : public testing::Test {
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

static bool HasNamed(napi_env env, napi_value obj, const char *name)
{
    bool has = false;
    return napi_has_named_property(env, obj, name, &has) == napi_ok && has;
}

/**
 * @tc.name: NapiCompConfigReadUtilTest_InitBindsMethods
 * @tc.desc: CompConfigReadUtilInit registers CompConfigReadUtil with expected native methods
 * @tc.type: FUNC
 */
HWTEST_F(NapiCompConfigReadUtilTest, NapiCompConfigReadUtilTest_InitBindsMethods, TestSize.Level1)
{
    napi_env env = nullptr;
    napi_value exports = nullptr;
    ASSERT_EQ(napi_create_object(env, &exports), napi_ok);
    ASSERT_NE(NapiCompConfigReadUtil::CompConfigReadUtilInit(env, exports), nullptr);

    napi_value mod = nullptr;
    ASSERT_EQ(napi_get_named_property(env, exports, "CompConfigReadUtil", &mod), napi_ok);

    EXPECT_TRUE(HasNamed(env, mod, "getConfigByApp"));
    EXPECT_TRUE(HasNamed(env, mod, "getConfigByKeys"));
    EXPECT_TRUE(HasNamed(env, mod, "createSystemCompConfigReader"));
    EXPECT_TRUE(HasNamed(env, mod, "isFeatureEnable"));
}

}  // namespace
}  // namespace CompConfigClient
}  // namespace OHOS
