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
    MDC_LOGI("Starting to process merge configs for %{public}zu config metas", configMetas_.size());
    if (!db_) {
        MDC_LOGE("Database pointer is null, cannot process merge configs");
        return CompConfigServiceStatus::INVALID_PARAM;
    }
    if (!bundleProcessor_) {
        MDC_LOGE("BundleConfigProcessor pointer is null, cannot process merge configs");
        return CompConfigServiceStatus::INVALID_PARAM;
    }
    auto allBundles = bundleProcessor_->GetBundleNameToVersion();
    MDC_LOGI("Processing merge configs for %{public}zu bundles", allBundles.size());
    OHOS::CompConfigDataStorage::CompConfigDataStorage storage;
    for (auto &[bundleName, profiles] : allBundles) {
        MDC_LOGI("Processing bundle: %{public}s", bundleName.c_str());
        std::string bundleRaw = bundleName;
        std::vector<OHOS::CompConfigDataStorage::RawSystemConfigData> allConfigs;
        CompConfigServiceStatus ret = storage.getRawSystemConfigByBundle(db_, bundleRaw, allConfigs);
        if (ret != CompConfigServiceStatus::OK || allConfigs.empty()) {
            MDC_LOGI("No raw system config found for bundle: %{public}s, ret: %{public}d", bundleName.c_str(),
                static_cast<int>(ret));
            continue;
        }
        MDC_LOGI("Found %{public}zu raw system configs for bundle: %{public}s", allConfigs.size(), bundleName.c_str());
        for (const auto &rawConfig : allConfigs) {
            auto jsonConfig = rawConfig.value;
            bool parseSign = ParseRawConfigAsJson(jsonConfig);
            if (!parseSign) {
                MDC_LOGW("Failed to parse raw config as JSON for bundle: %{public}s, key: %{public}s",
                    bundleName.c_str(), rawConfig.bundle_name.c_str());
                continue;
            }
            auto processedConfigs = ConvertJsonToProcessedConfig(jsonConfig, bundleName);
            if (processedConfigs.empty()) {
                MDC_LOGW("No processed configs generated from JSON for bundle: %{public}s", bundleName.c_str());
                continue;
            }
            bool saveSign = SaveProcessedConfigList(processedConfigs);
            if (!saveSign) {
                MDC_LOGE("Failed to save processed configs for bundle: %{public}s", bundleName.c_str());
                continue;
            }
        }
        MDC_LOGI("Completed processing for bundle: %{public}s", bundleName.c_str());
    }
    MDC_LOGI("Completed processing merge configs for all bundles");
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
} // namespace CompConfigService
} // namespace OHOS