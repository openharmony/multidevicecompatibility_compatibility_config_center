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

#ifndef NAPI_COMP_CONF_NAPI_READ_UTIL_H
#define NAPI_COMP_CONF_NAPI_READ_UTIL_H

#include <map>
#include "napi/native_api.h"
#include "napi_comp_config_utils.h"

namespace OHOS {
namespace CompConfigClient {
class NapiCompConfigReadUtil {
public:
    explicit NapiCompConfigReadUtil(napi_env env);
    ~NapiCompConfigReadUtil() = default;

    static napi_value CompConfigReadUtilInit(napi_env env, napi_value exports);
    static void Finalizer(napi_env env, void* data, void* hint);

    static napi_value getConfigByApp(napi_env env,  napi_callback_info info);
    static napi_value getConfigByKeys(napi_env env,  napi_callback_info info);
    static napi_value createSystemCompConfigReader(napi_env env,  napi_callback_info info);
    static napi_value isFeatureEnable(napi_env env,  napi_callback_info info);

private:
    napi_value OnGetConfigByApp(napi_env env, napi_callback_info info);
    napi_value OnGetConfigByKeys(napi_env env, napi_callback_info info);
    napi_value OnCreateSystemCompConfigReader(napi_env env, napi_callback_info info);
    napi_value OnIsFeatureEnable(napi_env env, napi_callback_info info);
};

}
}

#endif