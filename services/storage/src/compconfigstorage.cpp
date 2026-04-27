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

#include <memory>
#include "log_util.h"
#include "compconfigstorage.h"
#include "service_error_info.h"
#include <filesystem>
#include <vector>
#include "cJSON.h"
namespace OHOS {
namespace CompConfigDataStorage {
using namespace OHOS::CompConfigCommon;
using CompConfigServiceStatus = OHOS::CompConfigService::CompConfigServiceStatus;

constexpr int32_t SQLITE_TEXT_LENGTH_NULL_TERMINATED = -1;

constexpr int32_t SQL_PARAM_INDEX_FIRST = 1;
constexpr int32_t SQL_PARAM_INDEX_SECOND = 2;
constexpr int32_t SQL_PARAM_INDEX_THIRD = 3;
constexpr int32_t SQL_PARAM_INDEX_FOURTH = 4;

constexpr int32_t SQLITE_BOOLEAN_TRUE = 1;
constexpr int32_t SQLITE_BOOLEAN_FALSE = 0;

std::shared_ptr<sqlite3> CompConfigDataStorage::sharedDB_ = nullptr;
std::mutex CompConfigDataStorage::dbMutex_;

const std::string CompConfigDataStorage::CREATE_PROCESSED_CONFIG_TABLE_SQL =
    "CREATE TABLE IF NOT EXISTS ProcessedConfig ("
    "bundle_name TEXT NOT NULL,"
    "is_app_space_visible INTEGER NOT NULL,"
    "key_name TEXT NOT NULL,"
    "value TEXT NOT NULL,"
    "PRIMARY KEY (bundle_name, is_app_space_visible, key_name)"
    ");";

const std::string CompConfigDataStorage::CREATE_RAW_SYSTEM_CONFIG_TABLE_SQL =
    "CREATE TABLE IF NOT EXISTS RawSystemConfig ("
    "bundle_name TEXT PRIMARY KEY,"
    "value TEXT NOT NULL"
    ");";

const std::string CompConfigDataStorage::CREATE_APP_VERSION_TABLE_SQL = "CREATE TABLE IF NOT EXISTS AppVersion ("
    "bundle_name TEXT PRIMARY KEY,"
    "version TEXT NOT NULL,"
    "has_profile_override BOOLEAN NOT NULL DEFAULT FALSE"
    ");";

CompConfigDataStorage::CompConfigDataStorage() {}

static std::string Join(const std::vector<std::string> &items, const std::string &delimiter)
{
    if (items.empty()) {
        return "";
    }
    std::string result = items[0];
    for (size_t i = 1; i < items.size(); ++i) {
        result += delimiter + items[i];
    }
    return result;
}

void CompConfigDataStorage::SetSharedDB(std::shared_ptr<sqlite3> db)
{
    std::lock_guard<std::mutex> lock(dbMutex_);
    sharedDB_ = db;
    MDC_LOGI("sharedDB_ set successfully");
}

std::shared_ptr<sqlite3> CompConfigDataStorage::GetSharedDB()
{
    std::lock_guard<std::mutex> lock(dbMutex_);
    if (sharedDB_ == nullptr) {
        MDC_LOGE("sharedDB_ is null");
    } else {
        MDC_LOGI("sharedDB_ retrieved successfully");
    }
    return sharedDB_;
}

void CompConfigDataStorage::ReleaseSharedDB()
{
    std::lock_guard<std::mutex> lock(dbMutex_);
    if (sharedDB_) {
        sqlite3_close(sharedDB_.get());
        sharedDB_.reset();
        MDC_LOGI("ReleaseSharedDB");
    }
}

CompConfigServiceStatus CompConfigDataStorage::initDB(std::shared_ptr<sqlite3> &db)
{
    sqlite3 *rawDb = nullptr;
    int32_t result = sqlite3_open(DATABASE_STORAGE_PATH, &rawDb);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to open database, reason: %{public}s", sqlite3_errmsg(rawDb));
        if (rawDb != nullptr) {
            sqlite3_close(rawDb);
        }
        return CompConfigServiceStatus::DB_INIT_FAILED;
    } else {
        db.reset(rawDb, sqlite3_close);
        MDC_LOGI("Database opened successfully");
        SetSharedDB(db);
    }
    std::filesystem::create_directories(DATABASE_STORAGE_DIR);

    return upgradeDB(db);
}

CompConfigServiceStatus CompConfigDataStorage::upgradeDB(std::shared_ptr<sqlite3> &db)
{
    CompConfigServiceStatus result = CompConfigServiceStatus::OK;

    result = createProcessedConfigTable(db);
    if (result != CompConfigServiceStatus::OK) {
        return result;
    }
    result = createRawSystemConfigTable(db);
    if (result != CompConfigServiceStatus::OK) {
        return result;
    }
    result = createAppVersionTable(db);
    return result;
}

CompConfigServiceStatus CompConfigDataStorage::createProcessedConfigTable(std::shared_ptr<sqlite3> &db)
{
    std::string errorMsg;
    return executeSQL(db, CREATE_PROCESSED_CONFIG_TABLE_SQL, errorMsg);
}

CompConfigServiceStatus CompConfigDataStorage::insertProcessedConfig(std::shared_ptr<sqlite3> &db,
    const ProcessedConfigData &data)
{
    std::string sql = "INSERT OR REPLACE INTO ProcessedConfig (bundle_name, is_app_space_visible, key_name, value) "
        "VALUES (?, ?, ?, ?);";
    sqlite3_stmt *stmt = nullptr;
    int32_t result = sqlite3_prepare_v2(db.get(), sql.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, &stmt, nullptr);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to prepare statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        return CompConfigServiceStatus::DB_ERROR;
    }
    sqlite3_bind_text(stmt, SQL_PARAM_INDEX_FIRST, data.bundle_name.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
        SQLITE_STATIC);
    sqlite3_bind_int(stmt, SQL_PARAM_INDEX_SECOND,
        data.is_app_space_visible ? SQLITE_BOOLEAN_TRUE : SQLITE_BOOLEAN_FALSE);
    sqlite3_bind_text(stmt, SQL_PARAM_INDEX_THIRD, data.key_name.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
        SQLITE_STATIC);
    sqlite3_bind_text(stmt, SQL_PARAM_INDEX_FOURTH, data.value.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
        SQLITE_STATIC);
    result = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (result != SQLITE_DONE) {
        MDC_LOGE("Failed to execute statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        return CompConfigServiceStatus::DB_INSERT_FAILED;
    }
    MDC_LOGI("Inserted processed config successfully for bundle: %{public}s, key: %{public}s", data.bundle_name.c_str(),
        data.key_name.c_str());
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::batchInsertProcessedConfig(std::shared_ptr<sqlite3> &db,
    const std::vector<ProcessedConfigData> &configs)
{
    beginTransaction(db);
    if (configs.empty()) {
        MDC_LOGI("No configs to insert");
        return commitTransaction(db);
    }
    std::string sql =
        "INSERT OR REPLACE INTO ProcessedConfig (bundle_name, is_app_space_visible, key_name, value) VALUES ";
    std::vector<std::string> valuePlaceholders;
    for (size_t i = 0; i < configs.size(); ++i) {
        valuePlaceholders.push_back("(?, ?, ?, ?)");
    }
    sql += Join(valuePlaceholders, ", ");
    sqlite3_stmt *stmt = nullptr;
    int32_t result = sqlite3_prepare_v2(db.get(), sql.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, &stmt, nullptr);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to prepare statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        rollbackTransaction(db);
        return CompConfigServiceStatus::DB_ERROR;
    }
    int paramIndex = SQL_PARAM_INDEX_FIRST;
    for (const auto &config : configs) {
        sqlite3_bind_text(stmt, paramIndex++, config.bundle_name.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
            SQLITE_STATIC);
        sqlite3_bind_int(stmt, paramIndex++, config.is_app_space_visible ? SQLITE_BOOLEAN_TRUE : SQLITE_BOOLEAN_FALSE);
        sqlite3_bind_text(stmt, paramIndex++, config.key_name.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
            SQLITE_STATIC);
        sqlite3_bind_text(stmt, paramIndex++, config.value.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, SQLITE_STATIC);
    }
    result = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (result != SQLITE_DONE) {
        MDC_LOGE("Failed to execute statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        rollbackTransaction(db);
        return CompConfigServiceStatus::DB_INSERT_FAILED;
    }
    MDC_LOGI("Inserted processed configs successfully");
    return commitTransaction(db);
}

CompConfigServiceStatus CompConfigDataStorage::getProcessedConfigByBundle(std::shared_ptr<sqlite3> &db,
    const std::string &bundleName, std::vector<ProcessedConfigData> &configs)
{
    std::string sql =
        "SELECT bundle_name, is_app_space_visible, key_name, value FROM ProcessedConfig WHERE bundle_name = ?";
    sqlite3_stmt *stmt = nullptr;
    int32_t result = sqlite3_prepare_v2(db.get(), sql.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, &stmt, nullptr);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to prepare statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        return CompConfigServiceStatus::DB_ERROR;
    }
    sqlite3_bind_text(stmt, SQL_PARAM_INDEX_FIRST, bundleName.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
        SQLITE_STATIC);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        ProcessedConfigData config;
        config.bundle_name = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        config.is_app_space_visible = sqlite3_column_int(stmt, 1) == SQLITE_BOOLEAN_TRUE;
        config.key_name = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2));
        config.value = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 3));
        configs.push_back(config);
    }
    sqlite3_finalize(stmt);
    return configs.empty() ? CompConfigServiceStatus::NOT_FOUND : CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::createRawSystemConfigTable(std::shared_ptr<sqlite3> &db)
{
    std::string errorMsg;
    return executeSQL(db, CREATE_RAW_SYSTEM_CONFIG_TABLE_SQL, errorMsg);
}

CompConfigServiceStatus CompConfigDataStorage::insertRawSystemConfig(std::shared_ptr<sqlite3> &db,
    const RawSystemConfigData &config)
{
    return mergeRawSystemConfig(db, config);
}

CompConfigServiceStatus CompConfigDataStorage::createAppVersionTable(std::shared_ptr<sqlite3> &db)
{
    std::string errorMsg;
    return executeSQL(db, CREATE_APP_VERSION_TABLE_SQL, errorMsg);
}

CompConfigServiceStatus CompConfigDataStorage::insertAppVersion(std::shared_ptr<sqlite3> &db,
    const AppVersionData &version)
{
    std::string sql =
        "INSERT OR REPLACE INTO AppVersion (bundle_name, version, has_profile_override) VALUES (?, ?, ?);";
    sqlite3_stmt *stmt = nullptr;
    int32_t result = sqlite3_prepare_v2(db.get(), sql.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, &stmt, nullptr);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to prepare statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        return CompConfigServiceStatus::DB_ERROR;
    }
    sqlite3_bind_text(stmt, SQL_PARAM_INDEX_FIRST, version.bundle_name.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
        SQLITE_STATIC);
    sqlite3_bind_text(stmt, SQL_PARAM_INDEX_SECOND, version.version.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
        SQLITE_STATIC);
    sqlite3_bind_int(stmt, SQL_PARAM_INDEX_THIRD,
        version.has_profile_override ? SQLITE_BOOLEAN_TRUE : SQLITE_BOOLEAN_FALSE);
    result = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (result != SQLITE_DONE) {
        MDC_LOGE("Failed to execute statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        return CompConfigServiceStatus::DB_INSERT_FAILED;
    }
    MDC_LOGI("Inserted app version successfully for bundle: %{public}s version: %{public}s",
        version.bundle_name.c_str(), version.version.c_str());
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::batchInsertOrUpdateAppVersion(std::shared_ptr<sqlite3> &db,
    const std::vector<AppVersionData> &versions)
{
    beginTransaction(db);
    if (versions.empty()) {
        MDC_LOGI("No app versions to insert or update");
        return commitTransaction(db);
    }
    std::string sql = "INSERT OR REPLACE INTO AppVersion (bundle_name, version, has_profile_override) VALUES ";
    std::vector<std::string> valuePlaceholders;
    for (size_t i = 0; i < versions.size(); ++i) {
        valuePlaceholders.push_back("(?, ?, ?)");
    }
    sql += Join(valuePlaceholders, ", ");
    sqlite3_stmt *stmt = nullptr;
    int32_t result = sqlite3_prepare_v2(db.get(), sql.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, &stmt, nullptr);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to prepare statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        rollbackTransaction(db);
        return CompConfigServiceStatus::DB_ERROR;
    }
    int paramIndex = SQL_PARAM_INDEX_FIRST;
    for (const auto &version : versions) {
        sqlite3_bind_text(stmt, paramIndex++, version.bundle_name.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
            SQLITE_STATIC);
        sqlite3_bind_text(stmt, paramIndex++, version.version.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
            SQLITE_STATIC);
        sqlite3_bind_int(stmt, paramIndex++, version.has_profile_override ? SQLITE_BOOLEAN_TRUE : SQLITE_BOOLEAN_FALSE);
    }
    result = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (result != SQLITE_DONE) {
        MDC_LOGE("Failed to execute statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        rollbackTransaction(db);
        return CompConfigServiceStatus::DB_INSERT_FAILED;
    }
    MDC_LOGI("Inserted or updated app versions successfully");
    return commitTransaction(db);
}

CompConfigServiceStatus CompConfigDataStorage::executeSQL(std::shared_ptr<sqlite3> &db, const std::string &sql,
    std::string &errorMsg)
{
    char *errMsg = nullptr;
    int32_t result = sqlite3_exec(db.get(), sql.c_str(), nullptr, nullptr, &errMsg);
    if (result != SQLITE_OK) {
        errorMsg = errMsg ? errMsg : "Unknown error";
        MDC_LOGE("Failed to execute SQL, reason: %{public}s", errorMsg.c_str());
        sqlite3_free(errMsg);
        return CompConfigServiceStatus::DB_ERROR;
    }
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::beginTransaction(std::shared_ptr<sqlite3> &db)
{
    if (sqlite3_exec(db.get(), "BEGIN TRANSACTION", nullptr, nullptr, nullptr) != SQLITE_OK) {
        MDC_LOGE("Failed to begin transaction, reason: %{public}s", sqlite3_errmsg(db.get()));
        return CompConfigServiceStatus::DB_ERROR;
    }
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::commitTransaction(std::shared_ptr<sqlite3> &db)
{
    if (sqlite3_exec(db.get(), "COMMIT", nullptr, nullptr, nullptr) != SQLITE_OK) {
        MDC_LOGE("Failed to commit transaction, reason: %{public}s", sqlite3_errmsg(db.get()));
        return CompConfigServiceStatus::DB_ERROR;
    }
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::rollbackTransaction(std::shared_ptr<sqlite3> &db)
{
    if (sqlite3_exec(db.get(), "ROLLBACK", nullptr, nullptr, nullptr) != SQLITE_OK) {
        MDC_LOGE("Failed to rollback transaction, reason: %{public}s", sqlite3_errmsg(db.get()));
        return CompConfigServiceStatus::DB_ERROR;
    }
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::updateAppVersion(std::shared_ptr<sqlite3> &db,
    const AppVersionData &version)
{
    return insertAppVersion(db, version);
}

CompConfigServiceStatus CompConfigDataStorage::getAppVersionByBundle(std::shared_ptr<sqlite3> &db,
    const std::string &bundleName, AppVersionData &version)
{
    std::string sql = "SELECT bundle_name, version, has_profile_override FROM AppVersion WHERE bundle_name = ?;";
    sqlite3_stmt *stmt = nullptr;
    int32_t result = sqlite3_prepare_v2(db.get(), sql.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, &stmt, nullptr);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to prepare statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        return CompConfigServiceStatus::DB_ERROR;
    }
    sqlite3_bind_text(stmt, SQL_PARAM_INDEX_FIRST, bundleName.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
        SQLITE_STATIC);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        version.bundle_name = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        version.version = reinterpret_cast<const char *>(sqlite3_column_text(stmt, SQL_PARAM_INDEX_FIRST));
        version.has_profile_override = sqlite3_column_int(stmt, SQL_PARAM_INDEX_SECOND) == SQLITE_BOOLEAN_TRUE;
        sqlite3_finalize(stmt);
        MDC_LOGI("Found app version for bundle: %{public}s, version: %{public}s", version.bundle_name.c_str(),
            version.version.c_str());
        return CompConfigServiceStatus::OK;
    } else {
        MDC_LOGI("No app version found for bundle: %{public}s", bundleName.c_str());
        sqlite3_finalize(stmt);
        return CompConfigServiceStatus::NOT_FOUND;
    }
}

CompConfigServiceStatus CompConfigDataStorage::getAllAppVersion(std::shared_ptr<sqlite3> &db,
    std::vector<AppVersionData> &versions)
{
    std::string sql = "SELECT bundle_name, version, has_profile_override FROM AppVersion ORDER BY bundle_name;";
    sqlite3_stmt *stmt = nullptr;
    int32_t result = sqlite3_prepare_v2(db.get(), sql.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, &stmt, nullptr);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to prepare statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        return CompConfigServiceStatus::DB_ERROR;
    }
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        AppVersionData version;
        version.bundle_name = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        version.version = reinterpret_cast<const char *>(sqlite3_column_text(stmt, SQL_PARAM_INDEX_FIRST));
        version.has_profile_override = sqlite3_column_int(stmt, SQL_PARAM_INDEX_SECOND) == SQLITE_BOOLEAN_TRUE;
        versions.push_back(std::move(version));
    }
    sqlite3_finalize(stmt);
    MDC_LOGI("Retrieved all app versions successfully, count: %{public}zu", versions.size());
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::deleteAppVersionByBundle(std::shared_ptr<sqlite3> &db,
    const std::string &bundleName)
{
    std::string sql = "DELETE FROM AppVersion WHERE bundle_name = ?;";
    sqlite3_stmt *stmt = nullptr;
    int32_t result = sqlite3_prepare_v2(db.get(), sql.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, &stmt, nullptr);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to prepare statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        return CompConfigServiceStatus::DB_ERROR;
    }
    sqlite3_bind_text(stmt, SQL_PARAM_INDEX_FIRST, bundleName.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
        SQLITE_STATIC);
    result = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (result != SQLITE_DONE) {
        MDC_LOGE("Failed to execute statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        return CompConfigServiceStatus::DB_DELETE_FAILED;
    }
    MDC_LOGI("Deleted app version successfully for bundle: %{public}s", bundleName.c_str());
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::batchDeleteAppVersionByBundles(std::shared_ptr<sqlite3> &db,
    const std::vector<std::string> &bundleNames)
{
    if (bundleNames.empty()) {
        MDC_LOGI("No bundle names provided for deletion");
        return CompConfigServiceStatus::OK;
    }
    beginTransaction(db);
    std::string sql = "DELETE FROM AppVersion where bundle_name = ?;";
    sqlite3_stmt *stmt = nullptr;
    int32_t result = sqlite3_prepare_v2(db.get(), sql.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, &stmt, nullptr);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to prepare statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        rollbackTransaction(db);
        return CompConfigServiceStatus::DB_ERROR;
    }
    int failedDeletions = 0;
    for (const auto &bundleName : bundleNames) {
        sqlite3_bind_text(stmt, SQL_PARAM_INDEX_FIRST, bundleName.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
            SQLITE_STATIC);
        result = sqlite3_step(stmt);
        if (result != SQLITE_DONE) {
            MDC_LOGE("Failed to execute statement for bundle: %{public}s, reason: %{public}s", bundleName.c_str(),
                sqlite3_errmsg(db.get()));
            failedDeletions++;
        } else {
            int changes = sqlite3_changes(db.get());
            if (changes > 0) {
                MDC_LOGI("Deleted app version for bundle: %{public}s", bundleName.c_str());
            } else {
                MDC_LOGI("No app version found to delete for bundle: %{public}s", bundleName.c_str());
            }
        }
        sqlite3_reset(stmt);
    }
    sqlite3_finalize(stmt);
    CompConfigServiceStatus commitResult = commitTransaction(db);
    if (commitResult != CompConfigServiceStatus::OK) {
        MDC_LOGE("Failed to commit transaction, reason: %{public}s", sqlite3_errmsg(db.get()));
        return CompConfigServiceStatus::DB_ERROR;
    }
    if (failedDeletions > 0) {
        MDC_LOGE("Failed to delete app version for %{public}d bundles", failedDeletions);
    } else {
        MDC_LOGI("Deleted app versions for all specified bundles successfully");
    }
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::getProcessedConfigByKey(std::shared_ptr<sqlite3> &db,
    const std::string &keyName, std::vector<ProcessedConfigData> &configs)
{
    std::string sql = "SELECT bundle_name, is_app_space_visible, key_name, value FROM ProcessedConfig WHERE key_name = "
        "? ORDER BY bundle_name;";
    sqlite3_stmt *stmt = nullptr;
    int32_t result = sqlite3_prepare_v2(db.get(), sql.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, &stmt, nullptr);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to prepare statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        return CompConfigServiceStatus::DB_ERROR;
    }
    sqlite3_bind_text(stmt, SQL_PARAM_INDEX_FIRST, keyName.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, SQLITE_STATIC);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        ProcessedConfigData config;
        config.bundle_name = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        config.is_app_space_visible = sqlite3_column_int(stmt, 1) == SQLITE_BOOLEAN_TRUE;
        config.key_name = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2));
        config.value = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 3));
        configs.push_back(config);
    }
    sqlite3_finalize(stmt);
    return configs.empty() ? CompConfigServiceStatus::NOT_FOUND : CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::getRawSystemConfigByBundle(std::shared_ptr<sqlite3> &db,
    const std::string &bundleName, std::vector<RawSystemConfigData> &configs)
{
    std::string sql = "SELECT bundle_name, value FROM RawSystemConfig WHERE bundle_name = ?;";
    sqlite3_stmt *stmt = nullptr;
    int32_t result = sqlite3_prepare_v2(db.get(), sql.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, &stmt, nullptr);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to prepare statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        return CompConfigServiceStatus::DB_ERROR;
    }
    sqlite3_bind_text(stmt, SQL_PARAM_INDEX_FIRST, bundleName.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
        SQLITE_STATIC);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        RawSystemConfigData config;
        config.bundle_name = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        config.value = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));
        configs.push_back(config);
    }
    sqlite3_finalize(stmt);
    return configs.empty() ? CompConfigServiceStatus::NOT_FOUND : CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::batchGetRawSystemConfigByBundles(std::shared_ptr<sqlite3> &db,
    const std::vector<std::string> &bundleNames,
    std::map<std::string, std::vector<RawSystemConfigData>> &configsMap)
{
    if (bundleNames.empty()) {
        return CompConfigServiceStatus::OK;
    }

    std::string sql = "SELECT bundle_name, value FROM RawSystemConfig WHERE bundle_name IN (";
    for (size_t i = 0; i < bundleNames.size(); ++i) {
        sql += (i == 0) ? "?" : ",?";
    }
    sql += ");";

    sqlite3_stmt *stmt = nullptr;
    int32_t result = sqlite3_prepare_v2(db.get(), sql.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, &stmt, nullptr);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to prepare statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        return CompConfigServiceStatus::DB_ERROR;
    }

    for (size_t i = 0; i < bundleNames.size(); ++i) {
        sqlite3_bind_text(stmt, static_cast<int>(i + 1), bundleNames[i].c_str(),
            SQLITE_TEXT_LENGTH_NULL_TERMINATED, SQLITE_STATIC);
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        RawSystemConfigData config;
        config.bundle_name = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        config.value = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));
        configsMap[config.bundle_name].push_back(config);
    }
    sqlite3_finalize(stmt);
    MDC_LOGI("Batch retrieved raw system configs for %{public}zu bundles, found %{public}zu",
        bundleNames.size(), configsMap.size());
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::mergeRawSystemConfig(std::shared_ptr<sqlite3> &db,
    const RawSystemConfigData &config)
{
    beginTransaction(db);

    std::vector<RawSystemConfigData> existingConfigs;
    bool isUpdate = false;
    std::string operationValue;

    if (getRawSystemConfigByBundle(db, config.bundle_name, existingConfigs) == CompConfigServiceStatus::OK &&
        !existingConfigs.empty()) {
        isUpdate = true;
        operationValue = mergeJsonObjects(existingConfigs[0].value, config.value);
        MDC_LOGI("Merging existing config for bundle: %{public}s", config.bundle_name.c_str());
    } else {
        operationValue = config.value;
    }

    std::string operationSql = isUpdate ? "UPDATE RawSystemConfig SET value = ? WHERE bundle_name = ?;" :
                                          "INSERT INTO RawSystemConfig (bundle_name, value) VALUES (?, ?);";
    sqlite3_stmt *stmt = nullptr;
    int32_t result =
        sqlite3_prepare_v2(db.get(), operationSql.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, &stmt, nullptr);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to prepare statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        rollbackTransaction(db);
        return CompConfigServiceStatus::DB_ERROR;
    }

    if (isUpdate) {
        sqlite3_bind_text(stmt, SQL_PARAM_INDEX_FIRST, operationValue.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
            SQLITE_STATIC);
        sqlite3_bind_text(stmt, SQL_PARAM_INDEX_SECOND, config.bundle_name.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
            SQLITE_STATIC);
    } else {
        sqlite3_bind_text(stmt, SQL_PARAM_INDEX_FIRST, config.bundle_name.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
            SQLITE_STATIC);
        sqlite3_bind_text(stmt, SQL_PARAM_INDEX_SECOND, operationValue.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
            SQLITE_STATIC);
    }
    result = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (result != SQLITE_DONE) {
        MDC_LOGE("Failed to execute statement, reason: %{public}s", sqlite3_errmsg(db.get()));
        rollbackTransaction(db);
        return CompConfigServiceStatus::DB_UPDATE_FAILED;
    }
    return commitTransaction(db);
}

std::vector<RawSystemConfigData> CompConfigDataStorage::mergeBatchInternalConfigs(
    const std::vector<RawSystemConfigData> &configs)
{
    std::map<std::string, std::string> mergedMap;

    for (const auto &config : configs) {
        auto it = mergedMap.find(config.bundle_name);
        if (it != mergedMap.end()) {
            mergedMap[config.bundle_name] = mergeJsonObjects(it->second, config.value);
            MDC_LOGI("Merged batch internal config for bundle: %{public}s", config.bundle_name.c_str());
        } else {
            mergedMap[config.bundle_name] = config.value;
        }
    }

    std::vector<RawSystemConfigData> result;
    for (const auto &[bundleName, value] : mergedMap) {
        RawSystemConfigData mergedConfig;
        mergedConfig.bundle_name = bundleName;
        mergedConfig.value = value;
        result.push_back(mergedConfig);
    }

    MDC_LOGI("Merged %{public}zu configs to %{public}zu unique bundles", configs.size(), result.size());
    return result;
}

CompConfigServiceStatus CompConfigDataStorage::batchInsertRawSystemConfig(std::shared_ptr<sqlite3> &db,
    const std::vector<RawSystemConfigData> &configs)
{
    if (configs.empty()) {
        return CompConfigServiceStatus::OK;
    }

    beginTransaction(db);

    std::vector<RawSystemConfigData> mergedConfigs = mergeBatchInternalConfigs(configs);

    std::map<std::string, std::string> existingMap;
    fetchExistingRawSystemConfigs(db, mergedConfigs, existingMap);

    std::vector<std::string> toDeleteBundles;
    std::vector<RawSystemConfigData> toInsert;
    classifyRawSystemConfigs(mergedConfigs, existingMap, toDeleteBundles, toInsert);

    CompConfigServiceStatus deleteRet = batchDeleteRawSystemConfigs(db, toDeleteBundles);
    if (deleteRet != CompConfigServiceStatus::OK) {
        rollbackTransaction(db);
        return deleteRet;
    }

    CompConfigServiceStatus insertRet = batchInsertNewRawSystemConfigs(db, toInsert);
    if (insertRet != CompConfigServiceStatus::OK) {
        rollbackTransaction(db);
        return insertRet;
    }

    return commitTransaction(db);
}

void CompConfigDataStorage::fetchExistingRawSystemConfigs(std::shared_ptr<sqlite3> &db,
    const std::vector<RawSystemConfigData> &configs, std::map<std::string, std::string> &existingMap)
{
    std::vector<std::string> placeholders;
    for (size_t i = 0; i < configs.size(); ++i) {
        placeholders.push_back("?");
    }

    std::string selectSql =
        "SELECT bundle_name, value FROM RawSystemConfig WHERE bundle_name IN (" + Join(placeholders, ", ") + ")";

    sqlite3_stmt *stmt = nullptr;
    int32_t result =
        sqlite3_prepare_v2(db.get(), selectSql.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, &stmt, nullptr);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to prepare select statement");
        return;
    }

    int paramIndex = SQL_PARAM_INDEX_FIRST;
    for (const auto &config : configs) {
        sqlite3_bind_text(stmt, paramIndex++, config.bundle_name.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
            SQLITE_STATIC);
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        std::string bundleName = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        std::string value = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));
        existingMap[bundleName] = value;
    }
    sqlite3_finalize(stmt);
}

void CompConfigDataStorage::classifyRawSystemConfigs(const std::vector<RawSystemConfigData> &configs,
    const std::map<std::string, std::string> &existingMap, std::vector<std::string> &toDeleteBundles,
    std::vector<RawSystemConfigData> &toInsert)
{
    for (const auto &config : configs) {
        auto it = existingMap.find(config.bundle_name);
        if (it != existingMap.end()) {
            std::string mergedValue = mergeJsonObjects(it->second, config.value);
            toDeleteBundles.push_back(config.bundle_name);
            RawSystemConfigData mergedConfig;
            mergedConfig.bundle_name = config.bundle_name;
            mergedConfig.value = mergedValue;
            toInsert.push_back(mergedConfig);
            MDC_LOGI("Classified bundle '%{public}s' as delete+insert (merged)", config.bundle_name.c_str());
        } else {
            toInsert.push_back(config);
            MDC_LOGI("Classified bundle '%{public}s' as insert (new)", config.bundle_name.c_str());
        }
    }
}

CompConfigServiceStatus CompConfigDataStorage::batchInsertNewRawSystemConfigs(std::shared_ptr<sqlite3> &db,
    const std::vector<RawSystemConfigData> &configs)
{
    if (configs.empty()) {
        return CompConfigServiceStatus::OK;
    }

    std::vector<std::string> placeholders;
    for (size_t i = 0; i < configs.size(); ++i) {
        placeholders.push_back("(?, ?)");
    }

    std::string insertSql = "INSERT INTO RawSystemConfig (bundle_name, value) VALUES " + Join(placeholders, ", ");

    sqlite3_stmt *stmt = nullptr;
    int32_t result =
        sqlite3_prepare_v2(db.get(), insertSql.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, &stmt, nullptr);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to prepare insert statement");
        return CompConfigServiceStatus::DB_ERROR;
    }

    int paramIndex = SQL_PARAM_INDEX_FIRST;
    for (const auto &config : configs) {
        sqlite3_bind_text(stmt, paramIndex++, config.bundle_name.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED,
            SQLITE_STATIC);
        sqlite3_bind_text(stmt, paramIndex++, config.value.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, SQLITE_STATIC);
    }

    result = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (result != SQLITE_DONE) {
        MDC_LOGE("Failed to execute insert");
        return CompConfigServiceStatus::DB_INSERT_FAILED;
    }

    MDC_LOGI("Inserted %{public}zu new raw system configs", configs.size());
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::batchDeleteRawSystemConfigs(std::shared_ptr<sqlite3> &db,
    const std::vector<std::string> &bundleNames)
{
    if (bundleNames.empty()) {
        return CompConfigServiceStatus::OK;
    }

    std::vector<std::string> placeholders;
    for (size_t i = 0; i < bundleNames.size(); ++i) {
        placeholders.push_back("?");
    }

    std::string deleteSql = "DELETE FROM RawSystemConfig WHERE bundle_name IN (" + Join(placeholders, ", ") + ")";

    sqlite3_stmt *stmt = nullptr;
    int32_t result =
        sqlite3_prepare_v2(db.get(), deleteSql.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, &stmt, nullptr);
    if (result != SQLITE_OK) {
        MDC_LOGE("Failed to prepare delete statement");
        return CompConfigServiceStatus::DB_ERROR;
    }

    int paramIndex = SQL_PARAM_INDEX_FIRST;
    for (const auto &bundleName : bundleNames) {
        sqlite3_bind_text(stmt, paramIndex++, bundleName.c_str(), SQLITE_TEXT_LENGTH_NULL_TERMINATED, SQLITE_STATIC);
    }

    result = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (result != SQLITE_DONE) {
        MDC_LOGE("Failed to execute delete");
        return CompConfigServiceStatus::DB_DELETE_FAILED;
    }

    MDC_LOGI("Deleted %{public}zu raw system configs", bundleNames.size());
    return CompConfigServiceStatus::OK;
}

std::string CompConfigDataStorage::mergeJsonObjects(const std::string &json1, const std::string &json2)
{
    cJSON *root1 = cJSON_Parse(json1.c_str());
    cJSON *root2 = cJSON_Parse(json2.c_str());

    if (!root1 || !root2 || !cJSON_IsObject(root1) || !cJSON_IsObject(root2)) {
        MDC_LOGE("Invalid JSON: json1='%{public}s', json2='%{public}s'", json1.c_str(), json2.c_str());
        if (root1)
            cJSON_Delete(root1);
        if (root2)
            cJSON_Delete(root2);
        return json1.empty() ? json2 : json1;
    }

    cJSON *item = root2->child;
    while (item) {
        cJSON *itemCopy = cJSON_Duplicate(item, 1);
        if (itemCopy != nullptr && item->string != nullptr) {
            if (cJSON_HasObjectItem(root1, item->string)) {
                MDC_LOGI("Key '%{public}s' will be overwritten", item->string);
                cJSON_DeleteItemFromObject(root1, item->string);
            }
            cJSON_AddItemToObject(root1, item->string, itemCopy);
        } else if (itemCopy != nullptr) {
            cJSON_Delete(itemCopy);
        }
        item = item->next;
    }

    char *mergedStr = cJSON_PrintUnformatted(root1);
    std::string result(mergedStr ? mergedStr : "");
    if (mergedStr) {
        cJSON_free(mergedStr);
    }
    cJSON_Delete(root1);
    cJSON_Delete(root2);
    return result;
}

CompConfigServiceStatus CompConfigDataStorage::dropProcessedConfigTable(std::shared_ptr<sqlite3> &db)
{
    if (db == nullptr) {
        MDC_LOGE("Database is null");
        return CompConfigServiceStatus::INVALID_PARAM;
    }

    std::string errorMsg;
    CompConfigServiceStatus ret = executeSQL(db, "DROP TABLE IF EXISTS ProcessedConfig;", errorMsg);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE("Failed to drop ProcessedConfig table: %{public}s", errorMsg.c_str());
        return CompConfigServiceStatus::DB_DELETE_FAILED;
    }

    MDC_LOGI("ProcessedConfig table dropped successfully");
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::dropRawSystemConfigTable(std::shared_ptr<sqlite3> &db)
{
    if (db == nullptr) {
        MDC_LOGE("Database is null");
        return CompConfigServiceStatus::INVALID_PARAM;
    }

    std::string errorMsg;
    CompConfigServiceStatus ret = executeSQL(db, "DROP TABLE IF EXISTS RawSystemConfig;", errorMsg);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE("Failed to drop RawSystemConfig table: %{public}s", errorMsg.c_str());
        return CompConfigServiceStatus::DB_DELETE_FAILED;
    }

    MDC_LOGI("RawSystemConfig table dropped successfully");
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::dropAppVersionTable(std::shared_ptr<sqlite3> &db)
{
    if (db == nullptr) {
        MDC_LOGE("Database is null");
        return CompConfigServiceStatus::INVALID_PARAM;
    }

    std::string errorMsg;
    CompConfigServiceStatus ret = executeSQL(db, "DROP TABLE IF EXISTS AppVersion;", errorMsg);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE("Failed to drop AppVersion table: %{public}s", errorMsg.c_str());
        return CompConfigServiceStatus::DB_DELETE_FAILED;
    }

    MDC_LOGI("AppVersion table dropped successfully");
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus CompConfigDataStorage::clearAllTables(std::shared_ptr<sqlite3> &db)
{
    MDC_LOGI("Clearing all tables");
    CompConfigServiceStatus ret = CompConfigServiceStatus::OK;
    ret = dropProcessedConfigTable(db);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE("Failed to drop ProcessedConfig table");
        return ret;
    }
    ret = dropRawSystemConfigTable(db);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE("Failed to drop RawSystemConfig table");
        return ret;
    }
    ret = dropAppVersionTable(db);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE("Failed to drop AppVersion table");
        return ret;
    }
    MDC_LOGI("All tables cleared successfully");
    return CompConfigServiceStatus::OK;
}
} // namespace CompConfigDataStorage
} // namespace OHOS