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

#include <new>
#include <memory>
#include <unordered_set>
#include <js_runtime_utils.h>
#include "napi_system_comp_config_reader.h"
#include "system_comp_config_reader.h"

namespace OHOS {
namespace CompConfigClient {
using namespace AbilityRuntime;

napi_value NapiSystemCompConfigReader::SystemCompConfigReaderInit(napi_env env, napi_value exports)
{
    CLOGI("SystemCompConfigReaderInit");
    if (env == nullptr || exports == nullptr) {
        CLOGE("SystemCompConfigReaderInit failed, env or exports is nullptr");
        return nullptr;
    }
    napi_value obj = nullptr;
    napi_create_object(env, &obj);
    std::unique_ptr<NapiSystemCompConfigReader> napiSystemCompConfigReader =
        std::make_unique<NapiSystemCompConfigReader>(env);
    napi_wrap(env, obj, napiSystemCompConfigReader.release(), NapiSystemCompConfigReader::Finalizer, nullptr, nullptr);
    
    const char* moduleName = "SystemCompConfigReader";
    BindNativeFunction(env, obj, "init", moduleName, NapiSystemCompConfigReader::init);
    BindNativeFunction(env, obj, "getConfig", moduleName, NapiSystemCompConfigReader::getConfig);
    napi_set_named_property(env, exports, moduleName, obj);
    return NapiGetUndefined(env);
}

NapiSystemCompConfigReader::NapiSystemCompConfigReader(napi_env env)
{
}

void NapiSystemCompConfigReader::Finalizer(napi_env env, void* data, void* hint)
{
    NapiSystemCompConfigReader* napiSystemCompConfigReader = static_cast<NapiSystemCompConfigReader*>(data);
    if (napiSystemCompConfigReader != nullptr) {
        delete napiSystemCompConfigReader;
    }
}

napi_value NapiSystemCompConfigReader::init(napi_env env, napi_callback_info info)
{
    NapiSystemCompConfigReader* napiSystemCompConfigReader = CheckParamsAndGetThis<NapiSystemCompConfigReader>(env, info);
    return (napiSystemCompConfigReader != nullptr) ? napiSystemCompConfigReader->OnInit(env, info) : nullptr;
}

napi_value NapiSystemCompConfigReader::OnInit(napi_env env, napi_callback_info info)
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

    std::unordered_set<std::string> keys;
    if (!ParseArrayStringValue(env, argv[0], keys)) {
        MDC_LOGE("Failed to convert parameter to keys");
        napi_throw(env, CreateJsError(env, static_cast<int32_t>(CompErrorCode::ERROR_INVALID_PARAM),
            "Input parameter is missing or invalid"));
        return NapiGetUndefined(env);
    }

    defaultKeys = std::move(keys);
    systemCompConfigReader = std::make_shared<SystemCompConfigReader>();
    systemCompConfigReader->Init(defaultKeys);

    return NapiGetUndefined(env);
}

napi_value NapiSystemCompConfigReader::getConfig(napi_env env, napi_callback_info info)
{
    NapiSystemCompConfigReader* napiSystemCompConfigReader = CheckParamsAndGetThis<NapiSystemCompConfigReader>(env, info);
    return (napiSystemCompConfigReader != nullptr) ? napiSystemCompConfigReader->OnGetConfig(env, info) : nullptr;
}

napi_value NapiSystemCompConfigReader::OnGetConfig(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_TWO;
    napi_value argv[ARGC_TWO] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (!(argc == ARGC_ONE || argc == ARGC_TWO)) {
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

    std::unordered_set<std::string> keys;
    if (argc == ARGC_TWO) {
        if (!ParseArrayStringValue(env, argv[1], keys)) {
            MDC_LOGE("Failed to convert parameter to keys");
            napi_throw(env, CreateJsError(env, static_cast<int32_t>(CompErrorCode::ERROR_INVALID_PARAM),
                "Input parameter is missing or invalid"));
            return NapiGetUndefined(env);
        }
    }

    std::unordered_set<std::string> keysToUse = defaultKeys;
    if (argc == ARGC_TWO) {
        if (!ParseArrayStringValue(env, argv[1], keysToUse)) { 
            napi_throw(env, CreateJsError(env, static_cast<int32_t>(CompErrorCode::ERROR_INVALID_PARAM),
            "Input parameter is missing or invalid"));
            return NapiGetUndefined(env);
        }
    }

    if (!systemCompConfigReader) {
        systemCompConfigReader = std::make_shared<SystemCompConfigReader>();
        if (!defaultKeys.empty()) {
            systemCompConfigReader->Init(defaultKeys);
        }
    }

    const auto& compConfig = systemCompConfigReader->GetConfig(bundleName, keys);
    napi_value jsCompConfig = CreatePropertyValueMap(env, compConfig);

    return jsCompConfig;
}

}  // namespace CompConfigClient
}  // namespace OHOS
