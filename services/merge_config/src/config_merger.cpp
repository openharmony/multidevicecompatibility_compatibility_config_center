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
    if (!alternateRows) {
        return rows;
    }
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
        std::unique_ptr<char, CJsonPrintResultDeleter> value{cJSON_PrintUnformatted(element)};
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
    bool isForceSplitProcessed = false;
    std::unordered_map<std::string, std::string> easyGoMappingMap =
            ConfigMetaHelper::GetInstance().GetEasyGoMappingMap();
    for (auto &[optionsFieldFromDeveloper, optionsFieldWithNamespace] : easyGoMappingMap) {
        if (!ConfigMetaHelper::GetInstance().IsCompatibleConfigEnable(optionsFieldFromDeveloper)) {
            MDC_LOGI(R"(ConfigMerger::MergeEasyGoConfig, field "%{public}s" is not enabled)",
                     optionsFieldFromDeveloper.c_str());
            continue;
        }
        if (optionsFieldFromDeveloper == "displayModeOptions" ||
                   optionsFieldFromDeveloper == "settingDisplayOptions") {
            if (!isForceSplitProcessed) {
                MergeModeOptions(processedConfigPointer, developerConfigPointer, easyGoMappingMap);
                isForceSplitProcessed = true;
            }
        } else {
            ReplaceGeneralOptions(processedConfigPointer, developerConfigPointer, optionsFieldFromDeveloper,
                optionsFieldWithNamespace);
        }
    }
}

std::unique_ptr<cJSON, CJsonDeleter> ConfigMerger::ParseEasyGoJson(
    const std::string& easyGoJson, const std::string& deviceType)
{
    // CompConfigService only runs on 5 types of devices: phone, tablet, 2in1, tv, car.
    if (easyGoJson.empty()) {
        MDC_LOGD("ParseEasyGoJson early return, deviceType=%{public}s, easyGoJsonSize=%{public}zu",
            deviceType.c_str(), easyGoJson.size());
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
    if (deviceType == "tv" || deviceType == "car") {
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
        cJSON_GetObjectItemCaseSensitive(commonItem, displayModeOptionsField_.c_str())};
    if (!displayModeOptionsItem) {
        return;
    }
    MDC_LOGI("handle disableSplitByDefault param");
    cJSON* const routerSplitOptionItem{
        cJSON_GetObjectItemCaseSensitive(displayModeOptionsItem, routerSplitOptions_.c_str())};
    cJSON* const navigationSplitOptionItem{
        cJSON_GetObjectItemCaseSensitive(displayModeOptionsItem, navigationSplitOptions_.c_str())};
    if (routerSplitOptionItem) {
        cJSON_DeleteItemFromObjectCaseSensitive(routerSplitOptionItem, disableSplitByDefaultField_);
    } else if (navigationSplitOptionItem) {
        cJSON_DeleteItemFromObjectCaseSensitive(navigationSplitOptionItem, disableSplitByDefaultField_);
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
            continue;
        }
        if (fieldsInDeviceItem.find(subItem->string) != fieldsInDeviceItem.end()) {
            MDC_LOGD(R"("%{public}s" already existed in device, skip moving it)", subItem->string);
            continue;
        }
        if (!cJSON_AddItemToObject(deviceConfig, subItem->string, subItem)) {
            MDC_LOGE(R"(Failed to move "%{public}s" because of cJSON internal error)", subItem->string);
            cJSON_Delete(subItem);
        }
        MDC_LOGD(R"("%{public}s" only existed in common, move it to device)", subItem->string);
    }
}

void ConfigMerger::ReplaceGeneralOptions(cJSON* const processedConfig, cJSON* const developerConfig,
    std::string optionsFieldFromDeveloper, std::string optionsFieldWithNamespace)
{
    const cJSON* const optionsItemFromDeveloper{
        cJSON_GetObjectItemCaseSensitive(developerConfig, optionsFieldFromDeveloper.c_str())};
    if (optionsItemFromDeveloper) {
        MDC_LOGI(R"("%{public}s" existed in the easy_go.json, move it to processedConfig)",
            optionsFieldFromDeveloper.c_str());
        const MoveInfo destination{
            processedConfig, "processedConfig", optionsFieldWithNamespace.c_str()};
        const MoveInfo source{developerConfig, "developerConfig", optionsFieldFromDeveloper.c_str()};
        MoveItem(destination, source);
    } else {
        MDC_LOGI(R"("%{public}s" didn't exist in the easy_go.json, no need to override processedConfig)",
            optionsFieldFromDeveloper.c_str());
    }
}

bool ConfigMerger::MergeModeOptions(cJSON *const processedConfig, const cJSON *const developerConfig,
                                    std::unordered_map<std::string, std::string> easyGoMappingMap)
{
    // CompConfigService only runs on 5 types of devices: phone, tablet, 2in1, tv, car.
    // So when `MergeModeOptions` is called, `deviceType` can only be one of (phone|tablet|2in1).
    // But "displayModeOptions" in easy_go.json is not enabled on 2in1.
    // So when the current device is 2in1, CompConfigService doesn't merge "modeOptions".
    std::string wideWindowMode;
    std::string squareWindowMode;
    cJSON* displayModeOptions{ProcessWideAndSquareWindowMode(developerConfig, wideWindowMode, squareWindowMode)};
    if (!displayModeOptions) {
        MDC_LOGI(R"(No need to merge modeOptions because "displayModeOptions" is not valid, )"
            R"(merge "settingDisplayOptions" instead)");
        MergeSettingDisplayOptions(processedConfig, developerConfig);
        return false;
    }
    MDC_LOGI(R"("displayModeOptions" is valid)");

    std::string modeOptionsField = "";
    auto it = easyGoMappingMap.find("displayModeOptions");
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
    TryMoveItem(newModeOptions.get(), oldModeOptionsPointer, "freeWindowMode");
    TryMoveItem(newModeOptions.get(), oldModeOptionsPointer, "priorityFreeWindowMode");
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

void ConfigMerger::MergeSettingDisplayOptions(cJSON* const processedConfig, const cJSON* const developerConfig)
{
    cJSON* settingDisplayOptions = cJSON_GetObjectItemCaseSensitive(developerConfig, "settingDisplayOptions");
    if (!cJSON_IsObject(settingDisplayOptions)) {
        MDC_LOGI("settingDisplayOptions didn't exist or was not a JSON object");
        return;
    }
    cJSON* showSplitSettings = cJSON_GetObjectItemCaseSensitive(settingDisplayOptions, "showSplitSettings");
    if (!cJSON_IsString(showSplitSettings)) {
        MDC_LOGI("showSplitSettings didn't exist or was not a string");
        return;
    }
    MDC_LOGI(R"("settingDisplayOptions.showSplitSettings" existed. Execute merging)");

    cJSON* processedsettingDisplayOptions = cJSON_GetObjectItemCaseSensitive(processedConfig, "settingDisplayOptions");
    if (!cJSON_IsObject(processedsettingDisplayOptions)) {
        cJSON_DeleteItemFromObjectCaseSensitive(processedConfig, "settingDisplayOptions");
        processedsettingDisplayOptions = cJSON_CreateObject();
        cJSON_AddItemToObject(processedConfig, "settingDisplayOptions", processedsettingDisplayOptions);
    }

    cJSON* newshowSplitSettings = cJSON_CreateString(showSplitSettings->valuestring);
    if (!cJSON_ReplaceItemInObjectCaseSensitive(
        processedsettingDisplayOptions, "showSplitSettings", newshowSplitSettings)) {
        cJSON_AddItemToObject(processedsettingDisplayOptions, "showSplitSettings", newshowSplitSettings);
    }
}

cJSON* ConfigMerger::ProcessWideAndSquareWindowMode(
    const cJSON* const developerConfig, std::string& wideWindowMode, std::string& squareWindowMode)
{
    cJSON* displayModeOptionsItem{cJSON_GetObjectItemCaseSensitive(developerConfig, displayModeOptionsField_.c_str())};
    if (!cJSON_IsObject(displayModeOptionsItem)) {
        MDC_LOGI(R"("%{public}s" was not valid, because it didn't exist or was not a JSON object)",
            displayModeOptionsField_.c_str());
        return nullptr;
    }
    if (!FillWideWindowMode(displayModeOptionsItem, wideWindowMode)) {
        return nullptr;
    }
    FillSquareWindowMode(displayModeOptionsItem, squareWindowMode);
    if ((wideWindowMode == navigationSplitValue_ && squareWindowMode == routerSplitValue_) ||
        (wideWindowMode == routerSplitValue_ && squareWindowMode == navigationSplitValue_)) {
        MDC_LOGI(R"("%{public}s" was not valid, )"
            R"(because "%{public}s" and "%{public}s" were not the same kind of split)",
            displayModeOptionsField_.c_str(), wideWindowModeField_.c_str(), squareWindowModeField_.c_str());
        return nullptr;
    }
    MDC_LOGD(R"("%{public}s" was valid)", displayModeOptionsField_.c_str());
    return displayModeOptionsItem;
}

bool ConfigMerger::FillWideWindowMode(const cJSON* const displayModeOptions, std::string& wideWindowMode)
{
    cJSON* wideWindowModeFromDeveloper{
        cJSON_GetObjectItemCaseSensitive(displayModeOptions, wideWindowModeField_.c_str())};
    if (!cJSON_IsString(wideWindowModeFromDeveloper)) {
        MDC_LOGI(R"(/"%{public}s"/"%{public}s" didn't exist or was not a string)",
            displayModeOptionsField_.c_str(), wideWindowModeField_.c_str());
        return false;
    }
    wideWindowMode = wideWindowModeFromDeveloper->valuestring ? wideWindowModeFromDeveloper->valuestring : "";
    if (windowModeNumberByString_.count(wideWindowMode) == 0) {
        MDC_LOGI(R"(/"%{public}s"/"%{public}s" was not one of ("%{public}s"|"%{public}s"|"%{public}s"))",
            displayModeOptionsField_.c_str(), wideWindowMode.c_str(),
            routerSplitValue_.c_str(), navigationSplitValue_.c_str(), originalValue_.c_str());
        return false;
    }
    MDC_LOGD(R"(/"%{public}s"/"%{public}s" was "%{public}s")",
        displayModeOptionsField_.c_str(), wideWindowMode.c_str(), wideWindowMode.c_str());
    return true;
}

void ConfigMerger::FillSquareWindowMode(const cJSON* const displayModeOptions, std::string& squareWindowMode)
{
    squareWindowMode = originalValue_;
    cJSON* squareWindowModeItem{cJSON_GetObjectItemCaseSensitive(displayModeOptions, squareWindowModeField_.c_str())};
    if (!cJSON_IsString(squareWindowModeItem)) {
        MDC_LOGD(R"(/"%{public}s"/"%{public}s" didn't exist or was not a string)",
            displayModeOptionsField_.c_str(), squareWindowModeField_.c_str());
        MDC_LOGD(R"(Assigned "%{public}s" to %{public}s)", squareWindowMode.c_str(), squareWindowModeField_.c_str());
        return;
    }
    const std::string fieldValue{squareWindowModeItem->valuestring ? squareWindowModeItem->valuestring : ""};
    if (windowModeNumberByString_.count(fieldValue) == 0) {
        MDC_LOGD(R"(/"%{public}s"/"%{public}s" was not one of ("%{public}s"|"%{public}s"|"%{public}s"))",
            displayModeOptionsField_.c_str(), squareWindowModeField_.c_str(),
            routerSplitValue_.c_str(), navigationSplitValue_.c_str(), originalValue_.c_str());
        MDC_LOGD(R"(Assigned "%{public}s" to %{public}s)", squareWindowMode.c_str(), squareWindowModeField_.c_str());
        return;
    }
    squareWindowMode = fieldValue;
    MDC_LOGD(R"(/"%{public}s"/"%{public}s" was "%{public}s")",
        displayModeOptionsField_.c_str(), squareWindowModeField_.c_str(), squareWindowMode.c_str());
}

std::unique_ptr<cJSON, CJsonDeleter> ConfigMerger::BuildNewModeOptions(
    const cJSON* const displayModeOptions, const std::string& wideWindowMode,
    const std::string& squareWindowMode)
{
    if (!cJSON_IsObject(displayModeOptions) ||
        windowModeNumberByString_.find(wideWindowMode) == windowModeNumberByString_.cend() ||
        windowModeNumberByString_.find(squareWindowMode) == windowModeNumberByString_.cend()) {
        MDC_LOGE("displayModeOptions was not a JSON object or (wideWindowMode|squareWindowMode) was not valid");
        return nullptr;
    }

    std::unique_ptr<cJSON, CJsonDeleter> newModeOptions{cJSON_CreateObject()};
    if (!newModeOptions) {
        MDC_LOGE("cJSON_CreateObject failed when creating newModeOptions");
        return nullptr;
    }

    if (wideWindowMode == originalValue_ && squareWindowMode == originalValue_) {
        MDC_LOGI(R"(Both "%{public}s" and "%{public}s" are "%{public}s")",
            wideWindowModeField_.c_str(), squareWindowModeField_.c_str(), originalValue_.c_str());
        return newModeOptions;
    }

    // When `BuildNewModeOptions` is called, `ProcessWideAndSquareWindowMode` must have been called,
    // which is to guarantee that wideWindowMode and squareWindowMode are not different kinds of split.
    // It's already processed that wideWindowMode and squareWindowMode are both "original"
    // So one of wideWindowMode and squareWindowMode must be split.
    // When they are both split, they must be the same kind of split.
    const bool isNavigationSplit{wideWindowMode == navigationSplitValue_ || squareWindowMode == navigationSplitValue_};
    const char* splitOptionsField{isNavigationSplit ? "navigationSplitOptions" : "routerSplitOptions"};
    cJSON* const splitOptions{cJSON_GetObjectItemCaseSensitive(displayModeOptions, splitOptionsField)};
    if (!cJSON_IsObject(splitOptions)) {
        MDC_LOGE(R"("%{public}s" didn't exist or was not a JSON Object)", splitOptionsField);
        return nullptr;
    }
    const bool disableSplitByDefault{ExtractBoolWithDefault(splitOptions, disableSplitByDefaultField_, false)};
    using CompConfigCommon::BoolToString;
    MDC_LOGI("%{public}s=%{public}s", disableSplitByDefaultField_, BoolToString(disableSplitByDefault));
    AddWindowModeToNewModeOptions(newModeOptions.get(), disableSplitByDefault,
        wideWindowMode, wideWindowModeField_.c_str(), priorityWideWindowModeField_);
    AddWindowModeToNewModeOptions(newModeOptions.get(), disableSplitByDefault,
        squareWindowMode, squareWindowModeField_.c_str(), prioritySquareWindowModeField_);
    cJSON_AddItemToObject(newModeOptions.get(), "windowOptions", BuildWindowOptions(splitOptions));
    cJSON_AddItemToObject(newModeOptions.get(), "arkUIOptions", BuildArkUIOptions(splitOptions, isNavigationSplit));
    return newModeOptions;
}

bool ConfigMerger::IsWindowModeSplit(const std::string& windowMode)
{
    return windowMode == routerSplitValue_ || windowMode == navigationSplitValue_;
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
    const auto iterator{windowModeNumberByString_.find(windowMode)};
    if (iterator == windowModeNumberByString_.cend()) {
        MDC_LOGE(R"(%{public}s="%{public}s" was not one of ("%{public}s"|"%{public}s"|"%{public}s"))", windowModeField,
            windowMode.c_str(), routerSplitValue_.c_str(), navigationSplitValue_.c_str(), originalValue_.c_str());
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

cJSON* ConfigMerger::BuildWindowOptions(const cJSON* const splitOptions)
{
    const char* supportLandscapeFullscreenField{"supportLandscapeFullscreen"};
    const char* drawableRectHookField{"drawableRectHook"};
    const char* enableInSplitScreenField{"enableInSplitScreen"};
    bool supportLandscapeFullscreen{ExtractBoolWithDefault(splitOptions, supportLandscapeFullscreenField, true)};
    bool drawableRectHook{ExtractBoolWithDefault(splitOptions, drawableRectHookField, false)};
    bool enableInSplitScreen{ExtractBoolWithDefault(splitOptions, enableInSplitScreenField, false)};
    bool enableHook{ExtractBoolWithDefault(splitOptions, enableReducedContainerSizeField_.c_str(), false)};

    const char* enableHookField{"enableHook"};
    cJSON* windowOptions{cJSON_CreateObject()};
    cJSON_AddBoolToObject(windowOptions, supportLandscapeFullscreenField, supportLandscapeFullscreen);
    cJSON_AddBoolToObject(windowOptions, drawableRectHookField, drawableRectHook);
    cJSON_AddBoolToObject(windowOptions, enableInSplitScreenField, enableInSplitScreen);
    cJSON_AddBoolToObject(windowOptions, enableHookField, enableHook);
    return windowOptions;
}

cJSON* ConfigMerger::BuildArkUIOptions(cJSON* const splitOptions, const bool isNavigationSplit)
{
    const char* modeField{"mode"};
    const char* dialogSupportSplitField{"dialogSupportSplit"};
    double mode{ExtractDoubleWithDefault(splitOptions, modeField, 1)};
    bool dialogSupportSplit{ExtractBoolWithDefault(splitOptions, dialogSupportSplitField, true)};
    bool enableReducedContainerSize{
        ExtractBoolWithDefault(splitOptions, enableReducedContainerSizeField_.c_str(), false)};

    cJSON* const arkUIOptions{cJSON_CreateObject()};
    cJSON_AddNumberToObject(arkUIOptions, modeField, mode);
    cJSON_AddBoolToObject(arkUIOptions, dialogSupportSplitField, dialogSupportSplit);
    cJSON_AddBoolToObject(arkUIOptions, enableHookField_, enableReducedContainerSize);
    TryMoveItem(arkUIOptions, splitOptions, "homePage");
    TryMoveItem(arkUIOptions, splitOptions, "relatedPage");
    TryMoveItem(arkUIOptions, splitOptions, "fullScreenPages");
    TryMoveItem(arkUIOptions, splitOptions, "transPages");
    TryMoveItem(arkUIOptions, splitOptions, "pagePairs");
    TryMoveItem(arkUIOptions, splitOptions, "splitDividerColor");
    TryMoveItem(arkUIOptions, splitOptions, "wideSplit");
    TryMoveItem(arkUIOptions, splitOptions, "squareSplit");
    TryMoveItem(arkUIOptions, splitOptions, "enablePageLevelSplit");
    TryMoveItem(arkUIOptions, splitOptions, "enableInheritSplitStrategy");
    TryMoveItem(arkUIOptions, splitOptions, "pageSplitOptions");
    if (isNavigationSplit) {
        bool disablePlaceholder{ExtractBoolWithDefault(splitOptions, "disablePlaceholder", false)};
        bool disableDivider{ExtractBoolWithDefault(splitOptions, "disableDivider", false)};
        cJSON_AddBoolToObject(arkUIOptions, "navigationDisablePlaceholder", disablePlaceholder);
        cJSON_AddBoolToObject(arkUIOptions, "navigationDisableDivider", disableDivider);
        TryMoveItem(arkUIOptions, splitOptions, "homeNavigationId");
    }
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

    cJSON_DeleteItemFromObjectCaseSensitive(parentObject, childField);
    if (cJSON_AddItemToObject(parentObject, childField, newChildItem.get())) {
        MDC_LOGD(R"(Overriding "%{public}s" of "%{public}s" successful)", childField, parentDescription);
        newChildItem.release();
        return nullptr;
    } else {
        MDC_LOGE_REPORT(R"(Failed to override "%{public}s" of "%{public}s" because of cJSON internal error)",
            childField, parentDescription);
        return newChildItem;
    }
}

bool ConfigMerger::ExtractBoolWithDefault(const cJSON* const object, const std::string& field, const bool defaultValue)
{
    cJSON* item{cJSON_GetObjectItemCaseSensitive(object, field.c_str())};
    return cJSON_IsBool(item) ? cJSON_IsTrue(item) : defaultValue;
}

double ConfigMerger::ExtractDoubleWithDefault(
    const cJSON* const object, const std::string& field, const double defaultValue)
{
    cJSON* item{cJSON_GetObjectItemCaseSensitive(object, field.c_str())};
    return cJSON_IsNumber(item) ? item->valuedouble : defaultValue;
}

void ConfigMerger::MoveItem(const MoveInfo& destination, const MoveInfo& source)
{
    std::unique_ptr<cJSON, CJsonDeleter> sourceItem{
        cJSON_DetachItemFromObjectCaseSensitive(source.parentObject, source.childFieldToMove)};
    if (!sourceItem) {
        MDC_LOGE_REPORT(R"(Failed to move /"%{public}s"/"%{public}s" to /"%{public}s"/"%{public}s", )"
            "because the sourceItem didn't exist", source.parentDescription, source.childFieldToMove,
            destination.parentDescription, destination.childFieldToMove);
        return;
    }

    std::unique_ptr<cJSON, CJsonDeleter> newChildItem{DeleteOldChildAndInsertNewChild(
        destination.parentObject, destination.parentDescription,
        destination.childFieldToMove, std::move(sourceItem))};
    if (!newChildItem) {
        // Failed to insert newChildItem, so restore it to destination.
        cJSON_AddItemToObject(source.parentObject, source.childFieldToMove, newChildItem.release());
    }
}

void ConfigMerger::TryMoveItem(cJSON* const toObject, cJSON* const fromObject, const std::string& field)
{
    cJSON* item{cJSON_DetachItemFromObjectCaseSensitive(fromObject, field.c_str())};
    cJSON_AddItemToObject(toObject, field.c_str(), item);
}

void ConfigMerger::TryMoveItem(cJSON* const toObject, cJSON* const fromObject,
    const std::string& toField, const std::string& fromField)
{
    cJSON* item{cJSON_DetachItemFromObjectCaseSensitive(fromObject, fromField.c_str())};
    cJSON_AddItemToObject(toObject, toField.c_str(), item);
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