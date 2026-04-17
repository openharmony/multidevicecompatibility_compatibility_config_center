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

namespace OHOS {
namespace CompConfigClient {
using namespace AbilityRuntime;

napi_value NapiGetUndefined(napi_env env)
{
    napi_value result = nullptr;
    napi_get_undefined(env, &result);
    return result;
}

napi_value CreatePropertyValueMap(napi_env env, const std::pair<int, PropertyValueMap>& propertyValuePair)
{
    MDC_LOGD("CreatePropertyValueMap");
    napi_value objValue = nullptr;
    napi_create_object(env, &objValue);
    if (objValue == nullptr) {
        MDC_LOGE("Object is null!");
        return NapiGetUndefined(env);
    }
    napi_value num = nullptr;
    napi_create_int32(env, propertyValuePair.first, &num);
    napi_set_element(env, objValue, 0, num);

    napi_value propertyValue = nullptr;
    napi_create_array_with_length(env, PAIR_SIZE, &propertyValue);

    for (const auto& [key, value] : propertyValuePair.second) {
        napi_value jsVal = nullptr;
        napi_create_string_utf8(env, value.c_str(), NAPI_AUTO_LENGTH, &jsVal);
        napi_set_named_property(env, propertyValue, key.c_str(), jsVal);
    }
    napi_set_element(env, objValue, 1, propertyValue);
    return objValue;
}

napi_value CreateAppPropertyValueMap(napi_env env, const std::pair<int, AppPropertyValueMap>& appPropertyValuePair)
{
    MDC_LOGD("CreateAppPropertyValueMap");
    napi_value objValue = nullptr;
    napi_create_object(env, &objValue);
    if (objValue == nullptr) {
        MDC_LOGE("Object is null!");
        return NapiGetUndefined(env);
    }
    napi_value num = nullptr;
    napi_create_int32(env, appPropertyValuePair.first, &num);
    napi_set_element(env, objValue, 0, num);

    napi_value appPropertyValue = nullptr;
    napi_create_array_with_length(env, PAIR_SIZE, &appPropertyValue);

    for (const auto& [appKey, appValue] : appPropertyValuePair.second) {
        napi_value propertyValue = nullptr;
        napi_create_array_with_length(env, PAIR_SIZE, &propertyValue);
        for (const auto& [subKey, subValue] : appValue) {
            napi_value jsVal = nullptr;
            napi_create_string_utf8(env, subValue.c_str(), NAPI_AUTO_LENGTH, &jsVal);
            napi_set_named_property(env, propertyValue, subKey.c_str(), jsVal);
        }
        napi_set_element(env, appPropertyValue, appKey.c_str(), propertyValue);
    }
    napi_set_element(env, objValue, 1, appPropertyValue);
    return objValue;
}

bool ParseArrayStringValue(napi_env env, napi_value array, std::unordered_set<std::string>& set)
{
    if (array == nullptr) {
        MDC_LOGE("array is nullptr!");
        return false;
    }
    bool isArray = false;
    if (napi_is_array(env, array, &isArray) != napi_ok || isArray == false) {
        MDC_LOGE("not array!");
        return false;
    }

    uint32_t arrayLen = 0;
    napi_get_array_length(env, array, &arrayLen);
    if (arrayLen == 0) {
        return true;
    }
    set.reserve(arrayLen);
    for (uint32_t i = 0; i < arrayLen; i++) {
        std::string strItem;
        napi_value jsValue = nullptr;
        napi_get_element(env, array, i, &jsValue);
        if (!ConvertFromJsValue(env, jsValue, strItem)) {
            MDC_LOGW("Failed to ConvertFromJsValue, index: %{public}u", i);
            continue;
        }
        set.emplace_back(std::move(strItem));
    }
    return true;
}

bool ParseArrayIntValue(napi_env env, napi_value array, std::unordered_set<std::int32_t>& set)
{
    if (array == nullptr) {
        MDC_LOGE("array is nullptr!");
        return false;
    }
    bool isArray = false;
    if (napi_is_array(env, array, &isArray) != napi_ok || isArray == false) {
        MDC_LOGE("not array!");
        return false;
    }

    uint32_t arrayLen = 0;
    napi_get_array_length(env, array, &arrayLen);
    if (arrayLen == 0) {
        return true;
    }
    set.reserve(arrayLen);
    for (uint32_t i = 0; i < arrayLen; i++) {
        std::int32_t intItem;
        napi_value jsValue = nullptr;
        napi_get_element(env, array, i, &jsValue);
        if (!ConvertFromJsValue(env, jsValue, intItem)) {
            MDC_LOGW("Failed to ConvertFromJsValue, index: %{public}u", i);
            continue;
        }
        set.emplace(std::move(intItem));
    }
    return true;
}

}  // namespace CompConfigClient
}  // namespace OHOS
