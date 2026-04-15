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

#include <unordered_set>
#include <mutex>
#include "system_comp_config_reader_internal.h"
#include "client_internal_common.h"
#include "service_table_info.h"
#include "client_internal_common.h"
#include "comp_cfg_utils.h"

namespace OHOS {
namespace CompConfigClient {
using CompConfigCommon::VectorToString;

CompConfigClientStatus SystemCompConfigReader::Impl::SubscribeEvent_(const std::string& eventName, EventCallback cb)
{
    EventFwk::MatchingSkills matchingSkills;
    matchingSkills.AddEvent(eventName);

    EventFwk::CommonEventSubscribeInfo subscribeInfo(matchingSkills);
    if (!cacheUpdateEventHandler) {
        cacheUpdateEventHandler = std::make_shared<CacheUpdateEventHandler>(subscribeInfo);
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

CompConfigClientStatus SystemCompConfigReader::Impl::InitializeCore_()
{
    auto retCodeSub = SubscribeEvent(SYSDATA_UPDATE_EVENT_NAME,
        [this](const AAFwk::Want& want, const std::string& data) {
            this->OnReceiveUpdate(want, data);
    });
    if (retCodeSub != CompConfigClientStatus::OK) {
        MDC_LOGE("SystemCompConfigReader init failed at [subscribe event], err: %{public}d", retCodeSub);
        return CompConfigClientStatus::SUBSCRIBE_FAILED;
    }

    auto [retCodeDataShare, dataShareRes] = GetConfigByKeys(keys_);
    if (retCodeDataShare != static_cast<int32_t>(CompConfigClientStatus::OK)) {
        MDC_LOGE("SystemCompConfigReader init failed at [datashare fetch], err: %{public}d", retCodeDataShare);
        return CompConfigClientStatus::DATASHARE_FAILED;
    }
    data = std::make_shared<AppPropertyValueMap>(std::move(dataShareRes));
    initDone.store(true);
    return CompConfigClientStatus::OK;
}

CompConfigClientStatus SystemCompConfigReader::Impl::EnsureInitialized()
{
    if (!beginInit.load()) {
        MDC_LOGE("SystemCompConfigReader needs init firstly");
        return CompConfigClientStatus::NO_INIT_CALLED_BEFORE;
    }
    if (initDone.load()) {
        MDC_LOGD("SystemCompConfigReader repeat init");
        return CompConfigClientStatus::OK;
    }
    std::lock_guard<std::mutex> lock(initMtx);
    if (initDone.load()) {
        MDC_LOGD("SystemCompConfigReader repeat init");
        return CompConfigClientStatus::OK;
    }
    if (++initRetryTimes > CLIENT_MAX_INIT_RETRY_TIMES) {
        MDC_LOGE("SystemCompConfigReader init %{public}d times, retry exceeded", initRetryTimes);
        return CompConfigClientStatus::INIT_RETRY_EXCEEDED;
    }

    return InitializeCore();
}

void SystemCompConfigReader::Impl::OnReceiveUpdate(const AAFwk::Want& want, const std::string& eventData)
{
    std::string action = want.GetAction();
    std::string bundleName = want.GetElement().GetBundleName();
    std::string targetBundleName;
    AAFwk::WantParams wantParams = want.GetParams();

    PropertyValueMap newData = PropertyValueMap{};
    for (auto it : wantParams.GetParams()) {
        int32_t typeId = AAFwk::WantParams::GetDataType(it.second);
        const std::string valStr = wantParams.GetStringByType(it.second, typeId);
        
        if (it.first == EVT_UPDATE_TARGET_KEY) {
            targetBundleName = valStr;
            continue;
        }
        bool exists = std::any_of(keys_.begin(), keys_.end(), [&](std::string v) { return v == it.first; });
        if (!exists) {
            continue;
        }
        newData[it.first] = valStr;
    }

    if (HiLogIsLoggable(CLABEL.domain, CLABEL.tag, LOG_DEBUG)) {
        MDC_LOGD("Received event: %{private}s, eventData: %{private}s, param: %{private}s, bundleName: %{private}s",
            action.c_str(), eventData.c_str(), UnorderedMapToString(newData).c_str(), bundleName.c_str());
    }

    if (targetBundleName == "") {
        MDC_LOGE("No bundle target found during unpacking incoming msg");
        return;
    }

    MDC_LOGI("SysData cache updated, targetBundleName: %{public}s",
        targetBundleName.c_str());
    
    {
        std::lock_guard<std::mutex> lock(initMtx);
        AppPropertyValueMap newAppValue = data ? *data : AppPropertyValueMap{};
        newAppValue[targetBundleName] = newData;
        data = std::make_shared<AppPropertyValueMap>(std::move(newAppValue));
    }
}

SystemCompConfigReader::SystemCompConfigReader() :pImpl(std::make_unique<Impl>()){};
SystemCompConfigReader::~SystemCompConfigReader() = default;

int32_t SystemCompConfigReader::Init(const std::vector<std::string>& keys)
{
    return static_cast<int32_t>(pImpl->Init(keys));
}

CompConfigClientStatus SystemCompConfigReader::Impl::Init(const std::vector<std::string>& keys)
{
    if (!DeviceHelper::ShouldEnableFeature()) {
        return CompConfigClientStatus::OK;
    }

    if (HiLogIsLoggable(CLABEL.domain, CLABEL.tag, LOG_DEBUG)) {
        MDC_LOGD("SystemCompConfigReader init called, keys: %{public}s", VectorToString(keys).c_str());
    }
    keys_ = keys;
    beginInit.store(true);
    return EnsureInitialized();
}

std::pair<int32_t, PropertyValueMap> SystemCompConfigReader::GetConfig(
    const std::string& bundleName, const std::vector<std::string>& keys)
{
    auto [ret, val] = pImpl->GetConfig(bundleName, keys);
    return {static_cast<int32_t>(ret), val};
}

std::pair<CompConfigClientStatus, PropertyValueMap> SystemCompConfigReader::Impl::GetConfig(
    const std::string& bundleName, const std::vector<std::string>& keys)
{
    if (!DeviceHelper::ShouldEnableFeature()) {
        return {CompConfigClientStatus::OK, {}};
    }

    const CompConfigClientStatus initStatus = EnsureInitialized();
    if (initStatus != CompConfigClientStatus::OK) {
        MDC_LOGE("SystemCompConfigReader failed to get config, reason: not initialized, %{public}d", initStatus);
        return {initStatus, {}};
    }

    // Fast copy optimization for retrieving all k-v data associated with a bundleName
    if (keys.empty()) {
        auto appSnapshot = data;
        auto it = appSnapshot->find(bundleName);
        if (it != appSnapshot->end()) {
            return {CompConfigClientStatus::OK, it->second};
        }
        return {CompConfigClientStatus::OK, {}};
    }

    // Normal traversal to return k-v subset by bundleName.
    auto appSnapshot = data;
    auto appIt = appSnapshot->find(bundleName);
    if (appIt == appSnapshot->end()) {
        MDC_LOGD("SystemCompConfigReader didn't find app to get config, reason: invalid target app");
        return {CompConfigClientStatus::OK, {}};
    }

    const PropertyValueMap& pSnapshot = appIt->second;
    PropertyValueMap res;
    res.reserve(GET_CONFIG_MAP_RESERVE_LIMIT);
    for (const auto& key: keys) {
        auto pIt = pSnapshot.find(key);
        if (pIt == pSnapshot.end()) {
            MDC_LOGD("SystemCompConfigReader didn't find key %{public}s of bundleName %{public}s",
                key.c_str(), bundleName.c_str());
            continue;
        }
        res.insert_or_assign(key, pIt->second);
    }
    if (HiLogIsLoggable(CLABEL.domain, CLABEL.tag, LOG_DEBUG)) {
        MDC_LOGD("SystemCompConfigReader fetches data from cache, app: %{public}s data: %{public}s",
            bundleName.c_str(), UnorderedMapToString(res).c_str());
    }
    return {CompConfigClientStatus::OK, res};
}

}  // namespace CompConfigClient
}  // namespace OHOS