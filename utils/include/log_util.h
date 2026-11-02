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

#ifndef COMPCONFIG_LOG_UTIL_H
#define COMPCONFIG_LOG_UTIL_H

#include <string>
#include <unordered_set>
#include <unordered_map>
#include <vector>
#include <sstream>
#include <algorithm>
#include <numeric>
#include "hilog/log.h"

namespace OHOS {
namespace CompConfigCommon {
using OHOS::HiviewDFX::HiLog;
using OHOS::HiviewDFX::HiLogLabel;
    
static constexpr HiLogLabel CLABEL = {LOG_CORE, 0xD005405, HILOG_TAG};

#ifndef HILOG_TAG
#define HILOG_TAG "CompConfig"
#endif

#define PRINT_CLOG(level, ...) HILOG_IMPL(CLABEL.type, level, CLABEL.domain, CLABEL.tag, ##__VA_ARGS__)
#define MDC_LOGD(fmt, ...) HiLog::Debug(CLABEL, "%{public}s: " fmt, __func__, ##__VA_ARGS__)
#define MDC_LOGI(fmt, ...) HiLog::Info(CLABEL, "%{public}s: " fmt, __func__, ##__VA_ARGS__)
#define MDC_LOGW(fmt, ...) HiLog::Warn(CLABEL, "%{public}s: " fmt, __func__, ##__VA_ARGS__)
#define MDC_LOGE(fmt, ...) HiLog::Error(CLABEL, "%{public}s: " fmt, __func__, ##__VA_ARGS__)
#define MDC_LOGF(fmt, ...) HiLog::Fatal(CLABEL, "%{public}s: " fmt, __func__, ##__VA_ARGS__)

inline std::string UnorderedSetToString(
    const std::unordered_set<std::string>& mySet, const std::string& delimiter = ", ")
{
    std::ostringstream oss;
    for (const auto& item : mySet) {
        oss << item << delimiter;
    }
    std::string result = oss.str();
    return "{" + (result.empty() ? result : result.substr(0, result.length() - delimiter.length())) + "}";
}

inline std::string VectorToString(const std::vector<std::string>& myVec, std::string_view sep = ", ")
{
    if (myVec.empty()) {
        return "";
    }
    size_t len = sep.size() * (myVec.size() - 1);
    for (const auto& s : myVec) len += s.size();
    
    std::string res;
    res.reserve(len);
    res += myVec[0];
    for (size_t i = 1; i < myVec.size(); ++i) { res += sep; res += myVec[i]; }
    return res;
}

inline std::string UnorderedMapToString(
    const std::unordered_map<std::string, std::string>& myMap, const std::string& delimiter = ", ")
{
    std::ostringstream oss;
    for (const auto& [key, val] : myMap) {
        oss << key << ":" << val << delimiter;
    }
    std::string result = oss.str();
    return "{" + (result.empty() ? result : result.substr(0, result.length() - delimiter.length())) + "}";
}

inline const char* BoolToString(bool value)
{
    return value ? "true" : "false";
}

} // CompConfigCommon
} // OHOS
#endif