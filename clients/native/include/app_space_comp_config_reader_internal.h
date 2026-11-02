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

#ifndef COMPCONFIG_APP_SPACE_COMP_CONFIG_READER_INTERNAL_H
#define COMPCONFIG_APP_SPACE_COMP_CONFIG_READER_INTERNAL_H

#include <unordered_map>
#include <string>
#include <memory>
#include "datashare_helper.h"
#include "common_event_manager.h"
#include "comp_config_read_util_internal.h"
#include "cache_update_event_handler.h"
#include "app_space_comp_config_reader.h"
#include "client_internal_common.h"
#include "ut_proxy_build_helper.h"

namespace OHOS {
namespace CompConfigClient {
using CompConfigCommon::EVT_UPDATE_CHANGE_KEY;
using CompConfigCommon::EVT_UPDATE_ERROR_KEY;
using EventCallback = CacheUpdateEventHandler::EventCallback;

namespace AppSpaceCompConfigReader_ {

class Impl {
friend class AppSpaceCompConfigReaderTest;
private:
    inline static std::shared_ptr<CacheUpdateEventHandler> cacheUpdateEventHandler;
    // EventFwk::CommonEventManager::SubscribeCommonEvent requires a shared_ptr parameter;
    // std::optional cannot be used
    inline static std::mutex initMtx;
    inline static std::shared_ptr<PropertyValueMap> data;
    inline static std::optional<bool> initBeforeServiceReady;
    inline static int32_t initRetryTimes = 0;
    inline static std::atomic<bool> beginInit{false};
    inline static std::atomic<bool> initDone{false};
    inline static std::once_flag bundleName_init_flag_;
    
public:
    Impl() = delete;
    ~Impl() = delete;
    inline static bool isFeatureDisabled = false;
    inline static std::string bundleName;
    static CompConfigClientStatus Init(const std::string& bundleName);
    static std::pair<CompConfigClientStatus, std::string> GetConfig(const std::string& key);
    static CompConfigClientStatus EnsureInitialized();
    static CompConfigClientStatus InitializeCore_();
    static CompConfigClientStatus SubscribeEvent_(const std::string& EventName, EventCallback cb);
    static void OnReceiveUpdate(const AAFwk::Want &want, const std::string &eventData);

    inline static std::function<decltype(EventFwk::CommonEventManager::SubscribeCommonEvent)> SubscribeCommonEvent =
        &EventFwk::CommonEventManager::SubscribeCommonEvent;
    inline static std::function<decltype(CompConfigReadUtil::GetConfigByApp)> GetConfigByApp =
        &CompConfigReadUtil::GetConfigByApp;
    inline static std::function<decltype(InitializeCore_)> InitializeCore = InitializeCore_;
    inline static std::function<decltype(SubscribeEvent_)> SubscribeEvent = SubscribeEvent_;
};
}
}
}

#endif