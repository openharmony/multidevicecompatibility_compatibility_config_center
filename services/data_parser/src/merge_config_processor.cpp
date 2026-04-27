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

#include "merge_config_processor.h"
#include "log_util.h"
#include <sstream>
#include <fstream>
#include <map>

namespace OHOS {
namespace CompConfigService {
using namespace OHOS::CompConfigCommon;

MergeConfigProcessor::MergeConfigProcessor(std::shared_ptr<sqlite3> db, BundleConfigProcessor &bundleProcessor,
    const std::vector<ConfigMeta> &configMetas)
    : db_(db), bundleProcessor_(&bundleProcessor), configMetas_(configMetas)
{
    if (!db_) {
        MDC_LOGE("Database pointer is null");
    }
    if (!bundleProcessor_) {
        MDC_LOGE("BundleConfigProcessor pointer is null");
    }

    for (const auto &meta : configMetas_) {
        std::string prefixNamespace = meta.namespace_.empty() ? "" : meta.namespace_ + ":";
        for (const auto &key : meta.appSpaceVisibleKeys) {
            appSpaceVisibleKeysSet_.insert(prefixNamespace + key);
        }
    }
    MDC_LOGI("Initialized MergeConfigProcessor with %{public}zu config metas and %{public}zu app space visible keys",
        configMetas_.size(), appSpaceVisibleKeysSet_.size());
}

bool MergeConfigProcessor::SaveProcessedConfigList(
    const std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> &configs)
{
    OHOS::CompConfigDataStorage::CompConfigDataStorage storage;
    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> configCopy = configs;
    CompConfigServiceStatus ret = storage.batchInsertProcessedConfig(db_, configCopy);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE("Failed to save processed config list, ret: %{public}d", static_cast<int>(ret));
        return false;
    }
    MDC_LOGI("Saved %{public}zu processed configs to database successfully", configs.size());
    return true;
}

CompConfigServiceStatus MergeConfigProcessor::processMergeConfigs()
{
    MDC_LOGI("Starting to process merge configs");
    if (!db_ || !bundleProcessor_) {
        MDC_LOGE("Invalid param");
        return CompConfigServiceStatus::INVALID_PARAM;
    }

    auto allBundles = bundleProcessor_->GetBundleNameToVersion();
    auto jsonProfilesMap = bundleProcessor_->GetAllJsonProfiles();
    MDC_LOGI("Processing %{public}zu bundles", allBundles.size());

    CompConfigServiceStatus finalRet = CompConfigServiceStatus::OK;
    OHOS::CompConfigDataStorage::CompConfigDataStorage storage;

    std::vector<std::string> bundleNames;
    for (const auto &[bundleName, version] : allBundles) {
        bundleNames.push_back(bundleName);
    }

    std::map<std::string, std::vector<OHOS::CompConfigDataStorage::RawSystemConfigData>> systemConfigsMap;
    storage.batchGetRawSystemConfigByBundles(db_, bundleNames, systemConfigsMap);

    static const std::vector<OHOS::CompConfigDataStorage::RawSystemConfigData> emptyConfigs;
    for (auto &[bundleName, version] : allBundles) {
        auto sysIt = systemConfigsMap.find(bundleName);
        bool hasSysConfig = (sysIt != systemConfigsMap.end());
        auto &systemConfigs = hasSysConfig ? sysIt->second : emptyConfigs;

        auto devProfileIt = jsonProfilesMap.find(bundleName);
        bool hasDevConfig = (devProfileIt != jsonProfilesMap.end() && !devProfileIt->second.empty());

        CompConfigServiceStatus ret;
        if (hasDevConfig) {
            std::string systemContent = hasSysConfig ? systemConfigs[0].value : "";
            ret = MergeDevAndSystemConfig(bundleName, devProfileIt->second, systemContent);
        } else if (hasSysConfig) {
            ret = ProcessSystemDirect(bundleName, systemConfigs);
        } else {
            continue;
        }

        if (ret != CompConfigServiceStatus::OK) {
            finalRet = ret;
        }
    }

    MDC_LOGI("Completed processing merge configs");
    return finalRet;
}

CompConfigServiceStatus MergeConfigProcessor::MergeDevAndSystemConfig(const std::string &bundleName,
    const std::vector<JsonProfile> &devProfiles, const std::string &systemContent)
{
    for (const auto &jsonProfile : devProfiles) {
        for (const auto &[type, appContent] : jsonProfile.profileContents) {
            auto [mergeRet, mergedConfig] = MergeAppAndSystemConfig(appContent, systemContent, type);
            if (mergeRet != CompConfigServiceStatus::OK) {
                MDC_LOGW("Merge failed for bundle: %{public}s, type: %{public}d", bundleName.c_str(),
                    static_cast<int>(type));
                return mergeRet;
            }
            if (mergedConfig.empty()) {
                continue;
            }
            auto processedConfigs = ConvertJsonToProcessedConfig(mergedConfig, bundleName);
            if (!processedConfigs.empty() && !SaveProcessedConfigList(processedConfigs)) {
                return CompConfigServiceStatus::DB_INSERT_FAILED;
            }
        }
    }
    return CompConfigServiceStatus::OK;
}

CompConfigServiceStatus MergeConfigProcessor::ProcessSystemDirect(const std::string &bundleName,
    const std::vector<OHOS::CompConfigDataStorage::RawSystemConfigData> &systemConfigs)
{
    for (const auto &systemConfig : systemConfigs) {
        auto processedConfigs = ConvertJsonToProcessedConfig(systemConfig.value, bundleName);
        if (!processedConfigs.empty() && !SaveProcessedConfigList(processedConfigs)) {
            return CompConfigServiceStatus::DB_INSERT_FAILED;
        }
    }
    return CompConfigServiceStatus::OK;
}

std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> MergeConfigProcessor::ConvertJsonToProcessedConfig(
    const std::string &jsonStr, const std::string &bundleName)
{
    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> result;
    cJSON *root = cJSON_Parse(jsonStr.c_str());
    if (root == nullptr) {
        MDC_LOGE("Failed to parse JSON string for bundle: %{public}s", bundleName.c_str());
        return result;
    }

    cJSON *item = root->child;
    while (item != nullptr) {
        OHOS::CompConfigDataStorage::ProcessedConfigData configData;
        configData.bundle_name = bundleName;
        configData.key_name = item->string ? item->string : "";
        if (cJSON_IsString(item)) {
            configData.value = item->valuestring ? item->valuestring : "";
        } else if (cJSON_IsNumber(item)) {
            configData.value = std::to_string(item->valueint);
        } else if (cJSON_IsBool(item)) {
            configData.value = item->valueint ? "true" : "false";
        } else {
            configData.value = cJSON_PrintUnformatted(item);
        }
        configData.is_app_space_visible =
            appSpaceVisibleKeysSet_.find(configData.key_name) != appSpaceVisibleKeysSet_.end();
        result.push_back(configData);
        item = item->next;
    }
    cJSON_Delete(root);
    return result;
}

bool MergeConfigProcessor::ParseRawConfigAsJson(const std::string &jsonString)
{
    cJSON *root = cJSON_Parse(jsonString.c_str());
    if (root == nullptr) {
        MDC_LOGE("Failed to parse raw config string as JSON");
        return false;
    }
    cJSON_Delete(root);
    return true;
}

std::pair<CompConfigServiceStatus, std::string> MergeConfigProcessor::MergeAppAndSystemConfig(
    const std::string &appConfigJson, const std::string &systemConfigJson, OHOS::AppExecFwk::ProfileType type)
{
    MDC_LOGI("MergeAppAndSystemConfig called, type: %{public}d", static_cast<int>(type));

    switch (type) {
        case OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE:
            return MergeEasyGoProfile(appConfigJson, systemConfigJson);
        default:
            MDC_LOGW("Unknown profile type: %{public}d", static_cast<int>(type));
            return { CompConfigServiceStatus::INVALID_PARAM, "" };
    }
}

std::pair<CompConfigServiceStatus, std::string> MergeConfigProcessor::MergeEasyGoProfile(
    const std::string &appConfigJson, const std::string &systemConfigJson)
{
    MDC_LOGI("MergeEasyGoProfile return systemConfig for now");
    return { CompConfigServiceStatus::OK, systemConfigJson };
}
} // namespace CompConfigService
} // namespace OHOS