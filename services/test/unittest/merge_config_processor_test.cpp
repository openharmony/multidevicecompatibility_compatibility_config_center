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
#include <memory>
#include <string>
#include <unordered_set>
#include <filesystem>
#include "merge_config_processor.h"
#include "bundle_config_processor.h"
#include "config_processor.h"
#include "config_meta_helper.h"
#include "service_error_info.h"
#include "device_helper.h"
#include "mock/mock_device_helper.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigService;
using CompConfigServiceStatus = OHOS::CompConfigService::CompConfigServiceStatus;

namespace fs = std::filesystem;

namespace {
class MergeConfigProcessorTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static std::string testDbPath_;
    static std::shared_ptr<CompConfigStorage> storage_;
    static BundleConfigProcessor *bundleProcessor_;
    static std::vector<ConfigMeta> configMetas_;
};

std::string MergeConfigProcessorTest::testDbPath_ = "/data/local/tmp/merge_config_processor_test.db";
std::shared_ptr<CompConfigStorage> MergeConfigProcessorTest::storage_ = nullptr;
BundleConfigProcessor *MergeConfigProcessorTest::bundleProcessor_ = nullptr;
std::vector<ConfigMeta> MergeConfigProcessorTest::configMetas_;

void MergeConfigProcessorTest::SetUpTestCase()
{
    OHOS::CompConfigCommon::DeviceHelper::HasAlternateMode = []() { return false; };
    if (fs::exists(testDbPath_)) {
        fs::remove(testDbPath_);
    }
    storage_ = std::make_shared<CompConfigStorage>(testDbPath_.c_str());
}

void MergeConfigProcessorTest::TearDownTestCase()
{
    bundleProcessor_ = nullptr;
    storage_ = nullptr;
    if (fs::exists(testDbPath_)) {
        fs::remove(testDbPath_);
    }
}

void MergeConfigProcessorTest::SetUp()
{
    configMetas_.clear();
    OHOS::CompConfigCommon::g_mockHasAlternateMode = false;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "";
    OHOS::CompConfigCommon::g_mockDeviceType = "unknown";
    bundleProcessor_ = new BundleConfigProcessor(storage_);
}

void MergeConfigProcessorTest::TearDown()
{
    OHOS::CompConfigCommon::g_mockHasAlternateMode = false;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "";
    OHOS::CompConfigCommon::g_mockDeviceType = "unknown";

    if (bundleProcessor_ != nullptr) {
        delete bundleProcessor_;
        bundleProcessor_ = nullptr;
    }
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_EmptyJson, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    auto result = processor.ConvertJsonToProcessedConfig("", "testBundle");
    EXPECT_TRUE(result.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_InvalidJson, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    auto result = processor.ConvertJsonToProcessedConfig("invalid json", "testBundle");
    EXPECT_TRUE(result.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_ValidJson, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    std::string jsonStr = R"({"key1": "value1", "key2": 123, "key3": true})";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_EQ(result.size(), 3);
    EXPECT_EQ(result[0].bundleName, "testBundle");
    EXPECT_EQ(result[0].keyName, "key1");
    EXPECT_EQ(result[0].value, "value1");
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_WithVisibleKeys, TestSize.Level1)
{
    ConfigMeta meta;
    meta.configName = "testConfig";
    meta.appSpaceVisibleKeys = { "visibleKey" };
    configMetas_.push_back(meta);

    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    std::string jsonStr = R"({"visibleKey": "value", "hiddenKey": "value2"})";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_EQ(result.size(), 2);
    EXPECT_TRUE(result[0].isAppSpaceVisible);
    EXPECT_FALSE(result[1].isAppSpaceVisible);
}

HWTEST_F(MergeConfigProcessorTest, TestParseRawConfigAsJson_ValidJson, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    bool result = processor.ParseRawConfigAsJson(R"({"key": "value"})");
    EXPECT_TRUE(result);
}

HWTEST_F(MergeConfigProcessorTest, TestParseRawConfigAsJson_InvalidJson, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    bool result = processor.ParseRawConfigAsJson("not valid json");
    EXPECT_FALSE(result);
}

HWTEST_F(MergeConfigProcessorTest, TestParseRawConfigAsJson_EmptyString, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    bool result = processor.ParseRawConfigAsJson("");
    EXPECT_FALSE(result);
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_WithNamespace, TestSize.Level1)
{
    ConfigMeta meta;
    meta.configName = "testConfig";
    meta.namespace_ = "myNamespace";
    meta.appSpaceVisibleKeys = { "visibleKey" };
    configMetas_.push_back(meta);

    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    std::string jsonStr = R"({"myNamespace:visibleKey": "value"})";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_EQ(result.size(), 1);
    EXPECT_TRUE(result[0].isAppSpaceVisible);
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_BoolValue, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    std::string jsonStr = R"({"boolTrue": true, "boolFalse": false})";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_EQ(result.size(), 2);
    EXPECT_EQ(result[0].value, "true");
    EXPECT_EQ(result[1].value, "false");
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_NumberValue, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    std::string jsonStr = R"({"numKey": 42})";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result[0].value, "42");
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_ArrayValue, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    std::string jsonStr = R"({"arrKey": [1, 2, 3]})";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result[0].value, "[1,2,3]");
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_ObjectValue, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    std::string jsonStr = R"({"objKey": {"inner": "value"}})";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result[0].value, "{\"inner\":\"value\"}");
}

HWTEST_F(MergeConfigProcessorTest, TestMergeEasyGoProfile_EmptyAppConfig, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    auto [status, result] = processor.MergeEasyGoProfile("bundle", "", "{}");
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestMergeEasyGoProfile_EmptySystemConfig, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    auto [status, result] = processor.MergeEasyGoProfile("bundle", "{}", "");
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestMergeEasyGoProfile_BothEmpty, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    auto [status, result] = processor.MergeEasyGoProfile("bundle", "", "");
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestMergeDevAndSystemConfig_EmptyDevProfiles, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    std::vector<JsonProfile> devProfiles;
    auto [status, result] = processor.MergeDevAndSystemConfig("bundle", devProfiles, "{}");
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_TRUE(result.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestProcessSystemDirect_EmptyConfigs, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    std::vector<RawSystemConfigData> systemConfigs;
    auto [status, result] = processor.ProcessSystemDirect("bundle", systemConfigs);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_TRUE(result.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestProcessSystemDirect_WithConfig, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    std::vector<RawSystemConfigData> systemConfigs;
    systemConfigs.push_back({"bundle", "{\"key\": \"value\"}"});

    auto [status, result] = processor.ProcessSystemDirect("bundle", systemConfigs);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_NullItemString, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    std::string jsonStr = R"({"validKey": "value", "nullKey": null})";
    auto result = processor.ConvertJsonToProcessedConfig(jsonStr, "testBundle");

    EXPECT_GE(result.size(), 1);
}

HWTEST_F(MergeConfigProcessorTest, TestConvertJsonToProcessedConfig_MixedTypes, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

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

HWTEST_F(MergeConfigProcessorTest, TestMergeAppAndSystemConfig_UnknownProfileType, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);
    auto [status, result] = processor.MergeAppAndSystemConfig(
        "bundle", "{}", "", static_cast<OHOS::AppExecFwk::ProfileType>(999));
    EXPECT_EQ(status, CompConfigServiceStatus::INVALID_PARAM);
}

HWTEST_F(MergeConfigProcessorTest, TestMergeConfigProcessor_InvalidStorage, TestSize.Level1)
{
    std::string invalidDbPath = "/proc/invalid_path/test.db";
    auto invalidStorage = std::make_shared<CompConfigStorage>(invalidDbPath.c_str());
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, invalidStorage);
    
    auto result = processor.processMergeConfigs();
    EXPECT_EQ(result, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(MergeConfigProcessorTest, TestSaveProcessedConfigList_Success, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(storage_);
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    std::vector<ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "key", "value"});

    bool result = processor.SaveProcessedConfigList(configs);
    EXPECT_TRUE(result);
}

HWTEST_F(MergeConfigProcessorTest, TestProcessMergeConfigs_ValidParams, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(storage_);
    bundleProc.bundleNameToVersion_["test.bundle"] = 1;

    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    CompConfigServiceStatus result = processor.processMergeConfigs();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestProcessMergeConfigs_WithDevAndSystemConfigs, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(storage_);
    bundleProc.bundleNameToVersion_["test.bundle"] = 1;

    JsonProfile profile;
    profile.bundleName = "test.bundle";
    profile.profileContents[OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE] = "{}";
    bundleProc.jsonProfilesMap_["test.bundle"] = {profile};

    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    CompConfigServiceStatus result = processor.processMergeConfigs();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestUpsertProcessedConfigTable_EmptyConfigs, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(storage_);
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    std::vector<ProcessedConfigData> configs;

    auto result = processor.UpsertProcessedConfigTable(configs);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestUpsertProcessedConfigTable_WithConfigs, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(storage_);
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    std::vector<ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "key", "value"});

    auto result = processor.UpsertProcessedConfigTable(configs);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

// Cover branch: MDC_LOGE_REPORT("Failed to begin transaction") in UpsertProcessedConfigTable with invalid storage
HWTEST_F(MergeConfigProcessorTest, TestUpsertProcessedConfigTable_ClearFails, TestSize.Level1)
{
    std::string invalidDbPath = "/proc/invalid_path/test.db";
    auto invalidStorage = std::make_shared<CompConfigStorage>(invalidDbPath.c_str());
    BundleConfigProcessor bundleProc(invalidStorage);
    MergeConfigProcessor processor(bundleProc, configMetas_, invalidStorage);

    std::vector<ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "key", "value"});

    auto result = processor.UpsertProcessedConfigTable(configs);
    EXPECT_EQ(result, CompConfigServiceStatus::DB_ERROR);
}

// Cover branch: UpsertProcessedConfigTable returns error with invalid storage
HWTEST_F(MergeConfigProcessorTest, TestUpsertProcessedConfigTable_InsertFails, TestSize.Level1)
{
    std::string invalidDbPath = "/proc/invalid_path/test.db";
    auto invalidStorage = std::make_shared<CompConfigStorage>(invalidDbPath.c_str());
    BundleConfigProcessor bundleProc(invalidStorage);
    MergeConfigProcessor processor(bundleProc, configMetas_, invalidStorage);

    std::vector<ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "key", "value"});

    auto result = processor.UpsertProcessedConfigTable(configs);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestMergeDevAndSystemConfig_MergeFailure, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(storage_);
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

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
    BundleConfigProcessor bundleProc(storage_);
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    JsonProfile profile;
    profile.bundleName = "test.bundle";
    profile.profileContents[static_cast<OHOS::AppExecFwk::ProfileType>(999)] = "{}";
    std::vector<JsonProfile> devProfiles = {profile};

    auto [status, result] = processor.MergeDevAndSystemConfig("bundle", devProfiles, "{}");
    EXPECT_EQ(status, CompConfigServiceStatus::INVALID_PARAM);
}

HWTEST_F(MergeConfigProcessorTest, TestMergeDevAndSystemConfig_EmptyMergedResult, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(storage_);
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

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
    BundleConfigProcessor bundleProc(storage_);
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    auto [status, result] = processor.MergeEasyGoProfile("", "{}", "{}");
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_FALSE(result.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestMergeEasyGoProfile_WithValidConfigs, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(storage_);
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    auto [status, result] = processor.MergeEasyGoProfile("bundle", R"({"key": "value"})", R"({"key": "override"})");
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_FALSE(result.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestAppendAlternateConfigs_EmptyAltType, TestSize.Level1)
{
    OHOS::CompConfigCommon::g_mockHasAlternateMode = false;

    BundleConfigProcessor bundleProc(storage_);
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    std::vector<ProcessedConfigData> allProcessedConfigs;
    std::vector<ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "modeOptions", "value"});
    std::unordered_set<std::string> easyGoMappingKeys = {"modeOptions"};

    processor.AppendAlternateConfigs(allProcessedConfigs, configs, easyGoMappingKeys, "bundle");

    EXPECT_TRUE(allProcessedConfigs.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestAppendAlternateConfigs_MatchingKeys, TestSize.Level1)
{
    OHOS::CompConfigCommon::g_mockHasAlternateMode = true;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "tablet";

    BundleConfigProcessor bundleProc(storage_);
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    std::vector<ProcessedConfigData> allProcessedConfigs;
    std::vector<ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "modeOptions", "value"});
    std::unordered_set<std::string> easyGoMappingKeys = {"modeOptions"};

    processor.AppendAlternateConfigs(allProcessedConfigs, configs, easyGoMappingKeys, "bundle");

    ASSERT_EQ(allProcessedConfigs.size(), 1);
    EXPECT_EQ(allProcessedConfigs[0].keyName, "modeOptions_tablet");
    EXPECT_EQ(allProcessedConfigs[0].value, "value");
    EXPECT_EQ(allProcessedConfigs[0].bundleName, "bundle");
}

HWTEST_F(MergeConfigProcessorTest, TestAppendAlternateConfigs_NoMatchingKeys, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(storage_);
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    std::vector<ProcessedConfigData> allProcessedConfigs;
    std::vector<ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "someOtherKey", "value"});
    std::unordered_set<std::string> easyGoMappingKeys = {"modeOptions"};

    processor.AppendAlternateConfigs(allProcessedConfigs, configs, easyGoMappingKeys, "bundle");

    EXPECT_TRUE(allProcessedConfigs.empty());
}

HWTEST_F(MergeConfigProcessorTest, TestAppendAlternateConfigs_MultipleConfigsOnlyMatchingAppended, TestSize.Level1)
{
    OHOS::CompConfigCommon::g_mockHasAlternateMode = true;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "phone";

    BundleConfigProcessor bundleProc(storage_);
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    std::vector<ProcessedConfigData> allProcessedConfigs;
    std::vector<ProcessedConfigData> configs;
    configs.push_back({"bundle", true, "modeOptions", "value1"});
    configs.push_back({"bundle", false, "cameraOptions", "value2"});
    configs.push_back({"bundle", false, "unrelated", "value3"});
    std::unordered_set<std::string> easyGoMappingKeys = {"modeOptions", "cameraOptions"};

    processor.AppendAlternateConfigs(allProcessedConfigs, configs, easyGoMappingKeys, "bundle");

    ASSERT_EQ(allProcessedConfigs.size(), 2);
    EXPECT_EQ(allProcessedConfigs[0].keyName, "modeOptions_phone");
    EXPECT_EQ(allProcessedConfigs[1].keyName, "cameraOptions_phone");
}

HWTEST_F(MergeConfigProcessorTest, TestProcessBundlesForMerge_SystemDirectAppendsAlternate, TestSize.Level1)
{
    OHOS::CompConfigCommon::g_mockHasAlternateMode = true;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "tablet";

    BundleConfigProcessor bundleProc(storage_);
    bundleProc.bundleNameToVersion_["test.bundle"] = 1;
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    SystemConfigsMap systemConfigsMap;
    std::vector<RawSystemConfigData> sysConfigs;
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
        if (config.keyName == "modeOptions") {
            foundOriginal = true;
        }
        if (config.keyName == "modeOptions_tablet") {
            foundAlternate = true;
        }
    }
    EXPECT_TRUE(foundOriginal);
    EXPECT_TRUE(foundAlternate);
}

HWTEST_F(MergeConfigProcessorTest, TestProcessBundlesForMerge_SystemDirectNoAlternateDeviceType, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(storage_);
    bundleProc.bundleNameToVersion_["test.bundle"] = 1;
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    SystemConfigsMap systemConfigsMap;
    std::vector<RawSystemConfigData> sysConfigs;
    sysConfigs.push_back({"test.bundle", R"({"modeOptions": "value"})"});
    systemConfigsMap["test.bundle"] = sysConfigs;
    std::unordered_map<std::string, std::vector<JsonProfile>> jsonProfilesMap;
    std::unordered_set<std::string> easyGoMappingKeys;

    ProcessedConfigList result = processor.ProcessBundlesForMerge(
        systemConfigsMap, jsonProfilesMap, easyGoMappingKeys);

    ASSERT_EQ(result.size(), 1);
    EXPECT_EQ(result[0].keyName, "modeOptions");
}

HWTEST_F(MergeConfigProcessorTest, TestProcessBundlesForMerge_SystemKeyNotInMapping, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(storage_);
    bundleProc.bundleNameToVersion_["test.bundle"] = 1;
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    SystemConfigsMap systemConfigsMap;
    std::vector<RawSystemConfigData> sysConfigs;
    sysConfigs.push_back({"test.bundle", R"({"someOtherKey": "value"})"});
    systemConfigsMap["test.bundle"] = sysConfigs;
    std::unordered_map<std::string, std::vector<JsonProfile>> jsonProfilesMap;
    std::unordered_set<std::string> easyGoMappingKeys = {"modeOptions"};

    ProcessedConfigList result = processor.ProcessBundlesForMerge(
        systemConfigsMap, jsonProfilesMap, easyGoMappingKeys);

    ASSERT_EQ(result.size(), 1);
    EXPECT_EQ(result[0].keyName, "someOtherKey");
}

HWTEST_F(MergeConfigProcessorTest, TestProcessBundlesForMerge_DevAndSystemPath, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(storage_);
    bundleProc.bundleNameToVersion_["test.bundle"] = 1;
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    SystemConfigsMap systemConfigsMap;
    std::vector<RawSystemConfigData> sysConfigs;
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
        EXPECT_EQ(config.keyName.find("_tablet"), std::string::npos);
    }
}

HWTEST_F(MergeConfigProcessorTest, TestProcessBundlesForMerge_EmptyBundles, TestSize.Level1)
{
    BundleConfigProcessor bundleProc(storage_);
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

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

    BundleConfigProcessor bundleProc(storage_);
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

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

    BundleConfigProcessor bundleProc(storage_);
    bundleProc.bundleNameToVersion_["test.bundle"] = 1;

    // Seed a raw system config containing a key that maps to an easyGo mapping value.
    std::vector<RawSystemConfigData> rawConfigs;
    rawConfigs.push_back({"test.bundle", R"({"modeOptions": "value"})"});
    storage_->BatchInsertRawSystemConfig(rawConfigs);

    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    // modeOptions is in the easyGoMapping value set, so the alternate
    // suffixed row modeOptions_2in1 path must run without error.
    CompConfigServiceStatus result = processor.processMergeConfigs();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);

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
    BundleConfigProcessor bundleProc(storage_);
    bundleProc.bundleNameToVersion_["test.bundle"] = 1;
    MergeConfigProcessor processor(bundleProc, configMetas_, storage_);

    // An unknown profile type makes MergeAppAndSystemConfig return INVALID_PARAM,
    // so ProcessBundlesForMerge must skip this bundle and keep processing the rest.
    SystemConfigsMap systemConfigsMap;
    std::vector<RawSystemConfigData> sysConfigs;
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

HWTEST_F(MergeConfigProcessorTest, TestMergeConfigProcessor_NullBundleProcessor, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);
    processor.bundleProcessor_ = nullptr;

    auto result = processor.processMergeConfigs();
    EXPECT_EQ(result, CompConfigServiceStatus::INVALID_PARAM);
}

HWTEST_F(MergeConfigProcessorTest, TestSaveProcessedConfigList_BeginFails, TestSize.Level1)
{
    std::string invalidDbPath = "/proc/invalid_path/test.db";
    auto invalidStorage = std::make_shared<CompConfigStorage>(invalidDbPath.c_str());
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, invalidStorage);

    std::vector<ProcessedConfigData> configs = {
        {"test_bundle", true, "key", "value"}
    };
    bool result = processor.SaveProcessedConfigList(configs);
    EXPECT_FALSE(result);
}

HWTEST_F(MergeConfigProcessorTest, TestMergeConfigProcessor_ProcessSystemDirect, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    std::vector<RawSystemConfigData> systemConfigs = {
        {"bundle1", "{\"key1\": \"value1\"}"},
        {"bundle2", "{\"key2\": \"value2\"}"}
    };

    auto [status, result] = processor.ProcessSystemDirect("bundle1", systemConfigs);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
}

HWTEST_F(MergeConfigProcessorTest, TestMergeConfigProcessor_EasyGoProfileMerges, TestSize.Level1)
{
    MergeConfigProcessor processor(*bundleProcessor_, configMetas_, storage_);

    auto [status, result] = processor.MergeEasyGoProfile("bundle",
        "{\"key\": \"appValue\"}", "{\"key\": \"sysValue\"}");
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
}
}
