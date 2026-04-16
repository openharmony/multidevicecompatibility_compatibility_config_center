#ifndef BUNDLE_CONFIG_PROCESSOR_H
#define BUNDLE_CONFIG_PROCESSOR_H

#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <memory>
#include <sqlite3.h>
#include "log_util.h"
#include <json/json.h>

#include "bundle_info.h"
#include "compconfigstorage.h"

struct JsonProfile {
    std::string bundleName;
    int profileType;
    std::map<OHOS::AppExecFwk::ProfileType, std::string> profileContents;
};

struct BundleVersionInfo
{
    std::string bundleName;
    uint32_t versionCode = 0;
};

class BundleConfigProcessor {
public:
    explicit BundleConfigProcessor(std::shared_ptr<sqlite3> db);
    ~BundleConfigProcessor() = default;

    int ProcessBundles();

    std::unordered_map<std::string, std::vector<JsonProfile>> GetAllJsonProfiles() const { return jsonProfilesMap_; }
    std::unordered_map<std::string, std::string> GetBundleNameToVersion() const { return bundleNameToVersion_; }
    std::pair<int, std::vector<OHOS::CompConfigDataStorage::AppVersionData>> GenerateAndSaveAppVersions(bool autoSave = true);
    int ParseBundleInfo();

private:
    static std::vector<OHOS::AppExecFwk::ProfileType> GetDefaultProfileTypes() {
        return {
            OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE,
        };
    };

    int GetDeveloperConfig(const std::vector<OHOS::AppExecFwk::ProfileType>& profileTypes = GetDefaultProfileTypes());

    std::vector<BundleVersionInfo> GetAllBundleInfo(std::vector<OHOS::AppExecFwk::ApplicationInfo>& appInfos);

    std::shared_ptr<sqlite3> db_;
    std::unordered_map<std::string, std::vector<JsonProfile>> jsonProfilesMap_;
    std::unordered_map<std::string, std::string> bundleNameToVersion_;

    static constexpr const int DEFAULT_USER_ID = -3;
};
#endif // BUNDLE_CONFIG_PROCESSOR_H