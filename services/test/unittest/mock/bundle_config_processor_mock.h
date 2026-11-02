/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

#ifndef COMP_CONFIG_SERVICE_BUNDLE_CONFIG_PROCESSOR_MOCK_H
#define COMP_CONFIG_SERVICE_BUNDLE_CONFIG_PROCESSOR_MOCK_H

#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <memory>
#include <sqlite3.h>
#include "bundle_config_processor.h"

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK

namespace OHOS {
namespace CompConfigService {

class BundleConfigProcessorMock {
public:
    explicit BundleConfigProcessorMock(std::shared_ptr<sqlite3> db)
    {
        (void)db;
    }

    ~BundleConfigProcessorMock() = default;

    CompConfigServiceStatus ProcessBundles()
    {
        return g_mockBundleConfigProcessorProcessBundlesResult;
    }

    std::unordered_map<std::string, std::vector<JsonProfile>> GetAllJsonProfiles() const
    {
        return {};
    }

    std::unordered_map<std::string, int> GetBundleNameToVersion() const
    {
        return {};
    }

    using AppVersionList = std::vector<OHOS::CompConfigDataStorage::AppVersionData>;
    using AppVersionResult = std::pair<CompConfigServiceStatus, AppVersionList>;
    AppVersionResult GenerateAndSaveAppVersions(bool autoSave = true)
    {
        (void)autoSave;
        return {g_mockGenerateAndSaveAppVersionsResult, g_mockAppVersionList};
    }

    CompConfigServiceStatus ParseBundleInfo()
    {
        return g_mockParseBundleInfoResult;
    }

    CompConfigServiceStatus BuildDeveloperConfig(
        const std::vector<OHOS::AppExecFwk::ProfileType> &profileTypes = GetDefaultProfileTypes())
    {
        (void)profileTypes;
        return g_mockBuildDeveloperConfigResult;
    }

    const std::vector<std::string>& GetUnSupportedAppBundleNames() const
    {
        return g_mockUnSupportedAppBundleNames;
    }

    static sptr<AppExecFwk::IBundleMgr> GetBundleManager()
    {
        if (g_useMockBundleMgr) {
            return OHOS::CompConfigService::GetMockBundleManager();
        }
        return nullptr;
    }

private:
    static std::vector<OHOS::AppExecFwk::ProfileType> GetDefaultProfileTypes()
    {
        return {
            OHOS::AppExecFwk::ProfileType::EASY_GO_PROFILE,
        };
    }

    std::vector<std::string> g_mockEmptyBundleNames;
};

}
}

#endif

#endif
