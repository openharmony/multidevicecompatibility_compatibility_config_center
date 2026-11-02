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

#ifndef COMP_CONFIG_SERVICE_H
#define COMP_CONFIG_SERVICE_H

#include <string>
#include <atomic>
#include <chrono>
#include <memory>
#include <optional>
#include <charconv>

#include "zidl/comp_config_service_stub.h"
#include "system_ability.h"

#include "event_handler.h"
#include "event_runner.h"
#include "inner_event.h"

#include "common_event_subscriber.h"
#include "common_event_subscribe_info.h"
#include "common_event_data.h"

#include "comp_config_storage.h"

#include "common_event_manager.h"
#include "common_event_support.h"
#include "iservice_registry.h"
#include "bundle_mgr_interface.h"
#include "bundle_mgr_proxy.h"
#include "cJSON.h"
#include "compconfigstorage.h"
#include "config_processor.h"
#include "bundle_config_processor.h"
#include "bundle_correction_processor.h"

#include "merge_config_processor.h"
#include "parameters.h"
#include "version_utils.h"

#include "comp_config_storage.h"
#include "single_bundle_update.h"

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#include "want.h"
#include "mock_timer.h"
#endif

#include "timer.h"

namespace OHOS {
namespace CompConfigService {

class CompConfigService : public SystemAbility, public CompConfigServiceStub {
    DECLARE_SYSTEM_ABILITY(CompConfigService);

public:
    CompConfigService(int32_t systemAbilityId, bool runOnCreate);
    ~CompConfigService() override = default;

protected:
    void OnStart(const SystemAbilityOnDemandReason& startReason) override;
    int32_t OnIdle(const SystemAbilityOnDemandReason& idleReason) override;
    void OnActive(const SystemAbilityOnDemandReason& activeReason) override;
    void OnStop(const SystemAbilityOnDemandReason& stopReason) override;
    void OnAddSystemAbility(int32_t systemAbilityId, const std::string& deviceId) override;

private:
    friend class CompConfigServiceTest;
    class PackageInstallationSubscriber : public EventFwk::CommonEventSubscriber {
    public:
        explicit PackageInstallationSubscriber(
            const EventFwk::CommonEventSubscribeInfo& subscribeInfo,
            const std::function<void(const EventFwk::CommonEventData&)>& callback
        ) : EventFwk::CommonEventSubscriber{subscribeInfo}, callback_{callback}
        {
#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
            MDC_LOGI("PackageInstallationSubscriber callback executing synchronously");
            OHOS::AAFwk::Want want;
            want.SetBundle(bundleNameMock);
            want.SetParam("type", 0);
            EventFwk::CommonEventData testData = EventFwk::CommonEventData(want);
            callback_(testData);
#endif
        }

        void OnReceiveEvent(const EventFwk::CommonEventData& data) override
        {
            callback_(data);
        }

    private:
        std::function<void(const EventFwk::CommonEventData&)> callback_;
#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
        static inline std::string bundleNameMock = "test";
#endif
    };

    void InitCompConfigStorageAsync();
    void InitConfigMetaHelperAsync();
    static bool IsBootCompleted();
    void RefreshDatabase();
    void HandleBundleCorrection(std::shared_ptr<sqlite3> db);
    void HandleSystemConfigUpdate(FullUpdateType updateType, const std::string &jsonPath,
        std::shared_ptr<sqlite3> &db);
    void UpdateSingleBundleAsync(const std::string &bundleName, const std::string &eventName);
    void UnloadSelf() const;
    void RegisterUnloadTimer();
    void RefreshUnloadTimerAsync();

    bool IsInstallationComplete(const std::string& commonEvent) const
    {
        const bool found{
            std::find(INSTALLATION_COMPLETION_EVENTS.cbegin(), INSTALLATION_COMPLETION_EVENTS.cend(), commonEvent)
            != INSTALLATION_COMPLETION_EVENTS.cend()};
        if (found) {
            MDC_LOGI("%{public}s was an installation-complete event", commonEvent.c_str());
        } else {
            MDC_LOGI("%{public}s was not an installation-complete event", commonEvent.c_str());
        }
        return found;
    }

    // AppExecFwk::NotifyType::UNINSTALL_STATE is not publicly exposed, so a hardcoded constant is used here.
    // The same applies to BMS_TYPE_KEY_STR.
    constexpr static int32_t BMS_UNINSTALL_STATE = 15;
    inline static const std::string BMS_TYPE_KEY_STR = "type";

    constexpr static int32_t DEFAULT_USER_ID = 100;
    inline static const char* COMP_CONFIG_SERVICE_READY_EVENT_NAME = "custom.event.CompConfigServiceReady";
    constexpr static int64_t FISRT_STARTUP_GAP = 30;
    inline static const std::string COMP_CONFIG_SERVICE_READY = "compConfigService.isServiceReady";
    inline static const char* EVT_RESULT_CODE_KEY = "__result_code";
    inline static const char* EVT_SERVICE_READY_CODE = "0";
    inline static const char* EVT_SERVICE_INIT_TIMEOUT_CODE = "1";

    std::pair<int32_t, bool> CheckUninstallStateChange(const EventFwk::CommonEventData &data) const
    {
        const int32_t bmsTypeFlag = data.GetWant().GetParams().GetIntParam(BMS_TYPE_KEY_STR, -1);
        return {bmsTypeFlag, bmsTypeFlag == BMS_UNINSTALL_STATE};
    }

    std::pair<int32_t, bool> CheckUninstallStateChange(const std::map<std::string, std::string> &wantMap) const
    {
        auto iterator{wantMap.find(BMS_TYPE_KEY_STR)};
        if (iterator == wantMap.cend()) {
            return {-1, false};
        }

        const std::string bmsTypeStr = iterator->second;
        int32_t bmsTypeFlag = -1;
        auto result = std::from_chars(bmsTypeStr.data(), bmsTypeStr.data() + bmsTypeStr.size(), bmsTypeFlag);
        if (result.ec != std::errc()) {
            MDC_LOGW("bmsTypeFlag convert failed, src: %{public}s", bmsTypeStr.c_str());
            return {-1, false};
        }
        return {bmsTypeFlag, bmsTypeFlag == BMS_UNINSTALL_STATE};
    }

    bool InitEventHandler();
    void SubscribeCommonEventService();
    void SubScribeInstallationCompletionEvents();
    void SubScribeBundleScanFinishCompletionEvents();
    void SubScribeDatashareReadyEvents();
    void SubScribeBootCompletedEvents();
    void PublishCompConfigServiceReadyEventsIfShould(bool timeout = false);
    void ProcessSpwanedPreBootIfNeed();

    bool InitializeBundleNameIfQualified(
        const SystemAbilityOnDemandReason &startReason, std::string &bundleName) const;

    std::shared_ptr<AppExecFwk::EventRunner> eventRunner_;
    std::shared_ptr<AppExecFwk::EventHandler> eventHandler_;
    std::shared_ptr<EventFwk::CommonEventSubscriber> packageInstallationSubscriber_;
    std::shared_ptr<EventFwk::CommonEventSubscriber> bundleScanFinishSubscriber_;
    std::shared_ptr<EventFwk::CommonEventSubscriber> datashareReadySubscriber_;
    std::shared_ptr<EventFwk::CommonEventSubscriber> bootCompletedSubscriber_;
    static constexpr int TIMER_WAKE_INTERVAL{30'000};  // milliseconds
    Utils::Timer unloadTimer_{"unloadTimer", TIMER_WAKE_INTERVAL};
    std::optional<uint32_t> unloadEventId_;
    std::shared_ptr<CompConfigStorage> compConfigStorage_{nullptr};
    static const std::array<std::string, 2> INSTALLATION_COMPLETION_EVENTS;
    static const std::array<std::string, 1> BUNDLE_SCAN_FINISH_EVENTS;
    bool mainProcedureAlreadyExecuted_{false};
    bool bundleMgrReady_{false};
    bool eventServiceReady_{false};
    std::shared_ptr<CompConfigCommon::DiagBaseInfo> diagInfoPtrFromOnStart_{nullptr};
    SystemAbilityOnDemandReason startReason_;
    bool dbCorrupted_ = false;
    bool spawnedPreBoot = false;
    bool bundleScanFinishProcessed_ = false;
    std::atomic<bool> datashareReady_ = false;
    std::atomic<bool> databaseReady_ = false;
    std::atomic<bool> serviceReady_ = false;
};

} // CompConfigService
} // OHOS

#endif // COMP_CONFIG_SERVICE_H