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
#include <sqlite3.h>
#include <memory>
#include <string>
#include "bundle_correction_processor.h"
#include "comp_config_storage.h"
#include "compconfigstorage.h"
#include "service_error_info.h"

#include "comp_config_service_test_mock.h"
#include "mock/mock_storage.h"
#include "mock/bundle_config_processor_mock.h"

using namespace testing;
using namespace testing::ext;
using CompConfigServiceStatus = OHOS::CompConfigService::CompConfigServiceStatus;
using namespace OHOS::CompConfigDataStorage;
using namespace OHOS::CompConfigService;

class BundleCorrectionProcessorTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static std::shared_ptr<sqlite3> db_;
};

std::shared_ptr<sqlite3> BundleCorrectionProcessorTest::db_ = nullptr;

void BundleCorrectionProcessorTest::SetUpTestCase()
{
    sqlite3 *rawDb = nullptr;
    int ret = sqlite3_open(":memory:", &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    db_ = std::shared_ptr<sqlite3>(rawDb, sqlite3_close);

    CompConfigDataStorage::createAppVersionTable(db_);
    CompConfigDataStorage::createProcessedConfigTable(db_);
}

void BundleCorrectionProcessorTest::TearDownTestCase()
{
    db_ = nullptr;
}

void BundleCorrectionProcessorTest::SetUp() {}

void BundleCorrectionProcessorTest::TearDown() {}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_Empty, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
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
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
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
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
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
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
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
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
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
 
HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_Empty, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    std::vector<std::string> deleteList;
    std::vector<std::string> systemAppBundles;
    
    auto result = processor.HandleDeleteList(db_, deleteList, systemAppBundles);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}
 
HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_Single, TestSize.Level1)
{
    AppVersionData version = {"deleteBundle", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, version);
    
    OHOS::CompConfigDataStorage::ProcessedConfigData config;
    config.bundle_name = "deleteBundle";
    config.is_app_space_visible = true;
    config.key_name = "testKey";
    config.value = "{}";
    CompConfigDataStorage::insertProcessedConfig(db_, config);
    
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    processor.storedAppVersionMap_["deleteBundle"] = version;
    std::vector<std::string> deleteList = {"deleteBundle"};
    std::vector<std::string> systemAppBundles;
    
    auto result = processor.HandleDeleteList(db_, deleteList, systemAppBundles);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    
    AppVersionData resultVersion;
    auto getRet = CompConfigDataStorage::getAppVersionByBundle(db_, "deleteBundle", resultVersion);
    EXPECT_EQ(getRet, CompConfigServiceStatus::NOT_FOUND);
}
 
HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_Multiple, TestSize.Level1)
{
    for (int i = 0; i < 3; i++) {
        std::string bundleName = "deleteMulti" + std::to_string(i);
        CompConfigDataStorage::insertAppVersion(db_, {bundleName, 1, false});
        
        OHOS::CompConfigDataStorage::ProcessedConfigData config;
        config.bundle_name = bundleName;
        config.is_app_space_visible = true;
        config.key_name = "testKey";
        config.value = "{}";
        CompConfigDataStorage::insertProcessedConfig(db_, config);
    }
    
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    processor.storedAppVersionMap_["deleteMulti0"] = {"deleteMulti0", 1, false};
    processor.storedAppVersionMap_["deleteMulti1"] = {"deleteMulti1", 1, false};
    processor.storedAppVersionMap_["deleteMulti2"] = {"deleteMulti2", 1, false};
    std::vector<std::string> deleteList = {"deleteMulti0", "deleteMulti1", "deleteMulti2"};
    std::vector<std::string> systemAppBundles;
    
    auto result = processor.HandleDeleteList(db_, deleteList, systemAppBundles);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}
 
HWTEST_F(BundleCorrectionProcessorTest, TestProcessCorrectionLists_NewBundles, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    std::vector<std::string> deleteList;
    std::vector<std::string> newList = {"newBundle"};
    std::vector<std::string> appVersionUpdateList;
    
    auto result = processor.ProcessCorrectionLists(db_, deleteList, newList, appVersionUpdateList);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}
 
HWTEST_F(BundleCorrectionProcessorTest, TestProcessCorrectionLists_UpdateVersions, TestSize.Level1)
{
    AppVersionData oldVersion = {"updateBundle", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, oldVersion);
    
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    processor.currentBundleVersionMap_["updateBundle"] = {"updateBundle", 2, true};
    
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList = {"updateBundle"};
    
    auto result = processor.ProcessCorrectionLists(db_, deleteList, newList, appVersionUpdateList);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    
    AppVersionData resultVersion;
    CompConfigDataStorage::getAppVersionByBundle(db_, "updateBundle", resultVersion);
    EXPECT_EQ(resultVersion.version_code, 2);
    EXPECT_EQ(resultVersion.has_profile_override, true);
}

HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_WithSystemApps, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    processor.storedAppVersionMap_["systemApp"] = {"systemApp", 1, false};
    std::vector<std::string> deleteList = {"bundleA"};
    std::vector<std::string> systemAppBundles = {"systemApp"};
    
    auto result = processor.HandleDeleteList(db_, deleteList, systemAppBundles);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    
    auto finalDeleteList = processor.storedAppVersionMap_;
    EXPECT_TRUE(finalDeleteList.find("systemApp") != finalDeleteList.end());
}

HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_SystemAppAlreadyInDeleteList, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    processor.storedAppVersionMap_["systemApp"] = {"systemApp", 1, false};
    std::vector<std::string> deleteList = {"systemApp", "bundleA"};
    std::vector<std::string> systemAppBundles = {"systemApp"};
    
    auto result = processor.HandleDeleteList(db_, deleteList, systemAppBundles);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_BothHaveProfileOverride, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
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
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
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
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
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

HWTEST_F(BundleCorrectionProcessorTest, TestProcessCorrectionLists_EmptyAllLists, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;
    
    auto result = processor.ProcessCorrectionLists(db_, deleteList, newList, appVersionUpdateList);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestProcessCorrectionLists_NewAndUpdate, TestSize.Level1)
{
    AppVersionData oldVersion = {"updateBundle", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, oldVersion);
    
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    processor.currentBundleVersionMap_["updateBundle"] = {"updateBundle", 2, true};
    
    std::vector<std::string> deleteList;
    std::vector<std::string> newList = {"newBundle"};
    std::vector<std::string> appVersionUpdateList = {"updateBundle"};
    
    auto result = processor.ProcessCorrectionLists(db_, deleteList, newList, appVersionUpdateList);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestProcessCorrectionLists_UpdateEmpty, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;
    
    auto result = processor.ProcessCorrectionLists(db_, deleteList, newList, appVersionUpdateList);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestCompareAndCorrectBundles_EmptyMaps, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    auto result = processor.CompareAndCorrectBundles(db_);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestCompareAndCorrectBundles_OnlyCurrent, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    processor.currentBundleVersionMap_["bundleA"] = {"bundleA", 1, false};
    
    auto result = processor.CompareAndCorrectBundles(db_);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestCompareAndCorrectBundles_OnlyStored, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    processor.storedAppVersionMap_["bundleA"] = {"bundleA", 1, false};
    
    auto result = processor.CompareAndCorrectBundles(db_);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffBundles_CommonBundles, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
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

HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_BatchDeleteAppVersionFailure, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    processor.storedAppVersionMap_["deleteBundle"] = {"deleteBundle", 1, false};
    std::vector<std::string> deleteList = {"deleteBundle"};
    std::vector<std::string> systemAppBundles;
    
    std::shared_ptr<sqlite3> nullDb = nullptr;
    auto result = processor.HandleDeleteList(nullDb, deleteList, systemAppBundles);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_BatchDeleteProcessedConfigFailure, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    processor.storedAppVersionMap_["deleteBundle"] = {"deleteBundle", 1, false};
    std::vector<std::string> deleteList = {"deleteBundle"};
    std::vector<std::string> systemAppBundles;
    
    std::shared_ptr<sqlite3> nullDb = nullptr;
    auto result = processor.HandleDeleteList(nullDb, deleteList, systemAppBundles);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestProcessCorrectionLists_DeleteFailure, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    std::vector<std::string> deleteList = {"someBundle"};
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList;
    
    std::shared_ptr<sqlite3> nullDb = nullptr;
    auto result = processor.ProcessCorrectionLists(nullDb, deleteList, newList, appVersionUpdateList);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestLoadStoredAppVersions_Failure, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    std::shared_ptr<sqlite3> nullDb = nullptr;
    auto result = processor.LoadStoredAppVersions(nullDb);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_CommitFailure, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    processor.storedAppVersionMap_["deleteBundle"] = {"deleteBundle", 1, false};
    std::vector<std::string> deleteList = {"deleteBundle"};
    std::vector<std::string> systemAppBundles;
    
    AppVersionData version = {"deleteBundle", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, version);
    
    ProcessedConfigData config;
    config.bundle_name = "deleteBundle";
    config.is_app_space_visible = true;
    config.key_name = "testKey";
    config.value = "{}";
    CompConfigDataStorage::insertProcessedConfig(db_, config);
    
    std::shared_ptr<sqlite3> nullDb = nullptr;
    auto result = processor.HandleDeleteList(nullDb, deleteList, systemAppBundles);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestDiffAndClassifyBundles_SingleNew, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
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
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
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
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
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

HWTEST_F(BundleCorrectionProcessorTest, TestProcessCorrectionLists_DeleteAndNew, TestSize.Level1)
{
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    std::vector<std::string> deleteList = {"deleteBundle"};
    std::vector<std::string> newList = {"newBundle"};
    std::vector<std::string> appVersionUpdateList;
    
    auto result = processor.ProcessCorrectionLists(db_, deleteList, newList, appVersionUpdateList);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestProcessCorrectionLists_AllThreeNonEmpty, TestSize.Level1)
{
    AppVersionData oldVersion = {"updateBundle", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, oldVersion);
    
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    processor.currentBundleVersionMap_["updateBundle"] = {"updateBundle", 2, true};
    
    std::vector<std::string> deleteList = {"deleteBundle"};
    std::vector<std::string> newList = {"newBundle"};
    std::vector<std::string> appVersionUpdateList = {"updateBundle"};
    
    auto result = processor.ProcessCorrectionLists(db_, deleteList, newList, appVersionUpdateList);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}

HWTEST_F(BundleCorrectionProcessorTest, TestLoadCurrentBundleInfo_ParseBundleInfoFailure, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("Failed to parse current bundle info, ret: %{public}d", ...)
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    g_mockParseBundleInfoResult = CompConfigServiceStatus::DB_ERROR;
    auto result = processor.LoadCurrentBundleInfo(db_);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
    g_mockParseBundleInfoResult = CompConfigServiceStatus::OK;
}

HWTEST_F(BundleCorrectionProcessorTest, TestLoadCurrentBundleInfo_BuildDeveloperConfigFailure, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("Failed to get developer config, ret: %{public}d", ...)
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    g_mockBuildDeveloperConfigResult = CompConfigServiceStatus::DB_ERROR;
    auto result = processor.LoadCurrentBundleInfo(db_);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
    g_mockBuildDeveloperConfigResult = CompConfigServiceStatus::OK;
}

HWTEST_F(BundleCorrectionProcessorTest, TestLoadCurrentBundleInfo_GenerateAndSaveAppVersionsFailure, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("Failed to generate current bundle version map, ret: %{public}d", ...)
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    g_mockGenerateAndSaveAppVersionsResult = CompConfigServiceStatus::DB_ERROR;
    auto result = processor.LoadCurrentBundleInfo(db_);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
    g_mockGenerateAndSaveAppVersionsResult = CompConfigServiceStatus::OK;
}

HWTEST_F(BundleCorrectionProcessorTest, TestLoadCurrentBundleInfo_SuccessWithAppVersions, TestSize.Level1)
{
    // Cover branch: currentBundleVersionMap_[appVersion.bundle_name] = data; (success path)
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    g_mockAppVersionList = {
        {"bundle1", 1, false},
        {"bundle2", 2, true}
    };
    auto result = processor.LoadCurrentBundleInfo(db_);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    auto map = processor.GetCurrentBundleVersionMap();
    EXPECT_EQ(map.size(), 2);
    EXPECT_EQ(map["bundle1"].version_code, 1);
    EXPECT_EQ(map["bundle2"].version_code, 2);
    g_mockAppVersionList = {};
}

HWTEST_F(BundleCorrectionProcessorTest, TestLoadStoredAppVersions_WithData, TestSize.Level1)
{
    // Cover branch: storedAppVersionMap_[appVersion.bundle_name] = appVersion; (success path)
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    g_useMockStorage = true;
    g_mockAppVersionData = {
        {"storedBundle1", 1, false},
        {"storedBundle2", 3, true}
    };
    auto result = processor.LoadStoredAppVersions(db_);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    auto map = processor.GetStoredAppVersionMap();
    EXPECT_EQ(map.size(), 2);
    EXPECT_EQ(map["storedBundle1"].version_code, 1);
    EXPECT_EQ(map["storedBundle2"].version_code, 3);
    g_mockAppVersionData = {};
    g_useMockStorage = false;
}

HWTEST_F(BundleCorrectionProcessorTest, TestProcessCorrectionLists_BatchUpdateAppVersionFailure, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("Failed to batch update app versions, ret: %{public}d", ...)
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    processor.currentBundleVersionMap_["updateBundle"] = {"updateBundle", 2, true};
    
    std::vector<std::string> deleteList;
    std::vector<std::string> newList;
    std::vector<std::string> appVersionUpdateList = {"updateBundle"};
    
    g_useMockBatchInsertOrUpdateAppVersionFailure = true;
    auto result = processor.ProcessCorrectionLists(db_, deleteList, newList, appVersionUpdateList);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
    g_useMockBatchInsertOrUpdateAppVersionFailure = false;
}

HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_BatchDeleteAppVersionFailure_Mock, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("Failed to delete app versions, ret: %{public}d", ...)
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    processor.storedAppVersionMap_["deleteBundle"] = {"deleteBundle", 1, false};
    
    AppVersionData version = {"deleteBundle", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, version);
    
    std::vector<std::string> deleteList = {"deleteBundle"};
    std::vector<std::string> systemAppBundles;
    
    g_useMockBatchDeleteAppVersionFailure = true;
    auto result = processor.HandleDeleteList(db_, deleteList, systemAppBundles);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
    g_useMockBatchDeleteAppVersionFailure = false;
}

HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_BatchDeleteProcessedConfigFailure_Mock, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("Failed to delete processed configs, ret: %{public}d", ...)
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    processor.storedAppVersionMap_["deleteBundle"] = {"deleteBundle", 1, false};
    
    AppVersionData version = {"deleteBundle", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, version);
    
    ProcessedConfigData config;
    config.bundle_name = "deleteBundle";
    config.is_app_space_visible = true;
    config.key_name = "testKey";
    config.value = "{}";
    CompConfigDataStorage::insertProcessedConfig(db_, config);
    
    std::vector<std::string> deleteList = {"deleteBundle"};
    std::vector<std::string> systemAppBundles;
    
    g_useMockBatchDeleteProcessedConfigFailure = true;
    auto result = processor.HandleDeleteList(db_, deleteList, systemAppBundles);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
    g_useMockBatchDeleteProcessedConfigFailure = false;
}

HWTEST_F(BundleCorrectionProcessorTest, TestHandleDeleteList_CommitTransactionFailure, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("Failed to commit transaction, ret: %{public}d", ...)
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    processor.storedAppVersionMap_["deleteBundle"] = {"deleteBundle", 1, false};
    
    AppVersionData version = {"deleteBundle", 1, false};
    CompConfigDataStorage::insertAppVersion(db_, version);
    
    ProcessedConfigData config;
    config.bundle_name = "deleteBundle";
    config.is_app_space_visible = true;
    config.key_name = "testKey";
    config.value = "{}";
    CompConfigDataStorage::insertProcessedConfig(db_, config);
    
    std::vector<std::string> deleteList = {"deleteBundle"};
    std::vector<std::string> systemAppBundles;
    
    g_useMockCommitTransactionFailure = true;
    auto result = processor.HandleDeleteList(db_, deleteList, systemAppBundles);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
    g_useMockCommitTransactionFailure = false;
}

HWTEST_F(BundleCorrectionProcessorTest, TestPerformBundleCorrection_CompareAndCorrectBundlesFailure, TestSize.Level1)
{
    // Cover branch: MDC_LOGE_REPORT("Failed to compare and correct bundles, ret: %{public}d", ...)
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    processor.currentBundleVersionMap_["bundle1"] = {"bundle1", 1, false};
    processor.storedAppVersionMap_["bundle1"] = {"bundle1", 1, true};
    
    g_useMockBatchDeleteAppVersionFailure = true;
    auto result = processor.CompareAndCorrectBundles(db_);
    EXPECT_NE(result, CompConfigServiceStatus::OK);
    g_useMockBatchDeleteAppVersionFailure = false;
}

HWTEST_F(BundleCorrectionProcessorTest, TestPerformBundleCorrection_Success, TestSize.Level1)
{
    // Cover branch: MDC_LOGI("Completed bundle correction process successfully");
    OHOS::CompConfigService::BundleCorrectionProcessor processor(
        std::make_shared<OHOS::CompConfigService::CompConfigStorage>(":memory:"));
    
    g_mockAppVersionList = {};
    auto result = processor.PerformBundleCorrection(db_);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
}