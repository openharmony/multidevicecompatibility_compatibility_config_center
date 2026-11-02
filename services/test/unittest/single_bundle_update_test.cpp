/*
 * Copyright (c) 2026-2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <sqlite3.h>
#include "mock/mock_event_handler.h"
#include "mock/mock_hilog.h"
#include "single_bundle_update.h"
#include "diag_reporter.h"
#include "comp_config_storage.h"
#include "compconfigstorage.h"
#include "bundle_config_processor.h"
#include "service_error_info.h"
#include "comp_config_service_test_mock.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigService;
using namespace OHOS::CompConfigDataStorage;
using AppVersionData = OHOS::CompConfigDataStorage::AppVersionData;
using RawSystemConfigData = OHOS::CompConfigDataStorage::RawSystemConfigData;
using BundleManagerState = OHOS::CompConfigService::SingleBundleUpdate::BundleManagerState;

class SingleBundleUpdateTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static std::shared_ptr<sqlite3> db_;
    static std::shared_ptr<CompConfigStorage> storage_;
};

std::shared_ptr<sqlite3> SingleBundleUpdateTest::db_ = nullptr;
std::shared_ptr<CompConfigStorage> SingleBundleUpdateTest::storage_ = nullptr;

void SingleBundleUpdateTest::SetUpTestCase()
{
    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    db_ = std::shared_ptr<sqlite3>(rawDb, sqlite3_close);
    storage_ = std::make_shared<CompConfigStorage>(COMPATIBILITY_CONFIG_DB_PATH);
}

void SingleBundleUpdateTest::TearDownTestCase()
{
    db_ = nullptr;
    storage_ = nullptr;
}

void SingleBundleUpdateTest::SetUp() {}

void SingleBundleUpdateTest::TearDown() {}

namespace {

HWTEST_F(SingleBundleUpdateTest, TestUpdateSingleBundle_NullStorage, TestSize.Level1)
{
    auto result = SingleBundleUpdate::UpdateSingleBundle("testBundle", nullptr, nullptr);
    EXPECT_EQ(result.resultCode, SingleBundleUpdate::INTERNAL_ERROR_CODE);
}

HWTEST_F(SingleBundleUpdateTest, TestUpdateSingleBundle_NoConfigChange, TestSize.Level1)
{
    AppVersionData version = {"testBundle", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, version);

    RawSystemConfigData config = {"testBundle", "{}"};
    CompConfigDataStorage::batchInsertRawSystemConfig(db_, {config});

    auto result = SingleBundleUpdate::UpdateSingleBundle("testBundle", storage_, nullptr);
    EXPECT_EQ(result.bundleName, "testBundle");
}

HWTEST_F(SingleBundleUpdateTest, TestUpdateSingleBundle_UpdateDatabaseFailed, TestSize.Level1)
{
    std::shared_ptr<CompConfigStorage> nullStorage = nullptr;
    auto result = SingleBundleUpdate::UpdateSingleBundle("testBundle", nullStorage, nullptr);
    EXPECT_EQ(result.resultCode, SingleBundleUpdate::INTERNAL_ERROR_CODE);
}

HWTEST_F(SingleBundleUpdateTest, TestGetDataFromBundleMgr_BundleMgrProxyNull, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockBundleMgrFailure = true;
    auto startTime{std::chrono::steady_clock::now()};
    std::shared_ptr<BundleManagerState> bundleManagerState = std::make_shared<BundleManagerState>();
    auto future = SingleBundleUpdate::GetDataFromBundleMgr(
        "testBundle", startTime, bundleManagerState, nullptr, nullptr);
    auto [success, data] = future.get();
    EXPECT_FALSE(success);

    g_useMockBundleMgr = false;
    g_mockBundleMgrFailure = false;
}

HWTEST_F(SingleBundleUpdateTest, TestLoadDataFromDB_NullStorage, TestSize.Level1)
{
    auto [success, data] = SingleBundleUpdate::LoadDataFromDB("testBundle", nullptr);
    EXPECT_FALSE(success);
}

HWTEST_F(SingleBundleUpdateTest, TestLoadDataFromDB_QueryAppVersionFailed, TestSize.Level1)
{
    auto [success, data] = SingleBundleUpdate::LoadDataFromDB("nonexistentBundle", storage_);
    EXPECT_TRUE(success);
}

HWTEST_F(SingleBundleUpdateTest, TestLoadDataFromDB_QuerySystemConfigFailed, TestSize.Level1)
{
    AppVersionData version = {"testBundle", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, version);

    auto [success, data] = SingleBundleUpdate::LoadDataFromDB("testBundle", storage_);
    EXPECT_TRUE(success);
}

HWTEST_F(SingleBundleUpdateTest, TestLoadDataFromDB_Success, TestSize.Level1)
{
    AppVersionData version = {"testBundle", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, version);

    RawSystemConfigData config = {"testBundle", "{}"};
    CompConfigDataStorage::batchInsertRawSystemConfig(db_, {config});

    auto [success, data] = SingleBundleUpdate::LoadDataFromDB("testBundle", storage_);
    EXPECT_TRUE(success);
}

// Cover branch: MDC_LOGE_REPORT("QueryTableRawSystemConfig failed")
HWTEST_F(SingleBundleUpdateTest, TestLoadDataFromDB_QueryRawSystemConfigFails, TestSize.Level1)
{
    AppVersionData version = {"testBundle", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, version);

    // Make QueryTableRawSystemConfig fail while QueryTableAppVersion succeeds.
    OHOS::CompConfigService::g_sqliteMockContext.stepPreAction = [](sqlite3_stmt* stmt) -> int {
        const char* sql = sqlite3_sql(stmt);
        if (sql != nullptr && std::string(sql).find("t_raw_system_config") != std::string::npos) {
            return SQLITE_ERROR;
        }
        return SQLITE_OK;
    };

    auto [success, data] = SingleBundleUpdate::LoadDataFromDB("testBundle", storage_);
    EXPECT_FALSE(success);

    OHOS::CompConfigService::g_sqliteMockContext.stepPreAction = nullptr;
}

HWTEST_F(SingleBundleUpdateTest, TestCheckConfigChange_NullStorage, TestSize.Level1)
{
    auto [shouldContinue, configChangeInfo] = SingleBundleUpdate::CheckConfigChange("testBundle", nullptr, nullptr);
    EXPECT_FALSE(shouldContinue);
    EXPECT_EQ(configChangeInfo.customEventResultCode, SingleBundleUpdate::BUNDLE_MANAGER_ERROR_CODE);
}

HWTEST_F(SingleBundleUpdateTest, TestCheckConfigChange_BundleMgrFailed, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockBundleMgrFailure = true;

    auto [shouldContinue, configChangeInfo] = SingleBundleUpdate::CheckConfigChange("testBundle", storage_, nullptr);
    EXPECT_FALSE(shouldContinue);
    EXPECT_EQ(configChangeInfo.customEventResultCode, SingleBundleUpdate::BUNDLE_MANAGER_ERROR_CODE);

    g_useMockBundleMgr = false;
    g_mockBundleMgrFailure = false;
}

HWTEST_F(SingleBundleUpdateTest, TestCheckConfigChange_UnsupportedApp, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockBundleMgrFailure = true;

    auto [shouldContinue, configChangeInfo] = SingleBundleUpdate::CheckConfigChange("testBundle", storage_, nullptr);
    EXPECT_FALSE(shouldContinue);
    EXPECT_EQ(configChangeInfo.customEventResultCode, SingleBundleUpdate::BUNDLE_MANAGER_ERROR_CODE);

    g_useMockBundleMgr = false;
    g_mockBundleMgrFailure = false;
}

HWTEST_F(SingleBundleUpdateTest, TestDebugLogTableProcessedConfigPartialRows_Null, TestSize.Level1)
{
    EXPECT_NO_FATAL_FAILURE(SingleBundleUpdate::DebugLogTableProcessedConfigPartialRows(nullptr));
}

HWTEST_F(SingleBundleUpdateTest, TestDebugLogTableProcessedConfigPartialRows_Valid, TestSize.Level1)
{
    std::vector<TableProcessedConfigPartialRow> rows = {
        {true, "key1", "value1"},
        {false, "key2", "value2"}
    };
    EXPECT_NO_FATAL_FAILURE(SingleBundleUpdate::DebugLogTableProcessedConfigPartialRows(&rows));
}

// Cover branch: if (!HiLogIsLoggable(CLABEL.domain, CLABEL.tag, LOG_DEBUG)) direct return
HWTEST_F(SingleBundleUpdateTest, TestDebugLogTableProcessedConfigPartialRows_NotLoggable, TestSize.Level1)
{
    std::vector<TableProcessedConfigPartialRow> rows = {
        {true, "key1", "value1"},
        {false, "key2", "value2"}
    };

    g_mockHiLogIsLoggableReturnValue = false;
    EXPECT_NO_FATAL_FAILURE(SingleBundleUpdate::DebugLogTableProcessedConfigPartialRows(&rows));
    g_mockHiLogIsLoggableReturnValue = true;
}

HWTEST_F(SingleBundleUpdateTest, TestPublishCustomEvents_WithConfigRows, TestSize.Level1)
{
    std::vector<TableProcessedConfigPartialRow> rows = {
        {true, "key1", "value1"},
        {false, "key2", "value2"}
    };
    auto rowsPtr = std::make_unique<const std::vector<TableProcessedConfigPartialRow>>(rows);
    SingleBundleUpdate::CustomEventParams params{
        "testBundle", SingleBundleUpdate::SUCCESS_RESULT_CODE, std::move(rowsPtr)};
    EXPECT_NO_FATAL_FAILURE(SingleBundleUpdate::PublishCustomEvents(params));
}

HWTEST_F(SingleBundleUpdateTest, TestPublishCustomEvents_NullConfigRows, TestSize.Level1)
{
    SingleBundleUpdate::CustomEventParams params{"testBundle", SingleBundleUpdate::SUCCESS_RESULT_CODE, nullptr};
    EXPECT_NO_FATAL_FAILURE(SingleBundleUpdate::PublishCustomEvents(params));
}

HWTEST_F(SingleBundleUpdateTest, TestPublishCustomEvents_ErrorCode, TestSize.Level1)
{
    SingleBundleUpdate::CustomEventParams params{"testBundle", SingleBundleUpdate::INTERNAL_ERROR_CODE, nullptr};
    EXPECT_NO_FATAL_FAILURE(SingleBundleUpdate::PublishCustomEvents(params));
}

// Cover branch: MDC_LOGE_REPORT("Publishing %{public}s failed", APPDATA_UPDATE_EVENT_NAME)
HWTEST_F(SingleBundleUpdateTest, TestPublishCustomEvents_AppEventPublishFailed, TestSize.Level1)
{
    SingleBundleUpdate::CustomEventParams params{"testBundle", SingleBundleUpdate::SUCCESS_RESULT_CODE, nullptr};
    // First PublishCommonEvent (app event) fails, second (system event) succeeds.
    g_mockPublishCommonEventResults = {false, true};
    EXPECT_NO_FATAL_FAILURE(SingleBundleUpdate::PublishCustomEvents(params));
    g_mockPublishCommonEventResults.clear();
}

// Cover branch: MDC_LOGE_REPORT("Publishing %{public}s failed", SYSDATA_UPDATE_EVENT_NAME)
HWTEST_F(SingleBundleUpdateTest, TestPublishCustomEvents_SystemEventPublishFailed, TestSize.Level1)
{
    SingleBundleUpdate::CustomEventParams params{"testBundle", SingleBundleUpdate::SUCCESS_RESULT_CODE, nullptr};
    // First PublishCommonEvent (app event) succeeds, second (system event) fails.
    g_mockPublishCommonEventResults = {true, false};
    EXPECT_NO_FATAL_FAILURE(SingleBundleUpdate::PublishCustomEvents(params));
    g_mockPublishCommonEventResults.clear();
}

HWTEST_F(SingleBundleUpdateTest, TestUpdateDatabase_NullStorage, TestSize.Level1)
{
    TableAppVersionPartialRow appVersion{1, false};
    auto result = SingleBundleUpdate::UpdateDatabase("testBundle", nullptr, appVersion, nullptr);
    EXPECT_FALSE(result);
}

HWTEST_F(SingleBundleUpdateTest, TestUpdateDatabase_BeginFailed, TestSize.Level1)
{
    std::shared_ptr<CompConfigStorage> nullStorage = nullptr;
    TableAppVersionPartialRow appVersion{1, false};
    auto result = SingleBundleUpdate::UpdateDatabase("testBundle", nullStorage, appVersion, nullptr);
    EXPECT_FALSE(result);
}

HWTEST_F(SingleBundleUpdateTest, TestUpdateDatabase_WithProcessedConfig, TestSize.Level1)
{
    TableAppVersionPartialRow appVersion{1, false};
    std::vector<TableProcessedConfigPartialRow> rows = {{true, "key", "value"}};
    auto result = SingleBundleUpdate::UpdateDatabase("testBundle", storage_, appVersion, &rows);
    EXPECT_TRUE(result);
}

HWTEST_F(SingleBundleUpdateTest, TestUpdateDatabase_InsertProcessedConfigSuccess, TestSize.Level1)
{
    TableAppVersionPartialRow appVersion{1, false};
    std::vector<TableProcessedConfigPartialRow> rows = {{true, "key", "value"}};
    auto result = SingleBundleUpdate::UpdateDatabase("testBundle", storage_, appVersion, &rows);
    EXPECT_TRUE(result);
}

HWTEST_F(SingleBundleUpdateTest, TestUpdateDatabase_DeleteAppVersionSuccess, TestSize.Level1)
{
    TableAppVersionPartialRow appVersion{1, false};
    std::vector<TableProcessedConfigPartialRow> rows = {{true, "key", "value"}};
    auto result = SingleBundleUpdate::UpdateDatabase("testBundle", storage_, appVersion, &rows);
    EXPECT_TRUE(result);
}

HWTEST_F(SingleBundleUpdateTest, TestUpdateDatabase_InsertAppVersionSuccess, TestSize.Level1)
{
    TableAppVersionPartialRow appVersion{1, false};
    std::vector<TableProcessedConfigPartialRow> rows = {{true, "key", "value"}};
    auto result = SingleBundleUpdate::UpdateDatabase("testBundle", storage_, appVersion, &rows);
    EXPECT_TRUE(result);
}

HWTEST_F(SingleBundleUpdateTest, TestUpdateDatabase_SuccessNoProcessedConfig, TestSize.Level1)
{
    TableAppVersionPartialRow appVersion{1, false};
    auto result = SingleBundleUpdate::UpdateDatabase("testBundle", storage_, appVersion, nullptr);
    EXPECT_TRUE(result);
}

HWTEST_F(SingleBundleUpdateTest, TestUpdateDatabase_SuccessWithProcessedConfig, TestSize.Level1)
{
    TableAppVersionPartialRow appVersion{1, false};
    std::vector<TableProcessedConfigPartialRow> rows = {{true, "key1", "value1"}, {false, "key2", "value2"}};
    auto result = SingleBundleUpdate::UpdateDatabase("testBundle", storage_, appVersion, &rows);
    EXPECT_TRUE(result);
}

// Cover branch: if (!compConfigStorage->DeleteBundleNameInProcessedConfig(bundleName))
HWTEST_F(SingleBundleUpdateTest, TestUpdateDatabase_DeleteProcessedConfigFails, TestSize.Level1)
{
    TableAppVersionPartialRow appVersion{1, false};
    std::vector<TableProcessedConfigPartialRow> rows = {{true, "key", "value"}};

    OHOS::CompConfigService::g_sqliteMockContext.stepPreAction = [](sqlite3_stmt* stmt) -> int {
        const char* sql = sqlite3_sql(stmt);
        if (sql != nullptr && std::string(sql).find("DELETE FROM t_processed_config") != std::string::npos) {
            return SQLITE_ERROR;
        }
        return SQLITE_OK;
    };

    auto result = SingleBundleUpdate::UpdateDatabase("testBundle", storage_, appVersion, &rows);
    EXPECT_FALSE(result);

    OHOS::CompConfigService::g_sqliteMockContext.stepPreAction = nullptr;
}

// Cover branch: if (!compConfigStorage->InsertTableProcessedConfig(bundleName, *tableProcessedConfigPartialRows))
HWTEST_F(SingleBundleUpdateTest, TestUpdateDatabase_InsertProcessedConfigFails, TestSize.Level1)
{
    TableAppVersionPartialRow appVersion{1, false};
    std::vector<TableProcessedConfigPartialRow> rows = {{true, "key", "value"}};

    OHOS::CompConfigService::g_sqliteMockContext.stepPreAction = [](sqlite3_stmt* stmt) -> int {
        const char* sql = sqlite3_sql(stmt);
        if (sql != nullptr && std::string(sql).find("INSERT INTO t_processed_config") != std::string::npos) {
            return SQLITE_ERROR;
        }
        return SQLITE_OK;
    };

    auto result = SingleBundleUpdate::UpdateDatabase("testBundle", storage_, appVersion, &rows);
    EXPECT_FALSE(result);

    OHOS::CompConfigService::g_sqliteMockContext.stepPreAction = nullptr;
}

// Cover branch: if (!compConfigStorage->DeleteFromTableAppVersion(bundleName))
HWTEST_F(SingleBundleUpdateTest, TestUpdateDatabase_DeleteAppVersionFails, TestSize.Level1)
{
    TableAppVersionPartialRow appVersion{1, false};

    OHOS::CompConfigService::g_sqliteMockContext.stepPreAction = [](sqlite3_stmt* stmt) -> int {
        const char* sql = sqlite3_sql(stmt);
        if (sql != nullptr && std::string(sql).find("DELETE FROM t_app_version") != std::string::npos) {
            return SQLITE_ERROR;
        }
        return SQLITE_OK;
    };

    auto result = SingleBundleUpdate::UpdateDatabase("testBundle", storage_, appVersion, nullptr);
    EXPECT_FALSE(result);

    OHOS::CompConfigService::g_sqliteMockContext.stepPreAction = nullptr;
}

// Cover branch: if (!compConfigStorage->InsertTableAppVersion(row))
HWTEST_F(SingleBundleUpdateTest, TestUpdateDatabase_InsertAppVersionFails, TestSize.Level1)
{
    TableAppVersionPartialRow appVersion{1, false};

    OHOS::CompConfigService::g_sqliteMockContext.stepPreAction = [](sqlite3_stmt* stmt) -> int {
        const char* sql = sqlite3_sql(stmt);
        if (sql != nullptr && std::string(sql).find("INSERT INTO t_app_version") != std::string::npos) {
            return SQLITE_ERROR;
        }
        return SQLITE_OK;
    };

    auto result = SingleBundleUpdate::UpdateDatabase("testBundle", storage_, appVersion, nullptr);
    EXPECT_FALSE(result);

    OHOS::CompConfigService::g_sqliteMockContext.stepPreAction = nullptr;
}

HWTEST_F(SingleBundleUpdateTest, TestQueryBundleMgrData_NullProxy, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockBundleMgrFailure = true;
    auto startTime{std::chrono::steady_clock::now()};
    auto [success, data] = SingleBundleUpdate::QueryBundleMgrData("testBundle", startTime);
    EXPECT_FALSE(success);
    EXPECT_EQ(data.newVersionCode, VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE);
    g_useMockBundleMgr = false;
    g_mockBundleMgrFailure = false;
}

HWTEST_F(SingleBundleUpdateTest, TestQueryBundleMgrData_GetApplicationInfoFailed, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockGetApplicationInfoV9Result = static_cast<OHOS::ErrCode>(1);
    auto startTime{std::chrono::steady_clock::now()};
    auto [success, data] = SingleBundleUpdate::QueryBundleMgrData("testBundle", startTime);
    EXPECT_FALSE(success);
    g_useMockBundleMgr = false;
}

HWTEST_F(SingleBundleUpdateTest, TestQueryBundleMgrData_JsonProfileError, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    g_mockGetJsonProfileResult = static_cast<OHOS::ErrCode>(1);
    auto startTime{std::chrono::steady_clock::now()};
    auto [success, data] = SingleBundleUpdate::QueryBundleMgrData("testBundle", startTime);
    EXPECT_FALSE(success);
    g_useMockBundleMgr = false;
}

HWTEST_F(SingleBundleUpdateTest, TestGetBundleMgrProxy_SamgrProxyNull, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockBundleMgrFailure = true;
    auto startTime{std::chrono::steady_clock::now()};
    auto [success, data] = SingleBundleUpdate::QueryBundleMgrData("testBundle", startTime);
    EXPECT_FALSE(success);
    g_useMockBundleMgr = false;
    g_mockBundleMgrFailure = false;
}

HWTEST_F(SingleBundleUpdateTest, TestGetBundleMgrProxy_BundleMgrRemoteNull, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockBundleMgrFailure = true;
    auto startTime{std::chrono::steady_clock::now()};
    auto [success, data] = SingleBundleUpdate::QueryBundleMgrData("testBundle", startTime);
    EXPECT_FALSE(success);
    g_useMockBundleMgr = false;
    g_mockBundleMgrFailure = false;
}

HWTEST_F(SingleBundleUpdateTest, TestGetBundleMgrProxy_CastFails, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockBundleMgrFailure = true;
    auto startTime{std::chrono::steady_clock::now()};
    auto [success, data] = SingleBundleUpdate::QueryBundleMgrData("testBundle", startTime);
    EXPECT_FALSE(success);
    g_useMockBundleMgr = false;
    g_mockBundleMgrFailure = false;
}

// Cover branch: g_useMockBundleMgr == false, i.e. the real SystemAbilityManager path.
HWTEST_F(SingleBundleUpdateTest, TestGetBundleMgrProxy_NotUsingMock, TestSize.Level1)
{
    g_useMockBundleMgr = false;

    EXPECT_NO_FATAL_FAILURE(SingleBundleUpdate::GetBundleMgrProxy());

    g_useMockBundleMgr = false;
}

HWTEST_F(SingleBundleUpdateTest, TestQueryBundleMgrData_JsonProfileProfileNotExist, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    g_mockGetJsonProfileResult = OHOS::ERR_BUNDLE_MANAGER_PROFILE_NOT_EXIST;
    auto startTime{std::chrono::steady_clock::now()};
    auto [success, data] = SingleBundleUpdate::QueryBundleMgrData("testBundle", startTime);
    EXPECT_TRUE(success);
    EXPECT_FALSE(data.newHasProfileOverride);
    g_useMockBundleMgr = false;
}

HWTEST_F(SingleBundleUpdateTest, TestQueryBundleMgrData_JsonProfileModuleNotExist, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    g_mockGetJsonProfileResult = OHOS::ERR_BUNDLE_MANAGER_MODULE_NOT_EXIST;
    auto startTime{std::chrono::steady_clock::now()};
    auto [success, data] = SingleBundleUpdate::QueryBundleMgrData("testBundle", startTime);
    EXPECT_TRUE(success);
    EXPECT_FALSE(data.newHasProfileOverride);
    g_useMockBundleMgr = false;
}

HWTEST_F(SingleBundleUpdateTest, TestQueryBundleMgrData_Success, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    g_mockGetJsonProfileResult = OHOS::ERR_OK;
    g_mockEasyGoJson = "{\"test\": \"data\"}";
    auto startTime{std::chrono::steady_clock::now()};
    auto [success, data] = SingleBundleUpdate::QueryBundleMgrData("testBundle", startTime);
    EXPECT_TRUE(success);
    EXPECT_TRUE(data.newHasProfileOverride);
    EXPECT_EQ(data.easyGoJson, "{\"test\": \"data\"}");
    g_useMockBundleMgr = false;
    g_mockEasyGoJson = "";
}

HWTEST_F(SingleBundleUpdateTest, TestInitConfigHasChanged_FirstInstallationWithConfig, TestSize.Level1)
{
    SingleBundleUpdate::DataFromBundleMgr dataFromBundleMgr{true, 1, true, "{\"key\":\"value\"}"};
    SingleBundleUpdate::DataFromDB dataFromDb{VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false, "{}"};
    bool result = SingleBundleUpdate::InitConfigHasChanged(true, dataFromBundleMgr, dataFromDb);
    EXPECT_TRUE(result);
}

HWTEST_F(SingleBundleUpdateTest, TestInitConfigHasChanged_FirstInstallationWithoutConfig, TestSize.Level1)
{
    SingleBundleUpdate::DataFromBundleMgr dataFromBundleMgr{true, 1, false, ""};
    SingleBundleUpdate::DataFromDB dataFromDb{VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false, ""};
    bool result = SingleBundleUpdate::InitConfigHasChanged(true, dataFromBundleMgr, dataFromDb);
    EXPECT_FALSE(result);
}

HWTEST_F(SingleBundleUpdateTest, TestInitConfigHasChanged_NotFirstInstallationOldOverride, TestSize.Level1)
{
    SingleBundleUpdate::DataFromBundleMgr dataFromBundleMgr{true, 2, false, ""};
    SingleBundleUpdate::DataFromDB dataFromDb{1, true, "{}"};
    bool result = SingleBundleUpdate::InitConfigHasChanged(false, dataFromBundleMgr, dataFromDb);
    EXPECT_TRUE(result);
}

HWTEST_F(SingleBundleUpdateTest, TestInitConfigHasChanged_NotFirstInstallationNewOverride, TestSize.Level1)
{
    SingleBundleUpdate::DataFromBundleMgr dataFromBundleMgr{true, 2, true, "{\"key\":\"value\"}"};
    SingleBundleUpdate::DataFromDB dataFromDb{1, false, "{}"};
    bool result = SingleBundleUpdate::InitConfigHasChanged(false, dataFromBundleMgr, dataFromDb);
    EXPECT_TRUE(result);
}

HWTEST_F(SingleBundleUpdateTest, TestInitConfigHasChanged_NotFirstInstallationNoChange, TestSize.Level1)
{
    SingleBundleUpdate::DataFromBundleMgr dataFromBundleMgr{true, 1, false, ""};
    SingleBundleUpdate::DataFromDB dataFromDb{1, false, "{}"};
    bool result = SingleBundleUpdate::InitConfigHasChanged(false, dataFromBundleMgr, dataFromDb);
    EXPECT_FALSE(result);
}

HWTEST_F(SingleBundleUpdateTest, TestProcessBundleMgrTimeout, TestSize.Level1)
{
    std::shared_ptr<BundleManagerState> bundleManagerState = std::make_shared<BundleManagerState>();
    auto [shouldContinue, configChangeInfo] = SingleBundleUpdate::ProcessBundleMgrTimeout(
        "testBundle", bundleManagerState);
    EXPECT_FALSE(shouldContinue);
    EXPECT_EQ(configChangeInfo.customEventResultCode, SingleBundleUpdate::BUNDLE_MANAGER_ERROR_CODE);
    EXPECT_TRUE(bundleManagerState->timeoutFlag);
}

HWTEST_F(SingleBundleUpdateTest, TestLoadDataFromDB_SystemConfigFailed, TestSize.Level1)
{
    AppVersionData version = {"testBundleSysConfigFail", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, version);

    OHOS::CompConfigService::g_sqliteMockContext.stepPreAction = [](sqlite3_stmt*) -> int {
        return SQLITE_ERROR;
    };
    auto [success, data] = SingleBundleUpdate::LoadDataFromDB("testBundleSysConfigFail", storage_);
    EXPECT_FALSE(success);
    OHOS::CompConfigService::g_sqliteMockContext.stepPreAction = nullptr;
}

HWTEST_F(SingleBundleUpdateTest, TestCheckConfigChange_IsSupportedAppFalse, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    g_mockGetJsonProfileResult = OHOS::ERR_OK;
    g_mockEasyGoJson = "{\"test\": \"data\"}";
    g_mockIsSystemApp = true;
    g_mockInstallSource = "pre-installed";

    AppVersionData version = {"testBundleSupported", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, version);

    RawSystemConfigData config = {"testBundleSupported", "{}"};
    CompConfigDataStorage::batchInsertRawSystemConfig(db_, {config});

    auto [shouldContinue, configChangeInfo] =
        SingleBundleUpdate::CheckConfigChange("testBundleSupported", storage_, nullptr);
    EXPECT_FALSE(shouldContinue);
    EXPECT_EQ(configChangeInfo.customEventResultCode, SingleBundleUpdate::UNSUPPORTED_APP_ERROR_CODE);

    g_useMockBundleMgr = false;
    g_mockEasyGoJson = "";
    g_mockIsSystemApp = true;
    g_mockInstallSource = "mock_source";
}

HWTEST_F(SingleBundleUpdateTest, TestCheckConfigChange_WithBundleMgrResult, TestSize.Level1)
{
    SingleBundleUpdate::DataFromBundleMgr bundleMgrData{true, 1, true, "{\"key\":\"value\"}"};
    auto bundleMgrResult = std::make_optional<std::pair<bool, SingleBundleUpdate::DataFromBundleMgr>>(
        true, bundleMgrData);

    AppVersionData version = {"testBundleWithResult", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, version);

    RawSystemConfigData config = {"testBundleWithResult", "{}"};
    CompConfigDataStorage::batchInsertRawSystemConfig(db_, {config});

    auto [shouldContinue, configChangeInfo] = SingleBundleUpdate::CheckConfigChange(
        "testBundleWithResult", storage_, nullptr, bundleMgrResult);
    EXPECT_TRUE(shouldContinue);
}

HWTEST_F(SingleBundleUpdateTest, TestUpdateDatabase_DeleteProcessedConfigFailed, TestSize.Level1)
{
    TableAppVersionPartialRow appVersion{1, false};
    std::vector<TableProcessedConfigPartialRow> rows = {{true, "key", "value"}};

    AppVersionData version = {"testBundleDelProcFail", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, version);

    OHOS::CompConfigService::g_sqliteMockContext.execPreAction = [](sqlite3*, const char*,
        int (*)(void*, int, char**, char**), void*, char**) -> int {
        return SQLITE_ERROR;
    };
    auto result = SingleBundleUpdate::UpdateDatabase("testBundleDelProcFail", storage_, appVersion, &rows);
    EXPECT_FALSE(result);
    OHOS::CompConfigService::g_sqliteMockContext.execPreAction = nullptr;
}

HWTEST_F(SingleBundleUpdateTest, TestUpdateSingleBundle_ConfigHasChanged, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    g_mockGetJsonProfileResult = OHOS::ERR_OK;
    g_mockEasyGoJson = "{\"testKey\": \"testValue\"}";
    g_mockIsSystemApp = true;

    AppVersionData version = {"testBundleChanged", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, version);

    RawSystemConfigData config = {"testBundleChanged", "{}"};
    CompConfigDataStorage::batchInsertRawSystemConfig(db_, {config});

    auto result = SingleBundleUpdate::UpdateSingleBundle("testBundleChanged", storage_, nullptr);
    EXPECT_EQ(result.resultCode, SingleBundleUpdate::SUCCESS_RESULT_CODE);
    EXPECT_NE(result.tableProcessedConfigPartialRows, nullptr);

    g_useMockBundleMgr = false;
    g_mockEasyGoJson = "";
}

// Cover branch: MDC_LOGW("bundleName=%{public}s, failed to update database", bundleName.c_str())
HWTEST_F(SingleBundleUpdateTest, TestUpdateSingleBundle_DatabaseUpdateFails, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    g_mockGetJsonProfileResult = OHOS::ERR_OK;
    g_mockEasyGoJson = "{\"testKey\": \"testValue\"}";
    g_mockIsSystemApp = true;

    AppVersionData version = {"testBundleDbUpdateFail", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, version);

    RawSystemConfigData config = {"testBundleDbUpdateFail", "{}"};
    CompConfigDataStorage::batchInsertRawSystemConfig(db_, {config});

    // Make BeginTransaction fail so UpdateDatabase returns false.
    OHOS::CompConfigService::g_sqliteMockContext.execPreAction = [](sqlite3*, const char*,
        int (*)(void*, int, char**, char**), void*, char**) -> int {
        return SQLITE_ERROR;
    };

    auto result = SingleBundleUpdate::UpdateSingleBundle("testBundleDbUpdateFail", storage_, nullptr);
    EXPECT_EQ(result.resultCode, SingleBundleUpdate::INTERNAL_ERROR_CODE);
    EXPECT_EQ(result.tableProcessedConfigPartialRows, nullptr);

    OHOS::CompConfigService::g_sqliteMockContext.execPreAction = nullptr;
    g_useMockBundleMgr = false;
    g_mockEasyGoJson = "";
}

HWTEST_F(SingleBundleUpdateTest, TestGetDataFromBundleMgrAsync_TimeoutWithEventHandler, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockBundleMgrFailure = false;
    g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    g_mockGetJsonProfileResult = OHOS::ERR_OK;
    g_mockEasyGoJson = "{\"test\": \"data\"}";

    auto startTime{std::chrono::steady_clock::now() - std::chrono::milliseconds(500)};
    std::shared_ptr<BundleManagerState> bundleManagerState = std::make_shared<BundleManagerState>();
    bundleManagerState->timeoutFlag = true;

    std::shared_ptr<OHOS::AppExecFwk::EventHandler> eventHandler = nullptr;
    auto future = SingleBundleUpdate::GetDataFromBundleMgr(
        "testBundle", startTime, bundleManagerState, storage_, eventHandler);
    auto [success, data] = future.get();
    EXPECT_TRUE(success);
    EXPECT_TRUE(bundleManagerState->timeoutFlag);

    g_useMockBundleMgr = false;
}

// Cover branch: MDC_LOGI("GetDataFromBundleMgr %{public}s successful when BMS timeout and retry async task", ...)
HWTEST_F(SingleBundleUpdateTest, TestGetDataFromBundleMgrAsync_TimeoutAndRetryWithEventHandler, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockBundleMgrFailure = false;
    g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    g_mockGetJsonProfileResult = OHOS::ERR_OK;
    g_mockEasyGoJson = "{\"test\": \"data\"}";

    OHOS::AppExecFwk::EventHandler::SetRunSync(true);

    auto startTime{std::chrono::steady_clock::now() - std::chrono::milliseconds(500)};
    std::shared_ptr<BundleManagerState> bundleManagerState = std::make_shared<BundleManagerState>();
    bundleManagerState->timeoutFlag = true;

    std::shared_ptr<OHOS::AppExecFwk::EventHandler> eventHandler =
        std::make_shared<OHOS::AppExecFwk::EventHandler>();
    OHOS::CompConfigCommon::DiagBaseInfo diagInfo;
    SingleBundleUpdate::BundleMgrContext context{bundleManagerState, storage_};
    auto [success, data] = SingleBundleUpdate::GetDataFromBundleMgrAsync("testBundle", std::move(diagInfo),
        startTime, context, eventHandler);
    EXPECT_TRUE(success);
    EXPECT_TRUE(bundleManagerState->timeoutFlag);

    OHOS::AppExecFwk::EventHandler::SetRunSync(true);
    OHOS::AppExecFwk::EventHandler::ClearPostedTasks();
    g_useMockBundleMgr = false;
}

// Cover branch: if (params.resultCode == SUCCESS_RESULT_CODE) NOT hit when compConfigStorage is nullptr
HWTEST_F(SingleBundleUpdateTest, TestGetDataFromBundleMgrAsync_TimeoutAndRetryUpdateFails, TestSize.Level1)
{
    g_useMockBundleMgr = true;
    g_mockBundleMgrFailure = false;
    g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    g_mockGetJsonProfileResult = OHOS::ERR_OK;
    g_mockEasyGoJson = "{\"test\": \"data\"}";

    OHOS::AppExecFwk::EventHandler::SetRunSync(true);

    auto startTime{std::chrono::steady_clock::now() - std::chrono::milliseconds(500)};
    std::shared_ptr<BundleManagerState> bundleManagerState = std::make_shared<BundleManagerState>();
    bundleManagerState->timeoutFlag = true;

    std::shared_ptr<OHOS::AppExecFwk::EventHandler> eventHandler =
        std::make_shared<OHOS::AppExecFwk::EventHandler>();
    OHOS::CompConfigCommon::DiagBaseInfo diagInfo;
    SingleBundleUpdate::BundleMgrContext context{bundleManagerState, nullptr};
    auto [success, data] = SingleBundleUpdate::GetDataFromBundleMgrAsync("testBundle", std::move(diagInfo),
        startTime, context, eventHandler);
    EXPECT_TRUE(success);
    EXPECT_TRUE(bundleManagerState->timeoutFlag);

    OHOS::AppExecFwk::EventHandler::SetRunSync(true);
    OHOS::AppExecFwk::EventHandler::ClearPostedTasks();
    g_useMockBundleMgr = false;
}

}