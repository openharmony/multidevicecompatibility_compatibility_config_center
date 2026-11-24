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
#include <vector>
#include <map>
#include <filesystem>
#include "bundle_correction_processor.h"
#include "comp_config_storage.h"
#include "service_error_info.h"

#include "comp_config_service_test_mock.h"
#include "mock/bundle_config_processor_mock.h"

using namespace testing;
using namespace testing::ext;
using CompConfigServiceStatus = OHOS::CompConfigService::CompConfigServiceStatus;
using namespace OHOS::CompConfigService;

namespace fs = std::filesystem;

class BundleCorrectionProcessorTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static std::string testDbPath_;
    static std::shared_ptr<CompConfigStorage> storage_;
};

std::string BundleCorrectionProcessorTest::testDbPath_ = "/data/local/tmp/bundle_correction_processor_test.db";
std::shared_ptr<CompConfigStorage> BundleCorrectionProcessorTest::storage_ = nullptr;

void BundleCorrectionProcessorTest::SetUpTestCase()
{
    if (fs::exists(testDbPath_)) {
        fs::remove(testDbPath_);
    }
    storage_ = std::make_shared<CompConfigStorage>(testDbPath_.c_str());
}

void BundleCorrectionProcessorTest::TearDownTestCase()
{
    storage_ = nullptr;
    if (fs::exists(testDbPath_)) {
        fs::remove(testDbPath_);
    }
}

void BundleCorrectionProcessorTest::SetUp()
{
    if (storage_) {
        storage_->ClearAppVersionTable();
        storage_->ClearProcessedConfigTable();
        storage_->ClearRawSystemConfigTable();
    }
}

void BundleCorrectionProcessorTest::TearDown() {}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_Empty, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    std::vector<std::string> currentBundles;
    std::vector<std::string> storedBundles;
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;

    processor.DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);
    
    EXPECT_TRUE(deleteList.empty());
    EXPECT_TRUE(newList.empty());
    EXPECT_TRUE(appVersionUpdateList.empty());
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_AllNew, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    std::vector<std::string> currentBundles = {"bundleA", "bundleB", "bundleC"};
    std::vector<std::string> storedBundles;
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;

    processor.DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);
    
    EXPECT_TRUE(deleteList.empty());
    EXPECT_EQ(newList.size(), 3);
    EXPECT_TRUE(appVersionUpdateList.empty());
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_AllDeleted, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    std::vector<std::string> currentBundles;
    std::vector<std::string> storedBundles = {"bundleA", "bundleB"};
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;

    processor.DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);
    
    EXPECT_EQ(deleteList.size(), 2);
    EXPECT_TRUE(newList.empty());
    EXPECT_TRUE(appVersionUpdateList.empty());
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_UpdateVersion, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    processor.currentBundleVersionMap_["bundleA"] = {"bundleA", 2, false};
    processor.storedAppVersionMap_["bundleA"] = {"bundleA", 1, false};
    
    std::vector<std::string> currentBundles = {"bundleA"};
    std::vector<std::string> storedBundles = {"bundleA"};
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;

    processor.DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);
    
    EXPECT_TRUE(deleteList.empty());
    EXPECT_TRUE(newList.empty());
    EXPECT_EQ(appVersionUpdateList.size(), 1);
    EXPECT_EQ(appVersionUpdateList[0], "bundleA");
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_Mixed, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    processor.currentBundleVersionMap_["bundleA"] = {"bundleA", 1, false};
    processor.currentBundleVersionMap_["bundleC"] = {"bundleC", 1, false};
    processor.storedAppVersionMap_["bundleA"] = {"bundleA", 1, false};
    processor.storedAppVersionMap_["bundleB"] = {"bundleB", 1, false};
    
    std::vector<std::string> currentBundles = {"bundleA", "bundleC"};
    std::vector<std::string> storedBundles = {"bundleA", "bundleB"};
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;

    processor.DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);
    
    EXPECT_EQ(deleteList.size(), 1);
    EXPECT_EQ(deleteList[0], "bundleB");
    EXPECT_EQ(newList.size(), 1);
    EXPECT_EQ(newList[0], "bundleC");
    EXPECT_EQ(appVersionUpdateList.size(), 1);
    EXPECT_EQ(appVersionUpdateList[0], "bundleA");
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_BothHaveProfileOverride, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    processor.currentBundleVersionMap_["bundleA"] = {"bundleA", 2, true};
    processor.storedAppVersionMap_["bundleA"] = {"bundleA", 1, true};
    
    std::vector<std::string> currentBundles = {"bundleA"};
    std::vector<std::string> storedBundles = {"bundleA"};
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;

    processor.DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);
    
    EXPECT_EQ(deleteList.size(), 1);
    EXPECT_EQ(newList.size(), 1);
    EXPECT_TRUE(appVersionUpdateList.empty());
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_StoredTrueCurrentFalse, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    processor.currentBundleVersionMap_["bundleA"] = {"bundleA", 2, false};
    processor.storedAppVersionMap_["bundleA"] = {"bundleA", 1, true};
    
    std::vector<std::string> currentBundles = {"bundleA"};
    std::vector<std::string> storedBundles = {"bundleA"};
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;

    processor.DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);
    
    EXPECT_EQ(deleteList.size(), 1);
    EXPECT_EQ(newList.size(), 1);
    EXPECT_TRUE(appVersionUpdateList.empty());
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_StoredFalseCurrentTrue, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    processor.currentBundleVersionMap_["bundleA"] = {"bundleA", 2, true};
    processor.storedAppVersionMap_["bundleA"] = {"bundleA", 1, false};
    
    std::vector<std::string> currentBundles = {"bundleA"};
    std::vector<std::string> storedBundles = {"bundleA"};
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;

    processor.DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);
    
    EXPECT_EQ(deleteList.size(), 1);
    EXPECT_EQ(newList.size(), 1);
    EXPECT_TRUE(appVersionUpdateList.empty());
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffBundles_CommonBundles, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    std::vector<std::string> currentBundles = {"bundleA", "bundleB", "bundleC"};
    std::vector<std::string> storedBundles = {"bundleB", "bundleC", "bundleD"};
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;
    
    processor.DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);
    
    EXPECT_EQ(deleteList.size(), 1);
    EXPECT_EQ(deleteList[0], "bundleD");
    EXPECT_EQ(newList.size(), 1);
    EXPECT_EQ(newList[0], "bundleA");
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_SingleNew, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    std::vector<std::string> currentBundles = {"bundleA"};
    std::vector<std::string> storedBundles;
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;

    processor.DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);
    
    EXPECT_TRUE(deleteList.empty());
    EXPECT_EQ(newList.size(), 1);
    EXPECT_TRUE(appVersionUpdateList.empty());
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_SingleDeleted, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    std::vector<std::string> currentBundles;
    std::vector<std::string> storedBundles = {"bundleA"};
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;

    processor.DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);
    
    EXPECT_EQ(deleteList.size(), 1);
    EXPECT_TRUE(newList.empty());
    EXPECT_TRUE(appVersionUpdateList.empty());
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_TwoCommon, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    processor.currentBundleVersionMap_["bundleA"] = {"bundleA", 1, false};
    processor.currentBundleVersionMap_["bundleB"] = {"bundleB", 1, false};
    processor.storedAppVersionMap_["bundleA"] = {"bundleA", 1, false};
    processor.storedAppVersionMap_["bundleB"] = {"bundleB", 1, false};
    
    std::vector<std::string> currentBundles = {"bundleA", "bundleB"};
    std::vector<std::string> storedBundles = {"bundleA", "bundleB"};
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;

    processor.DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);
    
    EXPECT_TRUE(deleteList.empty());
    EXPECT_TRUE(newList.empty());
    EXPECT_EQ(appVersionUpdateList.size(), 2);
}

HWTEST_F(BundleCorrectionProcessorTest, TestProcessCorrectionLists_EmptyAllLists, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;
    
    auto result = processor.ProcessCorrectionLists(deleteList, newList, appVersionUpdateList);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestProcessCorrectionLists_NewBundles, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    
    std::vector<std::string> deleteList;
    std::vector<std::string> newList = {"newBundle"};
    std::vector<std::string> appVersionUpdateList;
    
    auto result = processor.ProcessCorrectionLists(deleteList, newList, appVersionUpdateList);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_Empty, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    std::vector<std::string> deleteList;
    std::vector<std::string> systemAppBundles;
    
    auto result = processor.HandleDeleteList(deleteList, systemAppBundles);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_WithSystemApps, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    processor.storedAppVersionMap_["systemApp"] = {"systemApp", 1, false};
    std::vector<std::string> deleteList = {"bundleA"};
    std::vector<std::string> systemAppBundles = {"systemApp"};
    
    auto result = processor.HandleDeleteList(deleteList, systemAppBundles);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    
    auto finalDeleteList = processor.GetStoredAppVersionMap();
    EXPECT_TRUE(finalDeleteList.find("systemApp") != finalDeleteList.end());
}

HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_SystemAppAlreadyInDeleteList, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    processor.storedAppVersionMap_["systemApp"] = {"systemApp", 1, false};
    std::vector<std::string> deleteList = {"systemApp", "bundleA"};
    std::vector<std::string> systemAppBundles = {"systemApp"};
    
    auto result = processor.HandleDeleteList(deleteList, systemAppBundles);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestGetStoredAppVersionMap, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    processor.storedAppVersionMap_["bundle1"] = {"bundle1", 1, false};
    
    auto result = processor.GetStoredAppVersionMap();
    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result["bundle1"].bundleName, "bundle1");
}

HWTEST_F(BundleCorrectionProcessorTest, TestGetCurrentBundleVersionMap, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    processor.currentBundleVersionMap_["bundle1"] = {"bundle1", 2, true};
    
    auto result = processor.GetCurrentBundleVersionMap();
    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result["bundle1"].versionCode, 2);
}

HWTEST_F(BundleCorrectionProcessorTest, TestBundleCorrectionProcessor_InvalidStorage, TestSize.Level1)
{
    std::string invalidDbPath = "/proc/invalid_path/test.db";
    auto invalidStorage = std::make_shared<CompConfigStorage>(invalidDbPath.c_str());
    BundleCorrectionProcessor processor(invalidStorage);
    
    auto result = processor.PerformBundleCorrection();
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestProcessCorrectionLists_DeleteList, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    processor.storedAppVersionMap_["deleteBundle"] = {"deleteBundle", 1, false};
    
    std::vector<AppVersionData> versions = {
        {"deleteBundle", 1, false}
    };
    storage_->BatchInsertOrUpdateAppVersion(versions);
    
    std::vector<ProcessedConfigData> configs = {
        {"deleteBundle", true, "key", "value"}
    };
    storage_->BatchInsertProcessedConfig(configs);
    
    std::vector<std::string> deleteList = {"deleteBundle"};
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;
    
    auto result = processor.ProcessCorrectionLists(deleteList, newList, appVersionUpdateList);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestProcessCorrectionLists_AppVersionUpdate, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    processor.currentBundleVersionMap_["updateBundle"] = {"updateBundle", 2, true};
    processor.storedAppVersionMap_["updateBundle"] = {"updateBundle", 1, false};
    
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList = {"updateBundle"};
    
    auto result = processor.ProcessCorrectionLists(deleteList, newList, appVersionUpdateList);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestLoadCurrentBundleInfo_ParseBundleInfoFailure, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("Failed to parse current bundle info, ret: %{public}d", ...)
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    g_mockParseBundleInfoResult = CompConfigServiceStatus::DB_ERROR;
    auto result = processor.LoadCurrentBundleInfo();
    EXPECT_NE(result, CompConfigServiceStatus::OK);
    g_mockParseBundleInfoResult = CompConfigServiceStatus::OK;
}

HWTEST_F(BundleCorrectionProcessorTest, TestLoadCurrentBundleInfo_BuildDeveloperConfigFailure, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("Failed to get developer config, ret: %{public}d", ...)
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    g_mockBuildDeveloperConfigResult = CompConfigServiceStatus::DB_ERROR;
    auto result = processor.LoadCurrentBundleInfo();
    EXPECT_NE(result, CompConfigServiceStatus::OK);
    g_mockBuildDeveloperConfigResult = CompConfigServiceStatus::OK;
}

HWTEST_F(BundleCorrectionProcessorTest, TestLoadCurrentBundleInfo_GenerateAndSaveAppVersionsFailure, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("Failed to generate current bundle version map, ret: %{public}d", ...)
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    g_mockGenerateAndSaveAppVersionsResult = CompConfigServiceStatus::DB_ERROR;
    auto result = processor.LoadCurrentBundleInfo();
    EXPECT_NE(result, CompConfigServiceStatus::OK);
    g_mockGenerateAndSaveAppVersionsResult = CompConfigServiceStatus::OK;
}

HWTEST_F(BundleCorrectionProcessorTest, TestLoadCurrentBundleInfo_SuccessWithAppVersions, TestSize.Level1)
{
    // Cover branch: currentBundleVersionMap_[appVersion.bundleName] = data; (success path)
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    g_mockAppVersionList = {
        {"bundle1", 1, false},
        {"bundle2", 2, true}
    };
    auto result = processor.LoadCurrentBundleInfo();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    auto map = processor.GetCurrentBundleVersionMap();
    EXPECT_EQ(map.size(), 2);
    EXPECT_EQ(map["bundle1"].versionCode, 1);
    EXPECT_EQ(map["bundle2"].versionCode, 2);
    g_mockAppVersionList = {};
}

HWTEST_F(BundleCorrectionProcessorTest, TestLoadStoredAppVersions_WithData, TestSize.Level1)
{
    // Cover branch: storedAppVersionMap_[appVersion.bundleName] = appVersion; (success path)
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        storage_);
    
    std::vector<AppVersionData> versions = {
        {"storedBundle1", 1, false},
        {"storedBundle2", 3, true}
    };
    storage_->BatchInsertOrUpdateAppVersion(versions);
    auto result = processor.LoadStoredAppVersions();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    auto map = processor.GetStoredAppVersionMap();
    EXPECT_EQ(map["storedBundle1"].versionCode, 1);
    EXPECT_EQ(map["storedBundle2"].versionCode, 3);
}

HWTEST_F(BundleCorrectionProcessorTest, TestProcessCorrectionLists_BatchUpdateAppVersionFailure, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("Failed to batch update app versions, ret: %{public}d", ...)
    std::string invalidDbPath = "/proc/invalid_path/test.db";
    auto invalidStorage = std::make_shared<CompConfigStorage>(invalidDbPath.c_str());
    OHOS::CompConfigService::BundleCorrectionProcessor processor(invalidStorage);
    processor.currentBundleVersionMap_["updateBundle"] = {"updateBundle", 2, true};
    
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList = {"updateBundle"};
    
    auto result = processor.ProcessCorrectionLists(deleteList, newList, appVersionUpdateList);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_BatchDeleteAppVersionFailure_Mock, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("Failed to delete app versions, ret: %{public}d", ...)
    std::string invalidDbPath = "/proc/invalid_path/test.db";
    auto invalidStorage = std::make_shared<CompConfigStorage>(invalidDbPath.c_str());
    OHOS::CompConfigService::BundleCorrectionProcessor processor(invalidStorage);
    processor.storedAppVersionMap_["deleteBundle"] = {"deleteBundle", 1, false};
    
    std::vector<std::string> deleteList = {"deleteBundle"};
    std::vector<std::string> systemAppBundles;
    
    auto result = processor.HandleDeleteList(deleteList, systemAppBundles);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_BatchDeleteProcessedConfigFailure_Mock, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("Failed to delete processed configs, ret: %{public}d", ...)
    std::string invalidDbPath = "/proc/invalid_path/test.db";
    auto invalidStorage = std::make_shared<CompConfigStorage>(invalidDbPath.c_str());
    OHOS::CompConfigService::BundleCorrectionProcessor processor(invalidStorage);
    processor.storedAppVersionMap_["deleteBundle"] = {"deleteBundle", 1, false};
    
    std::vector<std::string> deleteList = {"deleteBundle"};
    std::vector<std::string> systemAppBundles;
    
    auto result = processor.HandleDeleteList(deleteList, systemAppBundles);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_CommitTransactionFailure, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("Failed to commit transaction, ret: %{public}d", ...)
    std::string invalidDbPath = "/proc/invalid_path/test.db";
    auto invalidStorage = std::make_shared<CompConfigStorage>(invalidDbPath.c_str());
    OHOS::CompConfigService::BundleCorrectionProcessor processor(invalidStorage);
    processor.storedAppVersionMap_["deleteBundle"] = {"deleteBundle", 1, false};
    
    std::vector<std::string> deleteList = {"deleteBundle"};
    std::vector<std::string> systemAppBundles;
    
    auto result = processor.HandleDeleteList(deleteList, systemAppBundles);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestPerformBundleCorrection_CompareAndCorrectBundlesFailure, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("Failed to compare and correct bundles, ret: %{public}d", ...)
    std::string invalidDbPath = "/proc/invalid_path/test.db";
    auto invalidStorage = std::make_shared<CompConfigStorage>(invalidDbPath.c_str());
    OHOS::CompConfigService::BundleCorrectionProcessor processor(invalidStorage);
    
    processor.currentBundleVersionMap_["bundle1"] = {"bundle1", 1, false};
    processor.storedAppVersionMap_["bundle1"] = {"bundle1", 1, true};
    
    auto result = processor.CompareAndCorrectBundles();
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestPerformBundleCorrection_Success, TestSize.Level1)
{
    // Cover branch: MDC_LOGI("Completed bundle correction process successfully");
    OHOS::CompConfigService::BundleCorrectionProcessor processor(storage_);
    
    g_mockAppVersionList = {};
    auto result = processor.PerformBundleCorrection();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_OnlyCurrentWithProfile, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    processor.currentBundleVersionMap_["bundleA"] = {"bundleA", 1, true};
    
    std::vector<std::string> currentBundles = {"bundleA"};
    std::vector<std::string> storedBundles;
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;
    
    processor.DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);
    
    EXPECT_TRUE(deleteList.empty());
    EXPECT_EQ(newList.size(), 1);
    EXPECT_TRUE(appVersionUpdateList.empty());
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_OnlyStoredWithProfile, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    processor.storedAppVersionMap_["bundleA"] = {"bundleA", 1, true};
    
    std::vector<std::string> currentBundles;
    std::vector<std::string> storedBundles = {"bundleA"};
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;
    
    processor.DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);
    
    EXPECT_EQ(deleteList.size(), 1);
    EXPECT_TRUE(newList.empty());
    EXPECT_TRUE(appVersionUpdateList.empty());
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_CommonWithBothNoProfile, TestSize.Level1)
{
    BundleCorrectionProcessor processor(storage_);
    processor.currentBundleVersionMap_["bundleA"] = {"bundleA", 1, false};
    processor.storedAppVersionMap_["bundleA"] = {"bundleA", 1, false};
    
    std::vector<std::string> currentBundles = {"bundleA"};
    std::vector<std::string> storedBundles = {"bundleA"};
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;
    
    processor.DiffAndClassifyBundles(currentBundles, storedBundles, deleteList, newList, appVersionUpdateList);
    
    EXPECT_TRUE(deleteList.empty());
    EXPECT_TRUE(newList.empty());
    EXPECT_EQ(appVersionUpdateList.size(), 1);
}
