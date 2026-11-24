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

#include "bundle_config_processor.h"
#include "system_ability_definition.h"
#include "iservice_registry.h"
#include "bundle_mgr_interface.h"
#include "diag_reporter.h"
#include "comp_config_service_common.h"
#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#include "comp_config_service_test_mock.h"
#endif

using namespace OHOS::AppExecFwk;
using namespace OHOS;
using namespace OHOS::CompConfigCommon;

namespace OHOS {
namespace CompConfigService {
static const int BUNDLE_MANAGER_SA_ID = 401;

BundleConfigProcessor::BundleConfigProcessor(std::shared_ptr<CompConfigStorage> storage)
    : storage_(storage)
{
    if (!storage_ || !storage_->IsConstructionSuccessful()) {
        MDC_LOGE_REPORT("CompConfigStorage is null or not constructed successfully");
    }
}

// May move this function to a separate static utility class during future refactoring
// Kept here for now to limit the code blast radius
sptr<AppExecFwk::IBundleMgr> BundleConfigProcessor::GetBundleManager()
{
#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
    if (g_useMockBundleMgr) {
        return OHOS::CompConfigService::GetMockBundleManager();
    }
#endif
    auto systemAbilityManager = OHOS::SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    if (systemAbilityManager == nullptr) {
        MDC_LOGE_REPORT("Failed to get Bundle Manager instance");
        return nullptr;
    }
    auto bundleMgrSa = systemAbilityManager->GetSystemAbility(BUNDLE_MANAGER_SA_ID);
    if (bundleMgrSa == nullptr) {
        MDC_LOGE_REPORT("Failed to get Bundle Manager system ability");
        return nullptr;
    }
    sptr<AppExecFwk::IBundleMgr> bundleMgr = OHOS::iface_cast<AppExecFwk::IBundleMgr>(bundleMgrSa);
    if (bundleMgr == nullptr) {
        MDC_LOGE_REPORT("Failed to cast to Bundle Manager interface");
        return nullptr;
    }
    return bundleMgr;
}

CompConfigServiceStatus BundleConfigProcessor::ProcessBundles()
{
    MDC_LOGI("Starting bundle config processing");
    CompConfigServiceStatus ret = BuildDeveloperConfig();
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to get developer config, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }
    ret = ParseBundleInfo();
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to parse bundle info, ret: %{public}d", static_cast<int>(ret));
        return ret;
    }

    auto [retVersion, appVersions] = GenerateAndSaveAppVersions();
    if (retVersion != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to generate and save app versions, ret: %{public}d", static_cast<int>(retVersion));
        return retVersion;
    }
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus BundleConfigProcessor::BuildDeveloperConfig(
    const std::vector<OHOS::AppExecFwk::ProfileType> &profileTypes)
{
    MDC_LOGI("Developer config processing for %{public}zu profile types", profileTypes.size());
    std::vector<JsonProfileInfo> profileInfos;
    auto bundleMgr = GetBundleManager();
    if (bundleMgr == nullptr) {
        MDC_LOGE_REPORT("Bundle Manager is not available");
        return CompConfigServiceStatus::INTERNAL_ERROR;
    }

    std::vector<JsonProfileInfo> allProfileInfos;
    std::map<std::string, JsonProfile> bundleProfilesMap;

    for (auto profileType : profileTypes) {
        MDC_LOGI("Requesting profiles for profile type: %{public}d", profileType);
        std::vector<JsonProfileInfo> profileInfos;
        int ret = bundleMgr->GetAllJsonProfile(profileType, DEFAULT_USER_ID, profileInfos);
        if (ret != 0) {
            MDC_LOGE_REPORT("Failed to get profiles for profile type: %{public}d", profileType);
            return CompConfigServiceStatus::INTERNAL_ERROR;
        }
        allProfileInfos.insert(allProfileInfos.end(), profileInfos.begin(), profileInfos.end());
    }

    for (const auto &profileInfo : allProfileInfos) {
        if (profileInfo.bundleName.empty()) {
            MDC_LOGW("Skipping profile with empty bundle name for profile type: %{public}d",
                profileInfo.profileType);
            continue;
        }
        if (profileInfo.profile.empty()) {
            MDC_LOGW("Skipping empty profile for bundle: %{public}s, profile type: %{public}d",
                profileInfo.bundleName.c_str(), profileInfo.profileType);
            continue;
        }
        MDC_LOGI("Processing profile for bundle: %{public}s, profile type: %{public}d", profileInfo.bundleName.c_str(),
            profileInfo.profileType);
        auto it = bundleProfilesMap.find(profileInfo.bundleName);
        if (it == bundleProfilesMap.end()) {
            JsonProfile jsonProfile;
            jsonProfile.bundleName = profileInfo.bundleName;
            bundleProfilesMap[profileInfo.bundleName] = std::move(jsonProfile);
            it = bundleProfilesMap.find(profileInfo.bundleName);
        }
        it->second.profileContents[static_cast<OHOS::AppExecFwk::ProfileType>(profileInfo.profileType)] =
            profileInfo.profile;
    }
    for (auto &pair : bundleProfilesMap) {
        jsonProfilesMap_[pair.first] = {std::move(pair.second)};
    }
    MDC_LOGI("Completed processing developer profiles, total bundles with profiles: %{public}zu",
        jsonProfilesMap_.size());
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus BundleConfigProcessor::ParseBundleInfo()
{
    MDC_LOGI("Starting to parse bundle info");
    std::vector<OHOS::AppExecFwk::ApplicationInfo> appInfos;
    std::vector<BundleVersionInfo> bundleInfos = GetAllBundleInfo(appInfos);
    if (bundleInfos.empty()) {
        MDC_LOGE_REPORT("No bundle info retrieved");
        return CompConfigServiceStatus::INTERNAL_ERROR;
    }
    for (const auto &bundleInfo : bundleInfos) {
        if (bundleInfo.bundleName.empty()) {
            MDC_LOGW("Skipping bundle info with empty bundle name");
            continue;
        }
        bundleNameToVersion_[bundleInfo.bundleName] = bundleInfo.versionCode;
    }
    MDC_LOGI("Completed parsing bundle info, total bundles: %{public}zu", bundleNameToVersion_.size());
    return CompConfigServiceStatus::OK;
}

std::vector<BundleVersionInfo> BundleConfigProcessor::GetAllBundleInfo(
    std::vector<OHOS::AppExecFwk::ApplicationInfo> &appInfos)
{
    std::vector<BundleVersionInfo> bundleInfos = {};
    auto bundleMgr = GetBundleManager();
    if (bundleMgr == nullptr) {
        MDC_LOGE_REPORT("Bundle Manager is not available");
        return bundleInfos;
    }
    auto flag = static_cast<int32_t>(AppExecFwk::GetApplicationFlag::GET_APPLICATION_INFO_WITH_DISABLE);
    auto ret = bundleMgr->GetApplicationInfosV9(flag, DEFAULT_USER_ID, appInfos);
    if (ret != 0) {
        MDC_LOGE_REPORT("Failed to get all application info, ret: %{public}d", ret);
        return bundleInfos;
    }
    unSupportedAppBundles_.clear();
    for (const auto &appInfo : appInfos) {
        if (appInfo.bundleName.empty()) {
            continue;
        }
        if (!checkAppSupported(appInfo)) {
            unSupportedAppBundles_.push_back(appInfo.bundleName);
            continue;
        }
        BundleVersionInfo bundleInfo;
        bundleInfo.versionCode = appInfo.versionCode;
        bundleInfo.bundleName = appInfo.bundleName;
        bundleInfos.push_back(std::move(bundleInfo));
    }
    MDC_LOGI("Retrieved bundle info for %{public}zu apps, skipped unSupported apps: %{public}zu",
             bundleInfos.size(), unSupportedAppBundles_.size());
    return bundleInfos;
}

BundleConfigProcessor::AppVersionResult BundleConfigProcessor::GenerateAndSaveAppVersions(bool autoSave)
{
    MDC_LOGI("Starting to generate app version data");
    AppVersionList versionDataList;
    versionDataList.reserve(bundleNameToVersion_.size());
    for (const auto &pair : bundleNameToVersion_) {
        std::string bundleName = pair.first;
        int versionCode = pair.second;
        bool hasProfileOverride = false;
        auto it = jsonProfilesMap_.find(bundleName);
        if (it != jsonProfilesMap_.end() && !it->second.empty()) {
            hasProfileOverride = true;
        }
        OHOS::CompConfigService::AppVersionData versionData;
        versionData.bundleName = bundleName;
        versionData.versionCode = versionCode;
        versionData.hasProfileOverride = hasProfileOverride;

        versionDataList.push_back(std::move(versionData));
    }
    MDC_LOGI("Generated app version data for %{public}zu bundles", versionDataList.size());

    if (!autoSave) {
        return { CompConfigServiceStatus::OK, versionDataList };
    }
    TransactionGuard guard(storage_);
    if (!guard.IsBeginSuccess()) {
        MDC_LOGE_REPORT("Failed to begin transaction");
        return { CompConfigServiceStatus::DB_ERROR, versionDataList };
    }
    CompConfigServiceStatus ret = storage_->ClearAppVersionTable();
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to clear app version table, ret=%{public}d", static_cast<int>(ret));
        return { ret, versionDataList };
    }
    ret = storage_->BatchInsertOrUpdateAppVersion(versionDataList);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to save app version data, ret=%{public}d", static_cast<int>(ret));
        return { ret, versionDataList };
    }
    guard.Commit();
    MDC_LOGI("Saved app version data successfully");
    return { ret, versionDataList };
}
} // namespace CompConfigService
} // namespace OHOS