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

#ifndef COMP_CONFIG_SERVICE_MERGE_CONFIG_PROCESSOR_MOCK_H
#define COMP_CONFIG_SERVICE_MERGE_CONFIG_PROCESSOR_MOCK_H

#include <string>
#include <vector>
#include <optional>
#include <memory>
#include <set>
#include "merge_config_processor.h"

namespace OHOS {
namespace CompConfigService {

class MergeConfigProcessorMock {
public:
    template<typename BundleProcessorType>
    explicit MergeConfigProcessorMock(BundleProcessorType &bundleProcessor, const std::vector<ConfigMeta> &configMetas,
        std::shared_ptr<CompConfigStorage> storage)
    {
        (void)bundleProcessor;
        (void)configMetas;
        (void)storage;
    }

    ~MergeConfigProcessorMock() = default;

    CompConfigServiceStatus processMergeConfigs()
    {
        return g_mockMergeConfigProcessorProcessMergeConfigsResult;
    }

    std::vector<OHOS::CompConfigService::ProcessedConfigData> ConvertJsonToProcessedConfig(
        const std::string &jsonStr, const std::string &bundleName)
    {
        (void)jsonStr;
        (void)bundleName;
        return {};
    }

    bool ParseRawConfigAsJson(const std::string &jsonString)
    {
        (void)jsonString;
        return true;
    }

    bool SaveProcessedConfigList(const std::vector<OHOS::CompConfigService::ProcessedConfigData> &configs)
    {
        (void)configs;
        return true;
    }

    std::pair<CompConfigServiceStatus, std::string> MergeAppAndSystemConfig(const std::string &bundleName,
        const std::string &appConfigJson, const std::string &systemConfigJson, OHOS::AppExecFwk::ProfileType type)
    {
        (void)bundleName;
        (void)appConfigJson;
        (void)systemConfigJson;
        (void)type;
        return {CompConfigServiceStatus::OK, "{}"};
    }
};

}
}

#endif
