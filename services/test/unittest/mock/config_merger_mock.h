/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

#ifndef COMPATIBILITY_CONFIG_CENTER_CONFIG_MERGER_MOCK_H
#define COMPATIBILITY_CONFIG_CENTER_CONFIG_MERGER_MOCK_H

#include "cJSON.h"

namespace OHOS {
namespace CompConfigService {
namespace ConfigMergerMock {

inline bool g_cJSON_CreateObject_ReturnsNull = false;
inline bool g_cJSON_AddItemToObject_ReturnsFalse = false;
inline bool g_cJSON_ReplaceItemInObjectCaseSensitive_ReturnsFalse = false;
inline bool g_cJSON_GetObjectItemCaseSensitive_ReturnsNullItem = false;

inline cJSON* cJSON_CreateObject_Mock(void)
{
    if (g_cJSON_CreateObject_ReturnsNull) {
        return nullptr;
    }
    return cJSON_CreateObject();
}

inline cJSON_bool cJSON_AddItemToObject_Mock(cJSON* const object, const char* const string, cJSON* const item)
{
    if (g_cJSON_AddItemToObject_ReturnsFalse) {
        return false;
    }
    return cJSON_AddItemToObject(object, string, item);
}

inline cJSON_bool cJSON_ReplaceItemInObjectCaseSensitive_Mock(
    cJSON* const object, const char* const string, cJSON* const item)
{
    if (g_cJSON_ReplaceItemInObjectCaseSensitive_ReturnsFalse) {
        return false;
    }
    return cJSON_ReplaceItemInObjectCaseSensitive(object, string, item);
}

inline cJSON* cJSON_GetObjectItemCaseSensitive_Mock(const cJSON* const object, const char* const string)
{
    if (g_cJSON_GetObjectItemCaseSensitive_ReturnsNullItem) {
        return nullptr;
    }
    return cJSON_GetObjectItemCaseSensitive(object, string);
}

inline void ResetConfigMergerTestMocks(void)
{
    g_cJSON_CreateObject_ReturnsNull = false;
    g_cJSON_AddItemToObject_ReturnsFalse = false;
    g_cJSON_ReplaceItemInObjectCaseSensitive_ReturnsFalse = false;
    g_cJSON_GetObjectItemCaseSensitive_ReturnsNullItem = false;
}

inline void SetCJSON_CreateObject_ReturnsNull(bool value)
{
    g_cJSON_CreateObject_ReturnsNull = value;
}

inline void SetCJSON_AddItemToObject_ReturnsFalse(bool value)
{
    g_cJSON_AddItemToObject_ReturnsFalse = value;
}

inline void SetCJSON_ReplaceItemInObjectCaseSensitive_ReturnsFalse(bool value)
{
    g_cJSON_ReplaceItemInObjectCaseSensitive_ReturnsFalse = value;
}

inline void SetCJSON_GetObjectItemCaseSensitive_ReturnsNullItem(bool value)
{
    g_cJSON_GetObjectItemCaseSensitive_ReturnsNullItem = value;
}

}
}
}

#endif // COMPATIBILITY_CONFIG_CENTER_CONFIG_MERGER_MOCK_H
