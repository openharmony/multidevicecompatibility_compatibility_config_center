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

#ifndef COMPATIBILITY_CONFIG_CENTER_SINGLE_BUNDLE_UPDATE_H
#define COMPATIBILITY_CONFIG_CENTER_SINGLE_BUNDLE_UPDATE_H

#include <string>
#include <string_view>
#include <unordered_set>
#include <future>
#include <chrono>

#include "event_handler.h"
#include "bundle_mgr_interface.h"
#include "comp_config_storage.h"
#include "config_merger.h"
#include "merge_config_common.h"
#include "storage_constants.h"

namespace OHOS {
namespace CompConfigService {

class SingleBundleUpdate {
public:
    struct CustomEventParams {
        std::string bundleName;
        int32_t resultCode;
        std::unique_ptr<const std::vector<ProcessedConfigData>> processedConfigs;
    };

    struct DataFromBundleMgr {
        bool isSupportedApp;
        int64_t newVersionCode;
        bool newHasProfileOverride;
        std::string easyGoJson;
    };

    static CustomEventParams UpdateSingleBundle(const std::string& bundleName,
        std::shared_ptr<CompConfigStorage> compConfigStorage, std::shared_ptr<AppExecFwk::EventHandler> eventHandler,
        const std::optional<std::pair<bool, DataFromBundleMgr>>& bundleMgrResult = std::nullopt);

    static void PublishCustomEvents(const CustomEventParams& params);
    
private:
    struct DataFromDB {
        int64_t oldVersionCode;
        bool oldHasProfileOverride;
        std::string systemConfig;
    };

    struct ConfigChangeInfo {
        bool configHasChanged;
        int32_t customEventResultCode;
        DataFromBundleMgr dataFromBundleMgr;
        DataFromDB dataFromDB;
    };

    struct BundleManagerState {
        std::atomic<bool> timeoutFlag{false};
    };

    struct BundleMgrContext {
        std::shared_ptr<BundleManagerState> bundleManagerState;
        std::shared_ptr<CompConfigStorage> compConfigStorage;
    };

    static std::pair<bool, ConfigChangeInfo> CheckConfigChange(const std::string& bundleName,
        const std::shared_ptr<CompConfigStorage> compConfigStorage,
        const std::shared_ptr<AppExecFwk::EventHandler> eventHandler,
        const std::optional<std::pair<bool, DataFromBundleMgr>>& bundleMgrResult = std::nullopt);

    static std::pair<bool, ConfigChangeInfo> ProcessBundleMgrTimeout(
        const std::string &bundleName, const std::shared_ptr<BundleManagerState> bundleManagerState);

    static bool InitConfigHasChanged(bool isFirstInstallation, const DataFromBundleMgr& dataFromBundleMgr,
                                             const DataFromDB& dataFromDb);

    friend class SingleBundleUpdateTest;

    static std::future<std::pair<bool, DataFromBundleMgr>> GetDataFromBundleMgr(const std::string& bundleName,
        const std::chrono::steady_clock::time_point& startTime,
        const std::shared_ptr<BundleManagerState> bundleManagerState,
        const std::shared_ptr<CompConfigStorage> compConfigStorage,
        const std::shared_ptr<AppExecFwk::EventHandler> eventHandler);
    
    static std::pair<bool, DataFromBundleMgr> GetDataFromBundleMgrAsync(const std::string& bundleName,
        CompConfigCommon::DiagBaseInfo&& diagInfoMoved, const std::chrono::steady_clock::time_point& startTime,
        const BundleMgrContext& context, const std::shared_ptr<AppExecFwk::EventHandler> eventHandler);

    static std::pair<bool, DataFromBundleMgr> QueryBundleMgrData(const std::string& bundleName,
        const std::chrono::steady_clock::time_point& startTime);

    // Reports a HiSysEvent when the total BMS query duration (from CheckConfigChange
    // entry to QueryBundleMgrData completion) exceeds ASYNC_WAIT_TIMEOUT.
    static void ReportBmsQueryDuration(const std::string& bundleName,
        const std::chrono::steady_clock::time_point& startTime);

    static std::optional<AppExecFwk::ApplicationInfo> GetApplicationInfo(const std::string& bundleName);
    static std::optional<std::string> GetEasyGoProfile(const std::string& bundleName);

    static std::pair<bool, DataFromDB> LoadDataFromDB(const std::string& bundleName,
        const std::shared_ptr<CompConfigStorage> compConfigStorage);

    static void DebugLogProcessedConfigs(const std::vector<ProcessedConfigData>* const processedConfigs);

    static bool UpdateDatabase(const std::string& bundleName,
        const std::shared_ptr<CompConfigStorage> compConfigStorage, const AppVersionData& appVersion,
        const std::vector<ProcessedConfigData>* const processedConfigs);

    // duration will report if exceed the max time, though the duration time is not that accurate
    static constexpr std::chrono::milliseconds ASYNC_WAIT_TIMEOUT{350};

    // Below are custom event result codes.
    static constexpr int SUCCESS_RESULT_CODE{0};
    static constexpr int BUNDLE_MANAGER_ERROR_CODE{1};
    static constexpr int UNSUPPORTED_APP_ERROR_CODE{2};
    static constexpr int INTERNAL_ERROR_CODE{3};
};

} // CompConfigService
} // OHOS

#endif // COMPATIBILITY_CONFIG_CENTER_SINGLE_BUNDLE_UPDATE_H
