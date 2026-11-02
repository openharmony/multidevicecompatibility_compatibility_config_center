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

#ifndef COMPCONFIG_DIAG_REPORTER
#define COMPCONFIG_DIAG_REPORTER

#include <string>
#include <unordered_set>
#include <unordered_map>
#include <vector>
#include <sstream>
#include <algorithm>
#include <numeric>
#include "hisysevent.h"
#include "log_util.h"

namespace OHOS {
namespace CompConfigCommon {

#define MDC_LOGE_REPORT(fmt, ...) \
    do { \
        static_assert(std::string_view(fmt).find("%{private}") == std::string_view::npos, \
                      "[COMPILE_ERROR] Security violation: Log message contains private info!"); \
        CompConfigCommon::DiagReporter::AddErrorLog(__func__, fmt, ##__VA_ARGS__); \
    } while (0)


struct DiagBaseInfo {
    std::string event;
    std::string bundleName;
    std::string step;
};

struct DiagEvent : public DiagBaseInfo {
    std::string module;
    std::string msg;
};

inline thread_local const DiagBaseInfo* tlDiagInfo = nullptr;

class DiagReporter {
private:
    using LogBucket = std::vector<DiagEvent>;

    static inline constexpr const char diagDomain[] = "COMPCONFIGCENTER";
    static inline constexpr const char diagEvent[] = "SERVICE_ERR";
    static inline constexpr const auto diagLevel = HiviewDFX::HiSysEvent::EventType::FAULT;

    static std::atomic<LogBucket*> active_bucket_;
    static std::mutex write_lock_;

    DiagReporter() = delete;
    ~DiagReporter() = delete;
    DiagReporter(const DiagReporter&) = delete;
    DiagReporter& operator=(const DiagReporter&) = delete;

    static DiagEvent ConcatBuckets(LogBucket& bucket);
    static void StrReplaceAll(std::string& buffer, std::string_view from, std::string_view to);

public:
    static void AddErrorLog(const std::string &moduleName, const char* fmt, ...);
    static int Report(bool is_final = false);
    // static std::string HelperFmt(const char* fmt, ...);
};

class DiagBaseInfoGuard {
public:
    explicit DiagBaseInfoGuard(const DiagBaseInfo& ctx)
    {
        tlDiagInfo = &ctx;
    }
    DiagBaseInfoGuard(DiagBaseInfo&&) = delete;
    DiagBaseInfoGuard(const DiagBaseInfoGuard&) = delete;
    DiagBaseInfoGuard& operator=(const DiagBaseInfoGuard&) = delete;
    DiagBaseInfoGuard(DiagBaseInfoGuard&&) = delete;
    DiagBaseInfoGuard& operator=(DiagBaseInfoGuard&&) = delete;
    ~DiagBaseInfoGuard()
    {
        tlDiagInfo = nullptr;
    }
};

} // CompConfigCommon
} // OHOS
#endif