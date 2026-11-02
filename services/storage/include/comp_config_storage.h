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
#include <utility>

#include "rdb_open_callback.h"
#include "rdb_store.h"

#include "merge_config_common.h"

#include "sqlite_conn.h"

#include "app_version_dao.h"
#include "processed_config_dao.h"
#include "raw_system_config_dao.h"

#include "storage_constants.h"

namespace OHOS {
namespace CompConfigService {

namespace DBMaintenance {
    std::optional<bool> VerifyOrPurgeDB(const std::string& dbPath);
}

class CompConfigStorage {
public:
    explicit CompConfigStorage(const char* const dbPath);
    ~CompConfigStorage() {}

    bool IsConstructionSuccessful() const { return isConstructionSuccessful_; }
    bool BeginTransaction();
    bool CommitTransaction();
    bool RollbackTransaction();

    std::shared_ptr<sqlite3> GetDb();

    std::pair<bool, TableAppVersionPartialRow> QueryTableAppVersion(const std::string& bundleName);

    std::pair<bool, std::string> QueryTableRawSystemConfig(const std::string& bundleName);

    bool DeleteFromTableAppVersion(const std::string& bundleName);

    bool DeleteBundleNameInProcessedConfig(const std::string& bundleName);

    bool InsertTableAppVersion(const TableAppVersionRow& row);

    bool InsertTableProcessedConfig(const std::string& bundleName,
        const std::vector<TableProcessedConfigPartialRow>& tableProcessedConfigPartialRows);

private:
    friend class CompConfigServiceTest;
    class CompConfigRdbOpenCallback : public NativeRdb::RdbOpenCallback {
        public:
        CompConfigRdbOpenCallback() = default;
        ~CompConfigRdbOpenCallback() = default;
        int OnCreate(NativeRdb::RdbStore& store) override { return 0; }
        int OnUpgrade(NativeRdb::RdbStore& store, int oldVersion, int newVersion) override { return 0; }
    };

    bool CreateDatabaseIfNotExist(const std::string& dbPath);

    bool VerifyConstructionSuccessful();

    bool isConstructionSuccessful_{false};
    std::unique_ptr<SqliteConn> connection_{nullptr};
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
