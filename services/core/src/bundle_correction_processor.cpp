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
using namespace OHOS::CompConfigService;
#define BundleConfigProcessor BundleConfigProcessorMock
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
    std::shared_ptr<AppExecFwk::EventHandler> eventHandler)
{
    MDC_LOGI("Starting bundle correction process");
    CompConfigServiceStatus ret = LoadCurrentBundleInfo();
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to load current bundle info, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }
    ret = LoadStoredAppVersions();
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to load stored app versions, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }
    ret = CompareAndCorrectBundles(eventHandler);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to compare and correct bundles, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }
    MDC_LOGI("Completed bundle correction process successfully");
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus BundleCorrectionProcessor::LoadCurrentBundleInfo()
{
    BundleConfigProcessor configProcessor(storage_);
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
        CompConfigService::AppVersionData data;
        data.bundleName = appVersion.bundleName;
        data.versionCode = appVersion.versionCode;
        data.hasProfileOverride = appVersion.hasProfileOverride;
        currentBundleVersionMap_[appVersion.bundleName] = data;
        MDC_LOGI("Loaded current bundle version - Bundle: "
                 "%{public}s, VersionCode: %{public}d, HasProfileOverride: %{public}d",
                 appVersion.bundleName.c_str(), appVersion.versionCode, appVersion.hasProfileOverride);
    }

    unSupportedAppBundles_ = configProcessor.GetUnSupportedAppBundleNames();
    MDC_LOGI("Loaded unSupportedAppBundles_ count: %{public}zu", unSupportedAppBundles_.size());
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus BundleCorrectionProcessor::LoadStoredAppVersions()
{
    std::vector<OHOS::CompConfigService::AppVersionData> appVersions;
    CompConfigServiceStatus ret = storage_->GetAllAppVersion(appVersions);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to load stored app versions from database, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }
    storedAppVersionMap_.clear();
    for (const auto &appVersion : appVersions) {
        storedAppVersionMap_[appVersion.bundleName] = appVersion;
    }
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus BundleCorrectionProcessor::CompareAndCorrectBundles(
    std::shared_ptr<AppExecFwk::EventHandler> eventHandler)
{
    MDC_LOGI("Comparing current bundle versions with stored app versions");
    std::vector<std::string> currentBundles;
    std::vector<std::string> storedBundles;

    for (const auto &[bundleName, bundle] : currentBundleVersionMap_) {
        currentBundles.push_back(bundle.bundleName);
    }

    for (const auto &[bundleName, bundle] : storedAppVersionMap_) {
        storedBundles.push_back(bundle.bundleName);
    }

    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;
    DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);

    return ProcessCorrectionLists(deleteList, newList, appVersionUpdateList, eventHandler);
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
        bool hasProfileOverrideBothFalse = !storedAppVersionMap_[bundleName].hasProfileOverride &&
            !currentBundleVersionMap_[bundleName].hasProfileOverride;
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
    const std::vector<std::string> &deleteList, const std::vector<std::string> &newList,
    const std::vector<std::string> &appVersionUpdateList,
    std::shared_ptr<AppExecFwk::EventHandler> eventHandler)
{
    if (!deleteList.empty()) {
        CompConfigServiceStatus ret = HandleDeleteList(deleteList, unSupportedAppBundles_);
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
        std::vector<CompConfigService::AppVersionData> updateVersions;
        for (const auto &bundleName : appVersionUpdateList) {
            auto it = currentBundleVersionMap_.find(bundleName);
            if (it != currentBundleVersionMap_.end()) {
                updateVersions.push_back(it->second);
            }
        }
        if (!updateVersions.empty()) {
            TransactionGuard guard(storage_);
            if (!guard.IsBeginSuccess()) {
                MDC_LOGE_REPORT("Failed to begin transaction");
                return CompConfigServiceStatus::DB_ERROR;
            }
            CompConfigServiceStatus ret = storage_->BatchInsertOrUpdateAppVersion(updateVersions);
            if (ret != CompConfigServiceStatus::OK) {
                MDC_LOGE_REPORT("Failed to batch update app versions, ret: %{public}d", static_cast<int>(ret));
                return ret;
            }
            guard.Commit();
            MDC_LOGI("Updated app versions for %{public}zu bundles", updateVersions.size());
        }
    }
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus BundleCorrectionProcessor::HandleDeleteList(
    const std::vector<std::string> &deleteList, const std::vector<std::string> &systemAppBundles)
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

    CompConfigServiceStatus ret = CompConfigServiceStatus::OK;
    TransactionGuard guard(storage_);
    if (!guard.IsBeginSuccess()) {
        MDC_LOGE_REPORT("Failed to begin transaction");
        return CompConfigServiceStatus::DB_ERROR;
    }
    ret = storage_->BatchDeleteAppVersionByBundles(finalDeleteList);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to delete app versions, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }
    ret = storage_->BatchDeleteProcessedConfigByBundles(finalDeleteList);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to delete processed configs, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }
    guard.Commit();
    MDC_LOGI("Deleted app versions and processed configs for %{public}zu bundles", finalDeleteList.size());
    return CompConfigServiceStatus::OK;
}
}
}

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#undef BundleConfigProcessor
#endif