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

#include "rdb_helper.h"
#include "rdb_store_config.h"
#include "rdb_predicates.h"

#include "merge_config_common.h"

#include "comp_config_service_common.h"

#include "storage_constants.h"
#include <fcntl.h>
#include <unistd.h>
#include <chrono>
#include <filesystem>
#include <memory>
#include <thread>
#include <vector>
#include <map>
#include "cJSON.h"
#include "log_util.h"
#include "service_error_info.h"
#include "json_utils.h"

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#include "mock_rdb_store.h"
#endif

namespace OHOS {
namespace CompConfigService {

namespace {

constexpr int32_t RDB_OPEN_RETRY_TIMES = 5;
constexpr int32_t RDB_OPEN_RETRY_SLEEP_MS = 200;
constexpr int32_t RDB_WRITE_RETRY_TIMES = 5;
constexpr int32_t RDB_WRITE_RETRY_SLEEP_MS = 100;

// Returns true only when the operation failed with an error that may recover after a
// delayed retry. NativeRdb::E_BASE is 27394048, so the native codes below are the
// 27394xxx values.
bool ShouldRetryRdbError(int errCode)
{
    if (errCode == NativeRdb::E_OK) {
        return false;
    }
    switch (errCode) {
        case NativeRdb::E_DATABASE_BUSY:    // 27394082
        case NativeRdb::E_SQLITE_BUSY:      // 27394108
        case NativeRdb::E_SQLITE_LOCKED:    // 27394109
        case NativeRdb::E_SQLITE_NOMEM:     // 27394110
        case NativeRdb::E_SQLITE_IOERR:     // 27394112
        case NativeRdb::E_SQLITE_FULL:      // 27394100
            return true;
        default:
            return false;
    }
}

int GetRdbErrCode(int errCode)
{
    return errCode;
}

template <typename T>
int GetRdbErrCode(const std::pair<int, T> &result)
{
    return result.first;
}

template <typename Operation>
auto ExecuteRdbWithRetry(Operation &&operation, int32_t retryTimes, int32_t sleepMs) -> decltype(operation())
{
    auto result = operation();
    for (int32_t retryIdx = 0; retryIdx < retryTimes && ShouldRetryRdbError(GetRdbErrCode(result)); ++retryIdx) {
        MDC_LOGW("RDB operation failed with retryable errCode %{public}d, retry %{public}d",
            GetRdbErrCode(result), retryIdx + 1);
        std::this_thread::sleep_for(std::chrono::milliseconds(sleepMs));
        result = operation();
    }
    return result;
}

template <typename Operation>
auto OpenRdbWithRetry(Operation &&operation) -> decltype(operation())
{
    return ExecuteRdbWithRetry(operation, RDB_OPEN_RETRY_TIMES, RDB_OPEN_RETRY_SLEEP_MS);
}

template <typename Operation>
auto WriteRdbWithRetry(Operation &&operation) -> decltype(operation())
{
    return ExecuteRdbWithRetry(operation, RDB_WRITE_RETRY_TIMES, RDB_WRITE_RETRY_SLEEP_MS);
}

} // namespace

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

    NativeRdb::RdbStoreConfig rdbStoreConfig{dbPath};
    CompConfigStorage::ConfigureRdbStoreConfig(rdbStoreConfig);
    CompConfigRdbOpenCallback rdbOpenCallback;

    std::shared_ptr<NativeRdb::RdbStore> store;
    int errCode = NativeRdb::E_OK;
#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
    store = g_rdbStoreFactory ?
        g_rdbStoreFactory(rdbStoreConfig, errCode) :
        NativeRdb::RdbHelper::GetRdbStore(rdbStoreConfig, VERSION_NOT_CHANGE, rdbOpenCallback, errCode);
#else
    store = NativeRdb::RdbHelper::GetRdbStore(rdbStoreConfig, VERSION_NOT_CHANGE, rdbOpenCallback, errCode);
#endif
    if (errCode != NativeRdb::E_OK || !store) {
        MDC_LOGE("DB VERIFY FAILED, GetRdbStore errcode: %{public}d", errCode);
        return false;
    }

    auto resultSet = store->QuerySql(SQL_PRAGMA_INTEGRITY_CHECK);
    if (resultSet == nullptr) {
        MDC_LOGE("DB VERIFY FAILED, QuerySql returned nullptr");
        return false;
    }

    std::string result;
    if (resultSet->GoToFirstRow() == NativeRdb::E_OK) {
        resultSet->GetString(COL_IDX_PRAGMA_RESULT, result);
    }
    resultSet->Close();
    resultSet = nullptr;
    store = nullptr;

    if (result == "ok") {
        MDC_LOGD("DB CHECK FINISHED");
        return true;
    }
    MDC_LOGE("DB CHECK FAILED, reason: %{public}s", result.c_str());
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
#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
    if (g_forceClearRdbStoreAfterCreate) {
        rdbStore_ = nullptr;
    }
#endif
    if (!IsConstructionSuccessful() || !rdbStore_) {
        MDC_LOGE_REPORT("CompConfigStorage construction failed, isSuccessful=%{public}d, rdbStore_=%{public}d",
            IsConstructionSuccessful(), rdbStore_ != nullptr);
        return;
    }
    shouldInitTables_ = !CheckTablesExist();
    MDC_LOGI("Tables are newly created: %{public}d", shouldInitTables_);
    if (shouldInitTables_) {
        int errCodeAppVersion = WriteRdbWithRetry([this]() {
            return rdbStore_->ExecuteSql(SQL_CREATE_APP_VERSION_TABLE);
        });
        int errCodeRawSystemConfig = WriteRdbWithRetry([this]() {
            return rdbStore_->ExecuteSql(SQL_CREATE_RAW_SYSTEM_CONFIG_TABLE);
        });
        int errCodeProcessedConfig = WriteRdbWithRetry([this]() {
            return rdbStore_->ExecuteSql(SQL_CREATE_PROCESSED_CONFIG_TABLE);
        });
        isConstructionSuccessful_ = (errCodeAppVersion == NativeRdb::E_OK) &&
            (errCodeRawSystemConfig == NativeRdb::E_OK) &&
            (errCodeProcessedConfig == NativeRdb::E_OK);
        if (!isConstructionSuccessful_) {
            MDC_LOGE_REPORT("Failed to create tables, errCode: %{public}d, %{public}d, %{public}d",
                errCodeAppVersion, errCodeRawSystemConfig, errCodeProcessedConfig);
        }
    }
}

void CompConfigStorage::ConfigureRdbStoreConfig(NativeRdb::RdbStoreConfig& rdbStoreConfig)
{
    rdbStoreConfig.SetBundleName(PROCESS_NAME);
    rdbStoreConfig.SetArea(RDB_AREA_EL1);
    rdbStoreConfig.SetSecurityLevel(NativeRdb::SecurityLevel::S1);
    rdbStoreConfig.SetSilentAccessible(true);
}

bool CompConfigStorage::CreateDatabaseIfNotExist(const std::string& dbPath)
{
    NativeRdb::RdbStoreConfig rdbStoreConfig{dbPath};
    ConfigureRdbStoreConfig(rdbStoreConfig);
    CompConfigRdbOpenCallback rdbOpenCallback;

    int errCode = NativeRdb::E_OK;
    OpenRdbWithRetry([&]() {
        errCode = NativeRdb::E_OK;
#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
        rdbStore_ = g_rdbStoreFactory ?
            g_rdbStoreFactory(rdbStoreConfig, errCode) :
            NativeRdb::RdbHelper::GetRdbStore(rdbStoreConfig, VERSION_NOT_CHANGE, rdbOpenCallback, errCode);
#else
        rdbStore_ = NativeRdb::RdbHelper::GetRdbStore(rdbStoreConfig, VERSION_NOT_CHANGE, rdbOpenCallback, errCode);
#endif
        return errCode;
    });
    if (errCode != NativeRdb::E_OK || !rdbStore_) {
        MDC_LOGE_REPORT("GetRdbStore failed, errCode=%{public}d", errCode);
        return false;
    }
    MDC_LOGD("successful");
    return true;
}

bool CompConfigStorage::CheckSingleTableExist(const std::string& sql)
{
    auto resultSet = rdbStore_->QuerySql(sql);
    if (resultSet == nullptr) {
        return false;
    }
    int count = 0;
    bool exist = false;
    if (resultSet->GoToFirstRow() == NativeRdb::E_OK) {
        resultSet->GetInt(0, count);
        exist = count > 0;
    }
    resultSet->Close();
    return exist;
}

bool CompConfigStorage::CheckTablesExist()
{
    if (!rdbStore_) {
        return false;
    }
    if (!CheckSingleTableExist(SQL_CHECK_APP_VERSION_TABLE_EXIST) ||
        !CheckSingleTableExist(SQL_CHECK_RAW_SYSTEM_CONFIG_TABLE_EXIST) ||
        !CheckSingleTableExist(SQL_CHECK_PROCESSED_CONFIG_TABLE_EXIST)) {
        return false;
    }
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

/**
 * @brief 批量插入处理后的配置数据
 * @note 需要外层保证事务原子性（使用TransactionGuard）
 * @param configs 配置数据向量
 * @return OK 成功
 * @return INVALID_PARAM rdbStore_未初始化
 * @return DB_INSERT_FAILED 插入失败
 */
CompConfigServiceStatus CompConfigStorage::BatchInsertProcessedConfig(const std::vector<ProcessedConfigData> &configs)
{
    if (configs.empty()) {
        MDC_LOGI("No configs to insert");
        return CompConfigServiceStatus::OK;
    }
    if (!rdbStore_) {
        MDC_LOGE_REPORT("rdbStore_ is nullptr");
        return CompConfigServiceStatus::INVALID_PARAM;
    }
    std::vector<NativeRdb::ValuesBucket> valuesBuckets;
    for (const auto &config : configs) {
        NativeRdb::ValuesBucket valuesBucket;
        valuesBucket.PutString(COL_BUNDLENAME_NAME, config.bundleName);
        valuesBucket.PutInt(COL_APPVISIBLE_NAME, config.isAppSpaceVisible ?
            SQLITE_BOOLEAN_TRUE : SQLITE_BOOLEAN_FALSE);
        valuesBucket.PutString(COL_KEYNAME_NAME, config.keyName);
        valuesBucket.PutString(COL_VALUE_NAME, config.value);
        valuesBuckets.push_back(valuesBucket);
    }
    auto [errCode, affectedRows] = WriteRdbWithRetry([this, &valuesBuckets]() {
        return rdbStore_->BatchInsert(TABLE_PROCESSED_CONFIG, valuesBuckets,
            NativeRdb::ConflictResolution::ON_CONFLICT_REPLACE);
    });
    if (errCode != NativeRdb::E_OK) {
        MDC_LOGE_REPORT("Failed to batch insert processed configs, errCode=%{public}d, inputSize=%{public}zu",
            errCode, configs.size());
        return CompConfigServiceStatus::DB_INSERT_FAILED;
    }
    MDC_LOGI("BatchInsert processed configs succ, size=%{public}zu, insertNum=%{public}lld",
        configs.size(), static_cast<long long>(affectedRows));
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigStorage::ClearProcessedConfigTable()
{
    if (!rdbStore_) {
        MDC_LOGE_REPORT("rdbStore_ is nullptr");
        return CompConfigServiceStatus::INVALID_PARAM;
    }
    int errCode = WriteRdbWithRetry([this]() {
        return rdbStore_->ExecuteSql(SQL_DELETE_ALL_PROCESSED_CONFIG);
    });
    if (errCode != NativeRdb::E_OK) {
        MDC_LOGE_REPORT("Failed to clear processed config table, errCode=%{public}d", errCode);
        return CompConfigServiceStatus::DB_ERROR;
    }
    MDC_LOGI("Cleared t_processed_config table successfully");
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigStorage::ClearAppVersionTable()
{
    if (!rdbStore_) {
        MDC_LOGE_REPORT("rdbStore_ is nullptr");
        return CompConfigServiceStatus::INVALID_PARAM;
    }
    int errCode = WriteRdbWithRetry([this]() {
        return rdbStore_->ExecuteSql(SQL_DELETE_ALL_APP_VERSION);
    });
    if (errCode != NativeRdb::E_OK) {
        MDC_LOGE_REPORT("Failed to clear t_app_version table, errCode=%{public}d", errCode);
        return CompConfigServiceStatus::DB_ERROR;
    }
    MDC_LOGI("Cleared t_app_version table");
    return CompConfigServiceStatus::OK;
}

/**
 * @brief 批量插入或更新应用版本数据
 * @note 需要外层保证事务原子性（使用TransactionGuard）
 * @param versions 版本数据向量
 * @return OK 成功
 * @return INVALID_PARAM rdbStore_未初始化
 * @return DB_INSERT_FAILED 插入失败
 */
CompConfigServiceStatus CompConfigStorage::BatchInsertOrUpdateAppVersion(
    const std::vector<AppVersionData> &versions)
{
    if (versions.empty()) {
        MDC_LOGI("No app versions to insert or update");
        return CompConfigServiceStatus::OK;
    }
    if (!rdbStore_) {
        MDC_LOGE_REPORT("rdbStore_ is nullptr");
        return CompConfigServiceStatus::INVALID_PARAM;
    }
    std::vector<NativeRdb::ValuesBucket> valuesBuckets;
    for (const auto &version : versions) {
        NativeRdb::ValuesBucket valuesBucket;
        valuesBucket.PutString(COL_BUNDLENAME_NAME, version.bundleName);
        valuesBucket.PutInt(COL_VERSION_CODE, version.versionCode);
        valuesBucket.PutInt(COL_HAS_PROFILE_OVERRIDE, version.hasProfileOverride ?
            SQLITE_BOOLEAN_TRUE : SQLITE_BOOLEAN_FALSE);
        valuesBuckets.push_back(valuesBucket);
    }
    auto [errCode, affectedRows] = WriteRdbWithRetry([this, &valuesBuckets]() {
        return rdbStore_->BatchInsert(TABLE_APP_VERSION, valuesBuckets,
            NativeRdb::ConflictResolution::ON_CONFLICT_REPLACE);
    });
    if (errCode != NativeRdb::E_OK) {
        MDC_LOGE_REPORT("Failed to batch insert or update app versions, errCode=%{public}d, inputSize=%{public}zu",
            errCode, versions.size());
        return CompConfigServiceStatus::DB_INSERT_FAILED;
    }
    MDC_LOGI("BatchInsert app versions succ, size=%{public}zu, insertNum=%{public}lld",
        versions.size(), static_cast<long long>(affectedRows));
    return CompConfigServiceStatus::OK;
}

bool CompConfigStorage::BeginTransaction()
{
    if (!VerifyConstructionSuccessful()) {
        return false;
    }
    if (!rdbStore_) {
        MDC_LOGE_REPORT("BeginTransaction failed: rdbStore_ is nullptr");
        return false;
    }
    // BeginTransaction is safe to retry: on failure RdbStoreImpl neither pushes the transaction
    // stack nor marks in-transaction, so the transaction was not started.
    int resultCode = WriteRdbWithRetry([this]() {
        return rdbStore_->BeginTransaction();
    });
    if (resultCode != NativeRdb::E_OK) {
        MDC_LOGE_REPORT("BeginTransaction failed, errcode %{public}d", resultCode);
        return false;
    }
    return true;
}

bool CompConfigStorage::CommitTransaction()
{
    if (!VerifyConstructionSuccessful()) {
        return false;
    }
    if (!rdbStore_) {
        MDC_LOGE_REPORT("CommitTransaction failed: rdbStore_ is nullptr");
        return false;
    }
    // Commit must not be retried: a failed COMMIT may already have been persisted, and a retry
    // would then hit "no active transaction" while the caller wrongly believes it failed.
    int resultCode = rdbStore_->Commit();
    if (resultCode != NativeRdb::E_OK) {
        MDC_LOGE_REPORT("Commit failed, errcode %{public}d", resultCode);
        return false;
    }
    return true;
}

bool CompConfigStorage::RollbackTransaction()
{
    if (!VerifyConstructionSuccessful()) {
        return false;
    }
    if (!rdbStore_) {
        MDC_LOGE_REPORT("RollbackTransaction failed: rdbStore_ is nullptr");
        return false;
    }
    // RollBack must not be retried: RdbStoreImpl pops the transaction stack before executing
    // ROLLBACK, so a retry sees an empty stack and masks the original error.
    int resultCode = rdbStore_->RollBack();
    if (resultCode != NativeRdb::E_OK) {
        MDC_LOGE_REPORT("Rollback failed, errcode %{public}d", resultCode);
        return false;
    }
    return true;
}

/**
 * @brief 根据bundleName查询应用版本信息
 * @param bundleName 包名
 * @param version 输出参数，查询到的版本信息
 * @return OK 成功找到
 * @return INVALID_PARAM rdbStore_未初始化
 * @return NOT_FOUND 未找到
 * @return DB_ERROR 查询失败
 */
CompConfigServiceStatus CompConfigStorage::GetAppVersionByBundle(const std::string &bundleName,
    AppVersionData &version)
{
    if (!rdbStore_) {
        MDC_LOGE_REPORT("rdbStore_ is nullptr");
        return CompConfigServiceStatus::INVALID_PARAM;
    }
    NativeRdb::RdbPredicates predicates(TABLE_APP_VERSION);
    predicates.EqualTo(COL_BUNDLENAME_NAME, bundleName);
    std::vector<std::string> columns = {COL_BUNDLENAME_NAME, COL_VERSION_CODE, COL_HAS_PROFILE_OVERRIDE};
    auto resultSet = rdbStore_->Query(predicates, columns);
    if (resultSet == nullptr) {
        MDC_LOGE_REPORT("Query returned nullptr");
        return CompConfigServiceStatus::DB_ERROR;
    }
    if (resultSet->GoToFirstRow() == NativeRdb::E_OK) {
        resultSet->GetString(COL_IDX_BUNDLE_NAME, version.bundleName);
        resultSet->GetInt(COL_IDX_VERSION_CODE, version.versionCode);
        int hasProfileOverride = 0;
        resultSet->GetInt(COL_IDX_HAS_PROFILE_OVERRIDE, hasProfileOverride);
        version.hasProfileOverride = (hasProfileOverride == SQLITE_BOOLEAN_TRUE);
        resultSet->Close();
        MDC_LOGI("Found app version for bundle: %{public}s, version_code: %{public}d", version.bundleName.c_str(),
                 version.versionCode);
        return CompConfigServiceStatus::OK;
    }
    resultSet->Close();
    MDC_LOGI("No app version found for bundle: %{public}s", bundleName.c_str());
    return CompConfigServiceStatus::NOT_FOUND;
}

/**
 * @brief 查询所有应用版本信息
 * @param versions 输出参数，查询到的所有版本信息
 * @return OK 成功
 * @return INVALID_PARAM rdbStore_未初始化
 * @return DB_ERROR 查询失败
 */
CompConfigServiceStatus CompConfigStorage::GetAllAppVersion(std::vector<AppVersionData> &versions)
{
    if (!rdbStore_) {
        MDC_LOGE_REPORT("rdbStore_ is nullptr");
        return CompConfigServiceStatus::INVALID_PARAM;
    }
    NativeRdb::RdbPredicates predicates(TABLE_APP_VERSION);
    std::vector<std::string> columns = {COL_BUNDLENAME_NAME, COL_VERSION_CODE, COL_HAS_PROFILE_OVERRIDE};
    auto resultSet = rdbStore_->Query(predicates, columns);
    if (resultSet == nullptr) {
        MDC_LOGE_REPORT("Query returned nullptr");
        return CompConfigServiceStatus::DB_ERROR;
    }
    while (resultSet->GoToNextRow() == NativeRdb::E_OK) {
        AppVersionData version;
        resultSet->GetString(COL_IDX_BUNDLE_NAME, version.bundleName);
        resultSet->GetInt(COL_IDX_VERSION_CODE, version.versionCode);
        int hasProfileOverride = 0;
        resultSet->GetInt(COL_IDX_HAS_PROFILE_OVERRIDE, hasProfileOverride);
        version.hasProfileOverride = (hasProfileOverride == SQLITE_BOOLEAN_TRUE);
        versions.push_back(std::move(version));
    }
    resultSet->Close();
    MDC_LOGI("Retrieved all app versions successfully, count: %{public}zu", versions.size());
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigStorage::DeleteAppVersionByBundle(const std::string &bundleName)
{
    if (!rdbStore_) {
        MDC_LOGE_REPORT("rdbStore_ is nullptr");
        return CompConfigServiceStatus::INVALID_PARAM;
    }
    NativeRdb::RdbPredicates predicates(TABLE_APP_VERSION);
    predicates.EqualTo(COL_BUNDLENAME_NAME, bundleName);
    auto [errCode, results] = WriteRdbWithRetry([this, &predicates]() {
        return rdbStore_->Delete(predicates);
    });
    if (errCode != NativeRdb::E_OK || results.changed < 0) {
        MDC_LOGE_REPORT("Failed to delete app version, errCode=%{public}d, changed=%{public}d",
            errCode, results.changed);
        return CompConfigServiceStatus::DB_DELETE_FAILED;
    }
    MDC_LOGI("Deleted app version successfully for bundle: %{public}s, rows=%{public}d",
        bundleName.c_str(), results.changed);
    return CompConfigServiceStatus::OK;
}

/**
 * @brief 批量删除应用版本信息
 * @note 需要外层保证事务原子性（使用TransactionGuard）
 * @param bundleNames 要删除的bundleName列表
 * @return OK 成功
 * @return INVALID_PARAM rdbStore_未初始化
 * @return DB_DELETE_FAILED 删除失败
 */
CompConfigServiceStatus CompConfigStorage::BatchDeleteAppVersionByBundles(
    const std::vector<std::string> &bundleNames)
{
    if (bundleNames.empty()) {
        MDC_LOGI("No bundle names provided for deletion");
        return CompConfigServiceStatus::OK;
    }
    if (!rdbStore_) {
        MDC_LOGE_REPORT("rdbStore_ is nullptr");
        return CompConfigServiceStatus::INVALID_PARAM;
    }
    NativeRdb::RdbPredicates predicates(TABLE_APP_VERSION);
    predicates.In(COL_BUNDLENAME_NAME, bundleNames);
    auto [errCode, results] = WriteRdbWithRetry([this, &predicates]() {
        return rdbStore_->Delete(predicates);
    });
    if (errCode != NativeRdb::E_OK || results.changed < 0) {
        MDC_LOGE_REPORT("Failed to delete app versions, errCode=%{public}d, changed=%{public}d",
            errCode, results.changed);
        return CompConfigServiceStatus::DB_DELETE_FAILED;
    }
    MDC_LOGI("Deleted app versions for %{public}zu bundles, rows=%{public}d", bundleNames.size(), results.changed);
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigStorage::GetRawSystemConfigByBundle(const std::string &bundleName,
    std::vector<RawSystemConfigData> &configs)
{
    std::vector<std::string> bundleNames = { bundleName };
    std::map<std::string, std::vector<RawSystemConfigData>> configsMap;
    auto status = BatchGetRawSystemConfigByBundles(bundleNames, configsMap);
    if (status == CompConfigServiceStatus::OK && !configsMap.empty()) {
        configs = configsMap.begin()->second;
    }
    return status == CompConfigServiceStatus::OK && configs.empty() ? CompConfigServiceStatus::NOT_FOUND : status;
}

/**
 * @brief 批量根据bundleName查询原始系统配置
 * @param bundleNames 包名列表
 * @param configsMap 输出参数，查询到的配置映射表（key为bundleName）
 * @return OK 成功
 * @return INVALID_PARAM rdbStore_未初始化
 * @return DB_ERROR 查询失败
 */
CompConfigServiceStatus CompConfigStorage::BatchGetRawSystemConfigByBundles(
    const std::vector<std::string> &bundleNames, std::map<std::string, std::vector<RawSystemConfigData>> &configsMap)
{
    if (bundleNames.empty()) {
        return CompConfigServiceStatus::OK;
    }
    if (!rdbStore_) {
        MDC_LOGE_REPORT("rdbStore_ is nullptr");
        return CompConfigServiceStatus::INVALID_PARAM;
    }
    NativeRdb::RdbPredicates predicates(TABLE_RAW_SYSTEM_CONFIG);
    predicates.In(COL_BUNDLENAME_NAME, bundleNames);
    std::vector<std::string> columns = {COL_BUNDLENAME_NAME, COL_VALUE_NAME};
    auto resultSet = rdbStore_->Query(predicates, columns);
    if (resultSet == nullptr) {
        MDC_LOGE_REPORT("Query returned nullptr");
        return CompConfigServiceStatus::DB_ERROR;
    }
    int32_t rowCount = 0;
    int32_t err;
    while ((err = resultSet->GoToNextRow()) == NativeRdb::E_OK) {
        RawSystemConfigData config;
        resultSet->GetString(COL_IDX_BUNDLE_NAME, config.bundleName);
        resultSet->GetString(COL_IDX_VALUE, config.value);
        configsMap[config.bundleName].push_back(config);
        rowCount++;
    }
    if (err != NativeRdb::E_NO_MORE_ROWS && err != NativeRdb::E_ROW_OUT_RANGE) {
        MDC_LOGE_REPORT("GoToNextRow returned %{public}d after %{public}d rows", err, rowCount);
        resultSet->Close();
        return CompConfigServiceStatus::DB_ERROR;
    }
    resultSet->Close();
    return CompConfigServiceStatus::OK;
}

/**
 * @brief 批量插入原始系统配置数据
 * @note 需要外层保证事务原子性（使用TransactionGuard）
 * @param configs 配置数据向量
 * @return OK 成功
 * @return INVALID_PARAM rdbStore_未初始化
 * @return DB_INSERT_FAILED 插入失败
 */
CompConfigServiceStatus CompConfigStorage::BatchInsertRawSystemConfig(
    const std::vector<RawSystemConfigData> &configs)
{
    if (configs.empty()) {
        return CompConfigServiceStatus::OK;
    }
    if (!rdbStore_) {
        MDC_LOGE_REPORT("rdbStore_ is nullptr");
        return CompConfigServiceStatus::INVALID_PARAM;
    }
    std::vector<NativeRdb::ValuesBucket> valuesBuckets;
    for (const auto &config : configs) {
        NativeRdb::ValuesBucket valuesBucket;
        valuesBucket.PutString(COL_BUNDLENAME_NAME, config.bundleName);
        valuesBucket.PutString(COL_VALUE_NAME, config.value);
        valuesBuckets.push_back(valuesBucket);
    }
    auto [errCode, affectedRows] = WriteRdbWithRetry([this, &valuesBuckets]() {
        return rdbStore_->BatchInsert(TABLE_RAW_SYSTEM_CONFIG, valuesBuckets,
            NativeRdb::ConflictResolution::ON_CONFLICT_REPLACE);
    });
    if (errCode != NativeRdb::E_OK) {
        MDC_LOGE_REPORT("Failed to batch insert raw system configs, errCode=%{public}d, inputSize=%{public}zu",
            errCode, configs.size());
        return CompConfigServiceStatus::DB_INSERT_FAILED;
    }
    MDC_LOGI("BatchInsert raw system configs succ, size=%{public}zu, insertNum=%{public}lld",
        configs.size(), static_cast<long long>(affectedRows));
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigStorage::ClearRawSystemConfigTable()
{
    if (!rdbStore_) {
        MDC_LOGE_REPORT("rdbStore_ is nullptr");
        return CompConfigServiceStatus::INVALID_PARAM;
    }
    int errCode = WriteRdbWithRetry([this]() {
        return rdbStore_->ExecuteSql(SQL_DELETE_ALL_RAW_SYSTEM_CONFIG);
    });
    if (errCode != NativeRdb::E_OK) {
        MDC_LOGE_REPORT("Failed to clear t_raw_system_config table, errCode=%{public}d", errCode);
        return CompConfigServiceStatus::DB_ERROR;
    }
    MDC_LOGI("Cleared t_raw_system_config table successfully");
    return CompConfigServiceStatus::OK;
}

/**
 * @brief 批量删除处理后的配置数据
 * @note 需要外层保证事务原子性（使用TransactionGuard）
 * @param bundleNames 要删除的bundleName列表
 * @return OK 成功
 * @return INVALID_PARAM rdbStore_未初始化
 * @return DB_ERROR 删除失败
 */
CompConfigServiceStatus CompConfigStorage::BatchDeleteProcessedConfigByBundles(
    const std::vector<std::string> &bundleNames)
{
    if (bundleNames.empty()) {
        MDC_LOGI("No bundle names provided for processed config deletion");
        return CompConfigServiceStatus::OK;
    }
    if (!rdbStore_) {
        MDC_LOGE_REPORT("rdbStore_ is nullptr");
        return CompConfigServiceStatus::INVALID_PARAM;
    }
    NativeRdb::RdbPredicates predicates(TABLE_PROCESSED_CONFIG);
    predicates.In(COL_BUNDLENAME_NAME, bundleNames);
    auto [errCode, results] = WriteRdbWithRetry([this, &predicates]() {
        return rdbStore_->Delete(predicates);
    });
    if (errCode != NativeRdb::E_OK || results.changed < 0) {
        MDC_LOGE_REPORT("Failed to delete processed configs, errCode=%{public}d, changed=%{public}d",
            errCode, results.changed);
        return CompConfigServiceStatus::DB_ERROR;
    }
    MDC_LOGI("Deleted processed configs for %{public}zu bundles, rows=%{public}d",
        bundleNames.size(), results.changed);
    return CompConfigServiceStatus::OK;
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

} // CompConfigService
} // OHOS
