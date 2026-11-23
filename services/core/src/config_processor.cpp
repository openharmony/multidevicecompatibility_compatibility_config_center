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

#include <cstdio>
#include <filesystem>
#include "config_processor.h"
#include "log_util.h"
#include "diag_reporter.h"
#include "parameter.h"
#include <sstream>
#include "version_utils.h"
#include "device_helper.h"
#include "json_utils.h"

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#include "version_utils_test_mock.h"
#include "mock_device_helper.h"
#define DeviceHelper DeviceHelperMock
#define VersionUtils VersionUtilsMock
#define ftell ftell_mock
#define fseek fseek_mock
#define fclose fclose_mock
#define cJSON_PrintUnformatted cJSON_PrintUnformatted_mock
#define cJSON_CreateObject cJSON_CreateObject_mock
#endif

using namespace std;
using namespace OHOS::CompConfigCommon;

namespace OHOS {
namespace CompConfigService {
ConfigProcessor::ConfigProcessor(const std::string &configDir, std::shared_ptr<CompConfigStorage> storage)
    : storage_(storage), configDir_(configDir)
{
}

std::pair<CompConfigServiceStatus, std::string> ConfigProcessor::LoadConfigMeta()
{
    foldStatus_ = OHOS::CompConfigCommon::DeviceHelper::GetFoldScreenStatus(configDir_);
    if (foldStatus_ == "unknown") {
        foldStatus_ = "NO_FOLD";
    }
    if (foldStatus_ == "NO_FOLD") {
        foldStatusDir_ = configDir_;
    } else {
        foldStatusDir_ = configDir_ + foldStatus_ + "/";
    }
    MDC_LOGI("Fold status: %{public}s, using path: %{public}s", foldStatus_.c_str(), foldStatusDir_.c_str());

    std::string metaFilePath = configDir_ + VersionUtils::CONFIG_META_FILENAME;
    std::string metaContent = ReadJsonFile(metaFilePath);
    if (metaContent.empty()) {
        MDC_LOGE_REPORT("Failed to read config meta file at path: %{public}s", metaFilePath.c_str());
        return {CompConfigServiceStatus::FILE_READ_ERROR, ""};
    }

    return {CompConfigServiceStatus::OK, metaContent};
}

CompConfigServiceStatus ConfigProcessor::ProcessConfig()
{
    auto [loadRet, metaContent] = LoadConfigMeta();
    if (loadRet != CompConfigServiceStatus::OK) {
        return loadRet;
    }

    configMetaList_ = ParseConfigMeta(metaContent);
    if (configMetaList_.empty()) {
        MDC_LOGE_REPORT("No valid config meta found in meta file");
        return CompConfigServiceStatus::JSON_PARSE_ERROR;
    }
    MDC_LOGI("Parsed %{public}zu config meta entries", configMetaList_.size());

    std::vector<OHOS::CompConfigService::RawSystemConfigData> allRawConfigs;
    for (const auto &meta : configMetaList_) {
        if (meta.configName.empty()) {
            continue;
        }
        if (std::find(meta.excludeProductSeries.begin(), meta.excludeProductSeries.end(), foldStatus_) !=
            meta.excludeProductSeries.end()) {
            MDC_LOGI("Skipping config '%{public}s' for fold status '%{public}s'", meta.configName.c_str(),
                     foldStatus_.c_str());
            continue;
        }
        auto rawConfigs = BuildGeneralConfigFromPath(meta);
        allRawConfigs.insert(allRawConfigs.end(), rawConfigs.begin(), rawConfigs.end());
    }
    if (!allRawConfigs.empty()) {
        std::vector<OHOS::CompConfigService::RawSystemConfigData> mergedConfigs =
            Utils::MergeInternalConfigs(allRawConfigs);
        TransactionGuard guard(storage_);
        if (!guard.IsBeginSuccess()) {
            MDC_LOGE_REPORT("Failed to begin transaction");
            return CompConfigServiceStatus::DB_ERROR;
        }
        CompConfigServiceStatus ret = storage_->ClearRawSystemConfigTable();
        if (ret != CompConfigServiceStatus::OK) {
            MDC_LOGE_REPORT("Failed to clear raw system config table");
            return ret;
        }
        ret = storage_->BatchInsertRawSystemConfig(mergedConfigs);
        if (ret != CompConfigServiceStatus::OK) {
            MDC_LOGE_REPORT("Failed to batch insert all raw system configs");
            return ret;
        }
        guard.Commit();
    }
    MDC_LOGI("Completed config processing, inserted %{public}zu raw configs", allRawConfigs.size());
    return CompConfigServiceStatus::OK;
}

std::vector<ConfigMeta> ConfigProcessor::LoadConfigMetas()
{
    if (!configMetaList_.empty()) {
        return configMetaList_;
    }
    auto [ret, metaContent] = LoadConfigMeta();
    if (ret != CompConfigServiceStatus::OK) {
        return {};
    }
    configMetaList_ = ParseConfigMeta(metaContent);
    return configMetaList_;
}

vector<OHOS::CompConfigService::RawSystemConfigData> ConfigProcessor::BuildGeneralConfigFromPath(
    const ConfigMeta &meta)
{
    vector<OHOS::CompConfigService::RawSystemConfigData> rawConfigs;
    const std::string configName = meta.configName;
    std::string filename = configName + ".json";
    std::string content;
    std::string usedPath;

    std::string foldPath = foldStatusDir_ + filename;
    if (std::filesystem::exists(foldPath)) {
        content = ReadJsonFile(foldPath);
        usedPath = foldPath;
        MDC_LOGI("Config '%{public}s' found in fold path: %{public}s", configName.c_str(), foldPath.c_str());
    } else if (foldStatusDir_ != configDir_) {
        std::string defaultPath = configDir_ + filename;
        if (std::filesystem::exists(defaultPath)) {
            content = ReadJsonFile(defaultPath);
            usedPath = defaultPath;
            MDC_LOGI("Config '%{public}s' not found in fold path, using default path", configName.c_str());
        }
    }

    if (!content.empty()) {
        if (!usedPath.empty()) {
            configSourceFiles_.push_back(usedPath);
        }
        auto generalConfigs = ParseGeneralConfig(content);
        for (const auto &generalConfig : generalConfigs) {
            rawConfigs.push_back(BuildGeneralRawConfig(generalConfig, meta));
            cJSON_Delete(generalConfig.configJson);
        }
        MDC_LOGI("Built raw configs for config '%{public}s'", configName.c_str());
    } else {
        MDC_LOGW("Failed to read config file for '%{public}s'", configName.c_str());
    }
    return rawConfigs;
}

string ConfigProcessor::ReadJsonFile(const std::string &filePath)
{
    FILE *file = fopen(filePath.c_str(), "r");
    if (!file) {
        MDC_LOGE_REPORT("Failed to open file at path: %{public}s", filePath.c_str());
        return "";
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        MDC_LOGE_REPORT("Failed to seek to end of file: %{public}s", filePath.c_str());
        fclose(file);
        return "";
    }
    long fileSize = ftell(file);
    if (fileSize < 0) {
        MDC_LOGE_REPORT("Failed to get file size: %{public}s", filePath.c_str());
        fclose(file);
        return "";
    }
    if (fseek(file, 0, SEEK_SET) != 0) {
        MDC_LOGE_REPORT("Failed to seek to beginning of file: %{public}s", filePath.c_str());
        fclose(file);
        return "";
    }

    char *content = new char[fileSize + 1];
    size_t readSize = fread(content, 1, fileSize, file);
    if (readSize != static_cast<size_t>(fileSize)) {
        MDC_LOGW("Read incomplete: %{public}s", filePath.c_str());
    }
    content[readSize] = '\0';
    if (fclose(file) != 0) {
        MDC_LOGW("Failed to close file: %{public}s", filePath.c_str());
    }
    std::string result(content);
    delete[] content;
    return result;
}

vector<string> ConfigProcessor::ParseCJsonArray(cJSON *arrayNode)
{
    vector<string> result;
    if (arrayNode == nullptr || !cJSON_IsArray(arrayNode)) {
        return result;
    }
    int arraySize = cJSON_GetArraySize(arrayNode);
    for (int i = 0; i < arraySize; i++) {
        cJSON *item = cJSON_GetArrayItem(arrayNode, i);
        if (cJSON_IsString(item) && item->valuestring != nullptr) {
            result.push_back(item->valuestring);
        }
    }
    return result;
}

vector<ConfigMeta> ConfigProcessor::ParseConfigMeta(const std::string &metaContent)
{
    vector<ConfigMeta> result;
    cJSON *root = cJSON_Parse(metaContent.c_str());
    if (root == nullptr) {
        MDC_LOGE_REPORT("Failed to parse config meta JSON content");
        return result;
    }
    cJSON *fileNode = nullptr;
    cJSON_ArrayForEach(fileNode, root)
    {
        if (!cJSON_IsObject(fileNode) || fileNode->string == nullptr) {
            MDC_LOGW("Skipping invalid config meta entry in JSON");
            continue;
        }
        std::string configName = fileNode->string;
        if (configName.empty()) {
            MDC_LOGW("Skipping config meta entry with empty config name");
            continue;
        }
        ConfigMeta meta;
        meta.configName = configName;

        cJSON *namespaceNode = cJSON_GetObjectItem(fileNode, "namespace");
        if (cJSON_IsString(namespaceNode) && namespaceNode->valuestring != nullptr) {
            meta.namespace_ = namespaceNode->valuestring;
        }

        cJSON *excludeSeriesNode = cJSON_GetObjectItem(fileNode, "excludeProductSeries");
        meta.excludeProductSeries = ParseCJsonArray(excludeSeriesNode);

        cJSON *visibleKeysNode = cJSON_GetObjectItem(fileNode, "appSpaceVisibleKeys");
        meta.appSpaceVisibleKeys = ParseCJsonArray(visibleKeysNode);
        result.push_back(meta);
    }
    cJSON_Delete(root);
    return result;
}

std::string ConfigProcessor::ConvertMetaToJsonString(const ConfigMeta &meta)
{
    cJSON *root = cJSON_CreateObject();
    if (root == nullptr) {
        return "";
    }
    if (!meta.namespace_.empty()) {
        cJSON_AddStringToObject(root, "namespace", meta.namespace_.c_str());
    }

    cJSON *excludeArray = cJSON_CreateArray();
    for (const auto &series : meta.excludeProductSeries) {
        cJSON_AddItemToArray(excludeArray, cJSON_CreateString(series.c_str()));
    }
    cJSON_AddItemToObject(root, "excludeProductSeries", excludeArray);

    cJSON *visibleKeysArray = cJSON_CreateArray();
    for (const auto &key : meta.appSpaceVisibleKeys) {
        cJSON_AddItemToArray(visibleKeysArray, cJSON_CreateString(key.c_str()));
    }
    cJSON_AddItemToObject(root, "appSpaceVisibleKeys", visibleKeysArray);

    cJSON_AddStringToObject(root, "configName", meta.configName.c_str());
    char *jsonString = cJSON_PrintUnformatted(root);
    if (jsonString == nullptr) {
        cJSON_Delete(root);
        MDC_LOGE_REPORT("Failed to generate JSON string");
        return "";
    }
    std::string result(jsonString);
    cJSON_free(jsonString);
    cJSON_Delete(root);
    return result;
}

OHOS::CompConfigService::RawSystemConfigData ConfigProcessor::BuildRawConfig(const ConfigMeta &meta)
{
    OHOS::CompConfigService::RawSystemConfigData rawConfig;
    if (meta.namespace_.empty()) {
        rawConfig.bundleName = meta.configName;
    } else {
        rawConfig.bundleName = meta.namespace_ + ":" + meta.configName;
    }
    rawConfig.value = ConvertMetaToJsonString(meta);
    return rawConfig;
}

std::vector<GeneralConfig> ConfigProcessor::ParseGeneralConfig(const std::string &jsonContent)
{
    vector<GeneralConfig> result;
    cJSON *root = cJSON_Parse(jsonContent.c_str());
    if (root == nullptr) {
        MDC_LOGE_REPORT("Failed to parse general config JSON content");
        return result;
    }
    cJSON *it = root->child;
    while (it != nullptr) {
        if (cJSON_IsObject(it) && it->string != nullptr) {
            GeneralConfig config;
            config.bundleName = it->string;
            config.configJson = cJSON_Duplicate(it, true);
            if (!config.bundleName.empty() && config.configJson != nullptr) {
                result.push_back(config);
            } else {
                MDC_LOGW("Skipping invalid general config entry in JSON");
            }
        }
        it = it->next;
    }
    cJSON_Delete(root);
    return result;
}

std::string ConfigProcessor::ConvertGeneralConfigToJsonString(const GeneralConfig &config,
                                                              const std::string &namespace_)
{
    if (config.configJson == nullptr) {
        return "";
    }
    cJSON *root = cJSON_CreateObject();
    if (root == nullptr) {
        return "";
    }

    cJSON *it = config.configJson->child;
    while (it != nullptr) {
        if (it->string != nullptr) {
            cJSON *itemCopy = cJSON_Duplicate(it, true);
            if (itemCopy != nullptr) {
                std::string newKey = namespace_ + it->string;
                cJSON_AddItemToObject(root, newKey.c_str(), itemCopy);
            }
        }
        it = it->next;
    }
    char *jsonString = cJSON_PrintUnformatted(root);
    if (jsonString == nullptr) {
        cJSON_Delete(root);
        MDC_LOGE_REPORT("Failed to generate JSON string");
        return "";
    }
    std::string result(jsonString);
    cJSON_free(jsonString);
    cJSON_Delete(root);
    return result;
}

OHOS::CompConfigService::RawSystemConfigData ConfigProcessor::BuildGeneralRawConfig(const GeneralConfig &config,
    const ConfigMeta &meta)
{
    OHOS::CompConfigService::RawSystemConfigData rawConfig;
    const std::string &namespace_ = meta.namespace_.empty() ? "" : meta.namespace_ + ":";
    if (config.bundleName.empty() || config.configJson == nullptr) {
        MDC_LOGI("Invalid general config with empty bundle name or null config JSON");
        return rawConfig;
    }

    rawConfig.bundleName = config.bundleName;
    rawConfig.value = ConvertGeneralConfigToJsonString(config, namespace_);
    return rawConfig;
}

std::optional<ConfigMeta> ConfigProcessor::GetConfigMetaByConfigName(const std::string &configName) const
{
    for (const auto &meta : configMetaList_) {
        if (meta.configName == configName) {
            return meta;
        }
    }
    return std::nullopt;
}

std::unordered_map<std::string, std::vector<std::string>> ConfigProcessor::GetAppSpaceVisibleKeysMap() const
{
    std::unordered_map<std::string, std::vector<std::string>> result;
    for (const auto &meta : configMetaList_) {
        if (!meta.appSpaceVisibleKeys.empty()) {
            result[meta.configName] = meta.appSpaceVisibleKeys;
        }
    }
    return result;
}
}  // namespace CompConfigService
}  // namespace OHOS

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#undef DeviceHelper
#undef VersionUtils
#undef ftell
#undef fseek
#undef fclose
#undef cJSON_PrintUnformatted
#undef cJSON_CreateObject
#endif