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

#include "version_utils.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include "log_util.h"
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;
using namespace OHOS::CompConfigCommon;
const std::string VersionUtils::DEFAULT_VERSION = "0.0.0.0";

// default isRomUpdate = true
bool VersionUtils::CopyVersionAndConfigMetaToTargetDir(const bool isRomUpdate)
{
    std::string prefix = "";
    if (isRomUpdate) {
        prefix = ROM_JSON_PREFIX;
    } else {
        prefix = CLOUD_JSON_PREFIX;
    }

    if (!VersionUtils::CopyFile(std::string(prefix) + VERSION_FILENAME,
        std::string(SAVED_PREFIX) + VERSION_FILENAME)) {
        return false;
    }
    if (!VersionUtils::CopyFile(std::string(prefix) + CONFIG_META_FILENAME,
        std::string(SAVED_PREFIX) + CONFIG_META_FILENAME)) {
        return false;
    }
    if (!VersionUtils::CopyFile(std::string(prefix) + FOLD_STATUS_FILENAME,
        std::string(SAVED_PREFIX) + FOLD_STATUS_FILENAME)) {
        return false;
    }
    return true;
}

bool VersionUtils::CopyFile(const std::string &srcFile, const std::string &dstFile)
{
    if (!fs::exists(srcFile)) {
        MDC_LOGE("Source file does not exist: %{public}s", srcFile.c_str());
        return false;
    }
    std::error_code ec;

    if (!fs::is_regular_file(srcFile)) {
        MDC_LOGE("Source path is not a regular file: %{public}s", srcFile.c_str());
        return false;
    }
    std::string targetDir = fs::path(dstFile).parent_path().string();
    if (!fs::exists(targetDir)) {
        if (!fs::create_directories(targetDir, ec)) {
            MDC_LOGE("Failed to create target directory: %{public}s, reason: %{public}s",
                targetDir.c_str(), ec.message().c_str());
            return false;
        }
        MDC_LOGI("Created target directory: %{public}s", targetDir.c_str());
    }

    fs::copy_file(srcFile, dstFile, fs::copy_options::overwrite_existing, ec);
    if (ec) {
        MDC_LOGE("Failed to copy file from %{public}s to %{public}s, reason: %{public}s",
            srcFile.c_str(), dstFile.c_str(), ec.message().c_str());
        return false;
    }
    MDC_LOGI("Copied file from %{public}s to %{public}s successfully", srcFile.c_str(), dstFile.c_str());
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
    inputStr.erase(inputStr.begin(), std::find_if(inputStr.begin(), inputStr.end(), [](unsigned char ch) {
        return !std::isspace(ch);
    }));
    inputStr.erase(std::find_if(inputStr.rbegin(), inputStr.rend(), [](unsigned char ch) {
        return !std::isspace(ch);
        }).base(), inputStr.end());
}

VersionUtils::VersionInfo VersionUtils::ReadVersionFromFile(const std::string& filePath)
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

bool VersionUtils::CompareVersions(const VersionInfo& v1, const VersionInfo& v2, bool lessThan)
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
        MDC_LOGI("Comparing version part index=%{public}d, v1=%{public}s, v2=%{public}s, result=%{public}d",
            i, v1.versionParts[i].c_str(), v2.versionParts[i].c_str(), result);
        return result;
    }
    MDC_LOGI("Versions are equal, v1=%{public}s, v2=%{public}s", v1.rawVersion.c_str(), v2.rawVersion.c_str());
    return false;
}

std::pair<FullUpdateType, std::string> VersionUtils::GetFullUpdateInfo()
{
    auto romVersionInfo = ReadVersionFromFile(std::string(ROM_JSON_PREFIX) + VERSION_FILENAME);
    auto cloudVersionInfo = ReadVersionFromFile(std::string(CLOUD_JSON_PREFIX) + VERSION_FILENAME);
    auto savedVersionInfo = ReadVersionFromFile(std::string(SAVED_PREFIX) + VERSION_FILENAME);

    MDC_LOGI("ROM version: %{public}s, Cloud version: %{public}s, Saved version: %{public}s",
        romVersionInfo.rawVersion.c_str(), cloudVersionInfo.rawVersion.c_str(), savedVersionInfo.rawVersion.c_str());

    bool romGreater = CompareVersions(romVersionInfo, cloudVersionInfo, false);
    bool cloudGreater = CompareVersions(cloudVersionInfo, romVersionInfo, false);

    VersionInfo maxVersionInfo;
    std::string jsonPath;
    FullUpdateType updateType = NOUPDATE;
    if (romGreater || !cloudGreater) {
        maxVersionInfo = romVersionInfo;
        jsonPath = ROM_JSON_PREFIX;
        updateType = ROMUPDATE;
    } else {
        maxVersionInfo = cloudVersionInfo;
        jsonPath = CLOUD_JSON_PREFIX;
        updateType = CLOUDUPDATE;
    }

    bool savedLessThanMax = CompareVersions(savedVersionInfo, maxVersionInfo, true);
    if (!savedLessThanMax) {
        MDC_LOGI("Saved version is not less than max version, no update needed");
        return {NOUPDATE, ""};
    }
    MDC_LOGI("Full update needed, update type=%{public}d, version=%{public}s",
        updateType, maxVersionInfo.rawVersion.c_str());
    return {updateType, jsonPath};
}