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

#ifndef COMPCONFIG_APP_SPACE_COMP_CONFIG_READER_H
#define COMPCONFIG_APP_SPACE_COMP_CONFIG_READER_H

#include "comp_config_read_util.h"

namespace OHOS {
namespace CompConfigClient {

// This class handles configuration cache and change events automatically.
class __attribute__((visibility("default"))) AppSpaceCompConfigReader {
public:
    AppSpaceCompConfigReader() = delete;
    AppSpaceCompConfigReader(const AppSpaceCompConfigReader&) = delete;
    AppSpaceCompConfigReader(AppSpaceCompConfigReader&&) = delete;
    // Preload configuration, it will also start to monitor configuration change.
    // Only the first call will proceed, other calls will get ignored.
    static int32_t Init(const std::string& bundleName);

    // Fetches cached data for the specified key, returning a std::string.
    // The first field of the pair indicates status: E_OK for success,
    // any other value for failure.
    static std::pair<int32_t, std::string> GetConfig(const std::string& key);
};
}

}

#ifdef __cplusplus
extern "C" {
#endif

__attribute__((visibility("default"))) int32_t AppSpaceCompConfigReader_Init(const char* bundleName);
__attribute__((visibility("default"))) CompConfigStringResult AppSpaceCompConfigReader_GetConfig(const char* key);

#ifdef __cplusplus
}
#endif

#endif