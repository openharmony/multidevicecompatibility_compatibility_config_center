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

#ifndef BUNDLE_CORRECTION_PROCESSOR_H
#define BUNDLE_CORRECTION_PROCESSOR_H

#include <string>
#include <vector>
#include <map>
#include <memory>
#include "bundle_config_processor.h"
#include "compconfigstorage.h"
#include "comp_config_storage.h"
#include "single_bundle_update.h"
#include "service_error_info.h"

namespace OHOS {
namespace CompConfigService {
class BundleCorrectionProcessor {
public:
    explicit BundleCorrectionProcessor(const std::shared_ptr<CompConfigStorage> compConfigStorage)
        : storage_(compConfigStorage) {}
    ~BundleCorrectionProcessor() = default;

    CompConfigServiceStatus PerformBundleCorrection(std::shared_ptr<sqlite3> db,
        std::shared_ptr<AppExecFwk::EventHandler> eventHandler = nullptr);

    std::map<std::string, CompConfigDataStorage::AppVersionData> GetStoredAppVersionMap() const
    {
        return storedAppVersionMap_;
    }
    std::map<std::string, CompConfigDataStorage::AppVersionData> GetCurrentBundleVersionMap() const
    {
        return currentBundleVersionMap_;
    }

    void DiffAndClassifyBundles(
        const std::vector<std::string> &currentBundles,
        const std::vector<std::string> &storedBundles,
        std::vector<std::string> &deleteList,
        std::vector<std::string> &newList,
        std::vector<std::string> &appVersionUpdateList);

    CompConfigServiceStatus ProcessCorrectionLists(
        std::shared_ptr<sqlite3> db,
        const std::vector<std::string> &deleteList,
        const std::vector<std::string> &newList,
        const std::vector<std::string> &appVersionUpdateList,
        std::shared_ptr<AppExecFwk::EventHandler> eventHandler = nullptr);

    CompConfigServiceStatus HandleDeleteList(std::shared_ptr<sqlite3> db,
        const std::vector<std::string> &deleteList, const std::vector<std::string> &systemAppBundles);

private:
    CompConfigServiceStatus LoadCurrentBundleInfo(std::shared_ptr<sqlite3> db);
    CompConfigServiceStatus LoadStoredAppVersions(std::shared_ptr<sqlite3> db);
    CompConfigServiceStatus CompareAndCorrectBundles(std::shared_ptr<sqlite3> db,
        std::shared_ptr<AppExecFwk::EventHandler> eventHandler = nullptr);

    const std::shared_ptr<CompConfigStorage> storage_;
    std::vector<CompConfigDataStorage::AppVersionData> bundleInfoList_;
    std::map<std::string, CompConfigDataStorage::AppVersionData> storedAppVersionMap_;
    std::map<std::string, CompConfigDataStorage::AppVersionData> currentBundleVersionMap_;
    std::vector<std::string> unSupportedAppBundles_;
};
} // namespace CompConfigService
} // namespace OHOS
#endif // BUNDLE_CORRECTION_PROCESSOR_H
