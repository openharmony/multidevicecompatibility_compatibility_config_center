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
#include <string>
#include <vector>
#include "json_utils.h"
#include "mock/json_utils_mock.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigService;
using namespace OHOS::CompConfigService::Utils;

namespace {

class JsonUtilsTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
};

void JsonUtilsTest::SetUpTestCase()
{
}

void JsonUtilsTest::TearDownTestCase()
{
}

void JsonUtilsTest::SetUp()
{
    ResetJsonUtilsTestMocks();
}

void JsonUtilsTest::TearDown()
{
    ResetJsonUtilsTestMocks();
}

}

HWTEST_F(JsonUtilsTest, MergeJsonObjects_EmptyList, TestSize.Level1)
{
    std::vector<std::string> jsonList;
    std::string result = MergeJsonObjects(jsonList);
    EXPECT_EQ(result, "");
}

HWTEST_F(JsonUtilsTest, MergeJsonObjects_SingleJson, TestSize.Level1)
{
    std::vector<std::string> jsonList = {R"({"key1": "value1"})"};
    std::string result = MergeJsonObjects(jsonList);
    EXPECT_EQ(result, "{\"key1\": \"value1\"}");
}

HWTEST_F(JsonUtilsTest, MergeJsonObjects_TwoJsons, TestSize.Level1)
{
    std::vector<std::string> jsonList = {
        R"({"key1": "value1"})",
        R"({"key2": "value2"})"
    };
    std::string result = MergeJsonObjects(jsonList);
    EXPECT_TRUE(result.find("key1") != std::string::npos);
    EXPECT_TRUE(result.find("key2") != std::string::npos);
}

HWTEST_F(JsonUtilsTest, MergeJsonObjects_DuplicateKeys, TestSize.Level1)
{
    std::vector<std::string> jsonList = {
        R"({"key1": "value1_old"})",
        R"({"key1": "value1_new"})"
    };
    std::string result = MergeJsonObjects(jsonList);
    EXPECT_TRUE(result.find("value1_new") != std::string::npos);
    EXPECT_TRUE(result.find("value1_old") == std::string::npos);
}

HWTEST_F(JsonUtilsTest, MergeJsonObjects_InvalidJson, TestSize.Level1)
{
    std::vector<std::string> jsonList = {
        R"({"key1": "value1"})",
        "invalid json"
    };
    std::string result = MergeJsonObjects(jsonList);
    EXPECT_TRUE(result.find("key1") != std::string::npos);
}

HWTEST_F(JsonUtilsTest, MergeJsonObjects_ThreeJsons, TestSize.Level1)
{
    std::vector<std::string> jsonList = {
        R"({"key1": "value1"})",
        R"({"key2": "value2"})",
        R"({"key3": "value3"})"
    };
    std::string result = MergeJsonObjects(jsonList);
    EXPECT_TRUE(result.find("key1") != std::string::npos);
    EXPECT_TRUE(result.find("key2") != std::string::npos);
    EXPECT_TRUE(result.find("key3") != std::string::npos);
}

HWTEST_F(JsonUtilsTest, MergeJsonObjects_NestedObject, TestSize.Level1)
{
    std::vector<std::string> jsonList = {
        R"({"outer": {"inner": "value1"}})",
        R"({"outer": {"inner2": "value2"}})"
    };
    std::string result = MergeJsonObjects(jsonList);
    EXPECT_TRUE(result.find("inner") != std::string::npos);
    EXPECT_TRUE(result.find("inner2") != std::string::npos);
}

HWTEST_F(JsonUtilsTest, MergeInternalConfigs_EmptyList, TestSize.Level1)
{
    std::vector<RawSystemConfigData> configs;
    std::vector<RawSystemConfigData> result = MergeInternalConfigs(configs);
    EXPECT_TRUE(result.empty());
}

HWTEST_F(JsonUtilsTest, MergeInternalConfigs_SingleConfig, TestSize.Level1)
{
    std::vector<RawSystemConfigData> configs = {
        {"bundle1", R"({"key1": "value1"})"}
    };
    std::vector<RawSystemConfigData> result = MergeInternalConfigs(configs);
    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result[0].bundleName, "bundle1");
}

HWTEST_F(JsonUtilsTest, MergeInternalConfigs_MultipleSameBundle, TestSize.Level1)
{
    std::vector<RawSystemConfigData> configs = {
        {"bundle1", R"({"key1": "value1"})"},
        {"bundle1", R"({"key2": "value2"})"}
    };
    std::vector<RawSystemConfigData> result = MergeInternalConfigs(configs);
    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result[0].bundleName, "bundle1");
    EXPECT_TRUE(result[0].value.find("key1") != std::string::npos);
    EXPECT_TRUE(result[0].value.find("key2") != std::string::npos);
}

HWTEST_F(JsonUtilsTest, MergeInternalConfigs_MultipleDifferentBundles, TestSize.Level1)
{
    std::vector<RawSystemConfigData> configs = {
        {"bundle1", R"({"key1": "value1"})"},
        {"bundle2", R"({"key2": "value2"})"}
    };
    std::vector<RawSystemConfigData> result = MergeInternalConfigs(configs);
    EXPECT_EQ(result.size(), 2);
}

HWTEST_F(JsonUtilsTest, MergeInternalConfigs_ThreeBundles, TestSize.Level1)
{
    std::vector<RawSystemConfigData> configs = {
        {"bundle1", R"({"key1": "value1"})"},
        {"bundle2", R"({"key2": "value2"})"},
        {"bundle3", R"({"key3": "value3"})"}
    };
    std::vector<RawSystemConfigData> result = MergeInternalConfigs(configs);
    EXPECT_EQ(result.size(), 3);
}

HWTEST_F(JsonUtilsTest, MergeInternalConfigs_SameBundleDuplicateKeys, TestSize.Level1)
{
    std::vector<RawSystemConfigData> configs = {
        {"bundle1", R"({"key1": "old_value"})"},
        {"bundle1", R"({"key1": "new_value"})"}
    };
    std::vector<RawSystemConfigData> result = MergeInternalConfigs(configs);
    EXPECT_EQ(result.size(), 1);
    EXPECT_TRUE(result[0].value.find("new_value") != std::string::npos);
}

// Cover branch: !result in MergeJsonObjectItems
HWTEST_F(JsonUtilsTest, MergeJsonObjectItems_NullResult, TestSize.Level1)
{
    cJSON *jsonObject = cJSON_CreateObject();
    ASSERT_NE(jsonObject, nullptr);
    cJSON_AddStringToObject(jsonObject, "key1", "value1");

    MergeJsonObjectItemsForTest(nullptr, jsonObject);

    cJSON_Delete(jsonObject);
}

// Cover branch: !jsonObject in MergeJsonObjectItems
HWTEST_F(JsonUtilsTest, MergeJsonObjectItems_NullJsonObject, TestSize.Level1)
{
    cJSON *result = cJSON_CreateObject();
    ASSERT_NE(result, nullptr);

    MergeJsonObjectItemsForTest(result, nullptr);

    cJSON_Delete(result);
}

// Cover branch: itemCopy == nullptr and the else-if false path
HWTEST_F(JsonUtilsTest, MergeJsonObjectItems_DuplicateFail, TestSize.Level1)
{
    cJSON *result = cJSON_CreateObject();
    cJSON *jsonObject = cJSON_CreateObject();
    ASSERT_NE(result, nullptr);
    ASSERT_NE(jsonObject, nullptr);
    cJSON_AddStringToObject(jsonObject, "key1", "value1");

    g_jsonUtilsDuplicateReturnsNull = true;
    MergeJsonObjectItemsForTest(result, jsonObject);
    g_jsonUtilsDuplicateReturnsNull = false;

    EXPECT_EQ(cJSON_GetObjectItem(result, "key1"), nullptr);

    cJSON_Delete(jsonObject);
    cJSON_Delete(result);
}

// Cover branch: item->string == nullptr and the else-if true path
HWTEST_F(JsonUtilsTest, MergeJsonObjectItems_ItemStringNull, TestSize.Level1)
{
    cJSON *result = cJSON_CreateObject();
    cJSON *jsonObject = cJSON_CreateObject();
    cJSON *child = cJSON_CreateString("value1");
    ASSERT_NE(result, nullptr);
    ASSERT_NE(jsonObject, nullptr);
    ASSERT_NE(child, nullptr);
    child->string = nullptr;
    jsonObject->child = child;

    MergeJsonObjectItemsForTest(result, jsonObject);

    EXPECT_EQ(result->child, nullptr);

    cJSON_Delete(jsonObject);
    cJSON_Delete(result);
}

// Cover branch: valid JSON that is not an object, and root != nullptr cleanup
HWTEST_F(JsonUtilsTest, MergeJsonObjects_NonObjectJson, TestSize.Level1)
{
    std::vector<std::string> jsonList = {
        R"({"key1": "value1"})",
        "[1,2,3]"
    };
    std::string result = MergeJsonObjects(jsonList);
    EXPECT_TRUE(result.find("key1") != std::string::npos);
}

// Cover branch: mergedStr == nullptr in MergeJsonObjects
HWTEST_F(JsonUtilsTest, MergeJsonObjects_PrintUnformattedFail, TestSize.Level1)
{
    std::vector<std::string> jsonList = {
        R"({"key1": "value1"})",
        R"({"key2": "value2"})"
    };

    g_jsonUtilsPrintUnformattedReturnsNull = true;
    std::string result = MergeJsonObjects(jsonList);
    g_jsonUtilsPrintUnformattedReturnsNull = false;

    EXPECT_EQ(result, "");
}
