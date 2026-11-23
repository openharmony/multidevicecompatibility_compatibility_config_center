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

#include "single_bundle_update.h"

#include "comp_config_service_common.h"
#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#include "mock_common_event_manager.h"
#include "comp_config_service_test_mock.h"
#endif

#include "system_ability_definition.h"
#include "if_system_ability_manager.h"
#include "iservice_registry.h"

#include "bundle_constants.h"
#include "bundle_mgr_interface.h"
#include "application_info.h"

#include <optional>
#include <future>
#include <chrono>

#include "want.h"

#include "common_event_data.h"
#include "common_event_manager.h"
#include "common_event_publish_info.h"

#include "refbase.h"


#include "service_table_info.h"

#include "merge_config_common.h"


#include "storage_constants.h"

#include "config_merger.h"

#include "comp_config_storage.h"

namespace OHOS {
namespace CompConfigService {
using CompConfigCommon::tlDiagInfo;
using CompConfigCommon::DiagBaseInfo;
using CompConfigCommon::DiagBaseInfoGuard;

SingleBundleUpdate::CustomEventParams SingleBundleUpdate::UpdateSingleBundle(const std::string& bundleName,
    std::shared_ptr<CompConfigStorage> compConfigStorage, std::shared_ptr<AppExecFwk::EventHandler> eventHandler,
    const std::optional<std::pair<bool, DataFromBundleMgr>>& bundleMgrResult)
{
    if (!compConfigStorage) {
        MDC_LOGE_REPORT("compConfigStorage=nullptr");
        return {bundleName, INTERNAL_ERROR_CODE, nullptr};
    }
    MDC_LOGI("bundleName=%{public}s, start updating this bundle in the database", bundleName.c_str());
    MDC_TRACE("UpdateSingleBundle=%s", bundleName.c_str());

    const auto [shouldContinue, configChangeInfo] =
        CheckConfigChange(bundleName, compConfigStorage, eventHandler, bundleMgrResult);
    if (!shouldContinue) {
        MDC_LOGW("bundleName=%{public}s, didn't continue", bundleName.c_str());
        return {bundleName, configChangeInfo.customEventResultCode, nullptr};
    }

    std::unique_ptr<const std::vector<ProcessedConfigData>> processedConfig;
    if (configChangeInfo.configHasChanged) {
        ConfigMerger configMerger;
        processedConfig = configMerger.MergeMainAndAlternativeConfigs(
            bundleName,
            configChangeInfo.dataFromBundleMgr.easyGoJson,
            configChangeInfo.dataFromDB.systemConfig);
        DebugLogProcessedConfigs(processedConfig.get());
    }
    const AppVersionData appVersion{bundleName, static_cast<int>(configChangeInfo.dataFromBundleMgr.newVersionCode),
        configChangeInfo.dataFromBundleMgr.newHasProfileOverride};
    if (!UpdateDatabase(bundleName, compConfigStorage, appVersion, processedConfig.get())) {
        MDC_LOGE_REPORT("bundleName=%{public}s, failed to update database", bundleName.c_str());
        return {bundleName, INTERNAL_ERROR_CODE, nullptr};
    }
    
    MDC_LOGI("bundleName=%{public}s, updated successfully", bundleName.c_str());
    return {bundleName, SUCCESS_RESULT_CODE, std::move(processedConfig)};
}

sptr<AppExecFwk::IBundleMgr> SingleBundleUpdate::GetBundleMgrProxy()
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

std::pair<bool, SingleBundleUpdate::DataFromBundleMgr> SingleBundleUpdate::QueryBundleMgrData(
    const std::string& bundleName, const std::chrono::steady_clock::time_point& startTime)
{
    const sptr<AppExecFwk::IBundleMgr> bundleMgrProxy{GetBundleMgrProxy()};
    if (!bundleMgrProxy) {
        MDC_LOGE_REPORT("QueryBundleMgrData: bundleMgrProxy is nullptr");
        return {false, {false, VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false, ""}};
    }
    
    MDC_LOGD("Call GetApplicationInfosV9 for %{public}s", bundleName.c_str());
    AppExecFwk::ApplicationInfo applicationInfo;
    const int32_t userId{AppExecFwk::Constants::ALL_USERID};
    auto flag = static_cast<int32_t>(AppExecFwk::GetApplicationFlag::GET_APPLICATION_INFO_WITH_DISABLE);
    OHOS::ErrCode errCode{bundleMgrProxy->GetApplicationInfoV9(bundleName, flag, userId, applicationInfo)};
    if (errCode != OHOS::ERR_OK) {
        MDC_LOGE_REPORT("GetApplicationInfoV9 failed, errCode=%{public}d", errCode);
        return {false, {false, VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false, ""}};
    }
    MDC_LOGI("GetApplicationInfoV9 successful, isSystemApp=%{public}s, versionCode=%{public}u, source=%{public}s",
        CompConfigCommon::BoolToString(applicationInfo.isSystemApp), applicationInfo.versionCode,
        applicationInfo.installSource.c_str());

    MDC_LOGD("Call GetJsonProfile for %{public}s", bundleName.c_str());
    const auto profileType{AppExecFwk::ProfileType::EASY_GO_PROFILE};
    // easy_go.json must be in the module of type "entry".
    // When moduleName is empty, GetJsonProfile will try getting easy_go.json in the module of type "entry".
    const std::string moduleName{""};
    std::string easyGoJson;
    errCode = bundleMgrProxy->GetJsonProfile(profileType, bundleName, moduleName, easyGoJson, userId);
    const auto duration{std::chrono::steady_clock::now() - startTime};
    if (errCode == OHOS::ERR_OK) {
        if (ASYNC_WAIT_TIMEOUT < duration) {
            std::string durationStr{std::to_string(static_cast<long long>(
                std::chrono::duration_cast<std::chrono::milliseconds>(duration).count()))};
            MDC_LOGE_REPORT("GetJsonProfile success with timeout, actual_duration_ms=%{public}s",
                durationStr.c_str());
        }
        MDC_LOGI("GetJsonProfile successful, newHasProfileOverride=true, easyGoJsonLength=%{public}zu",
            easyGoJson.size());
        MDC_LOGD("easyGoProfile=(%{public}s)", easyGoJson.c_str());
        return {true, {checkAppSupported(applicationInfo), applicationInfo.versionCode, true, easyGoJson}};
    }
    if (errCode == OHOS::ERR_BUNDLE_MANAGER_PROFILE_NOT_EXIST) {
        MDC_LOGI("`entry` module existed but easy_go.json didn't exist, newHasProfileOverride=false");
        return {true, {checkAppSupported(applicationInfo), applicationInfo.versionCode, false, ""}};
    }
    if (errCode == OHOS::ERR_BUNDLE_MANAGER_MODULE_NOT_EXIST) {
        MDC_LOGI("`entry` module didn't exist, newHasProfileOverride=false");
        return {true, {checkAppSupported(applicationInfo), applicationInfo.versionCode, false, ""}};
    }
    MDC_LOGE_REPORT("GetJsonProfile failed, errCode=%{public}d, newHasProfileOverride=false", errCode);
    return {false, {false, VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false, ""}};
}

std::future<std::pair<bool, SingleBundleUpdate::DataFromBundleMgr>> SingleBundleUpdate::GetDataFromBundleMgr(
    const std::string &bundleName, const std::chrono::steady_clock::time_point &startTime,
    const std::shared_ptr<BundleManagerState> bundleManagerState,
    const std::shared_ptr<CompConfigStorage> compConfigStorage,
    const std::shared_ptr<AppExecFwk::EventHandler> eventHandler)
{
    DiagBaseInfo diagInfo;
    if (tlDiagInfo) {
        diagInfo = *tlDiagInfo;
    } else {
        MDC_LOGW("[DiagReporter] Failed to propagate diagnostic information between contexts");
    }

    BundleMgrContext context{bundleManagerState, compConfigStorage};
    return std::async(std::launch::async, GetDataFromBundleMgrAsync, bundleName, std::move(diagInfo), startTime,
                      context, eventHandler);
}

std::pair<bool, SingleBundleUpdate::DataFromBundleMgr> SingleBundleUpdate::GetDataFromBundleMgrAsync(
    const std::string &bundleName, CompConfigCommon::DiagBaseInfo &&diagInfoMoved,
    const std::chrono::steady_clock::time_point &startTime, const BundleMgrContext &context,
    const std::shared_ptr<AppExecFwk::EventHandler> eventHandler)
{
    DiagBaseInfoGuard diagInfoGuard{diagInfoMoved};
    auto dataFromBundleMgr = QueryBundleMgrData(bundleName, startTime);
    if (eventHandler == nullptr) {
        MDC_LOGE_REPORT("GetDataFromBundleMgr eventHandler=nullptr");
    }
    if (context.bundleManagerState->timeoutFlag && eventHandler != nullptr) {
        MDC_LOGI("GetDataFromBundleMgr %{public}s successful when BMS timeout and retry async task",
                 bundleName.c_str());
        eventHandler->PostTask([bundleName, context, eventHandler, dataFromBundleMgr] {
            const auto params{SingleBundleUpdate::UpdateSingleBundle(bundleName, context.compConfigStorage,
                                                                     eventHandler, dataFromBundleMgr)};
            if (params.resultCode == SUCCESS_RESULT_CODE) {
                SingleBundleUpdate::PublishCustomEvents(params);
            }
        });
    }
    return dataFromBundleMgr;
}

std::pair<bool, SingleBundleUpdate::DataFromDB> SingleBundleUpdate::LoadDataFromDB(
    const std::string& bundleName, const std::shared_ptr<CompConfigStorage> compConfigStorage)
{
    if (!compConfigStorage) {
        MDC_LOGE_REPORT("compConfigStorage=nullptr");
        return {false, {VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false, ""}};
    }
    AppVersionData appVersion;
    CompConfigServiceStatus ret = compConfigStorage->GetAppVersionByBundle(bundleName, appVersion);
    if (ret != CompConfigServiceStatus::OK && ret != CompConfigServiceStatus::NOT_FOUND) {
        MDC_LOGE("getAppVersionByBundle failed, ret=%{public}d", static_cast<int>(ret));
        return {false, {VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false, ""}};
    }
    MDC_LOGI("QueryAppVersion successful, oldVersionCode=%{public}lld, oldHasProfileOverride=%{public}s",
        (long long)appVersion.versionCode, CompConfigCommon::BoolToString(appVersion.hasProfileOverride));

    std::vector<RawSystemConfigData> rawSystemConfigs;
    ret = compConfigStorage->GetRawSystemConfigByBundle(bundleName, rawSystemConfigs);
    if (ret != CompConfigServiceStatus::OK && ret != CompConfigServiceStatus::NOT_FOUND) {
        MDC_LOGE("getRawSystemConfigByBundle failed, ret=%{public}d", static_cast<int>(ret));
        return {false, {VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false, ""}};
    }
    std::string rawSystemConfig;
    if (!rawSystemConfigs.empty()) {
        rawSystemConfig = rawSystemConfigs[0].value;
    }
    MDC_LOGI("QueryRawSystemConfig successful, configLength=%{public}zu", rawSystemConfig.size());
    MDC_LOGD("rawSystemConfig=%{public}s", rawSystemConfig.c_str());
    return {true, {appVersion.versionCode, appVersion.hasProfileOverride, rawSystemConfig}};
}

std::pair<bool, SingleBundleUpdate::ConfigChangeInfo> SingleBundleUpdate::CheckConfigChange(
    const std::string &bundleName, const std::shared_ptr<CompConfigStorage> compConfigStorage,
    const std::shared_ptr<AppExecFwk::EventHandler> eventHandler,
    const std::optional<std::pair<bool, DataFromBundleMgr>> &bundleMgrResult)
{
    DataFromBundleMgr dataFromBundleMgrWhenError{false, VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false, ""};
    DataFromDB dataFromDBWhenError{VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false, ""};

    if (!compConfigStorage) {
        MDC_LOGE_REPORT("compConfigStorage=nullptr");
        return {false, {false, BUNDLE_MANAGER_ERROR_CODE, dataFromBundleMgrWhenError, dataFromDBWhenError}};
    }
    std::shared_ptr<BundleManagerState> bundleManagerState = std::make_shared<BundleManagerState>();
    const auto startTime{std::chrono::steady_clock::now()};
    const auto [dbSuccess, dataFromDb] = LoadDataFromDB(bundleName, compConfigStorage);
    if (!dbSuccess) {
        MDC_LOGE_REPORT("Getting data from database failed");
        return{false, {false, INTERNAL_ERROR_CODE, dataFromBundleMgrWhenError, dataFromDBWhenError}};
    }

    std::future<std::pair<bool, SingleBundleUpdate::DataFromBundleMgr>> bundleMgrCallResult;
    if (!bundleMgrResult.has_value()) {
        bundleMgrCallResult = {
            GetDataFromBundleMgr(bundleName, startTime, bundleManagerState, compConfigStorage, eventHandler)};
        if (bundleMgrCallResult.wait_for(ASYNC_WAIT_TIMEOUT) == std::future_status::timeout) {
            return ProcessBundleMgrTimeout(bundleName, bundleManagerState);
        }
    } else {
        MDC_LOGI("Get %{public}s from BMS timeout and retry with data.", bundleName.c_str());
    }

    const auto [bundleMgrSuccess, dataFromBundleMgr] = bundleMgrResult.has_value() ? *bundleMgrResult :
                                                                                     bundleMgrCallResult.get();

    if (!bundleMgrSuccess) {
        MDC_LOGE_REPORT("Getting %{public}s data from bundle manager failed", bundleName.c_str());
        return{false, {false, BUNDLE_MANAGER_ERROR_CODE, dataFromBundleMgrWhenError, dataFromDBWhenError}};
    }
    if (!dataFromBundleMgr.isSupportedApp) {
        MDC_LOGI("No need to process %{public}s, because it's an unSupported app", bundleName.c_str());
        return{false, {false, UNSUPPORTED_APP_ERROR_CODE, dataFromBundleMgrWhenError, dataFromDBWhenError}};
    }

    const bool isFirstInstallation{dataFromDb.oldVersionCode == VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE};
    bool configHasChanged = InitConfigHasChanged(isFirstInstallation, dataFromBundleMgr, dataFromDb);
    MDC_LOGI("isFirstInstallation=%{public}s, configHasChanged=%{public}s",
        CompConfigCommon::BoolToString(isFirstInstallation), CompConfigCommon::BoolToString(configHasChanged));
    ConfigChangeInfo configChangeInfo{
        configHasChanged,
        SUCCESS_RESULT_CODE,
        dataFromBundleMgr,
        dataFromDb
    };
    return {true, configChangeInfo};
}

std::pair<bool, SingleBundleUpdate::ConfigChangeInfo> SingleBundleUpdate::ProcessBundleMgrTimeout(
    const std::string &bundleName, const std::shared_ptr<BundleManagerState> bundleManagerState)
{
    MDC_LOGE_REPORT("Getting %{public}s data from bundle manager timed out", bundleName.c_str());
    DataFromBundleMgr dataFromBundleMgrWhenError{false, VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false, ""};
    DataFromDB dataFromDBWhenError{VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false, ""};
    bundleManagerState->timeoutFlag = true;
    return{false, {false, BUNDLE_MANAGER_ERROR_CODE, dataFromBundleMgrWhenError, dataFromDBWhenError}};
}

bool SingleBundleUpdate::InitConfigHasChanged(bool isFirstInstallation, const DataFromBundleMgr& dataFromBundleMgr,
                                              const DataFromDB& dataFromDb)
{
    bool configHasChanged{false};
    if (isFirstInstallation) {
        configHasChanged = !dataFromBundleMgr.easyGoJson.empty() || !dataFromDb.systemConfig.empty();
    } else {
        configHasChanged = dataFromDb.oldHasProfileOverride || dataFromBundleMgr.newHasProfileOverride;
    }
    return configHasChanged;
}

void SingleBundleUpdate::DebugLogProcessedConfigs(const std::vector<ProcessedConfigData>* const processedConfigs)
{
    if (!processedConfigs) {
        return;
    }
    if (!HiLogIsLoggable(CLABEL.domain, CLABEL.tag, LOG_DEBUG)) {
        return;
    }
    MDC_LOGD("processedConfigs size=%{public}zu", processedConfigs->size());
    for (const auto& row : *processedConfigs) {
        MDC_LOGD("  bundleName=%{public}s, isAppSpaceVisible=%{public}d, keyName=%{public}s, value=%{public}s",
            row.bundleName.c_str(), row.isAppSpaceVisible, row.keyName.c_str(), row.value.c_str());
    }
}

void SingleBundleUpdate::PublishCustomEvents(const CustomEventParams& params)
{
    const bool configHasChanged{params.processedConfigs != nullptr};
    MDC_LOGI("Publishing custom events for bundleName=%{public}s, configHasChanged=%{public}s, resultCode=%{public}d",
        params.bundleName.c_str(), CompConfigCommon::BoolToString(configHasChanged), params.resultCode);

    AAFwk::Want appWant;
    appWant.SetAction(CompConfigCommon::APPDATA_UPDATE_EVENT_NAME)
        .SetBundle(params.bundleName)
        .SetParam(CompConfigCommon::EVT_UPDATE_CHANGE_KEY, configHasChanged)
        .SetParam(CompConfigCommon::EVT_UPDATE_ERROR_KEY, params.resultCode);

    AAFwk::Want systemWant;
    systemWant.SetAction(CompConfigCommon::SYSDATA_UPDATE_EVENT_NAME)
        .SetBundle(params.bundleName)
        .SetParam(CompConfigCommon::EVT_UPDATE_TARGET_KEY, params.bundleName)
        .SetParam(CompConfigCommon::EVT_UPDATE_CHANGE_KEY, configHasChanged)
        .SetParam(CompConfigCommon::EVT_UPDATE_ERROR_KEY, params.resultCode);

    if (params.processedConfigs) {
        for (const auto& row : *params.processedConfigs) {
            systemWant.SetParam(row.keyName, row.value);
            if (row.isAppSpaceVisible) {
                appWant.SetParam(row.keyName, row.value);
            }
        }
    }

    EventFwk::CommonEventData appCommonEventData{appWant};
    EventFwk::CommonEventPublishInfo appEventPublishInfo;
    appEventPublishInfo.SetBundleName(params.bundleName);
    if (EventFwk::CommonEventManager::PublishCommonEvent(appCommonEventData, appEventPublishInfo)) {
        MDC_LOGI("Publishing %{public}s successful", CompConfigCommon::APPDATA_UPDATE_EVENT_NAME);
    } else {
        MDC_LOGE_REPORT("Publishing %{public}s failed", CompConfigCommon::APPDATA_UPDATE_EVENT_NAME);
    }

    EventFwk::CommonEventData systemCommonEventData{systemWant};
    if (EventFwk::CommonEventManager::PublishCommonEvent(systemCommonEventData)) {
        MDC_LOGI("Publishing %{public}s successful", CompConfigCommon::SYSDATA_UPDATE_EVENT_NAME);
    } else {
        MDC_LOGE_REPORT("Publishing %{public}s failed", CompConfigCommon::SYSDATA_UPDATE_EVENT_NAME);
    }
}

bool SingleBundleUpdate::UpdateDatabase(const std::string& bundleName,
    const std::shared_ptr<CompConfigStorage> compConfigStorage, const AppVersionData& appVersion,
    const std::vector<ProcessedConfigData>* const processedConfigs)
{
    if (!compConfigStorage) {
        MDC_LOGE_REPORT("compConfigStorage=nullptr");
        return false;
    }
    CompConfigServiceStatus ret = CompConfigServiceStatus::OK;
    TransactionGuard guard(compConfigStorage);
    if (!guard.IsBeginSuccess()) {
        MDC_LOGE_REPORT("failed because BeginTransaction failed");
        return false;
    }

    if (processedConfigs) {
        ret = compConfigStorage->BatchDeleteProcessedConfigByBundles({bundleName});
        if (ret != CompConfigServiceStatus::OK) {
            return false;
        }
        ret = compConfigStorage->BatchInsertProcessedConfig(*processedConfigs);
        if (ret != CompConfigServiceStatus::OK) {
            return false;
        }
    }
    ret = compConfigStorage->BatchInsertOrUpdateAppVersion({appVersion});
    if (ret != CompConfigServiceStatus::OK) {
        return false;
    }

    guard.Commit();
    return true;
}

} // CompConfigService
} // OHOS