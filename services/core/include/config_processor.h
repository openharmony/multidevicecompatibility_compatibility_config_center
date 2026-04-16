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
#include "compconfigstorage.h"
#include "cJSON.h"

struct ConfigMeta {
    std::string namespace_;
    std::vector<std::string> excludeProductSeries;
    std::vector<std::string> appSpaceVisibleKeys;
    std::string configName;
};

struct GeneralConfig {
    std::string bundleName;
    cJSON* configJson;
};

class ConfigProcessor {
public:
    ConfigProcessor(std::shared_ptr<sqlite3> db, const std::string& configDir);
    int32_t ProcessConfig();

    std::vector<ConfigMeta> GetConfigMetas() const {return configMetaList_;}
    std::optional<ConfigMeta> GetConfigMetaByConfigName(const std::string& configName) const;
    std::unordered_map<std::string, std::vector<std::string>> GetAppSpaceVisibleKeysMap() const;
private:
    std::string ReadJsonFile(const std::string& filePath);
    std::vector<ConfigMeta> ParseConfigMeta(const std::string& metaContent);
    std::vector<std::string> ParseCJsonArray(cJSON* arrayNode);

    std::string ConvertMetaToJsonString(const ConfigMeta& meta);
    OHOS::CompConfigDataStorage::RawSystemConfigData BuildRawConfig(const ConfigMeta& meta);

    std::vector<GeneralConfig> ParseGeneralConfig(const std::string& jsonContent);
    std::string ConvertGeneralConfigToJsonString(const GeneralConfig& config, const std::string& namespace_);
    OHOS::CompConfigDataStorage::RawSystemConfigData BuildGeneralRawConfig(const GeneralConfig& config,
    const ConfigMeta& meta);
    std::vector<OHOS::CompConfigDataStorage::RawSystemConfigData> BuildGeneralConfigFromPath(const ConfigMeta& meta);

    std::shared_ptr<sqlite3> db_;
    std::string configDir_;
    std::vector<ConfigMeta> configMetaList_;


};
#endif // CONFIG_PROCESSOR_H