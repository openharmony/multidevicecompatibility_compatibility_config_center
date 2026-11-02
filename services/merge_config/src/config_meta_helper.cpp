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

#include "config_meta_helper.h"

#include "merge_config_common.h"

#include "parameters.h"

#include "comp_config_service_common.h"

#include <array>
#include <cstring>
#include <string_view>
#include <memory>

namespace OHOS {
namespace CompConfigService {
ConfigMetaHelper& ConfigMetaHelper::GetInstance()
{
    static ConfigMetaHelper instance;
    return instance;
}

ConfigMetaHelper::ConfigMetaHelper() = default;

void ConfigMetaHelper::Init(const cJSON* const configMetaJsonObject, const std::string& foldStatus)
{
    CreateEasyGoMappingMap(configMetaJsonObject, foldStatus);

    const cJSON* configMetaItem{nullptr};
    cJSON_ArrayForEach(configMetaItem, configMetaJsonObject) {
        const cJSON* const appSpaceVisibleKeys{cJSON_GetObjectItemCaseSensitive(configMetaItem, "appSpaceVisibleKeys")};
        if (!cJSON_IsArray(appSpaceVisibleKeys)) {
            continue;
        }
        const cJSON* const namespaceItem{cJSON_GetObjectItemCaseSensitive(configMetaItem, "namespace")};
        const std::string namespaceStr{cJSON_IsString(namespaceItem) ? namespaceItem->valuestring : ""};
        const cJSON* key{nullptr};
        cJSON_ArrayForEach(key, appSpaceVisibleKeys) {
            if (cJSON_IsString(key)) {
                appSpaceVisibleKeys_.insert(namespaceStr + key->valuestring);
            }
        }
    }
    if (HiLogIsLoggable(CLABEL.domain, CLABEL.tag, LOG_DEBUG)) {
        MDC_LOGD("appSpaceVisibleKeys_=%{public}s",
            CompConfigCommon::UnorderedSetToString(appSpaceVisibleKeys_).c_str());
    }
}

bool ConfigMetaHelper::CompatibleConfigIsEnabled(const cJSON* const object, const std::string& foldStatus)
{
    if (!cJSON_IsObject(object)) {
        return false;
    }
    const cJSON* excludeProductSeries{cJSON_GetObjectItemCaseSensitive(object, "excludeProductSeries")};
    if (!cJSON_IsArray(excludeProductSeries)) {
        return true;
    }
    const cJSON* element{nullptr};
    cJSON_ArrayForEach(element, excludeProductSeries) {
        if (cJSON_IsString(element) && element->valuestring == foldStatus) {
            return false;
        }
    }
    return true;
}

void ConfigMetaHelper::CreateEasyGoMappingMap(const cJSON* const configMetaJsonObject, const std::string& foldStatus)
{
    const cJSON* configMetaItem{nullptr};
    std::unordered_map<std::string, std::string> easyGoMappingMap{};
    cJSON_ArrayForEach(configMetaItem, configMetaJsonObject) {
        const cJSON* const easyGoMappingObject{cJSON_GetObjectItemCaseSensitive(configMetaItem, "easyGoMapping")};
        if (!cJSON_IsObject(easyGoMappingObject)) {
            MDC_LOGE("Failed to parse %{public}s easyGoMappingObject as a JSON object",
                     configMetaItem->string ? configMetaItem->string : "");
            continue;
        }
        const bool isCompatibleConfigEnabled{CompatibleConfigIsEnabled(configMetaItem, foldStatus)};
        const cJSON* const namespaceItem{cJSON_GetObjectItemCaseSensitive(configMetaItem, "namespace")};
        const std::string namespaceStr{
            (cJSON_IsString(namespaceItem) && namespaceItem->valuestring) ? namespaceItem->valuestring : ""};
        const cJSON *easyGoMappingItem{nullptr};
        cJSON_ArrayForEach(easyGoMappingItem, easyGoMappingObject) {
            if (!cJSON_IsObject(easyGoMappingItem)) {
                continue;
            }
            const cJSON* const systemConfigName =
                cJSON_GetObjectItemCaseSensitive(easyGoMappingItem, "systemConfigName");
            std::string systemConfigNameStr{cJSON_IsString(systemConfigName) ?
                systemConfigName->valuestring : ""};
            if (systemConfigNameStr.empty()) {
                MDC_LOGE("systemConfigName was not a string");
                continue;
            }
            if (!namespaceStr.empty()) {
                systemConfigNameStr = namespaceStr + ":" + systemConfigNameStr;
            }
            if (!systemConfigNameStr.empty()) {
                easyGoMappingMap[easyGoMappingItem->string] = systemConfigNameStr;
                compatibleConfigEnableMap_[easyGoMappingItem->string] = isCompatibleConfigEnabled;
            }
        }
    }
    if (!easyGoMappingMap.empty()) {
        easyGoMappingMap_ = easyGoMappingMap;
    } else {
        CreateCompatibleConfigEnabledMap(configMetaJsonObject, foldStatus);
    }
    easyGoMappingKeysCache_.clear();
}
void ConfigMetaHelper::CreateCompatibleConfigEnabledMap(const cJSON *const configMetaJsonObject,
                                                        const std::string &foldStatus)
{
    const cJSON* configMetaItem{nullptr};
    cJSON_ArrayForEach(configMetaItem, configMetaJsonObject) {
        const bool isCompatibleConfigEnabled{CompatibleConfigIsEnabled(configMetaItem, foldStatus)};
        if (!configMetaItem->string) {
            continue;
        }
        auto it = easyGoFileMap_.find(configMetaItem->string);
        if (it != easyGoFileMap_.end()) {
            for (auto &optionsFieldFromDeveloper : it->second) {
                compatibleConfigEnableMap_[optionsFieldFromDeveloper] = isCompatibleConfigEnabled;
            }
        }
    }
}

std::unordered_set<std::string> ConfigMetaHelper::CollectEasyGoMappingKeys()
{
    if (easyGoMappingKeysCache_.empty()) {
        for (const auto &[key, value] : easyGoMappingMap_) {
            easyGoMappingKeysCache_.insert(value);
        }
    }
    MDC_LOGI("CollectEasyGoMappingKeys: easyGoMappingKeys.size=%{public}zu", easyGoMappingKeysCache_.size());
    return easyGoMappingKeysCache_;
}
} // CompConfigService
} // OHOS