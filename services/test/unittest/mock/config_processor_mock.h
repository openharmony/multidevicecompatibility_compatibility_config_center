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

#ifndef COMP_CONFIG_SERVICE_CONFIG_PROCESSOR_MOCK_H
#define COMP_CONFIG_SERVICE_CONFIG_PROCESSOR_MOCK_H

#include <string>
#include <vector>
#include <memory>
#include <sqlite3.h>
#include "config_processor.h"

namespace OHOS {
namespace CompConfigService {

class ConfigProcessorMock {
public:
    ConfigProcessorMock(std::shared_ptr<sqlite3> db, const std::string &configDir)
    {
        (void)db;
        (void)configDir;
    }

    CompConfigServiceStatus ProcessConfig()
    {
        return g_mockConfigProcessorProcessConfigResult;
    }

    std::vector<ConfigMeta> LoadConfigMetas()
    {
        return g_mockConfigProcessorConfigMetas;
    }

    std::vector<ConfigMeta> GetConfigMetas() const
    {
        return g_mockConfigProcessorConfigMetas;
    }

    std::optional<ConfigMeta> GetConfigMetaByConfigName(const std::string &configName) const
    {
        (void)configName;
        if (!g_mockConfigProcessorConfigMetas.empty()) {
            return g_mockConfigProcessorConfigMetas[0];
        }
        return std::nullopt;
    }

    std::unordered_map<std::string, std::vector<std::string>> GetAppSpaceVisibleKeysMap() const
    {
        return {};
    }

    std::string GetFoldStatus() const
    {
        return g_mockConfigProcessorFoldStatus;
    }

    std::pair<CompConfigServiceStatus, std::string> LoadConfigMeta()
    {
        if (g_mockConfigProcessorProcessConfigResult != CompConfigServiceStatus::OK) {
            return {g_mockConfigProcessorProcessConfigResult, ""};
        }
        return {CompConfigServiceStatus::OK, "{}"};
    }

    std::vector<std::string> GetConfigSourceFiles() const
    {
        return g_mockConfigProcessorConfigSourceFiles;
    }
};

}
}

#endif
