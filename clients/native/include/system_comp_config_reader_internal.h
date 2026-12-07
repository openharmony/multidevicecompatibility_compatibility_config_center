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

#ifndef COMPCONFIG_SYSTEM_COMP_CONFIG_READER_INTERNAL_H
#define COMPCONFIG_SYSTEM_COMP_CONFIG_READER_INTERNAL_H

#include <unordered_map>
#include <string>
#include <memory>
#include <mutex>
#include "datashare_helper.h"
#include "common_event_manager.h"
#include "cache_update_event_handler.h"
#include "service_table_info.h"
#include "system_comp_config_reader.h"
#include "client_internal_common.h"
#include "ut_proxy_build_helper.h"
#include "comp_config_read_util_internal.h"

namespace OHOS {
namespace CompConfigClient {
using CompConfigCommon::ToFunction;
using CompConfigCommon::SYSDATA_UPDATE_EVENT_NAME;
using CompConfigCommon::EVT_UPDATE_TARGET_KEY;
using CompConfigCommon::EVT_UPDATE_CHANGE_KEY;
using CompConfigCommon::EVT_UPDATE_ERROR_KEY;
using EventCallback = CacheUpdateEventHandler::EventCallback;

class SystemCompConfigReader::Impl {
friend class SystemCompConfigReaderTest;
private:
    std::shared_ptr<CacheUpdateEventHandler> cacheUpdateEventHandler;
    // EventFwk::CommonEventManager::SubscribeCommonEvent requires a shared_ptr parameter;
    // std::optional cannot be used
    int32_t initRetryTimes = 0;
    const int32_t GET_CONFIG_MAP_RESERVE_LIMIT = 50;
    std::atomic<bool> beginInit{false};
    std::atomic<bool> initDone{false};
    std::mutex initMtx;
    std::shared_ptr<AppPropertyValueMap> data;
    std::optional<bool> initBeforeServiceReady;
    std::once_flag keys_init_flag_;

    [[nodiscard]] std::pair<bool, CompConfigClientStatus> PreCheckForGetConfig(
        const std::string& bundleName, const std::vector<std::string>& keys = {});

    class [[nodiscard]] ScopedCallbackGuard {
    public:
        ScopedCallbackGuard(SystemCompConfigReader::Impl& host): host_(host)
        {
            std::unique_lock<std::mutex> lock(host_.drain_mutex_);
            if (host_.drain_is_requested_) {
                is_intercepted_ = true;
                return;
            }
            host_.drain_active_count_++;
            is_intercepted_ = false;
        }

        ~ScopedCallbackGuard()
        {
            if (is_intercepted_) return;
            std::unique_lock<std::mutex> lock(host_.drain_mutex_);
            host_.drain_active_count_--;
            if (host_.drain_active_count_ == 0 && host_.drain_is_requested_) {
                host_.drain_cv_.notify_all();
            }
        }

        bool IsIntercepted() const { return is_intercepted_; }

    private:
        SystemCompConfigReader::Impl& host_;
        bool is_intercepted_{false};
    };

public:
    // These four synchronization variables form a set for callback lifecycle management,
    // allowing the enclosing class to safely drain active tasks during destruction.
    std::mutex drain_mutex_;
    std::condition_variable drain_cv_;
    bool drain_is_requested_{false};
    int drain_active_count_{0};

    bool isFeatureDisabled = false;
    std::vector<std::string> keys_;
    CompConfigClientStatus Init(const std::vector<std::string>& keys);
    // Synchronously unsubscribes from CES. Returns 0 on success (also when not subscribed).
    int32_t Unsubscribe();
    std::pair<CompConfigClientStatus, PropertyValueMap> GetConfig(
        const std::string& bundleName, const std::vector<std::string>& keys = {});
    CompConfigClientStatus EnsureInitialized();
    CompConfigClientStatus InitializeCore_();
    CompConfigClientStatus SubscribeEvent_(const std::string& EventName, EventCallback cb);
    void OnReceiveUpdate(const AAFwk::Want& want, const std::string& eventData);
    
    inline static std::function<decltype(EventFwk::CommonEventManager::SubscribeCommonEvent)> SubscribeCommonEvent =
        &EventFwk::CommonEventManager::SubscribeCommonEvent;
    inline static std::function<decltype(CompConfigReadUtil::GetConfigByKeys)> GetConfigByKeys =
        &CompConfigReadUtil::GetConfigByKeys;
    
    typename ToFunction<decltype(&Impl::InitializeCore_)>::type InitializeCore =
        [this](auto &&... args) {
            return InitializeCore_(std::forward<decltype(args)>(args)...);
        };
    typename ToFunction<decltype(&Impl::SubscribeEvent_)>::type SubscribeEvent =
        [this](auto &&... args) {
            return SubscribeEvent_(std::forward<decltype(args)>(args)...);
        };
};

}
}

#endif