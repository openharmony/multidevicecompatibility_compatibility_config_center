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

#include "mock_bundle_mgr.h"
#include "comp_config_service_test_mock.h"

namespace OHOS {
namespace AppExecFwk {

ErrCode MockBundleMgr::GetBundleInstallStatus(const std::string &bundleName, const int32_t userId,
    BundleInstallStatus &bundleInstallStatus)
{
    auto it = CompConfigService::g_mockBundleInstallStatusMap.find(userId);
    if (it != CompConfigService::g_mockBundleInstallStatusMap.end()) {
        bundleInstallStatus = it->second;
    } else {
        bundleInstallStatus = BundleInstallStatus::BUNDLE_NOT_EXIST;
    }
    return ERR_OK;
}

sptr<IRemoteObject> MockBundleMgr::AsObject()
{
    return nullptr;
}

ErrCode MockBundleMgr::GetApplicationInfoV9(const std::string &bundleName, const int32_t flags, const int32_t userId,
    ApplicationInfo &applicationInfo)
{
    applicationInfo.bundleName = bundleName;
    applicationInfo.versionCode = 1;
    applicationInfo.isSystemApp = CompConfigService::g_mockIsSystemApp;
    applicationInfo.installSource = CompConfigService::g_mockInstallSource;
    return CompConfigService::g_mockGetApplicationInfoV9Result;
}

ErrCode MockBundleMgr::GetApplicationInfosV9(int32_t flags, int32_t userId,
    std::vector<ApplicationInfo> &appInfos)
{
    appInfos = CompConfigService::g_mockApplicationInfos;
    return CompConfigService::g_mockGetApplicationInfoV9Result;
}

ErrCode MockBundleMgr::GetJsonProfile(ProfileType profileType, const std::string &bundleName,
    const std::string &moduleName, std::string &jsonProfile, const int32_t userId)
{
    jsonProfile = CompConfigService::g_mockEasyGoJson;
    return CompConfigService::g_mockGetJsonProfileResult;
}

ErrCode MockBundleMgr::GetAllJsonProfile(ProfileType profileType, int32_t userId,
    std::vector<JsonProfileInfo> &profileInfos)
{
    profileInfos = CompConfigService::g_mockJsonProfileInfos;
    return CompConfigService::g_mockGetAllJsonProfileResult;
}

}
}