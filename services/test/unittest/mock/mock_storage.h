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

#ifndef COMP_CONFIG_SERVICE_MOCK_STORAGE_H
#define COMP_CONFIG_SERVICE_MOCK_STORAGE_H

#include "compconfigstorage.h"

using CompConfigServiceStatus = OHOS::CompConfigService::CompConfigServiceStatus;

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK

namespace OHOS {
namespace CompConfigDataStorage {

inline CompConfigServiceStatus g_mockBeginTransactionResult = CompConfigServiceStatus::OK;
inline CompConfigServiceStatus g_mockCommitTransactionResult = CompConfigServiceStatus::OK;
inline CompConfigServiceStatus g_mockRollbackTransactionResult = CompConfigServiceStatus::OK;
inline CompConfigServiceStatus g_mockBatchDeleteAppVersionResult = CompConfigServiceStatus::OK;
inline CompConfigServiceStatus g_mockBatchDeleteProcessedConfigResult = CompConfigServiceStatus::OK;
inline CompConfigServiceStatus g_mockBatchInsertOrUpdateAppVersionResult = CompConfigServiceStatus::OK;
inline CompConfigServiceStatus g_mockGetAllAppVersionResult = CompConfigServiceStatus::OK;
inline CompConfigServiceStatus g_mockBatchInsertRawSystemConfigResult = CompConfigServiceStatus::OK;
inline std::vector<AppVersionData> g_mockAppVersionData = {};
inline bool g_useMockStorage = false;
inline bool g_useMockBeginTransactionFailure = false;
inline bool g_useMockCommitTransactionFailure = false;
inline bool g_useMockBatchDeleteAppVersionFailure = false;
inline bool g_useMockBatchDeleteProcessedConfigFailure = false;
inline bool g_useMockBatchInsertOrUpdateAppVersionFailure = false;

inline CompConfigServiceStatus beginTransaction(std::shared_ptr<sqlite3> &db)
{
    (void)db;
    if (g_useMockBeginTransactionFailure) {
        return CompConfigServiceStatus::DB_ERROR;
    }
    return g_mockBeginTransactionResult;
}

inline CompConfigServiceStatus commitTransaction(std::shared_ptr<sqlite3> &db)
{
    (void)db;
    if (g_useMockCommitTransactionFailure) {
        return CompConfigServiceStatus::DB_ERROR;
    }
    return g_mockCommitTransactionResult;
}

inline CompConfigServiceStatus rollbackTransaction(std::shared_ptr<sqlite3> &db)
{
    (void)db;
    return g_mockRollbackTransactionResult;
}

inline CompConfigServiceStatus batchDeleteAppVersionByBundles(std::shared_ptr<sqlite3> &db,
    const std::vector<std::string> &bundleNames)
{
    (void)db;
    (void)bundleNames;
    if (g_useMockBatchDeleteAppVersionFailure) {
        return CompConfigServiceStatus::DB_ERROR;
    }
    return g_mockBatchDeleteAppVersionResult;
}

inline CompConfigServiceStatus batchDeleteProcessedConfigByBundles(std::shared_ptr<sqlite3> &db,
    const std::vector<std::string> &bundleNames)
{
    (void)db;
    (void)bundleNames;
    if (g_useMockBatchDeleteProcessedConfigFailure) {
        return CompConfigServiceStatus::DB_ERROR;
    }
    return g_mockBatchDeleteProcessedConfigResult;
}

inline CompConfigServiceStatus batchInsertOrUpdateAppVersion(std::shared_ptr<sqlite3> &db,
    const std::vector<AppVersionData> &versions, bool clearBeforeInsert = false)
{
    (void)db;
    (void)versions;
    (void)clearBeforeInsert;
    if (g_useMockBatchInsertOrUpdateAppVersionFailure) {
        return CompConfigServiceStatus::DB_ERROR;
    }
    return g_mockBatchInsertOrUpdateAppVersionResult;
}

inline CompConfigServiceStatus getAllAppVersion(std::shared_ptr<sqlite3> &db,
    std::vector<AppVersionData> &versions)
{
    (void)db;
    versions = g_mockAppVersionData;
    return g_mockGetAllAppVersionResult;
}

inline CompConfigServiceStatus createProcessedConfigTable(std::shared_ptr<sqlite3> &db)
{
    (void)db;
    return CompConfigServiceStatus::OK;
}

inline CompConfigServiceStatus insertProcessedConfig(std::shared_ptr<sqlite3> &db, const ProcessedConfigData &data)
{
    (void)db;
    (void)data;
    return CompConfigServiceStatus::OK;
}

inline CompConfigServiceStatus batchInsertProcessedConfig(std::shared_ptr<sqlite3> &db,
    const std::vector<ProcessedConfigData> &configs)
{
    (void)db;
    (void)configs;
    return CompConfigServiceStatus::OK;
}

inline CompConfigServiceStatus getProcessedConfigByBundle(std::shared_ptr<sqlite3> &db,
    const std::string &bundleName, std::vector<ProcessedConfigData> &configs)
{
    (void)db;
    (void)bundleName;
    (void)configs;
    return CompConfigServiceStatus::OK;
}

inline CompConfigServiceStatus batchInsertRawSystemConfig(std::shared_ptr<sqlite3> &db,
    const std::vector<RawSystemConfigData> &configs)
{
    (void)db;
    (void)configs;
    return g_mockBatchInsertRawSystemConfigResult;
}

}

}

namespace OHOS {
namespace CompConfigDataStorageMock {

using AppVersionData = OHOS::CompConfigDataStorage::AppVersionData;
using ProcessedConfigData = OHOS::CompConfigDataStorage::ProcessedConfigData;
using RawSystemConfigData = OHOS::CompConfigDataStorage::RawSystemConfigData;

class CompConfigDataStorageMock : public CompConfigDataStorage::CompConfigDataStorage {
public:
    CompConfigDataStorageMock() {}
    ~CompConfigDataStorageMock() {}

    static CompConfigServiceStatus beginTransaction(std::shared_ptr<sqlite3> &db)
    {
        if (::OHOS::CompConfigDataStorage::g_useMockBeginTransactionFailure) {
            return CompConfigServiceStatus::DB_ERROR;
        }
        return CompConfigDataStorage::beginTransaction(db);
    }

    static CompConfigServiceStatus commitTransaction(std::shared_ptr<sqlite3> &db)
    {
        if (::OHOS::CompConfigDataStorage::g_useMockCommitTransactionFailure) {
            return CompConfigServiceStatus::DB_ERROR;
        }
        return CompConfigDataStorage::commitTransaction(db);
    }

    static CompConfigServiceStatus rollbackTransaction(std::shared_ptr<sqlite3> &db)
    {
        return CompConfigDataStorage::rollbackTransaction(db);
    }

    static CompConfigServiceStatus batchDeleteAppVersionByBundles(std::shared_ptr<sqlite3> &db,
        const std::vector<std::string> &bundleNames)
    {
        if (::OHOS::CompConfigDataStorage::g_useMockBatchDeleteAppVersionFailure) {
            return CompConfigServiceStatus::DB_ERROR;
        }
        return CompConfigDataStorage::batchDeleteAppVersionByBundles(db, bundleNames);
    }

    static CompConfigServiceStatus batchDeleteProcessedConfigByBundles(std::shared_ptr<sqlite3> &db,
        const std::vector<std::string> &bundleNames)
    {
        if (::OHOS::CompConfigDataStorage::g_useMockBatchDeleteProcessedConfigFailure) {
            return CompConfigServiceStatus::DB_ERROR;
        }
        return CompConfigDataStorage::batchDeleteProcessedConfigByBundles(db, bundleNames);
    }

    static CompConfigServiceStatus batchInsertOrUpdateAppVersion(std::shared_ptr<sqlite3> &db,
        const std::vector<AppVersionData> &versions, bool clearBeforeInsert = false)
    {
        if (::OHOS::CompConfigDataStorage::g_useMockBatchInsertOrUpdateAppVersionFailure) {
            return CompConfigServiceStatus::DB_ERROR;
        }
        return CompConfigDataStorage::batchInsertOrUpdateAppVersion(db, versions, clearBeforeInsert);
    }

    static CompConfigServiceStatus getAllAppVersion(std::shared_ptr<sqlite3> &db,
        std::vector<AppVersionData> &versions)
    {
        if (::OHOS::CompConfigDataStorage::g_useMockStorage) {
            versions = ::OHOS::CompConfigDataStorage::g_mockAppVersionData;
            return ::OHOS::CompConfigDataStorage::g_mockGetAllAppVersionResult;
        }
        return CompConfigDataStorage::getAllAppVersion(db, versions);
    }
};

}

}

#endif

#endif
