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
#include <fstream>
#include <filesystem>
#include "config_processor.h"
#include "comp_config_storage.h"
#include "service_error_info.h"
#include "device_helper.h"

#define DeviceHelper DeviceHelperMock
#define VersionUtils VersionUtilsMock
#define cJSON_PrintUnformatted cJSON_PrintUnformatted_mock

#include "mock/mock_device_helper.h"
#include "version_utils_test_mock.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigService;
using OHOS::CompConfigService::ConfigProcessor;
using OHOS::CompConfigService::ConfigMeta;
using OHOS::CompConfigService::GeneralConfig;
using CompConfigServiceStatus = OHOS::CompConfigService::CompConfigServiceStatus;

namespace fs = std::filesystem;

class ConfigProcessorTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static std::string testDbPath_;
    static std::string testDir_;
    static std::shared_ptr<CompConfigStorage> storage_;
    static ConfigProcessor *processor_;

    static void CreateTestFile(const std::string &filename, const std::string &content);
    static void CleanTestDir();
};

std::string ConfigProcessorTest::testDbPath_ = "/data/local/tmp/comp_config_storage_test.db";
std::string ConfigProcessorTest::testDir_ = "/data/local/tmp/config_processor_test/";
std::shared_ptr<CompConfigStorage> ConfigProcessorTest::storage_ = nullptr;
ConfigProcessor *ConfigProcessorTest::processor_ = nullptr;

void ConfigProcessorTest::SetUpTestCase()
{
    OHOS::CompConfigCommon::DeviceHelper::HasAlternateMode = []() { return false; };
    if (fs::exists(testDbPath_)) {
        fs::remove(testDbPath_);
    }
    storage_ = std::make_shared<CompConfigStorage>(testDbPath_.c_str());

    CleanTestDir();
    fs::create_directories(testDir_);
}

void ConfigProcessorTest::TearDownTestCase()
{
    processor_ = nullptr;
    storage_ = nullptr;
    CleanTestDir();
    if (fs::exists(testDbPath_)) {
        fs::remove(testDbPath_);
    }
}

void ConfigProcessorTest::SetUp()
{
    OHOS::CompConfigCommon::g_mockUseFseekMock = false;
    OHOS::CompConfigCommon::g_mockFseekResult = 0;
    OHOS::CompConfigCommon::g_mockFseekFailAtCall = -1;
    OHOS::CompConfigCommon::g_mockFseekCallCount = 0;
    OHOS::CompConfigCommon::g_mockUseFcloseMock = false;
    OHOS::CompConfigCommon::g_mockFcloseResult = 0;
    processor_ = new ConfigProcessor(testDir_, storage_);
}

void ConfigProcessorTest::TearDown()
{
    OHOS::CompConfigCommon::g_mockUseFseekMock = false;
    OHOS::CompConfigCommon::g_mockFseekResult = 0;
    OHOS::CompConfigCommon::g_mockFseekFailAtCall = -1;
    OHOS::CompConfigCommon::g_mockFseekCallCount = 0;
    OHOS::CompConfigCommon::g_mockUseFcloseMock = false;
    OHOS::CompConfigCommon::g_mockFcloseResult = 0;
    if (processor_ != nullptr) {
        delete processor_;
        processor_ = nullptr;
    }
    CleanTestDir();
    fs::create_directories(testDir_);
}

void ConfigProcessorTest::CreateTestFile(const std::string &filename, const std::string &content)
{
    std::string filepath = testDir_ + "/" + filename;
    std::ofstream file(filepath);
    file << content;
    file.close();
}

void ConfigProcessorTest::CleanTestDir()
{
    if (fs::exists(testDir_)) {
        fs::remove_all(testDir_);
    }
}

namespace {

HWTEST_F(ConfigProcessorTest, TestProcessConfig_NoMetaFile, TestSize.Level1)
{
    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::FILE_READ_ERROR);
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_EmptyMetaFile, TestSize.Level1)
{
    CreateTestFile("config_meta.json", "");
    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::FILE_READ_ERROR);
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_InvalidJsonMeta, TestSize.Level1)
{
    CreateTestFile("config_meta.json", "invalid json {{{");
    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::JSON_PARSE_ERROR);
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_EmptyJsonObject, TestSize.Level1)
{
    CreateTestFile("config_meta.json", "{}");
    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::JSON_PARSE_ERROR);
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_ValidMetaWithConfig, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {
            "namespace": "testNamespace",
            "excludeProductSeries": [],
            "appSpaceVisibleKeys": ["key1", "key2"]
        }
    })";
    CreateTestFile("config_meta.json", metaContent);

    std::string configContent = R"({
        "testBundle": {
            "key": "value"
        }
    })";
    CreateTestFile("testConfig.json", configContent);

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_MissingConfigFile, TestSize.Level1)
{
    std::string metaContent = R"({
        "missingConfig": {
            "namespace": "testNamespace"
        }
    })";
    CreateTestFile("config_meta.json", metaContent);

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_ExcludedProductSeries, TestSize.Level1)
{
    std::string metaContent = R"({
        "excludedConfig": {
            "namespace": "testNamespace",
            "excludeProductSeries": ["unknown", "excludedBrand"]
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("excludedConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestParseConfigMeta_NonObjectNode, TestSize.Level1)
{
    std::string metaContent = R"({
        "validConfig": {
            "namespace": "testNamespace"
        },
        "invalidArray": [1, 2, 3],
        "invalidString": "notAnObject"
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("validConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto metas = processor_->GetConfigMetas();
    EXPECT_EQ(metas.size(), 1);
    EXPECT_EQ(metas[0].configName, "validConfig");
}

HWTEST_F(ConfigProcessorTest, TestParseConfigMeta_WithNamespace, TestSize.Level1)
{
    std::string metaContent = R"({
        "configWithNamespace": {
            "namespace": "myNamespace"
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("configWithNamespace.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto metas = processor_->GetConfigMetas();
    EXPECT_EQ(metas.size(), 1);
    EXPECT_EQ(metas[0].namespace_, "myNamespace");
}

HWTEST_F(ConfigProcessorTest, TestParseConfigMeta_WithoutNamespace, TestSize.Level1)
{
    std::string metaContent = R"({
        "configNoNamespace": {}
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("configNoNamespace.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto metas = processor_->GetConfigMetas();
    EXPECT_EQ(metas.size(), 1);
    EXPECT_TRUE(metas[0].namespace_.empty());
}

HWTEST_F(ConfigProcessorTest, TestParseConfigMeta_WithExcludeProductSeries, TestSize.Level1)
{
    std::string metaContent = R"({
        "configWithExclude": {
            "excludeProductSeries": ["brand1", "brand2", "brand3"]
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("configWithExclude.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto metas = processor_->GetConfigMetas();
    EXPECT_EQ(metas.size(), 1);
    EXPECT_EQ(metas[0].excludeProductSeries.size(), 3);
}

HWTEST_F(ConfigProcessorTest, TestParseConfigMeta_WithAppSpaceVisibleKeys, TestSize.Level1)
{
    std::string metaContent = R"({
        "configWithVisibleKeys": {
            "appSpaceVisibleKeys": ["keyA", "keyB"]
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("configWithVisibleKeys.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto metas = processor_->GetConfigMetas();
    EXPECT_EQ(metas.size(), 1);
    EXPECT_EQ(metas[0].appSpaceVisibleKeys.size(), 2);
}

HWTEST_F(ConfigProcessorTest, TestGetConfigMetaByConfigName_Found, TestSize.Level1)
{
    std::string metaContent = R"({
        "existingConfig": {
            "namespace": "testNamespace"
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("existingConfig.json", R"({"bundle": {"key": "value"}})");

    processor_->ProcessConfig();

    auto result = processor_->GetConfigMetaByConfigName("existingConfig");
    EXPECT_TRUE(result.has_value());
    EXPECT_EQ(result->configName, "existingConfig");
    EXPECT_EQ(result->namespace_, "testNamespace");
}

HWTEST_F(ConfigProcessorTest, TestGetConfigMetaByConfigName_NotFound, TestSize.Level1)
{
    std::string metaContent = R"({
        "config1": {}
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("config1.json", R"({"bundle": {"key": "value"}})");

    processor_->ProcessConfig();

    auto result = processor_->GetConfigMetaByConfigName("nonexistentConfig");
    EXPECT_FALSE(result.has_value());
}

HWTEST_F(ConfigProcessorTest, TestGetConfigMetaByConfigName_BeforeProcess, TestSize.Level1)
{
    auto result = processor_->GetConfigMetaByConfigName("anyConfig");
    EXPECT_FALSE(result.has_value());
}

HWTEST_F(ConfigProcessorTest, TestGetAppSpaceVisibleKeysMap_EmptyKeys, TestSize.Level1)
{
    std::string metaContent = R"({
        "configEmptyKeys": {
            "appSpaceVisibleKeys": []
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("configEmptyKeys.json", R"({"bundle": {"key": "value"}})");

    processor_->ProcessConfig();

    auto keyMap = processor_->GetAppSpaceVisibleKeysMap();
    EXPECT_TRUE(keyMap.empty());
}

HWTEST_F(ConfigProcessorTest, TestGetAppSpaceVisibleKeysMap_NonEmptyKeys, TestSize.Level1)
{
    std::string metaContent = R"({
        "configWithKeys": {
            "appSpaceVisibleKeys": ["key1", "key2"]
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("configWithKeys.json", R"({"bundle": {"key": "value"}})");

    processor_->ProcessConfig();

    auto keyMap = processor_->GetAppSpaceVisibleKeysMap();
    EXPECT_EQ(keyMap.size(), 1);
    EXPECT_EQ(keyMap["configWithKeys"].size(), 2);
}

HWTEST_F(ConfigProcessorTest, TestGetAppSpaceVisibleKeysMap_MultipleConfigs, TestSize.Level1)
{
    std::string metaContent = R"({
        "configWithKeys": {
            "appSpaceVisibleKeys": ["key1"]
        },
        "configEmptyKeys": {
            "appSpaceVisibleKeys": []
        },
        "configNoKeysField": {}
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("configWithKeys.json", R"({"bundle": {"key": "value"}})");
    CreateTestFile("configEmptyKeys.json", R"({"bundle": {"key": "value"}})");
    CreateTestFile("configNoKeysField.json", R"({"bundle": {"key": "value"}})");

    processor_->ProcessConfig();

    auto keyMap = processor_->GetAppSpaceVisibleKeysMap();
    EXPECT_EQ(keyMap.size(), 1);
}

HWTEST_F(ConfigProcessorTest, TestBuildGeneralRawConfig_ValidConfig, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {
            "namespace": "testNS"
        }
    })";
    CreateTestFile("config_meta.json", metaContent);

    std::string configContent = R"({
        "validBundle": {
            "key": "value"
        }
    })";
    CreateTestFile("testConfig.json", configContent);

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestBuildGeneralRawConfig_InvalidConfigJson, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {}
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", "not a valid json object");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestBuildGeneralRawConfig_EmptyJsonObject, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {}
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", "{}");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestGetConfigMetas_AfterMultipleProcess, TestSize.Level1)
{
    std::string metaContent1 = R"({"config1": {}})";
    CreateTestFile("config_meta.json", metaContent1);
    CreateTestFile("config1.json", R"({"bundle": {"key": "value"}})");

    processor_->ProcessConfig();
    auto metas1 = processor_->GetConfigMetas();
    EXPECT_EQ(metas1.size(), 1);

    std::string metaContent2 = R"({"config1": {}, "config2": {}})";
    CreateTestFile("config_meta.json", metaContent2);
    CreateTestFile("config2.json", R"({"bundle": {"key": "value"}})");

    processor_->ProcessConfig();
    auto metas2 = processor_->GetConfigMetas();
    EXPECT_EQ(metas2.size(), 2);
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_LargeExcludeList, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {
            "excludeProductSeries": ["brand1", "brand2", "brand3", "brand4", "brand5",
            "brand6", "brand7", "brand8", "brand9", "brand10"]
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_LargeVisibleKeys, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {
            "appSpaceVisibleKeys": ["key1", "key2", "key3", "key4", "key5",
                                    "key6", "key7", "key8", "key9", "key10"]
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto keyMap = processor_->GetAppSpaceVisibleKeysMap();
    EXPECT_EQ(keyMap["testConfig"].size(), 10);
}

HWTEST_F(ConfigProcessorTest, TestGetConfigMetas_InitialState, TestSize.Level1)
{
    auto metas = processor_->GetConfigMetas();
    EXPECT_TRUE(metas.empty());
}

HWTEST_F(ConfigProcessorTest, TestConfigProcessorConstruction, TestSize.Level1)
{
    std::shared_ptr<CompConfigStorage> nullStorage = nullptr;
    ConfigProcessor nullProcessor("/data/local/temp/data_test/", nullStorage);

    auto metas = nullProcessor.GetConfigMetas();
    EXPECT_TRUE(metas.empty());
}

HWTEST_F(ConfigProcessorTest, TestConfigProcessor_WithValidStorage, TestSize.Level1)
{
    EXPECT_NE(storage_, nullptr);
    EXPECT_NE(processor_, nullptr);

    auto metas = processor_->GetConfigMetas();
    EXPECT_TRUE(metas.empty());
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_ReturnValue, TestSize.Level1)
{
    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_TRUE(ret == CompConfigServiceStatus::OK || ret == CompConfigServiceStatus::FILE_READ_ERROR);
}

HWTEST_F(ConfigProcessorTest, TestGetConfigMetas_ReturnType, TestSize.Level1)
{
    auto metas = processor_->GetConfigMetas();
    EXPECT_EQ(metas.size(), 0);
}

HWTEST_F(ConfigProcessorTest, TestGetConfigMetaByConfigName_ReturnType, TestSize.Level1)
{
    auto result = processor_->GetConfigMetaByConfigName("test");
    EXPECT_FALSE(result.has_value());
}

HWTEST_F(ConfigProcessorTest, TestGetAppSpaceVisibleKeysMap_ReturnType, TestSize.Level1)
{
    auto keyMap = processor_->GetAppSpaceVisibleKeysMap();
    EXPECT_TRUE(keyMap.empty());
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_MultipleCalls, TestSize.Level1)
{
    CompConfigServiceStatus ret1 = processor_->ProcessConfig();
    CompConfigServiceStatus ret2 = processor_->ProcessConfig();
    EXPECT_EQ(ret1, ret2);
}

HWTEST_F(ConfigProcessorTest, TestBuildGeneralConfigFromPath_ConfigFileExists, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {
            "namespace": "testNS"
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestBuildGeneralConfigFromPath_ConfigFileNotExist, TestSize.Level1)
{
    std::string metaContent = R"({
        "missingConfig": {}
    })";
    CreateTestFile("config_meta.json", metaContent);

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestBuildGeneralConfigFromPath_FoldDirNotUsedForMeta, TestSize.Level1)
{
    fs::create_directories(testDir_ + "LARGE_FOLD");

    std::string metaContent = R"({
        "testConfig": {}
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("LARGE_FOLD/config_meta.json", R"({"otherConfig": {}})");
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto metas = processor_->GetConfigMetas();
    EXPECT_EQ(metas.size(), 1);
    EXPECT_EQ(metas[0].configName, "testConfig");
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_WithFoldStatusFile, TestSize.Level1)
{
    std::string foldStatusContent = R"({
        "0": "NO_FOLD",
        "1": "LARGE_FOLD"
    })";
    CreateTestFile("fold_status.json", foldStatusContent);

    std::string metaContent = R"({
        "testConfig": {
            "excludeProductSeries": []
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestBuildGeneralConfigFromPath_FoldPathHasConfig, TestSize.Level1)
{
    fs::create_directories(testDir_ + "LARGE_FOLD");

    std::string foldStatusContent = R"({"1": "LARGE_FOLD"})";
    CreateTestFile("fold_status.json", foldStatusContent);

    std::string metaContent = R"({
        "testConfig": {}
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("LARGE_FOLD/testConfig.json", R"({"bundle": {"foldKey": "foldValue"}})");
    CreateTestFile("testConfig.json", R"({"bundle": {"defaultKey": "defaultValue"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestLoadConfigMeta_ValidMeta, TestSize.Level1)
{
    std::string metaContent = R"({
        "config1": {"namespace": "ns1"},
        "config2": {"namespace": "ns2"}
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("config1.json", R"({"bundle": {"key": "value"}})");
    CreateTestFile("config2.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto metas = processor_->GetConfigMetas();
    EXPECT_EQ(metas.size(), 2);
}

HWTEST_F(ConfigProcessorTest, TestLoadConfigMeta_FoldStatusDefault, TestSize.Level1)
{
    std::string foldStatusContent = R"({"0": "NO_FOLD"})";
    CreateTestFile("fold_status.json", foldStatusContent);

    std::string metaContent = R"({"testConfig": {}})";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestLoadConfigMeta_FoldStatusLargeFold, TestSize.Level1)
{
    fs::create_directories(testDir_ + "LARGE_FOLD");

    std::string foldStatusContent = R"({"1": "LARGE_FOLD"})";
    CreateTestFile("fold_status.json", foldStatusContent);

    std::string metaContent = R"({"testConfig": {}})";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("LARGE_FOLD/testConfig.json", R"({"bundle": {"fold": "data"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestLoadConfigMeta_NoFoldStatusFile, TestSize.Level1)
{
    std::string metaContent = R"({"testConfig": {}})";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestParseConfigMeta_EmptyConfigName, TestSize.Level1)
{
    std::string metaContent = R"({
        "validConfig": {},
        "": {}
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("validConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto metas = processor_->GetConfigMetas();
    EXPECT_EQ(metas.size(), 1);
    EXPECT_EQ(metas[0].configName, "validConfig");
}

HWTEST_F(ConfigProcessorTest, TestParseConfigMeta_NonStringConfigName, TestSize.Level1)
{
    std::string metaContent = R"({
        "validConfig": {},
        "123": {}
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("validConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto metas = processor_->GetConfigMetas();
    EXPECT_EQ(metas.size(), 2);
}

HWTEST_F(ConfigProcessorTest, TestParseGeneralConfig_InvalidEntry_EmptyBundleName, TestSize.Level1)
{
    std::string configContent = R"({
        "validBundle": {"key": "value"},
        "": {"key": "value"}
    })";
    CreateTestFile("testConfig.json", configContent);

    std::string metaContent = R"({"testConfig": {}})";
    CreateTestFile("config_meta.json", metaContent);

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestParseGeneralConfig_InvalidEntry_NonObject, TestSize.Level1)
{
    std::string configContent = R"({
        "validBundle": {"key": "value"},
        "stringEntry": "not an object",
        "arrayEntry": [1, 2, 3]
    })";
    CreateTestFile("testConfig.json", configContent);

    std::string metaContent = R"({"testConfig": {}})";
    CreateTestFile("config_meta.json", metaContent);

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestConvertMetaToJsonString_EmptyNamespace, TestSize.Level1)
{
    std::string metaContent = R"({"testConfig": {}})";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto metas = processor_->GetConfigMetas();
    EXPECT_EQ(metas.size(), 1);
    EXPECT_TRUE(metas[0].namespace_.empty());
}

HWTEST_F(ConfigProcessorTest, TestConvertMetaToJsonString_WithExcludeSeries, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {
            "excludeProductSeries": ["brand1", "brand2"]
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto metas = processor_->GetConfigMetas();
    EXPECT_EQ(metas.size(), 1);
    EXPECT_EQ(metas[0].excludeProductSeries.size(), 2);
}

HWTEST_F(ConfigProcessorTest, TestConvertMetaToJsonString_WithVisibleKeys, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {
            "appSpaceVisibleKeys": ["key1", "key2", "key3"]
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto metas = processor_->GetConfigMetas();
    EXPECT_EQ(metas.size(), 1);
    EXPECT_EQ(metas[0].appSpaceVisibleKeys.size(), 3);
}

HWTEST_F(ConfigProcessorTest, TestConvertGeneralConfigToJsonString_WithNamespace, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {
            "namespace": "myNS"
        }
    })";
    CreateTestFile("config_meta.json", metaContent);

    std::string configContent = R"({
        "bundle1": {"key1": "value1"},
        "bundle2": {"key2": "value2"}
    })";
    CreateTestFile("testConfig.json", configContent);

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestConvertGeneralConfigToJsonString_EmptyNamespace, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {}
    })";
    CreateTestFile("config_meta.json", metaContent);

    std::string configContent = R"({
        "bundle1": {"key1": "value1"}
    })";
    CreateTestFile("testConfig.json", configContent);

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestBuildGeneralRawConfig_ValidInput, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {
            "namespace": "testNS"
        }
    })";
    CreateTestFile("config_meta.json", metaContent);

    std::string configContent = R"({
        "testBundle": {"key": "value"}
    })";
    CreateTestFile("testConfig.json", configContent);

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto metas = processor_->GetConfigMetas();
    EXPECT_EQ(metas.size(), 1);
}

HWTEST_F(ConfigProcessorTest, TestBuildGeneralRawConfig_NullConfigJson, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {}
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", "{}");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestBuildGeneralRawConfig_EmptyBundleName, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {}
    })";
    CreateTestFile("config_meta.json", metaContent);

    std::string configContent = R"({
        "": {"key": "value"},
        "validBundle": {"key": "value"}
    })";
    CreateTestFile("testConfig.json", configContent);

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_EmptyExcludeList, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {
            "excludeProductSeries": []
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_ConfigNameInExcludeList, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {
            "excludeProductSeries": ["testConfig"]
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_NoConfigsAfterExclude, TestSize.Level1)
{
    std::string metaContent = R"({
        "excludedConfig1": {
            "excludeProductSeries": ["NO_FOLD"]
        },
        "excludedConfig2": {
            "excludeProductSeries": ["LARGE_FOLD"]
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("excludedConfig1.json", R"({"bundle": {"key": "value"}})");
    CreateTestFile("excludedConfig2.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_AllRawConfigsInserted, TestSize.Level1)
{
    std::string metaContent = R"({
        "config1": {},
        "config2": {}
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("config1.json", R"({"bundle1": {"key": "value"}})");
    CreateTestFile("config2.json", R"({"bundle2": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

// Cover branch: MDC_LOGE_REPORT("Failed to begin transaction") in ProcessConfig with invalid storage.
HWTEST_F(ConfigProcessorTest, TestProcessConfig_BatchInsertRawConfigClearFails, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {
            "namespace": "testNamespace"
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"testBundle": {"key": "value"}})");

    std::string invalidDbPath = "/proc/invalid_path/test.db";
    auto invalidStorage = std::make_shared<CompConfigStorage>(invalidDbPath.c_str());
    ConfigProcessor processor(testDir_, invalidStorage);

    CompConfigServiceStatus ret = processor.ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

// Cover branch: MDC_LOGE_REPORT("Failed to batch insert all raw system configs") with invalid storage.
HWTEST_F(ConfigProcessorTest, TestProcessConfig_BatchInsertRawConfigInsertFails, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {
            "namespace": "testNamespace"
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"testBundle": {"key": "value"}})");

    std::string invalidDbPath = "/proc/invalid_path/test.db";
    auto invalidStorage = std::make_shared<CompConfigStorage>(invalidDbPath.c_str());
    ConfigProcessor processor(testDir_, invalidStorage);

    CompConfigServiceStatus ret = processor.ProcessConfig();
    EXPECT_NE(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestReadJsonFile_ValidFile, TestSize.Level1)
{
    std::string metaContent = R"({"testConfig": {}})";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestReadJsonFile_EmptyFile, TestSize.Level1)
{
    CreateTestFile("config_meta.json", "");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::FILE_READ_ERROR);
}

HWTEST_F(ConfigProcessorTest, TestReadJsonFile_InvalidJsonContent, TestSize.Level1)
{
    CreateTestFile("config_meta.json", "not valid json {{{");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::JSON_PARSE_ERROR);
}

HWTEST_F(ConfigProcessorTest, TestParseCJsonArray_ValidArray, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {
            "excludeProductSeries": ["item1", "item2", "item3"]
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto metas = processor_->GetConfigMetas();
    EXPECT_EQ(metas[0].excludeProductSeries.size(), 3);
}

HWTEST_F(ConfigProcessorTest, TestParseCJsonArray_NonArrayNode, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {
            "excludeProductSeries": "not an array"
        }
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto metas = processor_->GetConfigMetas();
    EXPECT_TRUE(metas[0].excludeProductSeries.empty());
}

HWTEST_F(ConfigProcessorTest, TestParseCJsonArray_NullNode, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {}
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    auto metas = processor_->GetConfigMetas();
    EXPECT_TRUE(metas[0].excludeProductSeries.empty());
}

// Cover branch: if (cJSON_IsString(item) && item->valuestring != nullptr) skipped for non-string items
HWTEST_F(ConfigProcessorTest, TestParseCJsonArray_SkipNonStringItems, TestSize.Level1)
{
    cJSON *arrayNode = cJSON_CreateArray();
    cJSON_AddItemToArray(arrayNode, cJSON_CreateString("item1"));
    cJSON_AddItemToArray(arrayNode, cJSON_CreateNumber(123));
    cJSON_AddItemToArray(arrayNode, cJSON_CreateObject());
    cJSON_AddItemToArray(arrayNode, cJSON_CreateBool(true));

    auto result = processor_->ParseCJsonArray(arrayNode);
    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result[0], "item1");

    cJSON_Delete(arrayNode);
}

// Cover branch: if (cJSON_IsString(item) && item->valuestring != nullptr) skipped when valuestring is null
HWTEST_F(ConfigProcessorTest, TestParseCJsonArray_StringItemNullValueString, TestSize.Level1)
{
    cJSON *arrayNode = cJSON_CreateArray();
    cJSON *nullValueStr = cJSON_CreateString("item1");
    nullValueStr->valuestring = nullptr;
    cJSON_AddItemToArray(arrayNode, nullValueStr);
    cJSON_AddItemToArray(arrayNode, cJSON_CreateString("item2"));

    auto result = processor_->ParseCJsonArray(arrayNode);
    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result[0], "item2");

    cJSON_Delete(arrayNode);
}

HWTEST_F(ConfigProcessorTest, TestGetConfigMetaByConfigName_MultipleConfigs, TestSize.Level1)
{
    std::string metaContent = R"({
        "config1": {"namespace": "ns1"},
        "config2": {"namespace": "ns2"},
        "config3": {"namespace": "ns3"}
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("config1.json", R"({"bundle": {"key": "value"}})");
    CreateTestFile("config2.json", R"({"bundle": {"key": "value"}})");
    CreateTestFile("config3.json", R"({"bundle": {"key": "value"}})");

    processor_->ProcessConfig();

    auto result1 = processor_->GetConfigMetaByConfigName("config1");
    EXPECT_TRUE(result1.has_value());
    EXPECT_EQ(result1->namespace_, "ns1");

    auto result2 = processor_->GetConfigMetaByConfigName("config2");
    EXPECT_TRUE(result2.has_value());
    EXPECT_EQ(result2->namespace_, "ns2");

    auto result3 = processor_->GetConfigMetaByConfigName("config3");
    EXPECT_TRUE(result3.has_value());
    EXPECT_EQ(result3->namespace_, "ns3");
}

HWTEST_F(ConfigProcessorTest, TestGetAppSpaceVisibleKeysMap_PartialConfigs, TestSize.Level1)
{
    std::string metaContent = R"({
        "configWithKeys": {
            "appSpaceVisibleKeys": ["key1", "key2"]
        },
        "configWithoutKeys": {}
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("configWithKeys.json", R"({"bundle": {"key": "value"}})");
    CreateTestFile("configWithoutKeys.json", R"({"bundle": {"key": "value"}})");

    processor_->ProcessConfig();

    auto keyMap = processor_->GetAppSpaceVisibleKeysMap();
    EXPECT_EQ(keyMap.size(), 1);
    EXPECT_TRUE(keyMap.find("configWithoutKeys") == keyMap.end());
}

HWTEST_F(ConfigProcessorTest, TestLoadConfigMetas_CachesResult, TestSize.Level1)
{
    std::string metaContent = R"({"config1": {}})";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("config1.json", R"({"bundle": {"key": "value"}})");

    auto metas1 = processor_->LoadConfigMetas();
    EXPECT_EQ(metas1.size(), 1);

    auto metas2 = processor_->LoadConfigMetas();
    EXPECT_EQ(metas2.size(), 1);
    EXPECT_EQ(metas1[0].configName, metas2[0].configName);
}

HWTEST_F(ConfigProcessorTest, TestLoadConfigMetas_AfterProcess, TestSize.Level1)
{
    std::string metaContent = R"({"config1": {}})";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("config1.json", R"({"bundle": {"key": "value"}})");

    processor_->ProcessConfig();

    auto metas = processor_->LoadConfigMetas();
    EXPECT_EQ(metas.size(), 1);
}

HWTEST_F(ConfigProcessorTest, TestBuildGeneralConfigFromPath_FoldPathPriority, TestSize.Level1)
{
    fs::create_directories(testDir_ + "LARGE_FOLD");

    std::string foldStatusContent = R"({"1": "LARGE_FOLD"})";
    CreateTestFile("fold_status.json", foldStatusContent);

    std::string metaContent = R"({"testConfig": {}})";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("LARGE_FOLD/testConfig.json", R"({"foldBundle": {"foldKey": "foldValue"}})");
    CreateTestFile("testConfig.json", R"({"defaultBundle": {"defaultKey": "defaultValue"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestBuildGeneralConfigFromPath_DefaultPathFallback, TestSize.Level1)
{
    fs::create_directories(testDir_ + "LARGE_FOLD");

    std::string foldStatusContent = R"({"1": "LARGE_FOLD"})";
    CreateTestFile("fold_status.json", foldStatusContent);

    std::string metaContent = R"({"testConfig": {}})";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"defaultBundle": {"defaultKey": "defaultValue"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestBuildGeneralConfigFromPath_NoContent, TestSize.Level1)
{
    std::string metaContent = R"({"testConfig": {}})";
    CreateTestFile("config_meta.json", metaContent);

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, LoadConfigMeta_FoldStatusUnknown, TestSize.Level1)
{
    CreateTestFile("config_meta.json", R"({"testConfig": {"namespace": "test"}})");
    OHOS::CompConfigCommon::g_mockFoldScreenStatus = "unknown";

    auto [ret, content] = processor_->LoadConfigMeta();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    OHOS::CompConfigCommon::g_mockFoldScreenStatus = "NO_FOLD";
}

HWTEST_F(ConfigProcessorTest, LoadConfigMeta_FoldStatusNotNoFold, TestSize.Level1)
{
    CreateTestFile("config_meta.json", R"({"testConfig": {"namespace": "test"}})");
    OHOS::CompConfigCommon::g_mockFoldScreenStatus = "folded";

    auto [ret, content] = processor_->LoadConfigMeta();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
    EXPECT_EQ(processor_->foldStatus_, "folded");

    OHOS::CompConfigCommon::g_mockFoldScreenStatus = "NO_FOLD";
}

HWTEST_F(ConfigProcessorTest, ProcessConfig_EmptyConfigName, TestSize.Level1)
{
    std::string metaContent = R"({"": {"namespace": "testNamespace"}})";
    CreateTestFile("config_meta.json", metaContent);

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::JSON_PARSE_ERROR);
}

HWTEST_F(ConfigProcessorTest, LoadConfigMetas_ReturnError, TestSize.Level1)
{
    OHOS::CompConfigCommon::g_mockFoldScreenStatus = "nonexistent_status";

    auto metas = processor_->LoadConfigMetas();
    EXPECT_TRUE(metas.empty());

    OHOS::CompConfigCommon::g_mockFoldScreenStatus = "NO_FOLD";
}

// Cover branch: if (std::filesystem::exists(defaultPath)) true, i.e. the fold path has no config but
// the default path does, so the default file is read as the config source.
HWTEST_F(ConfigProcessorTest, BuildGeneralConfigFromPath_UseDefaultPath, TestSize.Level1)
{
    OHOS::CompConfigCommon::g_mockFoldScreenStatus = "folded";

    std::string metaContent = R"({"testConfig": {}})";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    OHOS::CompConfigCommon::g_mockFoldScreenStatus = "NO_FOLD";
}

// Cover branch: if (std::filesystem::exists(defaultPath)) false, i.e. neither the fold path nor the
// default path holds the config file, so content stays empty and the config is skipped.
HWTEST_F(ConfigProcessorTest, BuildGeneralConfigFromPath_NoPathExists, TestSize.Level1)
{
    OHOS::CompConfigCommon::g_mockFoldScreenStatus = "folded";

    std::string metaContent = R"({"testConfig": {}})";
    CreateTestFile("config_meta.json", metaContent);

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    EXPECT_TRUE(processor_->GetConfigSourceFiles().empty());

    OHOS::CompConfigCommon::g_mockFoldScreenStatus = "NO_FOLD";
}

HWTEST_F(ConfigProcessorTest, ConvertMetaToJsonString_EmptyNamespace, TestSize.Level1)
{
    ConfigMeta meta;
    meta.configName = "testConfig";
    meta.namespace_ = "";
    meta.excludeProductSeries = {"series1"};
    meta.appSpaceVisibleKeys = {"key1"};

    std::string jsonStr = processor_->ConvertMetaToJsonString(meta);
    EXPECT_FALSE(jsonStr.empty());
}

HWTEST_F(ConfigProcessorTest, ConvertMetaToJsonString_WithNamespace, TestSize.Level1)
{
    ConfigMeta meta;
    meta.configName = "testConfig";
    meta.namespace_ = "testNs";
    meta.excludeProductSeries = {};
    meta.appSpaceVisibleKeys = {};

    std::string jsonStr = processor_->ConvertMetaToJsonString(meta);
    EXPECT_FALSE(jsonStr.empty());
}

HWTEST_F(ConfigProcessorTest, BuildRawConfig_EmptyNamespace, TestSize.Level1)
{
    ConfigMeta meta;
    meta.configName = "testConfig";
    meta.namespace_ = "";

    auto rawConfig = processor_->BuildRawConfig(meta);
    EXPECT_EQ(rawConfig.bundleName, "testConfig");
    EXPECT_FALSE(rawConfig.value.empty());
}

HWTEST_F(ConfigProcessorTest, BuildRawConfig_WithNamespace, TestSize.Level1)
{
    ConfigMeta meta;
    meta.configName = "testConfig";
    meta.namespace_ = "testNs";

    auto rawConfig = processor_->BuildRawConfig(meta);
    EXPECT_EQ(rawConfig.bundleName, "testNs:testConfig");
    EXPECT_FALSE(rawConfig.value.empty());
}

HWTEST_F(ConfigProcessorTest, ConvertGeneralConfigToJsonString_NullConfigJson, TestSize.Level1)
{
    GeneralConfig config;
    config.bundleName = "testBundle";
    config.configJson = nullptr;

    std::string result = processor_->ConvertGeneralConfigToJsonString(config, "ns:");
    EXPECT_TRUE(result.empty());
}

HWTEST_F(ConfigProcessorTest, ConvertGeneralConfigToJsonString_EmptyConfig, TestSize.Level1)
{
    GeneralConfig config;
    config.bundleName = "testBundle";
    config.configJson = cJSON_CreateObject();

    std::string result = processor_->ConvertGeneralConfigToJsonString(config, "ns:");
    EXPECT_EQ(result, "{}");

    cJSON_Delete(config.configJson);
}

HWTEST_F(ConfigProcessorTest, BuildGeneralRawConfig_EmptyBundleName, TestSize.Level1)
{
    GeneralConfig config;
    config.bundleName = "";
    config.configJson = cJSON_CreateObject();
    cJSON_AddStringToObject(config.configJson, "key", "value");

    ConfigMeta meta;
    meta.namespace_ = "";

    auto rawConfig = processor_->BuildGeneralRawConfig(config, meta);
    EXPECT_TRUE(rawConfig.bundleName.empty());

    cJSON_Delete(config.configJson);
}

HWTEST_F(ConfigProcessorTest, BuildGeneralRawConfig_NullConfigJson, TestSize.Level1)
{
    GeneralConfig config;
    config.bundleName = "testBundle";
    config.configJson = nullptr;

    ConfigMeta meta;
    meta.namespace_ = "";

    auto rawConfig = processor_->BuildGeneralRawConfig(config, meta);
    EXPECT_TRUE(rawConfig.bundleName.empty());
}

// Cover branch: MDC_LOGE_REPORT("Failed to get file size: %{public}s", filePath.c_str())
HWTEST_F(ConfigProcessorTest, ReadJsonFile_FtellFail, TestSize.Level1)
{
    CreateTestFile("test.json", R"({"key": "value"})");

    OHOS::CompConfigCommon::g_mockUseFtellMock = true;
    OHOS::CompConfigCommon::g_mockFtellFail = true;

    std::string result = processor_->ReadJsonFile(testDir_ + "/test.json");
    EXPECT_TRUE(result.empty());

    OHOS::CompConfigCommon::g_mockUseFtellMock = false;
    OHOS::CompConfigCommon::g_mockFtellFail = false;
}

// Cover branch: MDC_LOGE_REPORT("Failed to seek to end of file: %{public}s", filePath.c_str())
HWTEST_F(ConfigProcessorTest, ReadJsonFile_FseekEndFail, TestSize.Level1)
{
    CreateTestFile("test.json", R"({"key": "value"})");

    OHOS::CompConfigCommon::g_mockUseFseekMock = true;
    OHOS::CompConfigCommon::g_mockFseekResult = -1;
    OHOS::CompConfigCommon::g_mockFseekFailAtCall = 1;

    std::string result = processor_->ReadJsonFile(testDir_ + "/test.json");
    EXPECT_TRUE(result.empty());

    OHOS::CompConfigCommon::g_mockUseFseekMock = false;
    OHOS::CompConfigCommon::g_mockFseekResult = 0;
    OHOS::CompConfigCommon::g_mockFseekFailAtCall = -1;
}

// Cover branch: MDC_LOGE_REPORT("Failed to seek to beginning of file: %{public}s", filePath.c_str())
HWTEST_F(ConfigProcessorTest, ReadJsonFile_FseekBeginFail, TestSize.Level1)
{
    CreateTestFile("test.json", R"({"key": "value"})");

    // Fail only the second fseek (SEEK_SET); the first fseek (SEEK_END) and ftell stay real.
    OHOS::CompConfigCommon::g_mockUseFseekMock = true;
    OHOS::CompConfigCommon::g_mockFseekResult = -1;
    OHOS::CompConfigCommon::g_mockFseekFailAtCall = 2;

    std::string result = processor_->ReadJsonFile(testDir_ + "/test.json");
    EXPECT_TRUE(result.empty());

    OHOS::CompConfigCommon::g_mockUseFseekMock = false;
    OHOS::CompConfigCommon::g_mockFseekResult = 0;
    OHOS::CompConfigCommon::g_mockFseekFailAtCall = -1;
}

// Cover branch: MDC_LOGW("Read incomplete: %{public}s", filePath.c_str())
HWTEST_F(ConfigProcessorTest, ReadJsonFile_ReadIncomplete, TestSize.Level1)
{
    CreateTestFile("test.json", R"({"key": "value"})");

    // Let ftell report a size larger than the real file so fread reads fewer bytes.
    OHOS::CompConfigCommon::g_mockUseFtellMock = true;
    OHOS::CompConfigCommon::g_mockFtellFail = false;
    OHOS::CompConfigCommon::g_mockFtellResult = 1024;

    std::string result = processor_->ReadJsonFile(testDir_ + "/test.json");
    EXPECT_EQ(result, R"({"key": "value"})");

    OHOS::CompConfigCommon::g_mockUseFtellMock = false;
    OHOS::CompConfigCommon::g_mockFtellResult = 0;
}

// Cover branch: MDC_LOGW("Failed to close file: %{public}s", filePath.c_str())
HWTEST_F(ConfigProcessorTest, ReadJsonFile_FcloseFail, TestSize.Level1)
{
    CreateTestFile("test.json", R"({"key": "value"})");

    OHOS::CompConfigCommon::g_mockUseFcloseMock = true;
    OHOS::CompConfigCommon::g_mockFcloseResult = -1;

    std::string result = processor_->ReadJsonFile(testDir_ + "/test.json");
    EXPECT_EQ(result, R"({"key": "value"})");

    OHOS::CompConfigCommon::g_mockUseFcloseMock = false;
    OHOS::CompConfigCommon::g_mockFcloseResult = 0;
}

// Cover branch: MDC_LOGE_REPORT("Failed to generate JSON string") when cJSON_PrintUnformatted fails
HWTEST_F(ConfigProcessorTest, ConvertMetaToJsonString_PrintFail, TestSize.Level1)
{
    OHOS::CompConfigCommon::g_mockUseCJSONPrintUnformattedMock = true;
    OHOS::CompConfigCommon::g_mockCJSONPrintUnformattedFail = true;

    ConfigMeta meta;
    meta.configName = "testConfig";
    meta.namespace_ = "testNs";

    std::string jsonStr = processor_->ConvertMetaToJsonString(meta);
    EXPECT_TRUE(jsonStr.empty());

    OHOS::CompConfigCommon::g_mockCJSONPrintUnformattedFail = false;
    OHOS::CompConfigCommon::g_mockUseCJSONPrintUnformattedMock = false;
}

// Cover branch: if (root == nullptr) when cJSON_CreateObject fails
HWTEST_F(ConfigProcessorTest, ConvertMetaToJsonString_CreateObjectFail, TestSize.Level1)
{
    OHOS::CompConfigCommon::g_mockUseCJSONCreateObjectMock = true;
    OHOS::CompConfigCommon::g_mockCJSONCreateObjectFail = true;

    ConfigMeta meta;
    meta.configName = "testConfig";
    meta.namespace_ = "testNs";

    std::string jsonStr = processor_->ConvertMetaToJsonString(meta);
    EXPECT_TRUE(jsonStr.empty());

    OHOS::CompConfigCommon::g_mockCJSONCreateObjectFail = false;
    OHOS::CompConfigCommon::g_mockUseCJSONCreateObjectMock = false;
}

// Cover branch: MDC_LOGE_REPORT("Failed to generate general config JSON string") when
// cJSON_PrintUnformatted fails
HWTEST_F(ConfigProcessorTest, ConvertGeneralConfigToJsonString_PrintFail, TestSize.Level1)
{
    OHOS::CompConfigCommon::g_mockUseCJSONPrintUnformattedMock = true;
    OHOS::CompConfigCommon::g_mockCJSONPrintUnformattedFail = true;

    GeneralConfig config;
    config.bundleName = "testBundle";
    config.configJson = cJSON_CreateObject();
    cJSON_AddStringToObject(config.configJson, "key", "value");

    std::string result = processor_->ConvertGeneralConfigToJsonString(config, "ns:");
    EXPECT_TRUE(result.empty());

    cJSON_Delete(config.configJson);
    OHOS::CompConfigCommon::g_mockCJSONPrintUnformattedFail = false;
    OHOS::CompConfigCommon::g_mockUseCJSONPrintUnformattedMock = false;
}

// Cover branch: if (root == nullptr) when cJSON_CreateObject fails
HWTEST_F(ConfigProcessorTest, ConvertGeneralConfigToJsonString_CreateObjectFail, TestSize.Level1)
{
    OHOS::CompConfigCommon::g_mockUseCJSONCreateObjectMock = true;
    OHOS::CompConfigCommon::g_mockCJSONCreateObjectFail = true;

    GeneralConfig config;
    config.bundleName = "testBundle";
    config.configJson = cJSON_CreateObject();
    cJSON_AddStringToObject(config.configJson, "key", "value");

    std::string result = processor_->ConvertGeneralConfigToJsonString(config, "ns:");
    EXPECT_TRUE(result.empty());

    cJSON_Delete(config.configJson);
    OHOS::CompConfigCommon::g_mockCJSONCreateObjectFail = false;
    OHOS::CompConfigCommon::g_mockUseCJSONCreateObjectMock = false;
}

#undef DeviceHelper
#undef VersionUtils
#undef cJSON_PrintUnformatted

HWTEST_F(ConfigProcessorTest, TestGetFoldStatus_Initial, TestSize.Level1)
{
    EXPECT_TRUE(processor_->GetFoldStatus().empty());
}

HWTEST_F(ConfigProcessorTest, TestGetConfigSourceFiles_AfterProcess, TestSize.Level1)
{
    std::string metaContent = R"({"testConfig": {}})";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    processor_->ProcessConfig();

    auto sourceFiles = processor_->GetConfigSourceFiles();
    EXPECT_EQ(sourceFiles.size(), 1);
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_InvalidStorage, TestSize.Level1)
{
    std::string invalidDbPath = "/proc/invalid_path/test.db";
    auto invalidStorage = std::make_shared<CompConfigStorage>(invalidDbPath.c_str());
    delete processor_;
    processor_ = new ConfigProcessor(testDir_, invalidStorage);

    std::string metaContent = R"({"testConfig": {}})";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    auto ret = processor_->ProcessConfig();
    EXPECT_NE(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_EmptyConfigName, TestSize.Level1)
{
    std::string metaContent = R"({"": {}})";
    CreateTestFile("config_meta.json", metaContent);

    auto ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::JSON_PARSE_ERROR);
}

HWTEST_F(ConfigProcessorTest, TestProcessConfig_MultipleConfigs, TestSize.Level1)
{
    std::string metaContent = R"({"config1": {}, "config2": {}})";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("config1.json", R"({"bundle1": {"key": "value1"}})");
    CreateTestFile("config2.json", R"({"bundle2": {"key": "value2"}})");

    auto ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

}
