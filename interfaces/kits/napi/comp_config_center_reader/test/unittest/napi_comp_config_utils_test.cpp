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

#include "napi_comp_config_utils.h"
#include "napi_test_env.h"

namespace OHOS {
namespace CompConfigClient {
namespace {
using namespace testing;
using namespace testing::ext;

class NapiCompConfigUtilsTest : public testing::Test {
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
 * @tc.name: NapiCompConfigUtilsTest_ParseArrayStringValueNull
 * @tc.desc: ParseArrayStringValue rejects nullptr
 * @tc.type: FUNC
 */
HWTEST_F(NapiCompConfigUtilsTest, NapiCompConfigUtilsTest_ParseArrayStringValueNull, TestSize.Level1)
{
    std::vector<std::string> out;
    EXPECT_FALSE(ParseArrayStringValue(env_, nullptr, out));
}

/**
 * @tc.name: NapiCompConfigUtilsTest_ParseArrayStringValueEmpty
 * @tc.desc: ParseArrayStringValue accepts empty array
 * @tc.type: FUNC
 */
HWTEST_F(NapiCompConfigUtilsTest, NapiCompConfigUtilsTest_ParseArrayStringValueEmpty, TestSize.Level1)
{
    napi_value arr = nullptr;
    ASSERT_EQ(napi_create_array_with_length(env_, 0, &arr), napi_ok);

    std::vector<std::string> out;
    ASSERT_TRUE(ParseArrayStringValue(env_, arr, out));
    EXPECT_TRUE(out.empty());
}

/**
 * @tc.name: NapiCompConfigUtilsTest_ParseArrayStringValueNormal
 * @tc.desc: ParseArrayStringValue parses string elements
 * @tc.type: FUNC
 */
HWTEST_F(NapiCompConfigUtilsTest, NapiCompConfigUtilsTest_ParseArrayStringValueNormal, TestSize.Level1)
{
    napi_value a = nullptr;
    napi_value b = nullptr;
    napi_value arr = nullptr;
    ASSERT_EQ(napi_create_string_utf8(env_, "x", NAPI_AUTO_LENGTH, &a), napi_ok);
    ASSERT_EQ(napi_create_string_utf8(env_, "y", NAPI_AUTO_LENGTH, &b), napi_ok);
    ASSERT_EQ(napi_create_array_with_length(env_, 2, &arr), napi_ok);
    ASSERT_EQ(napi_set_element(env_, arr, 0, a), napi_ok);
    ASSERT_EQ(napi_set_element(env_, arr, 1, b), napi_ok);

    std::vector<std::string> out;
    ASSERT_TRUE(ParseArrayStringValue(env_, arr, out));
    ASSERT_EQ(out.size(), 2U);
    EXPECT_EQ(out[0], "x");
    EXPECT_EQ(out[1], "y");
}

/**
 * @tc.name: NapiCompConfigUtilsTest_ParseArrayStringValueNotArray
 * @tc.desc: ParseArrayStringValue rejects non-array
 * @tc.type: FUNC
 */
HWTEST_F(NapiCompConfigUtilsTest, NapiCompConfigUtilsTest_ParseArrayStringValueNotArray, TestSize.Level1)
{
    napi_value obj = nullptr;
    ASSERT_EQ(napi_create_object(env_, &obj), napi_ok);
    std::vector<std::string> out;
    EXPECT_FALSE(ParseArrayStringValue(env_, obj, out));
}

/**
 * @tc.name: NapiCompConfigUtilsTest_ParseArrayIntValueNormal
 * @tc.desc: ParseArrayIntValue parses int32 elements
 * @tc.type: FUNC
 */
HWTEST_F(NapiCompConfigUtilsTest, NapiCompConfigUtilsTest_ParseArrayIntValueNormal, TestSize.Level1)
{
    napi_value i0 = nullptr;
    napi_value i1 = nullptr;
    napi_value arr = nullptr;
    ASSERT_EQ(napi_create_int32(env_, 7, &i0), napi_ok);
    ASSERT_EQ(napi_create_int32(env_, -3, &i1), napi_ok);
    ASSERT_EQ(napi_create_array_with_length(env_, 2, &arr), napi_ok);
    ASSERT_EQ(napi_set_element(env_, arr, 0, i0), napi_ok);
    ASSERT_EQ(napi_set_element(env_, arr, 1, i1), napi_ok);

    std::vector<std::int32_t> out;
    ASSERT_TRUE(ParseArrayIntValue(env_, arr, out));
    ASSERT_EQ(out.size(), 2U);
    EXPECT_EQ(out[0], 7);
    EXPECT_EQ(out[1], -3);
}

/**
 * @tc.name: NapiCompConfigUtilsTest_CreatePropertyValueMap
 * @tc.desc: CreatePropertyValueMap exposes status at [0] and key-value object at [1]
 * @tc.type: FUNC
 */
HWTEST_F(NapiCompConfigUtilsTest, NapiCompConfigUtilsTest_CreatePropertyValueMap, TestSize.Level1)
{
    PropertyValueMap map;
    map["alpha"] = "beta";
    napi_value root = CreatePropertyValueMap(env_, { 42, map });
    ASSERT_NE(root, nullptr);

    napi_valuetype t = napi_undefined;
    ASSERT_EQ(napi_typeof(env_, root, &t), napi_ok);
    ASSERT_EQ(t, napi_object);

    napi_value codeVal = nullptr;
    ASSERT_EQ(napi_get_element(env_, root, 0, &codeVal), napi_ok);
    int32_t code = 0;
    ASSERT_EQ(napi_get_value_int32(env_, codeVal, &code), napi_ok);
    EXPECT_EQ(code, 42);

    napi_value data = nullptr;
    ASSERT_EQ(napi_get_element(env_, root, 1, &data), napi_ok);
    bool has = false;
    ASSERT_EQ(napi_has_named_property(env_, data, "alpha", &has), napi_ok);
    ASSERT_TRUE(has);
    napi_value v = nullptr;
    ASSERT_EQ(napi_get_named_property(env_, data, "alpha", &v), napi_ok);
    char buf[32] = {};
    size_t n = 0;
    ASSERT_EQ(napi_get_value_string_utf8(env_, v, buf, sizeof(buf), &n), napi_ok);
    EXPECT_STREQ(buf, "beta");
}

/**
 * @tc.name: NapiCompConfigUtilsTest_CreateAppPropertyValueMap
 * @tc.desc: CreateAppPropertyValueMap nests bundle then key map
 * @tc.type: FUNC
 */
HWTEST_F(NapiCompConfigUtilsTest, NapiCompConfigUtilsTest_CreateAppPropertyValueMap, TestSize.Level1)
{
    AppPropertyValueMap appMap;
    appMap["com.example.app"]["k1"] = "v1";

    napi_value root = CreateAppPropertyValueMap(env_, { 0, appMap });
    ASSERT_NE(root, nullptr);

    napi_value data = nullptr;
    ASSERT_EQ(napi_get_element(env_, root, 1, &data), napi_ok);
    bool hasBundle = false;
    ASSERT_EQ(napi_has_named_property(env_, data, "com.example.app", &hasBundle), napi_ok);
    ASSERT_TRUE(hasBundle);
    napi_value inner = nullptr;
    ASSERT_EQ(napi_get_named_property(env_, data, "com.example.app", &inner), napi_ok);
    bool hasKey = false;
    ASSERT_EQ(napi_has_named_property(env_, inner, "k1", &hasKey), napi_ok);
    ASSERT_TRUE(hasKey);
}

}  // namespace
}  // namespace CompConfigClient
}  // namespace OHOS
