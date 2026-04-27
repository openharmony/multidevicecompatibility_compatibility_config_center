/*
 * Copyright (c) 2026-2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gtest/gtest.h>
#include <sqlite3.h>
#include <memory>
#include <string>
#include "merge_config_processor.h"
#include "bundle_config_processor.h"
#include "config_processor.h"
#include "service_error_info.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigService;
using CompConfigServiceStatus = OHOS::CompConfigService::CompConfigServiceStatus;

namespace {
class MergeConfigProcessorTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static std::shared_ptr<sqlite3> db_;
    static BundleConfigProcessor *bundleProcessor_;
    static std::vector<ConfigMeta> configMetas_;
};

std::shared_ptr<sqlite3> MergeConfigProcessorTest::db_ = nullptr;
BundleConfigProcessor *MergeConfigProcessorTest::bundleProcessor_ = nullptr;
std::vector<ConfigMeta> MergeConfigProcessorTest::configMetas_;

void MergeConfigProcessorTest::SetUpTestCase()
{
    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    db_ = std::shared_ptr<sqlite3>(rawDb, sqlite3_close);
}

void MergeConfigProcessorTest::TearDownTestCase()
{
    bundleProcessor_ = nullptr;
    db_ = nullptr;
}

void MergeConfigProcessorTest::SetUp()
{
    configMetas_.clear();
}

void MergeConfigProcessorTest::TearDown() {}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_EmptyJson, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    auto result = processor.ConvertJsonToProcessedConfig("", "testBundle");
    EXPECT_TRUE(result.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_InvalidJson, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    auto result = processor.ConvertJsonToProcessedConfig("invalid json", "testBundle");
    EXPECT_TRUE(result.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_ValidJson, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::string jsonStr = R"({"key1": "value1", "key2": 123, "key3": true})";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_EQ(result.size(), 3);
    EXPECT_EQ(result[0].bundle_name, "testBundle");
    EXPECT_EQ(result[0].key_name, "key1");
    EXPECT_EQ(result[0].value, "value1");
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_WithVisibleKeys, TestSize.Level1)
{
    ConfigMeta meta;
    meta.configName = "testConfig";
    meta.appSpaceVisibleKeys = { "visibleKey" };
    configMetas_.push_back(meta);

    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::string jsonStr = R"({"visibleKey": "value", "hiddenKey": "value2"})";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_EQ(result.size(), 2);
    EXPECT_TRUE(result[0].is_app_space_visible);
    EXPECT_FALSE(result[1].is_app_space_visible);
}

HWTEST_F(MergeConfigProcessorTest, TestParseRawConfigAsJson_ValidJson, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    bool result = processor.ParseRawConfigAsJson(R"({"key": "value"})");
    EXPECT_TRUE(result);
}

HWTEST_F(MergeConfigProcessorTest, TestParseRawConfigAsJson_InvalidJson, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    bool result = processor.ParseRawConfigAsJson("not valid json");
    EXPECT_FALSE(result);
}

HWTEST_F(MergeConfigProcessorTest, TestParseRawConfigAsJson_EmptyString, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    bool result = processor.ParseRawConfigAsJson("");
    EXPECT_FALSE(result);
}

HWTEST_F(MergeConfigProcessorTest, TestprocessMergeConfigs_NullDb, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    std::shared_ptr<sqlite3> nullDb = nullptr;
    MergeConfigProcessor processor(nullDb, bundleProc, configMetas_);

    CompConfigServiceStatus result = processor.processMergeConfigs();
    EXPECT_EQ(result, CompConfigServiceStatus::INVALID_PARAM);
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_WithNamespace, TestSize.Level1)
{
    ConfigMeta meta;
    meta.configName = "testConfig";
    meta.namespace_ = "myNamespace";
    meta.appSpaceVisibleKeys = { "visibleKey" };
    configMetas_.push_back(meta);

    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::string jsonStr = R"({"myNamespace:visibleKey": "value"})";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_EQ(result.size(), 1);
    EXPECT_TRUE(result[0].is_app_space_visible);
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_BoolValue, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::string jsonStr = R"({"boolTrue": true, "boolFalse": false})";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_EQ(result.size(), 2);
    EXPECT_EQ(result[0].value, "true");
    EXPECT_EQ(result[1].value, "false");
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_NumberValue, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::string jsonStr = R"({"numKey": 42})";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result[0].value, "42");
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_ArrayValue, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::string jsonStr = R"({"arrKey": [1, 2, 3]})";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result[0].value, "[1,2,3]");
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_ObjectValue, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::string jsonStr = R"({"objKey": {"inner": "value"}})";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result[0].value, "{\"inner\":\"value\"}");
}
}