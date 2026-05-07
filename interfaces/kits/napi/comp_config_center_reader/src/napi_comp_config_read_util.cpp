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

#include "napi_comp_config_read_util.h"

#include <new>
#include <js_runtime_utils.h>
#include "comp_config_read_util.h"
#include "napi_system_comp_config_reader.h"

namespace OHOS {
namespace CompConfigClient {
using namespace AbilityRuntime;

napi_value NapiCompConfigReadUtil::CompConfigReadUtilInit(napi_env env, napi_value exports)
{
    MDC_LOGI("CompConfigReadUtilInit");
    if (env == nullptr || exports == nullptr) {
        MDC_LOGE("CompConfigReadUtilInit failed, env or exports is nullptr");
        return nullptr;
    }
    napi_value obj = nullptr;
    napi_create_object(env, &obj);
    std::unique_ptr<NapiCompConfigReadUtil> napiCompConfigReadUtil = std::make_unique<NapiCompConfigReadUtil>(env);
    napi_wrap(env, obj, napiCompConfigReadUtil.release(), NapiCompConfigReadUtil::Finalizer, nullptr, nullptr);
    
    const char* moduleName = "CompConfigReadUtil";
    BindNativeFunction(env, obj, "getConfigByApp", moduleName, NapiCompConfigReadUtil::getConfigByApp);
    BindNativeFunction(env, obj, "getConfigByKeys", moduleName, NapiCompConfigReadUtil::getConfigByKeys);
    BindNativeFunction(env, obj, "createSystemCompConfigReader",
        moduleName, NapiCompConfigReadUtil::createSystemCompConfigReader);
    BindNativeFunction(env, obj, "isFeatureEnable", moduleName, NapiCompConfigReadUtil::isFeatureEnable);
    napi_set_named_property(env, exports, moduleName, obj);
    return NapiGetUndefined(env);
}

NapiCompConfigReadUtil::NapiCompConfigReadUtil(napi_env env)
{
}

void NapiCompConfigReadUtil::Finalizer(napi_env env, void* data, void* hint)
{
    NapiCompConfigReadUtil* napiCompConfigReadUtil = static_cast<NapiCompConfigReadUtil*>(data);
    if (napiCompConfigReadUtil != nullptr) {
        delete napiCompConfigReadUtil;
    }
}

napi_value NapiCompConfigReadUtil::getConfigByApp(napi_env env,  napi_callback_info info)
{
    NapiCompConfigReadUtil* napiCompConfigReadUtil = CheckParamsAndGetThis<NapiCompConfigReadUtil>(env, info);
    return (napiCompConfigReadUtil != nullptr) ? napiCompConfigReadUtil->OnGetConfigByApp(env, info) : nullptr;
}

napi_value NapiCompConfigReadUtil::OnGetConfigByApp(napi_env env,  napi_callback_info info)
{
    size_t argc = ARGC_ONE;
    napi_value argv[ARGC_ONE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARGC_ONE) {
        MDC_LOGE("Argc is invalid: %{public}zu", argc);
        napi_throw(env, CreateJsError(env, static_cast<int32_t>(CompErrorCode::ERROR_INVALID_PARAM),
            "Input parameter is missing or invalid"));
        return NapiGetUndefined(env);
    }

    std::string bundleName;
    if (!ConvertFromJsValue(env, argv[0], bundleName)) {
        MDC_LOGE("Failed to convert parameter to bundleName");
        napi_throw(env, CreateJsError(env, static_cast<int32_t>(CompErrorCode::ERROR_INVALID_PARAM),
            "Input parameter is missing or invalid"));
        return NapiGetUndefined(env);
    }
    MDC_LOGI("Get config by app: %{public}s", bundleName.c_str());
    
    const auto& compConfig = CompConfigReadUtil::GetConfigByApp(bundleName);
    napi_value jsCompConfig = CreatePropertyValueMap(env, compConfig);

    return jsCompConfig;
}

napi_value NapiCompConfigReadUtil::getConfigByKeys(napi_env env,  napi_callback_info info)
{
    NapiCompConfigReadUtil* napiCompConfigReadUtil = CheckParamsAndGetThis<NapiCompConfigReadUtil>(env, info);
    return (napiCompConfigReadUtil != nullptr) ? napiCompConfigReadUtil->OnGetConfigByKeys(env, info) : nullptr;
}

napi_value NapiCompConfigReadUtil::OnGetConfigByKeys(napi_env env,  napi_callback_info info)
{
    size_t argc = ARGC_ONE;
    napi_value argv[ARGC_ONE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARGC_ONE) {
        MDC_LOGE("Argc is invalid: %{public}zu", argc);
        napi_throw(env, CreateJsError(env, static_cast<int32_t>(CompErrorCode::ERROR_INVALID_PARAM),
            "Input parameter is missing or invalid"));
        return NapiGetUndefined(env);
    }

    std::vector<std::string> keys;
    if (!ParseArrayStringValue(env, argv[0], keys)) {
        MDC_LOGE("Failed to convert parameter to keys");
        napi_throw(env, CreateJsError(env, static_cast<int32_t>(CompErrorCode::ERROR_INVALID_PARAM),
            "Input parameter is missing or invalid"));
        return NapiGetUndefined(env);
    }
    
    const auto& compConfig = CompConfigReadUtil::GetConfigByKeys(keys);
    napi_value jsCompConfig = CreateAppPropertyValueMap(env, compConfig);

    return jsCompConfig;
}

napi_value NapiCompConfigReadUtil::createSystemCompConfigReader(napi_env env,  napi_callback_info info)
{
    NapiCompConfigReadUtil* napiCompConfigReadUtil = CheckParamsAndGetThis<NapiCompConfigReadUtil>(env, info);
    return (napiCompConfigReadUtil != nullptr) ?
        napiCompConfigReadUtil->OnCreateSystemCompConfigReader(env, info) : nullptr;
}

napi_value NapiCompConfigReadUtil::OnCreateSystemCompConfigReader(napi_env env,  napi_callback_info info)
{
    size_t argc = ARGC_ONE;
    napi_value argv[ARGC_ONE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    napi_value jsObj = nullptr;
    napi_create_object(env, &jsObj);
    NapiSystemCompConfigReader::SystemCompConfigReaderInit(env, jsObj);

    napi_value sysComp = nullptr;
    napi_get_named_property(env, jsObj, "SystemCompConfigReader", &sysComp);

    // If caller passes keys, initialize the returned reader with correct receiver (this).
    if (argc == ARGC_ONE && argv[0] != nullptr) {
        napi_value initFn = nullptr;
        napi_get_named_property(env, sysComp, "init", &initFn);
        if (initFn != nullptr) {
            napi_call_function(env, sysComp, initFn, ARGC_ONE, argv, nullptr);
        }
    }

    return sysComp;
}

napi_value NapiCompConfigReadUtil::isFeatureEnable(napi_env env,  napi_callback_info info)
{
    NapiCompConfigReadUtil* napiCompConfigReadUtil = CheckParamsAndGetThis<NapiCompConfigReadUtil>(env, info);
    return (napiCompConfigReadUtil != nullptr) ?
        napiCompConfigReadUtil->OnIsFeatureEnable(env, info) : nullptr;
}

napi_value NapiCompConfigReadUtil::OnIsFeatureEnable(napi_env env,  napi_callback_info info)
{
    const auto& isFeatureEnable = CompConfigReadUtil::IsFeatureEnable(keys);
    napi_value result = nullptr;
    napi_get_boolean(env, isFeatureEnable, &result);

    return result;
}

}  // namespace CompConfigClient
}  // namespace OHOS
