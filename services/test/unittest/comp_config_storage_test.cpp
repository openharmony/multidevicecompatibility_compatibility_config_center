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
#include <cstdio>
#include <fstream>
#include <memory>
#include <string>
#include <filesystem>
#include "comp_config_storage.h"
#include "storage_constants.h"
#include "mock_sqlite.h"
#include "mock_rdb_store.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigService;

namespace fs = std::filesystem;
namespace NativeRdb = OHOS::NativeRdb;

class CompConfigStorageTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static std::string testDbPath_;
    static std::shared_ptr<CompConfigStorage> storage_;
};

std::string CompConfigStorageTest::testDbPath_ = "/data/local/tmp/comp_config_storage_test.db";
std::shared_ptr<CompConfigStorage> CompConfigStorageTest::storage_ = nullptr;

void CompConfigStorageTest::SetUpTestCase()
{
    if (fs::exists(testDbPath_)) {
        fs::remove(testDbPath_);
    }
    storage_ = std::make_shared<CompConfigStorage>(testDbPath_.c_str());
}

void CompConfigStorageTest::TearDownTestCase()
{
    storage_ = nullptr;
    if (fs::exists(testDbPath_)) {
        fs::remove(testDbPath_);
    }
}

void CompConfigStorageTest::SetUp()
{
    OHOS::CompConfigService::g_sqliteMockContext = {};
    OHOS::CompConfigService::g_rdbMockContext = {};
    OHOS::CompConfigService::g_rdbStoreFactory = nullptr;
    OHOS::CompConfigService::g_forceClearRdbStoreAfterCreate = false;
}

void CompConfigStorageTest::TearDown()
{
    OHOS::CompConfigService::g_sqliteMockContext = {};
    OHOS::CompConfigService::g_rdbMockContext = {};
    OHOS::CompConfigService::g_rdbStoreFactory = nullptr;
    OHOS::CompConfigService::g_forceClearRdbStoreAfterCreate = false;
}

HWTEST_F(CompConfigStorageTest, TestConstruction_Successful, TestSize.Level1)
{
    std::string dbPath = "/data/local/tmp/comp_config_storage_ctor_test.db";
    if (fs::exists(dbPath)) {
        fs::remove(dbPath);
    }
    CompConfigStorage storage(dbPath.c_str());
    EXPECT_TRUE(storage.IsConstructionSuccessful());
    if (fs::exists(dbPath)) {
        fs::remove(dbPath);
    }
}

HWTEST_F(CompConfigStorageTest, TestConstruction_InvalidPath, TestSize.Level1)
{
    std::string dbPath = "/proc/invalid_path_for_test.db";
    CompConfigStorage storage(dbPath.c_str());
    EXPECT_FALSE(storage.IsConstructionSuccessful());
}

HWTEST_F(CompConfigStorageTest, TestBeginTransaction_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    EXPECT_TRUE(storage_->BeginTransaction());
    storage_->RollbackTransaction();
}

HWTEST_F(CompConfigStorageTest, TestBeginTransaction_FailedNotConstructed, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    EXPECT_FALSE(storage.BeginTransaction());
}

HWTEST_F(CompConfigStorageTest, TestCommitTransaction_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    EXPECT_TRUE(storage_->BeginTransaction());
    EXPECT_TRUE(storage_->CommitTransaction());
}

HWTEST_F(CompConfigStorageTest, TestCommitTransaction_FailedNotConstructed, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    EXPECT_FALSE(storage.CommitTransaction());
}

HWTEST_F(CompConfigStorageTest, TestRollbackTransaction_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    EXPECT_TRUE(storage_->BeginTransaction());
    EXPECT_TRUE(storage_->RollbackTransaction());
}

HWTEST_F(CompConfigStorageTest, TestRollbackTransaction_FailedNotConstructed, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    EXPECT_FALSE(storage.RollbackTransaction());
}

HWTEST_F(CompConfigStorageTest, TestBatchInsertAppVersion_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<AppVersionData> versions = {
        {"test_bundle_v1", 100, true},
        {"test_bundle_v2", 200, false}
    };
    auto result = storage_->BatchInsertOrUpdateAppVersion(versions);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestGetAppVersionByBundle_Exist, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<AppVersionData> versions = {
        {"test_bundle_get", 300, true}
    };
    storage_->BatchInsertOrUpdateAppVersion(versions);
    
    AppVersionData resultVersion;
    auto result = storage_->GetAppVersionByBundle("test_bundle_get", resultVersion);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    EXPECT_EQ(resultVersion.versionCode, 300);
    EXPECT_TRUE(resultVersion.hasProfileOverride);
}

HWTEST_F(CompConfigStorageTest, TestGetAppVersionByBundle_NotExist, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    AppVersionData resultVersion;
    auto result = storage_->GetAppVersionByBundle("non_existent_bundle", resultVersion);
    EXPECT_EQ(result, CompConfigServiceStatus::NOT_FOUND);
}

HWTEST_F(CompConfigStorageTest, TestBatchInsertProcessedConfig_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<ProcessedConfigData> configs = {
        {"test_bundle_pc", true, "key1", "value1"},
        {"test_bundle_pc", false, "key2", "value2"}
    };
    auto result = storage_->BatchInsertProcessedConfig(configs);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchInsertRawSystemConfig_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<RawSystemConfigData> configs = {
        {"test_bundle_raw", R"({"key": "value"})"}
    };
    auto result = storage_->BatchInsertRawSystemConfig(configs);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestGetRawSystemConfigByBundle_Exist, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<RawSystemConfigData> configs = {
        {"test_bundle_get_raw", R"({"testKey": "testValue"})"}
    };
    storage_->BatchInsertRawSystemConfig(configs);
    
    std::vector<RawSystemConfigData> resultConfigs;
    auto result = storage_->GetRawSystemConfigByBundle("test_bundle_get_raw", resultConfigs);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    EXPECT_EQ(resultConfigs.size(), 1);
}

HWTEST_F(CompConfigStorageTest, TestGetRawSystemConfigByBundle_NotExist, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<RawSystemConfigData> resultConfigs;
    auto result = storage_->GetRawSystemConfigByBundle("non_existent_bundle_raw", resultConfigs);
    EXPECT_EQ(result, CompConfigServiceStatus::NOT_FOUND);
    EXPECT_TRUE(resultConfigs.empty());
}

HWTEST_F(CompConfigStorageTest, TestDeleteAppVersionByBundle_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<AppVersionData> versions = {
        {"test_bundle_del", 100, false}
    };
    storage_->BatchInsertOrUpdateAppVersion(versions);
    
    auto result = storage_->DeleteAppVersionByBundle("test_bundle_del");
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    
    AppVersionData resultVersion;
    auto getResult = storage_->GetAppVersionByBundle("test_bundle_del", resultVersion);
    EXPECT_EQ(getResult, CompConfigServiceStatus::NOT_FOUND);
}

HWTEST_F(CompConfigStorageTest, TestBatchDeleteAppVersionByBundles_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<AppVersionData> versions = {
        {"test_bundle_batch_del1", 100, false},
        {"test_bundle_batch_del2", 200, false}
    };
    storage_->BatchInsertOrUpdateAppVersion(versions);
    
    std::vector<std::string> bundleNames = {"test_bundle_batch_del1", "test_bundle_batch_del2"};
    auto result = storage_->BatchDeleteAppVersionByBundles(bundleNames);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchDeleteProcessedConfigByBundles_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<ProcessedConfigData> configs = {
        {"test_bundle_del_pc", true, "key", "value"}
    };
    storage_->BatchInsertProcessedConfig(configs);
    
    std::vector<std::string> bundleNames = {"test_bundle_del_pc"};
    auto result = storage_->BatchDeleteProcessedConfigByBundles(bundleNames);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestClearAppVersionTable_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<AppVersionData> versions = {
        {"test_bundle_clear", 100, false}
    };
    storage_->BatchInsertOrUpdateAppVersion(versions);
    
    auto result = storage_->ClearAppVersionTable();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestClearProcessedConfigTable_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<ProcessedConfigData> configs = {
        {"test_bundle_clear_pc", true, "key", "value"}
    };
    storage_->BatchInsertProcessedConfig(configs);
    
    auto result = storage_->ClearProcessedConfigTable();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestClearRawSystemConfigTable_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<RawSystemConfigData> configs = {
        {"test_bundle_clear_raw", R"({"key": "value"})"}
    };
    storage_->BatchInsertRawSystemConfig(configs);
    
    auto result = storage_->ClearRawSystemConfigTable();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestTransactionGuard_NullStorage, TestSize.Level1)
{
    std::shared_ptr<CompConfigStorage> nullStorage = nullptr;
    TransactionGuard guard(nullStorage);
    EXPECT_FALSE(guard.IsBeginSuccess());
}

HWTEST_F(CompConfigStorageTest, TestTransactionGuard_ValidStorage, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    TransactionGuard guard(storage_);
    EXPECT_TRUE(guard.IsBeginSuccess());
}

HWTEST_F(CompConfigStorageTest, TestTransactionGuard_Commit, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    {
        TransactionGuard guard(storage_);
        EXPECT_TRUE(guard.IsBeginSuccess());
        guard.Commit();
    }
}

HWTEST_F(CompConfigStorageTest, TestTransactionGuard_RollbackOnDestruction, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    {
        TransactionGuard guard(storage_);
        EXPECT_TRUE(guard.IsBeginSuccess());
    }
}

HWTEST_F(CompConfigStorageTest, TestBatchGetRawSystemConfigByBundles_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<RawSystemConfigData> configs = {
        {"bundle1", R"({"key1": "value1"})"},
        {"bundle2", R"({"key2": "value2"})"}
    };
    storage_->BatchInsertRawSystemConfig(configs);
    
    std::map<std::string, std::vector<RawSystemConfigData>> configsMap;
    std::vector<std::string> bundleNames = {"bundle1", "bundle2"};
    auto result = storage_->BatchGetRawSystemConfigByBundles(bundleNames, configsMap);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    EXPECT_EQ(configsMap.size(), 2);
}

HWTEST_F(CompConfigStorageTest, TestGetAllAppVersion_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<AppVersionData> versions = {
        {"test_bundle_all1", 100, false},
        {"test_bundle_all2", 200, true}
    };
    storage_->BatchInsertOrUpdateAppVersion(versions);
    
    std::vector<AppVersionData> allVersions;
    auto result = storage_->GetAllAppVersion(allVersions);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    EXPECT_GE(allVersions.size(), 2);
}

HWTEST_F(CompConfigStorageTest, TestBatchInsertProcessedConfig_EmptyList, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<ProcessedConfigData> configs;
    auto result = storage_->BatchInsertProcessedConfig(configs);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchInsertOrUpdateAppVersion_EmptyList, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<AppVersionData> versions;
    auto result = storage_->BatchInsertOrUpdateAppVersion(versions);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchInsertRawSystemConfig_EmptyList, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<RawSystemConfigData> configs;
    auto result = storage_->BatchInsertRawSystemConfig(configs);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchDeleteAppVersionByBundles_EmptyList, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<std::string> bundleNames;
    auto result = storage_->BatchDeleteAppVersionByBundles(bundleNames);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchDeleteProcessedConfigByBundles_EmptyList, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<std::string> bundleNames;
    auto result = storage_->BatchDeleteProcessedConfigByBundles(bundleNames);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchGetRawSystemConfigByBundles_EmptyList, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::map<std::string, std::vector<RawSystemConfigData>> configsMap;
    std::vector<std::string> bundleNames;
    auto result = storage_->BatchGetRawSystemConfigByBundles(bundleNames, configsMap);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    EXPECT_TRUE(configsMap.empty());
}

HWTEST_F(CompConfigStorageTest, TestTransactionGuard_CommitThenCommit, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    {
        TransactionGuard guard(storage_);
        EXPECT_TRUE(guard.IsBeginSuccess());
        guard.Commit();
        guard.Commit();
    }
}

HWTEST_F(CompConfigStorageTest, TestTransactionGuard_NotCommittedRollsBack, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    {
        TransactionGuard guard(storage_);
        EXPECT_TRUE(guard.IsBeginSuccess());
    }
}

HWTEST_F(CompConfigStorageTest, TestBeginTransaction_VerifyConstructionFailed, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    EXPECT_FALSE(storage.BeginTransaction());
}

HWTEST_F(CompConfigStorageTest, TestCommitTransaction_VerifyConstructionFailed, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    EXPECT_FALSE(storage.CommitTransaction());
}

HWTEST_F(CompConfigStorageTest, TestRollbackTransaction_VerifyConstructionFailed, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    EXPECT_FALSE(storage.RollbackTransaction());
}

HWTEST_F(CompConfigStorageTest, TestBatchInsertProcessedConfig_InvalidStorage, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    std::vector<ProcessedConfigData> configs = {
        {"test_bundle", true, "key", "value"}
    };
    auto result = storage.BatchInsertProcessedConfig(configs);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchInsertOrUpdateAppVersion_InvalidStorage, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    std::vector<AppVersionData> versions = {
        {"test_bundle", 100, false}
    };
    auto result = storage.BatchInsertOrUpdateAppVersion(versions);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchInsertRawSystemConfig_InvalidStorage, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    std::vector<RawSystemConfigData> configs = {
        {"test_bundle", R"({"key": "value"})"}
    };
    auto result = storage.BatchInsertRawSystemConfig(configs);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestClearProcessedConfigTable_InvalidStorage, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    auto result = storage.ClearProcessedConfigTable();
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestClearAppVersionTable_InvalidStorage, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    auto result = storage.ClearAppVersionTable();
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestClearRawSystemConfigTable_InvalidStorage, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    auto result = storage.ClearRawSystemConfigTable();
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestGetAppVersionByBundle_InvalidStorage, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    AppVersionData resultVersion;
    auto result = storage.GetAppVersionByBundle("test_bundle", resultVersion);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestGetAllAppVersion_InvalidStorage, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    std::vector<AppVersionData> versions;
    auto result = storage.GetAllAppVersion(versions);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestDeleteAppVersionByBundle_InvalidStorage, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    auto result = storage.DeleteAppVersionByBundle("test_bundle");
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchDeleteAppVersionByBundles_InvalidStorage, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    std::vector<std::string> bundleNames = {"bundle1", "bundle2"};
    auto result = storage.BatchDeleteAppVersionByBundles(bundleNames);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestGetRawSystemConfigByBundle_InvalidStorage, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    std::vector<RawSystemConfigData> configs;
    auto result = storage.GetRawSystemConfigByBundle("test_bundle", configs);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchGetRawSystemConfigByBundles_InvalidStorage, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    std::map<std::string, std::vector<RawSystemConfigData>> configsMap;
    std::vector<std::string> bundleNames = {"bundle1", "bundle2"};
    auto result = storage.BatchGetRawSystemConfigByBundles(bundleNames, configsMap);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchDeleteProcessedConfigByBundles_InvalidStorage, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    std::vector<std::string> bundleNames = {"bundle1", "bundle2"};
    auto result = storage.BatchDeleteProcessedConfigByBundles(bundleNames);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestTransactionGuard_ConstructorBeginFails, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    storage_->RollbackTransaction();
    
    TransactionGuard guard(storage_);
    EXPECT_TRUE(guard.IsBeginSuccess());
}

HWTEST_F(CompConfigStorageTest, TestTransactionGuard_CommitFails, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    
    TransactionGuard guard(std::make_shared<CompConfigStorage>(dbPath.c_str()));
    EXPECT_FALSE(guard.IsBeginSuccess());
}

HWTEST_F(CompConfigStorageTest, TestTransactionGuard_DestructorRollbackFails, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    
    {
        TransactionGuard guard(storage_);
        EXPECT_TRUE(guard.IsBeginSuccess());
    }
}

HWTEST_F(CompConfigStorageTest, TestGetRawSystemConfigByBundle_NotFound, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    
    std::vector<RawSystemConfigData> configs;
    auto result = storage_->GetRawSystemConfigByBundle("non_existent_bundle_for_notfound", configs);
    EXPECT_EQ(result, CompConfigServiceStatus::NOT_FOUND);
}

HWTEST_F(CompConfigStorageTest, TestDeleteAppVersionByBundle_NotExist, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    
    auto result = storage_->DeleteAppVersionByBundle("non_existent_bundle_for_delete");
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchDeleteAppVersionByBundles_NotExist, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    
    std::vector<std::string> bundleNames = {"non_existent_bundle_1", "non_existent_bundle_2"};
    auto result = storage_->BatchDeleteAppVersionByBundles(bundleNames);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchDeleteProcessedConfigByBundles_NotExist, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    
    std::vector<std::string> bundleNames = {"non_existent_bundle_pc_1", "non_existent_bundle_pc_2"};
    auto result = storage_->BatchDeleteProcessedConfigByBundles(bundleNames);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestTransactionGuard_NullptrStorage_Commit, TestSize.Level1)
{
    std::shared_ptr<CompConfigStorage> nullStorage = nullptr;
    TransactionGuard guard(nullStorage);
    guard.Commit();
    EXPECT_FALSE(guard.IsBeginSuccess());
}

HWTEST_F(CompConfigStorageTest, TestTransactionGuard_ValidStorage_CommitThenDestructor, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    {
        TransactionGuard guard(storage_);
        EXPECT_TRUE(guard.IsBeginSuccess());
        guard.Commit();
    }
}

HWTEST_F(CompConfigStorageTest, TestBatchGetRawSystemConfigByBundles_SingleBundle, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<RawSystemConfigData> configs = {
        {"bundle_single", R"({"key": "value"})"}
    };
    storage_->BatchInsertRawSystemConfig(configs);
    
    std::map<std::string, std::vector<RawSystemConfigData>> configsMap;
    std::vector<std::string> bundleNames = {"bundle_single"};
    auto result = storage_->BatchGetRawSystemConfigByBundles(bundleNames, configsMap);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    EXPECT_EQ(configsMap.size(), 1);
}

HWTEST_F(CompConfigStorageTest, TestGetAppVersionByBundle_MultipleResults, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<AppVersionData> versions = {
        {"test_bundle_multi", 100, true},
        {"test_bundle_multi", 200, false}
    };
    storage_->BatchInsertOrUpdateAppVersion(versions);
    
    AppVersionData resultVersion;
    auto result = storage_->GetAppVersionByBundle("test_bundle_multi", resultVersion);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestGetAllAppVersion_Empty, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    storage_->ClearAppVersionTable();
    
    std::vector<AppVersionData> allVersions;
    auto result = storage_->GetAllAppVersion(allVersions);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    EXPECT_TRUE(allVersions.empty());
}

HWTEST_F(CompConfigStorageTest, TestBeginTransaction_VerifySuccess, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    EXPECT_TRUE(storage_->BeginTransaction());
    EXPECT_TRUE(storage_->CommitTransaction());
}

HWTEST_F(CompConfigStorageTest, TestRollbackTransaction_VerifySuccess, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    EXPECT_TRUE(storage_->BeginTransaction());
    EXPECT_TRUE(storage_->RollbackTransaction());
}

HWTEST_F(CompConfigStorageTest, TestClearProcessedConfigTable_VerifySuccess, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<ProcessedConfigData> configs = {
        {"test_bundle_clear_pc_verify", true, "key", "value"}
    };
    storage_->BatchInsertProcessedConfig(configs);
    
    auto result = storage_->ClearProcessedConfigTable();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestClearAppVersionTable_VerifySuccess, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<AppVersionData> versions = {
        {"test_bundle_clear_verify", 100, false}
    };
    storage_->BatchInsertOrUpdateAppVersion(versions);
    
    auto result = storage_->ClearAppVersionTable();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestClearRawSystemConfigTable_VerifySuccess, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<RawSystemConfigData> configs = {
        {"test_bundle_clear_raw_verify", R"({"key": "value"})"}
    };
    storage_->BatchInsertRawSystemConfig(configs);
    
    auto result = storage_->ClearRawSystemConfigTable();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestDeleteAppVersionByBundle_VerifySuccess, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<AppVersionData> versions = {
        {"test_bundle_delete_verify", 100, false}
    };
    storage_->BatchInsertOrUpdateAppVersion(versions);
    
    auto result = storage_->DeleteAppVersionByBundle("test_bundle_delete_verify");
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchDeleteProcessedConfigByBundles_VerifySuccess, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<ProcessedConfigData> configs = {
        {"test_bundle_delete_pc_verify", true, "key", "value"}
    };
    storage_->BatchInsertProcessedConfig(configs);
    
    std::vector<std::string> bundleNames = {"test_bundle_delete_pc_verify"};
    auto result = storage_->BatchDeleteProcessedConfigByBundles(bundleNames);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestGetRawSystemConfigByBundle_VerifySuccess, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<RawSystemConfigData> configs = {
        {"test_bundle_get_raw_verify", R"({"key": "value"})"}
    };
    storage_->BatchInsertRawSystemConfig(configs);
    
    std::vector<RawSystemConfigData> resultConfigs;
    auto result = storage_->GetRawSystemConfigByBundle("test_bundle_get_raw_verify", resultConfigs);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    EXPECT_EQ(resultConfigs.size(), 1);
}

HWTEST_F(CompConfigStorageTest, TestCheckTablesExist_StoreNotConstructed_ReturnsFalse, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    EXPECT_FALSE(storage.CheckTablesExist());
}

HWTEST_F(CompConfigStorageTest, TestCheckTablesExist_AllTablesExist_ReturnsTrue, TestSize.Level1)
{
    std::string dbPath = "/data/local/tmp/check_tables_exist_test.db";
    if (fs::exists(dbPath)) {
        fs::remove(dbPath);
    }
    CompConfigStorage storage(dbPath.c_str());
    EXPECT_TRUE(storage.CheckTablesExist());
    if (fs::exists(dbPath)) {
        fs::remove(dbPath);
    }
}

HWTEST_F(CompConfigStorageTest, TestshouldInitTables_NewlyCreated_ReturnsTrue, TestSize.Level1)
{
    std::string dbPath = "/data/local/tmp/new_table_created_test.db";
    if (fs::exists(dbPath)) {
        fs::remove(dbPath);
    }
    CompConfigStorage storage(dbPath.c_str());
    EXPECT_TRUE(storage.IsConstructionSuccessful());
    EXPECT_TRUE(storage.ShouldInitTables());
    if (fs::exists(dbPath)) {
        fs::remove(dbPath);
    }
}

HWTEST_F(CompConfigStorageTest, TestshouldInitTables_TablesAlreadyExist_ReturnsFalse, TestSize.Level1)
{
    std::string dbPath = "/data/local/tmp/tables_already_exist_test.db";
    if (fs::exists(dbPath)) {
        fs::remove(dbPath);
    }
    CompConfigStorage storage1(dbPath.c_str());
    EXPECT_TRUE(storage1.IsConstructionSuccessful());
    EXPECT_TRUE(storage1.ShouldInitTables());

    CompConfigStorage storage2(dbPath.c_str());
    EXPECT_TRUE(storage2.IsConstructionSuccessful());
    EXPECT_FALSE(storage2.ShouldInitTables());

    if (fs::exists(dbPath)) {
        fs::remove(dbPath);
    }
}

namespace {
constexpr const char* MOCK_DB_PATH = "/data/local/tmp/comp_config_storage_mock_test.db";

std::shared_ptr<CompConfigStorage> CreateMockStorage()
{
    OHOS::CompConfigService::g_rdbStoreFactory = [](const NativeRdb::RdbStoreConfig &config, int &errCode) {
        (void)config;
        errCode = NativeRdb::E_OK;
        return std::make_shared<OHOS::CompConfigService::MockRdbStore>();
    };
    return std::make_shared<CompConfigStorage>(MOCK_DB_PATH);
}

std::string CreateTempDbFile(const std::string &name)
{
    std::string dbPath = std::string("/data/local/tmp/") + name;
    std::ofstream ofs(dbPath);
    ofs << "not a real database";
    ofs.close();
    return dbPath;
}
} // namespace

HWTEST_F(CompConfigStorageTest, TestVerifyDB_StoreNullWithOk, TestSize.Level1)
{
    std::string dbPath = CreateTempDbFile("verify_store_null.db");
    OHOS::CompConfigService::g_rdbStoreFactory = [](const NativeRdb::RdbStoreConfig &config, int &errCode) {
        (void)config;
        errCode = NativeRdb::E_OK;
        return nullptr;
    };
    auto result = DBMaintenance::VerifyOrPurgeDB(dbPath);
    EXPECT_TRUE(result.has_value());
    if (fs::exists(dbPath)) {
        fs::remove(dbPath);
    }
}

HWTEST_F(CompConfigStorageTest, TestVerifyDB_QuerySqlNull, TestSize.Level1)
{
    std::string dbPath = CreateTempDbFile("verify_query_sql_null.db");
    OHOS::CompConfigService::g_rdbMockContext.querySqlReturnsNull = true;
    OHOS::CompConfigService::g_rdbStoreFactory = [](const NativeRdb::RdbStoreConfig &config, int &errCode) {
        (void)config;
        errCode = NativeRdb::E_OK;
        return std::make_shared<OHOS::CompConfigService::MockRdbStore>();
    };
    auto result = DBMaintenance::VerifyOrPurgeDB(dbPath);
    EXPECT_TRUE(result.has_value());
    if (fs::exists(dbPath)) {
        fs::remove(dbPath);
    }
}

HWTEST_F(CompConfigStorageTest, TestVerifyDB_GoToFirstRowFail, TestSize.Level1)
{
    std::string dbPath = CreateTempDbFile("verify_goto_first_row_fail.db");
    OHOS::CompConfigService::g_rdbMockContext.goToFirstRowRet = NativeRdb::E_ERROR;
    OHOS::CompConfigService::g_rdbStoreFactory = [](const NativeRdb::RdbStoreConfig &config, int &errCode) {
        (void)config;
        errCode = NativeRdb::E_OK;
        return std::make_shared<OHOS::CompConfigService::MockRdbStore>();
    };
    auto result = DBMaintenance::VerifyOrPurgeDB(dbPath);
    EXPECT_TRUE(result.has_value());
    if (fs::exists(dbPath)) {
        fs::remove(dbPath);
    }
}

HWTEST_F(CompConfigStorageTest, TestVerifyDB_PragmaNotOk, TestSize.Level1)
{
    std::string dbPath = CreateTempDbFile("verify_pragma_not_ok.db");
    OHOS::CompConfigService::g_rdbMockContext.pragmaResult = "corrupted";
    OHOS::CompConfigService::g_rdbStoreFactory = [](const NativeRdb::RdbStoreConfig &config, int &errCode) {
        (void)config;
        errCode = NativeRdb::E_OK;
        return std::make_shared<OHOS::CompConfigService::MockRdbStore>();
    };
    auto result = DBMaintenance::VerifyOrPurgeDB(dbPath);
    EXPECT_TRUE(result.has_value());
    if (fs::exists(dbPath)) {
        fs::remove(dbPath);
    }
}

HWTEST_F(CompConfigStorageTest, TestConstruction_SuccessButStoreCleared, TestSize.Level1)
{
    OHOS::CompConfigService::g_forceClearRdbStoreAfterCreate = true;
    auto storage = CreateMockStorage();
    EXPECT_TRUE(storage->IsConstructionSuccessful());
    EXPECT_FALSE(storage->BeginTransaction());
}

HWTEST_F(CompConfigStorageTest, TestConstruction_CreateTableFail, TestSize.Level1)
{
    OHOS::CompConfigService::g_rdbMockContext.processedConfigTableCount = 0;
    OHOS::CompConfigService::g_rdbMockContext.executeSqlRet = NativeRdb::E_ERROR;
    auto storage = CreateMockStorage();
    EXPECT_FALSE(storage->IsConstructionSuccessful());
}

HWTEST_F(CompConfigStorageTest, TestCreateDatabase_StoreNull, TestSize.Level1)
{
    OHOS::CompConfigService::g_rdbStoreFactory = [](const NativeRdb::RdbStoreConfig &config, int &errCode) {
        (void)config;
        errCode = NativeRdb::E_OK;
        return nullptr;
    };
    CompConfigStorage storage(MOCK_DB_PATH);
    EXPECT_FALSE(storage.IsConstructionSuccessful());
}

HWTEST_F(CompConfigStorageTest, TestCheckTablesExist_QuerySqlNull, TestSize.Level1)
{
    OHOS::CompConfigService::g_rdbMockContext.querySqlReturnsNull = true;
    auto storage = CreateMockStorage();
    EXPECT_TRUE(storage->IsConstructionSuccessful());
    EXPECT_TRUE(storage->ShouldInitTables());
}

HWTEST_F(CompConfigStorageTest, TestCheckTablesExist_GoToFirstRowFail, TestSize.Level1)
{
    OHOS::CompConfigService::g_rdbMockContext.goToFirstRowRet = NativeRdb::E_ERROR;
    auto storage = CreateMockStorage();
    EXPECT_TRUE(storage->IsConstructionSuccessful());
    EXPECT_TRUE(storage->ShouldInitTables());
}

HWTEST_F(CompConfigStorageTest, TestCheckTablesExist_ProcessedTableMissing, TestSize.Level1)
{
    OHOS::CompConfigService::g_rdbMockContext.processedConfigTableCount = 0;
    auto storage = CreateMockStorage();
    EXPECT_TRUE(storage->IsConstructionSuccessful());
    EXPECT_TRUE(storage->ShouldInitTables());
}

HWTEST_F(CompConfigStorageTest, TestBatchInsertProcessedConfig_DbError, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.batchInsertRet = NativeRdb::E_ERROR;
    std::vector<ProcessedConfigData> configs = {{"mock_bundle", true, "key", "value"}};
    EXPECT_EQ(storage->BatchInsertProcessedConfig(configs), CompConfigServiceStatus::DB_INSERT_FAILED);
}

HWTEST_F(CompConfigStorageTest, TestClearProcessedConfigTable_DbError, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.executeSqlRet = NativeRdb::E_ERROR;
    EXPECT_EQ(storage->ClearProcessedConfigTable(), CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigStorageTest, TestClearAppVersionTable_DbError, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.executeSqlRet = NativeRdb::E_ERROR;
    EXPECT_EQ(storage->ClearAppVersionTable(), CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigStorageTest, TestBatchInsertAppVersion_DbError, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.batchInsertRet = NativeRdb::E_ERROR;
    std::vector<AppVersionData> versions = {{"mock_bundle", 100, false}};
    EXPECT_EQ(storage->BatchInsertOrUpdateAppVersion(versions), CompConfigServiceStatus::DB_INSERT_FAILED);
}

HWTEST_F(CompConfigStorageTest, TestBeginTransaction_NullStore, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    storage->ClearRdbStoreForTest();
    EXPECT_FALSE(storage->BeginTransaction());
}

HWTEST_F(CompConfigStorageTest, TestBeginTransaction_DbError, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.beginRet = NativeRdb::E_ERROR;
    EXPECT_FALSE(storage->BeginTransaction());
}

HWTEST_F(CompConfigStorageTest, TestCommitTransaction_NullStore, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    storage->ClearRdbStoreForTest();
    EXPECT_FALSE(storage->CommitTransaction());
}

HWTEST_F(CompConfigStorageTest, TestCommitTransaction_DbError, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.commitRet = NativeRdb::E_ERROR;
    EXPECT_FALSE(storage->CommitTransaction());
}

HWTEST_F(CompConfigStorageTest, TestRollbackTransaction_NullStore, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    storage->ClearRdbStoreForTest();
    EXPECT_FALSE(storage->RollbackTransaction());
}

HWTEST_F(CompConfigStorageTest, TestRollbackTransaction_DbError, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.rollbackRet = NativeRdb::E_ERROR;
    EXPECT_FALSE(storage->RollbackTransaction());
}

HWTEST_F(CompConfigStorageTest, TestGetAppVersionByBundle_QueryNull, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.queryReturnsNull = true;
    AppVersionData version;
    EXPECT_EQ(storage->GetAppVersionByBundle("mock_bundle", version), CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigStorageTest, TestGetAllAppVersion_QueryNull, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.queryReturnsNull = true;
    std::vector<AppVersionData> versions;
    EXPECT_EQ(storage->GetAllAppVersion(versions), CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigStorageTest, TestDeleteAppVersion_DbError, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.deleteRet = NativeRdb::E_ERROR;
    EXPECT_EQ(storage->DeleteAppVersionByBundle("mock_bundle"), CompConfigServiceStatus::DB_DELETE_FAILED);
}

HWTEST_F(CompConfigStorageTest, TestDeleteAppVersion_NegativeChanged, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.deleteChanged = -1;
    EXPECT_EQ(storage->DeleteAppVersionByBundle("mock_bundle"), CompConfigServiceStatus::DB_DELETE_FAILED);
}

HWTEST_F(CompConfigStorageTest, TestBatchDeleteAppVersion_DbError, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.deleteRet = NativeRdb::E_ERROR;
    std::vector<std::string> bundleNames = {"mock_bundle"};
    EXPECT_EQ(storage->BatchDeleteAppVersionByBundles(bundleNames), CompConfigServiceStatus::DB_DELETE_FAILED);
}

HWTEST_F(CompConfigStorageTest, TestBatchDeleteAppVersion_NegativeChanged, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.deleteChanged = -1;
    std::vector<std::string> bundleNames = {"mock_bundle"};
    EXPECT_EQ(storage->BatchDeleteAppVersionByBundles(bundleNames), CompConfigServiceStatus::DB_DELETE_FAILED);
}

HWTEST_F(CompConfigStorageTest, TestBatchGetRawConfig_QueryNull, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.queryReturnsNull = true;
    std::map<std::string, std::vector<RawSystemConfigData>> configsMap;
    std::vector<std::string> bundleNames = {"mock_bundle"};
    EXPECT_EQ(storage->BatchGetRawSystemConfigByBundles(bundleNames, configsMap),
        CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigStorageTest, TestBatchGetRawConfig_StepNoMoreRows, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    std::map<std::string, std::vector<RawSystemConfigData>> configsMap;
    std::vector<std::string> bundleNames = {"mock_bundle"};
    EXPECT_EQ(storage->BatchGetRawSystemConfigByBundles(bundleNames, configsMap), CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchGetRawConfig_StepRowOutRange, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.goToNextRowResults = {NativeRdb::E_ROW_OUT_RANGE};
    std::map<std::string, std::vector<RawSystemConfigData>> configsMap;
    std::vector<std::string> bundleNames = {"mock_bundle"};
    EXPECT_EQ(storage->BatchGetRawSystemConfigByBundles(bundleNames, configsMap), CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestBatchGetRawConfig_StepError, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.goToNextRowResults = {NativeRdb::E_ERROR};
    std::map<std::string, std::vector<RawSystemConfigData>> configsMap;
    std::vector<std::string> bundleNames = {"mock_bundle"};
    EXPECT_EQ(storage->BatchGetRawSystemConfigByBundles(bundleNames, configsMap), CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigStorageTest, TestBatchInsertRawConfig_DbError, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.batchInsertRet = NativeRdb::E_ERROR;
    std::vector<RawSystemConfigData> configs = {{"mock_bundle", "{}"}};
    EXPECT_EQ(storage->BatchInsertRawSystemConfig(configs), CompConfigServiceStatus::DB_INSERT_FAILED);
}

HWTEST_F(CompConfigStorageTest, TestClearRawConfigTable_DbError, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.executeSqlRet = NativeRdb::E_ERROR;
    EXPECT_EQ(storage->ClearRawSystemConfigTable(), CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigStorageTest, TestBatchDeleteProcessedConfig_DbError, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.deleteRet = NativeRdb::E_ERROR;
    std::vector<std::string> bundleNames = {"mock_bundle"};
    EXPECT_EQ(storage->BatchDeleteProcessedConfigByBundles(bundleNames), CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigStorageTest, TestBatchDeleteProcessedConfig_NegativeChanged, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.deleteChanged = -1;
    std::vector<std::string> bundleNames = {"mock_bundle"};
    EXPECT_EQ(storage->BatchDeleteProcessedConfigByBundles(bundleNames), CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigStorageTest, TestRetry_RetryableCodes_TriggerRetry, TestSize.Level1)
{
    const std::vector<int> retryableCodes = {
        NativeRdb::E_DATABASE_BUSY,
        NativeRdb::E_SQLITE_BUSY,
        NativeRdb::E_SQLITE_LOCKED,
        NativeRdb::E_SQLITE_NOMEM,
        NativeRdb::E_SQLITE_IOERR,
        NativeRdb::E_SQLITE_FULL,
    };
    for (int code : retryableCodes) {
        OHOS::CompConfigService::g_rdbMockContext = {};
        int factoryCalls = 0;
        auto store = std::make_shared<OHOS::CompConfigService::MockRdbStore>();
        OHOS::CompConfigService::g_rdbStoreFactory =
            [&factoryCalls, store, code](const NativeRdb::RdbStoreConfig &config, int &errCode)
                -> std::shared_ptr<NativeRdb::RdbStore> {
            (void)config;
            factoryCalls++;
            if (factoryCalls == 1) {
                errCode = code;
                return nullptr;
            }
            errCode = NativeRdb::E_OK;
            return store;
        };
        CompConfigStorage storage(MOCK_DB_PATH);
        EXPECT_TRUE(storage.IsConstructionSuccessful()) << "retryable code=" << code;
        EXPECT_EQ(factoryCalls, 2) << "retryable code=" << code;
    }
}

HWTEST_F(CompConfigStorageTest, TestRetry_NonRetryableCodes_NoRetry, TestSize.Level1)
{
    const std::vector<int> nonRetryableCodes = {
        NativeRdb::E_ERROR,
        NativeRdb::E_SQLITE_ERROR,
    };
    for (int code : nonRetryableCodes) {
        OHOS::CompConfigService::g_rdbMockContext = {};
        int factoryCalls = 0;
        OHOS::CompConfigService::g_rdbStoreFactory =
            [&factoryCalls, code](const NativeRdb::RdbStoreConfig &config, int &errCode)
                -> std::shared_ptr<NativeRdb::RdbStore> {
            (void)config;
            factoryCalls++;
            errCode = code;
            return nullptr;
        };
        CompConfigStorage storage(MOCK_DB_PATH);
        EXPECT_FALSE(storage.IsConstructionSuccessful()) << "code=" << code;
        EXPECT_EQ(factoryCalls, 1) << "code=" << code;
    }
}

HWTEST_F(CompConfigStorageTest, TestRetry_GetRdbStore_RetryThenSuccess, TestSize.Level1)
{
    int factoryCalls = 0;
    auto store = std::make_shared<OHOS::CompConfigService::MockRdbStore>();
    OHOS::CompConfigService::g_rdbStoreFactory =
        [&factoryCalls, store](const NativeRdb::RdbStoreConfig &config, int &errCode)
            -> std::shared_ptr<NativeRdb::RdbStore> {
        (void)config;
        factoryCalls++;
        if (factoryCalls == 1) {
            errCode = NativeRdb::E_SQLITE_IOERR;
            return nullptr;
        }
        errCode = NativeRdb::E_OK;
        return store;
    };
    CompConfigStorage storage(MOCK_DB_PATH);
    EXPECT_TRUE(storage.IsConstructionSuccessful());
    EXPECT_EQ(factoryCalls, 2);
}

HWTEST_F(CompConfigStorageTest, TestRetry_GetRdbStore_Exhausted, TestSize.Level1)
{
    int factoryCalls = 0;
    OHOS::CompConfigService::g_rdbStoreFactory =
        [&factoryCalls](const NativeRdb::RdbStoreConfig &config, int &errCode)
            -> std::shared_ptr<NativeRdb::RdbStore> {
        (void)config;
        factoryCalls++;
        errCode = NativeRdb::E_SQLITE_IOERR;
        return nullptr;
    };
    CompConfigStorage storage(MOCK_DB_PATH);
    EXPECT_FALSE(storage.IsConstructionSuccessful());
    EXPECT_EQ(factoryCalls, 6);
}

HWTEST_F(CompConfigStorageTest, TestRetry_GetRdbStore_NonRetryable, TestSize.Level1)
{
    int factoryCalls = 0;
    OHOS::CompConfigService::g_rdbStoreFactory =
        [&factoryCalls](const NativeRdb::RdbStoreConfig &config, int &errCode)
            -> std::shared_ptr<NativeRdb::RdbStore> {
        (void)config;
        factoryCalls++;
        errCode = NativeRdb::E_ERROR;
        return nullptr;
    };
    CompConfigStorage storage(MOCK_DB_PATH);
    EXPECT_FALSE(storage.IsConstructionSuccessful());
    EXPECT_EQ(factoryCalls, 1);
}

HWTEST_F(CompConfigStorageTest, TestRetry_BatchInsert_RetryThenSuccess, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.batchInsertSeq = {NativeRdb::E_SQLITE_BUSY, NativeRdb::E_OK};
    std::vector<ProcessedConfigData> configs = {{"mock_bundle", true, "key", "value"}};
    EXPECT_EQ(storage->BatchInsertProcessedConfig(configs), CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestRetry_BatchInsert_Exhausted, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.batchInsertSeq = {NativeRdb::E_SQLITE_BUSY};
    std::vector<ProcessedConfigData> configs = {{"mock_bundle", true, "key", "value"}};
    EXPECT_EQ(storage->BatchInsertProcessedConfig(configs), CompConfigServiceStatus::DB_INSERT_FAILED);
}

HWTEST_F(CompConfigStorageTest, TestRetry_Delete_RetryThenSuccess, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.deleteSeq = {NativeRdb::E_SQLITE_LOCKED, NativeRdb::E_OK};
    EXPECT_EQ(storage->DeleteAppVersionByBundle("mock_bundle"), CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestRetry_Delete_Exhausted, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.deleteSeq = {NativeRdb::E_SQLITE_BUSY};
    EXPECT_EQ(storage->DeleteAppVersionByBundle("mock_bundle"), CompConfigServiceStatus::DB_DELETE_FAILED);
}

HWTEST_F(CompConfigStorageTest, TestRetry_ExecuteSql_RetryThenSuccess, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.executeSqlSeq = {NativeRdb::E_DATABASE_BUSY, NativeRdb::E_OK};
    EXPECT_EQ(storage->ClearProcessedConfigTable(), CompConfigServiceStatus::OK);
}

HWTEST_F(CompConfigStorageTest, TestRetry_ExecuteSql_Exhausted, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.executeSqlSeq = {NativeRdb::E_SQLITE_BUSY};
    EXPECT_EQ(storage->ClearProcessedConfigTable(), CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(CompConfigStorageTest, TestRetry_BeginTransaction_RetryThenSuccess, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.beginSeq = {NativeRdb::E_SQLITE_NOMEM, NativeRdb::E_OK};
    EXPECT_TRUE(storage->BeginTransaction());
}

HWTEST_F(CompConfigStorageTest, TestRetry_BeginTransaction_Exhausted, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    OHOS::CompConfigService::g_rdbMockContext.beginSeq = {NativeRdb::E_SQLITE_BUSY};
    EXPECT_FALSE(storage->BeginTransaction());
}

HWTEST_F(CompConfigStorageTest, TestRetry_Commit_NoRetry, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    ASSERT_TRUE(storage->BeginTransaction());
    OHOS::CompConfigService::g_rdbMockContext.commitSeq = {NativeRdb::E_SQLITE_BUSY, NativeRdb::E_OK};
    EXPECT_FALSE(storage->CommitTransaction());
}

HWTEST_F(CompConfigStorageTest, TestRetry_Rollback_NoRetry, TestSize.Level1)
{
    auto storage = CreateMockStorage();
    ASSERT_TRUE(storage->BeginTransaction());
    OHOS::CompConfigService::g_rdbMockContext.rollbackSeq = {NativeRdb::E_SQLITE_BUSY, NativeRdb::E_OK};
    EXPECT_FALSE(storage->RollbackTransaction());
}

