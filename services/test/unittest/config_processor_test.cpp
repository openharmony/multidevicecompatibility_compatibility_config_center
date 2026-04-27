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
#include <fstream>
#include <filesystem>
#include "config_processor.h"
#include "compconfigstorage.h"
#include "service_error_info.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigDataStorage;
using OHOS::CompConfigService::ConfigProcessor;
using CompConfigServiceStatus = OHOS::CompConfigService::CompConfigServiceStatus;

namespace fs = std::filesystem;

class ConfigProcessorTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static std::shared_ptr<sqlite3> db_;
    static std::string testDir_;
    static ConfigProcessor *processor_;

    static void CreateTestFile(const std::string &filename, const std::string &content);
    static void CleanTestDir();
};

std::shared_ptr<sqlite3> ConfigProcessorTest::db_ = nullptr;
std::string ConfigProcessorTest::testDir_ = "/data/local/tmp/config_processor_test/";
ConfigProcessor *ConfigProcessorTest::processor_ = nullptr;

void ConfigProcessorTest::SetUpTestCase()
{
    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    db_ = std::shared_ptr<sqlite3>(rawDb, sqlite3_close);

    CompConfigDataStorage::createRawSystemConfigTable(db_);

    CleanTestDir();
    fs::create_directories(testDir_);
}

void ConfigProcessorTest::TearDownTestCase()
{
    processor_ = nullptr;
    db_ = nullptr;
    CleanTestDir();
}

void ConfigProcessorTest::SetUp()
{
    processor_ = new ConfigProcessor(db_, testDir_);
}

void ConfigProcessorTest::TearDown()
{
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

HWTEST_F(ConfigProcessorTest, TestProcessConfig_NullDb, TestSize.Level1)
{
    ConfigProcessor nullProcessor(nullptr, testDir_);
    CreateTestFile("config_meta.json", R"({"config": {}})");
    CreateTestFile("config.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = nullProcessor.ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::INVALID_PARAM);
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
    std::shared_ptr<sqlite3> nullDb = nullptr;
    ConfigProcessor nullProcessor(nullDb, "/data/local/temp/data_test/");

    auto metas = nullProcessor.GetConfigMetas();
    EXPECT_TRUE(metas.empty());
}

HWTEST_F(ConfigProcessorTest, TestConfigProcessor_WithValidDb, TestSize.Level1)
{
    EXPECT_NE(db_, nullptr);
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

HWTEST_F(ConfigProcessorTest, TestInitConfigTables_Success, TestSize.Level1)
{
    std::string metaContent = R"({
        "testConfig": {}
    })";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret = processor_->ProcessConfig();
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(ConfigProcessorTest, TestInitConfigTables_DbOperations, TestSize.Level1)
{
    std::string metaContent = R"({"testConfig": {}})";
    CreateTestFile("config_meta.json", metaContent);
    CreateTestFile("testConfig.json", R"({"bundle": {"key": "value"}})");

    CompConfigServiceStatus ret1 = processor_->ProcessConfig();
    EXPECT_EQ(ret1, CompConfigServiceStatus::OK);

    CompConfigServiceStatus ret2 = processor_->ProcessConfig();
    EXPECT_EQ(ret2, CompConfigServiceStatus::OK);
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
}