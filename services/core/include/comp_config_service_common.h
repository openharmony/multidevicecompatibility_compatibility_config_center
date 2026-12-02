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

#ifndef COMP_CONFIG_SERVICE_COMMON_H
#define COMP_CONFIG_SERVICE_COMMON_H

#include "cJSON.h"
#include "log_util.h"
#include "trace_util.h"
#include "diag_reporter.h"
#include "device_helper.h"
#include "bundle_mgr_interface.h"

namespace OHOS {
namespace CompConfigService {

using CompConfigCommon::CLABEL;
using HiLog = CompConfigCommon::HiLog;
using DeviceHelper = CompConfigCommon::DeviceHelper;

static constexpr const char* INSTALL_SOURCE_PRE_INSTALLED = "pre-installed";
static constexpr const char* INSTALL_SOURCE_OTA = "ota";
static constexpr const char* INSTALL_SOURCE_RECOVERY = "recovery";

#if defined(COMPATIBILITY_CONFIG_CENTER_APP_NO_LIMIT)
    inline static constexpr bool isAppLimit = !COMPATIBILITY_CONFIG_CENTER_APP_NO_LIMIT;
#else
    inline static constexpr bool isAppLimit = true;
#endif

inline bool checkAppSupported(const AppExecFwk::ApplicationInfo& appInfo)
{
    if (appInfo.bundleName.empty()) {
        return false;
    }
    if (isAppLimit) {
        return !appInfo.isSystemApp ||
           (appInfo.installSource != INSTALL_SOURCE_PRE_INSTALLED &&
            appInfo.installSource != INSTALL_SOURCE_OTA &&
            appInfo.installSource != INSTALL_SOURCE_RECOVERY);
    } else {
        return appInfo.installSource != INSTALL_SOURCE_PRE_INSTALLED &&
            appInfo.installSource != INSTALL_SOURCE_OTA &&
            appInfo.installSource != INSTALL_SOURCE_RECOVERY;
    }

}

struct CJsonDeleter {
    void operator()(cJSON* const p) const
    {
        cJSON_Delete(p);
    }
};

struct CJsonPrintResultDeleter {
    void operator()(void* const p) const
    {
        cJSON_free(p);
    }
};

} // CompConfigService
} // OHOS

#endif // COMP_CONFIG_SERVICE_COMMON_H