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

#include <gtest/gtest.h>
#include <fstream>
#include <filesystem>
#include <string>
#include <vector>
#include <map>
#include <memory>

#include "mock/mock_account_mgr.h"
#include "mock/mock_event_handler.h"
#include "mock/mock_common_event_manager.h"
#include "system_ability_on_demand_event.h"
#include "system_ability_definition.h"
#include "want.h"
#include "comp_config_service_test_mock.h"
#include "bundle_config_processor.h"
#include "comp_config_service.h"
#include "version_utils_test_mock.h"
#include "mock/mock_storage.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS;
using namespace OHOS::AppExecFwk;
using namespace OHOS::AccountSA;
using namespace OHOS::CompConfigService;
using namespace OHOS::EventFwk;

namespace {
const std::string TEST_BUNDLE_NAME = "com.test.bundle";
const std::string TEST_BUNDLE_NAME_START = "com.test.bundle.start";
const std::string TEST_BUNDLE_NAME_ADDED = "com.test.bundle.added";
const std::string TEST_BUNDLE_NAME_CHANGED = "com.test.bundle.changed";
const std::string tmpDbPath = "/data/local/tmp/CompConfigTest.db";

class CompConfigServiceTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    std::map<std::string, std::string> CreateBundleNameWantMap(const std::string& bundleName);
    OHOS::SystemAbilityOnDemandReason CreateStartReason(
        const std::string& name, const std::map<std::string, std::string>& wantMap);
    EventFwk::CommonEventData CreateCommonEventData(const std::string& bundleName, int32_t type);
};

void CompConfigServiceTest::SetUpTestCase()
{
}

void CompConfigServiceTest::TearDownTestCase()
{
}

void CompConfigServiceTest::SetUp()
{
    g_mockActiveOsAccountIds = {100};
    g_mockQueryActiveOsAccountIdsRet = AccountSA::ERR_OK;
    g_mockBundleInstallStatusMap.clear();
    g_mockOsAccountInfo = AccountSA::OsAccountInfo();
    g_mockQueryOsAccountByIdRet = AccountSA::ERR_OK;
    g_useMockOsAccountMgr = false;
    OHOS::system::g_useMockSystemParameter = true;
    OHOS::system::g_mockGetParameterValue = "true";
    OHOS::system::g_mockSetParameterResult = true;
    g_mockPublishCommonEventResult = true;
    OHOS::CompConfigService::g_mockUpdateType = NO_UPDATE;
    OHOS::CompConfigService::g_mockJsonPath = "";
    OHOS::CompConfigService::g_mockCopyVersionAndConfigMetaResult = true;
    OHOS::CompConfigDataStorage::g_mockBeginTransactionResult = OHOS::CompConfigService::CompConfigServiceStatus::OK;
    OHOS::CompConfigDataStorage::g_mockCommitTransactionResult = OHOS::CompConfigService::CompConfigServiceStatus::OK;
    OHOS::CompConfigDataStorage::g_mockBatchDeleteAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
    OHOS::CompConfigDataStorage::g_mockBatchDeleteProcessedConfigResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
    OHOS::CompConfigDataStorage::g_mockGetAllAppVersionResult = OHOS::CompConfigService::CompConfigServiceStatus::OK;
}

void CompConfigServiceTest::TearDown()
{
}

std::map<std::string, std::string> CompConfigServiceTest::CreateBundleNameWantMap(const std::string& bundleName)
{
    return {{"bundleName", bundleName}};
}

SystemAbilityOnDemandReason CompConfigServiceTest::CreateStartReason(
    const std::string& name, const std::map<std::string, std::string>& wantMap)
{
    SystemAbilityOnDemandReason reason;
    reason.SetName(name);
    OHOS::OnDemandReasonExtraData extraData(0, "", wantMap);
    reason.SetExtraData(extraData);
    return reason;
}

EventFwk::CommonEventData CompConfigServiceTest::CreateCommonEventData(const std::string& bundleName, int32_t type)
{
    Want want;
    want.SetBundle(bundleName);
    want.SetParam("type", type);
    return EventFwk::CommonEventData(want);
}

HWTEST_F(CompConfigServiceTest, InitializeBundleNameIfQualified_NonInstallationEvent, TestSize.Level1)
{
    std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME);
    SystemAbilityOnDemandReason startReason = CreateStartReason("some.other.event", wantMap);

    std::string bundleName;
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    bool result = service.InitializeBundleNameIfQualified(startReason, bundleName);
    EXPECT_FALSE(result);
}

HWTEST_F(CompConfigServiceTest, InitializeBundleNameIfQualified_InstallationCompleteWithoutBundleName, TestSize.Level1)
{
    std::map<std::string, std::string> wantMap = {{"otherKey", "otherValue"}};
    SystemAbilityOnDemandReason startReason = CreateStartReason(
        CommonEventSupport::COMMON_EVENT_PACKAGE_ADDED, wantMap);

    std::string bundleName;
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    bool result = service.InitializeBundleNameIfQualified(startReason, bundleName);
    EXPECT_FALSE(result);
}

HWTEST_F(CompConfigServiceTest,
    InitializeBundleNameIfQualified_InstallationCompleteWithBundleNameAdded, TestSize.Level1)
{
    std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME_ADDED);
    SystemAbilityOnDemandReason startReason = CreateStartReason(
        CommonEventSupport::COMMON_EVENT_PACKAGE_ADDED, wantMap);

    std::string bundleName;
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    bool result = service.InitializeBundleNameIfQualified(startReason, bundleName);
    EXPECT_TRUE(result);
    EXPECT_EQ(bundleName, TEST_BUNDLE_NAME_ADDED);
}

HWTEST_F(CompConfigServiceTest,
    InitializeBundleNameIfQualified_InstallationCompleteWithBundleNameChanged, TestSize.Level1)
{
    std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME_CHANGED);
    SystemAbilityOnDemandReason startReason = CreateStartReason(
        CommonEventSupport::COMMON_EVENT_PACKAGE_CHANGED, wantMap);

    std::string bundleName;
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    bool result = service.InitializeBundleNameIfQualified(startReason, bundleName);
    EXPECT_TRUE(result);
    EXPECT_EQ(bundleName, TEST_BUNDLE_NAME_CHANGED);
}

HWTEST_F(CompConfigServiceTest,
    InitializeBundleNameIfQualified_InstallationStartEvent_EmptyOsAccountIds, TestSize.Level1)
{
    g_mockActiveOsAccountIds = {};
    g_mockQueryActiveOsAccountIdsRet = AccountSA::ERR_OK;
    g_useMockBundleMgr = true;

    std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME_START);
    SystemAbilityOnDemandReason startReason = CreateStartReason(
        CommonEventSupport::COMMON_EVENT_PACKAGE_INSTALLATION_STARTED, wantMap);

    std::string bundleName;
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    bool result = service.InitializeBundleNameIfQualified(startReason, bundleName);
    EXPECT_FALSE(result);
    g_useMockBundleMgr = false;
}

HWTEST_F(CompConfigServiceTest,
    InitializeBundleNameIfQualified_InstallationStartEvent_QueryOsAccountFailed, TestSize.Level1)
{
    g_mockActiveOsAccountIds = {100};
    g_mockQueryActiveOsAccountIdsRet = AccountSA::ERR_OS_ACCOUNT_SERVICE_EXCEPTION;
    g_useMockBundleMgr = true;

    std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME_START);
    SystemAbilityOnDemandReason startReason = CreateStartReason(
        CommonEventSupport::COMMON_EVENT_PACKAGE_INSTALLATION_STARTED, wantMap);

    std::string bundleName;
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    bool result = service.InitializeBundleNameIfQualified(startReason, bundleName);
    EXPECT_FALSE(result);
    g_useMockBundleMgr = false;
}

HWTEST_F(CompConfigServiceTest,
    InitializeBundleNameIfQualified_InstallationStartEvent_BundleInstalling, TestSize.Level1)
{
    g_mockActiveOsAccountIds = {100};
    g_mockQueryActiveOsAccountIdsRet = AccountSA::ERR_OK;
    g_useMockBundleMgr = true;
    g_mockBundleInstallStatusMap = {{100, BundleInstallStatus::BUNDLE_INSTALLING}};

    std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME_START);
    SystemAbilityOnDemandReason startReason = CreateStartReason(
        CommonEventSupport::COMMON_EVENT_PACKAGE_INSTALLATION_STARTED, wantMap);

    std::string bundleName;
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    bool result = service.InitializeBundleNameIfQualified(startReason, bundleName);
    EXPECT_FALSE(result);
    g_useMockBundleMgr = false;
}

HWTEST_F(CompConfigServiceTest, InitializeBundleNameIfQualified_InstallationStartEvent_BundleNotExist, TestSize.Level1)
{
    g_mockActiveOsAccountIds = {100};
    g_mockQueryActiveOsAccountIdsRet = AccountSA::ERR_OK;
    g_useMockBundleMgr = true;
    g_mockBundleInstallStatusMap = {{100, BundleInstallStatus::BUNDLE_NOT_EXIST}};

    std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME_START);
    SystemAbilityOnDemandReason startReason = CreateStartReason(
        CommonEventSupport::COMMON_EVENT_PACKAGE_INSTALLATION_STARTED, wantMap);

    std::string bundleName;
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    bool result = service.InitializeBundleNameIfQualified(startReason, bundleName);
    EXPECT_FALSE(result);
    g_useMockBundleMgr = false;
}

HWTEST_F(CompConfigServiceTest, InitializeBundleNameIfQualified_InstallationStartEvent_BundleInstalled, TestSize.Level1)
{
    g_mockActiveOsAccountIds = {100};
    g_mockQueryActiveOsAccountIdsRet = AccountSA::ERR_OK;
    g_useMockBundleMgr = true;
    g_mockBundleInstallStatusMap = {{100, BundleInstallStatus::BUNDLE_INSTALLED}};

    std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME_START);
    SystemAbilityOnDemandReason startReason = CreateStartReason(
        CommonEventSupport::COMMON_EVENT_PACKAGE_INSTALLATION_STARTED, wantMap);

    std::string bundleName;
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    bool result = service.InitializeBundleNameIfQualified(startReason, bundleName);
    EXPECT_TRUE(result);
    EXPECT_EQ(bundleName, TEST_BUNDLE_NAME_START);
    g_useMockBundleMgr = false;
}

// Cover branch: MDC_LOGW("GetBundleManager failed")
HWTEST_F(CompConfigServiceTest, InitializeBundleNameIfQualified_InstallationStartEvent_GetBundleManagerFail,
    TestSize.Level1)
{
    g_mockActiveOsAccountIds = {100};
    g_mockQueryActiveOsAccountIdsRet = AccountSA::ERR_OK;
    g_useMockBundleMgr = false;

    std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME_START);
    SystemAbilityOnDemandReason startReason = CreateStartReason(
        CommonEventSupport::COMMON_EVENT_PACKAGE_INSTALLATION_STARTED, wantMap);

    std::string bundleName;
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    bool result = service.InitializeBundleNameIfQualified(startReason, bundleName);
    EXPECT_FALSE(result);
    g_useMockBundleMgr = false;
}

HWTEST_F(CompConfigServiceTest, InitializeBundleNameIfQualified_InstallationStartEvent_MultipleUserIds, TestSize.Level1)
{
    g_mockActiveOsAccountIds = {100, 101, 102};
    g_mockQueryActiveOsAccountIdsRet = AccountSA::ERR_OK;
    g_useMockBundleMgr = true;
    g_mockBundleInstallStatusMap = {
        {100, BundleInstallStatus::BUNDLE_INSTALLED},
        {101, BundleInstallStatus::BUNDLE_INSTALLED},
        {102, BundleInstallStatus::BUNDLE_INSTALLED}
    };

    std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME_START);
    SystemAbilityOnDemandReason startReason = CreateStartReason(
        CommonEventSupport::COMMON_EVENT_PACKAGE_INSTALLATION_STARTED, wantMap);

    std::string bundleName;
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    bool result = service.InitializeBundleNameIfQualified(startReason, bundleName);
    EXPECT_TRUE(result);
    EXPECT_EQ(bundleName, TEST_BUNDLE_NAME_START);
    g_useMockBundleMgr = false;
}

HWTEST_F(CompConfigServiceTest, 
    InitializeBundleNameIfQualified_InstallationStartEvent_OneUserInstalling, TestSize.Level1)
{
    g_mockActiveOsAccountIds = {100, 101};
    g_mockQueryActiveOsAccountIdsRet = AccountSA::ERR_OK;
    g_useMockBundleMgr = true;
    g_mockBundleInstallStatusMap = {
        {100, BundleInstallStatus::BUNDLE_INSTALLED},
        {101, BundleInstallStatus::BUNDLE_INSTALLING}
    };

    std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME_START);
    SystemAbilityOnDemandReason startReason = CreateStartReason(
        CommonEventSupport::COMMON_EVENT_PACKAGE_INSTALLATION_STARTED, wantMap);

    std::string bundleName;
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    bool result = service.InitializeBundleNameIfQualified(startReason, bundleName);
    EXPECT_FALSE(result);
    g_useMockBundleMgr = false;
}

HWTEST_F(CompConfigServiceTest, OnIdle_UnloadReason, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    SystemAbilityOnDemandReason idleReason;
    idleReason.SetName("unload");
    idleReason.SetValue("");

    int32_t result = service.OnIdle(idleReason);
    EXPECT_EQ(result, 0);
}

HWTEST_F(CompConfigServiceTest, OnIdle_NonUnloadReason, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    SystemAbilityOnDemandReason idleReason;
    idleReason.SetName("some.other.reason");
    idleReason.SetValue("");

    int32_t result = service.OnIdle(idleReason);
    EXPECT_EQ(result, 0);
}

HWTEST_F(CompConfigServiceTest, OnActive_InstallationCompleteEvent, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    SystemAbilityOnDemandReason activeReason;
    activeReason.SetName(CommonEventSupport::COMMON_EVENT_PACKAGE_ADDED);

    EXPECT_NO_FATAL_FAILURE(service.OnActive(activeReason));
}

HWTEST_F(CompConfigServiceTest, OnStop_WithPackageInstallationSubscriber, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    SystemAbilityOnDemandReason stopReason;
    stopReason.SetName("test.stop");
    stopReason.SetValue("");

    EXPECT_NO_FATAL_FAILURE(service.OnStop(stopReason));
}

HWTEST_F(CompConfigServiceTest, OnStop_NullPackageInstallationSubscriber, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    SystemAbilityOnDemandReason stopReason;
    stopReason.SetName("test.stop");
    stopReason.SetValue("");

    EXPECT_NO_FATAL_FAILURE(service.OnStop(stopReason));
}

HWTEST_F(CompConfigServiceTest, HandleBundleCorrection_Success, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    std::remove(tmpDbPath.c_str());
    service.compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(tmpDbPath.c_str());

    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::AppExecFwk::ApplicationInfo appInfo;
    appInfo.bundleName = "test.bundle";
    appInfo.versionCode = 1;
    appInfo.isSystemApp = true;
    OHOS::CompConfigService::g_mockApplicationInfos.push_back(appInfo);
    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetJsonProfileResult = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetAllJsonProfileResult = OHOS::ERR_OK;
    OHOS::CompConfigDataStorage::g_mockBatchInsertOrUpdateAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;

    EXPECT_NO_FATAL_FAILURE(service.HandleBundleCorrection(service.compConfigStorage_->GetDb()));

    OHOS::CompConfigService::g_useMockBundleMgr = false;
    OHOS::CompConfigService::g_mockApplicationInfos.clear();
}

HWTEST_F(CompConfigServiceTest, IsBootCompleted_True, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    EXPECT_TRUE(service.IsBootCompleted());
}

HWTEST_F(CompConfigServiceTest, IsInstallationComplete_PackageAdded, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    bool result = service.IsInstallationComplete(CommonEventSupport::COMMON_EVENT_PACKAGE_ADDED);
    EXPECT_TRUE(result);
}

HWTEST_F(CompConfigServiceTest, IsInstallationComplete_PackageChanged, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    bool result = service.IsInstallationComplete(CommonEventSupport::COMMON_EVENT_PACKAGE_CHANGED);
    EXPECT_TRUE(result);
}

HWTEST_F(CompConfigServiceTest, IsInstallationComplete_OtherEvent, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    bool result = service.IsInstallationComplete("some.other.event");
    EXPECT_FALSE(result);
}

HWTEST_F(CompConfigServiceTest, CheckUninstallStateChange_CommonEventData_UninstallState, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    EventFwk::CommonEventData data = CreateCommonEventData(TEST_BUNDLE_NAME, 15);

    auto [bmsTypeFlag, isUninstallStateChange] = service.CheckUninstallStateChange(data);
    EXPECT_EQ(bmsTypeFlag, 15);
    EXPECT_TRUE(isUninstallStateChange);
}

HWTEST_F(CompConfigServiceTest, CheckUninstallStateChange_CommonEventData_NonUninstallState, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    EventFwk::CommonEventData data = CreateCommonEventData(TEST_BUNDLE_NAME, 10);

    auto [bmsTypeFlag, isUninstallStateChange] = service.CheckUninstallStateChange(data);
    EXPECT_EQ(bmsTypeFlag, 10);
    EXPECT_FALSE(isUninstallStateChange);
}

HWTEST_F(CompConfigServiceTest, CheckUninstallStateChange_CommonEventData_DefaultType, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    Want want;
    want.SetBundle(TEST_BUNDLE_NAME);
    EventFwk::CommonEventData data(want);

    auto [bmsTypeFlag, isUninstallStateChange] = service.CheckUninstallStateChange(data);
    EXPECT_EQ(bmsTypeFlag, -1);
    EXPECT_FALSE(isUninstallStateChange);
}

HWTEST_F(CompConfigServiceTest, CheckUninstallStateChange_WantMap_UninstallState, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    std::map<std::string, std::string> wantMap = {{"bundleName", TEST_BUNDLE_NAME}, {"type", "15"}};

    auto [bmsTypeFlag, isUninstallStateChange] = service.CheckUninstallStateChange(wantMap);
    EXPECT_EQ(bmsTypeFlag, 15);
    EXPECT_TRUE(isUninstallStateChange);
}

HWTEST_F(CompConfigServiceTest, CheckUninstallStateChange_WantMap_NonUninstallState, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    std::map<std::string, std::string> wantMap = {{"bundleName", TEST_BUNDLE_NAME}, {"type", "10"}};

    auto [bmsTypeFlag, isUninstallStateChange] = service.CheckUninstallStateChange(wantMap);
    EXPECT_EQ(bmsTypeFlag, 10);
    EXPECT_FALSE(isUninstallStateChange);
}

HWTEST_F(CompConfigServiceTest, CheckUninstallStateChange_WantMap_EmptyMap, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    std::map<std::string, std::string> wantMap;

    auto [bmsTypeFlag, isUninstallStateChange] = service.CheckUninstallStateChange(wantMap);
    EXPECT_EQ(bmsTypeFlag, -1);
    EXPECT_FALSE(isUninstallStateChange);
}

HWTEST_F(CompConfigServiceTest, CheckUninstallStateChange_WantMap_TypeNotFound, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    std::map<std::string, std::string> wantMap = {{"bundleName", TEST_BUNDLE_NAME}};

    auto [bmsTypeFlag, isUninstallStateChange] = service.CheckUninstallStateChange(wantMap);
    EXPECT_EQ(bmsTypeFlag, -1);
    EXPECT_FALSE(isUninstallStateChange);
}

HWTEST_F(CompConfigServiceTest, CheckUninstallStateChange_WantMap_InvalidTypeString, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    std::map<std::string, std::string> wantMap = {{"bundleName", TEST_BUNDLE_NAME}, {"type", "invalid"}};

    auto [bmsTypeFlag, isUninstallStateChange] = service.CheckUninstallStateChange(wantMap);
    EXPECT_EQ(bmsTypeFlag, -1);
    EXPECT_FALSE(isUninstallStateChange);
}

HWTEST_F(CompConfigServiceTest, RefreshDatabase_Normal, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(
        ":memory:");
    EXPECT_NO_FATAL_FAILURE(service.RefreshDatabase());
}

HWTEST_F(CompConfigServiceTest, SubscribeCommonEventService_AddSystemAbilityListenerFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    EXPECT_NO_FATAL_FAILURE(service.SubscribeCommonEventService());
}

HWTEST_F(CompConfigServiceTest, SubScribeInstallationCompletionEvents_SubscribeSuccess, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    EXPECT_NO_FATAL_FAILURE(service.SubScribeInstallationCompletionEvents());
}

HWTEST_F(CompConfigServiceTest, SubScribeBundleScanFinishCompletionEvents_SubscribeSuccess, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    std::remove(tmpDbPath.c_str());
    service.compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(tmpDbPath.c_str());
    EXPECT_NO_FATAL_FAILURE(service.SubScribeBundleScanFinishCompletionEvents());
}

// Cover branch: MDC_LOGE_REPORT("Package installation-related events subscription
// failed, resultCode=%{public}d", resultCode)
HWTEST_F(CompConfigServiceTest, SubScribeInstallationCompletionEvents_SubscribeFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    std::remove(tmpDbPath.c_str());
    service.compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(tmpDbPath.c_str());
    OHOS::CompConfigService::g_useMockCommonEventManager = true;
    OHOS::EventFwk::g_mockNewSubscribeCommonEventResult = false;
    EXPECT_NO_FATAL_FAILURE(service.SubScribeInstallationCompletionEvents());
    OHOS::EventFwk::g_mockNewSubscribeCommonEventResult = true;
    OHOS::CompConfigService::g_useMockCommonEventManager = false;
}

// Cover branch: MDC_LOGE_REPORT("Package bundle-scan-related events subscription failed,
// resultCode=%{public}d", resultCode)
HWTEST_F(CompConfigServiceTest, SubScribeBundleScanFinishCompletionEvents_SubscribeFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    std::remove(tmpDbPath.c_str());
    service.compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(tmpDbPath.c_str());
    OHOS::CompConfigService::g_useMockCommonEventManager = true;
    OHOS::EventFwk::g_mockNewSubscribeCommonEventResult = false;
    EXPECT_NO_FATAL_FAILURE(service.SubScribeBundleScanFinishCompletionEvents());
    OHOS::EventFwk::g_mockNewSubscribeCommonEventResult = true;
    OHOS::CompConfigService::g_useMockCommonEventManager = false;
}

HWTEST_F(CompConfigServiceTest, SubScribeDatashareReadyEvents_SubscribeSuccess, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    std::remove(tmpDbPath.c_str());
    service.compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(tmpDbPath.c_str());
    EXPECT_NO_FATAL_FAILURE(service.SubScribeDatashareReadyEvents());
}

HWTEST_F(CompConfigServiceTest, SubScribeBootCompletedEvents_SubscribeSuccess, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    std::remove(tmpDbPath.c_str());
    service.compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(tmpDbPath.c_str());
    EXPECT_NO_FATAL_FAILURE(service.SubScribeBootCompletedEvents());
}

HWTEST_F(CompConfigServiceTest, OnAddSystemAbility_BothNotReady, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.eventServiceReady_ = false;
    service.bundleMgrReady_ = false;

    EXPECT_NO_FATAL_FAILURE(service.OnAddSystemAbility(OHOS::COMMON_EVENT_SERVICE_ID, ""));
}

HWTEST_F(CompConfigServiceTest, OnAddSystemAbility_OnlyCommonEventServiceReady, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.eventServiceReady_ = true;
    service.bundleMgrReady_ = false;

    EXPECT_NO_FATAL_FAILURE(service.OnAddSystemAbility(OHOS::COMMON_EVENT_SERVICE_ID, ""));
}

HWTEST_F(CompConfigServiceTest, OnAddSystemAbility_OnlyBundleMgrReady, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.eventServiceReady_ = false;
    service.bundleMgrReady_ = true;

    EXPECT_NO_FATAL_FAILURE(service.OnAddSystemAbility(OHOS::BUNDLE_MGR_SERVICE_SYS_ABILITY_ID, ""));
}

HWTEST_F(CompConfigServiceTest, OnAddSystemAbility_BothReadyButAlreadyExecuted, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.eventServiceReady_ = true;
    service.bundleMgrReady_ = true;
    service.mainProcedureAlreadyExecuted_ = true;

    EXPECT_NO_FATAL_FAILURE(service.OnAddSystemAbility(OHOS::BUNDLE_MGR_SERVICE_SYS_ABILITY_ID, ""));
}

HWTEST_F(CompConfigServiceTest, UpdateSingleBundleAsync_Normal, TestSize.Level1)
{
    MDC_LOGI("UpdateSingleBundleAsync_Normal Step 1");
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    MDC_LOGI("UpdateSingleBundleAsync_Normal Step 2");
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();
    ASSERT_TRUE(service.eventHandler_ != nullptr);

    MDC_LOGI("UpdateSingleBundleAsync_Normal Step 2.1");
    service.eventHandler_->PostTask1();

    MDC_LOGI("UpdateSingleBundleAsync_Normal Step 3");
    EXPECT_NO_FATAL_FAILURE(service.UpdateSingleBundleAsync(TEST_BUNDLE_NAME, "test_event"));
    MDC_LOGI("UpdateSingleBundleAsync_Normal Step 4");
}

HWTEST_F(CompConfigServiceTest, UnloadSelf_Normal, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    EXPECT_NO_FATAL_FAILURE(service.UnloadSelf());
}

HWTEST_F(CompConfigServiceTest, RefreshUnloadTimerAsync_Normal, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();
    ASSERT_TRUE(service.eventHandler_ != nullptr);

    EXPECT_NO_FATAL_FAILURE(service.RefreshUnloadTimerAsync());
}

HWTEST_F(CompConfigServiceTest, PublishCompConfigServiceReadyEventsIfShould_NotReady, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.datashareReady_ = false;
    service.databaseReady_ = true;

    EXPECT_NO_FATAL_FAILURE(service.PublishCompConfigServiceReadyEventsIfShould());
}

HWTEST_F(CompConfigServiceTest, PublishCompConfigServiceReadyEventsIfShould_OnlyDataShareReady, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.datashareReady_ = true;
    service.databaseReady_ = false;

    EXPECT_NO_FATAL_FAILURE(service.PublishCompConfigServiceReadyEventsIfShould());
}

HWTEST_F(CompConfigServiceTest, PublishCompConfigServiceReadyEventsIfShould_ServiceAlreadyReady, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.datashareReady_ = true;
    service.databaseReady_ = true;
    service.serviceReady_ = true;

    EXPECT_NO_FATAL_FAILURE(service.PublishCompConfigServiceReadyEventsIfShould());
}

HWTEST_F(CompConfigServiceTest, PublishCompConfigServiceReadyEventsIfShould_Timeout, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.datashareReady_ = true;
    service.databaseReady_ = true;
    service.serviceReady_ = false;

    EXPECT_NO_FATAL_FAILURE(service.PublishCompConfigServiceReadyEventsIfShould(true));
    service.unloadTimer_.Shutdown(); // Must shut down the timer to prevent std::terminate during destruction.
}

HWTEST_F(CompConfigServiceTest, InitCompConfigStorageAsync_NullEventHandler, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.eventHandler_ = nullptr;

    EXPECT_NO_FATAL_FAILURE(service.InitCompConfigStorageAsync());
}

HWTEST_F(CompConfigServiceTest, InitConfigMetaHelperAsync_NullEventHandler, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.eventHandler_ = nullptr;

    EXPECT_NO_FATAL_FAILURE(service.InitConfigMetaHelperAsync());
}

HWTEST_F(CompConfigServiceTest, HandleSystemConfigUpdate_EmptyJsonPath, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    std::shared_ptr<sqlite3> db(rawDb, sqlite3_close);

    EXPECT_NO_FATAL_FAILURE(service.HandleSystemConfigUpdate(
        ::ROM_UPDATE, "", db));
}

HWTEST_F(CompConfigServiceTest, ProcessSpwanedPreBootIfNeed_NotSpwanedPreBoot, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.spawnedPreBoot = false;

    EXPECT_NO_FATAL_FAILURE(service.ProcessSpwanedPreBootIfNeed());
}

HWTEST_F(CompConfigServiceTest, InitEventHandler_Normal, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    bool result = service.InitEventHandler();
    EXPECT_TRUE(result);
}

HWTEST_F(CompConfigServiceTest, SubscribeCommonEventService_AddSystemAbilityListenerSuccess, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    EXPECT_NO_FATAL_FAILURE(service.SubscribeCommonEventService());
}

HWTEST_F(CompConfigServiceTest, OnAddSystemAbility_BothReady_NormalExecution, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.eventServiceReady_ = true;
    service.bundleMgrReady_ = true;
    service.mainProcedureAlreadyExecuted_ = false;
    service.spawnedPreBoot = false;
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();

    EXPECT_NO_FATAL_FAILURE(service.OnAddSystemAbility(OHOS::BUNDLE_MGR_SERVICE_SYS_ABILITY_ID, ""));
}

HWTEST_F(CompConfigServiceTest, OnAddSystemAbility_SpawnedPreBoot_DBNotCorrupted, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.eventServiceReady_ = true;
    service.bundleMgrReady_ = true;
    service.mainProcedureAlreadyExecuted_ = false;
    service.spawnedPreBoot = true;
    service.dbCorrupted_ = false;
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();

    EXPECT_NO_FATAL_FAILURE(service.OnAddSystemAbility(OHOS::BUNDLE_MGR_SERVICE_SYS_ABILITY_ID, ""));
}

HWTEST_F(CompConfigServiceTest, OnAddSystemAbility_SpawnedPreBoot_DBCorrupted, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.eventServiceReady_ = true;
    service.bundleMgrReady_ = true;
    service.mainProcedureAlreadyExecuted_ = false;
    service.spawnedPreBoot = true;
    service.dbCorrupted_ = true;
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();

    EXPECT_NO_FATAL_FAILURE(service.OnAddSystemAbility(OHOS::BUNDLE_MGR_SERVICE_SYS_ABILITY_ID, ""));
}

HWTEST_F(CompConfigServiceTest, OnAddSystemAbility_NullEventHandler, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.eventServiceReady_ = true;
    service.bundleMgrReady_ = true;
    service.mainProcedureAlreadyExecuted_ = false;
    service.spawnedPreBoot = true;
    service.dbCorrupted_ = false;
    service.eventHandler_ = nullptr;

    EXPECT_NO_FATAL_FAILURE(service.OnAddSystemAbility(OHOS::BUNDLE_MGR_SERVICE_SYS_ABILITY_ID, ""));
}

HWTEST_F(CompConfigServiceTest, ProcessSpwanedPreBootIfNeed_SpawnedPreBoot_OsAccountQueryFailed, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    std::remove(tmpDbPath.c_str());
    service.compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(tmpDbPath.c_str());
    service.spawnedPreBoot = true;
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();
    g_mockQueryOsAccountByIdRet = AccountSA::ERR_OS_ACCOUNT_SERVICE_EXCEPTION;
    g_mockOsAccountInfo = AccountSA::OsAccountInfo();

    EXPECT_NO_FATAL_FAILURE(service.ProcessSpwanedPreBootIfNeed());
}

HWTEST_F(CompConfigServiceTest, ProcessSpwanedPreBootIfNeed_SpawnedPreBoot_FirstLogin, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    std::remove(tmpDbPath.c_str());
    service.compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(tmpDbPath.c_str());
    service.compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:");
    service.spawnedPreBoot = true;
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();
    g_mockQueryOsAccountByIdRet = AccountSA::ERR_OK;
    AccountSA::OsAccountInfo osAccountInfo;
    osAccountInfo.SetCreateTime(0);
    g_mockOsAccountInfo = osAccountInfo;

    EXPECT_NO_FATAL_FAILURE(service.ProcessSpwanedPreBootIfNeed());
}

HWTEST_F(CompConfigServiceTest, ProcessSpwanedPreBootIfNeed_SpawnedPreBoot_NotFirstLogin, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    service.compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:");
    service.spawnedPreBoot = true;
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();
    g_mockQueryOsAccountByIdRet = AccountSA::ERR_OK;
    auto now = std::chrono::system_clock::now();
    int64_t timestamp = static_cast<int64_t>(
        std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count());
    AccountSA::OsAccountInfo osAccountInfo;
    osAccountInfo.SetCreateTime(timestamp - 60);
    g_mockOsAccountInfo = osAccountInfo;

    EXPECT_NO_FATAL_FAILURE(service.ProcessSpwanedPreBootIfNeed());
}

HWTEST_F(CompConfigServiceTest, OnStop_WithAllSubscribers, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();

    EXPECT_NO_FATAL_FAILURE(service.OnStop(OHOS::SystemAbilityOnDemandReason()));
}

HWTEST_F(CompConfigServiceTest, OnStop_WithBundleScanFinishSubscriber, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();

    EXPECT_NO_FATAL_FAILURE(service.OnStop(OHOS::SystemAbilityOnDemandReason()));
}

HWTEST_F(CompConfigServiceTest, OnStop_WithDatashareReadySubscriber, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();

    EXPECT_NO_FATAL_FAILURE(service.OnStop(OHOS::SystemAbilityOnDemandReason()));
}

HWTEST_F(CompConfigServiceTest, OnStop_WithBootCompletedSubscriber, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();

    EXPECT_NO_FATAL_FAILURE(service.OnStop(OHOS::SystemAbilityOnDemandReason()));
}

HWTEST_F(CompConfigServiceTest,
    PublishCompConfigServiceReadyEventsIfShould_NonTimeout_SetParameterFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.datashareReady_ = true;
    service.databaseReady_ = true;
    service.serviceReady_ = false;
    OHOS::system::g_mockSetParameterResult = false;

    EXPECT_NO_FATAL_FAILURE(service.PublishCompConfigServiceReadyEventsIfShould(false));
    service.unloadTimer_.Shutdown();
}

HWTEST_F(CompConfigServiceTest,
    PublishCompConfigServiceReadyEventsIfShould_NonTimeout_SetParameterSuccess, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.datashareReady_ = true;
    service.databaseReady_ = true;
    service.serviceReady_ = false;
    OHOS::system::g_mockSetParameterResult = true;
    g_mockPublishCommonEventResult = true;

    EXPECT_NO_FATAL_FAILURE(service.PublishCompConfigServiceReadyEventsIfShould(false));
    service.unloadTimer_.Shutdown();
}

HWTEST_F(CompConfigServiceTest,
    PublishCompConfigServiceReadyEventsIfShould_NonTimeout_PublishEventFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service.datashareReady_ = true;
    service.databaseReady_ = true;
    service.serviceReady_ = false;
    OHOS::system::g_mockSetParameterResult = true;
    g_mockPublishCommonEventResult = false;

    EXPECT_NO_FATAL_FAILURE(service.PublishCompConfigServiceReadyEventsIfShould(false));
    service.unloadTimer_.Shutdown();
}

HWTEST_F(CompConfigServiceTest, IsBootCompleted_ParameterNotFound, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    OHOS::system::g_useMockSystemParameter = true;
    OHOS::system::g_mockGetParameterValue = "getParamFail";

    EXPECT_FALSE(service.IsBootCompleted());

    OHOS::system::g_useMockSystemParameter = false;
}

HWTEST_F(CompConfigServiceTest, IsBootCompleted_ParameterFalse, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    OHOS::system::g_useMockSystemParameter = true;
    OHOS::system::g_mockGetParameterValue = "false";

    EXPECT_FALSE(service.IsBootCompleted());

    OHOS::system::g_useMockSystemParameter = false;
}

HWTEST_F(CompConfigServiceTest, IsBootCompleted_ParameterTrue, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    OHOS::system::g_useMockSystemParameter = true;
    OHOS::system::g_mockGetParameterValue = "true";

    EXPECT_TRUE(service.IsBootCompleted());

    OHOS::system::g_useMockSystemParameter = false;
}

HWTEST_F(CompConfigServiceTest, PerformBundleCorrection_LoadStoredAppVersionsFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    std::shared_ptr<sqlite3> db(rawDb, sqlite3_close);

    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::AppExecFwk::ApplicationInfo appInfo;
    appInfo.bundleName = "test.bundle";
    appInfo.versionCode = 1;
    appInfo.isSystemApp = true;
    OHOS::CompConfigService::g_mockApplicationInfos.push_back(appInfo);
    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetJsonProfileResult = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetAllJsonProfileResult = OHOS::ERR_OK;
    OHOS::CompConfigDataStorage::g_mockBatchInsertOrUpdateAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;

    OHOS::CompConfigDataStorage::g_mockGetAllAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::DB_ERROR;

    EXPECT_NO_FATAL_FAILURE(service.HandleBundleCorrection(db));

    OHOS::CompConfigService::g_useMockBundleMgr = false;
    OHOS::CompConfigService::g_mockApplicationInfos.clear();
    OHOS::CompConfigDataStorage::g_mockGetAllAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
}

HWTEST_F(CompConfigServiceTest, LoadCurrentBundleInfo_BuildDeveloperConfigFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    std::shared_ptr<sqlite3> db(rawDb, sqlite3_close);

    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::AppExecFwk::ApplicationInfo appInfo;
    appInfo.bundleName = "test.bundle";
    appInfo.versionCode = 1;
    appInfo.isSystemApp = true;
    OHOS::CompConfigService::g_mockApplicationInfos.push_back(appInfo);
    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetJsonProfileResult = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetAllJsonProfileResult = -1;

    EXPECT_NO_FATAL_FAILURE(service.HandleBundleCorrection(db));

    OHOS::CompConfigService::g_useMockBundleMgr = false;
    OHOS::CompConfigService::g_mockApplicationInfos.clear();
    OHOS::CompConfigService::g_mockGetAllJsonProfileResult = OHOS::ERR_OK;
}

HWTEST_F(CompConfigServiceTest, HandleDeleteList_BeginTransactionFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    std::shared_ptr<sqlite3> db(rawDb, sqlite3_close);

    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::AppExecFwk::ApplicationInfo appInfo;
    appInfo.bundleName = "test.bundle.current";
    appInfo.versionCode = 1;
    appInfo.isSystemApp = true;
    OHOS::CompConfigService::g_mockApplicationInfos.push_back(appInfo);
    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetJsonProfileResult = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetAllJsonProfileResult = OHOS::ERR_OK;
    OHOS::CompConfigDataStorage::g_mockBatchInsertOrUpdateAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;

    OHOS::CompConfigDataStorage::AppVersionData storedVersion;
    storedVersion.bundle_name = "test.bundle.stored";
    storedVersion.version_code = 1;
    storedVersion.has_profile_override = false;
    OHOS::CompConfigDataStorage::g_mockAppVersionData.push_back(storedVersion);
    OHOS::CompConfigDataStorage::g_mockGetAllAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;

    OHOS::CompConfigDataStorage::g_mockBeginTransactionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::DB_ERROR;

    EXPECT_NO_FATAL_FAILURE(service.HandleBundleCorrection(db));

    OHOS::CompConfigService::g_useMockBundleMgr = false;
    OHOS::CompConfigService::g_mockApplicationInfos.clear();
    OHOS::CompConfigDataStorage::g_mockAppVersionData.clear();
    OHOS::CompConfigDataStorage::g_mockBeginTransactionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
}

HWTEST_F(CompConfigServiceTest, HandleDeleteList_BatchDeleteAppVersionFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    std::shared_ptr<sqlite3> db(rawDb, sqlite3_close);

    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::AppExecFwk::ApplicationInfo appInfo;
    appInfo.bundleName = "test.bundle.current";
    appInfo.versionCode = 1;
    appInfo.isSystemApp = true;
    OHOS::CompConfigService::g_mockApplicationInfos.push_back(appInfo);
    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetJsonProfileResult = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetAllJsonProfileResult = OHOS::ERR_OK;
    OHOS::CompConfigDataStorage::g_mockBatchInsertOrUpdateAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;

    OHOS::CompConfigDataStorage::AppVersionData storedVersion;
    storedVersion.bundle_name = "test.bundle.stored";
    storedVersion.version_code = 1;
    storedVersion.has_profile_override = false;
    OHOS::CompConfigDataStorage::g_mockAppVersionData.push_back(storedVersion);
    OHOS::CompConfigDataStorage::g_mockGetAllAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;

    OHOS::CompConfigDataStorage::g_mockBeginTransactionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
    OHOS::CompConfigDataStorage::g_mockBatchDeleteAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::DB_ERROR;

    EXPECT_NO_FATAL_FAILURE(service.HandleBundleCorrection(db));

    OHOS::CompConfigService::g_useMockBundleMgr = false;
    OHOS::CompConfigService::g_mockApplicationInfos.clear();
    OHOS::CompConfigDataStorage::g_mockAppVersionData.clear();
    OHOS::CompConfigDataStorage::g_mockBatchDeleteAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
}

HWTEST_F(CompConfigServiceTest, HandleDeleteList_BatchDeleteProcessedConfigFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    std::shared_ptr<sqlite3> db(rawDb, sqlite3_close);

    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::AppExecFwk::ApplicationInfo appInfo;
    appInfo.bundleName = "test.bundle.current";
    appInfo.versionCode = 1;
    appInfo.isSystemApp = true;
    OHOS::CompConfigService::g_mockApplicationInfos.push_back(appInfo);
    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetJsonProfileResult = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetAllJsonProfileResult = OHOS::ERR_OK;
    OHOS::CompConfigDataStorage::g_mockBatchInsertOrUpdateAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;

    OHOS::CompConfigDataStorage::AppVersionData storedVersion;
    storedVersion.bundle_name = "test.bundle.stored";
    storedVersion.version_code = 1;
    storedVersion.has_profile_override = false;
    OHOS::CompConfigDataStorage::g_mockAppVersionData.push_back(storedVersion);
    OHOS::CompConfigDataStorage::g_mockGetAllAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;

    OHOS::CompConfigDataStorage::g_mockBeginTransactionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
    OHOS::CompConfigDataStorage::g_mockBatchDeleteAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
    OHOS::CompConfigDataStorage::g_mockBatchDeleteProcessedConfigResult =
        OHOS::CompConfigService::CompConfigServiceStatus::DB_ERROR;

    EXPECT_NO_FATAL_FAILURE(service.HandleBundleCorrection(db));

    OHOS::CompConfigService::g_useMockBundleMgr = false;
    OHOS::CompConfigService::g_mockApplicationInfos.clear();
    OHOS::CompConfigDataStorage::g_mockAppVersionData.clear();
    OHOS::CompConfigDataStorage::g_mockBatchDeleteProcessedConfigResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
}

HWTEST_F(CompConfigServiceTest, HandleDeleteList_CommitTransactionFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    std::shared_ptr<sqlite3> db(rawDb, sqlite3_close);

    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::AppExecFwk::ApplicationInfo appInfo;
    appInfo.bundleName = "test.bundle.current";
    appInfo.versionCode = 1;
    appInfo.isSystemApp = true;
    OHOS::CompConfigService::g_mockApplicationInfos.push_back(appInfo);
    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetJsonProfileResult = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetAllJsonProfileResult = OHOS::ERR_OK;
    OHOS::CompConfigDataStorage::g_mockBatchInsertOrUpdateAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;

    OHOS::CompConfigDataStorage::AppVersionData storedVersion;
    storedVersion.bundle_name = "test.bundle.stored";
    storedVersion.version_code = 1;
    storedVersion.has_profile_override = false;
    OHOS::CompConfigDataStorage::g_mockAppVersionData.push_back(storedVersion);
    OHOS::CompConfigDataStorage::g_mockGetAllAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;

    OHOS::CompConfigDataStorage::g_mockBeginTransactionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
    OHOS::CompConfigDataStorage::g_mockBatchDeleteAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
    OHOS::CompConfigDataStorage::g_mockBatchDeleteProcessedConfigResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
    OHOS::CompConfigDataStorage::g_mockCommitTransactionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::DB_ERROR;

    EXPECT_NO_FATAL_FAILURE(service.HandleBundleCorrection(db));

    OHOS::CompConfigService::g_useMockBundleMgr = false;
    OHOS::CompConfigService::g_mockApplicationInfos.clear();
    OHOS::CompConfigDataStorage::g_mockAppVersionData.clear();
    OHOS::CompConfigDataStorage::g_mockCommitTransactionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
}

// Cover branch: MDC_LOGE_REPORT("Failed because failing to initialize a database connection")
HWTEST_F(CompConfigServiceTest, RefreshDatabase_NullDb, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    service.compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(
        "/nonexistent/invalid/path/to/db");
    OHOS::CompConfigService::g_mockUpdateType = NO_UPDATE;
    ASSERT_FALSE(service.compConfigStorage_->IsConstructionSuccessful());
    EXPECT_NO_FATAL_FAILURE(service.RefreshDatabase());
}

// Cover branch: if ((updateType == ROM_UPDATE || updateType == CLOUD_UPDATE))
HWTEST_F(CompConfigServiceTest, RefreshDatabase_ROM_UPDATE, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    std::remove(tmpDbPath.c_str());
    service.compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(tmpDbPath.c_str());
    OHOS::CompConfigService::g_mockUpdateType = ROM_UPDATE;
    OHOS::CompConfigService::g_mockJsonPath = "/test/path/to/json";
    service.compConfigStorage_->isConstructionSuccessful_ = true;
    bool dbReady = service.compConfigStorage_->GetDb() == nullptr;
    MDC_LOGI("compConfigStorage_->GetDb: %s", CompConfigCommon::BoolToString(dbReady));
    EXPECT_NO_FATAL_FAILURE(service.RefreshDatabase());
    OHOS::CompConfigService::g_mockUpdateType = NO_UPDATE;
    OHOS::CompConfigService::g_mockJsonPath = "";
}

// Cover branch: if ((updateType == ROM_UPDATE || updateType == CLOUD_UPDATE))
HWTEST_F(CompConfigServiceTest, RefreshDatabase_CLOUD_UPDATE, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    std::remove(tmpDbPath.c_str());
    service.compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(tmpDbPath.c_str());
    OHOS::CompConfigService::g_mockUpdateType = CLOUD_UPDATE;
    OHOS::CompConfigService::g_mockJsonPath = "/test/path/to/json";
    service.compConfigStorage_->isConstructionSuccessful_ = true;
    EXPECT_NO_FATAL_FAILURE(service.RefreshDatabase());
    OHOS::CompConfigService::g_mockUpdateType = NO_UPDATE;
    OHOS::CompConfigService::g_mockJsonPath = "";
}

// Cover branch: else if (dbCorrupted_)
HWTEST_F(CompConfigServiceTest, RefreshDatabase_DbCorrupted, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    service.compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(
        ":memory:");
    service.dbCorrupted_ = true;
    OHOS::CompConfigService::g_mockUpdateType = NO_UPDATE;
    EXPECT_NO_FATAL_FAILURE(service.RefreshDatabase());
}

// Cover branch: MDC_LOGE_REPORT("CompConfigService::Bundle correction failed with error: %{public}d", ...)
HWTEST_F(CompConfigServiceTest, HandleBundleCorrection_Fails, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    std::shared_ptr<sqlite3> db(rawDb, sqlite3_close);
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::AppExecFwk::ApplicationInfo appInfo;
    appInfo.bundleName = "test.bundle";
    appInfo.versionCode = 1;
    appInfo.isSystemApp = true;
    OHOS::CompConfigService::g_mockApplicationInfos.push_back(appInfo);
    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetJsonProfileResult = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetAllJsonProfileResult = OHOS::ERR_OK;
    OHOS::CompConfigDataStorage::g_mockBatchInsertOrUpdateAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
    OHOS::CompConfigDataStorage::g_mockGetAllAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::DB_ERROR;
    EXPECT_NO_FATAL_FAILURE(service.HandleBundleCorrection(db));
    OHOS::CompConfigService::g_useMockBundleMgr = false;
    OHOS::CompConfigService::g_mockApplicationInfos.clear();
    OHOS::CompConfigDataStorage::g_mockGetAllAppVersionResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
}

// Cover branch: if (!IsInstallationComplete(activeReason.GetName())) { RefreshUnloadTimerAsync(); }
HWTEST_F(CompConfigServiceTest, OnActive_NonInstallationComplete, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();
    ASSERT_TRUE(service.eventHandler_ != nullptr);
    OHOS::AppExecFwk::EventHandler::SetRunSync(true);
    SystemAbilityOnDemandReason activeReason;
    activeReason.SetName("some.other.event");
    EXPECT_NO_FATAL_FAILURE(service.OnActive(activeReason));
    OHOS::AppExecFwk::EventHandler::SetRunSync(false);
    service.unloadTimer_.Shutdown();
}

namespace {
std::shared_ptr<OHOS::EventFwk::CommonEventSubscriber> CreateTestSubscriber()
{
    OHOS::EventFwk::MatchingSkills matchingSkills;
    matchingSkills.AddEvent("test.event");
    OHOS::EventFwk::CommonEventSubscribeInfo subscribeInfo(matchingSkills);
    auto callback = [](const OHOS::EventFwk::CommonEventData&) {};
    return std::make_shared<OHOS::CompConfigService::CompConfigService::PackageInstallationSubscriber>(
        subscribeInfo, callback);
}
}

// Cover branch: MDC_LOGI("Package installation-related events unsubscription successful")
HWTEST_F(CompConfigServiceTest, OnStop_PackageInstallationUnsubscriptionSuccess, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();
    service.packageInstallationSubscriber_ = CreateTestSubscriber();
    OHOS::CompConfigService::g_useMockCommonEventManager = true;
    OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult = true;
    EXPECT_NO_FATAL_FAILURE(service.OnStop(OHOS::SystemAbilityOnDemandReason()));
    OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult = true;
    OHOS::CompConfigService::g_useMockCommonEventManager = false;
}

// Cover branch: MDC_LOGW("Package installation-related events unsubscription failed,
// resultCode=%{public}d", resultCode)
HWTEST_F(CompConfigServiceTest, OnStop_PackageInstallationUnsubscriptionFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();
    service.packageInstallationSubscriber_ = CreateTestSubscriber();
    OHOS::CompConfigService::g_useMockCommonEventManager = true;
    OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult = false;
    EXPECT_NO_FATAL_FAILURE(service.OnStop(OHOS::SystemAbilityOnDemandReason()));
    OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult = true;
    OHOS::CompConfigService::g_useMockCommonEventManager = false;
}

// Cover branch: MDC_LOGI("Bundle scan finish events unsubscription successful")
HWTEST_F(CompConfigServiceTest, OnStop_BundleScanFinishUnsubscriptionSuccess, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();
    service.bundleScanFinishSubscriber_ = CreateTestSubscriber();
    OHOS::CompConfigService::g_useMockCommonEventManager = true;
    OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult = true;
    EXPECT_NO_FATAL_FAILURE(service.OnStop(OHOS::SystemAbilityOnDemandReason()));
    OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult = true;
    OHOS::CompConfigService::g_useMockCommonEventManager = false;
}

// Cover branch: MDC_LOGW("Bundle scan finish events unsubscription failed, resultCode=%{public}d", resultCode)
HWTEST_F(CompConfigServiceTest, OnStop_BundleScanFinishUnsubscriptionFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();
    service.bundleScanFinishSubscriber_ = CreateTestSubscriber();
    OHOS::CompConfigService::g_useMockCommonEventManager = true;
    OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult = false;
    EXPECT_NO_FATAL_FAILURE(service.OnStop(OHOS::SystemAbilityOnDemandReason()));
    OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult = true;
    OHOS::CompConfigService::g_useMockCommonEventManager = false;
}

// Cover branch: MDC_LOGI("Datashare ready events unsubscription successful")
HWTEST_F(CompConfigServiceTest, OnStop_DatashareReadyUnsubscriptionSuccess, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();
    service.datashareReadySubscriber_ = CreateTestSubscriber();
    OHOS::CompConfigService::g_useMockCommonEventManager = true;
    OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult = true;
    EXPECT_NO_FATAL_FAILURE(service.OnStop(OHOS::SystemAbilityOnDemandReason()));
    OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult = true;
    OHOS::CompConfigService::g_useMockCommonEventManager = false;
}

// Cover branch: MDC_LOGW("Datashare ready events unsubscription failed, resultCode=%{public}d", resultCode)
HWTEST_F(CompConfigServiceTest, OnStop_DatashareReadyUnsubscriptionFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();
    service.datashareReadySubscriber_ = CreateTestSubscriber();
    OHOS::CompConfigService::g_useMockCommonEventManager = true;
    OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult = false;
    EXPECT_NO_FATAL_FAILURE(service.OnStop(OHOS::SystemAbilityOnDemandReason()));
    OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult = true;
    OHOS::CompConfigService::g_useMockCommonEventManager = false;
}

// Cover branch: MDC_LOGI("BootCompleted events unsubscription successful")
HWTEST_F(CompConfigServiceTest, OnStop_BootCompletedUnsubscriptionSuccess, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();
    service.bootCompletedSubscriber_ = CreateTestSubscriber();
    OHOS::CompConfigService::g_useMockCommonEventManager = true;
    OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult = true;
    EXPECT_NO_FATAL_FAILURE(service.OnStop(OHOS::SystemAbilityOnDemandReason()));
    OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult = true;
    OHOS::CompConfigService::g_useMockCommonEventManager = false;
}

// Cover branch: MDC_LOGW("BootCompleted events unsubscription failed, resultCode=%{public}d", resultCode)
HWTEST_F(CompConfigServiceTest, OnStop_BootCompletedUnsubscriptionFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();
    service.bootCompletedSubscriber_ = CreateTestSubscriber();
    OHOS::CompConfigService::g_useMockCommonEventManager = true;
    OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult = false;
    EXPECT_NO_FATAL_FAILURE(service.OnStop(OHOS::SystemAbilityOnDemandReason()));
    OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult = true;
    OHOS::CompConfigService::g_useMockCommonEventManager = false;
}

// Cover branch: MDC_LOGE_REPORT("Datashare ready events subscription failed, resultCode=%{public}d", resultCode)
HWTEST_F(CompConfigServiceTest, SubScribeDatashareReadyEvents_SubscribeFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    OHOS::CompConfigService::g_useMockCommonEventManager = true;
    OHOS::EventFwk::g_mockNewSubscribeCommonEventResult = false;
    // If serviceReady_ is false, when OnAddSystemAbility_InitializeBundleNameIfQualified
    // is triggered, PublishCompConfigServiceReadyEventsIfShould() in SubScribeDatashareReadyEvents()
    // will crash under pr compilation parameters
    // The crash may happen because the destruction of Timer and CommonEventManager conflicts
    // Even though EventHandler is already replaced by mock methods which cause it to run synchronously,
    // a crash can still occur
    // And in some cases, it even produced a [Reason:Signal:SIGILL(ILL_ILLOPN)@000000000000000000] crash
    service.serviceReady_ = true;
    OHOS::AppExecFwk::EventHandler::SetRunSync(true);
    EXPECT_NO_FATAL_FAILURE(service.SubScribeDatashareReadyEvents());
    OHOS::AppExecFwk::EventHandler::SetRunSync(false);
    OHOS::EventFwk::g_mockNewSubscribeCommonEventResult = true;
    OHOS::CompConfigService::g_useMockCommonEventManager = false;
    service.unloadTimer_.Shutdown();
    service.serviceReady_ = false;
}

// Cover branch: MDC_LOGE_REPORT("BootCompleted events subscription failed, resultCode=%{public}d", resultCode)
HWTEST_F(CompConfigServiceTest, SubScribeBootCompletedEvents_SubscribeFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    OHOS::CompConfigService::g_useMockCommonEventManager = true;
    OHOS::EventFwk::g_mockNewSubscribeCommonEventResult = false;
    EXPECT_NO_FATAL_FAILURE(service.SubScribeBootCompletedEvents());
    OHOS::EventFwk::g_mockNewSubscribeCommonEventResult = true;
    OHOS::CompConfigService::g_useMockCommonEventManager = false;
}

// Cover branch: if (InitializeBundleNameIfQualified(startReason_, bundleName)) {
HWTEST_F(CompConfigServiceTest, OnAddSystemAbility_InitializeBundleNameIfQualified, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    service.eventServiceReady_ = true;
    service.bundleMgrReady_ = true;
    service.mainProcedureAlreadyExecuted_ = false;
    service.spawnedPreBoot = false;
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();
    ASSERT_TRUE(service.eventHandler_ != nullptr);
    OHOS::AppExecFwk::EventHandler::SetRunSync(true);
    std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME);
    service.startReason_ = CreateStartReason(
        CommonEventSupport::COMMON_EVENT_PACKAGE_ADDED, wantMap);
    service.diagInfoPtrFromOnStart_ = std::make_shared<OHOS::CompConfigCommon::DiagBaseInfo>(
        OHOS::CompConfigCommon::DiagBaseInfo{service.startReason_.GetName(), "", ""});
    g_mockActiveOsAccountIds = {100};
    g_mockQueryActiveOsAccountIdsRet = AccountSA::ERR_OK;
    g_useMockBundleMgr = true;
    g_mockBundleInstallStatusMap = {{100, BundleInstallStatus::BUNDLE_INSTALLED}};
    EXPECT_NO_FATAL_FAILURE(service.OnAddSystemAbility(OHOS::BUNDLE_MGR_SERVICE_SYS_ABILITY_ID, ""));
    g_useMockBundleMgr = false;
    g_mockBundleInstallStatusMap.clear();
    OHOS::AppExecFwk::EventHandler::SetRunSync(false);
    service.unloadTimer_.Shutdown();
}

// Cover branch: MDC_LOGE_REPORT("Failed due to failing to get samgrProxy")
HWTEST_F(CompConfigServiceTest, UnloadSelf_SamgrProxyNull, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    OHOS::CompConfigService::g_useMockSystemAbilityManager = true;
    OHOS::CompConfigService::g_mockSystemAbilityManagerClientReturnsNull = true;
    EXPECT_NO_FATAL_FAILURE(service.UnloadSelf());
    OHOS::CompConfigService::g_mockSystemAbilityManagerClientReturnsNull = false;
    OHOS::CompConfigService::g_useMockSystemAbilityManager = false;
}

// Cover branch: MDC_LOGE_REPORT("Publishing %{public}s failed", COMP_CONFIG_SERVICE_READY_EVENT_NAME)
HWTEST_F(CompConfigServiceTest, PublishCompConfigServiceReadyEventsIfShould_PublishEventFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    service.eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();
    ASSERT_TRUE(service.eventHandler_ != nullptr);
    OHOS::AppExecFwk::EventHandler::SetRunSync(true);
    service.datashareReady_ = true;
    service.databaseReady_ = true;
    service.serviceReady_ = false;
    OHOS::system::g_mockSetParameterResult = true;
    g_mockPublishCommonEventResult = false;
    EXPECT_NO_FATAL_FAILURE(service.PublishCompConfigServiceReadyEventsIfShould(false));
    service.unloadTimer_.Shutdown();
    g_mockPublishCommonEventResult = true;
    OHOS::AppExecFwk::EventHandler::SetRunSync(false);
}

// Cover branch: MDC_LOGW("CompConfigService:: base jsonPath is empty.")
HWTEST_F(CompConfigServiceTest, HandleSystemConfigUpdate_EmptyJsonPathBranch, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    std::shared_ptr<sqlite3> db(rawDb, sqlite3_close);
    OHOS::CompConfigService::g_mockJsonPath = "";
    EXPECT_NO_FATAL_FAILURE(service.HandleSystemConfigUpdate(
        ROM_UPDATE, "", db));
    OHOS::CompConfigService::g_mockJsonPath = "";
}

// Cover branch: MDC_LOGE_REPORT("CompConfigService::Config process failed, ret=%{public}d", ...)
HWTEST_F(CompConfigServiceTest, HandleSystemConfigUpdate_ConfigProcessFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    std::shared_ptr<sqlite3> db(rawDb, sqlite3_close);
    OHOS::CompConfigService::g_mockConfigProcessorProcessConfigResult =
        OHOS::CompConfigService::CompConfigServiceStatus::DB_ERROR;
    OHOS::CompConfigService::g_mockJsonPath = "/test/json/path";
    EXPECT_NO_FATAL_FAILURE(service.HandleSystemConfigUpdate(
        ROM_UPDATE, "/test/json/path", db));
    OHOS::CompConfigService::g_mockConfigProcessorProcessConfigResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
    OHOS::CompConfigService::g_mockJsonPath = "";
}

// Cover branch: MDC_LOGE_REPORT("CompConfigService::Failed to initialize configuration metas for merge processing")
HWTEST_F(CompConfigServiceTest, HandleSystemConfigUpdate_BundleProcessFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    std::shared_ptr<sqlite3> db(rawDb, sqlite3_close);
    OHOS::CompConfigService::g_mockBundleConfigProcessorProcessBundlesResult =
        OHOS::CompConfigService::CompConfigServiceStatus::DB_ERROR;
    EXPECT_NO_FATAL_FAILURE(service.HandleSystemConfigUpdate(
        ROM_UPDATE, "/test/json/path", db));
    OHOS::CompConfigService::g_mockBundleConfigProcessorProcessBundlesResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
}

// Cover branch: MDC_LOGE_REPORT("CompConfigService::merge configuration processing failed with error: %{public}d", ...)
HWTEST_F(CompConfigServiceTest, HandleSystemConfigUpdate_MergeFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    std::shared_ptr<sqlite3> db(rawDb, sqlite3_close);
    OHOS::CompConfigService::g_mockMergeConfigProcessorProcessMergeConfigsResult =
        OHOS::CompConfigService::CompConfigServiceStatus::DB_ERROR;
    EXPECT_NO_FATAL_FAILURE(service.HandleSystemConfigUpdate(
        ROM_UPDATE, "/test/json/path", db));
    OHOS::CompConfigService::g_mockMergeConfigProcessorProcessMergeConfigsResult =
        OHOS::CompConfigService::CompConfigServiceStatus::OK;
}

// Cover branch: MDC_LOGI("CompConfigService::All files copy %{public}s", copySuccess ? "success" : "failed")
HWTEST_F(CompConfigServiceTest, HandleSystemConfigUpdate_CopyConfigSourceFilesFail, TestSize.Level1)
{
    OHOS::CompConfigService::CompConfigService service(
        OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);
    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    std::shared_ptr<sqlite3> db(rawDb, sqlite3_close);
    OHOS::CompConfigService::g_mockCopyVersionAndConfigMetaResult = false;
    EXPECT_NO_FATAL_FAILURE(service.HandleSystemConfigUpdate(
        ROM_UPDATE, "/test/json/path", db));
    OHOS::CompConfigService::g_mockCopyVersionAndConfigMetaResult = true;
}

// ==================== OnStart Test Cases ====================

// Cover branch: MDC_LOGE_REPORT("CompConfigService System Ability publication failed");
HWTEST_F(CompConfigServiceTest, OnStart_PublishFail, TestSize.Level1)
{
    // Service must be allocated on the heap and managed by sptr to safely use sptr(this).
    sptr<OHOS::CompConfigService::CompConfigService> service =
        sptr<OHOS::CompConfigService::CompConfigService>::MakeSptr(OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service->compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:");
    service->eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();

    auto originalShouldEnableFeature = OHOS::CompConfigCommon::DeviceHelper::ShouldEnableFeature;
    OHOS::CompConfigCommon::DeviceHelper::ShouldEnableFeature = [](auto&&...) { return true; };

    OHOS::CompConfigService::g_mockPublishResult = false;

        std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME);
    SystemAbilityOnDemandReason startReason = CreateStartReason("some.other.event", wantMap);
    EXPECT_NO_FATAL_FAILURE(service->OnStart(startReason));

    OHOS::CompConfigService::g_mockPublishResult = true;
    OHOS::CompConfigCommon::DeviceHelper::ShouldEnableFeature = originalShouldEnableFeature;
    service->unloadTimer_.Shutdown();
}

// Cover branch: DeviceHelper::ShouldEnableFeature returns false -> UnloadSelf and return
HWTEST_F(CompConfigServiceTest, OnStart_ShouldEnableFeatureFalse, TestSize.Level1)
{
    sptr<OHOS::CompConfigService::CompConfigService> service =
        sptr<OHOS::CompConfigService::CompConfigService>::MakeSptr(OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service->compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:");
    service->eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();

    auto originalShouldEnableFeature = OHOS::CompConfigCommon::DeviceHelper::ShouldEnableFeature;
    OHOS::CompConfigCommon::DeviceHelper::ShouldEnableFeature = [](auto&&...) { return false; };

    std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME);
    SystemAbilityOnDemandReason startReason = CreateStartReason("some.other.event", wantMap);
    EXPECT_NO_FATAL_FAILURE(service->OnStart(startReason));

    OHOS::CompConfigCommon::DeviceHelper::ShouldEnableFeature = originalShouldEnableFeature;
}

// Cover branch: InitEventHandler returns false -> UnloadSelf and return
HWTEST_F(CompConfigServiceTest, OnStart_InitEventHandlerFail, TestSize.Level1)
{
    sptr<OHOS::CompConfigService::CompConfigService> service =
        sptr<OHOS::CompConfigService::CompConfigService>::MakeSptr(OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service->compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:");
    service->eventHandler_ = nullptr;

    auto originalShouldEnableFeature = OHOS::CompConfigCommon::DeviceHelper::ShouldEnableFeature;
    OHOS::CompConfigCommon::DeviceHelper::ShouldEnableFeature = [](auto&&...) { return true; };

    std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME);
    SystemAbilityOnDemandReason startReason = CreateStartReason("some.other.event", wantMap);
    EXPECT_NO_FATAL_FAILURE(service->OnStart(startReason));

    OHOS::CompConfigCommon::DeviceHelper::ShouldEnableFeature = originalShouldEnableFeature;
}

// Cover branch: Normal flow - spawnedPreBoot = true (boot not completed)
HWTEST_F(CompConfigServiceTest, OnStart_NormalFlow_BootNotCompleted, TestSize.Level1)
{
    sptr<OHOS::CompConfigService::CompConfigService> service =
        sptr<OHOS::CompConfigService::CompConfigService>::MakeSptr(OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service->compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:");
    service->eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();

    auto originalShouldEnableFeature = OHOS::CompConfigCommon::DeviceHelper::ShouldEnableFeature;
    OHOS::CompConfigCommon::DeviceHelper::ShouldEnableFeature = [](auto&&...) { return true; };

    OHOS::system::g_useMockSystemParameter = true;
    OHOS::system::g_mockGetParameterValue = "false";

    std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME);
    SystemAbilityOnDemandReason startReason = CreateStartReason("some.other.event", wantMap);
    EXPECT_NO_FATAL_FAILURE(service->OnStart(startReason));

    OHOS::CompConfigCommon::DeviceHelper::ShouldEnableFeature = originalShouldEnableFeature;
    OHOS::system::g_useMockSystemParameter = false;
    service->unloadTimer_.Shutdown();
}

// Cover branch: Normal flow - spawnedPreBoot = false (boot completed)
HWTEST_F(CompConfigServiceTest, OnStart_NormalFlow_BootCompleted, TestSize.Level1)
{
    sptr<OHOS::CompConfigService::CompConfigService> service =
        sptr<OHOS::CompConfigService::CompConfigService>::MakeSptr(OHOS::COMPATIBILITY_CONFIG_CENTER_SA_ID, false);

    service->compConfigStorage_ = std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:");
    service->eventHandler_ = std::make_shared<OHOS::AppExecFwk::EventHandler>();

    auto originalShouldEnableFeature = OHOS::CompConfigCommon::DeviceHelper::ShouldEnableFeature;
    OHOS::CompConfigCommon::DeviceHelper::ShouldEnableFeature = [](auto&&...) { return true; };

    OHOS::system::g_useMockSystemParameter = true;
    OHOS::system::g_mockGetParameterValue = "true";

    std::map<std::string, std::string> wantMap = CreateBundleNameWantMap(TEST_BUNDLE_NAME);
    SystemAbilityOnDemandReason startReason = CreateStartReason("some.other.event", wantMap);
    EXPECT_NO_FATAL_FAILURE(service->OnStart(startReason));

    OHOS::CompConfigCommon::DeviceHelper::ShouldEnableFeature = originalShouldEnableFeature;
    OHOS::system::g_useMockSystemParameter = false;
    service->unloadTimer_.Shutdown();
}

}
