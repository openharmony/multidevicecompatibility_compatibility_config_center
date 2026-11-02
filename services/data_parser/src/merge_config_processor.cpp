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

#include <sstream>
#include <fstream>
#include <map>
#include <memory>

#include "merge_config_processor.h"
#include "config_merger.h"
#include "config_meta_helper.h"
#include "comp_config_service_common.h"
#include "merge_config_common.h"
#include "parameters.h"
#include "device_helper.h"

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#include "mock_device_helper.h"
#define DeviceHelper OHOS::CompConfigCommon::DeviceHelperMock
#endif

namespace OHOS {
namespace CompConfigService {
using namespace OHOS::CompConfigCommon;

MergeConfigProcessor::MergeConfigProcessor(std::shared_ptr<sqlite3> db, BundleConfigProcessor &bundleProcessor,
    const std::vector<ConfigMeta> &configMetas)
    : db_(db), bundleProcessor_(&bundleProcessor), configMetas_(configMetas)
{
    if (!db_) {
        MDC_LOGE_REPORT("Database pointer is null");
    }
    if (!bundleProcessor_) {
        MDC_LOGE_REPORT("BundleConfigProcessor pointer is null");
    }

    std::string alternateDeviceType = DeviceHelper::GetAlternateModeDeviceType();
    for (const auto &meta : configMetas_) {
        std::string prefixNamespace = meta.namespace_.empty() ? "" : meta.namespace_ + ":";
        for (const auto &key : meta.appSpaceVisibleKeys) {
            appSpaceVisibleKeysSet_.insert(prefixNamespace + key);
            if (!alternateDeviceType.empty()) {
                appSpaceVisibleKeysSet_.insert(prefixNamespace + key + "_" + alternateDeviceType);
            }
        }
    }
    MDC_LOGI("Initialized MergeConfigProcessor with %{public}zu config metas and %{public}zu app space visible keys",
        configMetas_.size(), appSpaceVisibleKeysSet_.size());
}

bool MergeConfigProcessor::SaveProcessedConfigList(
    const ProcessedConfigList &configs)
{
    OHOS::CompConfigDataStorage::CompConfigDataStorage storage;
    ProcessedConfigList configCopy = configs;
    CompConfigServiceStatus ret = storage.batchInsertProcessedConfig(db_, configCopy);
    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to save processed config list, ret: %{public}d", static_cast<int>(ret));
        return false;
    }
    MDC_LOGI("Saved %{public}zu processed configs to database successfully", configs.size());
    return true;
}

CompConfigServiceStatus MergeConfigProcessor::processMergeConfigs()
{
    MDC_LOGI("Starting to process merge configs");
    if (!db_ || !bundleProcessor_) {
        MDC_LOGE_REPORT("Invalid param");
        return CompConfigServiceStatus::INVALID_PARAM;
    }

    auto allBundles = bundleProcessor_->GetBundleNameToVersion();
    auto jsonProfilesMap = bundleProcessor_->GetAllJsonProfiles();
    MDC_LOGI("Processing %{public}zu bundles", allBundles.size());

    OHOS::CompConfigDataStorage::CompConfigDataStorage storage;

    std::vector<std::string> bundleNames;
    for (const auto &[bundleName, version] : allBundles) {
        bundleNames.push_back(bundleName);
    }

    SystemConfigsMap systemConfigsMap;
    storage.batchGetRawSystemConfigByBundles(db_, bundleNames, systemConfigsMap);

    std::unordered_set<std::string> easyGoMappingKeys = ConfigMetaHelper::GetInstance().CollectEasyGoMappingKeys();

    auto allProcessedConfigs = ProcessBundlesForMerge(systemConfigsMap, jsonProfilesMap, easyGoMappingKeys);

    CompConfigServiceStatus commitRet = FullUpdateProcessedConfigs(db_, allProcessedConfigs);
    MDC_LOGI("Completed processing merge configs");
    return commitRet;
}

ProcessedConfigList MergeConfigProcessor::ProcessBundlesForMerge(
    const SystemConfigsMap& systemConfigsMap,
    const std::unordered_map<std::string, std::vector<JsonProfile>>& jsonProfilesMap,
    const std::unordered_set<std::string>& easyGoMappingKeys)
{
    ProcessedConfigList allProcessedConfigs;
    static const RawSystemConfigList emptyConfigs;

    auto allBundles = bundleProcessor_->GetBundleNameToVersion();
    for (auto &[bundleName, version] : allBundles) {
        auto sysIt = systemConfigsMap.find(bundleName);
        bool hasSysConfig = (sysIt != systemConfigsMap.end());
        auto &systemConfigs = hasSysConfig ? sysIt->second : emptyConfigs;

        auto devProfileIt = jsonProfilesMap.find(bundleName);
        bool hasDevConfig = (devProfileIt != jsonProfilesMap.end() && !devProfileIt->second.empty());
        if (hasDevConfig) {
            std::string systemContent = hasSysConfig ? systemConfigs[0].value : "";
            auto [ret, configs] = MergeDevAndSystemConfig(bundleName, devProfileIt->second, systemContent);
            if (ret != CompConfigServiceStatus::OK) {
                MDC_LOGE_REPORT("Merge dev and sys failed for bundle: %{public}s", bundleName.c_str());
                continue;
            }
            allProcessedConfigs.insert(allProcessedConfigs.end(), configs.begin(), configs.end());
        } else if (hasSysConfig) {
            auto [ret, configs] = ProcessSystemDirect(bundleName, systemConfigs);
            if (ret != CompConfigServiceStatus::OK) {
                MDC_LOGE_REPORT("Merge sys failed for bundle: %{public}s", bundleName.c_str());
                continue;
            }
            AppendAlternateConfigs(allProcessedConfigs, configs, easyGoMappingKeys, bundleName);
            allProcessedConfigs.insert(allProcessedConfigs.end(), configs.begin(), configs.end());
        }
    }
    return allProcessedConfigs;
}

void MergeConfigProcessor::AppendAlternateConfigs(
    ProcessedConfigList& allProcessedConfigs,
    const ProcessedConfigList& configs,
    const std::unordered_set<std::string>& easyGoMappingKeys,
    const std::string& bundleName)
{
    std::string alternateDeviceType = DeviceHelper::GetAlternateModeDeviceType();
    if (alternateDeviceType.empty()) {
        return;
    }
    MDC_LOGI("AppendAlternateConfigs called");
    for (const auto& config : configs) {
        if (easyGoMappingKeys.count(config.key_name) > 0) {
            OHOS::CompConfigDataStorage::ProcessedConfigData alternateConfig = config;
            alternateConfig.key_name += "_" + alternateDeviceType;
            allProcessedConfigs.push_back(alternateConfig);
            MDC_LOGD("AppendAlternateConfigs: add alternate key=%{public}s for bundle=%{public}s",
                alternateConfig.key_name.c_str(), bundleName.c_str());
        }
    }
}

CompConfigServiceStatus MergeConfigProcessor::FullUpdateProcessedConfigs(
    std::shared_ptr<sqlite3> &db,
    const ProcessedConfigList &allProcessedConfigs)
{
    OHOS::CompConfigDataStorage::CompConfigDataStorage storage;

    CompConfigServiceStatus beginRet = storage.beginTransaction(db);
    if (beginRet != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to begin transaction, ret: %{public}d", static_cast<int>(beginRet));
        return beginRet;
    }

    CompConfigServiceStatus clearRet = storage.clearProcessedConfigTable(db);
    if (clearRet != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("Failed to clear processed config table, ret: %{public}d", static_cast<int>(clearRet));
        storage.rollbackTransaction(db);
        return clearRet;
    }

    if (!allProcessedConfigs.empty()) {
        CompConfigServiceStatus insertRet = storage.batchInsertProcessedConfig(db, allProcessedConfigs);
        if (insertRet != CompConfigServiceStatus::OK) {
            MDC_LOGE_REPORT("Failed to insert processed configs, ret: %{public}d", static_cast<int>(insertRet));
            storage.rollbackTransaction(db);
            return insertRet;
        }
    }

    CompConfigServiceStatus commitRet = storage.commitTransaction(db);
    return commitRet;
}

MergeResult MergeConfigProcessor::MergeDevAndSystemConfig(const std::string &bundleName,
    const std::vector<JsonProfile> &devProfiles, const std::string &systemContent)
{
    ProcessedConfigList allConfigs;
    CompConfigServiceStatus finalRet = CompConfigServiceStatus::OK;
    for (const auto &jsonProfile : devProfiles) {
        for (const auto &[type, appContent] : jsonProfile.profileContents) {
            auto [mergeRet, mergedConfig] = MergeAppAndSystemConfig(appContent, systemContent, type);
            if (mergeRet != CompConfigServiceStatus::OK) {
                MDC_LOGW("Merge failed for bundle: %{public}s, type: %{public}d", bundleName.c_str(),
                    static_cast<int>(type));
                finalRet = mergeRet;
                continue;
            }
            if (mergedConfig.empty()) {
                continue;
            }
            auto configs = ConvertJsonToProcessedConfig(mergedConfig, bundleName);
            allConfigs.insert(allConfigs.end(), configs.begin(), configs.end());
        }
    }
    return {finalRet, allConfigs};
}

MergeResult MergeConfigProcessor::ProcessSystemDirect(const std::string &bundleName,
    const RawSystemConfigList &systemConfigs)
{
    ProcessedConfigList allConfigs;
    for (const auto &systemConfig : systemConfigs) {
        auto configs = ConvertJsonToProcessedConfig(systemConfig.value, bundleName);
        allConfigs.insert(allConfigs.end(), configs.begin(), configs.end());
    }
    return {CompConfigServiceStatus::OK, allConfigs};
}

ProcessedConfigList MergeConfigProcessor::ConvertJsonToProcessedConfig(
    const std::string &jsonStr, const std::string &bundleName)
{
    ProcessedConfigList result;
    cJSON *root = cJSON_Parse(jsonStr.c_str());
    if (root == nullptr) {
        MDC_LOGE_REPORT("Failed to parse JSON string for bundle: %{public}s", bundleName.c_str());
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
        MDC_LOGE_REPORT("Failed to parse raw config string as JSON");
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
    ConfigMerger configMerger;
    const std::unique_ptr<const std::vector<TableProcessedConfigPartialRow>> rows{
        configMerger.MergeMainAndAlternativeConfigs(appConfigJson, systemConfigJson)};
    if (!rows) {
        return { CompConfigServiceStatus::OK, "" };
    }
    const std::unique_ptr<cJSON, CJsonDeleter> resultObject{cJSON_CreateObject()};
    for (auto& row : *rows) {
        cJSON_AddStringToObject(resultObject.get(), row.keyName.c_str(), row.value.c_str());
    }
    const std::unique_ptr<char, CJsonPrintResultDeleter> printResult{cJSON_PrintUnformatted(resultObject.get())};
    return { CompConfigServiceStatus::OK, printResult.get() };
}
} // namespace CompConfigService
} // namespace OHOS

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#undef DeviceHelper
#endif