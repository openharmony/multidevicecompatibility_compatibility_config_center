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
#include "version_utils.h"

using namespace testing;
using namespace testing::ext;

namespace fs = std::filesystem;

class VersionUtilsTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static std::string testDir_;
    static void CreateTestFile(const std::string& filename, const std::string& content);
    static void CleanTestDir();
};

std::string VersionUtilsTest::testDir_ = "/data/local/tmp/version_utils_test/";

void VersionUtilsTest::SetUpTestCase() {
    CleanTestDir();
    fs::create_directories(testDir_);
}

void VersionUtilsTest::TearDownTestCase() {
    CleanTestDir();
}

void VersionUtilsTest::SetUp() {}

void VersionUtilsTest::TearDown() {
    CleanTestDir();
    fs::create_directories(testDir_);
}

void VersionUtilsTest::CreateTestFile(const std::string& filename, const std::string& content) {
    std::string filepath = testDir_ + filename;
    std::ofstream file(filepath);
    file << content;
    file.close();
}

void VersionUtilsTest::CleanTestDir() {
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
    v1.versionParts = {"1", "2"};
    
    VersionUtils::VersionInfo v2;
    v2.rawVersion = "3.4.5.6";
    v2.versionParts = {"3", "4", "5", "6"};
    
    bool result = VersionUtils::CompareVersions(v1, v2, true);
    EXPECT_EQ(result, false);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_InvalidPartsSize_V2, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = {"1", "2", "3", "4"};
    
    VersionUtils::VersionInfo v2;
    v2.versionParts = {"5", "6"};
    
    bool result = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(result, false);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_EqualVersions, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = {"1", "2", "3", "4"};
    
    VersionUtils::VersionInfo v2;
    v2.versionParts = {"1", "2", "3", "4"};
    
    bool resultLess = VersionUtils::CompareVersions(v1, v2, true);
    bool resultGreater = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(resultLess, false);
    EXPECT_EQ(resultGreater, false);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_LessThanTrue, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = {"1", "0", "0", "0"};
    
    VersionUtils::VersionInfo v2;
    v2.versionParts = {"2", "0", "0", "0"};
    
    bool result = VersionUtils::CompareVersions(v1, v2, true);
    EXPECT_EQ(result, true);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_LessThanFalse, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = {"2", "0", "0", "0"};
    
    VersionUtils::VersionInfo v2;
    v2.versionParts = {"1", "0", "0", "0"};
    
    bool result = VersionUtils::CompareVersions(v1, v2, true);
    EXPECT_EQ(result, false);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_GreaterThanTrue, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = {"2", "0", "0", "0"};
    
    VersionUtils::VersionInfo v2;
    v2.versionParts = {"1", "0", "0", "0"};
    
    bool result = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(result, true);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_GreaterThanFalse, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = {"1", "0", "0", "0"};
    
    VersionUtils::VersionInfo v2;
    v2.versionParts = {"2", "0", "0", "0"};
    
    bool result = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(result, false);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_PartialEqual_FirstPart, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = {"1", "2", "0", "0"};
    
    VersionUtils::VersionInfo v2;
    v2.versionParts = {"1", "1", "0", "0"};
    
    bool result = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(result, true);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_PartialEqual_SecondPart, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = {"1", "2", "3", "0"};
    
    VersionUtils::VersionInfo v2;
    v2.versionParts = {"1", "2", "2", "0"};
    
    bool result = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(result, true);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_FirstPartDifferent, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = {"5", "0", "0", "0"};
    
    VersionUtils::VersionInfo v2;
    v2.versionParts = {"3", "9", "9", "9"};
    
    bool result = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(result, true);
}

HWTEST_F(VersionUtilsTest, TestCompareVersions_LastPartDifferent, TestSize.Level1)
{
    VersionUtils::VersionInfo v1;
    v1.versionParts = {"1", "2", "3", "5"};
    
    VersionUtils::VersionInfo v2;
    v2.versionParts = {"1", "2", "3", "4"};
    
    bool result = VersionUtils::CompareVersions(v1, v2, false);
    EXPECT_EQ(result, true);
}

HWTEST_F(VersionUtilsTest, TestGetFullUpdateInfo_ReturnType, TestSize.Level1)
{
    auto result = VersionUtils::GetFullUpdateInfo();
    EXPECT_TRUE(result.first == ROMUPDATE || result.first == CLOUDUPDATE || result.first == NOUPDATE);
}

HWTEST_F(VersionUtilsTest, TestGetFullUpdateInfo_ReturnPair, TestSize.Level1)
{
    auto result = VersionUtils::GetFullUpdateInfo();
    EXPECT_EQ(result.first, NOUPDATE);
}

HWTEST_F(VersionUtilsTest, TestCopyFile_SourceNotExist, TestSize.Level1)
{
    bool result = VersionUtils::CopyFile(testDir_ + "nonexistent.txt", testDir_ + "dest.txt");
    EXPECT_EQ(result, false);
}

HWTEST_F(VersionUtilsTest, TestCopyFile_Success, TestSize.Level1)
{
    CreateTestFile("source.txt", "test content");
    bool result = VersionUtils::CopyFile(testDir_ + "source.txt", testDir_ + "dest.txt");
    EXPECT_EQ(result, true);
    
    std::ifstream destFile(testDir_ + "dest.txt");
    std::string content;
    std::getline(destFile, content);
    EXPECT_EQ(content, "test content");
    destFile.close();
}

HWTEST_F(VersionUtilsTest, TestCopyFile_CreateDirSuccess, TestSize.Level1)
{
    CreateTestFile("source2.txt", "content");
    bool result = VersionUtils::CopyFile(testDir_ + "source2.txt", testDir_ + "subdir/dest2.txt");
    EXPECT_EQ(result, true);
    EXPECT_TRUE(fs::exists(testDir_ + "subdir"));
}

HWTEST_F(VersionUtilsTest, TestCopyFile_OverwriteExisting, TestSize.Level1)
{
    CreateTestFile("overwrite_src.txt", "new content");
    CreateTestFile("overwrite_dest.txt", "old content");
    
    bool result = VersionUtils::CopyFile(testDir_ + "overwrite_src.txt", testDir_ + "overwrite_dest.txt");
    EXPECT_EQ(result, true);
    
    std::ifstream destFile(testDir_ + "overwrite_dest.txt");
    std::string content;
    std::getline(destFile, content);
    EXPECT_EQ(content, "new content");
    destFile.close();
}

HWTEST_F(VersionUtilsTest, TestCopyFile_DirectoryAsSource, TestSize.Level1)
{
    fs::create_directories(testDir_ + "src_dir");
    bool result = VersionUtils::CopyFile(testDir_ + "src_dir", testDir_ + "dest_dir");
    EXPECT_EQ(result, false);
}

HWTEST_F(VersionUtilsTest, TestCopyFile_EmptyFile, TestSize.Level1)
{
    CreateTestFile("empty_source.txt", "");
    bool result = VersionUtils::CopyFile(testDir_ + "empty_source.txt", testDir_ + "empty_dest.txt");
    EXPECT_EQ(result, true);
}

HWTEST_F(VersionUtilsTest, TestCopyFile_DeepNestedPath, TestSize.Level1)
{
    CreateTestFile("deep_source.txt", "deep content");
    bool result = VersionUtils::CopyFile(testDir_ + "deep_source.txt", 
        testDir_ + "deep/nested/path/deep_dest.txt");
    EXPECT_EQ(result, true);
    EXPECT_TRUE(fs::exists(testDir_ + "deep/nested/path"));
}

}