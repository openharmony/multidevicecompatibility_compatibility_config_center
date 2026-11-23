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

#ifndef BUNDLE_CONFIG_PROCESSOR_H
#define BUNDLE_CONFIG_PROCESSOR_H

#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <memory>
#include <sqlite3.h>
#include "bundle_mgr_interface.h"

#include "bundle_info.h"
#include "comp_config_storage.h"
#include "service_error_info.h"

namespace OHOS {
namespace CompConfigService {
struct JsonProfile {
    std::string bundleName;
    std::map<OHOS::AppExecFwk::ProfileType, std::string> profileContents;
};

struct BundleVersionInfo {
    std::string bundleName;
    uint32_t versionCode = 0;
};

class BundleConfigProcessor {
    friend class MergeConfigProcessorTest;
    friend class BundleConfigProcessorTest;
public:
    explicit BundleConfigProcessor(std::shared_ptr<CompConfigStorage> storage);
    ~BundleConfigProcessor() = default;

    CompConfigServiceStatus ProcessBundles();

    std::unordered_map<std::string, std::vector<JsonProfile>> GetAllJsonProfiles() const
    {
        return jsonProfilesMap_;
    }
    std::unordered_map<std::string, int> GetBundleNameToVersion() const
    {
        return bundleNameToVersion_;
    }
    using AppVersionList = std::vector<OHOS::CompConfigService::AppVersionData>;
    using AppVersionResult = std::pair<CompConfigServiceStatus, AppVersionList>;
    AppVersionResult GenerateAndSaveAppVersions(bool autoSave = true);
    CompConfigServiceStatus ParseBundleInfo();
    CompConfigServiceStatus BuildDeveloperConfig(
        const std::vector<OHOS::AppExecFwk::ProfileType> &profileTypes = GetDefaultProfileTypes());
    
    const std::vector<std::string>& GetUnSupportedAppBundleNames() const
    {
        return unSupportedAppBundles_;
    }

    static sptr<AppExecFwk::IBundleMgr> GetBundleManager();

private:
    static std::vector<OHOS::AppExecFwk::ProfileType> GetDefaultProfileTypes()
    {
        return {
            OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE,
        };
    };

    std::vector<BundleVersionInfo> GetAllBundleInfo(std::vector<OHOS::AppExecFwk::ApplicationInfo> &appInfos);

    std::shared_ptr<CompConfigStorage> storage_;
    std::unordered_map<std::string, std::vector<JsonProfile>> jsonProfilesMap_;
    std::unordered_map<std::string, int> bundleNameToVersion_;
    std::vector<std::string> unSupportedAppBundles_;

    static constexpr const int DEFAULT_USER_ID = -3;
};
} // namespace CompConfigService
} // namespace OHOS
#endif // BUNDLE_CONFIG_PROCESSOR_H