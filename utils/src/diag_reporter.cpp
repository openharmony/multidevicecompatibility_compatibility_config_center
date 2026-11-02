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

#include <sys/sysinfo.h>
#include <fstream>
#include "securec.h"
#include "hisysevent.h"
#include "diag_reporter.h"

namespace OHOS {
namespace CompConfigCommon {

void DiagReporter::StrReplaceAll(std::string& buffer, std::string_view from, std::string_view to)
{
    if (buffer.empty() || from.empty()) return;
    std::string result;
    result.reserve(buffer.length());

    size_t start_pos = 0;
    size_t find_pos = 0;

    while ((find_pos = buffer.find(from, start_pos)) != std::string::npos) {
        result.append(buffer.data() + start_pos, find_pos - start_pos);
        if (!to.empty()) {
            result.append(to);
        }
        start_pos = find_pos + from.length();
    }
    result.append(buffer.data() + start_pos, buffer.length() - start_pos);
    buffer = std::move(result);
}

void DiagReporter::AddErrorLog(const std::string &moduleName, const char* fmt, ...)
{
    char buffer[1024] = {0}; // limit max buffer size
    if (fmt == nullptr) {
        MDC_LOGE("[DiagReporter] AddErrorLog failed, reason: fmt is a NULL pointer");
        return;
    }

    const auto& [bundleName, eventName, stepName] = []() {
        if (!tlDiagInfo) {
            MDC_LOGW("[DiagReporter] tlDiagInfo is invalid");
            static const std::string empty;
            return std::tie(empty, empty, empty);
        } else {
            return std::tie(
                tlDiagInfo->bundleName,
                tlDiagInfo->event,
                tlDiagInfo->step);
        }
    }();

    std::string cleanFmt{fmt};
    StrReplaceAll(cleanFmt, "%{public}", "%");
    va_list args;
    va_start(args, fmt);
    int ret = vsnprintf_s(buffer, sizeof(buffer), sizeof(buffer), cleanFmt.c_str(), args);
    va_end(args);
    MDC_LOGD("[DiagReporter] vsnprintf ret is: [%{public}d]", ret);
    if (ret < 0) {
        MDC_LOGE("[DiagReporter] vsnprintf failed, bundleName: %{public}s, eventName: %{public}s, "
            "stepName: %{public}s, moduleName: %{public}s, fmt: %{public}s",
            bundleName.c_str(), eventName.c_str(), stepName.c_str(), moduleName.c_str(), fmt);
        return;
    }
    std::string logWithFunc;
    constexpr int sepLen = 2;
    logWithFunc.reserve(moduleName.size() + sepLen + std::strlen(buffer));
    logWithFunc.append(moduleName);
    logWithFunc.append(": ");
    logWithFunc.append(buffer);
    HiLog::Error(CompConfigCommon::CLABEL, "[DiagReporter] %{public}s", logWithFunc.c_str());

    std::lock_guard<std::mutex> lock(write_lock_);
    LogBucket* current = active_bucket_.load(std::memory_order_relaxed);

    if (current != nullptr) {
        DiagEvent newErr{};
        newErr.bundleName = bundleName;
        newErr.module = moduleName;
        newErr.event = eventName;
        newErr.step = stepName;
        newErr.msg = buffer;
        current->push_back(newErr);
    }
}

DiagEvent DiagReporter::ConcatBuckets(LogBucket& bucket)
{
    DiagEvent diag;
    std::string sep = "";
    size_t stepSize = bucket.size() - 1;
    size_t eventNameSize = bucket.size() - 1;
    size_t moduleNameSize = bucket.size() - 1;
    size_t bundleNameSize = bucket.size() - 1;
    size_t msgSize = bucket.size() - 1;
    
    for (const auto& log : bucket) {
        stepSize += log.step.length();
        eventNameSize += log.event.length();
        moduleNameSize += log.module.length();
        bundleNameSize += log.bundleName.length();
        msgSize += log.msg.length();
    }
    diag.step.reserve(stepSize);
    diag.event.reserve(eventNameSize);
    diag.bundleName.reserve(bundleNameSize);
    diag.module.reserve(moduleNameSize);
    diag.msg.reserve(msgSize);

    for (const auto& log : bucket) {
        diag.step += sep + log.step;
        diag.event += sep + log.event;
        diag.module += sep + log.module;
        diag.bundleName += sep + log.bundleName;
        diag.msg += sep + log.msg;
        sep = "\n";
    }
    return diag;
}

/**
* @brief Flushes and reports the collected diagnostics data.
* @param is_final If true, the bucket variable will be cleared and deallocated permanently.
*/
int DiagReporter::Report(bool is_final)
{
    LogBucket* new_bucket = is_final ? nullptr : new LogBucket();
    LogBucket* old_bucket = nullptr;
    {
        std::lock_guard<std::mutex> lock(write_lock_);
        old_bucket = active_bucket_.exchange(new_bucket, std::memory_order_relaxed);
    }
    if (old_bucket == nullptr || old_bucket->empty()) {
        MDC_LOGI("[DiagReporter] Diagnostic content is empty, skip reporting");
        delete old_bucket;
        return 0;
    }

    DiagEvent diag = ConcatBuckets(*old_bucket);

    MDC_LOGI("[DiagReporter] Ready report hisysevent, step is %{public}s, eventName is %{public}s, " \
        "moduleName is %{public}s, bundleName is %{public}s, msg is %{public}s",
        diag.step.c_str(), diag.event.c_str(), diag.module.c_str(), diag.bundleName.c_str(), diag.msg.c_str());
    int ret = HiSysEventWrite(diagDomain, diagEvent, diagLevel,
        "STEP", diag.step,
        "EVENT", diag.event,
        "BUNDLE_NAME", diag.bundleName,
        "MODULE", diag.module,
        "MSG", diag.msg);
    MDC_LOGI("[DiagReporter] reported %{public}zu errors, is_final = %{public}d, ret = %{public}d",
        old_bucket->size(), is_final, ret);

    delete old_bucket;
    return ret;
}

std::atomic<DiagReporter::LogBucket*> DiagReporter::active_bucket_{new DiagReporter::LogBucket()};
std::mutex DiagReporter::write_lock_;

}  // namespace CompConfigCommon
}  // namespace OHOS