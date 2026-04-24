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

#include "napi_app_space_comp_config_reader.h"

#include <new>
#include <string>
#include <js_runtime_utils.h>
#include "app_space_comp_config_reader.h"

namespace OHOS {
namespace CompConfigClient {
using namespace AbilityRuntime;

napi_value NapiAppSpaceCompConfigReader::AppSpaceCompConfigReaderInit(napi_env env, napi_value exports)
{
    MDC_LOGI("AppSpaceCompConfigReaderInit");
    if (env == nullptr || exports == nullptr) {
        MDC_LOGE("AppSpaceCompConfigReaderInit failed, env or exports is nullptr");
        return nullptr;
    }
    napi_value obj = nullptr;
    napi_create_object(env, &obj);
    std::unique_ptr<NapiAppSpaceCompConfigReader> napiAppSpaceCompConfigReader =
        std::make_unique<NapiAppSpaceCompConfigReader>(env);
    napi_wrap(env, obj, napiAppSpaceCompConfigReader.release(),
        NapiAppSpaceCompConfigReader::Finalizer, nullptr, nullptr);
    
    const char* moduleName = "AppSpaceCompConfigReader";
    BindNativeFunction(env, obj, "init", moduleName, NapiAppSpaceCompConfigReader::init);
    BindNativeFunction(env, obj, "getConfig", moduleName, NapiAppSpaceCompConfigReader::getConfig);
    napi_set_named_property(env, exports, moduleName, obj);
    return NapiGetUndefined(env);
}

NapiAppSpaceCompConfigReader::NapiAppSpaceCompConfigReader(napi_env env)
{
}

void NapiAppSpaceCompConfigReader::Finalizer(napi_env env, void* data, void* hint)
{
    NapiAppSpaceCompConfigReader* napiAppSpaceCompConfigReader = static_cast<NapiAppSpaceCompConfigReader*>(data);
    if (napiAppSpaceCompConfigReader != nullptr) {
        delete napiAppSpaceCompConfigReader;
    }
}

napi_value NapiAppSpaceCompConfigReader::init(napi_env env, napi_callback_info info)
{
    NapiAppSpaceCompConfigReader* napiAppSpaceCompConfigReader =
        CheckParamsAndGetThis<NapiAppSpaceCompConfigReader>(env, info);
    return (napiAppSpaceCompConfigReader != nullptr) ? napiAppSpaceCompConfigReader->OnInit(env, info) : nullptr;
}

napi_value NapiAppSpaceCompConfigReader::OnInit(napi_env env, napi_callback_info info)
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

    AppSpaceCompConfigReader::Init(bundleName);
    return NapiGetUndefined(env);
}

napi_value NapiAppSpaceCompConfigReader::getConfig(napi_env env, napi_callback_info info)
{
    NapiAppSpaceCompConfigReader* napiAppSpaceCompConfigReader =
        CheckParamsAndGetThis<NapiAppSpaceCompConfigReader>(env, info);
    return (napiAppSpaceCompConfigReader != nullptr) ? napiAppSpaceCompConfigReader->OnGetConfig(env, info) : nullptr;
}

napi_value NapiAppSpaceCompConfigReader::OnGetConfig(napi_env env, napi_callback_info info)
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

    std::string key;
    if (!ConvertFromJsValue(env, argv[0], key)) {
        MDC_LOGE("Failed to convert parameter to key");
        napi_throw(env, CreateJsError(env, static_cast<int32_t>(CompErrorCode::ERROR_INVALID_PARAM),
            "Input parameter is missing or invalid"));
        return NapiGetUndefined(env);
    }
    MDC_LOGI("Get config by key: %{public}s", key.c_str());
    
    const auto& compConfig = AppSpaceCompConfigReader::GetConfig(key);
    napi_value jsCompConfig = nullptr;
    napi_create_object(env, &jsCompConfig);
    if (jsCompConfig == nullptr) {
        MDC_LOGE("Object is null!");
        return NapiGetUndefined(env);
    }
    napi_value num = nullptr;
    napi_create_int32(env, compConfig.first, &num);
    napi_set_element(env, jsCompConfig, 0, num);
    napi_value propertyValue = nullptr;
    napi_create_string_utf8(env, compConfig.second.c_str(), NAPI_AUTO_LENGTH, &propertyValue);
    napi_set_element(env, jsCompConfig, 1, propertyValue);
    
    return jsCompConfig;
}

}  //  namespace CompConfigClient
}  //  namespace OHOS