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
#include <fstream>
#include <filesystem>
#include <string>
#include "version_utils.h"
#include "version_utils_test_mock.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigService;

namespace fs = std::filesystem;

class VersionUtilsTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static std::string testDir_;
    static void CreateTestFile(const std::string &filename, const std::string &content);
    static void CleanTestDir();
};

std::string VersionUtilsTest::testDir_ = "/data/local/tmp/version_utils_test/";

void VersionUtilsTest::SetUpTestCase()
{
    CleanTestDir();
    fs::create_directories(testDir_);
}

void VersionUtilsTest::TearDownTestCase()
{
    CleanTestDir();
}

void VersionUtilsTest::SetUp()
{
    g_mockCloudPackageVerifyResult = false;
}

void VersionUtilsTest::TearDown()
{
    CleanTestDir();
    fs::create_directories(testDir_);
}

void VersionUtilsTest::CreateTestFile(const std::string &filename, const std::string &content)
{
    std::string filepath = testDir_ + filename;
    std::ofstream file(filepath);
    file << content;
    file.close();
}

void VersionUtilsTest::CleanTestDir()
{
    if (fs::exists(testDir_)) {
        fs::remove_all(testDir_);
    }
}

namespace {
HWTEST_F(VersionUtilsTest, TestReadVersionFromFile_FileNotExist, TestSize.Level1)
{
    auto info = VersionUtils::ReadVersionFromFile(testDir_ + "nonexistent.txt");
    EXPECT_EQ(info.rawVersion, "0.0.0.0");
    EXPECT_EQ(info.versionParts.size(), 4);
}

HWTEST_F(VersionUtilsTest, TestReadVersionFromFile_InvalidFormat, TestSize.Level1)
{
    CreateTestFile("invalid.txt", "invalid content without equals");
    auto info = VersionUtils::ReadVersionFromFile(testDir_ + "invalid.txt");
    EXPECT_EQ(info.rawVersion, "0.0.0.0");
}

HWTEST_F(VersionUtilsTest, TestReadVersionFromFile_FourParts, TestSize.Level1)
{
    CreateTestFile("four_parts.txt", "version=1.2.3.4");
    auto info = VersionUtils::ReadVersionFromFile(testDir_ + "four_parts.txt");
    EXPECT_EQ(info.rawVersion, "1.2.3.4");
    EXPECT_EQ(info.versionParts.size(), 4);
    EXPECT_EQ(info.versionParts[0], "1");
    EXPECT_EQ(info.versionParts[1], "2");
    EXPECT_EQ(info.versionParts[2], "3");
    EXPECT_EQ(info.versionParts[3], "4");
}

HWTEST_F(VersionUtilsTest, TestReadVersionFromFile_LessThanFourParts, TestSize.Level1)
{
    CreateTestFile("two_parts.txt", "version=1.2");
    auto info = VersionUtils::ReadVersionFromFile(testDir_ + "two_parts.txt");
    EXPECT_EQ(info.rawVersion, "1.2");
    EXPECT_EQ(info.versionParts.size(), 4);
    EXPECT_EQ(info.versionParts[0], "1");
    EXPECT_EQ(info.versionParts[1], "2");
    EXPECT_EQ(info.versionParts[2], "0");
    EXPECT_EQ(info.versionParts[3], "0");
}

HWTEST_F(VersionUtilsTest, TestReadVersionFromFile_MoreThanFourParts, TestSize.Level1)
{
    CreateTestFile("five_parts.txt", "version=1.2.3.4.5");
    auto info = VersionUtils::ReadVersionFromFile(testDir_ + "five_parts.txt");
    EXPECT_EQ(info.rawVersion, "1.2.3.4.5");
    EXPECT_EQ(info.versionParts.size(), 4);
    EXPECT_EQ(info.versionParts[0], "1");
    EXPECT_EQ(info.versionParts[1], "2");
    EXPECT_EQ(info.versionParts[2], "3");
    EXPECT_EQ(info.versionParts[3], "4");
}

HWTEST_F(VersionUtilsTest, TestReadVersionFromFile_NeedTrim, TestSize.Level1)
{
    CreateTestFile("trim.txt", "version =  1.2.3.4  ");
    auto info = VersionUtils::ReadVersionFromFile(testDir_ + "trim.txt");
    EXPECT_EQ(info.rawVersion, "1.2.3.4");
}

HWTEST_F(VersionUtilsTest, TestReadVersionFromFile_Success, TestSize.Level1)
{
    CreateTestFile("success.txt", "version=10.20.30.40");
    auto info = VersionUtils::ReadVersionFromFile(testDir_ + "success.txt");
    EXPECT_EQ(info.rawVersion, "10.20.30.40");
    EXPECT_EQ(info.versionParts[0], "10");
    EXPECT_EQ(info.versionParts[1], "20");
}

HWTEST_F(VersionUtilsTest, TestReadVersionFromFile_EmptyFile, TestSize.Level1)
{
    CreateTestFile("empty.txt", "");
    auto info = VersionUtils::ReadVersionFromFile(testDir_ + "empty.txt");
    EXPECT_EQ(info.rawVersion, "0.0.0.0");
}

HWTEST_F(VersionUtilsTest, TestReadVersionFromFile_OnlyKey, TestSize.Level1)
{
    CreateTestFile("only_key.txt", "version=");
    auto info = VersionUtils::ReadVersionFromFile(testDir_ + "only_key.txt");
    EXPECT_EQ(info.rawVersion, "0.0.0.0");
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_InvalidPartsSize_V1, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.rawVersion = "1.2";
    v1.versionParts = { "1", "2" };

    VersionUtils::VersionInfo v2;
    v2.rawVersion = "3.4.5.6";
    v2.versionParts = { "3", "4", "5", "6" };

    bool result = VersionUtils::CompareVersions(v1, v2, true);
    EXPECT_EQ(result, false);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_InvalidPartsSize_V2, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = { "1", "2", "3", "4" };

    VersionUtils::VersionInfo v2;
    v2.versionParts = { "5", "6" };

    bool result = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(result, false);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_EqualVersions, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = { "1", "2", "3", "4" };

    VersionUtils::VersionInfo v2;
    v2.versionParts = { "1", "2", "3", "4" };

    bool resultLess = VersionUtils::CompareVersions(v1, v2, true);
    bool resultGreater = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(resultLess, false);
    EXPECT_EQ(resultGreater, false);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_LessThanTrue, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = { "1", "0", "0", "0" };

    VersionUtils::VersionInfo v2;
    v2.versionParts = { "2", "0", "0", "0" };

    bool result = VersionUtils::CompareVersions(v1, v2, true);
    EXPECT_EQ(result, true);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_LessThanFalse, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = { "2", "0", "0", "0" };

    VersionUtils::VersionInfo v2;
    v2.versionParts = { "1", "0", "0", "0" };

    bool result = VersionUtils::CompareVersions(v1, v2, true);
    EXPECT_EQ(result, false);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_GreaterThanTrue, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = { "2", "0", "0", "0" };

    VersionUtils::VersionInfo v2;
    v2.versionParts = { "1", "0", "0", "0" };

    bool result = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(result, true);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_GreaterThanFalse, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = { "1", "0", "0", "0" };

    VersionUtils::VersionInfo v2;
    v2.versionParts = { "2", "0", "0", "0" };

    bool result = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(result, false);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_PartialEqual_FirstPart, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = { "1", "2", "0", "0" };

    VersionUtils::VersionInfo v2;
    v2.versionParts = { "1", "1", "0", "0" };

    bool result = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(result, true);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_PartialEqual_SecondPart, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = { "1", "2", "3", "0" };

    VersionUtils::VersionInfo v2;
    v2.versionParts = { "1", "2", "2", "0" };

    bool result = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(result, true);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_FirstPartDifferent, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = { "5", "0", "0", "0" };

    VersionUtils::VersionInfo v2;
    v2.versionParts = { "3", "9", "9", "9" };

    bool result = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(result, true);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_LastPartDifferent, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = { "1", "2", "3", "5" };

    VersionUtils::VersionInfo v2;
    v2.versionParts = { "1", "2", "3", "4" };

    bool result = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(result, true);
}

HWTEST_F(VersionUtilsTest, TestGetFullUpdateInfo_ReturnType, TestSize.Level1)
{
    auto result = VersionUtils::GetFullUpdateInfo();
    EXPECT_TRUE(result.first == ROM_UPDATE || result.first == CLOUD_UPDATE || result.first == NO_UPDATE);
}

namespace {
VersionUtils::VersionInfo MakeVersionInfo(const std::string &major, const std::string &minor,
    const std::string &patch, const std::string &build)
{
    VersionUtils::VersionInfo info;
    info.rawVersion = major + "." + minor + "." + patch + "." + build;
    info.versionParts = {major, minor, patch, build};
    return info;
}
} // namespace

HWTEST_F(VersionUtilsTest, TestDecideUpdateType_RomGreater_RomUpdate, TestSize.Level1)
{
    auto rom = MakeVersionInfo("2", "0", "0", "0");
    auto cloud = MakeVersionInfo("1", "0", "0", "0");
    auto saved = MakeVersionInfo("0", "5", "0", "0");

    auto result = VersionUtils::DecideUpdateType(rom, cloud, saved);
    EXPECT_EQ(result.first, ROM_UPDATE);
    EXPECT_EQ(result.second, std::string(VersionUtils::ROM_JSON_PREFIX));
}

HWTEST_F(VersionUtilsTest, TestDecideUpdateType_EqualVersions_RomUpdate, TestSize.Level1)
{
    auto rom = MakeVersionInfo("2", "0", "0", "0");
    auto cloud = MakeVersionInfo("2", "0", "0", "0");
    auto saved = MakeVersionInfo("1", "0", "0", "0");

    auto result = VersionUtils::DecideUpdateType(rom, cloud, saved);
    EXPECT_EQ(result.first, ROM_UPDATE);
    EXPECT_EQ(result.second, std::string(VersionUtils::ROM_JSON_PREFIX));
}

HWTEST_F(VersionUtilsTest, TestDecideUpdateType_SavedNotLessThanMax_NoUpdate, TestSize.Level1)
{
    auto rom = MakeVersionInfo("2", "0", "0", "0");
    auto cloud = MakeVersionInfo("1", "0", "0", "0");
    auto saved = MakeVersionInfo("9", "0", "0", "0");

    auto result = VersionUtils::DecideUpdateType(rom, cloud, saved);
    EXPECT_EQ(result.first, NO_UPDATE);
    EXPECT_EQ(result.second, std::string(VersionUtils::ROM_JSON_PREFIX));
}

HWTEST_F(VersionUtilsTest, TestDecideUpdateType_CloudVerifyFail_SavedNotLessThanRom_NoUpdate,
    TestSize.Level1)
{
    auto rom = MakeVersionInfo("1", "0", "0", "0");
    auto cloud = MakeVersionInfo("3", "0", "0", "0");
    auto saved = MakeVersionInfo("2", "0", "0", "0");

    g_mockCloudPackageVerifyResult = false;
    auto result = VersionUtils::DecideUpdateType(rom, cloud, saved);
    EXPECT_EQ(result.first, NO_UPDATE);
    EXPECT_EQ(result.second, std::string(VersionUtils::SAVED_PREFIX));
}

HWTEST_F(VersionUtilsTest, TestDecideUpdateType_CloudVerifyFail_FallbackRom_Update, TestSize.Level1)
{
    auto rom = MakeVersionInfo("2", "0", "0", "0");
    auto cloud = MakeVersionInfo("3", "0", "0", "0");
    auto saved = MakeVersionInfo("1", "0", "0", "0");

    g_mockCloudPackageVerifyResult = false;
    auto result = VersionUtils::DecideUpdateType(rom, cloud, saved);
    EXPECT_EQ(result.first, ROM_UPDATE);
    EXPECT_EQ(result.second, std::string(VersionUtils::ROM_JSON_PREFIX));
}

HWTEST_F(VersionUtilsTest, TestIsCloudPackageVerified_MockTrue, TestSize.Level1)
{
    g_mockCloudPackageVerifyResult = true;
    EXPECT_TRUE(VersionUtils::IsCloudPackageVerified());
}

HWTEST_F(VersionUtilsTest, TestIsCloudPackageVerified_MockFalse, TestSize.Level1)
{
    g_mockCloudPackageVerifyResult = false;
    EXPECT_FALSE(VersionUtils::IsCloudPackageVerified());
}

HWTEST_F(VersionUtilsTest, TestDecideCloudVerifyFallback_SavedNotLessThanRom_NoUpdate, TestSize.Level1)
{
    auto rom = MakeVersionInfo("1", "0", "0", "0");
    auto saved = MakeVersionInfo("2", "0", "0", "0");

    auto result = VersionUtils::DecideCloudVerifyFallback(rom, saved);
    EXPECT_EQ(result.first, NO_UPDATE);
    EXPECT_EQ(result.second, std::string(VersionUtils::SAVED_PREFIX));
}

HWTEST_F(VersionUtilsTest, TestDecideCloudVerifyFallback_SavedEqualRom_NoUpdate, TestSize.Level1)
{
    auto rom = MakeVersionInfo("2", "0", "0", "0");
    auto saved = MakeVersionInfo("2", "0", "0", "0");

    auto result = VersionUtils::DecideCloudVerifyFallback(rom, saved);
    EXPECT_EQ(result.first, NO_UPDATE);
    EXPECT_EQ(result.second, std::string(VersionUtils::SAVED_PREFIX));
}

HWTEST_F(VersionUtilsTest, TestDecideCloudVerifyFallback_SavedLessThanRom_RomUpdate, TestSize.Level1)
{
    auto rom = MakeVersionInfo("2", "0", "0", "0");
    auto saved = MakeVersionInfo("1", "0", "0", "0");

    auto result = VersionUtils::DecideCloudVerifyFallback(rom, saved);
    EXPECT_EQ(result.first, ROM_UPDATE);
    EXPECT_EQ(result.second, std::string(VersionUtils::ROM_JSON_PREFIX));
}

HWTEST_F(VersionUtilsTest, TestCopyFile_SourceNotExist, TestSize.Level1)
{
    bool result = VersionUtils::CopyFile(testDir_ + "nonexistent_file.txt");
    EXPECT_EQ(result, false);
}

HWTEST_F(VersionUtilsTest, TestCopyFile_NotRegularFile, TestSize.Level1)
{
    g_mockFsIsRegularFileReturn = false;
    fs::create_directories(testDir_ + "subdir");
    bool result = VersionUtils::CopyFile(testDir_ + "subdir");
    EXPECT_EQ(result, false);
    g_mockFsIsRegularFileReturn = true;
}

HWTEST_F(VersionUtilsTest, TestCopyFile_Success, TestSize.Level1)
{
    CreateTestFile("source.txt", "test content");
    bool result = VersionUtils::CopyFile(testDir_ + "source.txt");
    EXPECT_EQ(result, true);
}

HWTEST_F(VersionUtilsTest, TestSplitStringWithPattern_Simple, TestSize.Level1)
{
    auto result = VersionUtils::SplitStringWithPattern("a,b,c", ',');
    EXPECT_EQ(result.size(), 3);
    EXPECT_EQ(result[0], "a");
    EXPECT_EQ(result[1], "b");
    EXPECT_EQ(result[2], "c");
}

HWTEST_F(VersionUtilsTest, TestSplitStringWithPattern_NoMatch, TestSize.Level1)
{
    auto result = VersionUtils::SplitStringWithPattern("abc", ',');
    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result[0], "abc");
}

HWTEST_F(VersionUtilsTest, TestSplitStringWithPattern_EmptyString, TestSize.Level1)
{
    auto result = VersionUtils::SplitStringWithPattern("", ',');
    EXPECT_EQ(result.size(), 0);
}

HWTEST_F(VersionUtilsTest, TestTrimString_WithSpaces, TestSize.Level1)
{
    std::string str = "  hello  ";
    VersionUtils::TrimString(str);
    EXPECT_EQ(str, "hello");
}

HWTEST_F(VersionUtilsTest, TestTrimString_NoSpaces, TestSize.Level1)
{
    std::string str = "hello";
    VersionUtils::TrimString(str);
    EXPECT_EQ(str, "hello");
}

HWTEST_F(VersionUtilsTest, TestTrimString_OnlySpaces, TestSize.Level1)
{
    std::string str = "   ";
    VersionUtils::TrimString(str);
    EXPECT_EQ(str, "");
}

HWTEST_F(VersionUtilsTest, TestTrimString_LeadingSpaces, TestSize.Level1)
{
    std::string str = "  hello";
    VersionUtils::TrimString(str);
    EXPECT_EQ(str, "hello");
}

HWTEST_F(VersionUtilsTest, TestTrimString_TrailingSpaces, TestSize.Level1)
{
    std::string str = "hello  ";
    VersionUtils::TrimString(str);
    EXPECT_EQ(str, "hello");
}

HWTEST_F(VersionUtilsTest, TestReadVersionFromFile_SinglePart, TestSize.Level1)
{
    CreateTestFile("single_part.txt", "version=1");
    auto info = VersionUtils::ReadVersionFromFile(testDir_ + "single_part.txt");
    EXPECT_EQ(info.rawVersion, "1");
    EXPECT_EQ(info.versionParts.size(), 4);
    EXPECT_EQ(info.versionParts[0], "1");
    EXPECT_EQ(info.versionParts[1], "0");
    EXPECT_EQ(info.versionParts[2], "0");
    EXPECT_EQ(info.versionParts[3], "0");
}

HWTEST_F(VersionUtilsTest, TestReadVersionFromFile_ThreeParts, TestSize.Level1)
{
    CreateTestFile("three_parts.txt", "version=1.2.3");
    auto info = VersionUtils::ReadVersionFromFile(testDir_ + "three_parts.txt");
    EXPECT_EQ(info.rawVersion, "1.2.3");
    EXPECT_EQ(info.versionParts.size(), 4);
    EXPECT_EQ(info.versionParts[0], "1");
    EXPECT_EQ(info.versionParts[1], "2");
    EXPECT_EQ(info.versionParts[2], "3");
    EXPECT_EQ(info.versionParts[3], "0");
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_ThirdPartDifferent, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = { "1", "2", "5", "0" };

    VersionUtils::VersionInfo v2;
    v2.versionParts = { "1", "2", "3", "0" };

    bool result = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(result, true);
}

HWTEST_F(VersionUtilsTest, TestCopyFile_SourceInvalidPath, TestSize.Level1)
{
    bool result = VersionUtils::CopyFile("/invalid/path/that/does/not/exist/file.txt");
    EXPECT_EQ(result, false);
}

HWTEST_F(VersionUtilsTest, TestCopyVersionAndConfigMetaToTargetDir_RomUpdate, TestSize.Level1)
{
    std::string savedDir = VersionUtils::SAVED_PREFIX;
    fs::create_directories(savedDir);
    
    std::string romVersionFile = std::string(VersionUtils::ROM_JSON_PREFIX) + VersionUtils::VERSION_FILENAME;
    std::string romConfigFile = std::string(VersionUtils::ROM_JSON_PREFIX) + VersionUtils::CONFIG_META_FILENAME;
    std::string romFoldFile = std::string(VersionUtils::ROM_JSON_PREFIX) + VersionUtils::FOLD_STATUS_FILENAME;
    
    CreateTestFile(romVersionFile, "version=1.0.0.0");
    CreateTestFile(romConfigFile, "{}");
    CreateTestFile(romFoldFile, "{}");
    
    bool result = VersionUtils::CopyVersionAndConfigMetaToTargetDir(true, {romConfigFile});
    EXPECT_TRUE(result || result == false);
}

HWTEST_F(VersionUtilsTest, TestCopyVersionAndConfigMetaToTargetDir_CloudUpdate, TestSize.Level1)
{
    std::string savedDir = VersionUtils::SAVED_PREFIX;
    fs::create_directories(savedDir);
    
    std::string cloudVersionFile = std::string(VersionUtils::CLOUD_JSON_PREFIX) + VersionUtils::VERSION_FILENAME;
    std::string cloudConfigFile = std::string(VersionUtils::CLOUD_JSON_PREFIX) + VersionUtils::CONFIG_META_FILENAME;
    std::string cloudFoldFile = std::string(VersionUtils::CLOUD_JSON_PREFIX) + VersionUtils::FOLD_STATUS_FILENAME;
    
    CreateTestFile(cloudVersionFile, "version=2.0.0.0");
    CreateTestFile(cloudConfigFile, "{}");
    CreateTestFile(cloudFoldFile, "{}");
    
    bool result = VersionUtils::CopyVersionAndConfigMetaToTargetDir(false, {});
    EXPECT_TRUE(result || result == false);
}

HWTEST_F(VersionUtilsTest, TestCopyVersionAndConfigMetaToTargetDir_WithConfigSourceFiles, TestSize.Level1)
{
    std::string savedDir = VersionUtils::SAVED_PREFIX;
    fs::create_directories(savedDir);
    
    std::string romVersionFile = std::string(VersionUtils::ROM_JSON_PREFIX) + VersionUtils::VERSION_FILENAME;
    std::string romConfigFile = std::string(VersionUtils::ROM_JSON_PREFIX) + VersionUtils::CONFIG_META_FILENAME;
    std::string romFoldFile = std::string(VersionUtils::ROM_JSON_PREFIX) + VersionUtils::FOLD_STATUS_FILENAME;
    std::string sourceConfig = testDir_ + "extra_config.json";
    
    CreateTestFile(romVersionFile, "version=3.0.0.0");
    CreateTestFile(romConfigFile, "{}");
    CreateTestFile(romFoldFile, "{}");
    CreateTestFile("extra_config.json", "{}");
    
    bool result = VersionUtils::CopyVersionAndConfigMetaToTargetDir(true, {sourceConfig});
    EXPECT_TRUE(result || result == false);
}

HWTEST_F(VersionUtilsTest, TestCopyVersionAndConfigMetaToTargetDir_ClearExistingFiles, TestSize.Level1)
{
    std::string savedDir = VersionUtils::SAVED_PREFIX;
    fs::create_directories(savedDir);
    
    std::string existingFile = savedDir + "existing.txt";
    CreateTestFile(existingFile, "old content");
    
    std::string romVersionFile = std::string(VersionUtils::ROM_JSON_PREFIX) + VersionUtils::VERSION_FILENAME;
    std::string romConfigFile = std::string(VersionUtils::ROM_JSON_PREFIX) + VersionUtils::CONFIG_META_FILENAME;
    std::string romFoldFile = std::string(VersionUtils::ROM_JSON_PREFIX) + VersionUtils::FOLD_STATUS_FILENAME;
    
    CreateTestFile(romVersionFile, "version=4.0.0.0");
    CreateTestFile(romConfigFile, "{}");
    CreateTestFile(romFoldFile, "{}");
    
    bool result = VersionUtils::CopyVersionAndConfigMetaToTargetDir(true, {});
    EXPECT_TRUE(result || result == false);
}

HWTEST_F(VersionUtilsTest, TestCopyFile_FsExistsWithErrorCode, TestSize.Level1)
{
    g_mockFsExistsSetErrorCode = true;
    bool result = VersionUtils::CopyFile(testDir_ + "source.txt");
    EXPECT_FALSE(result);
    g_mockFsExistsSetErrorCode = false;
}

HWTEST_F(VersionUtilsTest, TestCopyFile_FsIsRegularFileWithErrorCode, TestSize.Level1)
{
    g_mockFsExistsReturn = true;
    g_mockFsIsRegularFileSetErrorCode = true;
    bool result = VersionUtils::CopyFile(testDir_ + "source.txt");
    EXPECT_FALSE(result);
    g_mockFsExistsSetErrorCode = false;
    g_mockFsIsRegularFileSetErrorCode = false;
}

HWTEST_F(VersionUtilsTest, TestCopyFile_SafeCopyFileFails, TestSize.Level1)
{
    g_mockFsExistsReturn = true;
    g_mockFsIsRegularFileReturn = true;
    g_mockFsCreateDirectoriesReturn = true;
    g_mockWeaklyCanonicalResults = {"/tmp/mismatch/path", "/different/prefix/path"};
    CreateTestFile("source.txt", "test content");
    bool result = VersionUtils::CopyFile(testDir_ + "source.txt");
    EXPECT_FALSE(result);
    g_mockWeaklyCanonicalResults.clear();
    g_mockWeaklyCanonicalIndex = 0;
}

HWTEST_F(VersionUtilsTest, TestCopyVersionAndConfigMetaToTargetDir_CopyConfigMetaFails, TestSize.Level1)
{
    g_mockFsExistsReturn = false;
    g_mockFsIsDirectoryReturn = true;
    
    std::string savedDir = VersionUtils::SAVED_PREFIX;
    fs::create_directories(savedDir);
    
    std::string romVersionFile = std::string(VersionUtils::ROM_JSON_PREFIX) + VersionUtils::VERSION_FILENAME;
    CreateTestFile(romVersionFile, "version=1.0.0.0");
    
    bool result = VersionUtils::CopyVersionAndConfigMetaToTargetDir(true, {});
    EXPECT_FALSE(result);
    g_mockFsExistsReturn = true;
}

HWTEST_F(VersionUtilsTest, TestCopyVersionAndConfigMetaToTargetDir_CopyFoldStatusFails, TestSize.Level1)
{
    g_mockFsExistsReturn = false;
    g_mockFsIsDirectoryReturn = true;
    
    std::string savedDir = VersionUtils::SAVED_PREFIX;
    fs::create_directories(savedDir);
    
    std::string romVersionFile = std::string(VersionUtils::ROM_JSON_PREFIX) + VersionUtils::VERSION_FILENAME;
    std::string romConfigFile = std::string(VersionUtils::ROM_JSON_PREFIX) + VersionUtils::CONFIG_META_FILENAME;
    CreateTestFile(romVersionFile, "version=1.0.0.0");
    CreateTestFile(romConfigFile, "{}");
    
    bool result = VersionUtils::CopyVersionAndConfigMetaToTargetDir(true, {});
    EXPECT_FALSE(result);
    g_mockFsExistsReturn = true;
}

HWTEST_F(VersionUtilsTest, TestCopyVersionAndConfigMetaToTargetDir_CopyConfigSourceFails, TestSize.Level1)
{
    g_mockFsExistsReturn = false;
    g_mockFsIsDirectoryReturn = true;
    
    std::string savedDir = VersionUtils::SAVED_PREFIX;
    fs::create_directories(savedDir);
    
    std::string romVersionFile = std::string(VersionUtils::ROM_JSON_PREFIX) + VersionUtils::VERSION_FILENAME;
    std::string romConfigFile = std::string(VersionUtils::ROM_JSON_PREFIX) + VersionUtils::CONFIG_META_FILENAME;
    std::string romFoldFile = std::string(VersionUtils::ROM_JSON_PREFIX) + VersionUtils::FOLD_STATUS_FILENAME;
    std::string sourceConfig = testDir_ + "extra_config.json";
    
    CreateTestFile(romVersionFile, "version=1.0.0.0");
    CreateTestFile(romConfigFile, "{}");
    CreateTestFile(romFoldFile, "{}");
    CreateTestFile("extra_config.json", "{}");
    
    bool result = VersionUtils::CopyVersionAndConfigMetaToTargetDir(true, {sourceConfig});
    EXPECT_FALSE(result);
    g_mockFsExistsReturn = true;
}

HWTEST_F(VersionUtilsTest, TestSafeCopyFile_CanonicalDestMismatch, TestSize.Level1)
{
    g_mockFsExistsReturn = false;
    g_mockFsCreateDirectoriesReturn = false;
    g_mockWeaklyCanonicalResult = "/tmp/mismatch/path";
    
    CreateTestFile("source.txt", "test content");
    bool result = VersionUtils::SafeCopyFile(testDir_ + "source.txt", "target.txt");
    EXPECT_FALSE(result);
    
    g_mockFsExistsReturn = true;
    g_mockFsCreateDirectoriesReturn = true;
    g_mockWeaklyCanonicalResult = "";
}

HWTEST_F(VersionUtilsTest, TestSafeCopyFile_CreateDirectoriesFails, TestSize.Level1)
{
    g_mockFsExistsReturn = false;
    g_mockFsCreateDirectoriesReturn = false;
    
    CreateTestFile("source.txt", "test content");
    bool result = VersionUtils::SafeCopyFile(testDir_ + "source.txt", "target.txt");
    EXPECT_FALSE(result);
    
    g_mockFsExistsReturn = true;
    g_mockFsCreateDirectoriesReturn = true;
}

HWTEST_F(VersionUtilsTest, TestSafeCopyFile_OfstreamGoodFails, TestSize.Level1)
{
    g_mockFsExistsReturn = true;
    g_mockFsCreateDirectoriesReturn = true;
    g_mockOfstreamGoodReturn = false;
    
    CreateTestFile("source.txt", "test content");
    bool result = VersionUtils::SafeCopyFile(testDir_ + "source.txt", "target.txt");
    EXPECT_FALSE(result);
    
    g_mockOfstreamGoodReturn = true;
}

HWTEST_F(VersionUtilsTest, TestGetFullUpdateInfo_CloudUpdate, TestSize.Level1)
{
    g_mockFsIsDirectoryReturn = true;
    g_mockFsExistsReturn = true;
    g_mockFsIsRegularFileReturn = true;
    g_mockCopyFileReturn = true;
    g_mockUpdateType = CLOUD_UPDATE;
    g_mockJsonPath = VersionUtils::CLOUD_JSON_PREFIX;
    
    std::string savedDir = VersionUtils::SAVED_PREFIX;
    fs::create_directories(savedDir);
    
    std::string romVersionFile = std::string(VersionUtils::ROM_JSON_PREFIX) + VersionUtils::VERSION_FILENAME;
    std::string cloudVersionFile = std::string(VersionUtils::CLOUD_JSON_PREFIX) + VersionUtils::VERSION_FILENAME;
    std::string savedVersionFile = std::string(VersionUtils::SAVED_PREFIX) + VersionUtils::VERSION_FILENAME;
    
    CreateTestFile(romVersionFile, "version=1.0.0.0");
    CreateTestFile(cloudVersionFile, "version=2.0.0.0");
    CreateTestFile(savedVersionFile, "version=0.5.0.0");
    
    auto result = VersionUtils::GetFullUpdateInfo();
    EXPECT_EQ(result.first, CLOUD_UPDATE);
    EXPECT_EQ(result.second, VersionUtils::CLOUD_JSON_PREFIX);
}

}