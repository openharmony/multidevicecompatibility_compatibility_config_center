#ifndef VERSION_UTILS_H
#define VERSION_UTILS_H

#include <string>
#include <vector>
#include <tuple>

enum FullUpdateType {
    ROMUPDATE,
    CLOUDUPDATE,
    NOUPDATE
};

class VersionUtils {
public:
    static constexpr size_t VERSION_STRING_MIN_NUM = 2;
    static constexpr int32_t VERSION_LEN = 4;
    static constexpr int32_t DEC = 10;
    static const std::string DEFAULT_VERSION;

    static constexpr const char* ROM_JSON_PREFIX = "/data/";
    static constexpr const char* CLOUD_JSON_PREFIX = "/data/cloud/";
    static constexpr const char* SAVED_PREFIX = "/data/saved/";

    static constexpr const char* VERSION_FILENAME = "version.txt";
    static constexpr const char* CONFIG_META_FILENAME = "config_meta.json";

    struct VersionInfo {
        std::string rawVersion;
        std::vector<std::string> versionParts;

        VersionInfo() : rawVersion(DEFAULT_VERSION), versionParts(VERSION_LEN, "0"){}
    };

    static VersionInfo ReadVersionFromFile(const std::string& filePath);
    static bool CompareVersions(const VersionInfo& v1, const VersionInfo& v2, bool lessThan);
    static std::pair<FullUpdateType, std::string> GetFullUpdateInfo();
    static bool CopyVersionAndConfigMetaToTargetDir(const bool isRomUpdate = true);
    static bool CopyFile(const std::string &srcFile, const std::string &dstFile);

private:
    static std::vector<std::string> SplitStringWithPattern(const std::string &str, const char pattern);
    static void TrimString(std::string &inputStr);

};
#endif // VERSION_UTILS_H