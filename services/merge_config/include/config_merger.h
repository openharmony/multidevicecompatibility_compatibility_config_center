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

#ifndef COMPATIBILITY_CONFIG_CENTER_CONFIG_MERGER_H
#define COMPATIBILITY_CONFIG_CENTER_CONFIG_MERGER_H

#include <unordered_map>
#include <unordered_set>
#include <optional>

#include "cJSON.h"
#include "comp_config_service_common.h"
#include "config_meta_helper.h"
#include "comp_config_storage.h"

#include "merge_config_common.h"

// When priorityXXXWindowMode is 9, the switch for split view is turned off.
#define PRIORITY_MODE 9

namespace OHOS {
namespace CompConfigService {

class ConfigMerger {
friend class ConfigMergerTest;
public:
    std::unique_ptr<const std::vector<ProcessedConfigData>> MergeMainAndAlternativeConfigs(
        const std::string& bundleName, const std::string& easyGoJson, const std::string& systemConfig);

private:
    std::unique_ptr<cJSON, CJsonDeleter> ParseEasyGoJson(const std::string& easyGoJson, const std::string& deviceType);
    void MergeEasyGoConfig(cJSON* const developerConfigPointer, cJSON* const processedConfigPointer);
    /**
     * @param commonConfig Must be a JSON Object
     * @param deviceConfig Must be a JSON Object
     */
    void MoveCommonOnlyFieldsToDevice(cJSON* const commonConfig, cJSON* const deviceConfig);
    void ReplaceGeneralOptions(cJSON* const processedConfig, cJSON* const developerConfig,
        std::string optionsFieldFromDeveloper, std::string optionsFieldWithNamespace);
    bool MergeModeOptions(cJSON* const processedConfig, const cJSON* const developerConfig,
        std::unordered_map<std::string, std::string> easyGoMappingMap);
    void MergeSettingDisplayOptions(cJSON* const processedConfig, const cJSON* const developerConfig);
    cJSON* ProcessWideAndSquareWindowMode(
        const cJSON* const developerConfig, std::string& wideWindowMode,
        std::string& squareWindowMode);
    bool FillWideWindowMode(const cJSON* const displayModeOptions, std::string& wideWindowMode);
    void FillSquareWindowMode(const cJSON* const displayModeOptions, std::string& squareWindowMode);

    /**
     * @param displayModeOptions Must not be nullptr; must be the return value of ProcessWideAndSquareWindowMode
     * @param wideWindowMode Must be one of (navigationSplit|routerSplit|original)
     * @param squareWindowMode Must be one of (navigationSplit|routerSplit|original)
     */
    std::unique_ptr<cJSON, CJsonDeleter> BuildNewModeOptions(
        const cJSON* const displayModeOptions, const std::string& wideWindowMode,
        const std::string& squareWindowMode);
    bool IsWindowModeSplit(const std::string& windowMode);

    bool AddWindowModeToNewModeOptions(cJSON* const newModeOptions, const bool disableSplitByDefault,
        const std::string& windowMode, const char* const windowModeField, const char* const priorityModeField);
    cJSON* BuildWindowOptions(const cJSON* const splitOptions);
    cJSON* BuildArkUIOptions(cJSON* const splitOptions, const bool isNavigationSplit);

    std::unique_ptr<cJSON, CJsonDeleter> DeleteOldChildAndInsertNewChild(cJSON* parentObject,
        const char* const parentDescription, const char* const childField,
        std::unique_ptr<cJSON, CJsonDeleter> newChildItem);

    bool ExtractBoolWithDefault(const cJSON* const object, const std::string& field, const bool defaultValue);
    double ExtractDoubleWithDefault(const cJSON* const object, const std::string& field, const double defaultValue);

    struct MoveInfo {
        cJSON* const parentObject;
        const char* const parentDescription;
        const char* const childFieldToMove;
    };

    void MoveItem(const MoveInfo& destination, const MoveInfo& source);

    void TryMoveItem(cJSON* const toObject, cJSON* const fromObject, const std::string& field);
    void TryMoveItem(cJSON* const toObject, cJSON* const fromObject,
        const std::string& toField, const std::string& fromField);
    void DeleteDisableSplit(const cJSON* const commonItem);
    std::unique_ptr<const std::vector<ProcessedConfigData>> MergeSingleConfig(
        const std::string& bundleName, const std::string& easyGoJson,
        const std::string& systemConfig, const std::string& deviceType);
    
    // Member variables below are for MergeModeOptions
    const std::string displayModeOptionsField_{"displayModeOptions"};
    const std::string navigationSplitOptions_{"navigationSplitOptions"};
    const std::string routerSplitOptions_{"routerSplitOptions"};
    const std::string wideWindowModeField_{"wideWindowMode"};
    const std::string squareWindowModeField_{"squareWindowMode"};
    const std::string routerSplitValue_{"routerSplit"};
    const std::string navigationSplitValue_{"navigationSplit"};
    const std::string originalValue_{"original"};
    const std::unordered_map<std::string, int> windowModeNumberByString_{
        {routerSplitValue_, 5},
        {navigationSplitValue_, 6},
        {originalValue_, 9},
    };
    const char* const disableSplitByDefaultField_{"disableSplitByDefault"};

    const char* const priorityWideWindowModeField_{"priorityWideWindowMode"};
    const char* const prioritySquareWindowModeField_{"prioritySquareWindowMode"};
    const std::string enableReducedContainerSizeField_{"enableReducedContainerSize"};
    const char* const enableHookField_{"enableHook"};
};

} // CompConfigService
} // OHOS

#endif // COMPATIBILITY_CONFIG_CENTER_CONFIG_MERGER_H