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
#include "compconfigstorage.h"
#include "service_error_info.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigDataStorage;
using CompConfigServiceStatus = OHOS::CompConfigService::CompConfigServiceStatus;

class CompConfigDataStorageTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static std::shared_ptr<sqlite3> db_;
};

std::shared_ptr<sqlite3> CompConfigDataStorageTest::db_ = nullptr;

void CompConfigDataStorageTest::SetUpTestCase()
{
    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    db_ = std::shared_ptr<sqlite3>(rawDb, sqlite3_close);

    CompConfigDataStorage::createProcessedConfigTable(db_);
    CompConfigDataStorage::createRawSystemConfigTable(db_);
    CompConfigDataStorage::createAppVersionTable(db_);
}

void CompConfigDataStorageTest::TearDownTestCase()
{
    db_ = nullptr;
}

void CompConfigDataStorageTest::SetUp() {}

void CompConfigDataStorageTest::TearDown() {}

namespace {
HWTEST_F(CompConfigDataStorageTest, TestCreateProcessedConfigTable_Success, TestSize.Level1)
{
    sqlite3 *rawDb = nullptr;
    sqlite3_open(":memory:", &rawDb);
    auto testDb = std::shared_ptr<sqlite3>(rawDb, sqlite3_close);

    CompConfigServiceStatus ret = CompConfigDataStorage::createProcessedConfigTable(testDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestCreateRawSystemConfigTable_Success, TestSize.Level1)
{
    sqlite3 *rawDb = nullptr;
    sqlite3_open(":memory:", &rawDb);
    auto testDb = std::shared_ptr<sqlite3>(rawDb, sqlite3_close);

    CompConfigServiceStatus ret = CompConfigDataStorage::createRawSystemConfigTable(testDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestCreateAppVersionTable_Success, TestSize.Level1)
{
    sqlite3 *rawDb = nullptr;
    sqlite3_open(":memory:", &rawDb);
    auto testDb = std::shared_ptr<sqlite3>(rawDb, sqlite3_close);

    CompConfigServiceStatus ret = CompConfigDataStorage::createAppVersionTable(testDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestInsertProcessedConfig_Success, TestSize.Level1)
{
    ProcessedConfigData data;
    data.bundle_name = "testBundle";
    data.is_app_space_visible = true;
    data.key_name = "testKey";
    data.value = "testValue";

    CompConfigServiceStatus ret = CompConfigDataStorage::insertProcessedConfig(db_, data);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestInsertProcessedConfig_Duplicate, TestSize.Level1)
{
    ProcessedConfigData data;
    data.bundle_name = "duplicateBundle";
    data.is_app_space_visible = false;
    data.key_name = "duplicateKey";
    data.value = "value1";

    CompConfigServiceStatus ret1 = CompConfigDataStorage::insertProcessedConfig(db_, data);
    EXPECT_EQ(ret1, CompConfigServiceStatus::OK);

    data.value = "value2";
    CompConfigServiceStatus ret2 = CompConfigDataStorage::insertProcessedConfig(db_, data);
    EXPECT_EQ(ret2, CompConfigServiceStatus::OK);

    std::vector<ProcessedConfigData> configs;
    CompConfigDataStorage::getProcessedConfigByBundle(db_, "duplicateBundle", configs);
    EXPECT_EQ(configs.size(), 1);
    EXPECT_EQ(configs[0].value, "value2");
}

HWTEST_F(CompConfigDataStorageTest, TestInsertProcessedConfig_NullDb, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;

    ProcessedConfigData data;
    data.bundle_name = "testBundle";
    data.is_app_space_visible = true;
    data.key_name = "testKey";
    data.value = "testValue";

    CompConfigServiceStatus ret = CompConfigDataStorage::insertProcessedConfig(nullDb, data);
    EXPECT_NE(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchInsertProcessedConfig_Empty, TestSize.Level1)
{
    std::vector<ProcessedConfigData> emptyConfigs;
    CompConfigDataStorage::beginTransaction(db_);
    CompConfigServiceStatus ret = CompConfigDataStorage::batchInsertProcessedConfig(db_, emptyConfigs);
    CompConfigDataStorage::commitTransaction(db_);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchInsertProcessedConfig_Single, TestSize.Level1)
{
    std::vector<ProcessedConfigData> configs;
    ProcessedConfigData data;
    data.bundle_name = "batchSingle";
    data.is_app_space_visible = true;
    data.key_name = "key1";
    data.value = "value1";
    configs.push_back(data);

    CompConfigDataStorage::beginTransaction(db_);
    CompConfigServiceStatus ret = CompConfigDataStorage::batchInsertProcessedConfig(db_, configs);
    CompConfigDataStorage::commitTransaction(db_);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    std::vector<ProcessedConfigData> result;
    CompConfigDataStorage::getProcessedConfigByBundle(db_, "batchSingle", result);
    EXPECT_EQ(result.size(), 1);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchInsertProcessedConfig_Multiple, TestSize.Level1)
{
    std::vector<ProcessedConfigData> configs;
    for (int i = 0; i < 5; i++) {
        ProcessedConfigData data;
        data.bundle_name = "batchMultiple";
        data.is_app_space_visible = (i % 2 == 0);
        data.key_name = "key" + std::to_string(i);
        data.value = "value" + std::to_string(i);
        configs.push_back(data);
    }

    CompConfigDataStorage::beginTransaction(db_);
    CompConfigServiceStatus ret = CompConfigDataStorage::batchInsertProcessedConfig(db_, configs);
    CompConfigDataStorage::commitTransaction(db_);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    std::vector<ProcessedConfigData> result;
    CompConfigDataStorage::getProcessedConfigByBundle(db_, "batchMultiple", result);
    EXPECT_EQ(result.size(), 5);
}

HWTEST_F(CompConfigDataStorageTest, TestGetProcessedConfigByBundle_Found, TestSize.Level1)
{
    ProcessedConfigData data;
    data.bundle_name = "foundBundle";
    data.is_app_space_visible = true;
    data.key_name = "foundKey";
    data.value = "foundValue";
    CompConfigDataStorage::insertProcessedConfig(db_, data);

    std::vector<ProcessedConfigData> configs;
    CompConfigServiceStatus ret = CompConfigDataStorage::getProcessedConfigByBundle(db_, "foundBundle", configs);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
    EXPECT_EQ(configs.size(), 1);
    EXPECT_EQ(configs[0].bundle_name, "foundBundle");
}

HWTEST_F(CompConfigDataStorageTest, TestGetProcessedConfigByBundle_NotFound, TestSize.Level1)
{
    std::vector<ProcessedConfigData> configs;
    CompConfigServiceStatus ret = CompConfigDataStorage::getProcessedConfigByBundle(db_, "nonexistentBundle", configs);
    EXPECT_EQ(ret, CompConfigServiceStatus::NOT_FOUND);
    EXPECT_TRUE(configs.empty());
}

HWTEST_F(CompConfigDataStorageTest, TestGetProcessedConfigByKey_Found, TestSize.Level1)
{
    ProcessedConfigData data;
    data.bundle_name = "keyTestBundle";
    data.is_app_space_visible = true;
    data.key_name = "uniqueKey";
    data.value = "uniqueValue";
    CompConfigDataStorage::insertProcessedConfig(db_, data);

    std::vector<ProcessedConfigData> configs;
    CompConfigServiceStatus ret = CompConfigDataStorage::getProcessedConfigByKey(db_, "uniqueKey", configs);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
    EXPECT_EQ(configs.size(), 1);
    EXPECT_EQ(configs[0].key_name, "uniqueKey");
}

HWTEST_F(CompConfigDataStorageTest, TestGetProcessedConfigByKey_NotFound, TestSize.Level1)
{
    std::vector<ProcessedConfigData> configs;
    CompConfigServiceStatus ret = CompConfigDataStorage::getProcessedConfigByKey(db_, "nonexistentKey", configs);
    EXPECT_EQ(ret, CompConfigServiceStatus::NOT_FOUND);
    EXPECT_TRUE(configs.empty());
}

HWTEST_F(CompConfigDataStorageTest, TestGetProcessedConfigByKey_MultipleBundles, TestSize.Level1)
{
    ProcessedConfigData data1;
    data1.bundle_name = "bundle1";
    data1.is_app_space_visible = true;
    data1.key_name = "sharedKey";
    data1.value = "value1";

    ProcessedConfigData data2;
    data2.bundle_name = "bundle2";
    data2.is_app_space_visible = false;
    data2.key_name = "sharedKey";
    data2.value = "value2";

    CompConfigDataStorage::insertProcessedConfig(db_, data1);
    CompConfigDataStorage::insertProcessedConfig(db_, data2);

    std::vector<ProcessedConfigData> configs;
    CompConfigServiceStatus ret = CompConfigDataStorage::getProcessedConfigByKey(db_, "sharedKey", configs);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
    EXPECT_EQ(configs.size(), 2);
}

HWTEST_F(CompConfigDataStorageTest, TestInsertRawSystemConfig_Success, TestSize.Level1)
{
    RawSystemConfigData config;
    config.bundle_name = "rawTestBundle";
    config.value = "{\"key\":\"value\"}";

    CompConfigServiceStatus ret = CompConfigDataStorage::insertRawSystemConfig(db_, config);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestMergeRawSystemConfig_Insert, TestSize.Level1)
{
    RawSystemConfigData config;
    config.bundle_name = "mergeInsertBundle";
    config.value = "{\"key1\":\"value1\"}";

    CompConfigServiceStatus ret = CompConfigDataStorage::mergeRawSystemConfig(db_, config);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    std::vector<RawSystemConfigData> configs;
    CompConfigDataStorage::getRawSystemConfigByBundle(db_, "mergeInsertBundle", configs);
    EXPECT_EQ(configs.size(), 1);
}

HWTEST_F(CompConfigDataStorageTest, TestMergeRawSystemConfig_Update, TestSize.Level1)
{
    RawSystemConfigData config1;
    config1.bundle_name = "mergeUpdateBundle";
    config1.value = "{\"key1\":\"value1\"}";
    CompConfigDataStorage::mergeRawSystemConfig(db_, config1);

    RawSystemConfigData config2;
    config2.bundle_name = "mergeUpdateBundle";
    config2.value = "{\"key2\":\"value2\"}";
    CompConfigServiceStatus ret = CompConfigDataStorage::mergeRawSystemConfig(db_, config2);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    std::vector<RawSystemConfigData> configs;
    CompConfigDataStorage::getRawSystemConfigByBundle(db_, "mergeUpdateBundle", configs);
    EXPECT_EQ(configs.size(), 1);
}

HWTEST_F(CompConfigDataStorageTest, TestMergeRawSystemConfig_MergeJson, TestSize.Level1)
{
    RawSystemConfigData config1;
    config1.bundle_name = "jsonMergeBundle";
    config1.value = "{\"a\":1,\"b\":2}";
    CompConfigDataStorage::mergeRawSystemConfig(db_, config1);

    RawSystemConfigData config2;
    config2.bundle_name = "jsonMergeBundle";
    config2.value = "{\"b\":3,\"c\":4}";
    CompConfigServiceStatus ret = CompConfigDataStorage::mergeRawSystemConfig(db_, config2);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    std::vector<RawSystemConfigData> configs;
    CompConfigDataStorage::getRawSystemConfigByBundle(db_, "jsonMergeBundle", configs);
    EXPECT_EQ(configs.size(), 1);
}

HWTEST_F(CompConfigDataStorageTest, TestGetRawSystemConfigByBundle_Found, TestSize.Level1)
{
    RawSystemConfigData config;
    config.bundle_name = "rawFoundBundle";
    config.value = "{\"found\":true}";
    CompConfigDataStorage::insertRawSystemConfig(db_, config);

    std::vector<RawSystemConfigData> configs;
    CompConfigServiceStatus ret = CompConfigDataStorage::getRawSystemConfigByBundle(db_, "rawFoundBundle", configs);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
    EXPECT_EQ(configs.size(), 1);
    EXPECT_EQ(configs[0].bundle_name, "rawFoundBundle");
}

HWTEST_F(CompConfigDataStorageTest, TestGetRawSystemConfigByBundle_NotFound, TestSize.Level1)
{
    std::vector<RawSystemConfigData> configs;
    CompConfigServiceStatus ret =
        CompConfigDataStorage::getRawSystemConfigByBundle(db_, "rawNonexistentBundle", configs);
    EXPECT_EQ(ret, CompConfigServiceStatus::NOT_FOUND);
    EXPECT_TRUE(configs.empty());
}

HWTEST_F(CompConfigDataStorageTest, TestGetRawSystemConfigByBundle_NullDb, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::vector<RawSystemConfigData> configs;

    CompConfigServiceStatus ret = CompConfigDataStorage::getRawSystemConfigByBundle(nullDb, "anyBundle", configs);
    EXPECT_NE(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchGetRawSystemConfigByBundles_Empty, TestSize.Level1)
{
    std::vector<std::string> bundleNames;
    std::map<std::string, std::vector<RawSystemConfigData>> configsMap;

    CompConfigServiceStatus ret = CompConfigDataStorage::batchGetRawSystemConfigByBundles(db_, bundleNames, configsMap);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
    EXPECT_TRUE(configsMap.empty());
}

HWTEST_F(CompConfigDataStorageTest, TestBatchGetRawSystemConfigByBundles_Success, TestSize.Level1)
{
    RawSystemConfigData config1;
    config1.bundle_name = "batchRawBundle1";
    config1.value = "{\"key1\":\"value1\"}";
    CompConfigDataStorage::insertRawSystemConfig(db_, config1);

    RawSystemConfigData config2;
    config2.bundle_name = "batchRawBundle2";
    config2.value = "{\"key2\":\"value2\"}";
    CompConfigDataStorage::insertRawSystemConfig(db_, config2);

    std::vector<std::string> bundleNames = {"batchRawBundle1", "batchRawBundle2", "batchRawNonexistent"};
    std::map<std::string, std::vector<RawSystemConfigData>> configsMap;

    CompConfigServiceStatus ret = CompConfigDataStorage::batchGetRawSystemConfigByBundles(db_, bundleNames, configsMap);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
    EXPECT_EQ(configsMap.size(), 2);
    EXPECT_EQ(configsMap["batchRawBundle1"].size(), 1);
    EXPECT_EQ(configsMap["batchRawBundle2"].size(), 1);
}

HWTEST_F(CompConfigDataStorageTest, TestInsertAppVersion_Success, TestSize.Level1)
{
    AppVersionData version;
    version.bundle_name = "versionTestBundle";
    version.version_code = 1;
    version.has_profile_override = false;

    CompConfigServiceStatus ret = CompConfigDataStorage::insertAppVersion(db_, version);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestInsertAppVersion_Duplicate, TestSize.Level1)
{
    AppVersionData version1;
    version1.bundle_name = "duplicateVersionBundle";
    version1.version_code = 1;
    version1.has_profile_override = false;
    CompConfigDataStorage::insertAppVersion(db_, version1);

    AppVersionData version2;
    version2.bundle_name = "duplicateVersionBundle";
    version2.version_code = 2;
    version2.has_profile_override = true;
    CompConfigServiceStatus ret = CompConfigDataStorage::insertAppVersion(db_, version2);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    AppVersionData result;
    CompConfigDataStorage::getAppVersionByBundle(db_, "duplicateVersionBundle", result);
    EXPECT_EQ(result.version_code, 2);
    EXPECT_EQ(result.has_profile_override, true);
}

HWTEST_F(CompConfigDataStorageTest, TestInsertAppVersion_NullDb, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;

    AppVersionData version;
    version.bundle_name = "nullDbBundle";
    version.version_code = 1;
    version.has_profile_override = false;

    CompConfigServiceStatus ret = CompConfigDataStorage::insertAppVersion(nullDb, version);
    EXPECT_NE(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchInsertOrUpdateAppVersion_Empty, TestSize.Level1)
{
    std::vector<AppVersionData> emptyVersions;

    CompConfigServiceStatus ret = CompConfigDataStorage::batchInsertOrUpdateAppVersion(db_, emptyVersions);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchInsertOrUpdateAppVersion_Single, TestSize.Level1)
{
    std::vector<AppVersionData> versions;
    AppVersionData version;
    version.bundle_name = "batchSingleVersion";
    version.version_code = 1;
    version.has_profile_override = true;
    versions.push_back(version);

    CompConfigServiceStatus ret = CompConfigDataStorage::batchInsertOrUpdateAppVersion(db_, versions);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    AppVersionData result;
    CompConfigServiceStatus getRet = CompConfigDataStorage::getAppVersionByBundle(db_, "batchSingleVersion", result);
    EXPECT_EQ(getRet, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchInsertOrUpdateAppVersion_Multiple, TestSize.Level1)
{
    std::vector<AppVersionData> versions;
    for (int i = 0; i < 5; i++) {
        AppVersionData version;
        version.bundle_name = "batchMultiVersion" + std::to_string(i);
        version.version_code = i;
        version.has_profile_override = (i % 2 == 0);
        versions.push_back(version);
    }

    CompConfigServiceStatus ret = CompConfigDataStorage::batchInsertOrUpdateAppVersion(db_, versions);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    std::vector<AppVersionData> result;
    CompConfigDataStorage::getAllAppVersion(db_, result);
    EXPECT_GE(result.size(), 5);
}

HWTEST_F(CompConfigDataStorageTest, TestUpdateAppVersion_Success, TestSize.Level1)
{
    AppVersionData version;
    version.bundle_name = "updateTestBundle";
    version.version_code = 1;
    version.has_profile_override = false;
    CompConfigDataStorage::insertAppVersion(db_, version);

    version.version_code = 2;
    version.has_profile_override = true;
    CompConfigServiceStatus ret = CompConfigDataStorage::updateAppVersion(db_, version);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    AppVersionData result;
    CompConfigDataStorage::getAppVersionByBundle(db_, "updateTestBundle", result);
    EXPECT_EQ(result.version_code, 2);
}

HWTEST_F(CompConfigDataStorageTest, TestGetAppVersionByBundle_Found, TestSize.Level1)
{
    AppVersionData version;
    version.bundle_name = "foundVersionBundle";
    version.version_code = 3;
    version.has_profile_override = true;
    CompConfigDataStorage::insertAppVersion(db_, version);

    AppVersionData result;
    CompConfigServiceStatus ret = CompConfigDataStorage::getAppVersionByBundle(db_, "foundVersionBundle", result);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
    EXPECT_EQ(result.bundle_name, "foundVersionBundle");
    EXPECT_EQ(result.version_code, 3);
    EXPECT_EQ(result.has_profile_override, true);
}

HWTEST_F(CompConfigDataStorageTest, TestGetAppVersionByBundle_NotFound, TestSize.Level1)
{
    AppVersionData result;
    CompConfigServiceStatus ret = CompConfigDataStorage::getAppVersionByBundle(db_, "nonexistentVersionBundle", result);
    EXPECT_EQ(ret, CompConfigServiceStatus::NOT_FOUND);
}

HWTEST_F(CompConfigDataStorageTest, TestGetAllAppVersion_HasRecords, TestSize.Level1)
{
    AppVersionData version1;
    version1.bundle_name = "allVersion1";
    version1.version_code = 1;
    version1.has_profile_override = false;

    AppVersionData version2;
    version2.bundle_name = "allVersion2";
    version2.version_code = 2;
    version2.has_profile_override = true;

    CompConfigDataStorage::insertAppVersion(db_, version1);
    CompConfigDataStorage::insertAppVersion(db_, version2);

    std::vector<AppVersionData> versions;
    CompConfigServiceStatus ret = CompConfigDataStorage::getAllAppVersion(db_, versions);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
    EXPECT_GE(versions.size(), 2);
}

HWTEST_F(CompConfigDataStorageTest, TestGetAllAppVersion_EmptyTable, TestSize.Level1)
{
    sqlite3 *rawDb = nullptr;
    sqlite3_open(":memory:", &rawDb);
    auto testDb = std::shared_ptr<sqlite3>(rawDb, sqlite3_close);
    CompConfigDataStorage::createAppVersionTable(testDb);

    std::vector<AppVersionData> versions;
    CompConfigServiceStatus ret = CompConfigDataStorage::getAllAppVersion(testDb, versions);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
    EXPECT_TRUE(versions.empty());
}

HWTEST_F(CompConfigDataStorageTest, TestDeleteAppVersionByBundle_Success, TestSize.Level1)
{
    AppVersionData version;
    version.bundle_name = "deleteTestBundle";
    version.version_code = 1;
    version.has_profile_override = false;
    CompConfigDataStorage::insertAppVersion(db_, version);

    CompConfigServiceStatus ret = CompConfigDataStorage::deleteAppVersionByBundle(db_, "deleteTestBundle");
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    AppVersionData result;
    CompConfigServiceStatus getRet = CompConfigDataStorage::getAppVersionByBundle(db_, "deleteTestBundle", result);
    EXPECT_EQ(getRet, CompConfigServiceStatus::NOT_FOUND);
}

HWTEST_F(CompConfigDataStorageTest, TestDeleteAppVersionByBundle_NotFound, TestSize.Level1)
{
    CompConfigServiceStatus ret = CompConfigDataStorage::deleteAppVersionByBundle(db_, "nonexistentDeleteBundle");
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestDeleteAppVersionByBundle_NullDb, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;

    CompConfigServiceStatus ret = CompConfigDataStorage::deleteAppVersionByBundle(nullDb, "anyBundle");
    EXPECT_NE(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchDeleteAppVersionByBundles_Empty, TestSize.Level1)
{
    std::vector<std::string> emptyBundles;

    CompConfigServiceStatus ret = CompConfigDataStorage::batchDeleteAppVersionByBundles(db_, emptyBundles);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchDeleteAppVersionByBundles_Single, TestSize.Level1)
{
    AppVersionData version;
    version.bundle_name = "batchDeleteSingle";
    version.version_code = 1;
    CompConfigDataStorage::insertAppVersion(db_, version);

    std::vector<std::string> bundles;
    bundles.push_back("batchDeleteSingle");

    CompConfigServiceStatus ret = CompConfigDataStorage::batchDeleteAppVersionByBundles(db_, bundles);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    AppVersionData result;
    CompConfigServiceStatus getRet = CompConfigDataStorage::getAppVersionByBundle(db_, "batchDeleteSingle", result);
    EXPECT_EQ(getRet, CompConfigServiceStatus::NOT_FOUND);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchDeleteAppVersionByBundles_Multiple, TestSize.Level1)
{
    std::vector<std::string> bundleNames;
    for (int i = 0; i < 3; i++) {
        AppVersionData version;
        version.bundle_name = "batchDeleteMulti" + std::to_string(i);
        version.version_code = 1;
        CompConfigDataStorage::insertAppVersion(db_, version);
        bundleNames.push_back("batchDeleteMulti" + std::to_string(i));
    }

    CompConfigServiceStatus ret = CompConfigDataStorage::batchDeleteAppVersionByBundles(db_, bundleNames);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchDeleteAppVersionByBundles_PartialExist, TestSize.Level1)
{
    AppVersionData version;
    version.bundle_name = "partialDelete1";
    version.version_code = 1;
    CompConfigDataStorage::insertAppVersion(db_, version);

    std::vector<std::string> bundles;
    bundles.push_back("partialDelete1");
    bundles.push_back("partialDeleteNonexistent");

    CompConfigServiceStatus ret = CompConfigDataStorage::batchDeleteAppVersionByBundles(db_, bundles);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestConstruction, TestSize.Level1)
{
    CompConfigDataStorage storage;
    EXPECT_NE(&storage, nullptr);
}

HWTEST_F(CompConfigDataStorageTest, TestConstruction_Destructor, TestSize.Level1)
{
    CompConfigDataStorage *storage = new CompConfigDataStorage();
    delete storage;
}

HWTEST_F(CompConfigDataStorageTest, TestDropProcessedConfigTable_NullDb, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    CompConfigServiceStatus ret = CompConfigDataStorage::dropProcessedConfigTable(nullDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::INVALID_PARAM);
}

HWTEST_F(CompConfigDataStorageTest, TestDropProcessedConfigTable_Success, TestSize.Level1)
{
    sqlite3 *rawDb = nullptr;
    sqlite3_open(":memory:", &rawDb);
    auto testDb = std::shared_ptr<sqlite3>(rawDb, sqlite3_close);
    CompConfigDataStorage::createProcessedConfigTable(testDb);

    CompConfigServiceStatus ret = CompConfigDataStorage::dropProcessedConfigTable(testDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestDropProcessedConfigTable_NotExist, TestSize.Level1)
{
    sqlite3 *rawDb = nullptr;
    sqlite3_open(":memory:", &rawDb);
    auto testDb = std::shared_ptr<sqlite3>(rawDb, sqlite3_close);

    CompConfigServiceStatus ret = CompConfigDataStorage::dropProcessedConfigTable(testDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestDropRawSystemConfigTable_NullDb, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    CompConfigServiceStatus ret = CompConfigDataStorage::dropRawSystemConfigTable(nullDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::INVALID_PARAM);
}

HWTEST_F(CompConfigDataStorageTest, TestDropRawSystemConfigTable_Success, TestSize.Level1)
{
    sqlite3 *rawDb = nullptr;
    sqlite3_open(":memory:", &rawDb);
    auto testDb = std::shared_ptr<sqlite3>(rawDb, sqlite3_close);
    CompConfigDataStorage::createRawSystemConfigTable(testDb);

    CompConfigServiceStatus ret = CompConfigDataStorage::dropRawSystemConfigTable(testDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestDropRawSystemConfigTable_NotExist, TestSize.Level1)
{
    sqlite3 *rawDb = nullptr;
    sqlite3_open(":memory:", &rawDb);
    auto testDb = std::shared_ptr<sqlite3>(rawDb, sqlite3_close);

    CompConfigServiceStatus ret = CompConfigDataStorage::dropRawSystemConfigTable(testDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestDropAppVersionTable_NullDb, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    CompConfigServiceStatus ret = CompConfigDataStorage::dropAppVersionTable(nullDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::INVALID_PARAM);
}

HWTEST_F(CompConfigDataStorageTest, TestDropAppVersionTable_Success, TestSize.Level1)
{
    sqlite3 *rawDb = nullptr;
    sqlite3_open(":memory:", &rawDb);
    auto testDb = std::shared_ptr<sqlite3>(rawDb, sqlite3_close);
    CompConfigDataStorage::createAppVersionTable(testDb);

    CompConfigServiceStatus ret = CompConfigDataStorage::dropAppVersionTable(testDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestDropAppVersionTable_NotExist, TestSize.Level1)
{
    sqlite3 *rawDb = nullptr;
    sqlite3_open(":memory:", &rawDb);
    auto testDb = std::shared_ptr<sqlite3>(rawDb, sqlite3_close);

    CompConfigServiceStatus ret = CompConfigDataStorage::dropAppVersionTable(testDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestClearAllTables_NullDb, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    CompConfigServiceStatus ret = CompConfigDataStorage::clearAllTables(nullDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::INVALID_PARAM);
}

HWTEST_F(CompConfigDataStorageTest, TestClearAllTables_TablesNotExist, TestSize.Level1)
{
    sqlite3 *rawDb = nullptr;
    sqlite3_open(":memory:", &rawDb);
    auto testDb = std::shared_ptr<sqlite3>(rawDb, sqlite3_close);

    CompConfigServiceStatus ret = CompConfigDataStorage::clearAllTables(testDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchDeleteProcessedConfigByBundles_Empty, TestSize.Level1)
{
    std::vector<std::string> emptyBundles;
    CompConfigServiceStatus ret = CompConfigDataStorage::batchDeleteProcessedConfigByBundles(db_, emptyBundles);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchDeleteProcessedConfigByBundles_Single, TestSize.Level1)
{
    ProcessedConfigData config;
    config.bundle_name = "deleteProcessedSingle";
    config.value = "{\"key\": \"value\"}";
    CompConfigDataStorage::insertProcessedConfig(db_, config);

    std::vector<std::string> bundles;
    bundles.push_back("deleteProcessedSingle");

    CompConfigServiceStatus ret = CompConfigDataStorage::batchDeleteProcessedConfigByBundles(db_, bundles);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);

    std::vector<ProcessedConfigData> result;
    CompConfigServiceStatus getRet =
        CompConfigDataStorage::getProcessedConfigByBundle(db_, "deleteProcessedSingle", result);
    EXPECT_EQ(getRet, CompConfigServiceStatus::NOT_FOUND);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchDeleteProcessedConfigByBundles_Multiple, TestSize.Level1)
{
    for (int i = 0; i < 3; i++) {
        ProcessedConfigData config;
        config.bundle_name = "deleteProcessedMulti" + std::to_string(i);
        config.value = "{\"key\": \"value\"}";
        CompConfigDataStorage::insertProcessedConfig(db_, config);
    }

    std::vector<std::string> bundles;
    bundles.push_back("deleteProcessedMulti0");
    bundles.push_back("deleteProcessedMulti1");
    bundles.push_back("deleteProcessedMulti2");

    CompConfigServiceStatus ret = CompConfigDataStorage::batchDeleteProcessedConfigByBundles(db_, bundles);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchDeleteProcessedConfigByBundles_PartialExist, TestSize.Level1)
{
    ProcessedConfigData config;
    config.bundle_name = "partialProcessedDelete1";
    config.value = "{\"key\": \"value\"}";
    CompConfigDataStorage::insertProcessedConfig(db_, config);

    std::vector<std::string> bundles;
    bundles.push_back("partialProcessedDelete1");
    bundles.push_back("partialProcessedDeleteNonexistent");

    CompConfigServiceStatus ret = CompConfigDataStorage::batchDeleteProcessedConfigByBundles(db_, bundles);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestBeginTransaction_Failure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    CompConfigServiceStatus ret = CompConfigDataStorage::beginTransaction(nullDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestCommitTransaction_Failure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    CompConfigServiceStatus ret = CompConfigDataStorage::commitTransaction(nullDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestRollbackTransaction_Failure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    CompConfigServiceStatus ret = CompConfigDataStorage::rollbackTransaction(nullDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestInsertProcessedConfig_PrepareFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    ProcessedConfigData data;
    data.bundle_name = "prepareFail";
    data.is_app_space_visible = true;
    data.key_name = "key";
    data.value = "value";
    CompConfigServiceStatus ret = CompConfigDataStorage::insertProcessedConfig(nullDb, data);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchInsertProcessedConfig_PrepareFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::vector<ProcessedConfigData> configs;
    ProcessedConfigData data;
    data.bundle_name = "batchFail";
    data.is_app_space_visible = true;
    data.key_name = "key";
    data.value = "value";
    configs.push_back(data);
    CompConfigServiceStatus ret = CompConfigDataStorage::batchInsertProcessedConfig(nullDb, configs);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestInsertAppVersion_PrepareFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    AppVersionData version;
    version.bundle_name = "versionFail";
    version.version_code = 1;
    version.has_profile_override = false;
    CompConfigServiceStatus ret = CompConfigDataStorage::insertAppVersion(nullDb, version);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestClearAppVersionTable_Failure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    CompConfigServiceStatus ret = CompConfigDataStorage::clearAppVersionTable(nullDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchInsertOrUpdateAppVersion_ClearFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::vector<AppVersionData> versions;
    AppVersionData version;
    version.bundle_name = "clearFail";
    version.version_code = 1;
    versions.push_back(version);
    CompConfigServiceStatus ret = CompConfigDataStorage::batchInsertOrUpdateAppVersion(nullDb, versions, true);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchInsertOrUpdateAppVersion_PrepareFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::vector<AppVersionData> versions;
    AppVersionData version;
    version.bundle_name = "prepareFail";
    version.version_code = 1;
    versions.push_back(version);
    CompConfigServiceStatus ret = CompConfigDataStorage::batchInsertOrUpdateAppVersion(nullDb, versions, false);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchDeleteAppVersionByBundles_PrepareFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::vector<std::string> bundles = {"bundle1"};
    CompConfigServiceStatus ret = CompConfigDataStorage::batchDeleteAppVersionByBundles(nullDb, bundles);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestGetProcessedConfigByKey_PrepareFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::vector<ProcessedConfigData> configs;
    CompConfigServiceStatus ret = CompConfigDataStorage::getProcessedConfigByKey(nullDb, "key", configs);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestGetRawSystemConfigByBundle_PrepareFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::vector<RawSystemConfigData> configs;
    CompConfigServiceStatus ret = CompConfigDataStorage::getRawSystemConfigByBundle(nullDb, "bundle", configs);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchGetRawSystemConfigByBundles_PrepareFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::vector<std::string> bundleNames = {"bundle1"};
    std::map<std::string, std::vector<RawSystemConfigData>> configsMap;
    CompConfigServiceStatus ret = CompConfigDataStorage::batchGetRawSystemConfigByBundles(
        nullDb, bundleNames, configsMap);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestMergeRawSystemConfig_PrepareFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    RawSystemConfigData config;
    config.bundle_name = "mergeFail";
    config.value = "{}";
    CompConfigServiceStatus ret = CompConfigDataStorage::mergeRawSystemConfig(nullDb, config);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchInsertRawSystemConfig_ClearFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::vector<RawSystemConfigData> configs;
    RawSystemConfigData config;
    config.bundle_name = "batchRawFail";
    config.value = "{}";
    configs.push_back(config);
    CompConfigServiceStatus ret = CompConfigDataStorage::batchInsertRawSystemConfig(nullDb, configs);
    EXPECT_EQ(ret, CompConfigServiceStatus::INVALID_PARAM);
}

HWTEST_F(CompConfigDataStorageTest, TestFetchExistingRawSystemConfigs_PrepareFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::vector<RawSystemConfigData> configs;
    std::map<std::string, std::string> existingMap;
    CompConfigDataStorage::fetchExistingRawSystemConfigs(nullDb, configs, existingMap);
    EXPECT_TRUE(existingMap.empty());
}

HWTEST_F(CompConfigDataStorageTest, TestBatchDeleteRawSystemConfigs_PrepareFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::vector<std::string> bundleNames = {"bundle1"};
    CompConfigServiceStatus ret = CompConfigDataStorage::batchDeleteRawSystemConfigs(nullDb, bundleNames);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestDeleteAppVersionByBundle_PrepareFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    CompConfigServiceStatus ret = CompConfigDataStorage::deleteAppVersionByBundle(nullDb, "bundle");
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestGetAppVersionByBundle_PrepareFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    AppVersionData version;
    CompConfigServiceStatus ret = CompConfigDataStorage::getAppVersionByBundle(nullDb, "bundle", version);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestGetAllAppVersion_PrepareFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::vector<AppVersionData> versions;
    CompConfigServiceStatus ret = CompConfigDataStorage::getAllAppVersion(nullDb, versions);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestExecuteSQL_Failure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::string errorMsg;
    CompConfigServiceStatus ret = CompConfigDataStorage::executeSQL(nullDb, "SELECT 1", errorMsg);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestClearRawSystemConfigTable_Failure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    CompConfigServiceStatus ret = CompConfigDataStorage::clearRawSystemConfigTable(nullDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::INVALID_PARAM);
}

HWTEST_F(CompConfigDataStorageTest, TestClearProcessedConfigTable_NullDb, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    CompConfigServiceStatus ret = CompConfigDataStorage::clearProcessedConfigTable(nullDb);
    EXPECT_EQ(ret, CompConfigServiceStatus::INVALID_PARAM);
}

HWTEST_F(CompConfigDataStorageTest, TestGetProcessedConfigByBundle_PrepareFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::vector<ProcessedConfigData> configs;
    CompConfigServiceStatus ret = CompConfigDataStorage::getProcessedConfigByBundle(nullDb, "bundle", configs);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchInsertNewRawSystemConfigs_Empty, TestSize.Level1)
{
    std::vector<RawSystemConfigData> emptyConfigs;
    CompConfigServiceStatus ret = CompConfigDataStorage::batchInsertNewRawSystemConfigs(db_, emptyConfigs);
    EXPECT_EQ(ret, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigDataStorageTest, TestBatchInsertNewRawSystemConfigs_PrepareFailure, TestSize.Level1)
{
    std::shared_ptr<sqlite3> nullDb = nullptr;
    std::vector<RawSystemConfigData> configs;
    RawSystemConfigData config;
    config.bundle_name = "newRawFail";
    config.value = "{}";
    configs.push_back(config);
    CompConfigServiceStatus ret = CompConfigDataStorage::batchInsertNewRawSystemConfigs(nullDb, configs);
    EXPECT_EQ(ret, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigDataStorageTest, TestMergeJsonObjects_InvalidJson1, TestSize.Level1)
{
    std::string result = CompConfigDataStorage::mergeJsonObjects("invalid", "{}");
    EXPECT_EQ(result, "invalid");
}

HWTEST_F(CompConfigDataStorageTest, TestMergeJsonObjects_InvalidJson2, TestSize.Level1)
{
    std::string result = CompConfigDataStorage::mergeJsonObjects("{}", "invalid");
    EXPECT_EQ(result, "{}");
}

HWTEST_F(CompConfigDataStorageTest, TestMergeJsonObjects_BothInvalid, TestSize.Level1)
{
    std::string result = CompConfigDataStorage::mergeJsonObjects("invalid1", "invalid2");
    EXPECT_EQ(result, "invalid1");
}

HWTEST_F(CompConfigDataStorageTest, TestMergeJsonObjects_NonObjectJson1, TestSize.Level1)
{
    std::string result = CompConfigDataStorage::mergeJsonObjects("[1,2,3]", "{}");
    EXPECT_EQ(result, "[1,2,3]");
}

HWTEST_F(CompConfigDataStorageTest, TestMergeJsonObjects_NonObjectJson2, TestSize.Level1)
{
    std::string result = CompConfigDataStorage::mergeJsonObjects("{}", "[1,2,3]");
    EXPECT_EQ(result, "{}");
}

HWTEST_F(CompConfigDataStorageTest, TestMergeJsonObjects_EmptyJson1, TestSize.Level1)
{
    std::string result = CompConfigDataStorage::mergeJsonObjects("", "{}");
    EXPECT_EQ(result, "{}");
}

HWTEST_F(CompConfigDataStorageTest, TestMergeJsonObjects_Success, TestSize.Level1)
{
    std::string result = CompConfigDataStorage::mergeJsonObjects("{\"a\":1}", "{\"b\":2}");
    EXPECT_TRUE(result.find("\"a\"") != std::string::npos);
    EXPECT_TRUE(result.find("\"b\"") != std::string::npos);
}

HWTEST_F(CompConfigDataStorageTest, TestMergeJsonObjects_KeyOverwrite, TestSize.Level1)
{
    std::string result = CompConfigDataStorage::mergeJsonObjects("{\"key\":\"old\"}", "{\"key\":\"new\"}");
    EXPECT_TRUE(result.find("\"new\"") != std::string::npos);
    EXPECT_EQ(result.find("\"old\""), std::string::npos);
}

HWTEST_F(CompConfigDataStorageTest, TestClassifyRawSystemConfigs_Existing, TestSize.Level1)
{
    std::vector<RawSystemConfigData> configs;
    RawSystemConfigData config;
    config.bundle_name = "existing";
    config.value = "{\"key\":\"value\"}";
    configs.push_back(config);

    std::map<std::string, std::string> existingMap;
    existingMap["existing"] = "{\"old\":\"value\"}";

    std::vector<std::string> toDeleteBundles;
    std::vector<RawSystemConfigData> toInsert;

    CompConfigDataStorage::classifyRawSystemConfigs(configs, existingMap, toDeleteBundles, toInsert);

    EXPECT_EQ(toDeleteBundles.size(), 1);
    EXPECT_EQ(toInsert.size(), 1);
}

HWTEST_F(CompConfigDataStorageTest, TestClassifyRawSystemConfigs_New, TestSize.Level1)
{
    std::vector<RawSystemConfigData> configs;
    RawSystemConfigData config;
    config.bundle_name = "newBundle";
    config.value = "{\"key\":\"value\"}";
    configs.push_back(config);

    std::map<std::string, std::string> existingMap;

    std::vector<std::string> toDeleteBundles;
    std::vector<RawSystemConfigData> toInsert;

    CompConfigDataStorage::classifyRawSystemConfigs(configs, existingMap, toDeleteBundles, toInsert);

    EXPECT_EQ(toDeleteBundles.size(), 0);
    EXPECT_EQ(toInsert.size(), 1);
}

HWTEST_F(CompConfigDataStorageTest, TestMergeBatchInternalConfigs_Merge, TestSize.Level1)
{
    std::vector<RawSystemConfigData> configs;
    RawSystemConfigData config1;
    config1.bundle_name=  "bundle";
    config1.value = "{\"a\":1}";
    configs.push_back(config1);

    RawSystemConfigData config2;
    config2.bundle_name = "bundle";
    config2.value = "{\"b\":2}";
    configs.push_back(config2);

    std::vector<RawSystemConfigData> result = CompConfigDataStorage::mergeBatchInternalConfigs(configs);
    EXPECT_EQ(result.size(), 1);
}

HWTEST_F(CompConfigDataStorageTest, TestMergeBatchInternalConfigs_NoMerge, TestSize.Level1)
{
    std::vector<RawSystemConfigData> configs;
    RawSystemConfigData config1;
    config1.bundle_name = "bundle1";
    config1.value = "{\"a\":1}";
    configs.push_back(config1);

    RawSystemConfigData config2;
    config2.bundle_name = "bundle2";
    config2.value = "{\"b\":2}";
    configs.push_back(config2);

    std::vector<RawSystemConfigData> result = CompConfigDataStorage::mergeBatchInternalConfigs(configs);
    EXPECT_EQ(result.size(), 2);
}
}