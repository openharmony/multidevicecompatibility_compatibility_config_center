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

#ifndef COMPATIBILITY_CONFIG_CENTER_BMS_PROXY_H
#define COMPATIBILITY_CONFIG_CENTER_BMS_PROXY_H

#include <optional>
#include <string>
#include <vector>

#include "bundle_mgr_interface.h"

namespace OHOS {
namespace CompConfigService {

class BmsProxy {
public:
    BmsProxy() = delete;

    static sptr<AppExecFwk::IBundleMgr> GetProxy();

    static std::optional<OHOS::ErrCode> GetAllInstalledApps(
        std::vector<AppExecFwk::ApplicationInfo>& appInfos);
    static std::optional<OHOS::ErrCode> GetAppInfo(
        const std::string& bundleName, AppExecFwk::ApplicationInfo& applicationInfo);
    static std::optional<OHOS::ErrCode> GetEasyGoJsonProfile(
        const std::string& bundleName, std::string& profile);
    static std::optional<OHOS::ErrCode> GetAllProfiles(
        AppExecFwk::ProfileType profileType,
        std::vector<AppExecFwk::JsonProfileInfo>& profileInfos);

    static std::optional<OHOS::ErrCode> GetAllJsonProfile(AppExecFwk::ProfileType profileType, int32_t userId,
        std::vector<AppExecFwk::JsonProfileInfo>& profileInfos);
    static std::optional<OHOS::ErrCode> GetApplicationInfosV9(int32_t flags, int32_t userId,
        std::vector<AppExecFwk::ApplicationInfo>& appInfos);
    static std::optional<OHOS::ErrCode> GetApplicationInfoV9(const std::string& bundleName, int32_t flags,
        int32_t userId, AppExecFwk::ApplicationInfo& applicationInfo);
    static std::optional<OHOS::ErrCode> GetJsonProfile(AppExecFwk::ProfileType profileType,
        const std::string& bundleName, const std::string& moduleName, std::string& profile, int32_t userId);
    static std::optional<OHOS::ErrCode> GetBundleInstallStatus(const std::string& bundleName, int32_t userId,
        AppExecFwk::BundleInstallStatus& status);

private:
    static constexpr int32_t USER_ID = -3;
    static constexpr int32_t FLAGS = static_cast<int32_t>(
        AppExecFwk::GetApplicationFlag::GET_APPLICATION_INFO_WITH_DISABLE);
};

} // CompConfigService
} // OHOS

#endif // COMPATIBILITY_CONFIG_CENTER_BMS_PROXY_H
