/*
 * Copyright (c) 2026-2026 Huawei Device Co., Ltd.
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

#include <sys/sysinfo.h>
#include <string>
#include <string_view>
#include <fstream>
#include "parameters.h"
#include "comp_cfg_utils.h"
#include "cJSON.h"
#include "version_utils.h"

namespace OHOS {
namespace CompConfigCommon {

bool DeviceHelper::ShouldEnableFeature_()
{
    MDC_LOGD("ShouldEnableFeature returns %{public}d NoStartMacroStr: %{public}s",
        isFeatureEnabled, NO_START_MACRO_CONTENT.c_str());
    return isFeatureEnabled;
}

std::string DeviceHelper::GetFoldScreenStatus(const std::string &configDir)
{
    std::string foldType = system::GetParameter("const.window.foldscreen.type", "");
    if (foldType.empty()) {
        MDC_LOGW("Fold screen type is empty, returning 'NO_FOLD'");
        return "NO_FOLD";
    }
    MDC_LOGI("Fold screen type parameter: %{public}s", foldType.c_str());
    size_t dotPos = foldType.find(',');
    std::string typeCode = (dotPos != std::string::npos) ? foldType.substr(0, dotPos) : foldType;
    
    std::string foldStatusPath = configDir + VersionUtils::FOLD_STATUS_FILENAME;
    char resolvedPath[PATH_MAX + 1];
    if (realpath(foldStatusPath.c_str(), resolvedPath) == nullptr) {
        MDC_LOGW("Failed to resolve realpath for fold_status.json");
        return "NO_FOLD";
    }
    resolvedPath[PATH_MAX] = '\0';
    std::ifstream file(resolvedPath);
    if (!file.is_open()) {
        MDC_LOGW("fold_status.json not found at %{public}s", resolvedPath);
        return "NO_FOLD";
    }
    
    std::string jsonContent((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    
    if (jsonContent.empty()) {
        MDC_LOGW("fold_status.json is empty");
        return "NO_FOLD";
    }
    
    cJSON *root = cJSON_Parse(jsonContent.c_str());
    if (root == nullptr) {
        MDC_LOGE("Failed to parse fold_status.json");
        return "NO_FOLD";
    }
    
    cJSON *item = cJSON_GetObjectItem(root, typeCode.c_str());
    if (item == nullptr || !cJSON_IsString(item)) {
        MDC_LOGW("Type code '%{public}s' not found in fold_status.json", typeCode.c_str());
        cJSON_Delete(root);
        return "NO_FOLD";
    }
    
    std::string result = item->valuestring;
    cJSON_Delete(root);
    
    MDC_LOGI("Fold status mapping: %{public}s -> %{public}s", typeCode.c_str(), result.c_str());
    return result;
}

std::string DeviceHelper::GetDeviceType()
{
    return system::GetParameter("const.product.devicetype", "unknown");
}

// when has alternateMode, the value 0 means tablet as main mode, 1 means 2in1 as main mode
std::string DeviceHelper::GetAlternateModeDeviceType()
{
    static const std::string alternateModeDeviceType = HasAlternateMode() ?
        (GetMainMode() == MAIN_MODE_TABLET ? DEVICE_TYPE_2IN1 : DEVICE_TYPE_TABLET) : "";
    return alternateModeDeviceType;
}

std::string DeviceHelper::GetPersistSceneboardIspcmode()
{
    return system::GetParameter("persist.sceneboard.ispcmode", "");
}

std::string DeviceHelper::GetMainMode()
{
    return system::GetParameter("const.sceneboard.mainmode", "");
}

// If any parameter is missing or invalid, the "dual mode" status is considered false.
// Valid values ​​for `persist.sceneboard.ispcmode` are `true` or `false`.
// `true` indicates the current device mode is in 2in1;
// `false` indicates in tablet.
// Valid values ​​for `const.sceneboard.mainmode` are `0` or `1`.
// `0` means the primary mode is "tablet."
// `1` means the primary mode is "2in1."
bool DeviceHelper::HasAlternateMode_()
{
    std::string persistSceneboardIspcmode = GetPersistSceneboardIspcmode();
    std::string mainmode = GetMainMode();
    if (persistSceneboardIspcmode != PERSIST_SCENEBOARD_ISPCMODE_TRUE &&
        persistSceneboardIspcmode != PERSIST_SCENEBOARD_ISPCMODE_FALSE) {
        return false;
    }
    if (mainmode != MAIN_MODE_TABLET && mainmode != MAIN_MODE_2IN1) {
        return false;
    }
    return true;
}
}  // namespace CompConfigCommon
}  // namespace OHOS