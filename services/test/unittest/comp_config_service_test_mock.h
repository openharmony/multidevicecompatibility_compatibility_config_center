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

#ifndef COMP_CONFIG_SERVICE_TEST_MOCK_H
#define COMP_CONFIG_SERVICE_TEST_MOCK_H

#include <map>
#include <string>
#include <tuple>
#include <vector>
#include "bundle_mgr_interface.h"
#include "errors.h"
#include "version_utils.h"
#include "log_util.h"

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#include "service_error_info.h"
#include "config_processor.h"
#endif

namespace OHOS {
namespace CompConfigService {

using OHOS::CompConfigCommon::HiLog;
using OHOS::CompConfigCommon::CLABEL;

extern std::map<int32_t, OHOS::AppExecFwk::BundleInstallStatus> g_mockBundleInstallStatusMap;

inline bool g_useMockBundleMgr = false;
inline bool g_mockBundleMgrFailure = false;
inline OHOS::ErrCode g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
inline std::vector<OHOS::AppExecFwk::ApplicationInfo> g_mockApplicationInfos = {};
inline OHOS::ErrCode g_mockGetJsonProfileResult = OHOS::ERR_OK;
inline std::string g_mockEasyGoJson = "";
inline int g_mockGetAllJsonProfileResult = 0;
inline std::vector<OHOS::AppExecFwk::JsonProfileInfo> g_mockJsonProfileInfos = {};

inline bool g_useMockCommonEventManager = false;
inline bool g_mockPublishCommonEventResult = true;
inline std::vector<bool> g_mockPublishCommonEventResults = {};
inline bool g_mockPublishResult = true;

inline bool NextPublishCommonEventResult()
{
    if (!g_mockPublishCommonEventResults.empty()) {
        bool result = g_mockPublishCommonEventResults.front();
        if (g_mockPublishCommonEventResults.size() > 1) {
            g_mockPublishCommonEventResults.erase(g_mockPublishCommonEventResults.begin());
        }
        return result;
    }
    return g_mockPublishCommonEventResult;
}

inline bool PublishMock(const sptr<IRemoteObject>& obj)
{
    (void)obj;
    MDC_LOGI("PublishMock called! returning: %{public}s", g_mockPublishResult ? "true" : "false");
    return g_mockPublishResult;
}

inline bool g_mockAddSystemAbilityListenerResult = true;
inline std::map<int32_t, bool> g_mockAddSystemAbilityListenerResults = {};

inline bool AddSystemAbilityListenerMock(int32_t systemAbilityId)
{
    bool result = g_mockAddSystemAbilityListenerResult;
    if (g_mockAddSystemAbilityListenerResults.find(systemAbilityId) != g_mockAddSystemAbilityListenerResults.end()) {
        result = g_mockAddSystemAbilityListenerResults[systemAbilityId];
    }
    MDC_LOGI("AddSystemAbilityListenerMock called for saId: %{public}d, returning: %{public}s",
        systemAbilityId, result ? "true" : "false");
    return result;
}

inline bool g_useMockSystemAbilityManager = false;
inline bool g_mockUnloadSystemAbilityResult = true;
inline bool g_mockUseMockSystemAbilityManagerClient = false;
inline bool g_mockSystemAbilityManagerClientReturnsNull = false;
inline bool g_mockSystemAbilityGetSystemAbilityReturnsNull = false;
inline bool g_mockIsSystemApp = true;
inline std::string g_mockInstallSource = "mock_source";

sptr<OHOS::AppExecFwk::IBundleMgr> GetMockBundleManager();

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK

inline CompConfigServiceStatus g_mockConfigProcessorProcessConfigResult = CompConfigServiceStatus::OK;
inline std::vector<ConfigMeta> g_mockConfigProcessorConfigMetas = {};
inline std::vector<std::string> g_mockConfigProcessorConfigSourceFiles = {};
inline std::string g_mockConfigProcessorFoldStatus = "NO_FOLD";
inline CompConfigServiceStatus g_mockBundleConfigProcessorProcessBundlesResult = CompConfigServiceStatus::OK;
inline CompConfigServiceStatus g_mockMergeConfigProcessorProcessMergeConfigsResult = CompConfigServiceStatus::OK;
inline CompConfigServiceStatus g_mockParseBundleInfoResult = CompConfigServiceStatus::OK;
inline CompConfigServiceStatus g_mockBuildDeveloperConfigResult = CompConfigServiceStatus::OK;
inline CompConfigServiceStatus g_mockGenerateAndSaveAppVersionsResult = CompConfigServiceStatus::OK;
inline std::vector<OHOS::CompConfigDataStorage::AppVersionData> g_mockAppVersionList = {};
inline std::vector<std::string> g_mockUnSupportedAppBundleNames = {};

#endif

}
}

namespace OHOS {
namespace system {

inline bool g_useMockSystemParameter = true;
inline std::string g_mockGetParameterValue = "true";
inline bool g_mockSetParameterResult = true;

inline std::string GetParameter(const std::string& key, const std::string& defaultValue)
{
    (void)key;
    if (g_useMockSystemParameter) {
        return g_mockGetParameterValue;
    }
    return defaultValue;
}

inline bool SetParameter(const std::string& key, const std::string& value)
{
    (void)key;
    (void)value;
    return g_mockSetParameterResult;
}
}

}

#endif
