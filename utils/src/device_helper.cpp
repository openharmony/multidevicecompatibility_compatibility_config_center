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
    if (isFeatureEnabled.has_value()) {
        return isFeatureEnabled.value();
    }

    const int32_t MIN_RAM_REQUIREMENT = 8;
    const int32_t ramGBUnit = 1024 * 1024 * 1024;
    unsigned long long totalRamInGB = 0;
    struct sysinfo info;
    if (sysinfo(&info) == 0) {
        unsigned long long totalRam = (unsigned long long)info.totalram * info.mem_unit;
        totalRamInGB = totalRam / ramGBUnit;
        MDC_LOGI("Total RAM: %{public}llu GB", totalRamInGB);
    } else {
        MDC_LOGI("Total RAM fetch failed");
    }

    std::string deviceType = system::GetParameter("const.product.devicetype", "unknown");
    MDC_LOGI("DeviceType: %{public}s", deviceType.c_str());
    
    isFeatureEnabled = true;
    if ((deviceType == "phone") && (totalRamInGB <= MIN_RAM_REQUIREMENT)) {
        isFeatureEnabled = false;
        MDC_LOGW("CompConfigCenter feature disabled because of device type");
    }
    return isFeatureEnabled.value();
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
    std::ifstream file(foldStatusPath);
    if (!file.is_open()) {
        MDC_LOGW("fold_status.json not found at %{public}s", foldStatusPath.c_str());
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
}  // namespace CompConfigCommon
}  // namespace OHOS