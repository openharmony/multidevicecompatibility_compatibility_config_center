/*
 * Copyright (c) 2026-2026 Huawei Device Co., Ltd.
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

#ifndef COMP_CONFIG_DATA_SERVICE_H
#define COMP_CONFIG_DATA_SERVICE_H
#include <string>
#include <sqlite3.h>
#include <vector>
#include <memory>
#include <mutex>
#include "sqlite3sym.h"
namespace OHOS {
namespace CompConfigDataStorage {
struct ProcessedConfigData {
    std::string bundle_name;
    bool is_app_space_visible;
    std::string key_name;
    std::string value;
};
struct RawSystemConfigData
{
    std::string bundle_name;
    std::string value;
};
struct AppVersionData
{
    std::string bundle_name;
    std::string version;
    bool has_profile_override;
};
class CompConfigDataStorage {
public:
    explicit CompConfigDataStorage();
    ~CompConfigDataStorage() = default;

    static void SetSharedDB(std::shared_ptr<sqlite3> db);
    static std::shared_ptr<sqlite3> GetSharedDB();
    static void ReleaseSharedDB();

    static int32_t initDB(std::shared_ptr<sqlite3>& db);
    static int32_t upgradeDB(std::shared_ptr<sqlite3>& db);

    static int32_t createProcessedConfigTable(std::shared_ptr<sqlite3>& db);
    static int32_t insertProcessedConfig(std::shared_ptr<sqlite3>& db, const ProcessedConfigData& data);
    static int32_t batchInsertProcessedConfig(std::shared_ptr<sqlite3>& db,
        const std::vector<ProcessedConfigData>& configs);
    static int32_t getProcessedConfigByBundle(std::shared_ptr<sqlite3>& db, const std::string& bundleName,
        std::vector<ProcessedConfigData>& configs);
    static int32_t getProcessedConfigByKey(std::shared_ptr<sqlite3>& db, const std::string& keyName,
        std::vector<ProcessedConfigData>& configs);

    static int32_t createRawSystemConfigTable(std::shared_ptr<sqlite3>& db);
    static int32_t insertRawSystemConfig(std::shared_ptr<sqlite3>& db, const RawSystemConfigData& config);
    static int32_t mergeRawSystemConfig(std::shared_ptr<sqlite3>& db, const RawSystemConfigData& config);
    static int32_t getRawSystemConfigByBundle(std::shared_ptr<sqlite3>& db, const std::string& bundleName,
        std::vector<RawSystemConfigData>& configs);

    static int32_t createAppVersionTable(std::shared_ptr<sqlite3>& db);
    static int32_t insertAppVersion(std::shared_ptr<sqlite3>& db, const AppVersionData& version);
    static int32_t batchInsertOrUpdateAppVersion(std::shared_ptr<sqlite3>& db,
        const std::vector<AppVersionData>& versions);
    static int32_t updateAppVersion(std::shared_ptr<sqlite3>& db, const AppVersionData& version);
    static int32_t getAppVersionByBundle(std::shared_ptr<sqlite3>& db,
        const std::string& bundleName, AppVersionData& version);
    static int32_t getAllAppVersion(std::shared_ptr<sqlite3>& db, std::vector<AppVersionData>& versions);
    static int32_t deleteAppVersionByBundle(std::shared_ptr<sqlite3>& db, const std::string& bundleName);
    static int32_t batchDeleteAppVersionByBundles(std::shared_ptr<sqlite3>& db,
        const std::vector<std::string>& bundleNames);

    static int32_t dropProcessedConfigTable(std::shared_ptr<sqlite3>& db);
    static int32_t dropRawSystemConfigTable(std::shared_ptr<sqlite3>& db);
    static int32_t dropAppVersionTable(std::shared_ptr<sqlite3>& db);
    static int32_t clearAllTables(std::shared_ptr<sqlite3>& db);

private:
    static constexpr const char* DATABASE_STORAGE_PATH = "/data/JV.db";
    static constexpr const char* DATABASE_STORAGE_DIR = "/data";
    static const std::string CREATE_PROCESSED_CONFIG_TABLE_SQL;
    static const std::string CREATE_RAW_SYSTEM_CONFIG_TABLE_SQL;
    static const std::string CREATE_APP_VERSION_TABLE_SQL;

    static std::shared_ptr<sqlite3> sharedDB_;
    static std::mutex dbMutex_;

    static int32_t executeSQL(std::shared_ptr<sqlite3>& db, const std::string& sql, std::string& errorMsg);
    static int32_t beginTransaction(std::shared_ptr<sqlite3>& db);
    static int32_t commitTransaction(std::shared_ptr<sqlite3>& db);
    static int32_t rollbackTransaction(std::shared_ptr<sqlite3>& db);

    static std::string mergeJsonObjects(const std::string& existingJson, const std::string& newJson);
};
} // namespace CompConfigDataStorage
} // namespace OHOS
#endif // COMP_CONFIG_DATA_SERVICE_H