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
#include <sqlite3.h>
#include "merge_config_processor.h"

namespace OHOS {
namespace CompConfigService {

class MergeConfigProcessorMock {
public:
    template<typename BundleProcessorType>
    explicit MergeConfigProcessorMock(std::shared_ptr<sqlite3> db, BundleProcessorType &,
        const std::vector<ConfigMeta> &)
    {
        (void)db;
    }

    ~MergeConfigProcessorMock() = default;

    CompConfigServiceStatus processMergeConfigs()
    {
        return g_mockMergeConfigProcessorProcessMergeConfigsResult;
    }

    std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> ConvertJsonToProcessedConfig(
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

    bool SaveProcessedConfigList(const std::vector<OHOS::CompConfigDataStorage::ProcessedConfigData> &configs)
    {
        (void)configs;
        return true;
    }

    std::pair<CompConfigServiceStatus, std::string> MergeAppAndSystemConfig(const std::string &appConfigJson,
        const std::string &systemConfigJson, OHOS::AppExecFwk::ProfileType type)
    {
        (void)appConfigJson;
        (void)systemConfigJson;
        (void)type;
        return {CompConfigServiceStatus::OK, "{}"};
    }
};

}
}

#endif
