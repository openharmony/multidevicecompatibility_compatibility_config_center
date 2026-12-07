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

#include "bms_proxy.h"

#include "diag_reporter.h"

#include "system_ability_definition.h"
#include "if_system_ability_manager.h"
#include "iservice_registry.h"

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#include "comp_config_service_test_mock.h"
#endif

namespace OHOS {
namespace CompConfigService {

sptr<AppExecFwk::IBundleMgr> BmsProxy::GetProxy()
{
#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
    if (g_useMockBundleMgr) {
        return GetMockBundleManager();
    }
#endif
    const sptr<ISystemAbilityManager> samgrProxy{SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager()};
    if (!samgrProxy) {
        MDC_LOGE_REPORT("Getting samgrProxy failed");
        return nullptr;
    }
    const sptr<IRemoteObject> bundleMgrRemote{samgrProxy->GetSystemAbility(BUNDLE_MGR_SERVICE_SYS_ABILITY_ID)};
    if (!bundleMgrRemote) {
        MDC_LOGE_REPORT("Getting bundleMgrRemote failed");
        return nullptr;
    }
    const sptr<AppExecFwk::IBundleMgr> bundleMgrProxy{iface_cast<AppExecFwk::IBundleMgr>(bundleMgrRemote)};
    if (!bundleMgrProxy) {
        MDC_LOGE_REPORT("Getting bundleMgrProxy failed");
        return nullptr;
    }
    return bundleMgrProxy;
}

// Business-oriented wrappers: delegate to raw wrappers with standard parameters.
std::optional<OHOS::ErrCode> BmsProxy::GetAllInstalledApps(
    std::vector<AppExecFwk::ApplicationInfo>& appInfos)
{
    return GetApplicationInfosV9(FLAGS, USER_ID, appInfos);
}

std::optional<OHOS::ErrCode> BmsProxy::GetAppInfo(
    const std::string& bundleName, AppExecFwk::ApplicationInfo& applicationInfo)
{
    return GetApplicationInfoV9(bundleName, FLAGS, USER_ID, applicationInfo);
}

std::optional<OHOS::ErrCode> BmsProxy::GetEasyGoJsonProfile(
    const std::string& bundleName, std::string& profile)
{
    // easy_go.json must be in the module of type "entry".
    // When moduleName is empty, GetJsonProfile will try getting easy_go.json in the module of type "entry".
    return GetJsonProfile(AppExecFwk::ProfileType::EASY_GO_PROFILE, bundleName, "", profile, USER_ID);
}

std::optional<OHOS::ErrCode> BmsProxy::GetAllProfiles(
    AppExecFwk::ProfileType profileType,
    std::vector<AppExecFwk::JsonProfileInfo>& profileInfos)
{
    return GetAllJsonProfile(profileType, USER_ID, profileInfos);
}

// Raw IPC wrappers (BMS interface mirror).
std::optional<OHOS::ErrCode> BmsProxy::GetAllJsonProfile(AppExecFwk::ProfileType profileType, int32_t userId,
    std::vector<AppExecFwk::JsonProfileInfo>& profileInfos)
{
    const sptr<AppExecFwk::IBundleMgr> proxy{GetProxy()};
    if (!proxy) {
        MDC_LOGE_REPORT("GetAllJsonProfile skipped, BundleMgr proxy unavailable");
        return std::nullopt;
    }
    return static_cast<OHOS::ErrCode>(proxy->GetAllJsonProfile(profileType, userId, profileInfos));
}

std::optional<OHOS::ErrCode> BmsProxy::GetApplicationInfosV9(int32_t flags, int32_t userId,
    std::vector<AppExecFwk::ApplicationInfo>& appInfos)
{
    const sptr<AppExecFwk::IBundleMgr> proxy{GetProxy()};
    if (!proxy) {
        MDC_LOGE_REPORT("GetApplicationInfosV9 skipped, BundleMgr proxy unavailable");
        return std::nullopt;
    }
    return proxy->GetApplicationInfosV9(flags, userId, appInfos);
}

std::optional<OHOS::ErrCode> BmsProxy::GetApplicationInfoV9(const std::string& bundleName, int32_t flags,
    int32_t userId, AppExecFwk::ApplicationInfo& applicationInfo)
{
    const sptr<AppExecFwk::IBundleMgr> proxy{GetProxy()};
    if (!proxy) {
        MDC_LOGE_REPORT("GetApplicationInfoV9 skipped, BundleMgr proxy unavailable");
        return std::nullopt;
    }
    return proxy->GetApplicationInfoV9(bundleName, flags, userId, applicationInfo);
}

std::optional<OHOS::ErrCode> BmsProxy::GetJsonProfile(AppExecFwk::ProfileType profileType,
    const std::string& bundleName, const std::string& moduleName, std::string& profile, int32_t userId)
{
    const sptr<AppExecFwk::IBundleMgr> proxy{GetProxy()};
    if (!proxy) {
        MDC_LOGE_REPORT("GetJsonProfile skipped, BundleMgr proxy unavailable");
        return std::nullopt;
    }
    return proxy->GetJsonProfile(profileType, bundleName, moduleName, profile, userId);
}

std::optional<OHOS::ErrCode> BmsProxy::GetBundleInstallStatus(const std::string& bundleName, int32_t userId,
    AppExecFwk::BundleInstallStatus& status)
{
    const sptr<AppExecFwk::IBundleMgr> proxy{GetProxy()};
    if (!proxy) {
        MDC_LOGE_REPORT("GetBundleInstallStatus skipped, BundleMgr proxy unavailable");
        return std::nullopt;
    }
    return proxy->GetBundleInstallStatus(bundleName, userId, status);
}

} // CompConfigService
} // OHOS
