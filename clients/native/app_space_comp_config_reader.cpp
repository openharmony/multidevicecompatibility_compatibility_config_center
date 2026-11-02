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

#include "app_space_comp_config_reader_internal.h"
#include "client_internal_common.h"
#include "service_table_info.h"
#include "comp_cfg_utils.h"

namespace OHOS {
namespace CompConfigClient {
using CompConfigCommon::APPDATA_UPDATE_EVENT_NAME;
using EventCallback = CacheUpdateEventHandler::EventCallback;

CompConfigClientStatus AppSpaceCompConfigReader_::Impl::SubscribeEvent_(
    const std::string& eventName, EventCallback cb)
{
    EventFwk::MatchingSkills matchingSkills;
    matchingSkills.AddEvent(eventName);

    EventFwk::CommonEventSubscribeInfo subscribeInfo(matchingSkills);
    if (!cacheUpdateEventHandler) {
        cacheUpdateEventHandler =
            std::make_shared<CacheUpdateEventHandler>(subscribeInfo);
        
        cacheUpdateEventHandler->RegisterCallback(cb);
        bool subscribeResult = SubscribeCommonEvent(cacheUpdateEventHandler);
        MDC_LOGI("SubscriberEvent, ret: %{public}d", subscribeResult);
        if (!subscribeResult) {
            cacheUpdateEventHandler.reset();
            return CompConfigClientStatus::SUBSCRIBE_FAILED;
        }
    }
    return CompConfigClientStatus::OK;
}

CompConfigClientStatus AppSpaceCompConfigReader_::Impl::InitializeCore_()
{
    auto retCodeSub = SubscribeEvent(APPDATA_UPDATE_EVENT_NAME,
        [](const AAFwk::Want& want, const std::string& data) {
            OnReceiveUpdate(want, data);
    });
    if (retCodeSub != CompConfigClientStatus::OK) {
        MDC_LOGE("App init failed at [subscribe event], err: %{public}d", retCodeSub);
        return CompConfigClientStatus::SUBSCRIBE_FAILED;
    }

    auto [retCodeDataShare, dataShareRes] = Impl::GetConfigByApp(bundleName);
    if (retCodeDataShare != static_cast<int32_t>(CompConfigClientStatus::OK)) {
        MDC_LOGE("App init failed at [datashare fetch], err: %{public}d", retCodeDataShare);
        return CompConfigClientStatus::DATASHARE_FAILED;
    }

    data = std::make_shared<PropertyValueMap>(std::move(dataShareRes));
    initDone.store(true);
    return CompConfigClientStatus::OK;
}

CompConfigClientStatus AppSpaceCompConfigReader_::Impl::EnsureInitialized()
{
    if (!beginInit.load()) {
        MDC_LOGE("AppSpaceCompConfigReader needs init firstly");
        return CompConfigClientStatus::NO_INIT_CALLED_BEFORE;
    }
    if (initDone.load()) {
        return CompConfigClientStatus::OK;
    }
    std::lock_guard<std::mutex> lock(initMtx);
    if (initDone.load()) {
        return CompConfigClientStatus::OK;
    }
    if (!initBeforeServiceReady.has_value()) {
        initBeforeServiceReady = !OHOS::system::GetBoolParameter(COMP_CONFIG_SERVICE_READY, false);
        if (initBeforeServiceReady.value_or(true)) {
            MDC_LOGE("AppSpaceCompConfigReader try to init before service data ready");
        }
    }
    if (++initRetryTimes > CLIENT_MAX_INIT_RETRY_TIMES) {
        MDC_LOGE("AppSpaceCompConfigReader init %{public}d times, retry exceeded", initRetryTimes);
        return CompConfigClientStatus::INIT_RETRY_EXCEEDED;
    }
    
    return InitializeCore();
}

int32_t AppSpaceCompConfigReader::Init(const std::string& bundleName)
{
    return static_cast<int32_t>(AppSpaceCompConfigReader_::Impl::Init(bundleName));
}

CompConfigClientStatus AppSpaceCompConfigReader_::Impl::Init(const std::string& bundleName)
{
    if (!DeviceHelper::ShouldEnableFeature()) {
        return CompConfigClientStatus::OK;
    }

    if (bundleName.empty()) {
        MDC_LOGE("AppSpace init failed: bundle name is empty");
        return CompConfigClientStatus::ERR_EMPTY_APP_NAME;
    }

    std::call_once(bundleName_init_flag_, [&bundleName]() {
        AppSpaceCompConfigReader_::Impl::bundleName = bundleName;
        beginInit.store(true);
    });

    return EnsureInitialized();
}

std::pair<int32_t, std::string> AppSpaceCompConfigReader::GetConfig(
    const std::string& key)
{
    auto [ret, val] = AppSpaceCompConfigReader_::Impl::GetConfig(key);
    return {static_cast<int32_t>(ret), val};
}

std::pair<CompConfigClientStatus, std::string> AppSpaceCompConfigReader_::Impl::GetConfig(
    const std::string& key)
{
    if (!DeviceHelper::ShouldEnableFeature()) {
        return {CompConfigClientStatus::OK, {}};
    }

    if (initBeforeServiceReady.value_or(true)) {
        MDC_LOGE("AppSpaceCompConfigReader initialized before service data ready");
    }

    MDC_LOGD("AppSpaceCompConfigReader fetches data from cache, key: %{public}s", key.c_str());
    const CompConfigClientStatus initStatus = EnsureInitialized();
    if (initStatus != CompConfigClientStatus::OK) {
        MDC_LOGE("AppSpaceCompConfigReader failed to get config, reason: not initialized, %{public}d", initStatus);
        return {initStatus, ""};
    }

    if (key.empty()) {
        MDC_LOGE("AppSpaceCompConfigReader failed to get config, reason: key is empty");
        return {CompConfigClientStatus::ERR_EMPTY_KEY_NAME, ""};
    }

    auto snapshot = data;
    auto it = snapshot->find(key);
    if (it != snapshot->end()) {
        MDC_LOGD("fetch data from cache, key: %{public}s, data: %{public}s",
            key.c_str(), it->second.c_str());
        return {CompConfigClientStatus::OK, it->second};
    }
    MDC_LOGD("AppSpaceCompConfigReader didn't find key: %{public}s", key.c_str());
    return {CompConfigClientStatus::INVALID_KEY, ""};
}

void AppSpaceCompConfigReader_::Impl::OnReceiveUpdate(const AAFwk::Want& want, const std::string& eventData)
{
    std::string action = want.GetAction();
    std::string bundleName = want.GetElement().GetBundleName();
    std::optional<bool> hasChange;
    AAFwk::WantParams wantParams = want.GetParams();

    PropertyValueMap newData = PropertyValueMap{};
    for (auto it : wantParams.GetParams()) {
        if (it.first == EVT_UPDATE_ERROR_KEY) {
            continue;
        }
        
        int32_t typeId = AAFwk::WantParams::GetDataType(it.second);
        const std::string valStr = wantParams.GetStringByType(it.second, typeId);

        if (it.first == EVT_UPDATE_CHANGE_KEY) {
            hasChange = valStr == "true" ? true : false;
            continue;
        }

        newData[it.first] = valStr;
    }

    MDC_LOGD("Received event: %{private}s, eventData: %{private}s, param: %{private}s, bundleName: %{private}s",
        action.c_str(), eventData.c_str(), UnorderedMapToString(newData).c_str(), bundleName.c_str());

    if (!hasChange.value_or(false)) {
        MDC_LOGI("Has_change is false or missing, skip updating caches, bundleName: %{public}s", bundleName.c_str());
        return;
    }

    {
        std::lock_guard<std::mutex> lock(initMtx);
        data = std::make_shared<PropertyValueMap>(std::move(newData));
    }

    MDC_LOGI("AppData cache updated");

    if (!initDone.load()) {
        initDone.store(true);
        MDC_LOGW("AppData init status set to done while updating cache");
    }
}

}  //  namespace CompConfigClient
}  //  namespace OHOS

using OHOS::CompConfigClient::AppSpaceCompConfigReader;
using CompConfigReadUtilImpl = OHOS::CompConfigClient::CompConfigReadUtil_::Impl;

int32_t AppSpaceCompConfigReader_Init(const char* bundleName)
{
    return AppSpaceCompConfigReader::Init(std::string(bundleName));
}

CompConfigStringResult AppSpaceCompConfigReader_GetConfig(const char* key)
{
    auto [ret, val] = AppSpaceCompConfigReader::GetConfig(std::string(key));
    CompConfigStringResult result = {ret, CompConfigReadUtilImpl::DuplicateString(val)};
    return result;
}