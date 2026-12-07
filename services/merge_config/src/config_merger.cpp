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

#include "config_merger.h"

#include "merge_config_common.h"

#include "parameters.h"
#include "device_helper.h"

#include "comp_config_service_common.h"

#include <array>
#include <cstring>
#include <string_view>
#include <memory>

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#include "config_merger_mock.h"
#include "mock_device_helper.h"
#define DeviceHelper OHOS::CompConfigCommon::DeviceHelperMock
using namespace OHOS::CompConfigService::ConfigMergerMock;
#define cJSON_CreateObject cJSON_CreateObject_Mock
#define cJSON_AddItemToObject cJSON_AddItemToObject_Mock
#define cJSON_ReplaceItemInObjectCaseSensitive cJSON_ReplaceItemInObjectCaseSensitive_Mock
#define cJSON_GetObjectItemCaseSensitive cJSON_GetObjectItemCaseSensitive_Mock
#endif

namespace OHOS {
namespace CompConfigService {
namespace {
// Field names and field values shared across ConfigMerger methods.
constexpr const char* const DISPLAY_MODE_OPTIONS_FIELD = "displayModeOptions";
constexpr const char* const NAVIGATION_SPLIT_OPTIONS_FIELD = "navigationSplitOptions";
constexpr const char* const ROUTER_SPLIT_OPTIONS_FIELD = "routerSplitOptions";
constexpr const char* const WIDE_WINDOW_MODE_FIELD = "wideWindowMode";
constexpr const char* const SQUARE_WINDOW_MODE_FIELD = "squareWindowMode";
constexpr const char* const ROUTER_SPLIT_VALUE = "routerSplit";
constexpr const char* const NAVIGATION_SPLIT_VALUE = "navigationSplit";
constexpr const char* const ORIGINAL_VALUE = "original";
constexpr const char* const ENABLE_REDUCED_CONTAINER_SIZE_FIELD = "enableReducedContainerSize";
constexpr const char* const DISABLE_SPLIT_BY_DEFAULT_FIELD = "disableSplitByDefault";
constexpr const char* const PRIORITY_WIDE_WINDOW_MODE_FIELD = "priorityWideWindowMode";
constexpr const char* const PRIORITY_SQUARE_WINDOW_MODE_FIELD = "prioritySquareWindowMode";
constexpr const char* const ENABLE_HOOK_FIELD = "enableHook";
constexpr const char* const WINDOW_OPTIONS_FIELD = "windowOptions";
constexpr const char* const ARK_UI_OPTIONS_FIELD = "arkUIOptions";
constexpr const char* const FREE_WINDOW_MODE_FIELD = "freeWindowMode";
constexpr const char* const PRIORITY_FREE_WINDOW_MODE_FIELD = "priorityFreeWindowMode";

// When priorityXXXWindowMode is 9, the switch for split view is turned off.
constexpr int PRIORITY_MODE = 9;

// Fields moved verbatim from splitOptions into arkUIOptions.
constexpr const char* const ARK_UI_PASSTHROUGH_FIELDS[] = {
    "mode", "dialogSupportSplit", "homePage", "relatedPage", "fullScreenPages",
    "transPages", "pagePairs", "splitDividerColor", "wideSplit", "squareSplit",
    "enablePageLevelSplit", "enableInheritSplitStrategy", "pageSplitOptions",
    "homeNavigationId",
};

// Fields moved verbatim from splitOptions into windowOptions.
constexpr const char* const WINDOW_OPTIONS_PASSTHROUGH_FIELDS[] = {
    "drawableRectHook", "enableInSplitScreen",
};

// Downstream (arkui_ace_engine force_split_utils.cpp) reads the navigation-prefixed keys
// (applied by ui_content_impl.cpp in the navigation-split branch only), so these two
// developer-declared fields are moved verbatim but under the downstream contract keys.
constexpr const char* const NAVIGATION_DISABLE_PLACEHOLDER_FIELD = "navigationDisablePlaceholder";
constexpr const char* const NAVIGATION_DISABLE_DIVIDER_FIELD = "navigationDisableDivider";
constexpr const char* const DISABLE_PLACEHOLDER_FIELD = "disablePlaceholder";
constexpr const char* const DISABLE_DIVIDER_FIELD = "disableDivider";

// Shared window-mode lookup table, constructed once on first use. Pure static data:
// consumers reference it directly, no per-instance state and no injection seam.
const std::unordered_map<std::string, int>& WindowModeTable()
{
    static const std::unordered_map<std::string, int> table{
        {ROUTER_SPLIT_VALUE, 5}, {NAVIGATION_SPLIT_VALUE, 6}, {ORIGINAL_VALUE, 9}};
    return table;
}
} // namespace

std::unique_ptr<const std::vector<ProcessedConfigData>> ConfigMerger::MergeMainAndAlternativeConfigs(
    const std::string& bundleName, const std::string& easyGoJson, const std::string& systemConfig)
{
    const std::string deviceType = DeviceHelper::GetDeviceType();
    const std::unordered_set<std::string> easyGoMappingKeys =
        ConfigMetaHelper::GetInstance().CollectEasyGoMappingKeys();
    auto rows = MergeSingleConfig(bundleName, easyGoJson, systemConfig, deviceType);

    const std::string alternateDeviceType = DeviceHelper::GetAlternateModeDeviceType();
    if (alternateDeviceType.empty()) {
        MDC_LOGD("MergeMainAndAlternativeConfigs no alternate mode");
        return rows;
    }

    MDC_LOGD("MergeMainAndAlternativeConfigs:alternateDeviceType=%{public}s, deviceType=%{public}s",
        alternateDeviceType.c_str(), deviceType.c_str());

    auto alternateRows = MergeSingleConfig(bundleName, easyGoJson, systemConfig, alternateDeviceType);
    std::vector<ProcessedConfigData> combinedRows;
    combinedRows.insert(combinedRows.end(), rows->begin(), rows->end());
    for (const auto& row : *alternateRows) {
        if (easyGoMappingKeys.count(row.keyName) <= 0) {
            continue;
        }
        combinedRows.emplace_back(ProcessedConfigData{
            .bundleName = row.bundleName,
            .isAppSpaceVisible = row.isAppSpaceVisible,
            .keyName = row.keyName + "_" + alternateDeviceType,
            .value = row.value
        });
    }
    return std::make_unique<const std::vector<ProcessedConfigData>>(std::move(combinedRows));
}

std::unique_ptr<const std::vector<ProcessedConfigData>> ConfigMerger::MergeSingleConfig(
    const std::string& bundleName, const std::string& easyGoJson,
    const std::string& systemConfig, const std::string& deviceType)
{
    std::unique_ptr<cJSON, CJsonDeleter> processedConfig{cJSON_Parse(systemConfig.c_str())};
    if (!cJSON_IsObject(processedConfig.get())) {
        MDC_LOGW("Failed to parse system config as a JSON Object");
        processedConfig.reset(cJSON_CreateObject());
    }
    std::unique_ptr<cJSON, CJsonDeleter> developerConfig{ParseEasyGoJson(easyGoJson, deviceType)};
    cJSON* const developerConfigPointer{developerConfig.get()};
    cJSON* const processedConfigPointer{processedConfig.get()};
    if (cJSON_IsObject(developerConfigPointer)) {
        MergeEasyGoConfig(developerConfigPointer, processedConfigPointer);
    }

    std::vector<ProcessedConfigData> rows;
    const cJSON* element{nullptr};
    cJSON_ArrayForEach(element, processedConfigPointer) {
        const char* const key{element->string};
        if (key == nullptr) {
            MDC_LOGE("element->string=nullptr, which is cJSON internal error, skip this row");
            continue;
        }
        std::unique_ptr<char, CJsonPrintResultDeleter> value{cJSON_PrintUnformatted(element)};
        if (value == nullptr) {
            MDC_LOGE("cJSON_PrintUnformatted failed, skip this row");
            continue;
        }
        ProcessedConfigData row;
        row.bundleName = bundleName;
        row.isAppSpaceVisible = ConfigMetaHelper::GetInstance().IsAppSpaceVisible(key);
        row.keyName = key;
        row.value = value.get();
        rows.emplace_back(row);
    }
    return std::make_unique<const std::vector<ProcessedConfigData>>(std::move(rows));
}

void ConfigMerger::MergeEasyGoConfig(cJSON* const developerConfigPointer, cJSON* const processedConfigPointer)
{
    const ConfigMetaHelper& configMetaHelper{ConfigMetaHelper::GetInstance()};
    const std::unordered_map<std::string, std::string>& easyGoMappingMap{configMetaHelper.GetEasyGoMappingMap()};
    bool displayModeOptionsEnabled = false;
    for (const auto& [optionsFieldFromDeveloper, optionsFieldWithNamespace] : easyGoMappingMap) {
        if (!configMetaHelper.IsCompatibleConfigEnable(optionsFieldFromDeveloper)) {
            MDC_LOGI(R"(ConfigMerger::MergeEasyGoConfig, field "%{public}s" is not enabled)",
                     optionsFieldFromDeveloper.c_str());
            continue;
        }
        if (optionsFieldFromDeveloper == DISPLAY_MODE_OPTIONS_FIELD) {
            displayModeOptionsEnabled = true;
        } else {
            // settingDisplayOptions and other fields are simple whole-object replacements.
            ReplaceGeneralOptions(processedConfigPointer, developerConfigPointer, optionsFieldFromDeveloper,
                optionsFieldWithNamespace);
        }
    }
    if (displayModeOptionsEnabled) {
        MergeModeOptions(processedConfigPointer, developerConfigPointer, easyGoMappingMap);
    }
}

std::unique_ptr<cJSON, CJsonDeleter> ConfigMerger::ParseEasyGoJson(
    const std::string& easyGoJson, const std::string& deviceType)
{
    if (easyGoJson.empty()) {
        MDC_LOGD("ParseEasyGoJson early return, deviceType=%{public}s", deviceType.c_str());
        return nullptr;
    }
    std::unique_ptr<cJSON, CJsonDeleter> easyGoJsonObject{cJSON_Parse(easyGoJson.c_str())};
    cJSON* const easyGoConfigPointer{easyGoJsonObject.get()};
    if (!cJSON_IsObject(easyGoConfigPointer)) {
        MDC_LOGE("Failed to parse easy_go.json as a JSON object");
        return nullptr;
    }
    const char* const commonField{"common"};
    std::unique_ptr<cJSON, CJsonDeleter> commonItem{
        cJSON_DetachItemFromObjectCaseSensitive(easyGoConfigPointer, commonField)};
    if (!cJSON_IsObject(commonItem.get())) {
        MDC_LOGE(R"("%{public}s" didn't exist or was not a JSON Object in the easyGoJson)", commonField);
        commonItem.reset(nullptr);
    }
    const bool shouldDeleteDisableSplit{deviceType == "tv" || deviceType == "car"};
    if (shouldDeleteDisableSplit) {
        DeleteDisableSplit(commonItem.get());
    }
    const char* const deviceField{deviceType.c_str()};
    std::unique_ptr<cJSON, CJsonDeleter> deviceItem{
        cJSON_DetachItemFromObjectCaseSensitive(easyGoConfigPointer, deviceField)};
    if (!cJSON_IsObject(deviceItem.get())) {
        // If deviceItem is not a JSON Object, it's an error actually.
        MDC_LOGD(R"("%{public}s" didn't exist or was not a JSON Object. Use "%{public}s")", deviceField, commonField);
        return commonItem;
    }
    if (shouldDeleteDisableSplit) {
        DeleteDisableSplit(deviceItem.get());
    }

    // Now commonItem is either nullptr or a JSON Object; deviceItem must be a JSON Object
    if (cJSON_IsObject(commonItem.get())) {
        MDC_LOGD(R"(Both "%{public}s" and "%{public}s" are JSON Objects. )"
            R"(Move common-only fields to "%{public}s")", commonField, deviceField, deviceField);
        MoveCommonOnlyFieldsToDevice(commonItem.get(), deviceItem.get());
        return deviceItem;
    }
    MDC_LOGI(R"(commonItem=nullptr, deviceItem was a JSON Object. Use "%{public}s")", deviceField);
    return deviceItem;
}

void ConfigMerger::DeleteDisableSplit(const cJSON* const commonItem)
{
    if (!commonItem) {
        return;
    }
    cJSON* const displayModeOptionsItem{
        cJSON_GetObjectItemCaseSensitive(commonItem, DISPLAY_MODE_OPTIONS_FIELD)};
    if (!displayModeOptionsItem) {
        return;
    }
    MDC_LOGI("handle disableSplitByDefault param");
    cJSON* const routerSplitOptionItem{
        cJSON_GetObjectItemCaseSensitive(displayModeOptionsItem, ROUTER_SPLIT_OPTIONS_FIELD)};
    if (routerSplitOptionItem) {
        cJSON_DeleteItemFromObjectCaseSensitive(routerSplitOptionItem, DISABLE_SPLIT_BY_DEFAULT_FIELD);
    }
    cJSON* const navigationSplitOptionItem{
        cJSON_GetObjectItemCaseSensitive(displayModeOptionsItem, NAVIGATION_SPLIT_OPTIONS_FIELD)};
    if (navigationSplitOptionItem) {
        cJSON_DeleteItemFromObjectCaseSensitive(navigationSplitOptionItem, DISABLE_SPLIT_BY_DEFAULT_FIELD);
    }
}

void ConfigMerger::MoveCommonOnlyFieldsToDevice(cJSON* const commonConfig, cJSON* const deviceConfig)
{
    // The principle is that when some error happens to a field, we still keep other fields

    std::unordered_set<std::string> fieldsInDeviceItem;
    for (cJSON* subItem{deviceConfig->child}; subItem; subItem = subItem->next) {
        if (!subItem->string) {
            MDC_LOGE("item->string=nullptr, which is cJSON internal error. Skip collecting this field in deviceItem");
            continue;
        }
        MDC_LOGD(R"(Emplace "%{public}s" into the unordered_set)", subItem->string);
        fieldsInDeviceItem.emplace(subItem->string);
    }

    static constexpr int FIRST_CHILD_ITEM_INDEX{0};
    for (cJSON* subItem{cJSON_DetachItemFromArray(commonConfig, FIRST_CHILD_ITEM_INDEX)};
        subItem != nullptr;
        subItem = cJSON_DetachItemFromArray(commonConfig, FIRST_CHILD_ITEM_INDEX)) {
        if (!subItem->string) {
            MDC_LOGE("subItem->string=nullptr, which is cJSON internal error, skip moving this field");
            cJSON_Delete(subItem);
            continue;
        }
        if (fieldsInDeviceItem.find(subItem->string) != fieldsInDeviceItem.end()) {
            MDC_LOGD(R"("%{public}s" already existed in device, keep the device one and drop the common one)",
                subItem->string);
            cJSON_Delete(subItem);
            continue;
        }
        if (cJSON_AddItemToObject(deviceConfig, subItem->string, subItem)) {
            MDC_LOGD(R"("%{public}s" only existed in common, move it to device)", subItem->string);
        } else {
            MDC_LOGE(R"(Failed to move "%{public}s" because of cJSON internal error)", subItem->string);
            cJSON_Delete(subItem);
        }
    }
}

void ConfigMerger::ReplaceGeneralOptions(cJSON* const processedConfig, cJSON* const developerConfig,
    const std::string& optionsFieldFromDeveloper, const std::string& optionsFieldWithNamespace)
{
    const cJSON* const optionsItemFromDeveloper{
        cJSON_GetObjectItemCaseSensitive(developerConfig, optionsFieldFromDeveloper.c_str())};
    if (optionsItemFromDeveloper) {
        MDC_LOGI(R"("%{public}s" existed in the easy_go.json, move it to processedConfig)",
            optionsFieldFromDeveloper.c_str());
        const MoveInfo destination{
            processedConfig, "processedConfig", optionsFieldWithNamespace.c_str()};
        const MoveInfo source{developerConfig, "developerConfig", optionsFieldFromDeveloper.c_str()};
        ReplaceField(destination, source);
    } else {
        MDC_LOGI(R"("%{public}s" didn't exist in the easy_go.json, no need to override processedConfig)",
            optionsFieldFromDeveloper.c_str());
    }
}

bool ConfigMerger::MergeModeOptions(cJSON *const processedConfig, const cJSON *const developerConfig,
                                    const std::unordered_map<std::string, std::string>& easyGoMappingMap)
{
    // CompConfigService only runs on 5 types of devices: phone, tablet, 2in1, tv, car.
    // So when `MergeModeOptions` is called, `deviceType` can only be one of (phone|tablet|2in1).
    // But "displayModeOptions" in easy_go.json is not enabled on 2in1.
    // So when the current device is 2in1, CompConfigService doesn't merge "modeOptions".
    std::string wideWindowMode;
    std::string squareWindowMode;
    cJSON* displayModeOptions{ValidateDisplayModeOptions(developerConfig, wideWindowMode, squareWindowMode)};
    if (displayModeOptions == nullptr) {
        MDC_LOGI(R"("displayModeOptions" was not valid, no modeOptions merged)");
        return false;
    }
    MDC_LOGI(R"("displayModeOptions" is valid)");

    std::string modeOptionsField;
    auto it = easyGoMappingMap.find(DISPLAY_MODE_OPTIONS_FIELD);
    if (it != easyGoMappingMap.end()) {
        modeOptionsField = it->second;
    }
    if (modeOptionsField.empty()) {
        MDC_LOGI(R"(No need to merge "modeOptions" according to easyGoMapping)");
        return true;
    }

    std::unique_ptr<cJSON, CJsonDeleter> newModeOptions{
        BuildNewModeOptions(displayModeOptions, wideWindowMode, squareWindowMode)};
    if (!cJSON_IsObject(newModeOptions.get())) {
        MDC_LOGE("Failed to build newModeoptions");
        return false;
    }
    const std::unique_ptr<cJSON, CJsonDeleter> oldModeOptions{
        cJSON_DetachItemFromObjectCaseSensitive(processedConfig, modeOptionsField.c_str())};
    cJSON* const oldModeOptionsPointer{oldModeOptions.get()};
    MoveField(newModeOptions.get(), oldModeOptionsPointer, FREE_WINDOW_MODE_FIELD);
    MoveField(newModeOptions.get(), oldModeOptionsPointer, PRIORITY_FREE_WINDOW_MODE_FIELD);
    if (cJSON_GetArraySize(newModeOptions.get()) == 0) {
        MDC_LOGI("newModeOptions is an empty JSON Object, no need to insert it into the database.");
        // Free the memory of newModeOptions.
        newModeOptions.reset();
        return true;
    }
    if (cJSON_AddItemToObject(processedConfig, modeOptionsField.c_str(), newModeOptions.get())) {
        // unique_ptr doesn't manage newModeOptions any more.
        // processedConfig now manages the memory of newModeOptions.
        newModeOptions.release();
        MDC_LOGI(R"(Merging "modeOptions" successful)");
        return true;
    }
    MDC_LOGE(R"(Failed to merge "modeOptions", because cJSON_AddItemToObject failed)");
    return false;
}

cJSON* ConfigMerger::ValidateDisplayModeOptions(
    const cJSON* const developerConfig, std::string& wideWindowMode, std::string& squareWindowMode)
{
    cJSON* displayModeOptionsItem{cJSON_GetObjectItemCaseSensitive(developerConfig, DISPLAY_MODE_OPTIONS_FIELD)};
    if (!cJSON_IsObject(displayModeOptionsItem)) {
        MDC_LOGI(R"("%{public}s" was not valid, because it didn't exist or was not a JSON object)",
            DISPLAY_MODE_OPTIONS_FIELD);
        return nullptr;
    }
    if (!ExtractWideWindowMode(displayModeOptionsItem, wideWindowMode)) {
        return nullptr;
    }
    ExtractSquareWindowMode(displayModeOptionsItem, squareWindowMode);
    if ((wideWindowMode == NAVIGATION_SPLIT_VALUE && squareWindowMode == ROUTER_SPLIT_VALUE) ||
        (wideWindowMode == ROUTER_SPLIT_VALUE && squareWindowMode == NAVIGATION_SPLIT_VALUE)) {
        MDC_LOGI(R"("%{public}s" was not valid, )"
            R"(because "%{public}s" and "%{public}s" were not the same kind of split)",
            DISPLAY_MODE_OPTIONS_FIELD, WIDE_WINDOW_MODE_FIELD, SQUARE_WINDOW_MODE_FIELD);
        return nullptr;
    }
    MDC_LOGD(R"("%{public}s" was valid)", DISPLAY_MODE_OPTIONS_FIELD);
    return displayModeOptionsItem;
}

bool ConfigMerger::ExtractWideWindowMode(const cJSON* const displayModeOptions, std::string& wideWindowMode)
{
    cJSON* wideWindowModeFromDeveloper{
        cJSON_GetObjectItemCaseSensitive(displayModeOptions, WIDE_WINDOW_MODE_FIELD)};
    if (!cJSON_IsString(wideWindowModeFromDeveloper)) {
        MDC_LOGI(R"(/"%{public}s"/"%{public}s" didn't exist or was not a string)",
            DISPLAY_MODE_OPTIONS_FIELD, WIDE_WINDOW_MODE_FIELD);
        return false;
    }
    wideWindowMode = wideWindowModeFromDeveloper->valuestring ? wideWindowModeFromDeveloper->valuestring : "";
    if (WindowModeTable().count(wideWindowMode) == 0) {
        MDC_LOGI(R"(/"%{public}s"/"%{public}s" was not one of ("%{public}s"|"%{public}s"|"%{public}s"))",
            DISPLAY_MODE_OPTIONS_FIELD, wideWindowMode.c_str(),
            ROUTER_SPLIT_VALUE, NAVIGATION_SPLIT_VALUE, ORIGINAL_VALUE);
        return false;
    }
    MDC_LOGD(R"(/"%{public}s"/"%{public}s" was "%{public}s")",
        DISPLAY_MODE_OPTIONS_FIELD, wideWindowMode.c_str(), wideWindowMode.c_str());
    return true;
}

void ConfigMerger::ExtractSquareWindowMode(const cJSON* const displayModeOptions, std::string& squareWindowMode)
{
    squareWindowMode = ORIGINAL_VALUE;
    cJSON* squareWindowModeItem{cJSON_GetObjectItemCaseSensitive(displayModeOptions, SQUARE_WINDOW_MODE_FIELD)};
    if (!cJSON_IsString(squareWindowModeItem)) {
        MDC_LOGD(R"(/"%{public}s"/"%{public}s" didn't exist or was not a string)",
            DISPLAY_MODE_OPTIONS_FIELD, SQUARE_WINDOW_MODE_FIELD);
        MDC_LOGD(R"(Assigned "%{public}s" to %{public}s)", squareWindowMode.c_str(), SQUARE_WINDOW_MODE_FIELD);
        return;
    }
    const std::string fieldValue{squareWindowModeItem->valuestring ? squareWindowModeItem->valuestring : ""};
    if (WindowModeTable().count(fieldValue) == 0) {
        MDC_LOGD(R"(/"%{public}s"/"%{public}s" was not one of ("%{public}s"|"%{public}s"|"%{public}s"))",
            DISPLAY_MODE_OPTIONS_FIELD, SQUARE_WINDOW_MODE_FIELD,
            ROUTER_SPLIT_VALUE, NAVIGATION_SPLIT_VALUE, ORIGINAL_VALUE);
        MDC_LOGD(R"(Assigned "%{public}s" to %{public}s)", squareWindowMode.c_str(), SQUARE_WINDOW_MODE_FIELD);
        return;
    }
    squareWindowMode = fieldValue;
    MDC_LOGD(R"(/"%{public}s"/"%{public}s" was "%{public}s")",
        DISPLAY_MODE_OPTIONS_FIELD, SQUARE_WINDOW_MODE_FIELD, squareWindowMode.c_str());
}

std::unique_ptr<cJSON, CJsonDeleter> ConfigMerger::BuildNewModeOptions(
    const cJSON* const displayModeOptions, const std::string& wideWindowMode,
    const std::string& squareWindowMode)
{
    if (!cJSON_IsObject(displayModeOptions) ||
        WindowModeTable().find(wideWindowMode) == WindowModeTable().cend() ||
        WindowModeTable().find(squareWindowMode) == WindowModeTable().cend()) {
        MDC_LOGE("displayModeOptions was not a JSON object or (wideWindowMode|squareWindowMode) was not valid");
        return nullptr;
    }

    std::unique_ptr<cJSON, CJsonDeleter> newModeOptions{cJSON_CreateObject()};
    if (!newModeOptions) {
        MDC_LOGE("cJSON_CreateObject failed when creating newModeOptions");
        return nullptr;
    }

    if (wideWindowMode == ORIGINAL_VALUE && squareWindowMode == ORIGINAL_VALUE) {
        MDC_LOGI(R"(Both "%{public}s" and "%{public}s" are "%{public}s")",
            WIDE_WINDOW_MODE_FIELD, SQUARE_WINDOW_MODE_FIELD, ORIGINAL_VALUE);
        return newModeOptions;
    }

    // When `BuildNewModeOptions` is called, `ValidateDisplayModeOptions` must have been called,
    // which is to guarantee that wideWindowMode and squareWindowMode are not different kinds of split.
    // It's already processed that wideWindowMode and squareWindowMode are both "original"
    // So one of wideWindowMode and squareWindowMode must be split.
    // When they are both split, they must be the same kind of split.
    const bool isNavigationSplit{wideWindowMode == NAVIGATION_SPLIT_VALUE ||
                                 squareWindowMode == NAVIGATION_SPLIT_VALUE};
    const char* splitOptionsField{isNavigationSplit ? NAVIGATION_SPLIT_OPTIONS_FIELD : ROUTER_SPLIT_OPTIONS_FIELD};
    cJSON* const splitOptions{cJSON_GetObjectItemCaseSensitive(displayModeOptions, splitOptionsField)};
    if (!cJSON_IsObject(splitOptions)) {
        MDC_LOGE(R"("%{public}s" didn't exist or was not a JSON Object)", splitOptionsField);
        return nullptr;
    }
    const bool disableSplitByDefault{ExtractBoolWithDefault(splitOptions, DISABLE_SPLIT_BY_DEFAULT_FIELD, false)};
    using CompConfigCommon::BoolToString;
    MDC_LOGI("%{public}s=%{public}s", DISABLE_SPLIT_BY_DEFAULT_FIELD, BoolToString(disableSplitByDefault));
    if (!AddWindowModeToNewModeOptions(newModeOptions.get(), disableSplitByDefault,
        wideWindowMode, WIDE_WINDOW_MODE_FIELD, PRIORITY_WIDE_WINDOW_MODE_FIELD) ||
        !AddWindowModeToNewModeOptions(newModeOptions.get(), disableSplitByDefault,
        squareWindowMode, SQUARE_WINDOW_MODE_FIELD, PRIORITY_SQUARE_WINDOW_MODE_FIELD) ||
        !AddObjectToParent(newModeOptions.get(), WINDOW_OPTIONS_FIELD, BuildWindowOptions(splitOptions)) ||
        !AddObjectToParent(newModeOptions.get(), ARK_UI_OPTIONS_FIELD, BuildArkUIOptions(splitOptions))) {
        // newModeOptions destructor frees the partially built object.
        MDC_LOGE("Failed to build newModeOptions because of cJSON internal error");
        return nullptr;
    }
    return newModeOptions;
}

bool ConfigMerger::IsWindowModeSplit(const std::string& windowMode)
{
    return windowMode == ROUTER_SPLIT_VALUE || windowMode == NAVIGATION_SPLIT_VALUE;
}

bool ConfigMerger::AddWindowModeToNewModeOptions(cJSON* const newModeOptions, const bool disableSplitByDefault,
    const std::string& windowMode, const char* const windowModeField, const char* const priorityModeField)
{
    if (!cJSON_IsObject(newModeOptions) || !windowModeField || !priorityModeField) {
        MDC_LOGE("newModeOptions was not a JSON Object or windowModeField=nullptr or priorityModeField=nullptr");
        return false;
    }
    if (!IsWindowModeSplit(windowMode)) {
        MDC_LOGI("%{public}s=%{public}s was not split, no need to add it to newModeOptions",
            windowModeField, windowMode.c_str());
        return true;
    }
    const auto iterator{WindowModeTable().find(windowMode)};
    // Structurally unreachable via real inputs: upstream (ExtractWideWindowMode/ExtractSquareWindowMode
    // and the validation at the top of BuildNewModeOptions) has already rejected any mode not
    // present in the table. Kept as defense-in-depth against future table/IsWindowModeSplit
    // divergence, hence intentionally not covered by unit tests.
    if (iterator == WindowModeTable().cend()) {
        MDC_LOGE(R"(%{public}s="%{public}s" was not one of ("%{public}s"|"%{public}s"|"%{public}s"))", windowModeField,
            windowMode.c_str(), ROUTER_SPLIT_VALUE, NAVIGATION_SPLIT_VALUE, ORIGINAL_VALUE);
        return false;
    }

    const int windowModeNumber{iterator->second};
    if (cJSON_AddNumberToObject(newModeOptions, windowModeField, windowModeNumber)) {
        MDC_LOGI(R"(Convert "%{public}s" from "%{public}s" to %{public}d)",
            windowModeField, windowMode.c_str(), windowModeNumber);
    } else {
        MDC_LOGE(R"(Failed to convert "%{public}s" from "%{public}s" to %{public}d)",
            windowModeField, windowMode.c_str(), windowModeNumber);
        return false;
    }

    if (!disableSplitByDefault) {
        return true;
    }
    if (cJSON_AddNumberToObject(newModeOptions, priorityModeField, PRIORITY_MODE)) {
        MDC_LOGI("Add %{public}s=%{public}d to newModeOptions", priorityModeField, PRIORITY_MODE);
        return true;
    }
    MDC_LOGE("Failed to add %{public}s=%{public}d to newModeOptions, because cJSON_AddNumberToObject failed",
        priorityModeField, PRIORITY_MODE);
    return false;
}

cJSON* ConfigMerger::BuildWindowOptions(cJSON* const splitOptions)
{
    const char* supportLandscapeFullscreenField{"supportLandscapeFullscreen"};
    bool supportLandscapeFullscreen{ExtractBoolWithDefault(splitOptions, supportLandscapeFullscreenField, true)};
    bool enableHook{ExtractBoolWithDefault(splitOptions, ENABLE_REDUCED_CONTAINER_SIZE_FIELD, false)};

    cJSON* windowOptions{cJSON_CreateObject()};
    if (windowOptions == nullptr) {
        MDC_LOGE("cJSON_CreateObject failed when creating windowOptions");
        return nullptr;
    }
    if (!cJSON_AddBoolToObject(windowOptions, supportLandscapeFullscreenField, supportLandscapeFullscreen) ||
        !cJSON_AddBoolToObject(windowOptions, ENABLE_HOOK_FIELD, enableHook)) {
        cJSON_Delete(windowOptions);
        MDC_LOGE("Failed to build windowOptions because of cJSON internal error");
        return nullptr;
    }
    for (const auto field : WINDOW_OPTIONS_PASSTHROUGH_FIELDS) {
        MoveField(windowOptions, splitOptions, field);
    }
    return windowOptions;
}

cJSON* ConfigMerger::BuildArkUIOptions(cJSON* const splitOptions)
{
    bool enableReducedContainerSize{
        ExtractBoolWithDefault(splitOptions, ENABLE_REDUCED_CONTAINER_SIZE_FIELD, false)};

    cJSON* const arkUIOptions{cJSON_CreateObject()};
    if (arkUIOptions == nullptr) {
        MDC_LOGE("cJSON_CreateObject failed when creating arkUIOptions");
        return nullptr;
    }
    if (!cJSON_AddBoolToObject(arkUIOptions, ENABLE_HOOK_FIELD, enableReducedContainerSize)) {
        cJSON_Delete(arkUIOptions);
        MDC_LOGE("Failed to build arkUIOptions because of cJSON internal error");
        return nullptr;
    }
    for (const auto field : ARK_UI_PASSTHROUGH_FIELDS) {
        MoveField(arkUIOptions, splitOptions, field);
    }
    MoveField(arkUIOptions, splitOptions, NAVIGATION_DISABLE_PLACEHOLDER_FIELD, DISABLE_PLACEHOLDER_FIELD);
    MoveField(arkUIOptions, splitOptions, NAVIGATION_DISABLE_DIVIDER_FIELD, DISABLE_DIVIDER_FIELD);
    return arkUIOptions;
}

std::unique_ptr<cJSON, CJsonDeleter> ConfigMerger::DeleteOldChildAndInsertNewChild(cJSON* parentObject,
    const char* const parentDescription, const char* const childField,
    std::unique_ptr<cJSON, CJsonDeleter> newChildItem)
{
    if (!parentObject) {
        MDC_LOGE_REPORT(R"(Failed to override "%{public}s" of "%{public}s", because parentObject was nullptr)",
            childField, parentDescription);
        return newChildItem;
    }
    if (!childField) {
        MDC_LOGE_REPORT(R"(Failed to override "%{public}s" of "%{public}s", because childField was nullptr)",
            childField, parentDescription);
        return newChildItem;
    }

    std::unique_ptr<cJSON, CJsonDeleter> oldChildItem{
        cJSON_DetachItemFromObjectCaseSensitive(parentObject, childField)};
    if (cJSON_AddItemToObject(parentObject, childField, newChildItem.get())) {
        newChildItem.release();
        return nullptr;
    }

    if (oldChildItem) {
        if (cJSON_AddItemToObject(parentObject, childField, oldChildItem.get())) {
            oldChildItem.release();
        } else {
            MDC_LOGE_REPORT(R"(Failed to restore old "%{public}s" of "%{public}s", )"
                "the old value will be dropped", childField, parentDescription);
        }
    }
    return newChildItem;
}

bool ConfigMerger::AddObjectToParent(cJSON* const parent, const char* const field, cJSON* const item)
{
    if (item == nullptr) {
        MDC_LOGE(R"(Failed to attach "%{public}s" because the item was nullptr)", field);
        return false;
    }
    if (!cJSON_AddItemToObject(parent, field, item)) {
        cJSON_Delete(item);
        MDC_LOGE(R"(Failed to attach "%{public}s" because of cJSON internal error)", field);
        return false;
    }
    return true;
}

bool ConfigMerger::ExtractBoolWithDefault(const cJSON* const object, const std::string& field, const bool defaultValue)
{
    cJSON* item{cJSON_GetObjectItemCaseSensitive(object, field.c_str())};
    return cJSON_IsBool(item) ? cJSON_IsTrue(item) : defaultValue;
}

void ConfigMerger::ReplaceField(const MoveInfo& destination, const MoveInfo& source)
{
    std::unique_ptr<cJSON, CJsonDeleter> sourceItem{
        cJSON_DetachItemFromObjectCaseSensitive(source.parentObject, source.childFieldToMove)};
    if (!sourceItem) {
        MDC_LOGE_REPORT(R"(Failed to move /"%{public}s"/"%{public}s" to /"%{public}s"/"%{public}s", )"
            "because the sourceItem didn't exist", source.parentDescription, source.childFieldToMove,
            destination.parentDescription, destination.childFieldToMove);
        return;
    }

    // DeleteOldChildAndInsertNewChild returns nullptr on success, or the item on failure.
    std::unique_ptr<cJSON, CJsonDeleter> newChildItem{DeleteOldChildAndInsertNewChild(
        destination.parentObject, destination.parentDescription,
        destination.childFieldToMove, std::move(sourceItem))};
    if (!newChildItem) {
        return;  // Insertion succeeded.
    }

    // Insertion failed, try to restore the source field.
    if (cJSON_AddItemToObject(source.parentObject, source.childFieldToMove, newChildItem.get())) {
        newChildItem.release();
    } else {
        MDC_LOGE_REPORT(R"(Failed to restore /"%{public}s"/"%{public}s" to source, )"
            "the field will be dropped", source.parentDescription, source.childFieldToMove);
    }
}

void ConfigMerger::MoveField(cJSON* const toObject, cJSON* const fromObject, const char* const field)
{
    MoveField(toObject, fromObject, field, field);
}

void ConfigMerger::MoveField(cJSON* const toObject, cJSON* const fromObject,
    const char* const toField, const char* const fromField)
{
    // Contract: toObject must not already contain toField. MoveField is additive-only;
    // a duplicate key would be silently shadowed by the existing value (cJSON appends
    // without checking), resulting in invisible data corruption.
    if (cJSON_GetObjectItemCaseSensitive(toObject, toField)) {
        MDC_LOGE_REPORT(R"(MoveField contract violation: "%{public}s" already exists in toObject, )"
            "MoveField is additive-only, use ReplaceField for replacement", toField);
        return;
    }
    cJSON* item{cJSON_DetachItemFromObjectCaseSensitive(fromObject, fromField)};
    if (item == nullptr) {
        return;
    }
    if (!cJSON_AddItemToObject(toObject, toField, item)) {
        cJSON_Delete(item);
        MDC_LOGE(R"(Failed to move "%{public}s" to "%{public}s" because of cJSON internal error)",
            fromField, toField);
    }
}

} // CompConfigService
} // OHOS

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#undef cJSON_CreateObject
#undef cJSON_AddItemToObject
#undef cJSON_ReplaceItemInObjectCaseSensitive
#undef cJSON_GetObjectItemCaseSensitive
#undef DeviceHelper
#endif