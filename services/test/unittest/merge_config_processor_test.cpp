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
#include <unordered_set>
#include "merge_config_processor.h"
#include "bundle_config_processor.h"
#include "config_processor.h"
#include "config_meta_helper.h"
#include "service_error_info.h"
#include "device_helper.h"
#include "mock/mock_device_helper.h"
#include "mock_sqlite.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigService;
using OHOS::CompConfigDataStorage::CompConfigDataStorage;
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
    OHOS::CompConfigCommon::DeviceHelper::HasAlternateMode = []() { return false; };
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
    OHOS::CompConfigCommon::g_mockHasAlternateMode = false;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "";
    OHOS::CompConfigCommon::g_mockDeviceType = "unknown";
}

void MergeConfigProcessorTest::TearDown()
{
    OHOS::CompConfigCommon::g_mockHasAlternateMode = false;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "";
    OHOS::CompConfigCommon::g_mockDeviceType = "unknown";
}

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

HWTEST_F(MergeConfigProcessorTest, TestSaveProcessedConfigList_Failure, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "key", "value"});

    bool result = processor.SaveProcessedConfigList(configs);
    EXPECT_FALSE(result);
}

HWTEST_F(MergeConfigProcessorTest, TestProcessMergeConfigs_InvalidParam_NullDb, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(nullDb, bundleProc, configMetas_);

    CompConfigServiceStatus result = processor.processMergeConfigs();
    EXPECT_EQ(result, CompConfigServiceStatus::INVALID_PARAM);
}

HWTEST_F(MergeConfigProcessorTest, TestProcessMergeConfigs_InvalidParam_NullBundleProcessor, TestSize.Level1)
{
    BundleConfigProcessor *nullBundleProc = nullptr;
    MergeConfigProcessor processor(db_, *nullBundleProc, configMetas_);

    CompConfigServiceStatus result = processor.processMergeConfigs();
    EXPECT_EQ(result, CompConfigServiceStatus::INVALID_PARAM);
}

HWTEST_F(MergeConfigProcessorTest, TestMergeEasyGoProfile_EmptyAppConfig, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    auto [status, result] = processor.MergeEasyGoProfile("", "{}");
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestMergeEasyGoProfile_EmptySystemConfig, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    auto [status, result] = processor.MergeEasyGoProfile("{}", "");
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestMergeEasyGoProfile_BothEmpty, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    auto [status, result] = processor.MergeEasyGoProfile("", "");
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestMergeDevAndSystemConfig_EmptyDevProfiles, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::vector<JsonProfile> devProfiles;
    auto [status, result] = processor.MergeDevAndSystemConfig("bundle", devProfiles, "{}");
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_TRUE(result.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestProcessSystemDirect_EmptyConfigs, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::vector<OHOS::CompConfigDataStorage::RawSystemConfigData> systemConfigs;
    auto [status, result] = processor.ProcessSystemDirect("bundle", systemConfigs);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_TRUE(result.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestProcessSystemDirect_WithConfig, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::vector<OHOS::CompConfigDataStorage::RawSystemConfigData> systemConfigs;
    systemConfigs.push_back({"bundle", "{\"key\": \"value\"}"});

    auto [status, result] = processor.ProcessSystemDirect("bundle", systemConfigs);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_NullItemString, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::string jsonStr = R"({"validKey": "value", "nullKey": null})";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_GE(result.size(), 1);
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_MixedTypes, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::string jsonStr = R"({
        "stringKey": "stringValue",
        "numberKey": 12345,
        "boolKey": true,
        "arrayKey": [1, 2, 3],
        "objectKey": {"nested": "value"}
    })";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_EQ(result.size(), 5);
}

HWTEST_F(MergeConfigProcessorTest, TestConstructor_WithNamespaceVisibleKeys, TestSize.Level1)
{
    ConfigMeta meta;
    meta.configName = "testConfig";
    meta.namespace_ = "myNS";
    meta.appSpaceVisibleKeys = {"key1", "key2"};
    configMetas_.push_back(meta);

    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    EXPECT_EQ(processor.appSpaceVisibleKeysSet_.size(), 2);
}

HWTEST_F(MergeConfigProcessorTest, TestConstructor_EmptyConfigMetas, TestSize.Level1)
{
    configMetas_.clear();

    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    EXPECT_TRUE(processor.appSpaceVisibleKeysSet_.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestMergeDevAndSystemConfig_WithProfiles, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    JsonProfile profile;
    profile.profileContents[OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE] = "{}";
    std::vector<JsonProfile> devProfiles = {profile};

    auto [status, result] = processor.MergeDevAndSystemConfig("bundle", devProfiles, "{}");
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestConstructor_NullDb, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    BundleConfigProcessor bundleProc(db_);
    EXPECT_NO_FATAL_FAILURE(MergeConfigProcessor processor(nullDb, bundleProc, configMetas_));
}

HWTEST_F(MergeConfigProcessorTest, TestConstructor_NullBundleProcessor, TestSize.Level1)
{
    BundleConfigProcessor *nullBundleProc = nullptr;
    EXPECT_NO_FATAL_FAILURE(MergeConfigProcessor processor(db_, *nullBundleProc, configMetas_));
}

HWTEST_F(MergeConfigProcessorTest, TestMergeAppAndSystemConfig_UnknownProfileType, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);
    auto [status, result] = processor.MergeAppAndSystemConfig(
        "{}", "", static_cast<OHOS::AppExecFwk::ProfileType>(999));
    EXPECT_EQ(status, CompConfigServiceStatus::INVALID_PARAM);
}

HWTEST_F(MergeConfigProcessorTest, TestFullUpdateProcessedConfigs_InvalidDb, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "key", "value"});

    auto result = processor.FullUpdateProcessedConfigs(nullDb, configs);
    EXPECT_EQ(result, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(MergeConfigProcessorTest, TestSaveProcessedConfigList_Success, TestSize.Level1)
{
    CompConfigDataStorage::createProcessedConfigTable(db_);
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "key", "value"});

    bool result = processor.SaveProcessedConfigList(configs);
    EXPECT_TRUE(result);
}

HWTEST_F(MergeConfigProcessorTest, TestProcessMergeConfigs_ValidParams, TestSize.Level1)
{
    CompConfigDataStorage::createAppVersionTable(db_);
    CompConfigDataStorage::createProcessedConfigTable(db_);
    BundleConfigProcessor bundleProc(db_);
    bundleProc.bundleNameToVersion_["test.bundle"] = 1;

    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    CompConfigServiceStatus result = processor.processMergeConfigs();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestProcessMergeConfigs_WithDevAndSystemConfigs, TestSize.Level1)
{
    CompConfigDataStorage::createAppVersionTable(db_);
    CompConfigDataStorage::createProcessedConfigTable(db_);
    BundleConfigProcessor bundleProc(db_);
    bundleProc.bundleNameToVersion_["test.bundle"] = 1;

    JsonProfile profile;
    profile.bundleName = "test.bundle";
    profile.profileContents[OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE] = "{}";
    bundleProc.jsonProfilesMap_["test.bundle"] = {profile};

    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    CompConfigServiceStatus result = processor.processMergeConfigs();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestFullUpdateProcessedConfigs_EmptyConfigs, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> configs;

    auto result = processor.FullUpdateProcessedConfigs(db_, configs);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestFullUpdateProcessedConfigs_WithConfigs, TestSize.Level1)
{
    CompConfigDataStorage::createProcessedConfigTable(db_);
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "key", "value"});

    auto result = processor.FullUpdateProcessedConfigs(db_, configs);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

// Cover branch: MDC_LOGE_REPORT("Failed to clear processed config table, ret: %{public}d", static_cast<int>(clearRet))
HWTEST_F(MergeConfigProcessorTest, TestFullUpdateProcessedConfigs_ClearFails, TestSize.Level1)
{
    CompConfigDataStorage::createProcessedConfigTable(db_);
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "key", "value"});

    // Inject failure only for the clear statement, keep BEGIN/ROLLBACK working.
    OHOS::CompConfigService::g_sqliteMockContext.execPreAction = [](sqlite3*, const char* sql,
        int (*)(void*, int, char**, char**), void*, char**) -> int {
        if (sql != nullptr && std::string(sql).find("DELETE FROM t_processed_config") != std::string::npos) {
            return SQLITE_ERROR;
        }
        return SQLITE_OK;
    };

    auto result = processor.FullUpdateProcessedConfigs(db_, configs);
    EXPECT_EQ(result, CompConfigServiceStatus::DB_ERROR);

    OHOS::CompConfigService::g_sqliteMockContext.execPreAction = nullptr;
}

// Cover branch: MDC_LOGE_REPORT("Failed to insert processed configs, ret: %{public}d", static_cast<int>(insertRet))
HWTEST_F(MergeConfigProcessorTest, TestFullUpdateProcessedConfigs_InsertFails, TestSize.Level1)
{
    CompConfigDataStorage::createProcessedConfigTable(db_);
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "key", "value"});

    // Inject failure on sqlite3_step so batchInsertProcessedConfig returns DB_INSERT_FAILED.
    // BEGIN/clear/ROLLBACK all go through sqlite3_exec and are not affected.
    OHOS::CompConfigService::g_sqliteMockContext.stepPreAction = [](sqlite3_stmt*) -> int {
        return SQLITE_ERROR;
    };

    auto result = processor.FullUpdateProcessedConfigs(db_, configs);
    EXPECT_EQ(result, CompConfigServiceStatus::DB_INSERT_FAILED);

    OHOS::CompConfigService::g_sqliteMockContext.stepPreAction = nullptr;
}

HWTEST_F(MergeConfigProcessorTest, TestMergeDevAndSystemConfig_MergeFailure, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    JsonProfile profile;
    profile.bundleName = "test.bundle";
    profile.profileContents[OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE] = "invalid json";
    std::vector<JsonProfile> devProfiles = {profile};

    auto [status, result] = processor.MergeDevAndSystemConfig("bundle", devProfiles, "{}");
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_TRUE(result.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestMergeDevAndSystemConfig_UnknownProfileType, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    JsonProfile profile;
    profile.bundleName = "test.bundle";
    profile.profileContents[static_cast<OHOS::AppExecFwk::ProfileType>(999)] = "{}";
    std::vector<JsonProfile> devProfiles = {profile};

    auto [status, result] = processor.MergeDevAndSystemConfig("bundle", devProfiles, "{}");
    EXPECT_EQ(status, CompConfigServiceStatus::INVALID_PARAM);
}

HWTEST_F(MergeConfigProcessorTest, TestMergeDevAndSystemConfig_EmptyMergedResult, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    JsonProfile profile;
    profile.bundleName = "test.bundle";
    profile.profileContents[OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE] = "";
    std::vector<JsonProfile> devProfiles = {profile};

    auto [status, result] = processor.MergeDevAndSystemConfig("bundle", devProfiles, "");
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_TRUE(result.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestMergeEasyGoProfile_NullRows, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    auto [status, result] = processor.MergeEasyGoProfile("", "{}");
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_FALSE(result.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestMergeEasyGoProfile_WithValidConfigs, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    auto [status, result] = processor.MergeEasyGoProfile(R"({"key": "value"})", R"({"key": "override"})");
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_FALSE(result.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestAppendAlternateConfigs_EmptyAltType, TestSize.Level1)
{
    OHOS::CompConfigCommon::g_mockHasAlternateMode = false;

    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> allProcessedConfigs;
    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "modeOptions", "value"});
    std::unordered_set<std::string> easyGoMappingKeys = {"modeOptions"};

    processor.AppendAlternateConfigs(allProcessedConfigs, configs, easyGoMappingKeys, "bundle");

    EXPECT_TRUE(allProcessedConfigs.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestAppendAlternateConfigs_MatchingKeys, TestSize.Level1)
{
    OHOS::CompConfigCommon::g_mockHasAlternateMode = true;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "tablet";

    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> allProcessedConfigs;
    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "modeOptions", "value"});
    std::unordered_set<std::string> easyGoMappingKeys = {"modeOptions"};

    processor.AppendAlternateConfigs(allProcessedConfigs, configs, easyGoMappingKeys, "bundle");

    ASSERT_EQ(allProcessedConfigs.size(), 1);
    EXPECT_EQ(allProcessedConfigs[0].key_name, "modeOptions_tablet");
    EXPECT_EQ(allProcessedConfigs[0].value, "value");
    EXPECT_EQ(allProcessedConfigs[0].bundle_name, "bundle");
}

HWTEST_F(MergeConfigProcessorTest, TestAppendAlternateConfigs_NoMatchingKeys, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> allProcessedConfigs;
    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "someOtherKey", "value"});
    std::unordered_set<std::string> easyGoMappingKeys = {"modeOptions"};

    processor.AppendAlternateConfigs(allProcessedConfigs, configs, easyGoMappingKeys, "bundle");

    EXPECT_TRUE(allProcessedConfigs.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestAppendAlternateConfigs_MultipleConfigsOnlyMatchingAppended, TestSize.Level1)
{
    OHOS::CompConfigCommon::g_mockHasAlternateMode = true;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "phone";

    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> allProcessedConfigs;
    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "modeOptions", "value1"});
    configs.push_back({"bundle", false, "cameraOptions", "value2"});
    configs.push_back({"bundle", false, "unrelated", "value3"});
    std::unordered_set<std::string> easyGoMappingKeys = {"modeOptions", "cameraOptions"};

    processor.AppendAlternateConfigs(allProcessedConfigs, configs, easyGoMappingKeys, "bundle");

    ASSERT_EQ(allProcessedConfigs.size(), 2);
    EXPECT_EQ(allProcessedConfigs[0].key_name, "modeOptions_phone");
    EXPECT_EQ(allProcessedConfigs[1].key_name, "cameraOptions_phone");
}

HWTEST_F(MergeConfigProcessorTest, TestProcessBundlesForMerge_SystemDirectAppendsAlternate, TestSize.Level1)
{
    OHOS::CompConfigCommon::g_mockHasAlternateMode = true;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "tablet";

    BundleConfigProcessor bundleProc(db_);
    bundleProc.bundleNameToVersion_["test.bundle"] = 1;
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    SystemConfigsMap systemConfigsMap;
    std::vector<OHOS::CompConfigDataStorage::RawSystemConfigData> sysConfigs;
    sysConfigs.push_back({"test.bundle", R"({"modeOptions": "value"})"});
    systemConfigsMap["test.bundle"] = sysConfigs;
    std::unordered_map<std::string, std::vector<JsonProfile>> jsonProfilesMap;
    std::unordered_set<std::string> easyGoMappingKeys = {"modeOptions"};

    ProcessedConfigList result = processor.ProcessBundlesForMerge(
        systemConfigsMap, jsonProfilesMap, easyGoMappingKeys);

    ASSERT_EQ(result.size(), 2);
    bool foundOriginal = false;
    bool foundAlternate = false;
    for (const auto& config : result) {
        if (config.key_name == "modeOptions") {
            foundOriginal = true;
        }
        if (config.key_name == "modeOptions_tablet") {
            foundAlternate = true;
        }
    }
    EXPECT_TRUE(foundOriginal);
    EXPECT_TRUE(foundAlternate);
}

HWTEST_F(MergeConfigProcessorTest, TestProcessBundlesForMerge_SystemDirectNoAlternateDeviceType, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    bundleProc.bundleNameToVersion_["test.bundle"] = 1;
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    SystemConfigsMap systemConfigsMap;
    std::vector<OHOS::CompConfigDataStorage::RawSystemConfigData> sysConfigs;
    sysConfigs.push_back({"test.bundle", R"({"modeOptions": "value"})"});
    systemConfigsMap["test.bundle"] = sysConfigs;
    std::unordered_map<std::string, std::vector<JsonProfile>> jsonProfilesMap;
    std::unordered_set<std::string> easyGoMappingKeys;

    ProcessedConfigList result = processor.ProcessBundlesForMerge(
        systemConfigsMap, jsonProfilesMap, easyGoMappingKeys);

    ASSERT_EQ(result.size(), 1);
    EXPECT_EQ(result[0].key_name, "modeOptions");
}

HWTEST_F(MergeConfigProcessorTest, TestProcessBundlesForMerge_SystemKeyNotInMapping, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    bundleProc.bundleNameToVersion_["test.bundle"] = 1;
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    SystemConfigsMap systemConfigsMap;
    std::vector<OHOS::CompConfigDataStorage::RawSystemConfigData> sysConfigs;
    sysConfigs.push_back({"test.bundle", R"({"someOtherKey": "value"})"});
    systemConfigsMap["test.bundle"] = sysConfigs;
    std::unordered_map<std::string, std::vector<JsonProfile>> jsonProfilesMap;
    std::unordered_set<std::string> easyGoMappingKeys = {"modeOptions"};

    ProcessedConfigList result = processor.ProcessBundlesForMerge(
        systemConfigsMap, jsonProfilesMap, easyGoMappingKeys);

    ASSERT_EQ(result.size(), 1);
    EXPECT_EQ(result[0].key_name, "someOtherKey");
}

HWTEST_F(MergeConfigProcessorTest, TestProcessBundlesForMerge_DevAndSystemPath, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    bundleProc.bundleNameToVersion_["test.bundle"] = 1;
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    SystemConfigsMap systemConfigsMap;
    std::vector<OHOS::CompConfigDataStorage::RawSystemConfigData> sysConfigs;
    sysConfigs.push_back({"test.bundle", R"({"key": "sysValue"})"});
    systemConfigsMap["test.bundle"] = sysConfigs;

    JsonProfile profile;
    profile.bundleName = "test.bundle";
    profile.profileContents[OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE] = "{}";
    std::unordered_map<std::string, std::vector<JsonProfile>> jsonProfilesMap;
    jsonProfilesMap["test.bundle"] = {profile};
    std::unordered_set<std::string> easyGoMappingKeys = {"modeOptions"};

    ProcessedConfigList result = processor.ProcessBundlesForMerge(
        systemConfigsMap, jsonProfilesMap, easyGoMappingKeys);

    // The dev-and-system path goes through MergeDevAndSystemConfig, which does
    // not append alternate configs: exactly the original row is returned and no
    // "_<altType>" suffix may appear, regardless of the passed alternateDeviceType.
    ASSERT_EQ(result.size(), 1);
    for (const auto& config : result) {
        EXPECT_EQ(config.key_name.find("_tablet"), std::string::npos);
    }
}

HWTEST_F(MergeConfigProcessorTest, TestProcessBundlesForMerge_EmptyBundles, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    SystemConfigsMap systemConfigsMap;
    std::unordered_map<std::string, std::vector<JsonProfile>> jsonProfilesMap;
    std::unordered_set<std::string> easyGoMappingKeys = {"modeOptions"};

    ProcessedConfigList result = processor.ProcessBundlesForMerge(
        systemConfigsMap, jsonProfilesMap, easyGoMappingKeys);

    EXPECT_TRUE(result.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestConstructor_AlternateModeAddsSuffixedVisibleKeys, TestSize.Level1)
{
    OHOS::CompConfigCommon::g_mockHasAlternateMode = true;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "2in1";

    ConfigMeta meta;
    meta.configName = "testConfig";
    meta.namespace_ = "myNS";
    meta.appSpaceVisibleKeys = {"key1"};
    configMetas_.push_back(meta);

    BundleConfigProcessor bundleProc(db_);
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    // Alternate mode adds both the plain key and the <key>_<altType> suffixed key.
    EXPECT_NE(processor.appSpaceVisibleKeysSet_.find("myNS:key1"),
        processor.appSpaceVisibleKeysSet_.end());
    EXPECT_NE(processor.appSpaceVisibleKeysSet_.find("myNS:key1_2in1"),
        processor.appSpaceVisibleKeysSet_.end());
}

HWTEST_F(MergeConfigProcessorTest, TestProcessMergeConfigs_AlternateModeAppends, TestSize.Level1)
{
    // Enable alternate mode so processMergeConfigs picks up the alternate device type
    // and AppendAlternateConfigs appends suffixed rows for easyGo-mapped keys.
    OHOS::CompConfigCommon::g_mockHasAlternateMode = true;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "2in1";

    // Pin the singleton easyGoMapping so the test is independent of other test
    // files that may clear ConfigMetaHelper's mapping (the singleton is shared).
    ConfigMetaHelper& metaHelper = ConfigMetaHelper::GetInstance();
    metaHelper.easyGoMappingMap_ = {{"displayModeOptions", "modeOptions"}};

    CompConfigDataStorage::createAppVersionTable(db_);
    CompConfigDataStorage::createProcessedConfigTable(db_);
    CompConfigDataStorage::createRawSystemConfigTable(db_);
    BundleConfigProcessor bundleProc(db_);
    bundleProc.bundleNameToVersion_["test.bundle"] = 1;

    // Seed a raw system config containing a key that maps to an easyGo mapping value.
    std::vector<OHOS::CompConfigDataStorage::RawSystemConfigData> rawConfigs;
    rawConfigs.push_back({"test.bundle", R"({"modeOptions": "value"})"});
    CompConfigDataStorage::batchInsertRawSystemConfig(db_, rawConfigs);

    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    CompConfigServiceStatus result = processor.processMergeConfigs();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);

    // modeOptions is in the easyGoMapping value set, so an alternate
    // suffixed row modeOptions_2in1 must have been persisted.
    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> processed;
    CompConfigDataStorage::getProcessedConfigByBundle(db_, "test.bundle", processed);
    bool foundOriginal = false;
    bool foundAlternate = false;
    for (const auto& config : processed) {
        if (config.key_name == "modeOptions") {
            foundOriginal = true;
        }
        if (config.key_name == "modeOptions_2in1") {
            foundAlternate = true;
        }
    }
    EXPECT_TRUE(foundOriginal);
    EXPECT_TRUE(foundAlternate);

    // Restore the default easyGoMapping value set to avoid polluting later tests.
    metaHelper.easyGoMappingMap_ = {
        {"cameraOptions", "cameraOptions"},
        {"multiModalInputOptions", "multiModalInputOptions"},
        {"numKeyOptions", "numKeyOptions"},
        {"contextMenuOptions", "contextMenuOptions"},
        {"displayModeOptions", "modeOptions"},
        {"settingDisplayOptions", "settingDisplayOptions"}
    };
}

HWTEST_F(MergeConfigProcessorTest, TestProcessBundlesForMerge_DevMergeFailureContinues, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(db_);
    bundleProc.bundleNameToVersion_["test.bundle"] = 1;
    MergeConfigProcessor processor(db_, bundleProc, configMetas_);

    // An unknown profile type makes MergeAppAndSystemConfig return INVALID_PARAM,
    // so ProcessBundlesForMerge must skip this bundle and keep processing the rest.
    SystemConfigsMap systemConfigsMap;
    std::vector<OHOS::CompConfigDataStorage::RawSystemConfigData> sysConfigs;
    sysConfigs.push_back({"test.bundle", R"({"key": "sysValue"})"});
    systemConfigsMap["test.bundle"] = sysConfigs;

    JsonProfile profile;
    profile.bundleName = "test.bundle";
    profile.profileContents[static_cast<OHOS::AppExecFwk::ProfileType>(999)] = "{}";
    std::unordered_map<std::string, std::vector<JsonProfile>> jsonProfilesMap;
    jsonProfilesMap["test.bundle"] = {profile};
    std::unordered_set<std::string> easyGoMappingKeys = {"modeOptions"};

    ProcessedConfigList result = processor.ProcessBundlesForMerge(
        systemConfigsMap, jsonProfilesMap, easyGoMappingKeys);

    EXPECT_TRUE(result.empty());
}
}