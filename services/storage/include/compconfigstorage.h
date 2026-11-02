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

#ifndef COMP_CONFIG_DATA_SERVICE_H
#define COMP_CONFIG_DATA_SERVICE_H
#include <string>
#include <sqlite3.h>
#include <vector>
#include <memory>
#include <mutex>
#include <map>
#include "sqlite3sym.h"
#include "service_error_info.h"
namespace OHOS {
namespace CompConfigDataStorage {
struct ProcessedConfigData {
    std::string bundle_name;
    bool is_app_space_visible;
    std::string key_name;
    std::string value;
};
struct RawSystemConfigData {
    std::string bundle_name;
    std::string value;
};
struct AppVersionData {
    std::string bundle_name;
    int version_code;
    bool has_profile_override;
};
class CompConfigDataStorage {
public:
    explicit CompConfigDataStorage();
    ~CompConfigDataStorage() = default;

    static void SetSharedDB(std::shared_ptr<sqlite3> db);
    static void ReleaseSharedDB();

    static OHOS::CompConfigService::CompConfigServiceStatus createProcessedConfigTable(std::shared_ptr<sqlite3> &db);
    static OHOS::CompConfigService::CompConfigServiceStatus insertProcessedConfig(std::shared_ptr<sqlite3> &db,
                                                                                  const ProcessedConfigData &data);
    static OHOS::CompConfigService::CompConfigServiceStatus batchInsertProcessedConfig(
        std::shared_ptr<sqlite3> &db, const std::vector<ProcessedConfigData> &configs);
    static OHOS::CompConfigService::CompConfigServiceStatus clearProcessedConfigTable(std::shared_ptr<sqlite3> &db);
    static OHOS::CompConfigService::CompConfigServiceStatus getProcessedConfigByBundle(
        std::shared_ptr<sqlite3> &db, const std::string &bundleName, std::vector<ProcessedConfigData> &configs);
    static OHOS::CompConfigService::CompConfigServiceStatus getProcessedConfigByKey(
        std::shared_ptr<sqlite3> &db, const std::string &keyName, std::vector<ProcessedConfigData> &configs);

    static OHOS::CompConfigService::CompConfigServiceStatus createRawSystemConfigTable(std::shared_ptr<sqlite3> &db);
    static OHOS::CompConfigService::CompConfigServiceStatus insertRawSystemConfig(std::shared_ptr<sqlite3> &db,
                                                                                  const RawSystemConfigData &config);
    static OHOS::CompConfigService::CompConfigServiceStatus batchInsertRawSystemConfig(
        std::shared_ptr<sqlite3> &db, const std::vector<RawSystemConfigData> &configs);
    static OHOS::CompConfigService::CompConfigServiceStatus mergeRawSystemConfig(std::shared_ptr<sqlite3> &db,
                                                                                 const RawSystemConfigData &config);
    static OHOS::CompConfigService::CompConfigServiceStatus getRawSystemConfigByBundle(
        std::shared_ptr<sqlite3> &db, const std::string &bundleName, std::vector<RawSystemConfigData> &configs);
    static OHOS::CompConfigService::CompConfigServiceStatus batchGetRawSystemConfigByBundles(
        std::shared_ptr<sqlite3> &db, const std::vector<std::string> &bundleNames,
        std::map<std::string, std::vector<RawSystemConfigData>> &configsMap);

    static OHOS::CompConfigService::CompConfigServiceStatus createAppVersionTable(std::shared_ptr<sqlite3> &db);
    static OHOS::CompConfigService::CompConfigServiceStatus insertAppVersion(std::shared_ptr<sqlite3> &db,
                                                                             const AppVersionData &version);
    static OHOS::CompConfigService::CompConfigServiceStatus clearAppVersionTable(std::shared_ptr<sqlite3> &db);
    static OHOS::CompConfigService::CompConfigServiceStatus batchInsertOrUpdateAppVersion(
        std::shared_ptr<sqlite3> &db, const std::vector<AppVersionData> &versions, bool clearBeforeInsert = false);
    static OHOS::CompConfigService::CompConfigServiceStatus updateAppVersion(std::shared_ptr<sqlite3> &db,
                                                                             const AppVersionData &version);
    static OHOS::CompConfigService::CompConfigServiceStatus getAppVersionByBundle(std::shared_ptr<sqlite3> &db,
                                                                                  const std::string &bundleName,
                                                                                  AppVersionData &version);
    static OHOS::CompConfigService::CompConfigServiceStatus getAllAppVersion(std::shared_ptr<sqlite3> &db,
                                                                             std::vector<AppVersionData> &versions);
    static OHOS::CompConfigService::CompConfigServiceStatus deleteAppVersionByBundle(std::shared_ptr<sqlite3> &db,
                                                                                     const std::string &bundleName);
    static OHOS::CompConfigService::CompConfigServiceStatus batchDeleteAppVersionByBundles(
        std::shared_ptr<sqlite3> &db, const std::vector<std::string> &bundleNames);
    static OHOS::CompConfigService::CompConfigServiceStatus batchDeleteProcessedConfigByBundles(
        std::shared_ptr<sqlite3> &db, const std::vector<std::string> &bundleNames);
    static OHOS::CompConfigService::CompConfigServiceStatus beginTransaction(std::shared_ptr<sqlite3> &db);
    static OHOS::CompConfigService::CompConfigServiceStatus commitTransaction(std::shared_ptr<sqlite3> &db);
    static OHOS::CompConfigService::CompConfigServiceStatus rollbackTransaction(std::shared_ptr<sqlite3> &db);

    static OHOS::CompConfigService::CompConfigServiceStatus dropProcessedConfigTable(std::shared_ptr<sqlite3> &db);
    static OHOS::CompConfigService::CompConfigServiceStatus dropRawSystemConfigTable(std::shared_ptr<sqlite3> &db);
    static OHOS::CompConfigService::CompConfigServiceStatus dropAppVersionTable(std::shared_ptr<sqlite3> &db);
    static OHOS::CompConfigService::CompConfigServiceStatus clearAllTables(std::shared_ptr<sqlite3> &db);
    static OHOS::CompConfigService::CompConfigServiceStatus clearRawSystemConfigTable(std::shared_ptr<sqlite3> &db);

private:
    static const std::string CREATE_PROCESSED_CONFIG_TABLE_SQL;
    static const std::string CREATE_RAW_SYSTEM_CONFIG_TABLE_SQL;
    static const std::string CREATE_APP_VERSION_TABLE_SQL;

    static std::mutex dbMutex_;

    static OHOS::CompConfigService::CompConfigServiceStatus executeSQL(std::shared_ptr<sqlite3> &db,
                                                                       const std::string &sql, std::string &errorMsg);

    static std::string mergeJsonObjects(const std::string &existingJson, const std::string &newJson);

    static std::vector<RawSystemConfigData> mergeBatchInternalConfigs(const std::vector<RawSystemConfigData> &configs);

    static void fetchExistingRawSystemConfigs(std::shared_ptr<sqlite3> &db,
                                              const std::vector<RawSystemConfigData> &configs,
                                              std::map<std::string, std::string> &existingMap);

    static void classifyRawSystemConfigs(const std::vector<RawSystemConfigData> &configs,
                                         const std::map<std::string, std::string> &existingMap,
                                         std::vector<std::string> &toDeleteBundles,
                                         std::vector<RawSystemConfigData> &toInsert);

    static OHOS::CompConfigService::CompConfigServiceStatus batchDeleteRawSystemConfigs(
        std::shared_ptr<sqlite3> &db, const std::vector<std::string> &bundleNames);

    static OHOS::CompConfigService::CompConfigServiceStatus batchInsertNewRawSystemConfigs(
        std::shared_ptr<sqlite3> &db, const std::vector<RawSystemConfigData> &configs);
};
}  // namespace CompConfigDataStorage
}  // namespace OHOS
#endif  // COMP_CONFIG_DATA_SERVICE_H