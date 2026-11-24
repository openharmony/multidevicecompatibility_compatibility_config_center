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
#include "bundle_config_processor.h"
#include "comp_config_storage.h"
#include "service_error_info.h"
#include "comp_config_service_test_mock.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigService;
using CompConfigServiceStatus = OHOS::CompConfigService::CompConfigServiceStatus;

namespace fs = std::filesystem;

class BundleConfigProcessorTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static std::string testDbPath_;
    static std::shared_ptr<CompConfigStorage> storage_;
};

std::string BundleConfigProcessorTest::testDbPath_ = "/data/local/tmp/bundle_config_processor_test.db";
std::shared_ptr<CompConfigStorage> BundleConfigProcessorTest::storage_ = nullptr;

void BundleConfigProcessorTest::SetUpTestCase()
{
    if (fs::exists(testDbPath_)) {
        fs::remove(testDbPath_);
    }
    storage_ = std::make_shared<CompConfigStorage>(testDbPath_.c_str());
}

void BundleConfigProcessorTest::TearDownTestCase()
{
    storage_ = nullptr;
    if (fs::exists(testDbPath_)) {
        fs::remove(testDbPath_);
    }
}

void BundleConfigProcessorTest::SetUp() {}

void BundleConfigProcessorTest::TearDown() {}


HWTEST_F(BundleConfigProcessorTest, TestBuildDeveloperConfig_NullBundleMgr, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = true;
    
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    std::vector<OHOS::AppExecFwk::ProfileType> profileTypes = {
        OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE
    };
    auto result = processor.BuildDeveloperConfig(profileTypes);
    EXPECT_EQ(result, CompConfigServiceStatus::INTERNAL_ERROR);
    
    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
}

HWTEST_F(BundleConfigProcessorTest, TestParseBundleInfo_EmptyBundleInfos, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    auto result = processor.ParseBundleInfo();
    EXPECT_EQ(result, CompConfigServiceStatus::INTERNAL_ERROR);
}

HWTEST_F(BundleConfigProcessorTest, TestGenerateAndSaveAppVersions_NoAutoSave, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    processor.bundleNameToVersion_["bundle1"] = 1;
    processor.bundleNameToVersion_["bundle2"] = 2;
    auto [status, versionList] = processor.GenerateAndSaveAppVersions(false);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_EQ(versionList.size(), 2);
}

HWTEST_F(BundleConfigProcessorTest, TestGenerateAndSaveAppVersions_WithAutoSave, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    processor.bundleNameToVersion_["bundleAutoSave"] = 1;
    auto [status, versionList] = processor.GenerateAndSaveAppVersions(true);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_EQ(versionList.size(), 1);
    EXPECT_EQ(versionList[0].bundleName, "bundleAutoSave");
    EXPECT_EQ(versionList[0].versionCode, 1);
}

HWTEST_F(BundleConfigProcessorTest, TestGenerateAndSaveAppVersions_HasProfileOverride, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    processor.bundleNameToVersion_["bundleWithProfile"] = 1;
    
    OHOS::CompConfigService::JsonProfile profile;
    profile.bundleName = "bundleWithProfile";
    profile.profileContents[OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE] = "{}";
    std::vector<OHOS::CompConfigService::JsonProfile> profiles {profile};
    processor.jsonProfilesMap_["bundleWithProfile"] = profiles;
    
    auto [status, versionList] = processor.GenerateAndSaveAppVersions(false);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_EQ(versionList.size(), 1);
    EXPECT_EQ(versionList[0].hasProfileOverride, true);
}

HWTEST_F(BundleConfigProcessorTest, TestGenerateAndSaveAppVersions_NoProfileOverride, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    processor.bundleNameToVersion_["bundleNoProfile"] = 1;
    
    auto [status, versionList] = processor.GenerateAndSaveAppVersions(false);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_EQ(versionList.size(), 1);
    EXPECT_EQ(versionList[0].hasProfileOverride, false);
}

HWTEST_F(BundleConfigProcessorTest, TestGenerateAndSaveAppVersions_EmptyProfileOverride, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    processor.bundleNameToVersion_["bundleEmptyProfile"] = 1;
    
    std::vector<OHOS::CompConfigService::JsonProfile> emptyProfiles;
    processor.jsonProfilesMap_["bundleEmptyProfile"] = emptyProfiles;
    
    auto [status, versionList] = processor.GenerateAndSaveAppVersions(false);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_EQ(versionList.size(), 1);
    EXPECT_EQ(versionList[0].hasProfileOverride, false);
}

HWTEST_F(BundleConfigProcessorTest, TestGetUnSupportedAppBundleNames, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    processor.unSupportedAppBundles_.push_back("unsupported1");
    processor.unSupportedAppBundles_.push_back("unsupported2");
    
    auto result = processor.GetUnSupportedAppBundleNames();
    EXPECT_EQ(result.size(), 2);
    EXPECT_EQ(result[0], "unsupported1");
    EXPECT_EQ(result[1], "unsupported2");
}

HWTEST_F(BundleConfigProcessorTest, TestGetAllJsonProfiles_Empty, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    auto result = processor.GetAllJsonProfiles();
    EXPECT_TRUE(result.empty());
}

HWTEST_F(BundleConfigProcessorTest, TestGetAllJsonProfiles_WithData, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    OHOS::CompConfigService::JsonProfile profile;
    profile.bundleName = "test.bundle";
    profile.profileContents[OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE] = "{\"key\":\"value\"}";
    std::vector<OHOS::CompConfigService::JsonProfile> profiles {profile};
    processor.jsonProfilesMap_["test.bundle"] = profiles;
    
    auto result = processor.GetAllJsonProfiles();
    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result["test.bundle"][0].bundleName, "test.bundle");
}

HWTEST_F(BundleConfigProcessorTest, TestGetBundleNameToVersion_Empty, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    auto result = processor.GetBundleNameToVersion();
    EXPECT_TRUE(result.empty());
}

HWTEST_F(BundleConfigProcessorTest, TestGetBundleNameToVersion_WithData, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    processor.bundleNameToVersion_["bundle1"] = 100;
    processor.bundleNameToVersion_["bundle2"] = 200;
    
    auto result = processor.GetBundleNameToVersion();
    EXPECT_EQ(result.size(), 2);
    EXPECT_EQ(result["bundle1"], 100);
    EXPECT_EQ(result["bundle2"], 200);
}

HWTEST_F(BundleConfigProcessorTest, TestGenerateAndSaveAppVersions_EmptyMap, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    auto [status, versionList] = processor.GenerateAndSaveAppVersions(false);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_TRUE(versionList.empty());
}

HWTEST_F(BundleConfigProcessorTest, TestGenerateAndSaveAppVersions_MultipleBundles, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    processor.bundleNameToVersion_["bundleA"] = 1;
    processor.bundleNameToVersion_["bundleB"] = 2;
    processor.bundleNameToVersion_["bundleC"] = 3;
    
    auto [status, versionList] = processor.GenerateAndSaveAppVersions(false);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_EQ(versionList.size(), 3);
}

HWTEST_F(BundleConfigProcessorTest, TestGenerateAndSaveAppVersions_VerifyDataIntegrity, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    processor.bundleNameToVersion_["verifyBundle"] = 999;
    
    auto [status, versionList] = processor.GenerateAndSaveAppVersions(false);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_EQ(versionList[0].bundleName, "verifyBundle");
    EXPECT_EQ(versionList[0].versionCode, 999);
    EXPECT_EQ(versionList[0].hasProfileOverride, false);
}

HWTEST_F(BundleConfigProcessorTest, TestGetBundleManager_MockNull, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = true;

    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    auto result = processor.GetBundleManager();
    EXPECT_EQ(result, nullptr);

    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
}

HWTEST_F(BundleConfigProcessorTest, TestProcessBundles_BuildDeveloperConfigFailure, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = true;

    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    auto result = processor.ProcessBundles();
    EXPECT_EQ(result, CompConfigServiceStatus::INTERNAL_ERROR);

    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
}

HWTEST_F(BundleConfigProcessorTest, TestBuildDeveloperConfig_BundleMgrNull, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = true;

    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    std::vector<OHOS::AppExecFwk::ProfileType> profileTypes = {
        OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE
    };
    auto result = processor.BuildDeveloperConfig(profileTypes);
    EXPECT_EQ(result, CompConfigServiceStatus::INTERNAL_ERROR);

    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
}

HWTEST_F(BundleConfigProcessorTest, TestGetAllBundleInfo_BundleMgrNull, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = true;

    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    std::vector<OHOS::AppExecFwk::ApplicationInfo> appInfos;
    auto result = processor.GetAllBundleInfo(appInfos);
    EXPECT_TRUE(result.empty());

    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
}

HWTEST_F(BundleConfigProcessorTest, TestGenerateAndSaveAppVersions_NotAutoSave, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    processor.bundleNameToVersion_["bundleA"] = 1;

    auto [status, versions] = processor.GenerateAndSaveAppVersions(false);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_EQ(versions.size(), 1);
}

HWTEST_F(BundleConfigProcessorTest, TestGenerateAndSaveAppVersions_WithProfileOverride, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    processor.bundleNameToVersion_["bundleA"] = 1;
    processor.jsonProfilesMap_["bundleA"] = {OHOS::CompConfigService::JsonProfile{"bundleA", {}}};

    auto [status, versions] = processor.GenerateAndSaveAppVersions(false);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_EQ(versions.size(), 1);
    EXPECT_TRUE(versions[0].hasProfileOverride);
}

HWTEST_F(BundleConfigProcessorTest, TestBundleConfigProcessor_InvalidStorage, TestSize.Level1)
{
    std::string invalidDbPath = "/proc/invalid_path/test.db";
    auto invalidStorage = std::make_shared<CompConfigStorage>(invalidDbPath.c_str());
    OHOS::CompConfigService::BundleConfigProcessor processor(invalidStorage);
    
    processor.bundleNameToVersion_["bundleA"] = 1;
    auto [status, versions] = processor.GenerateAndSaveAppVersions(true);
    EXPECT_EQ(status, CompConfigServiceStatus::DB_ERROR);
}

HWTEST_F(BundleConfigProcessorTest, TestGenerateAndSaveAppVersions_WithAutoSave_VerifyStorage, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    processor.bundleNameToVersion_["bundleAutoSave2"] = 1;
    
    auto [status, versions] = processor.GenerateAndSaveAppVersions(true);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_EQ(versions.size(), 1);
    
    AppVersionData resultVersion;
    auto getResult = storage_->GetAppVersionByBundle("bundleAutoSave2", resultVersion);
    EXPECT_EQ(getResult, CompConfigServiceStatus::OK);
    EXPECT_EQ(resultVersion.versionCode, 1);
}

HWTEST_F(BundleConfigProcessorTest, TestGenerateAndSaveAppVersions_MultipleWithProfile, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    processor.bundleNameToVersion_["bundleA"] = 1;
    processor.bundleNameToVersion_["bundleB"] = 2;
    processor.jsonProfilesMap_["bundleA"] = {OHOS::CompConfigService::JsonProfile{"bundleA", {}}};

    auto [status, versions] = processor.GenerateAndSaveAppVersions(false);
    EXPECT_EQ(status, CompConfigServiceStatus::OK);
    EXPECT_EQ(versions.size(), 2);
    
    bool foundA = false;
    bool foundB = false;
    for (const auto& v : versions) {
        if (v.bundleName == "bundleA" && v.hasProfileOverride) {
            foundA = true;
        }
        if (v.bundleName == "bundleB" && !v.hasProfileOverride) {
            foundB = true;
        }
    }
    EXPECT_TRUE(foundA);
    EXPECT_TRUE(foundB);
}

HWTEST_F(BundleConfigProcessorTest, TestGetBundleManager_CastFails, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = true;

    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    auto result = processor.GetBundleManager();
    EXPECT_EQ(result, nullptr);

    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
}

// Cover branch: g_useMockBundleMgr == false, i.e. the real SystemAbilityManager path
HWTEST_F(BundleConfigProcessorTest, TestGetBundleManager_NotUsingMock, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = false;

    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    EXPECT_NO_FATAL_FAILURE(processor.GetBundleManager());
}

// Cover branch: MDC_LOGW("Skipping bundle info with empty bundle name"); in ParseBundleInfo
// The branch can't be covered, as `std::vector<BundleVersionInfo> bundleInfos = GetAllBundleInfo(appInfos);`
// has already filtered out empty bundlename items.

HWTEST_F(BundleConfigProcessorTest, TestParseBundleInfo_EmptyBundleName, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;

    OHOS::AppExecFwk::ApplicationInfo appInfoEmpty;
    appInfoEmpty.bundleName = "";
    appInfoEmpty.versionCode = 1;
    appInfoEmpty.isSystemApp = false;

    OHOS::AppExecFwk::ApplicationInfo appInfoValid;
    appInfoValid.bundleName = "valid.bundle";
    appInfoValid.versionCode = 2;
    appInfoValid.isSystemApp = false;

    OHOS::CompConfigService::g_mockApplicationInfos = {appInfoEmpty, appInfoValid};

    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    auto result = processor.ParseBundleInfo();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    EXPECT_EQ(processor.GetBundleNameToVersion().size(), 1);
    EXPECT_EQ(processor.GetBundleNameToVersion().count("valid.bundle"), 1);

    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockApplicationInfos.clear();
}

HWTEST_F(BundleConfigProcessorTest, TestProcessBundles_Success, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockGetAllJsonProfileResult = OHOS::ERR_OK;

    OHOS::AppExecFwk::ApplicationInfo appInfo;
    appInfo.bundleName = "test.bundle";
    appInfo.versionCode = 1;
    appInfo.isSystemApp = false;
    OHOS::CompConfigService::g_mockApplicationInfos = {appInfo};

    OHOS::AppExecFwk::JsonProfileInfo info;
    info.profileType = OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE;
    info.bundleName = "test.bundle";
    info.moduleName = "";
    info.profile = "{}";
    OHOS::CompConfigService::g_mockJsonProfileInfos = {info};

    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    auto result = processor.ProcessBundles();
    EXPECT_EQ(result, CompConfigServiceStatus::OK);

    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockApplicationInfos.clear();
    OHOS::CompConfigService::g_mockJsonProfileInfos.clear();
}

HWTEST_F(BundleConfigProcessorTest, TestBuildDeveloperConfig_GetAllJsonProfileFails, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockGetAllJsonProfileResult = -1;

    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    std::vector<OHOS::AppExecFwk::ProfileType> profileTypes = {
        OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE
    };
    auto result = processor.BuildDeveloperConfig(profileTypes);
    EXPECT_EQ(result, CompConfigServiceStatus::INTERNAL_ERROR);

    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockGetAllJsonProfileResult = OHOS::ERR_OK;
}

HWTEST_F(BundleConfigProcessorTest, TestBuildDeveloperConfig_EmptyBundleName, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockGetAllJsonProfileResult = OHOS::ERR_OK;
    OHOS::AppExecFwk::JsonProfileInfo info;
    info.profileType = OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE;
    info.bundleName = "";
    info.moduleName = "";
    info.profile = "{}";
    OHOS::CompConfigService::g_mockJsonProfileInfos = {info};

    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    std::vector<OHOS::AppExecFwk::ProfileType> profileTypes = {
        OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE
    };
    auto result = processor.BuildDeveloperConfig(profileTypes);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    EXPECT_TRUE(processor.GetAllJsonProfiles().empty());

    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockJsonProfileInfos.clear();
}

HWTEST_F(BundleConfigProcessorTest, TestBuildDeveloperConfig_EmptyProfile, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockGetAllJsonProfileResult = OHOS::ERR_OK;
    OHOS::AppExecFwk::JsonProfileInfo info;
    info.profileType = OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE;
    info.bundleName = "test.bundle";
    info.moduleName = "";
    info.profile = "";
    OHOS::CompConfigService::g_mockJsonProfileInfos = {info};

    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    std::vector<OHOS::AppExecFwk::ProfileType> profileTypes = {
        OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE
    };
    auto result = processor.BuildDeveloperConfig(profileTypes);
    EXPECT_EQ(result, CompConfigServiceStatus::OK);
    EXPECT_TRUE(processor.GetAllJsonProfiles().empty());

    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockJsonProfileInfos.clear();
}

HWTEST_F(BundleConfigProcessorTest, TestGetAllBundleInfo_EmptyAppInfos, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockApplicationInfos = {};

    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    std::vector<OHOS::AppExecFwk::ApplicationInfo> appInfos;

    auto result = processor.GetAllBundleInfo(appInfos);
    EXPECT_TRUE(result.empty());

    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockApplicationInfos.clear();
}

// Cover branch: MDC_LOGE_REPORT("Failed to get all application info, ret: %{public}d", ret)
HWTEST_F(BundleConfigProcessorTest, TestGetAllBundleInfo_GetApplicationInfosV9Fails, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = -1;
    OHOS::CompConfigService::g_mockApplicationInfos = {};

    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    std::vector<OHOS::AppExecFwk::ApplicationInfo> appInfos;

    auto result = processor.GetAllBundleInfo(appInfos);
    EXPECT_TRUE(result.empty());

    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;
    OHOS::CompConfigService::g_mockApplicationInfos.clear();
}

HWTEST_F(BundleConfigProcessorTest, TestGetAllBundleInfo_UnsupportedApp, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;

    OHOS::AppExecFwk::ApplicationInfo unsupportedApp;
    unsupportedApp.bundleName = "unsupported.bundle";
    unsupportedApp.versionCode = 1;
    unsupportedApp.isSystemApp = true;
    unsupportedApp.installSource = "pre-installed";
    OHOS::CompConfigService::g_mockApplicationInfos = {unsupportedApp};

    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    std::vector<OHOS::AppExecFwk::ApplicationInfo> appInfos;

    auto result = processor.GetAllBundleInfo(appInfos);
    EXPECT_TRUE(result.empty());
    auto unsupportedBundles = processor.GetUnSupportedAppBundleNames();
    EXPECT_EQ(unsupportedBundles.size(), 1);
    EXPECT_EQ(unsupportedBundles[0], "unsupported.bundle");

    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockApplicationInfos.clear();
}

HWTEST_F(BundleConfigProcessorTest, TestGetAllBundleInfo_MixedApps, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockGetApplicationInfoV9Result = OHOS::ERR_OK;

    OHOS::AppExecFwk::ApplicationInfo supportedApp;
    supportedApp.bundleName = "supported.bundle";
    supportedApp.versionCode = 100;
    supportedApp.isSystemApp = false;

    OHOS::AppExecFwk::ApplicationInfo unsupportedApp;
    unsupportedApp.bundleName = "unsupported.bundle";
    unsupportedApp.versionCode = 200;
    unsupportedApp.isSystemApp = true;
    unsupportedApp.installSource = "pre-installed";

    OHOS::CompConfigService::g_mockApplicationInfos = {supportedApp, unsupportedApp};

    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    std::vector<OHOS::AppExecFwk::ApplicationInfo> appInfos;

    auto result = processor.GetAllBundleInfo(appInfos);
    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result[0].bundleName, "supported.bundle");
    EXPECT_EQ(result[0].versionCode, 100);
    auto unsupportedBundles = processor.GetUnSupportedAppBundleNames();
    EXPECT_EQ(unsupportedBundles.size(), 1);
    EXPECT_EQ(unsupportedBundles[0], "unsupported.bundle");

    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
    OHOS::CompConfigService::g_mockApplicationInfos.clear();
}

HWTEST_F(BundleConfigProcessorTest, TestGenerateAndSaveAppVersions_AutoSaveWithDbError, TestSize.Level1)
{
    OHOS::CompConfigService::BundleConfigProcessor processor(nullptr);
    processor.bundleNameToVersion_["bundleA"] = 1;

    auto [status, versions] = processor.GenerateAndSaveAppVersions(true);
    EXPECT_EQ(status, CompConfigServiceStatus::DB_ERROR);
}

// Cover branch: MDC_LOGE_REPORT("Failed to parse bundle info, ret: %{public}d", static_cast<int>(ret))
HWTEST_F(BundleConfigProcessorTest, TestProcessBundles_ParseBundleInfoFailure, TestSize.Level1)
{
    OHOS::CompConfigService::g_useMockBundleMgr = true;
    OHOS::CompConfigService::g_mockBundleMgrFailure = false;

    OHOS::CompConfigService::BundleConfigProcessor processor(storage_);
    auto result = processor.ProcessBundles();
    EXPECT_EQ(result, CompConfigServiceStatus::INTERNAL_ERROR);

    OHOS::CompConfigService::g_mockBundleMgrFailure = false;
}

// Cover branch: MDC_LOGE_REPORT("Failed to generate and save app versions, ret: %{public}d",
// static_cast<int>(retVersion))
// Currently this branch can't be covered, as retVersion will always be OK,
// This is because GenerateAndSaveAppVersions() is called with autosave = false inside ProcessBundles
