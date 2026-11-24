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

#ifndef COMPATIBILITY_CONFIG_CENTER_JSON_UTILS_MOCK_H
#define COMPATIBILITY_CONFIG_CENTER_JSON_UTILS_MOCK_H

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK

#include "cJSON.h"

namespace OHOS {
namespace CompConfigService {
namespace Utils {

inline bool g_jsonUtilsDuplicateReturnsNull = false;
inline bool g_jsonUtilsPrintUnformattedReturnsNull = false;

inline cJSON* cJSON_Duplicate_Mock(const cJSON* item, cJSON_bool recurse)
{
    if (g_jsonUtilsDuplicateReturnsNull) {
        return nullptr;
    }
    return ::cJSON_Duplicate(item, recurse);
}

inline char* cJSON_PrintUnformatted_Mock(const cJSON* item)
{
    if (g_jsonUtilsPrintUnformattedReturnsNull) {
        return nullptr;
    }
    return ::cJSON_PrintUnformatted(item);
}

// 暴露匿名命名空间内的 MergeJsonObjectItems，用于构造 null / 异常 cJSON 输入
void MergeJsonObjectItemsForTest(cJSON* result, cJSON* jsonObject);

inline void ResetJsonUtilsTestMocks()
{
    g_jsonUtilsDuplicateReturnsNull = false;
    g_jsonUtilsPrintUnformattedReturnsNull = false;
}

} // Utils
} // CompConfigService
} // OHOS

#endif // COMP_CONFIG_SERVICE_TEST_MOCK

#endif // COMPATIBILITY_CONFIG_CENTER_JSON_UTILS_MOCK_H
