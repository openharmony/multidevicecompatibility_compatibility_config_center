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
#include <memory>
#include <string>
#include <sqlite3.h>
#include <filesystem>
#include "comp_config_storage.h"
#include "storage_constants.h"
#include "mock_sqlite.h"
#include "processed_config_dao.h"
#include "sqlite_conn.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigService;

namespace {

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
    if (std::filesystem::exists(testDbPath_)) {
        std::filesystem::remove(testDbPath_);
    }
    storage_ = std::make_shared<CompConfigStorage>(testDbPath_.c_str());
}

void CompConfigStorageTest::TearDownTestCase()
{
    storage_ = nullptr;
    if (std::filesystem::exists(testDbPath_)) {
        std::filesystem::remove(testDbPath_);
    }
}

void CompConfigStorageTest::SetUp()
{
    OHOS::CompConfigService::g_sqliteMockContext = {};
}

void CompConfigStorageTest::TearDown()
{
    OHOS::CompConfigService::g_sqliteMockContext = {};
}

HWTEST_F(CompConfigStorageTest, TestConstruction_Successful, TestSize.Level1)
{
    std::string dbPath = "/data/local/tmp/comp_config_storage_ctor_test.db";
    if (std::filesystem::exists(dbPath)) {
        std::filesystem::remove(dbPath);
    }
    CompConfigStorage storage(dbPath.c_str());
    EXPECT_TRUE(storage.IsConstructionSuccessful());
    if (std::filesystem::exists(dbPath)) {
        std::filesystem::remove(dbPath);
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

HWTEST_F(CompConfigStorageTest, TestGetDb_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    auto db = storage_->GetDb();
    EXPECT_TRUE(db != nullptr);
}

HWTEST_F(CompConfigStorageTest, TestGetDb_FailedNotConstructed, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    auto db = storage.GetDb();
    EXPECT_EQ(db, nullptr);
}

HWTEST_F(CompConfigStorageTest, TestQueryTableAppVersion_NotExist, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    auto [success, row] = storage_->QueryTableAppVersion("non_existent_bundle");
    EXPECT_TRUE(success);
    EXPECT_EQ(row.versionCode, VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE);
}

HWTEST_F(CompConfigStorageTest, TestQueryTableAppVersion_Exist, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    TableAppVersionRow row{"test_bundle_query", 100, true};
    EXPECT_TRUE(storage_->InsertTableAppVersion(row));
    auto [success, resultRow] = storage_->QueryTableAppVersion("test_bundle_query");
    EXPECT_TRUE(success);
    EXPECT_EQ(resultRow.versionCode, 100);
    EXPECT_TRUE(resultRow.hasProfileOverride);
}

HWTEST_F(CompConfigStorageTest, TestQueryTableAppVersion_NotConstructed, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    auto [success, row] = storage.QueryTableAppVersion("test_bundle");
    EXPECT_FALSE(success);
}

HWTEST_F(CompConfigStorageTest, TestQueryTableRawSystemConfig_NotExist, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    auto [success, value] = storage_->QueryTableRawSystemConfig("non_existent_bundle");
    EXPECT_TRUE(success);
    EXPECT_EQ(value, "");
}

HWTEST_F(CompConfigStorageTest, TestQueryTableRawSystemConfig_NotConstructed, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    auto [success, value] = storage.QueryTableRawSystemConfig("test_bundle");
    EXPECT_FALSE(success);
}

HWTEST_F(CompConfigStorageTest, TestDeleteFromTableAppVersion_NotExist, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    bool result = storage_->DeleteFromTableAppVersion("non_existent_bundle_delete");
    EXPECT_TRUE(result);
}

HWTEST_F(CompConfigStorageTest, TestDeleteFromTableAppVersion_Exist, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    TableAppVersionRow row{"test_bundle_delete", 200, false};
    EXPECT_TRUE(storage_->InsertTableAppVersion(row));
    bool result = storage_->DeleteFromTableAppVersion("test_bundle_delete");
    EXPECT_TRUE(result);
    auto [success, rowResult] = storage_->QueryTableAppVersion("test_bundle_delete");
    EXPECT_TRUE(success);
    EXPECT_EQ(rowResult.versionCode, VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE);
}

HWTEST_F(CompConfigStorageTest, TestDeleteFromTableAppVersion_NotConstructed, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    bool result = storage.DeleteFromTableAppVersion("test_bundle");
    EXPECT_FALSE(result);
}

HWTEST_F(CompConfigStorageTest, TestDeleteBundleNameInProcessedConfig_NotExist, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    bool result = storage_->DeleteBundleNameInProcessedConfig("non_existent_bundle_delete_pc");
    EXPECT_TRUE(result);
}

HWTEST_F(CompConfigStorageTest, TestDeleteBundleNameInProcessedConfig_NotConstructed, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    bool result = storage.DeleteBundleNameInProcessedConfig("test_bundle");
    EXPECT_FALSE(result);
}

HWTEST_F(CompConfigStorageTest, TestInsertTableAppVersion_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    TableAppVersionRow row{"test_bundle_insert", 300, true};
    bool result = storage_->InsertTableAppVersion(row);
    EXPECT_TRUE(result);
    auto [success, queryRow] = storage_->QueryTableAppVersion("test_bundle_insert");
    EXPECT_TRUE(success);
    EXPECT_EQ(queryRow.versionCode, 300);
    EXPECT_TRUE(queryRow.hasProfileOverride);
}

HWTEST_F(CompConfigStorageTest, TestInsertTableAppVersion_NotConstructed, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    TableAppVersionRow row{"test_bundle", 1, false};
    bool result = storage.InsertTableAppVersion(row);
    EXPECT_FALSE(result);
}

HWTEST_F(CompConfigStorageTest, TestInsertTableProcessedConfig_Success, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<TableProcessedConfigPartialRow> rows = {
        {true, "key1", "value1"},
        {false, "key2", "value2"}
    };
    bool result = storage_->InsertTableProcessedConfig("test_bundle_insert_pc", rows);
    EXPECT_TRUE(result);
}

HWTEST_F(CompConfigStorageTest, TestInsertTableProcessedConfig_NotConstructed, TestSize.Level1)
{
    std::string dbPath = "/proc/test/db.db";
    CompConfigStorage storage(dbPath.c_str());
    std::vector<TableProcessedConfigPartialRow> rows = {{true, "key", "value"}};
    bool result = storage.InsertTableProcessedConfig("test_bundle", rows);
    EXPECT_FALSE(result);
}

HWTEST_F(CompConfigStorageTest, TestInsertProcessedConfig_ConstraintViolation, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<TableProcessedConfigPartialRow> rows1 = {{true, "key1", "value1"}};
    bool result1 = storage_->InsertTableProcessedConfig("test_bundle_constraint", rows1);
    EXPECT_TRUE(result1);

    std::vector<TableProcessedConfigPartialRow> rows2 = {{true, "key1", "value2"}};
    bool result2 = storage_->InsertTableProcessedConfig("test_bundle_constraint", rows2);
    EXPECT_FALSE(result2);
}

HWTEST_F(CompConfigStorageTest, TestInsertProcessedConfig_EmptyRows, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<TableProcessedConfigPartialRow> rows = {};
    bool result = storage_->InsertTableProcessedConfig("test_bundle_empty", rows);
    EXPECT_TRUE(result);
}

HWTEST_F(CompConfigStorageTest, TestInsertProcessedConfig_MultipleRows, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());
    std::vector<TableProcessedConfigPartialRow> rows = {
        {true, "multiKey1", "value1"},
        {false, "multiKey2", "value2"},
        {true, "multiKey3", "value3"}
    };
    bool result = storage_->InsertTableProcessedConfig("test_bundle_multi", rows);
    EXPECT_TRUE(result);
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

HWTEST_F(CompConfigStorageTest, TestQueryTableRawSystemConfig_RowFound, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());

    sqlite3* db = storage_->GetDb().get();
    ASSERT_NE(db, nullptr);

    int rc = sqlite3_exec(db, "INSERT OR REPLACE INTO t_raw_system_config (bundle_name, value)"
        " VALUES ('test_bundle_query_row', '{\"key\": \"value\"}')", nullptr, nullptr, nullptr);
    ASSERT_EQ(rc, SQLITE_OK);

    auto [success, value] = storage_->QueryTableRawSystemConfig("test_bundle_query_row");
    EXPECT_TRUE(success);
    EXPECT_EQ(value, "{\"key\": \"value\"}");
}

HWTEST_F(CompConfigStorageTest, TestQueryTableRawSystemConfig_NoRow, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());

    auto [success, value] = storage_->QueryTableRawSystemConfig("non_existent_bundle_for_query");
    EXPECT_TRUE(success);
    EXPECT_TRUE(value.empty());
}

HWTEST_F(CompConfigStorageTest, TestTransactionGuard_CommitBeginFailed, TestSize.Level1)
{
    std::shared_ptr<CompConfigStorage> nullStorage = nullptr;
    TransactionGuard guard(nullStorage);
    guard.Commit();
}

HWTEST_F(CompConfigStorageTest, TestQueryTableAppVersion_ExecuteError, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());

    OHOS::CompConfigService::g_sqliteMockContext.stepPreAction = [](sqlite3_stmt*) -> int {
        return SQLITE_ERROR;
    };
    auto [success, row] = storage_->QueryTableAppVersion("test_bundle");
    EXPECT_FALSE(success);
}

HWTEST_F(CompConfigStorageTest, TestQueryTableRawSystemConfig_ExecuteError, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());

    OHOS::CompConfigService::g_sqliteMockContext.stepPreAction = [](sqlite3_stmt*) -> int {
        return SQLITE_ERROR;
    };
    auto [success, value] = storage_->QueryTableRawSystemConfig("test_bundle");
    EXPECT_FALSE(success);
}

HWTEST_F(CompConfigStorageTest, TestBeginTransaction_SqliteError, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());

    OHOS::CompConfigService::g_sqliteMockContext.execPreAction = [](sqlite3*, const char*, int (*)(
        void*, int, char**, char**), void*, char**) -> int {
        return SQLITE_ERROR;
    };
    bool result = storage_->BeginTransaction();
    EXPECT_FALSE(result);
}

HWTEST_F(CompConfigStorageTest, TestCommitTransaction_SqliteError, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());

    ASSERT_TRUE(storage_->BeginTransaction());

    OHOS::CompConfigService::g_sqliteMockContext.execPreAction = [](sqlite3*, const char*, int (*)(
        void*, int, char**, char**), void*, char**) -> int {
        return SQLITE_ERROR;
    };
    bool result = storage_->CommitTransaction();
    EXPECT_FALSE(result);
}

HWTEST_F(CompConfigStorageTest, TestRollbackTransaction_SqliteError, TestSize.Level1)
{
    ASSERT_TRUE(storage_ != nullptr);
    ASSERT_TRUE(storage_->IsConstructionSuccessful());

    OHOS::CompConfigService::g_sqliteMockContext.execPreAction = [](sqlite3*, const char*, int (*)(
        void*, int, char**, char**), void*, char**) -> int {
        return SQLITE_ERROR;
    };
    bool result = storage_->RollbackTransaction();
    EXPECT_FALSE(result);
}

HWTEST_F(CompConfigStorageTest, InsertProcessedConfig_Execute_PrepareFailed, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("%{public}s execution failed, because it was failed to prepare",
    // GetSqlDescription());
    std::string testDbPath = "/data/local/tmp/insert_processed_config_test.db";
    std::remove(testDbPath.c_str());

    OHOS::CompConfigService::g_sqliteMockContext.preparePreAction = [](
        sqlite3*, const char*, int, sqlite3_stmt**, const char**) -> int {
        return SQLITE_ERROR;
    };

    SqliteConn conn(testDbPath.c_str());
    InsertProcessedConfig stmt(conn);
    stmt.SetBundleName("test_bundle");
    std::vector<TableProcessedConfigPartialRow> rows = {{true, "key", "value"}};
    stmt.SetTableProcessedConfigPartialRow(rows);

    auto result = stmt.Execute();
    EXPECT_EQ(result, SqliteStmtResultCode::ERROR);

    OHOS::CompConfigService::g_sqliteMockContext = {};
    std::remove(testDbPath.c_str());
}

HWTEST_F(CompConfigStorageTest, InsertProcessedConfig_Execute_BindParamsFailed, TestSize.Level1)
{
    // Cover branch: if (!BindParams(row)) { return SqliteStmtResultCode::ERROR; }
    std::string testDbPath = "/data/local/tmp/insert_processed_config_test.db";
    std::remove(testDbPath.c_str());

    OHOS::CompConfigService::g_sqliteMockContext.bindTextPreAction = [](sqlite3_stmt*, int, const char*) -> int {
        return SQLITE_ERROR;
    };

    SqliteConn conn(testDbPath.c_str());
    InsertProcessedConfig stmt(conn);
    stmt.SetBundleName("test_bundle");
    std::vector<TableProcessedConfigPartialRow> rows = {{true, "key", "value"}};
    stmt.SetTableProcessedConfigPartialRow(rows);

    auto result = stmt.Execute();
    EXPECT_EQ(result, SqliteStmtResultCode::ERROR);

    OHOS::CompConfigService::g_sqliteMockContext = {};
    std::remove(testDbPath.c_str());
}

}
