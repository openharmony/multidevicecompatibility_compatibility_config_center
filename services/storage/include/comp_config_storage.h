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

#ifndef COMP_CONFIG_SERVICE_STORAGE_H
#define COMP_CONFIG_SERVICE_STORAGE_H

#include <memory>
#include <string>
#include <vector>
#include <map>

#include "rdb_open_callback.h"
#include "rdb_store.h"
#include "result_set.h"

#include "merge_config_common.h"

#include "storage_constants.h"
#include "service_error_info.h"

namespace OHOS {
namespace CompConfigService {

namespace DBMaintenance {
    std::optional<bool> VerifyOrPurgeDB(const std::string& dbPath);
}

struct ProcessedConfigData {
    std::string bundleName;
    bool isAppSpaceVisible;
    std::string keyName;
    std::string value;
};

struct RawSystemConfigData {
    std::string bundleName;
    std::string value;
};

struct AppVersionData {
    std::string bundleName;
    int versionCode = VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE;
    bool hasProfileOverride;
};

class CompConfigRdbOpenCallback : public NativeRdb::RdbOpenCallback {
public:
    CompConfigRdbOpenCallback() = default;
    ~CompConfigRdbOpenCallback() = default;
    int OnCreate(NativeRdb::RdbStore& store) override { return 0; }
    int OnUpgrade(NativeRdb::RdbStore& store, int oldVersion, int newVersion) override { return 0; }
};

class CompConfigStorage {
public:
    explicit CompConfigStorage(const char* const dbPath);
    ~CompConfigStorage() {}

    bool IsConstructionSuccessful() const { return isConstructionSuccessful_; }
    bool ShouldInitTables() const { return shouldInitTables_; }

    OHOS::CompConfigService::CompConfigServiceStatus BatchInsertProcessedConfig(
        const std::vector<ProcessedConfigData> &configs);
    OHOS::CompConfigService::CompConfigServiceStatus ClearProcessedConfigTable();

    OHOS::CompConfigService::CompConfigServiceStatus BatchInsertRawSystemConfig(
        const std::vector<RawSystemConfigData> &configs);

    OHOS::CompConfigService::CompConfigServiceStatus GetRawSystemConfigByBundle(
        const std::string &bundleName, std::vector<RawSystemConfigData> &configs);
    OHOS::CompConfigService::CompConfigServiceStatus BatchGetRawSystemConfigByBundles(
        const std::vector<std::string> &bundleNames,
        std::map<std::string, std::vector<RawSystemConfigData>> &configsMap);

    OHOS::CompConfigService::CompConfigServiceStatus ClearAppVersionTable();
    OHOS::CompConfigService::CompConfigServiceStatus BatchInsertOrUpdateAppVersion(
        const std::vector<AppVersionData> &versions);
    OHOS::CompConfigService::CompConfigServiceStatus GetAppVersionByBundle(const std::string &bundleName,
                                                                           AppVersionData &version);
    OHOS::CompConfigService::CompConfigServiceStatus GetAllAppVersion(std::vector<AppVersionData> &versions);
    OHOS::CompConfigService::CompConfigServiceStatus DeleteAppVersionByBundle(const std::string &bundleName);
    OHOS::CompConfigService::CompConfigServiceStatus BatchDeleteAppVersionByBundles(
        const std::vector<std::string> &bundleNames);
    OHOS::CompConfigService::CompConfigServiceStatus BatchDeleteProcessedConfigByBundles(
        const std::vector<std::string> &bundleNames);
    OHOS::CompConfigService::CompConfigServiceStatus ClearRawSystemConfigTable();

    bool BeginTransaction();
    bool CommitTransaction();
    bool RollbackTransaction();
    static void ConfigureRdbStoreConfig(NativeRdb::RdbStoreConfig& rdbStoreConfig);

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
    void ClearRdbStoreForTest()
    {
        rdbStore_ = nullptr;
    }
#endif

private:
    friend class CompConfigServiceTest;
    bool CreateDatabaseIfNotExist(const std::string& dbPath);
    bool CheckSingleTableExist(const std::string& sql);
    bool CheckTablesExist();

    bool VerifyConstructionSuccessful();

    bool isConstructionSuccessful_{false};
    bool shouldInitTables_{false};
    std::shared_ptr<NativeRdb::RdbStore> rdbStore_ = nullptr;
};

class TransactionGuard {
public:
    void Commit();
    bool IsBeginSuccess() const { return beginSuccess_; }
    explicit TransactionGuard(std::shared_ptr<CompConfigStorage> storage);
    ~TransactionGuard();

private:
    const std::shared_ptr<CompConfigStorage> storage_;
    bool committed_{false};
    bool beginSuccess_{false};
};

} // CompConfigService
} // OHOS

#endif // COMP_CONFIG_SERVICE_STORAGE_H
