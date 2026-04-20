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

#ifndef NAPI_COMPCONFIG_UTILS_H
#define NAPI_COMPCONFIG_UTILS_H

#include <map>
#include <unordered_map>
#include <unordered_set>
#include <string>
#include "napi/native_api.h"
#include "log_util.h"

namespace OHOS {
namespace CompConfigClient {
using namespace CompConfigCommon;
// key -> value
typedef std::unordered_map<std::string, std::string> PropertyValueMap;
// bundlename -> key -> value
typedef std::unordered_map<std::string, PropertyValueMap> AppPropertyValueMap;

napi_value NapiGetUndefined(napi_env env);
bool ParseArrayStringValue(napi_env env, napi_value array, std::unordered_set<std::string>& set);
bool ParseArrayIntValue(napi_env env, napi_value array, std::unordered_set<std::int32_t>& set);

napi_value CreatePropertyValueMap(napi_env env, const std::pair<int, PropertyValueMap>& stringMap);
napi_value CreateAppPropertyValueMap(napi_env env, const std::pair<int, AppPropertyValueMap>& stringMap);

constexpr size_t ARGC_ONE = 1;
constexpr size_t ARGC_TWO = 2;
constexpr size_t ARGC_THREE = 3;
constexpr size_t ARGC_FOUR = 4;
constexpr size_t ARGC_FIVE = 5;
constexpr size_t PAIR_SIZE = 2;

enum class CompErrorCode : int32_t {
    OK = 0,
    ERROR_NO_PERMISSION = 201,
    ERROR_INVALID_PARAM = 401,
};
}
}

#endif
