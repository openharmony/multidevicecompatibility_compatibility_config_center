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

#ifndef VERSION_UTILS_H
#define VERSION_UTILS_H

#include <string>
#include <vector>
#include <tuple>

enum FullUpdateType { ROM_UPDATE, CLOUD_UPDATE, NO_UPDATE, RECOVER_FROM_BACKUP };

class VersionUtils {
public:
    static constexpr size_t VERSION_STRING_MIN_NUM = 2;
    static constexpr int32_t VERSION_LEN = 4;
    static constexpr int32_t DEC = 10;
    static const std::string DEFAULT_VERSION;

    static constexpr const char *ROM_JSON_PREFIX = "/system/etc/multDeviceCenter/";
    static constexpr const char *CLOUD_JSON_PREFIX =
        "/data/service/el1/public/update/param_service/install/system/etc/multDeviceCenter/";
    static constexpr const char *SAVED_PREFIX =
        "/data/service/el1/public/multidevicecompatibility/compatibility_config_center/";

    static constexpr const char *VERSION_FILENAME = "version.txt";
    static constexpr const char *CONFIG_META_FILENAME = "config_meta.json";
    static constexpr const char *FOLD_STATUS_FILENAME = "fold_status.json";

    struct VersionInfo {
        std::string rawVersion;
        std::vector<std::string> versionParts;

        VersionInfo() : rawVersion(DEFAULT_VERSION), versionParts(VERSION_LEN, "0") {}
    };

    static VersionInfo ReadVersionFromFile(const std::string &filePath);
    static bool CompareVersions(const VersionInfo &v1, const VersionInfo &v2, bool lessThan);
    static std::pair<FullUpdateType, std::string> GetFullUpdateInfo();
    static bool CopyVersionAndConfigMetaToTargetDir(const bool isRomUpdate,
        const std::vector<std::string> &configSourceFiles);
    static bool CopyFile(const std::string &srcFile);

private:
    static std::pair<FullUpdateType, std::string> DecideUpdateType(
        const VersionInfo &romVersionInfo, const VersionInfo &cloudVersionInfo,
        const VersionInfo &savedVersionInfo);
    static bool IsCloudPackageVerified();
    static std::pair<FullUpdateType, std::string> DecideCloudVerifyFallback(
        const VersionInfo &romVersionInfo, const VersionInfo &savedVersionInfo);
    static std::vector<std::string> SplitStringWithPattern(const std::string &str, const char pattern);
    static void TrimString(std::string &inputStr);
    static bool SafeCopyFile(const std::string &src, const std::string &filename);
};
#endif // VERSION_UTILS_H