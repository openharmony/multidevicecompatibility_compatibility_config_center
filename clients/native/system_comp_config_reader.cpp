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

#include <mutex>
#include "system_comp_config_reader_internal.h"
#include "client_internal_common.h"
#include "service_table_info.h"
#include "comp_cfg_utils.h"

namespace OHOS {
namespace CompConfigClient {
using CompConfigCommon::VectorToString;
using CompConfigCommon::UPDATE_EVENT_PUBLISHER_UID;

CompConfigClientStatus SystemCompConfigReader::Impl::SubscribeEvent_(const std::string& eventName, EventCallback cb)
{
    EventFwk::MatchingSkills matchingSkills;
    matchingSkills.AddEvent(eventName);

    EventFwk::CommonEventSubscribeInfo subscribeInfo(matchingSkills);
    subscribeInfo.SetPublisherUid(UPDATE_EVENT_PUBLISHER_UID);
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
        return CompConfigClientStatus::OK;
    }
    std::lock_guard<std::mutex> lock(initMtx);
    if (initDone.load()) {
        return CompConfigClientStatus::OK;
    }
    if (!initBeforeServiceReady.has_value()) {
        initBeforeServiceReady = !OHOS::system::GetBoolParameter(COMP_CONFIG_SERVICE_READY, false);
        if (initBeforeServiceReady.value_or(true)) {
            MDC_LOGE("SystemCompConfigReader try to init before service data ready");
        }
    }
    if (++initRetryTimes > CLIENT_MAX_INIT_RETRY_TIMES) {
        MDC_LOGE("SystemCompConfigReader init %{public}d times, retry exceeded", initRetryTimes);
        return CompConfigClientStatus::INIT_RETRY_EXCEEDED;
    }

    return InitializeCore();
}

void SystemCompConfigReader::Impl::OnReceiveUpdate(const AAFwk::Want& want, const std::string& eventData)
{
    ScopedCallbackGuard guard(*this);
    if (guard.IsIntercepted()) return;
    
    std::string action = want.GetAction();
    std::string bundleName = want.GetElement().GetBundleName();
    std::string targetBundleName;
    std::optional<bool> hasChange;

    AAFwk::WantParams wantParams = want.GetParams();

    PropertyValueMap newData = PropertyValueMap{};
    for (auto it : wantParams.GetParams()) {
        if (it.first == EVT_UPDATE_ERROR_KEY) {
            continue;
        }

        int32_t typeId = AAFwk::WantParams::GetDataType(it.second);
        const std::string valStr = wantParams.GetStringByType(it.second, typeId);
        
        if (it.first == EVT_UPDATE_TARGET_KEY) {
            targetBundleName = valStr;
            continue;
        }

        if (it.first == EVT_UPDATE_CHANGE_KEY) {
            hasChange = valStr == "true" ? true : false;
            continue;
        }

        bool exists = std::any_of(keys_.begin(), keys_.end(), [&](const std::string& v) { return v == it.first; });
        if (!exists) {
            continue;
        }
        newData[it.first] = valStr;
    }

    MDC_LOGD("Received event: %{private}s, eventData: %{private}s, param: %{private}s, bundleName: %{private}s",
        action.c_str(), eventData.c_str(), UnorderedMapToString(newData).c_str(), bundleName.c_str());
    
    if (!hasChange.value_or(false) || targetBundleName == "") {
        MDC_LOGE("Skip updating caches, hasChange: %{public}s, targetBundleName: %{public}s",
            CompConfigCommon::BoolToString(hasChange.value_or(false)), targetBundleName.c_str());
        return;
    }

    MDC_LOGI("SysData cache updated, targetBundleName: %{public}s", targetBundleName.c_str());
    
    {
        std::lock_guard<std::mutex> lock(initMtx);
        AppPropertyValueMap newAppValue = data ? *data : AppPropertyValueMap{};
        newAppValue[targetBundleName] = newData;
        data = std::make_shared<AppPropertyValueMap>(std::move(newAppValue));
    }
}

SystemCompConfigReader::SystemCompConfigReader() :pImpl(std::make_unique<Impl>()){};
SystemCompConfigReader::~SystemCompConfigReader()
{
    MDC_LOGD("Drain begin");
    {
        std::unique_lock<std::mutex> lock(pImpl->drain_mutex_);
        pImpl->drain_is_requested_ = true;
        pImpl->drain_cv_.wait(lock, [this]() {
            return pImpl->drain_active_count_ == 0;
        });
    }
    MDC_LOGI("Drain finish");
}

int32_t SystemCompConfigReader::Init(const std::vector<std::string>& keys)
{
    return static_cast<int32_t>(pImpl->Init(keys));
}

CompConfigClientStatus SystemCompConfigReader::Impl::Init(const std::vector<std::string>& keys)
{
    if (!DeviceHelper::ShouldEnableFeature()) {
        return CompConfigClientStatus::OK;
    }

    MDC_LOGD("SystemCompConfigReader init called, keys: %{public}s", VectorToString(keys).c_str());

    if (keys.empty()) {
        MDC_LOGE("System init failed: keys is empty");
        return CompConfigClientStatus::ERR_EMPTY_KEY_NAME;
    }

    if (std::any_of(keys.begin(), keys.end(), [](const std::string& key) { return key.empty(); })) {
        MDC_LOGE("System init failed: keys contain empty string");
        return CompConfigClientStatus::ERR_EMPTY_KEY_NAME;
    }

    // Protects keys_ from concurrent modification to prevent iterator invalidation in OnReceiveUpdate
    std::call_once(keys_init_flag_, [this, &keys]() {
        keys_ = keys;
        beginInit.store(true);
    });
    return EnsureInitialized();
}

int32_t SystemCompConfigReader::Impl::Unsubscribe()
{
    if (!cacheUpdateEventHandler) {
        return 0;
    }
    // Synchronous unsubscribe also drains in-flight callbacks before returning.
    int32_t ret = EventFwk::CommonEventManager::NewUnSubscribeCommonEventSync(cacheUpdateEventHandler);
    if (ret != 0) {
        MDC_LOGE("Unsubscribe system update event failed, ret: %{public}d", ret);
        return ret;
    }
    cacheUpdateEventHandler.reset();
    return 0;
}

std::pair<int32_t, PropertyValueMap> SystemCompConfigReader::GetConfig(
    const std::string& bundleName, const std::vector<std::string>& keys)
{
    auto [ret, val] = pImpl->GetConfig(bundleName, keys);
    return {static_cast<int32_t>(ret), val};
}

std::pair<bool, CompConfigClientStatus> SystemCompConfigReader::Impl::PreCheckForGetConfig(
    const std::string& bundleName, const std::vector<std::string>& keys)
{
    if (!DeviceHelper::ShouldEnableFeature()) {
        return {true, CompConfigClientStatus::OK};
    }

    if (initBeforeServiceReady.value_or(true)) {
        MDC_LOGE("SystemCompConfigReader initialized before service data ready");
    }

    const CompConfigClientStatus initStatus = EnsureInitialized();
    if (initStatus != CompConfigClientStatus::OK) {
        MDC_LOGE("SystemCompConfigReader failed to get config, reason: not initialized, %{public}d", initStatus);
        return {true, initStatus};
    }

    if (bundleName.empty()) {
        MDC_LOGE("SystemCompConfigReader failed to get config, reason: bundle name is empty");
        return {true, CompConfigClientStatus::ERR_EMPTY_APP_NAME};
    }

    if (!keys.empty() && std::any_of(keys.begin(), keys.end(), [](const std::string& key) { return key.empty(); })) {
        MDC_LOGE("SystemCompConfigReader failed to get config, reason: keys contain empty string");
        return {true, CompConfigClientStatus::ERR_EMPTY_KEY_NAME};
    }

    return {false, CompConfigClientStatus::OK};
}

std::pair<CompConfigClientStatus, PropertyValueMap> SystemCompConfigReader::Impl::GetConfig(
    const std::string& bundleName, const std::vector<std::string>& keys)
{
    MDC_LOGD("SystemCompConfigReader fetches data from cache, app: %{public}s", bundleName.c_str());
    auto [directReturn, status] = PreCheckForGetConfig(bundleName, keys);
    if (directReturn) {
        return {status, {}};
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
            MDC_LOGD("SystemCompConfigReader didn't find key %{public}s of bundle %{public}s",
                key.c_str(), bundleName.c_str());
            continue;
        }
        res.insert_or_assign(key, pIt->second);
    }
    MDC_LOGD("SystemCompConfigReader fetches data from cache, app: %{public}s data: %{public}s",
        bundleName.c_str(), UnorderedMapToString(res).c_str());
    
    return {CompConfigClientStatus::OK, res};
}

}  // namespace CompConfigClient
}  // namespace OHOS

using OHOS::CompConfigClient::SystemCompConfigReader;
using CompConfigReadUtilImpl = OHOS::CompConfigClient::CompConfigReadUtil_::Impl;

struct SystemCompConfigReaderHandle {
    SystemCompConfigReader instance;

    int32_t Unsubscribe()
    {
        return instance.pImpl->Unsubscribe();
    }
};

SystemCompConfigReaderHandle* SystemCompConfigReader_Create(void)
{
    return new SystemCompConfigReaderHandle();
}

void SystemCompConfigReader_Destroy(SystemCompConfigReaderHandle* reader)
{
    if (reader == nullptr) {
        return;
    }
    if (reader->Unsubscribe() != 0) {
        // CES still holds the handler whose callback points to this reader's Impl.
        // Keep the reader alive (intentional leak) instead of freeing it, to avoid UAF.
        return;
    }
    delete reader;
}

int32_t SystemCompConfigReader_Init(SystemCompConfigReaderHandle* reader, const char** keys, int32_t keyCount)
{
    if (reader == nullptr) {
        return -1;
    }
    std::vector<std::string> keyVec;
    if (keys != nullptr && keyCount > 0) {
        for (int32_t i = 0; i < keyCount; ++i) {
            keyVec.emplace_back(keys[i]);
        }
    }
    return reader->instance.Init(keyVec);
}

CompConfigPropertyValueMapResult SystemCompConfigReader_GetConfig(
    SystemCompConfigReaderHandle* reader, const char* bundleName, const char** keys, int32_t keyCount)
{
    if (reader == nullptr) {
        return {0, nullptr, 0};
    }
    std::vector<std::string> keyVec;
    if (keys != nullptr && keyCount > 0) {
        for (int32_t i = 0; i < keyCount; ++i) {
            keyVec.emplace_back(keys[i]);
        }
    }
    auto [ret, val] = reader->instance.GetConfig(std::string(bundleName), keyVec);
    CompConfigPropertyValueMapResult result;
    result.ret = ret;
    result.entries = CompConfigReadUtilImpl::ConvertPropertyValueMap(val, result.entryCount);
    return result;
}