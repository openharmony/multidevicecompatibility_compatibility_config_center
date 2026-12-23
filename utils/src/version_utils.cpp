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

#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include "log_util.h"
#include "version_utils.h"
#include "sign_verify.h"

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#include "version_utils_test_mock.h"
namespace fs = fsmock::OHOS::CompConfigService;
#define ifstream ifstream_mock
#define ofstream ofstream_mock
#else
namespace fs = std::filesystem;
#endif
using namespace OHOS::CompConfigCommon;
const std::string VersionUtils::DEFAULT_VERSION = "0.0.0.0";

// Verification is enabled only when the switch is explicitly defined to 0.
// Undefined or non-zero means cloud-push signature verification is disabled.
#if defined(COMPATIBILITY_CONFIG_CENTER_SIGN_VERIFY) && COMPATIBILITY_CONFIG_CENTER_SIGN_VERIFY
#define COMPCONFIG_SIGN_VERIFY_ENABLED 1
#else
#define COMPCONFIG_SIGN_VERIFY_ENABLED 0
#endif

bool VersionUtils::SafeCopyFile(const std::string& src, const std::string& filename)
{
    char resolvedSrc[PATH_MAX+1];
    if (realpath(src.c_str(), resolvedSrc) == nullptr) {
        MDC_LOGE("Failed to resolve realpath for source: %{public}s", src.c_str());
        return false;
    }
    resolvedSrc[PATH_MAX] = '\0';
    fs::path destPath = fs::path(SAVED_PREFIX) / filename;
    fs::path savedPath = fs::path(SAVED_PREFIX);
    std::string canonicalDest = fs::weakly_canonical(destPath).string();
    std::string canonicalPrefix = fs::weakly_canonical(savedPath).string();
    if (canonicalDest.find(canonicalPrefix) != 0) {
        return false;
    }
    std::string dest = destPath.string();
    std::string targetDir = fs::path(dest).parent_path().string();
    std::error_code ec;
    if (!fs::exists(targetDir, ec)) {
        if (!fs::create_directories(targetDir, ec)) {
            MDC_LOGE("Failed to create target directory: %{public}s, reason: %{public}s",
                targetDir.c_str(), ec.message().c_str());
            return false;
        }
    }
    std::ifstream is(resolvedSrc, std::ios::binary);
    if (!is.is_open()) {
        MDC_LOGE("Failed to open source file for reading: %{public}s", resolvedSrc);
        return false;
    }
    std::ofstream os(canonicalDest, std::ios::binary);
    if (!os.is_open()) {
        MDC_LOGE("Failed to open destination file for writing: %{public}s", dest.c_str());
        is.close();
        return false;
    }
    os << is.rdbuf();
    if (!os.good()) {
        MDC_LOGE("Failed to write to destination file: %{public}s", dest.c_str());
        is.close();
        os.close();
        return false;
    }
    is.close();
    os.close();
    return true;
}

bool VersionUtils::CopyFile(const std::string &srcFile)
{
    std::error_code ec;
    if (!fs::exists(srcFile, ec)) {
        if (ec) {
            MDC_LOGE("Failed to check source file: %{public}s, reason: %{public}s",
                srcFile.c_str(), ec.message().c_str());
        } else {
            MDC_LOGE("Source file does not exist: %{public}s", srcFile.c_str());
        }
        return false;
    }
    if (!fs::is_regular_file(srcFile, ec)) {
        if (ec) {
            MDC_LOGE("Failed to check file type: %{public}s, reason: %{public}s",
                srcFile.c_str(), ec.message().c_str());
        } else {
            MDC_LOGE("Source path is not a regular file: %{public}s", srcFile.c_str());
        }
        return false;
    }
    if (!SafeCopyFile(srcFile, fs::path(srcFile).filename().string())) {
        MDC_LOGE("Failed to copy file from %{public}s", srcFile.c_str());
        return false;
    }
    MDC_LOGI("Copied file from %{public}s successfully", srcFile.c_str());
    return true;
}

bool VersionUtils::CopyVersionAndConfigMetaToTargetDir(const bool isRomUpdate,
    const std::vector<std::string> &configSourceFiles)
{
    std::string prefix = "";
    if (isRomUpdate) {
        prefix = ROM_JSON_PREFIX;
    } else {
        prefix = CLOUD_JSON_PREFIX;
    }

    if (fs::exists(SAVED_PREFIX) && fs::is_directory(SAVED_PREFIX)) {
        MDC_LOGI("Try clear local saved files");
        for (const auto& entry : fs::directory_iterator(SAVED_PREFIX)) {
            fs::remove(entry.path());
        }
    }

    if (!CopyFile(std::string(prefix) + CONFIG_META_FILENAME)) {
        return false;
    }
    if (!CopyFile(std::string(prefix) + FOLD_STATUS_FILENAME)) {
        return false;
    }

    for (const auto &srcFile : configSourceFiles) {
        if (!CopyFile(srcFile)) {
            MDC_LOGE("Failed to copy config file from %{public}s", srcFile.c_str());
            return false;
        }
    }
    
    if (!CopyFile(std::string(prefix) + VERSION_FILENAME)) {
        return false;
    }
    return true;
}

std::vector<std::string> VersionUtils::SplitStringWithPattern(const std::string &str, const char pattern)
{
    std::vector<std::string> result;
    std::istringstream ss(str);
    std::string item;
    while (std::getline(ss, item, pattern)) {
        result.emplace_back(item);
    }
    return result;
}

void VersionUtils::TrimString(std::string &inputStr)
{
    inputStr.erase(inputStr.begin(),
                   std::find_if(inputStr.begin(), inputStr.end(), [](unsigned char ch) { return !std::isspace(ch); }));
    inputStr.erase(
        std::find_if(inputStr.rbegin(), inputStr.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(),
        inputStr.end());
}

VersionUtils::VersionInfo VersionUtils::ReadVersionFromFile(const std::string &filePath)
{
    VersionInfo versionInfo;
    std::ifstream versionFile(filePath);
    if (!versionFile.good()) {
        MDC_LOGE("Failed to open version file at path: %{public}s", filePath.c_str());
        return versionInfo;
    }
    std::string line;
    std::getline(versionFile, line);
    versionFile.close();

    auto versionStr = SplitStringWithPattern(line, '=');
    if (versionStr.size() < VERSION_STRING_MIN_NUM) {
        MDC_LOGE("Invalid version file format, expected 'key=value' format");
        return versionInfo;
    }

    TrimString(versionStr[1]);
    versionInfo.rawVersion = versionStr[1];

    auto versionParts = SplitStringWithPattern(versionInfo.rawVersion, '.');
    if (versionParts.size() >= VERSION_LEN) {
        versionInfo.versionParts.assign(versionParts.begin(), versionParts.begin() + VERSION_LEN);
    } else {
        versionInfo.versionParts = versionParts;
        while (versionInfo.versionParts.size() < VERSION_LEN) {
            versionInfo.versionParts.emplace_back("0");
        }
    }

    MDC_LOGI("Read version from path=%{public}s, version=%{public}s", filePath.c_str(), versionInfo.rawVersion.c_str());
    return versionInfo;
}

bool VersionUtils::CompareVersions(const VersionInfo &v1, const VersionInfo &v2, bool lessThan)
{
    if (v1.versionParts.size() != VERSION_LEN || v2.versionParts.size() != VERSION_LEN) {
        MDC_LOGE("Invalid version info, version parts size should be %d", VERSION_LEN);
        return false;
    }

    for (int32_t i = 0; i < VERSION_LEN; ++i) {
        if (v1.versionParts[i] == v2.versionParts[i]) {
            continue;
        }
        int32_t val1 = strtol(v1.versionParts[i].c_str(), nullptr, DEC);
        int32_t val2 = strtol(v2.versionParts[i].c_str(), nullptr, DEC);
        bool result = lessThan ? (val1 < val2) : (val1 > val2);
        MDC_LOGI("Comparing version part index=%{public}d, v1=%{public}s, v2=%{public}s, result=%{public}d", i,
                 v1.versionParts[i].c_str(), v2.versionParts[i].c_str(), result);
        return result;
    }
    MDC_LOGI("Versions are equal, v1=%{public}s, v2=%{public}s", v1.rawVersion.c_str(), v2.rawVersion.c_str());
    return false;
}

bool VersionUtils::IsCloudPackageVerified()
{
#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
    return ::OHOS::CompConfigService::g_mockCloudPackageVerifyResult;
#else
    // Cloud version is valid only when every file in the package passes verification.
    return SignVerify::VerifyCloudPackage();
#endif
}

std::pair<FullUpdateType, std::string> VersionUtils::DecideCloudVerifyFallback(
    const VersionInfo &romVersionInfo, const VersionInfo &savedVersionInfo)
{
    if (!CompareVersions(savedVersionInfo, romVersionInfo, true)) {
        MDC_LOGI("Saved version is not less than ROM version, no update needed");
        return {NO_UPDATE, SAVED_PREFIX};
    }
    MDC_LOGI("Fallback to ROM update, version=%{public}s", romVersionInfo.rawVersion.c_str());
    return {ROM_UPDATE, ROM_JSON_PREFIX};
}

std::pair<FullUpdateType, std::string> VersionUtils::DecideUpdateType(
    const VersionInfo &romVersionInfo, const VersionInfo &cloudVersionInfo,
    const VersionInfo &savedVersionInfo)
{
    bool romGreater = CompareVersions(romVersionInfo, cloudVersionInfo, false);
    bool cloudGreater = CompareVersions(cloudVersionInfo, romVersionInfo, false);

    VersionInfo maxVersionInfo;
    std::string jsonPath;
    FullUpdateType updateType = NO_UPDATE;
    if (romGreater || !cloudGreater) {
        maxVersionInfo = romVersionInfo;
        jsonPath = ROM_JSON_PREFIX;
        updateType = ROM_UPDATE;
    } else {
        maxVersionInfo = cloudVersionInfo;
        jsonPath = CLOUD_JSON_PREFIX;
        updateType = CLOUD_UPDATE;
    }

    bool savedLessThanMax = CompareVersions(savedVersionInfo, maxVersionInfo, true);
    if (!savedLessThanMax) {
        MDC_LOGI("Saved version is not less than max version, no update needed");
        return {NO_UPDATE, jsonPath};
    }

#if COMPCONFIG_SIGN_VERIFY_ENABLED
    if (updateType == CLOUD_UPDATE && !IsCloudPackageVerified()) {
        MDC_LOGE("Cloud package verification failed, treat cloud version as absent");
        return DecideCloudVerifyFallback(romVersionInfo, savedVersionInfo);
    }
#else
    MDC_LOGI("Cloud-push signature verification is disabled for this product");
#endif

    MDC_LOGI("Full update needed, update type=%{public}d, version=%{public}s", updateType,
             maxVersionInfo.rawVersion.c_str());
    return {updateType, jsonPath};
}

std::pair<FullUpdateType, std::string> VersionUtils::GetFullUpdateInfo()
{
#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
    return {::OHOS::CompConfigService::g_mockUpdateType, ::OHOS::CompConfigService::g_mockJsonPath};
#endif
    auto romVersionInfo = ReadVersionFromFile(std::string(ROM_JSON_PREFIX) + VERSION_FILENAME);
    // Verify version.txt before comparing, so a tampered cloud package is treated as absent
    // (default version) and can never be selected as CLOUD_UPDATE.
    VersionInfo cloudVersionInfo;
#if COMPCONFIG_SIGN_VERIFY_ENABLED
    if (SignVerify::VerifyVersionFile()) {
        cloudVersionInfo = ReadVersionFromFile(std::string(CLOUD_JSON_PREFIX) + VERSION_FILENAME);
    } else {
        MDC_LOGE("Cloud version.txt verification failed, treat cloud version as absent");
    }
#else
    cloudVersionInfo = ReadVersionFromFile(std::string(CLOUD_JSON_PREFIX) + VERSION_FILENAME);
#endif
    auto savedVersionInfo = ReadVersionFromFile(std::string(SAVED_PREFIX) + VERSION_FILENAME);

    MDC_LOGI("ROM version: %{public}s, Cloud version: %{public}s, Saved version: %{public}s",
             romVersionInfo.rawVersion.c_str(), cloudVersionInfo.rawVersion.c_str(),
             savedVersionInfo.rawVersion.c_str());

    return DecideUpdateType(romVersionInfo, cloudVersionInfo, savedVersionInfo);
}
#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#undef ifstream
#undef ofstream
#endif