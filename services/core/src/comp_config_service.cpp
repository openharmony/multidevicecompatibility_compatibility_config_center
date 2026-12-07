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

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#include "mock_event_handler.h"
#include "mock_common_event_manager.h"
#endif

#include "comp_config_service.h"

#include <functional>
#include <vector>
#include <array>

#include "iservice_registry.h"
#include "system_ability_definition.h"
#include "system_ability_on_demand_event.h"

#include "common_event_manager.h"
#include "common_event_support.h"
#include "common_event_data.h"

#include "want.h"

#include "bundle_mgr_interface.h"

#include "parameters.h"
#include "os_account_manager.h"

#include "comp_config_service_common.h"

#include "errors.h"

#include "single_bundle_update.h"
#include "bundle_correction_processor.h"
#include "bundle_config_processor.h"
#include "bms_proxy.h"
#include "service_error_info.h"
#include "version_utils.h"

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#include "version_utils_test_mock.h"
#include "comp_config_service_test_mock.h"
#include "config_processor_mock.h"
#include "bundle_config_processor_mock.h"
#include "merge_config_processor_mock.h"
using namespace OHOS::CompConfigService;
#define VersionUtils VersionUtilsMock
#define ConfigProcessor ConfigProcessorMock
#define BundleConfigProcessor BundleConfigProcessorMock
#define MergeConfigProcessor MergeConfigProcessorMock
#define Publish PublishMock
#define AddSystemAbilityListener AddSystemAbilityListenerMock
#endif

namespace OHOS {
namespace CompConfigService {
using CompConfigCommon::DiagReporter;
using CompConfigCommon::DiagBaseInfo;
using CompConfigCommon::DiagBaseInfoGuard;

REGISTER_SYSTEM_ABILITY_BY_ID(CompConfigService, COMPATIBILITY_CONFIG_CENTER_SA_ID, true);

CompConfigService::CompConfigService(int32_t systemAbilityId, bool runOnCreate)
    : SystemAbility(systemAbilityId, runOnCreate)
{
}

void CompConfigService::RefreshDatabase()
{
    MDC_LOGI("CompConfigService Starting version check for config processing");
    auto [updateType, jsonPath] = VersionUtils::GetFullUpdateInfo();
    MDC_LOGI("CompConfigService use jsonPath %{public}s", jsonPath.c_str());
    if (!compConfigStorage_->IsConstructionSuccessful()) {
        MDC_LOGE_REPORT("Failed because failing to initialize a database connection");
        return;
    }
    if (databaseProcessing_) {
        MDC_LOGI("CompConfigService RefreshDatabase is processing");
        return;
    }
    databaseProcessing_ = true;
    MDC_LOGD("updateType = %{public}d", updateType);
    if ((updateType == ROM_UPDATE || updateType == CLOUD_UPDATE)) {
        // Update raw system configs and processed configs from update, then perform backup;
        databaseReady_ = HandleSystemConfigUpdate(updateType, jsonPath);
        dbCorrupted_ = false;
    } else if (dbCorrupted_) {
        // Update raw system configs and processed configs from backup;
        databaseReady_ = HandleSystemConfigUpdate(RECOVER_FROM_BACKUP, VersionUtils::SAVED_PREFIX);
        dbCorrupted_ = false;
    } else if (updateType == NO_UPDATE) {
        // Maintain processed configs only;
        databaseReady_ = HandleBundleCorrection();
    } else {
        databaseReady_ = true;
    }
    databaseProcessing_ = false;
}

bool CompConfigService::HandleBundleCorrection()
{
    MDC_LOGI("CompConfigService::Starting bundle correction processing");
    BundleCorrectionProcessor correctionProcessor(compConfigStorage_);
    auto correctionResult = correctionProcessor.PerformBundleCorrection(eventHandler_);
    if (correctionResult == CompConfigServiceStatus::OK) {
        MDC_LOGI("CompConfigService::Bundle correction completed successfully");
        return true;
    } else {
        MDC_LOGE_REPORT("CompConfigService::Bundle correction failed with error: %{public}d",
            static_cast<int>(correctionResult));
        return false;
    }
}

bool CompConfigService::HandleSystemConfigUpdate(FullUpdateType updateType, const std::string &jsonPath)
{
    MDC_LOGI("CompConfigService::version updated. Starting bundle building processing");
    MDC_LOGD("updateType = %{public}d, jsonPath = %{public}s", updateType, jsonPath.c_str());
    if (jsonPath.empty()) {
        MDC_LOGW("CompConfigService:: base jsonPath is empty.");
        return false;
    }

    ConfigProcessor processor(jsonPath, compConfigStorage_);
    auto processRet = processor.ProcessConfig();
    if (processRet != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("CompConfigService::Config process failed, ret=%{public}d", static_cast<int>(processRet));
        return false;
    }
    MDC_LOGI("CompConfigService::Config process success");

    BundleConfigProcessor bundleProcessor(compConfigStorage_);
    auto ret = bundleProcessor.ProcessBundles();

    MDC_LOGI("CompConfigService::Starting merge configuration processing");

    if (ret != CompConfigServiceStatus::OK) {
        MDC_LOGE_REPORT("CompConfigService::Failed to initialize configuration metas for merge processing");
        return false;
    }

    auto configMetas = processor.GetConfigMetas();
    MDC_LOGI("CompConfigService::Got %{public}zu config metas for merge processing", configMetas.size());

    MergeConfigProcessor mergeProcessor(bundleProcessor, configMetas, compConfigStorage_);
    auto mergeResult = mergeProcessor.processMergeConfigs();
    if (mergeResult == CompConfigServiceStatus::OK) {
        MDC_LOGI("CompConfigService::merge configuration processing completed successfully");
    } else {
        MDC_LOGE_REPORT("CompConfigService::merge configuration processing failed with error: %{public}d",
            static_cast<int>(mergeResult));
        return false;
    }

    if (updateType != RECOVER_FROM_BACKUP) {
        auto configSourceFiles = processor.GetConfigSourceFiles();
        MDC_LOGI("CompConfigService::Got %{public}zu config source files to copy", configSourceFiles.size());
        bool copySuccess = VersionUtils::CopyVersionAndConfigMetaToTargetDir(
            updateType == ROM_UPDATE, configSourceFiles);
        MDC_LOGI("CompConfigService::All files copy %{public}s", copySuccess ? "success" : "failed");
    }
    return true;
}

void CompConfigService::InitConfigMetaHelperAsync()
{
    if (!eventHandler_) {
        MDC_LOGE_REPORT("InitConfigMetaHelperAsync failed because eventHandler_=nullptr");
        UnloadSelf();
        return;
    }
    eventHandler_->PostTask([this] {
        DiagBaseInfoGuard diagInfoGuard(*diagInfoPtrFromOnStart_);
        const auto [updateType, jsonPath] = VersionUtils::GetFullUpdateInfo();
        ConfigProcessor processor(jsonPath, compConfigStorage_);
        const auto[returnCode, configMetaJson] = processor.LoadConfigMeta();
        if (returnCode != CompConfigServiceStatus::OK) {
            MDC_LOGE_REPORT("InitConfigMetaHelper failed because failing to load config_meta.json");
            return;
        }
        const std::unique_ptr<cJSON, CJsonDeleter> configMetaJsonObject{cJSON_Parse(configMetaJson.c_str())};
        ConfigMetaHelper::GetInstance().Init(configMetaJsonObject.get(), processor.GetFoldStatus());
    });
}

void CompConfigService::OnStart(const SystemAbilityOnDemandReason &startReason)
{
    MDC_LOGI("startReasonId=%{public}d, startReasonName=%{public}s, startReasonValue=%{public}s",
        static_cast<int32_t>(startReason.GetId()), startReason.GetName().c_str(), startReason.GetValue().c_str());
    startReason_ = startReason;
    diagInfoPtrFromOnStart_ = std::make_shared<DiagBaseInfo>(DiagBaseInfo{startReason.GetName(), "", ""});
    DiagBaseInfoGuard diagInfoGuard(*diagInfoPtrFromOnStart_);

    MDC_TRACE("OnStart Main");
    // Don't change the order of functions.
    if (!Publish(sptr<IRemoteObject>(this))) {
        MDC_LOGE_REPORT("CompConfigService System Ability publication failed");
    }
    MDC_LOGI("CompConfigService System Ability publication successful");
    if (!DeviceHelper::ShouldEnableFeature() || !InitEventHandler()) {
        UnloadSelf();
        return;
    }

    SubscribeCommonEventService();
    spawnedPreBoot = !IsBootCompleted();
}

void CompConfigService::SubscribeCommonEventService()
{
    if (AddSystemAbilityListener(COMMON_EVENT_SERVICE_ID)) {
        MDC_LOGI("COMMON_EVENT_SERVICE_ID status subscription successful");
    } else {
        MDC_LOGE_REPORT("COMMON_EVENT_SERVICE_ID status subscription failed");
    }
    if (AddSystemAbilityListener(BUNDLE_MGR_SERVICE_SYS_ABILITY_ID)) {
        MDC_LOGI("BUNDLE_MGR_SERVICE_SYS_ABILITY_ID status subscription successful");
    } else {
        MDC_LOGE_REPORT("BUNDLE_MGR_SERVICE_SYS_ABILITY_ID status subscription failed");
    }
}

int32_t CompConfigService::OnIdle(const SystemAbilityOnDemandReason &idleReason)
{
    const std::string idleReasonName{idleReason.GetName()};
    MDC_LOGI("idleReasonId=%{public}d, idleReasonName=%{public}s, idleReasonValue=%{public}s",
        static_cast<int32_t>(idleReason.GetId()), idleReasonName.c_str(), idleReason.GetValue().c_str());
    // SystemAbilityManager::UnloadSystemAbility uses the string literal "unload"
    if (idleReasonName != "unload") {
        MDC_LOGW("The expected idle reason name is unload, but the current is %{public}s", idleReasonName.c_str());
    }
    return 0;
}

void CompConfigService::OnActive(const SystemAbilityOnDemandReason &activeReason)
{
    DiagBaseInfo diagInfo{activeReason.GetName(), "", ""};
    DiagBaseInfoGuard diagInfoGuard(diagInfo);
    MDC_LOGI("activeReasonId=%{public}d, activeReasonName=%{public}s, activeReasonValue=%{public}s",
        static_cast<int32_t>(activeReason.GetId()), activeReason.GetName().c_str(), activeReason.GetValue().c_str());

    if (!IsInstallationComplete(activeReason.GetName())) {
        RefreshUnloadTimerAsync();
    }
}

void CompConfigService::OnStop(const SystemAbilityOnDemandReason &stopReason)
{
    MDC_LOGI("stopReasonId=%{public}d, stopReasonName=%{public}s, stopReasonValue=%{public}s",
        static_cast<int32_t>(stopReason.GetId()), stopReason.GetName().c_str(), stopReason.GetValue().c_str());
    compConfigStorage_.reset();
    DiagReporter::Report(true);
    
    if (packageInstallationSubscriber_) {
        const int32_t resultCode{
            EventFwk::CommonEventManager::NewUnSubscribeCommonEventSync(packageInstallationSubscriber_)};
        if (resultCode == ERR_OK) {
            MDC_LOGI("Package installation-related events unsubscription successful");
        } else {
            MDC_LOGW("Package installation-related events unsubscription failed, resultCode=%{public}d",
                resultCode);
        }
    }
    if (bundleScanFinishSubscriber_) {
        const int32_t resultCode{
            EventFwk::CommonEventManager::NewUnSubscribeCommonEventSync(bundleScanFinishSubscriber_)};
        if (resultCode == ERR_OK) {
            MDC_LOGI("Bundle scan finish events unsubscription successful");
        } else {
            MDC_LOGW("Bundle scan finish events unsubscription failed, resultCode=%{public}d",
                resultCode);
        }
    }
    if (datashareReadySubscriber_) {
        const int32_t resultCode{
            EventFwk::CommonEventManager::NewUnSubscribeCommonEventSync(datashareReadySubscriber_)};
        if (resultCode == ERR_OK) {
            MDC_LOGI("Datashare ready events unsubscription successful");
        } else {
            MDC_LOGW("Datashare ready events unsubscription failed, resultCode=%{public}d",
                resultCode);
        }
    }
    if (bootCompletedSubscriber_) {
        const int32_t resultCode{
            EventFwk::CommonEventManager::NewUnSubscribeCommonEventSync(bootCompletedSubscriber_)};
        if (resultCode == ERR_OK) {
            MDC_LOGI("BootCompleted events unsubscription successful");
        } else {
            MDC_LOGW("BootCompleted events unsubscription failed, resultCode=%{public}d",
                resultCode);
        }
    }
    unloadTimer_.Shutdown();
}

bool CompConfigService::InitEventHandler()
{
    eventRunner_ = AppExecFwk::EventRunner::Create("CompConfigServiceWorker");
    if (!eventRunner_) {
        MDC_LOGE_REPORT("Creating EventRunner failed");
        return false;
    }
    eventHandler_ = std::make_shared<AppExecFwk::EventHandler>(eventRunner_);
    if (!eventHandler_) {
        MDC_LOGE_REPORT("Creating EventHandler failed");
        return false;
    }
    return true;
}

/**
* @brief Qualify whether the on-demand event should be handled at service startup,
*        and populate the bundle name if eligible
*/
bool CompConfigService::InitializeBundleNameIfQualified(
    const SystemAbilityOnDemandReason &startReason, std::string &bundleName) const
{
    bool isInstallationComplete = IsInstallationComplete(startReason.GetName());
    bool isInstallationStart = startReason.GetName()==
        EventFwk::CommonEventSupport::COMMON_EVENT_PACKAGE_INSTALLATION_STARTED;
    if (!(isInstallationComplete || isInstallationStart)) {
        return false;
    }

    // CommonEventCollect::SaveOnDemandReasonExtraData uses "bundleName" as the key of the wantMap
    const std::map<std::string, std::string> &wantMap{startReason.GetExtraData().GetWant()};
    auto iterator{wantMap.find("bundleName")};
    if (iterator == wantMap.cend()) {
        MDC_LOGE_REPORT("Failed because wantMap didn't contain bundleName");
        return false;
    }
    bundleName = iterator->second;
    auto [bmsTypeFlag, isUninstallStateChange] = CheckUninstallStateChange(wantMap);
    MDC_LOGI("Extracting bundleName=%{public}s from startReason successful, type=%{public}d %{public}s",
        bundleName.c_str(), bmsTypeFlag, CompConfigCommon::BoolToString(isUninstallStateChange));

    if (isInstallationComplete) {
        return !isUninstallStateChange;
    }

    // Although the INSTALLATION_STARTED event is received, installation may have already completed by this point,
    // and subsequent CHANGED or ADDED events may never be received. Therefore, further validation is required here,
    // to determine whether to continue processing the bundle info on init
    // Attention: the same bundle may be processed twice because CHANGED or ADDED events may still be received later,
    // even if it has already been handled there; Currently, this redundancy is acceptable and no further solution is
    // needed to restrict a bundle to being processed only once
    std::vector<int> ids;
    ErrCode retAccount = AccountSA::OsAccountManager::QueryActiveOsAccountIds(ids);
    if (retAccount != ERR_OK || ids.empty()) {
        MDC_LOGE_REPORT("QueryActiveOsAccountIds failed, ret: %{public}d, size: %{public}d", retAccount, ids.size());
        return false;
    }

    AppExecFwk::BundleInstallStatus status = AppExecFwk::BundleInstallStatus::UNKNOWN_STATUS;
    bool bundleInstalled = false;
    for (auto userId : ids) {
        const auto ret{BmsProxy::GetBundleInstallStatus(bundleName, userId, status)};
        if (!ret.has_value()) {
            MDC_LOGW("GetBundleInstallStatus skipped, BundleMgr proxy unavailable, userId=%{public}d", userId);
        } else {
            MDC_LOGI("BundleInstallStatus bundleName=%{public}s Status=%{public}d userId=%{public}d ret=%{public}d",
                bundleName.c_str(), static_cast<int32_t>(status), userId, static_cast<int32_t>(*ret));
        }
        if (status == AppExecFwk::BundleInstallStatus::BUNDLE_INSTALLING) {
            return false;
        }
        bundleInstalled = bundleInstalled || (status == AppExecFwk::BundleInstallStatus::BUNDLE_INSTALLED);
    }

    return bundleInstalled;
}

void CompConfigService::SubScribeInstallationCompletionEvents()
{
    EventFwk::MatchingSkills matchingSkills;
    for (const std::string& event : INSTALLATION_COMPLETION_EVENTS) {
        matchingSkills.AddEvent(event);
    }
    EventFwk::CommonEventSubscribeInfo subscribeInfo(matchingSkills);
    auto callback = [this](const EventFwk::CommonEventData &data) {
        const std::string &action{data.GetWant().GetAction()};
        const std::string &bundleName{data.GetWant().GetBundle()};
        auto [bmsTypeFlag, isUninstallStateChange] = CheckUninstallStateChange(data);
        DiagBaseInfo diagInfo{action, bundleName, ""};
        DiagBaseInfoGuard diagInfoGuard(diagInfo);

        if (!IsInstallationComplete(action)) {
            MDC_LOGW("COMMON_EVENT_SERVICE callback received an unexpected event=(%{public}s)", action.c_str());
            return;
        }
        MDC_LOGI("COMMON_EVENT_SERVICE callback received an installation-related event=(%{public}s)"
            " bundleName=%{public}s bmsTypeFlag=%{public}d %{public}s", action.c_str(), bundleName.c_str(),
            bmsTypeFlag, CompConfigCommon::BoolToString(isUninstallStateChange));

        if (isUninstallStateChange) {
            return;
        }

        // Better to reset the timer first to prevent SA's OnStop callback from interrupting
        // the ongoing single-bundle updating process; Also if UnloadSelf has already triggered,
        // it's meaningless to reset the timer again;
        // Register unload timer if service is ready at startup or SA is launched after boot up;
        if ((spawnedPreBoot && datashareReady_ && databaseReady_) || !spawnedPreBoot) {
            RefreshUnloadTimerAsync();
        }
        UpdateSingleBundleAsync(data.GetWant().GetBundle(), action);
    };
    packageInstallationSubscriber_ = std::make_shared<PackageInstallationSubscriber>(subscribeInfo, callback);
    if (!packageInstallationSubscriber_) {
        MDC_LOGE_REPORT("Creating packageInstallationSubscriber_ failed");
        return;
    }
    const int32_t resultCode{EventFwk::CommonEventManager::NewSubscribeCommonEvent(packageInstallationSubscriber_)};
    if (resultCode == ERR_OK) {
        MDC_LOGI("Package installation-related events subscription successful");
    } else {
        MDC_LOGE_REPORT("Package installation-related events subscription failed, resultCode=%{public}d", resultCode);
    }
}

void CompConfigService::SubScribeBundleScanFinishCompletionEvents()
{
    EventFwk::MatchingSkills matchingSkills;
    for (const std::string& event : BUNDLE_SCAN_FINISH_EVENTS) {
        matchingSkills.AddEvent(event);
    }
    EventFwk::CommonEventSubscribeInfo subscribeInfo(matchingSkills);
    auto callback = [this](const EventFwk::CommonEventData &data) {
        const std::string &action{data.GetWant().GetAction()};
        DiagBaseInfo diagInfo{action, "", ""};
        DiagBaseInfoGuard diagInfoGuard(diagInfo);
        MDC_LOGI("COMMON_EVENT_SERVICE callback received a bundle-scan-finish event");
        if (bundleScanFinishProcessed_) {
            return;
        }
        bundleScanFinishProcessed_ = true;

        eventHandler_->PostTask([this] {
            DiagBaseInfoGuard diagInfoGuard(*diagInfoPtrFromOnStart_);
            RefreshDatabase();
            PublishCompConfigServiceReadyEventsIfShould();
        });
    };
    bundleScanFinishSubscriber_ = std::make_shared<PackageInstallationSubscriber>(subscribeInfo, callback);
    if (!bundleScanFinishSubscriber_) {
        MDC_LOGE_REPORT("Creating bundleScanFinishSubscriber_ failed");
        return;
    }
    const int32_t resultCode{EventFwk::CommonEventManager::NewSubscribeCommonEvent(bundleScanFinishSubscriber_)};
    if (resultCode == ERR_OK) {
        MDC_LOGI("Package bundle-scan-related events subscription successful");
    } else {
        MDC_LOGE_REPORT("Package bundle-scan-related events subscription failed, resultCode=%{public}d", resultCode);
    }
}

void CompConfigService::SubScribeDatashareReadyEvents()
{
    EventFwk::MatchingSkills matchingSkills;
    matchingSkills.AddEvent(EventFwk::CommonEventSupport::COMMON_EVENT_DATA_SHARE_READY);

    EventFwk::CommonEventSubscribeInfo subscribeInfo(matchingSkills);
    auto callback = [this](const EventFwk::CommonEventData &data) {
        const std::string &action{data.GetWant().GetAction()};
        DiagBaseInfo diagInfo{action, "", ""};
        DiagBaseInfoGuard diagInfoGuard(diagInfo);
        MDC_LOGI("COMMON_EVENT_SERVICE callback received a datashare ready event");

        eventHandler_->PostTask([this] {
            DiagBaseInfoGuard diagInfoGuard(*diagInfoPtrFromOnStart_);
            datashareReady_ = true;
            PublishCompConfigServiceReadyEventsIfShould();
        });
    };
    datashareReadySubscriber_ = std::make_shared<PackageInstallationSubscriber>(subscribeInfo, callback);
    if (!datashareReadySubscriber_) {
        MDC_LOGE_REPORT("Creating datashareReadySubscriber_ failed");
        return;
    }
    const int32_t resultCode{EventFwk::CommonEventManager::NewSubscribeCommonEvent(datashareReadySubscriber_)};
    if (resultCode == ERR_OK) {
        MDC_LOGI("Datashare ready events subscription successful");
    } else {
        MDC_LOGE_REPORT("Datashare ready events subscription failed, resultCode=%{public}d", resultCode);
    }
}

void CompConfigService::SubScribeBootCompletedEvents()
{
    EventFwk::MatchingSkills matchingSkills;
    matchingSkills.AddEvent(EventFwk::CommonEventSupport::COMMON_EVENT_BOOT_COMPLETED);

    EventFwk::CommonEventSubscribeInfo subscribeInfo(matchingSkills);
    auto callback = [this](const EventFwk::CommonEventData &data) {
        const std::string &action{data.GetWant().GetAction()};
        DiagBaseInfo diagInfo{action, "", ""};
        DiagBaseInfoGuard diagInfoGuard(diagInfo);
        MDC_LOGI("COMMON_EVENT_SERVICE callback received a BootCompleted event");

        eventHandler_->PostTask([this] {
            DiagBaseInfoGuard diagInfoGuard(*diagInfoPtrFromOnStart_);
            if (!databaseReady_) {
                RefreshDatabase();
            }
            PublishCompConfigServiceReadyEventsIfShould(true);
        });
    };
    bootCompletedSubscriber_ = std::make_shared<PackageInstallationSubscriber>(subscribeInfo, callback);
    if (!bootCompletedSubscriber_) {
        MDC_LOGE_REPORT("Creating bootCompletedSubscriber_ failed");
        return;
    }
    const int32_t resultCode{EventFwk::CommonEventManager::NewSubscribeCommonEvent(bootCompletedSubscriber_)};
    if (resultCode == ERR_OK) {
        MDC_LOGI("BootCompleted events subscription successful");
    } else {
        MDC_LOGE_REPORT("BootCompleted events subscription failed, resultCode=%{public}d", resultCode);
    }
}

void CompConfigService::OnAddSystemAbility(int32_t systemAbilityId, const std::string &deviceId)
{
    if (systemAbilityId == COMMON_EVENT_SERVICE_ID) {
        eventServiceReady_ = true;
        MDC_LOGI("COMMON_EVENT_SERVICE_ID ready");
    }
    if (systemAbilityId == BUNDLE_MGR_SERVICE_SYS_ABILITY_ID) {
        bundleMgrReady_ = true;
        MDC_LOGI("BUNDLE_MGR_SERVICE_SYS_ABILITY_ID ready");
    }
    MDC_LOGI("bundleMgrReady_=%{public}d, eventServiceReady_=%{public}d", bundleMgrReady_, eventServiceReady_);
    if (!bundleMgrReady_ || !eventServiceReady_) {
        return;
    }
    if (mainProcedureAlreadyExecuted_) {
        MDC_LOGI("mainProcedureAlreadyExecuted_ is true, no need to execute main procedure again");
        return;
    }

    MDC_LOGI("Execute the main procedure");
    MDC_TRACE("OnAddSystemAbility Main");
    mainProcedureAlreadyExecuted_ = true;
    if (spawnedPreBoot) {
        // 1. Verification must be done before the database is opened by any business logic/workflow
        // 2. Attention: CompConfigStorage will attempt to access the database and create tables upon instantiation
        dbCorrupted_ = DBMaintenance::VerifyOrPurgeDB(COMPATIBILITY_CONFIG_DB_PATH).value_or(false);
        MDC_LOGD("dbCorrupted_ = %{public}d", dbCorrupted_);
    }
    // Don't change the order of functions.
    if (!eventHandler_) {
        MDC_LOGE_REPORT("The main procedure failed because eventHandler_=nullptr");
        UnloadSelf();
        return;
    }
    SubScribeDatashareReadyEvents();
    InitCompConfigStorageAsync();
    InitConfigMetaHelperAsync();
    ProcessSpwanedPreBootIfNeed();
    SubScribeInstallationCompletionEvents();
    SubScribeBootCompletedEvents();
    std::string bundleName;
    if (InitializeBundleNameIfQualified(startReason_, bundleName)) {
        diagInfoPtrFromOnStart_->bundleName = bundleName;
        UpdateSingleBundleAsync(bundleName, startReason_.GetName());
    }
    // Register unload timer if service is ready at startup or SA is launched after boot up;
    if ((spawnedPreBoot && datashareReady_ && databaseReady_) || !spawnedPreBoot) {
        eventHandler_->PostTask([this] {
            MDC_LOGI("Set up the unload timer");
            DiagBaseInfoGuard diagInfoGuard(*diagInfoPtrFromOnStart_);
            RegisterUnloadTimer();
            unloadTimer_.Setup();
        });
    }
}

void CompConfigService::InitCompConfigStorageAsync()
{
    if (!eventHandler_) {
        MDC_LOGE_REPORT("InitCompConfigStorageAsync failed because eventHandler_=nullptr");
        UnloadSelf();
        return;
    }
    eventHandler_->PostTask([this] {
        DiagBaseInfoGuard diagInfoGuard(*diagInfoPtrFromOnStart_);
        compConfigStorage_ = std::make_shared<CompConfigStorage>(COMPATIBILITY_CONFIG_DB_PATH);
        if (!compConfigStorage_->IsConstructionSuccessful()) {
            MDC_LOGE_REPORT("Failed to init CompConfigStorage, drop all tasks and exit.");
            eventHandler_->RemoveAllEvents();
            UnloadSelf();
            return;
        }
        if (compConfigStorage_->ShouldInitTables()) {
            MDC_LOGI("Tables are newly created, forcing system refresh");
            dbCorrupted_ = true;
        }
    });
}

void CompConfigService::ProcessSpwanedPreBootIfNeed()
{
    if (spawnedPreBoot) {
        AccountSA::OsAccountInfo osAccountInfo;
        ErrCode retAccount = AccountSA::OsAccountManager::QueryOsAccountById(DEFAULT_USER_ID, osAccountInfo);
        if (retAccount != ERR_OK) {
            MDC_LOGI("OnAddSystemAbility QueryOsAccountById uid:(%{public}d) failed, first login", DEFAULT_USER_ID);
            SubScribeBundleScanFinishCompletionEvents();
        } else {
            eventHandler_->PostTask([this] {
                DiagBaseInfoGuard diagInfoGuard(*diagInfoPtrFromOnStart_);
                RefreshDatabase();
                PublishCompConfigServiceReadyEventsIfShould();
            });
        }
    }
}

bool CompConfigService::IsBootCompleted()
{
    const std::string defaultValue{"getParamFail"};
    const std::string paramKey{"bootevent.boot.completed"};
    const std::string paramValue{system::GetParameter(paramKey, defaultValue)};
    if (paramValue == defaultValue) {
        MDC_LOGI("Didn't get the system parameter %{public}s, so the booting process is not completed",
            paramKey.data());
        return false;
    }
    MDC_LOGI("The system parameter %{public}s=%{public}s", paramKey.c_str(), paramValue.c_str());
    // "bootevent.boot.completed" is set as "true" or "false" by startup_init.
    return paramValue == "true";
}

void CompConfigService::UpdateSingleBundleAsync(const std::string &bundleName, const std::string &eventName)
{
    eventHandler_->PostTask([this, bundleName, eventName] {
        DiagBaseInfo diagInfo{eventName, bundleName, ""};
        DiagBaseInfoGuard diagInfoGuard(diagInfo);
        const auto params{SingleBundleUpdate::UpdateSingleBundle(bundleName, compConfigStorage_, eventHandler_)};
        SingleBundleUpdate::PublishCustomEvents(params);
    });
}

void CompConfigService::UnloadSelf() const
{
    sptr<ISystemAbilityManager> samgrProxy{SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager()};
    if (!samgrProxy) {
        MDC_LOGE_REPORT("Failed due to failing to get samgrProxy");
        return;
    }
    MDC_LOGI("Request samgr to set self as idle");
    samgrProxy->UnloadSystemAbility(COMPATIBILITY_CONFIG_CENTER_SA_ID);
}

void CompConfigService::RegisterUnloadTimer()
{
    static constexpr uint32_t unloadTimeout{60'000}; // milliseconds
    unloadEventId_ = unloadTimer_.Register([this]() { UnloadSelf(); }, unloadTimeout);
}

void CompConfigService::RefreshUnloadTimerAsync()
{
    eventHandler_->PostTask([this] {
        if (unloadEventId_) {
            unloadTimer_.Unregister(*unloadEventId_);
        } else {
            MDC_LOGW("The unload timer was not registered, which is unexpected");
        }
        MDC_LOGI("Refresh unload timer");
        RegisterUnloadTimer();
    });
}

void CompConfigService::PublishCompConfigServiceReadyEventsIfShould(bool timeout)
{
    MDC_LOGI("Publishing CompConfigService ready events");
    if (!datashareReady_ || !databaseReady_) {
        MDC_LOGI("Publishing %{public}s does not match condition, datashareReady:%{public}d, databaseReady:%{public}d",
                 COMP_CONFIG_SERVICE_READY_EVENT_NAME, static_cast<int>(datashareReady_),
                 static_cast<int>(databaseReady_));
        if (timeout) {
            MDC_LOGE_REPORT("Service %{public}s init failed because of timeout", COMP_CONFIG_SERVICE_READY_EVENT_NAME);
            AAFwk::Want compConfigServiceReadyWant;
            compConfigServiceReadyWant.SetAction(COMP_CONFIG_SERVICE_READY_EVENT_NAME);
            compConfigServiceReadyWant.SetParam(EVT_RESULT_CODE_KEY, EVT_SERVICE_INIT_TIMEOUT_CODE);
            EventFwk::CommonEventData compConfigServiceReadyEventData{compConfigServiceReadyWant};
            if (EventFwk::CommonEventManager::PublishCommonEvent(compConfigServiceReadyEventData)) {
                MDC_LOGI("Publishing %{public}s timeout successfully", COMP_CONFIG_SERVICE_READY_EVENT_NAME);
            } else {
                MDC_LOGE_REPORT("Publishing %{public}s timeout failed", COMP_CONFIG_SERVICE_READY_EVENT_NAME);
            }
            // register unload timer when service init timeout in case of service won't stop automatically
            RegisterUnloadTimer();
            unloadTimer_.Setup();
        }
        return;
    }
    if (serviceReady_) {
        MDC_LOGI("Event %{public}s already published", COMP_CONFIG_SERVICE_READY_EVENT_NAME);
        return;
    }

    serviceReady_ = true;

    AAFwk::Want compConfigServiceReadyWant;
    compConfigServiceReadyWant.SetAction(COMP_CONFIG_SERVICE_READY_EVENT_NAME);
    if (OHOS::system::SetParameter(COMP_CONFIG_SERVICE_READY, "true")) {
        MDC_LOGI("Service %{public}s init successfully, Set Parameter %{public}s successfully",
                 COMP_CONFIG_SERVICE_READY_EVENT_NAME, COMP_CONFIG_SERVICE_READY.c_str());
        compConfigServiceReadyWant.SetParam(EVT_RESULT_CODE_KEY, EVT_SERVICE_READY_CODE);
    } else {
        MDC_LOGE_REPORT("Set Parameter %{public}s failed", COMP_CONFIG_SERVICE_READY.c_str());
        compConfigServiceReadyWant.SetParam(EVT_RESULT_CODE_KEY, EVT_SERVICE_INIT_PARAMETER_FAILED_CODE);
    }

    EventFwk::CommonEventData compConfigServiceReadyEventData{compConfigServiceReadyWant};
    if (EventFwk::CommonEventManager::PublishCommonEvent(compConfigServiceReadyEventData)) {
        MDC_LOGI("Publishing %{public}s successfully", COMP_CONFIG_SERVICE_READY_EVENT_NAME);
    } else {
        MDC_LOGE_REPORT("Publishing %{public}s failed", COMP_CONFIG_SERVICE_READY_EVENT_NAME);
    }
    // register unload timer when service ready
    RegisterUnloadTimer();
    unloadTimer_.Setup();
}

const std::array<std::string, 2> CompConfigService::INSTALLATION_COMPLETION_EVENTS{
    EventFwk::CommonEventSupport::COMMON_EVENT_PACKAGE_ADDED,
    EventFwk::CommonEventSupport::COMMON_EVENT_PACKAGE_CHANGED,
};


const std::array<std::string, 1> CompConfigService::BUNDLE_SCAN_FINISH_EVENTS{
    EventFwk::CommonEventSupport::COMMON_EVENT_BUNDLE_SCAN_FINISHED
};

}  // CompConfigService
}  // OHOS

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#undef VersionUtils
#undef ConfigProcessor
#undef BundleConfigProcessor
#undef MergeConfigProcessor
#endif
