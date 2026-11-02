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

#ifndef MOCK_SYSTEM_PARAMETERS_H
#define MOCK_SYSTEM_PARAMETERS_H

#define SYSTEM_PARAMETERS_H

#include <string>
#include <memory>
#include <unordered_map>

namespace OHOS {
namespace system {

inline bool g_mockGetBoolParameterReturnValue = false;
inline std::string g_mockGetParameterReturnValue = "";
inline std::unordered_map<std::string, std::string> g_mockGetParameterMap;

inline void SetMockParameter(const std::string& key, const std::string& value)
{
    g_mockGetParameterMap[key] = value;
}

inline void ClearMockParameters()
{
    g_mockGetParameterMap.clear();
}

inline std::string GetParameter(const std::string& key, const std::string& defaultValue)
{
    auto it = g_mockGetParameterMap.find(key);
    if (it != g_mockGetParameterMap.end()) {
        return it->second;
    }
    if (g_mockGetParameterReturnValue.empty()) {
        return defaultValue;
    }
    return g_mockGetParameterReturnValue;
}

inline bool GetBoolParameter(const std::string& key, bool defaultValue)
{
    (void)key;
    (void)defaultValue;
    return g_mockGetBoolParameterReturnValue;
}

}
}

#endif