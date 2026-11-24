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

#ifndef CONFIG_PROCESSOR_H
#define CONFIG_PROCESSOR_H

#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <memory>
#include <sqlite3.h>
#include <cstring>
#include <hilog/log.h>
#include "comp_config_storage.h"
#include "cJSON.h"
#include "service_error_info.h"

namespace OHOS {
namespace CompConfigService {
struct ConfigMeta {
    std::string namespace_;
    std::vector<std::string> excludeProductSeries;
    std::vector<std::string> appSpaceVisibleKeys;
    std::string configName;
};

struct GeneralConfig {
    std::string bundleName;
    cJSON *configJson;
};

class ConfigProcessor {
public:
    explicit ConfigProcessor(const std::string &configDir, std::shared_ptr<CompConfigStorage> storage);
    CompConfigServiceStatus ProcessConfig();
    std::vector<ConfigMeta> LoadConfigMetas();
    std::vector<ConfigMeta> GetConfigMetas() const
    {
        return configMetaList_;
    }
    std::optional<ConfigMeta> GetConfigMetaByConfigName(const std::string &configName) const;
    std::unordered_map<std::string, std::vector<std::string>> GetAppSpaceVisibleKeysMap() const;

    std::string GetFoldStatus() const
    {
        return foldStatus_;
    }
    std::pair<CompConfigServiceStatus, std::string> LoadConfigMeta();
    std::vector<std::string> GetConfigSourceFiles() const
    {
        return configSourceFiles_;
    }

private:
    std::string ReadJsonFile(const std::string &filePath);
    std::vector<ConfigMeta> ParseConfigMeta(const std::string &metaContent);
    std::vector<std::string> ParseCJsonArray(cJSON *arrayNode);

    std::string ConvertMetaToJsonString(const ConfigMeta &meta);
    OHOS::CompConfigService::RawSystemConfigData BuildRawConfig(const ConfigMeta &meta);

    std::vector<GeneralConfig> ParseGeneralConfig(const std::string &jsonContent);
    std::string ConvertGeneralConfigToJsonString(const GeneralConfig &config, const std::string &namespace_);
    OHOS::CompConfigService::RawSystemConfigData BuildGeneralRawConfig(const GeneralConfig &config,
        const ConfigMeta &meta);
    std::vector<OHOS::CompConfigService::RawSystemConfigData> BuildGeneralConfigFromPath(const ConfigMeta &meta);

    std::shared_ptr<CompConfigStorage> storage_;
    std::string configDir_;
    std::string foldStatus_;
    std::string foldStatusDir_;
    std::vector<ConfigMeta> configMetaList_;
    std::vector<std::string> configSourceFiles_;
};
} // namespace CompConfigService
} // namespace OHOS
#endif // CONFIG_PROCESSOR_H