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

#ifndef MERGE_CONFIG_PROCESSOR_H
#define MERGE_CONFIG_PROCESSOR_H

#include <string>
#include <vector>
#include <optional>
#include <memory>
#include <set>
#include "cJSON.h"
#include "log_util.h"
#include "comp_config_storage.h"
#include "bundle_config_processor.h"
#include "bundle_info.h"
#include "config_processor.h"
#include "sqlite3.h"
#include "service_error_info.h"

namespace OHOS {
namespace CompConfigService {
using ProcessedConfigList = std::vector<OHOS::CompConfigService::ProcessedConfigData>;
using RawSystemConfigList = std::vector<OHOS::CompConfigService::RawSystemConfigData>;
using SystemConfigsMap = std::map<std::string, RawSystemConfigList>;
using MergeResult = std::pair<CompConfigServiceStatus, ProcessedConfigList>;

class MergeConfigProcessor {
    friend class MergeConfigProcessorTest;
public:
    explicit MergeConfigProcessor(BundleConfigProcessor &bundleProcessor, const std::vector<ConfigMeta> &configMetas,
        std::shared_ptr<CompConfigStorage> storage);
    ~MergeConfigProcessor() = default;

    CompConfigServiceStatus processMergeConfigs();
    ProcessedConfigList ConvertJsonToProcessedConfig(
        const std::string &jsonStr, const std::string &bundleName);
    bool ParseRawConfigAsJson(const std::string &jsonString);
    bool SaveProcessedConfigList(const ProcessedConfigList &configs);

    std::pair<CompConfigServiceStatus, std::string> MergeAppAndSystemConfig(const std::string &bundleName,
        const std::string &appConfigJson, const std::string &systemConfigJson, OHOS::AppExecFwk::ProfileType type);

private:
    const std::shared_ptr<CompConfigStorage> storage_;
    BundleConfigProcessor *bundleProcessor_;
    std::vector<ConfigMeta> configMetas_;
    std::set<std::string> appSpaceVisibleKeysSet_;

    std::pair<CompConfigServiceStatus, std::string> MergeEasyGoProfile(const std::string &bundleName,
        const std::string &appConfigJson, const std::string &systemConfigJson);

    MergeResult MergeDevAndSystemConfig(const std::string &bundleName,
        const std::vector<JsonProfile> &devProfiles, const std::string &systemContent);

    MergeResult ProcessSystemDirect(const std::string &bundleName,
        const RawSystemConfigList &systemConfigs);

    void AppendAlternateConfigs(ProcessedConfigList& allProcessedConfigs,
        const ProcessedConfigList& configs,
        const std::unordered_set<std::string>& easyGoMappingKeys,
        const std::string& bundleName);

    ProcessedConfigList ProcessBundlesForMerge(
        const SystemConfigsMap& systemConfigsMap,
        const std::unordered_map<std::string, std::vector<JsonProfile>>& jsonProfilesMap,
        const std::unordered_set<std::string>& easyGoMappingKeys);

    CompConfigServiceStatus UpsertProcessedConfigTable(const ProcessedConfigList &allProcessedConfigs);
};
} // namespace CompConfigService
} // namespace OHOS

#endif // MERGE_CONFIG_PROCESSOR_H