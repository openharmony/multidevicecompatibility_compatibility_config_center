/*
 * Copyright (c) 2026-2026 Huawei Device Co., Ltd.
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

#ifndef COMPCONFIG_SYSTEM_COMP_CONFIG_READER_H
#define COMPCONFIG_SYSTEM_COMP_CONFIG_READER_H

#include "comp_config_read_util.h"

struct SystemCompConfigReaderHandle;

namespace OHOS {
namespace CompConfigClient {

// This class handles configuration cache and change events automatically.
class __attribute__((visibility("default"))) SystemCompConfigReader {
friend class SystemCompConfigReaderTest;
friend struct ::SystemCompConfigReaderHandle;
public:
    SystemCompConfigReader(const SystemCompConfigReader&) = delete;
    SystemCompConfigReader(SystemCompConfigReader&&) = delete;
    SystemCompConfigReader();
    ~SystemCompConfigReader();
    // Init will load configuration and setup subscriber for change events.
    // It could take some time, better to use async method to call the constructor.
    int32_t Init(const std::vector<std::string>& keys);

    // Fetches cached data for the specified bundle and keys (or all data specified
    // during init for the bundle if keys is empty), returning a PropertyValueMap.
    // Success is indicated by E_OK in the first field of the returned std::pair;
    // while any other value represents a failure.
    // Init must be called before GetConfig method.
    std::pair<int32_t, PropertyValueMap> GetConfig(
        const std::string& bundleName, const std::vector<std::string>& keys = {});
private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};
}

}

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SystemCompConfigReaderHandle SystemCompConfigReaderHandle;

__attribute__((visibility("default"))) SystemCompConfigReaderHandle* SystemCompConfigReader_Create(void);
__attribute__((visibility("default"))) void SystemCompConfigReader_Destroy(SystemCompConfigReaderHandle* reader);
__attribute__((visibility("default"))) int32_t SystemCompConfigReader_Init(
    SystemCompConfigReaderHandle* reader, const char** keys, int32_t keyCount);
__attribute__((visibility("default"))) CompConfigPropertyValueMapResult SystemCompConfigReader_GetConfig(
    SystemCompConfigReaderHandle* reader, const char* bundleName, const char** keys, int32_t keyCount);

#ifdef __cplusplus
}
#endif

#endif