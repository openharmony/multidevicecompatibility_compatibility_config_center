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

#ifndef NAPI_SYSTEM_COMP_CONFIG_READER_H
#define NAPI_SYSTEM_COMP_CONFIG_READER_H

#include <map>
#include <unordered_set>
#include "napi/native_api.h"
#include "napi_comp_config_utils.h"
#include "system_comp_config_reader.h"

namespace OHOS {
namespace CompConfigClient {

class NapiSystemCompConfigReader {
public:
    explicit NapiSystemCompConfigReader(napi_env env);
    ~NapiSystemCompConfigReader() = default;

    static napi_value SystemCompConfigReaderInit(napi_env env, napi_value exports);
    static void Finalizer(napi_env env, void* data, void* hint);

    static napi_value init(napi_env env, napi_callback_info info);
    static napi_value getConfig(napi_env env,  napi_callback_info info);

private:
    std::shared_ptr<SystemCompConfigReader> systemCompConfigReader_;
    std::vector<std::string> defaultKeys_;
    napi_value OnInit(napi_env env, napi_callback_info info);
    napi_value OnGetConfig(napi_env env,  napi_callback_info info);
};
}
}

#endif