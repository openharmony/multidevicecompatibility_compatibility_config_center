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

#include "bundle_correction_processor.h"
#include "log_util.h"
#include <sstream>
#include <algorithm>
#include <unordered_set>
#include "bundle_config_processor.h"
#include "system_ability_definition.h"
#include "iservice_registry.h"
#include "bundle_mgr_interface.h"
#include "bundle_mgr_proxy.h"
#include <thread>
#include <chrono>
#include <fstream>

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#include "comp_config_service_test_mock.h"
#include "bundle_correction_processor_mock.h"
#include "bundle_config_processor_mock.h"
#include "mock_storage.h"
using namespace OHOS::CompConfigService;
#define BundleConfigProcessor BundleConfigProcessorMock
#define CompConfigDataStorage CompConfigDataStorageMock
#endif

using namespace OHOS::CompConfigCommon;

namespace {
void DiffBundles(const std::vector<std::string> &currentBundles, const std::vector<std::string> &storedBundles,
                 std::vector<std::string> &deleteList, std::vector<std::string> &newList,
                 std::vector<std::string> &commonList)
{
    std::unordered_set<std::string> currentSet(currentBundles.begin(), currentBundles.end());
    std::unordered_set<std::string> storedSet(storedBundles.begin(), storedBundles.end());

    for (const auto &s : storedSet) {
        if (currentSet.find(s) == currentSet.end()) {
            deleteList.push_back(s);
        }
    }

    for (const auto &c : currentSet) {
        if (storedSet.find(c) == storedSet.end()) {
            newList.push_back(c);
        } else {
            commonList.push_back(c);
        }
    }
}
}

namespace OHOS {
namespace CompConfigService {
CompConfigServiceStatus BundleCorrectionProcessor::PerformBundleCorrection(
    std::shared_ptr<sqlite3> db, std::shared_ptr<AppExecFwk::EventHandler> eventHandler)
{
    MDC_LOGI("Starting bundle correction process");
    CompConfigServiceStatus ret = LoadCurrentBundleInfo(db);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to load current bundle info, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }
    ret = LoadStoredAppVersions(db);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to load stored app versions, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }
    ret = CompareAndCorrectBundles(db, eventHandler);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to compare and correct bundles, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }
    MDC_LOGI("Completed bundle correction process successfully");
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus BundleCorrectionProcessor::LoadCurrentBundleInfo(std::shared_ptr<sqlite3> db)
{
    BundleConfigProcessor configProcessor(db);
    CompConfigServiceStatus retBundleInfo = configProcessor.ParseBundleInfo();
    if (retBundleInfo != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to parse current bundle info, ret: %{public}d", static_cast<int>(retBundleInfo));
        return retBundleInfo;
    }
    CompConfigServiceStatus retBuildDevConfigStatus = configProcessor.BuildDeveloperConfig();
    if (retBuildDevConfigStatus != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to get developer config, ret: %{public}d", static_cast<int>(retBuildDevConfigStatus));
        return retBuildDevConfigStatus;
    }
    auto [ret, appVersions] = configProcessor.GenerateAndSaveAppVersions(false);

    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to generate current bundle version map, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }

    currentBundleVersionMap_.clear();
    for (const auto &appVersion : appVersions) {
        CompConfigDataStorage::AppVersionData data;
        data.bundle_name = appVersion.bundle_name;
        data.version_code = appVersion.version_code;
        data.has_profile_override = appVersion.has_profile_override;
        currentBundleVersionMap_[appVersion.bundle_name] = data;
        MDC_LOGI("Loaded current bundle version - Bundle: "
                 "%{public}s, VersionCode: %{public}d, HasProfileOverride: %{public}d",
                 appVersion.bundle_name.c_str(), appVersion.version_code, appVersion.has_profile_override);
    }

    unSupportedAppBundles_ = configProcessor.GetUnSupportedAppBundleNames();
    MDC_LOGI("Loaded unSupportedAppBundles_ count: %{public}zu", unSupportedAppBundles_.size());
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus BundleCorrectionProcessor::LoadStoredAppVersions(std::shared_ptr<sqlite3> db)
{
    std::vector<OHOS::CompConfigDataStorage::AppVersionData> appVersions;
    auto storage = std::make_shared<OHOS::CompConfigDataStorage::CompConfigDataStorage>();
    CompConfigServiceStatus ret = storage->getAllAppVersion(db, appVersions);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to load stored app versions from database, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }
    storedAppVersionMap_.clear();
    for (const auto &appVersion : appVersions) {
        storedAppVersionMap_[appVersion.bundle_name] = appVersion;
    }
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus BundleCorrectionProcessor::CompareAndCorrectBundles(
    std::shared_ptr<sqlite3> db, std::shared_ptr<AppExecFwk::EventHandler> eventHandler)
{
    MDC_LOGI("Comparing current bundle versions with stored app versions");
    std::vector<std::string> currentBundles;
    std::vector<std::string> storedBundles;

    for (const auto &[bundleName, bundle] : currentBundleVersionMap_) {
        currentBundles.push_back(bundle.bundle_name);
    }

    for (const auto &[bundleName, bundle] : storedAppVersionMap_) {
        storedBundles.push_back(bundle.bundle_name);
    }

    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;
    DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);

    return ProcessCorrectionLists(db, deleteList, newList, appVersionUpdateList, eventHandler);
}

void BundleCorrectionProcessor::DiffAndClassifyBundles(const std::vector<std::string> &currentBundles,
                                                       const std::vector<std::string> &storedBundles,
                                                       std::vector<std::string> &deleteList,
                                                       std::vector<std::string> &newList,
                                                       std::vector<std::string> &appVersionUpdateList)
{
    std::vector<std::string> commonBundles;
    DiffBundles(currentBundles, storedBundles, deleteList, newList, commonBundles);

    for (const auto &bundleName : commonBundles) {
        bool hasProfileOverrideBothFalse = !storedAppVersionMap_[bundleName].has_profile_override &&
                                           !currentBundleVersionMap_[bundleName].has_profile_override;
        if (hasProfileOverrideBothFalse) {
            appVersionUpdateList.push_back(bundleName);
        } else {
            newList.push_back(bundleName);
            deleteList.push_back(bundleName);
        }
    }

    MDC_LOGI("Bundle correction summary - Delete: %{public}zu, New: %{public}zu, Update: %{public}zu",
             deleteList.size(), newList.size(), appVersionUpdateList.size());
}

CompConfigServiceStatus BundleCorrectionProcessor::ProcessCorrectionLists(
    std::shared_ptr<sqlite3> db, const std::vector<std::string> &deleteList, const std::vector<std::string> &newList,
    const std::vector<std::string> &appVersionUpdateList, std::shared_ptr<AppExecFwk::EventHandler> eventHandler)
{
    if (!deleteList.empty()) {
        CompConfigServiceStatus ret = HandleDeleteList(db, deleteList, unSupportedAppBundles_);
        if (ret != CompConfigServiceStatus::OK) {
            return ret;
        }
    }
    if (!newList.empty()) {
        MDC_LOGI("Processing new bundles, count: %{public}zu", newList.size());
        for (const auto &bundleName : newList) {
            SingleBundleUpdate::UpdateSingleBundle(bundleName, storage_, eventHandler);
        }
    }
    if (!appVersionUpdateList.empty()) {
        MDC_LOGI("Processing app version updates, count: %{public}zu", appVersionUpdateList.size());
        std::vector<CompConfigDataStorage::AppVersionData> updateVersions;
        for (const auto &bundleName : appVersionUpdateList) {
            auto it = currentBundleVersionMap_.find(bundleName);
            if (it != currentBundleVersionMap_.end()) {
                updateVersions.push_back(it->second);
            }
        }
        if (!updateVersions.empty()) {
            CompConfigServiceStatus ret =
                OHOS::CompConfigDataStorage::CompConfigDataStorage::batchInsertOrUpdateAppVersion(db, updateVersions);
            if (ret != CompConfigServiceStatus::OK) {
                MDC_LOGE_REPORT("Failed to batch update app versions, ret: %{public}d", static_cast<int>(ret));
                return ret;
            }
            MDC_LOGI("Updated app versions for %{public}zu bundles", updateVersions.size());
        }
    }
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus BundleCorrectionProcessor::HandleDeleteList(
    std::shared_ptr<sqlite3> db, const std::vector<std::string> &deleteList,
    const std::vector<std::string> &systemAppBundles)
{
    std::vector<std::string> finalDeleteList = deleteList;
    for (const auto &[bundleName, versionData] : storedAppVersionMap_) {
        if (std::find(systemAppBundles.begin(), systemAppBundles.end(), bundleName) != systemAppBundles.end()) {
            if (std::find(finalDeleteList.begin(), finalDeleteList.end(), bundleName) == finalDeleteList.end()) {
                finalDeleteList.push_back(bundleName);
                MDC_LOGI("Found system app unexpectedly in appversion, will delete: %{public}s", bundleName.c_str());
            }
        }
    }

    if (finalDeleteList.empty()) {
        MDC_LOGI("No bundles to delete");
        return CompConfigServiceStatus::OK;
    }

    CompConfigServiceStatus ret = OHOS::CompConfigDataStorage::CompConfigDataStorage::beginTransaction(db);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to begin transaction, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }
    ret = OHOS::CompConfigDataStorage::CompConfigDataStorage::batchDeleteAppVersionByBundles(db, finalDeleteList);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to delete app versions, ret: %{public}d", static_cast<int>(ret));
        OHOS::CompConfigDataStorage::CompConfigDataStorage::rollbackTransaction(db);
        return ret;
    }
    ret = OHOS::CompConfigDataStorage::CompConfigDataStorage::batchDeleteProcessedConfigByBundles(db, finalDeleteList);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to delete processed configs, ret: %{public}d", static_cast<int>(ret));
        OHOS::CompConfigDataStorage::CompConfigDataStorage::rollbackTransaction(db);
        return ret;
    }
    ret = OHOS::CompConfigDataStorage::CompConfigDataStorage::commitTransaction(db);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to commit transaction, ret: %{public}d", static_cast<int>(ret));
        OHOS::CompConfigDataStorage::CompConfigDataStorage::rollbackTransaction(db);
        return ret;
    }
    MDC_LOGI("Deleted app versions and processed configs for %{public}zu bundles", finalDeleteList.size());
    return CompConfigServiceStatus::OK;
}
}
}

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#undef BundleConfigProcessor
#undef CompConfigDataStorage
#endif