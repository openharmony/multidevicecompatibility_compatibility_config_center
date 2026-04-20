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
#include "parameters.h"
#include "comp_cfg_utils.h"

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

std::string DeviceHelper::GetProductBrandName() {
    std::string productSeries = system::GetParameter("const.product.name", "");
    std::string_view sv(productSeries);
    
    if (sv.empty()) {
        MDC_LOGW("Product series is empty, defaulting to 'unknown'");
        return "unknown";
    }
    
    size_t firstSpace = sv.find(' ');
    if (firstSpace == std::string_view::npos) {
        MDC_LOGW("Product series has only one word");
        return "unknown";
    }
    
    size_t secondStart = sv.find_first_not_of(' ', firstSpace);
    if (secondStart == std::string_view::npos) {
        return "unknown";
    }
    
    size_t secondEnd = sv.find(' ', secondStart);
    
    return std::string(sv.substr(secondStart, 
        secondEnd == std::string_view::npos ? sv.length() - secondStart : secondEnd - secondStart));
}
}  // namespace CompConfigCommon
}  // namespace OHOS