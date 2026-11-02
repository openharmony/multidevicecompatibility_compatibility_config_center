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

#ifndef COMPCONFIG_READ_UTIL_H
#define COMPCONFIG_READ_UTIL_H

#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <string>
#include "client_interface_public.h"

typedef struct {
    const int32_t ret;
    const char* value;
} CompConfigStringResult;

typedef struct {
    const char* key;
    const char* value;
} CompConfigKvEntry;

typedef struct {
    int32_t ret;
    CompConfigKvEntry* entries;
    int32_t entryCount;
} CompConfigPropertyValueMapResult;

typedef struct {
    const char* bundleName;
    const char* key;
    const char* value;
} CompConfigAppKvEntry;

typedef struct {
    int32_t ret;
    CompConfigAppKvEntry* entries;
    int32_t entryCount;
} CompConfigAppPropertyValueMapResult;

namespace OHOS {
namespace CompConfigClient {
// key -> value
typedef std::unordered_map<std::string, std::string> PropertyValueMap;
// bundlename -> key -> value
typedef std::unordered_map<std::string, PropertyValueMap> AppPropertyValueMap;

// Utility class for reading configuration, the caller needs to handle cache and events by themselves.
class __attribute__((visibility("default"))) CompConfigReadUtil {
public:
    CompConfigReadUtil() = delete;
    CompConfigReadUtil(const CompConfigReadUtil&) = delete;
    CompConfigReadUtil(CompConfigReadUtil&&) = delete;
    static std::pair<int32_t, PropertyValueMap> GetConfigByApp(const std::string& bundleName);
    static std::pair<int32_t, AppPropertyValueMap> GetConfigByKeys(
        const std::vector<std::string>& keys);
    static bool IsFeatureEnable();
};
}

}

#ifdef __cplusplus
extern "C" {
#endif

__attribute__((visibility("default")))  CompConfigPropertyValueMapResult CompConfigReadUtil_GetConfigByApp(
    const char* bundleName);
__attribute__((visibility("default")))  CompConfigAppPropertyValueMapResult CompConfigReadUtil_GetConfigByKeys(
    const char** keys, int32_t keyCount);
__attribute__((visibility("default")))  int CompConfigReadUtil_ShouldEnableFeature(void);
__attribute__((visibility("default")))  void CompConfigFreeStringResult(CompConfigStringResult* result);
__attribute__((visibility("default")))  void CompConfigFreePropertyValueMapResult(
    CompConfigPropertyValueMapResult* result);
__attribute__((visibility("default")))  void CompConfigFreeAppPropertyValueMapResult(
    CompConfigAppPropertyValueMapResult* result);

#ifdef __cplusplus
}
#endif

#endif