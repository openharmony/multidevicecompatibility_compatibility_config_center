/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

#include "comp_config_storage.h"

#include "sqlite_conn.h"
#include "sqlite_stmt.h"

#include "rdb_helper.h"
#include "rdb_store_config.h"

#include "app_version_dao.h"
#include "processed_config_dao.h"
#include "merge_config_common.h"

#include "comp_config_service_common.h"

#include "storage_constants.h"
#include <fcntl.h>
#include <unistd.h>
#include <filesystem>

namespace OHOS {
namespace CompConfigService {

namespace DBMaintenance {
namespace fs = std::filesystem;
namespace internal {

// Return true if the database file does not exist, or exists and is integral
bool VerifyDB(const std::string& dbPath)
{
    if (!fs::exists(dbPath)) {
        MDC_LOGD("DB not exists");
        return true;
    }

    sqlite3* db = nullptr;
    int rcOpen = sqlite3_open_v2(dbPath.c_str(), &db, SQLITE_OPEN_READONLY, nullptr);
    if (rcOpen != SQLITE_OK) {
        MDC_LOGE("DB OPEN FAILED, errcode: %{public}d", rcOpen);
        sqlite3_close(db);
        db = nullptr;
        return false;
    }

    sqlite3_stmt* stmt = nullptr;
    const char* sql = "PRAGMA integrity_check;";
    std::string result;
    
    int rcPrep = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    int rcStep = 0;
    if (rcPrep == SQLITE_OK) {
        rcStep = sqlite3_step(stmt);
        if (rcStep == SQLITE_ROW) {
            const unsigned char* text = sqlite3_column_text(stmt, 0);
            if (text) {
                int bytes = sqlite3_column_bytes(stmt, 0);
                result.assign(text, text + bytes);
            }
        }
    }
    sqlite3_finalize(stmt);
    sqlite3_close(db);
    db = nullptr;
    if (result == "ok") {
        MDC_LOGD("DB CHECK FINISHED");
        return true;
    }
    MDC_LOGE("DB CHECK FAILED, reason: %{public}s, Prep result: %{public}d, Step result: %{public}d",
        result.c_str(), rcPrep, rcStep);
    return false;
}

}

// Returns
// - std::nullopt: DB is healthy or file does not exist
// - true:         DB was corrupted, successfully purged, and requires re-init
// - false:        DB is corrupted and failed to be purged
std::optional<bool> VerifyOrPurgeDB(const std::string& dbPath)
{
    if (internal::VerifyDB(dbPath)) {
        return std::nullopt;
    }

    MDC_LOGE_REPORT("DB VERIFIED FAILED, BEGIN TO PURGE");
    bool purgeRet = NativeRdb::RdbHelper::DeleteRdbStore(dbPath);
    MDC_LOGE_REPORT("DB PURGE RESULT: %{public}d", purgeRet);
    return (purgeRet == NativeRdb::E_OK);
}
}

CompConfigStorage::CompConfigStorage(const char* const databasePath)
{
    isConstructionSuccessful_ = CreateDatabaseIfNotExist(databasePath);
    if (!IsConstructionSuccessful()) {
        return;
    }

    connection_ = std::make_unique<SqliteConn>(databasePath);
    isConstructionSuccessful_ = connection_->IsValid() &&
        connection_->ExecuteSql(TableAppVersionSchema::Sql(), "Creating t_app_version if not exist") &&
        connection_->ExecuteSql(TableRawSystemConfigSchema::Sql(), "Creating t_raw_system_config if not exist") &&
        connection_->ExecuteSql(TableProcessedConfigSchema::Sql(), "Creating t_processed_config if not exist");
}

bool CompConfigStorage::CreateDatabaseIfNotExist(const std::string& dbPath)
{
    constexpr const char* const processName{"compatibility_config_center"};
    constexpr const int32_t RDB_AREA_EL1{0};
    NativeRdb::RdbStoreConfig rdbStoreConfig{dbPath};
    rdbStoreConfig.SetBundleName(processName);
    rdbStoreConfig.SetArea(RDB_AREA_EL1);
    rdbStoreConfig.SetSecurityLevel(NativeRdb::SecurityLevel::S1);
    rdbStoreConfig.SetSilentAccessible(true);
    const int VERSION_NOT_CHANGE{-1};
    CompConfigRdbOpenCallback rdbOpenCallback;

    int errCode;
    auto rdbStore = NativeRdb::RdbHelper::GetRdbStore(rdbStoreConfig, VERSION_NOT_CHANGE, rdbOpenCallback, errCode);
    if (errCode != NativeRdb::E_OK || !rdbStore) {
        MDC_LOGE_REPORT("GetRdbStore failed, errCode=%{public}d", errCode);
        return false;
    }
    MDC_LOGD("successful");
    return true;
}

bool CompConfigStorage::VerifyConstructionSuccessful()
{
    if (!IsConstructionSuccessful()) {
        MDC_LOGE_REPORT("The operation failed because CompConfigStorage was not successfully constructed");
        return false;
    }
    return true;
}

std::pair<bool, TableAppVersionPartialRow> CompConfigStorage::QueryTableAppVersion(const std::string& bundleName)
{
    if (!VerifyConstructionSuccessful()) {
        return {false, {VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false}};
    }
    QueryAppVersion queryAppVersion(*connection_);
    queryAppVersion.SetBundleName(bundleName);
    const SqliteStmtResultCode resultCode{queryAppVersion.Execute()};
    if (resultCode == SqliteStmtResultCode::ROW) {
        return {true, queryAppVersion.GetTableAppVersionPartialRow()};
    } else if (resultCode == SqliteStmtResultCode::DONE) {
        return {true, {VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false}};
    }
    return {false, {VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false}};
}

std::pair<bool, std::string> CompConfigStorage::QueryTableRawSystemConfig(const std::string& bundleName)
{
    if (!VerifyConstructionSuccessful()) {
        return {false, ""};
    }
    QueryRawSystemConfig queryRawSystemConfig(*connection_);
    queryRawSystemConfig.SetBundleName(bundleName);
    const SqliteStmtResultCode resultCode{queryRawSystemConfig.Execute()};
    if (resultCode == SqliteStmtResultCode::ROW) {
        return {true, queryRawSystemConfig.GetValue()};
    } else if (resultCode == SqliteStmtResultCode::DONE) {
        return {true, ""};
    }
    return {false, ""};
}

bool CompConfigStorage::DeleteFromTableAppVersion(const std::string& bundleName)
{
    if (!VerifyConstructionSuccessful()) {
        return false;
    }
    DeleteBundleNameInAppVersion deleteBundleNameInAppVersion(*connection_);
    deleteBundleNameInAppVersion.SetBundleName(bundleName);
    return deleteBundleNameInAppVersion.Execute() == SqliteStmtResultCode::DONE;
}

bool CompConfigStorage::DeleteBundleNameInProcessedConfig(const std::string& bundleName)
{
    if (!VerifyConstructionSuccessful()) {
        return false;
    }
    DeleteFromTableProcessedConfig deleteFromTableProcessedConfig(*connection_);
    deleteFromTableProcessedConfig.SetBundleName(bundleName);
    return deleteFromTableProcessedConfig.Execute() == SqliteStmtResultCode::DONE;
}


bool CompConfigStorage::InsertTableAppVersion(const TableAppVersionRow& row)
{
    if (!VerifyConstructionSuccessful()) {
        return false;
    }
    InsertAppVersion insertAppVersion(*connection_);
    insertAppVersion.SetTableAppVersionRow(row);
    return insertAppVersion.Execute() == SqliteStmtResultCode::DONE;
}

bool CompConfigStorage::InsertTableProcessedConfig(
    const std::string& bundleName, const std::vector<TableProcessedConfigPartialRow>& tableProcessedConfigPartialRows)
{
    if (!VerifyConstructionSuccessful()) {
        return false;
    }
    InsertProcessedConfig insertProcessedConfig(*connection_);
    insertProcessedConfig.SetBundleName(bundleName);
    insertProcessedConfig.SetTableProcessedConfigPartialRow(tableProcessedConfigPartialRows);
    return insertProcessedConfig.Execute() == SqliteStmtResultCode::DONE;
}

bool CompConfigStorage::BeginTransaction()
{
    if (!VerifyConstructionSuccessful()) {
        return false;
    }
    int resultCode = sqlite3_exec(connection_->GetDb().get(), "BEGIN IMMEDIATE;", nullptr, nullptr, nullptr);
    if (resultCode != SQLITE_OK) {
        MDC_LOGE_REPORT("BEGIN IMMEDIATE failed, errcode %{public}d", resultCode);
        return false;
    }
    return true;
}

bool CompConfigStorage::CommitTransaction()
{
    if (!VerifyConstructionSuccessful()) {
        return false;
    }
    int resultCode = sqlite3_exec(connection_->GetDb().get(), "COMMIT;", nullptr, nullptr, nullptr);
    if (resultCode != SQLITE_OK) {
        MDC_LOGE_REPORT("COMMIT failed, errcode %{public}d", resultCode);
        return false;
    }
    return true;
}

bool CompConfigStorage::RollbackTransaction()
{
    if (!VerifyConstructionSuccessful()) {
        return false;
    }
    int resultCode = sqlite3_exec(connection_->GetDb().get(), "ROLLBACK;", nullptr, nullptr, nullptr);
    if (resultCode != SQLITE_OK) {
        MDC_LOGE_REPORT("ROLLBACK failed, errcode %{public}d", resultCode);
        return false;
    }
    return true;
}

TransactionGuard::TransactionGuard(std::shared_ptr<CompConfigStorage> storage) : storage_(storage)
{
    if (!storage_) {
        MDC_LOGE_REPORT("Failed to begin a transaction because storage=nullptr");
        beginSuccess_ = false;
        return;
    }
    beginSuccess_ = storage_->BeginTransaction();
}

TransactionGuard::~TransactionGuard()
{
    if (!beginSuccess_) {
        MDC_LOGE_REPORT("Didn't commit because the transaction didn't begin successfully");
        return;
    }
    if (committed_) {
        MDC_LOGD("No need to rollback the transaction because it was already committed");
        return;
    }
    if (storage_->RollbackTransaction()) {
        MDC_LOGD("Rollback the transaction successful");
    } else {
        MDC_LOGE_REPORT("Rollback the transaction because something wrong happened to the database");
    }
}

void TransactionGuard::Commit()
{
    if (!beginSuccess_) {
        MDC_LOGE_REPORT("Didn't commit because the transaction never began");
        return;
    }
    committed_ = storage_->CommitTransaction();
    if (committed_) {
        MDC_LOGD("CommitTransaction finished");
    } else {
        MDC_LOGE_REPORT("CommitTransaction failed");
    }
}

std::shared_ptr<sqlite3> CompConfigStorage::GetDb()
{
    if (!VerifyConstructionSuccessful()) {
        return nullptr;
    }
    return connection_->GetDb();
}

} // CompConfigService
} // OHOS
