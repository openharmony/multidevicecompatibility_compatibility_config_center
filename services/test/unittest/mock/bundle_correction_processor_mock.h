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

#ifndef BUNDLE_CORRECTION_PROCESSOR_MOCK_H
#define BUNDLE_CORRECTION_PROCESSOR_MOCK_H

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <sqlite3.h>
#include "bundle_correction_processor.h"

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK

namespace OHOS {
namespace CompConfigService {

inline CompConfigServiceStatus g_mockPerformBundleCorrectionResult = CompConfigServiceStatus::OK;
inline CompConfigServiceStatus g_mockLoadCurrentBundleInfoResult = CompConfigServiceStatus::OK;
inline CompConfigServiceStatus g_mockLoadStoredAppVersionsResult = CompConfigServiceStatus::OK;
inline CompConfigServiceStatus g_mockCompareAndCorrectBundlesResult = CompConfigServiceStatus::OK;
inline CompConfigServiceStatus g_mockProcessCorrectionListsResult = CompConfigServiceStatus::OK;
inline CompConfigServiceStatus g_mockHandleDeleteListResult = CompConfigServiceStatus::OK;
inline std::vector<std::string> g_mockUnSupportedAppBundles = {};
inline bool g_useMockBundleCorrectionProcessor = false;

class BundleCorrectionProcessorMock {
public:
    explicit BundleCorrectionProcessorMock(const std::shared_ptr<CompConfigStorage> compConfigStorage)
        : storage_(compConfigStorage) {}
    ~BundleCorrectionProcessorMock() = default;

    CompConfigServiceStatus PerformBundleCorrection(std::shared_ptr<sqlite3> db,
        std::shared_ptr<AppExecFwk::EventHandler> eventHandler = nullptr)
    {
        (void)db;
        (void)eventHandler;
        return g_mockPerformBundleCorrectionResult;
    }

    CompConfigServiceStatus LoadCurrentBundleInfo(std::shared_ptr<sqlite3> db)
    {
        (void)db;
        return g_mockLoadCurrentBundleInfoResult;
    }

    CompConfigServiceStatus LoadStoredAppVersions(std::shared_ptr<sqlite3> db)
    {
        (void)db;
        return g_mockLoadStoredAppVersionsResult;
    }

    CompConfigServiceStatus CompareAndCorrectBundles(std::shared_ptr<sqlite3> db,
        std::shared_ptr<AppExecFwk::EventHandler> eventHandler = nullptr)
    {
        (void)db;
        (void)eventHandler;
        return g_mockCompareAndCorrectBundlesResult;
    }

    CompConfigServiceStatus ProcessCorrectionLists(
        std::shared_ptr<sqlite3> db,
        const std::vector<std::string> &deleteList,
        const std::vector<std::string> &newList,
        const std::vector<std::string> &appVersionUpdateList,
        std::shared_ptr<AppExecFwk::EventHandler> eventHandler = nullptr)
    {
        (void)db;
        (void)deleteList;
        (void)newList;
        (void)appVersionUpdateList;
        (void)eventHandler;
        return g_mockProcessCorrectionListsResult;
    }

    CompConfigServiceStatus HandleDeleteList(std::shared_ptr<sqlite3> db,
        const std::vector<std::string> &deleteList, const std::vector<std::string> &systemAppBundles)
    {
        (void)db;
        (void)deleteList;
        (void)systemAppBundles;
        return g_mockHandleDeleteListResult;
    }

    void DiffAndClassifyBundles(
        const std::vector<std::string> &currentBundles,
        const std::vector<std::string> &storedBundles,
        std::vector<std::string> &deleteList,
        std::vector<std::string> &newList,
        std::vector<std::string> &appVersionUpdateList)
    {
        (void)currentBundles;
        (void)storedBundles;
        (void)deleteList;
        (void)newList;
        (void)appVersionUpdateList;
    }

    std::map<std::string, CompConfigDataStorage::AppVersionData> GetStoredAppVersionMap() const
    {
        return storedAppVersionMap_;
    }
    std::map<std::string, CompConfigDataStorage::AppVersionData> GetCurrentBundleVersionMap() const
    {
        return currentBundleVersionMap_;
    }

    std::map<std::string, CompConfigDataStorage::AppVersionData> storedAppVersionMap_;
    std::map<std::string, CompConfigDataStorage::AppVersionData> currentBundleVersionMap_;
    const std::shared_ptr<CompConfigStorage> storage_;
};

}
}

#endif

#endif
