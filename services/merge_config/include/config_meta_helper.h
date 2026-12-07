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

#ifndef COMPATIBILITY_CONFIG_CENTER_CONFIG_META_HELPER_H
#define COMPATIBILITY_CONFIG_CENTER_CONFIG_META_HELPER_H

#include <unordered_map>
#include <unordered_set>
#include <optional>

#include "cJSON.h"
#include "comp_config_service_common.h"

#include "merge_config_common.h"

namespace OHOS {
namespace CompConfigService {

class ConfigMetaHelper {
public:
    static ConfigMetaHelper& GetInstance();
    void Init(const cJSON* const configMetaJsonObject, const std::string& foldStatus);

    const std::unordered_map<std::string, std::string>& GetEasyGoMappingMap() const
    {
        return easyGoMappingMap_;
    }
    std::unordered_set<std::string> CollectEasyGoMappingKeys();
    bool IsCompatibleConfigEnable(const std::string& optionsFieldFromDeveloper) const
    {
        auto it = compatibleConfigEnableMap_.find(optionsFieldFromDeveloper);
        if (it != compatibleConfigEnableMap_.end()) {
            return it->second;
        }
        return false;
    }
    bool IsAppSpaceVisible(const std::string& key) const
    {
        return appSpaceVisibleKeys_.count(key);
    }

    friend class ConfigMetaHelperTest;
    friend class MergeConfigProcessorTest;

private:
    bool CompatibleConfigIsEnabled(const cJSON* const object, const std::string& foldStatus);
    void CreateEasyGoMappingMap(const cJSON* const configMetaJsonObject, const std::string& foldStatus);
    void CreateCompatibleConfigEnabledMap(const cJSON* const configMetaJsonObject, const std::string& foldStatus);

    ConfigMetaHelper();
    ~ConfigMetaHelper() = default;
    ConfigMetaHelper(const ConfigMetaHelper&) = delete;
    ConfigMetaHelper& operator=(const ConfigMetaHelper&) = delete;

    std::unordered_set<std::string> appSpaceVisibleKeys_;
    std::unordered_map<std::string, bool> compatibleConfigEnableMap_;
    // Notice: default value of easyGoMappingMap_ and easyGoFileMap_ should be changed at the same time
    // and developer keys also should be the same
    std::unordered_map<std::string, std::string> easyGoMappingMap_{
        {"cameraOptions", "cameraOptions"},
        {"multiModalInputOptions", "multiModalInputOptions"},
        {"numKeyOptions", "numKeyOptions"},
        {"contextMenuOptions", "contextMenuOptions"},
        {"displayModeOptions", "modeOptions"},
        {"settingDisplayOptions", "settingDisplayOptions"}
    };
    std::unordered_set<std::string> easyGoMappingKeysCache_;
    std::unordered_map<std::string, std::unordered_set<std::string>> easyGoFileMap_{
        {"camera_applist", {"cameraOptions"}},
        {"keyboardmouse_applist", {"multiModalInputOptions", "numKeyOptions", "contextMenuOptions"}},
        {"forcesplit_applist", {"displayModeOptions", "settingDisplayOptions"}}
    };
};

} // CompConfigService
} // OHOS

#endif // COMPATIBILITY_CONFIG_CENTER_CONFIG_META_HELPER_H