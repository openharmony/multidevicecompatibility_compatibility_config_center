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
using namespace OHOS::CompConfigCommon;

namespace {
void DiffBundles(const std::vector<std::string> &currentBundles, const std::vector<std::string> &storedBundles,
    std::vector<std::string> &deleteList, std::vector<std::string> &newList, std::vector<std::string> &commonList)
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
CompConfigServiceStatus BundleCorrectionProcessor::PerformBundleCorrection(std::shared_ptr<sqlite3> &db)
{
    MDC_LOGI("Starting bundle correction process");
    CompConfigServiceStatus ret = LoadCurrentBundleInfo(db);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE("Failed to load current bundle info, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }
    ret = LoadStoredAppVersions(db);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE("Failed to load stored app versions, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }
    ret = CompareAndCorrectBundles(db);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE("Failed to compare and correct bundles, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }
    MDC_LOGI("Completed bundle correction process successfully");
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus BundleCorrectionProcessor::LoadCurrentBundleInfo(std::shared_ptr<sqlite3> &db)
{
    BundleConfigProcessor configProcessor(db);
    CompConfigServiceStatus retBundleInfo = configProcessor.ParseBundleInfo();
    if (retBundleInfo != CompConfigServiceStatus::OK) {
        MDC_LOGE("Failed to parse current bundle info, ret: %{public}d", static_cast<int>(retBundleInfo));
        return retBundleInfo;
    }
    auto [ret, appVersions] = configProcessor.GenerateAndSaveAppVersions(false);

    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE("Failed to generate current bundle version map, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }

    currentBundleVersionMap_.clear();
    for (const auto &appVersion : appVersions) {
        CompConfigDataStorage::AppVersionData data;
        data.bundle_name = appVersion.bundle_name;
        data.version = appVersion.version;
        data.has_profile_override = appVersion.has_profile_override;
        currentBundleVersionMap_[appVersion.bundle_name] = data;
        MDC_LOGI(
            "Loaded current bundle version - Bundle: %{public}s, Version: %{public}s, HasProfileOverride: %{public}d",
            appVersion.bundle_name.c_str(), appVersion.version.c_str(), appVersion.has_profile_override);
    }
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus BundleCorrectionProcessor::LoadStoredAppVersions(std::shared_ptr<sqlite3> &db)
{
    std::vector<OHOS::CompConfigDataStorage::AppVersionData> appVersions;
    auto storage = std::make_shared<OHOS::CompConfigDataStorage::CompConfigDataStorage>();
    CompConfigServiceStatus ret = storage->getAllAppVersion(db, appVersions);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE("Failed to load stored app versions from database, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }
    storedAppVersionMap_.clear();
    for (const auto &appVersion : appVersions) {
        storedAppVersionMap_[appVersion.bundle_name] = appVersion;
    }
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus BundleCorrectionProcessor::CompareAndCorrectBundles(std::shared_ptr<sqlite3> &db)
{
    MDC_LOGI("Comparing current bundle versions with stored app versions");
    std::vector<std::string> currentBundles;
    std::vector<std::string> storedBundles;

    for (const auto &[bundleName, bundle] : currentBundleVersionMap_) {
        currentBundles.push_back(bundle.bundle_name);
        MDC_LOGI("Current bundle - Name: %{public}s, Version: %{public}s", bundle.bundle_name.c_str(),
            bundle.version.c_str());
    }

    for (const auto &[bundleName, bundle] : storedAppVersionMap_) {
        storedBundles.push_back(bundle.bundle_name);
        MDC_LOGI("Stored bundle - Name: %{public}s, Version: %{public}s", bundle.bundle_name.c_str(),
            bundle.version.c_str());
    }

    std::vector<std::string> appVersionUpdateList_;
    std::vector<std::string> newBundleList_;
    std::vector<std::string> deleteBundleList_;

    std::vector<std::string> commonBundles;
    DiffBundles(currentBundles, storedBundles, deleteBundleList_, newBundleList_, commonBundles);

    for (const auto &bundleName : commonBundles) {
        bool hasProfileOverrideBothFalse = false;
        if (!storedAppVersionMap_[bundleName].has_profile_override &&
            !currentBundleVersionMap_[bundleName].has_profile_override) {
            hasProfileOverrideBothFalse = true;
        }
        if (hasProfileOverrideBothFalse) {
            appVersionUpdateList_.push_back(bundleName);
        } else {
            newBundleList_.push_back(bundleName);
            deleteBundleList_.push_back(bundleName);
        }
    }
    if (!deleteBundleList_.empty()) {
        auto storage = std::make_shared<OHOS::CompConfigDataStorage::CompConfigDataStorage>();
        CompConfigServiceStatus ret = storage->batchDeleteAppVersionByBundles(db, deleteBundleList_);
        if (ret != CompConfigServiceStatus::OK) {
            MDC_LOGE("Failed to delete app versions for bundles, ret: %{public}d", static_cast<int>(ret));
            return ret;
        }
        MDC_LOGI("Deleted app versions for bundles size %{public}zu", deleteBundleList_.size());
    }
    if (!newBundleList_.empty()) {
        MDC_LOGI("New bundles detected, but no specific action defined for new bundles in current logic");
    }
    if (!appVersionUpdateList_.empty()) {
        MDC_LOGI("New bundles detected, but no specific action defined for new bundles in current logic");
    }

    return CompConfigServiceStatus::OK;
}
}
}