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

#ifndef MOCK_TIMER_H
#define MOCK_TIMER_H

#define UTILS_TIMER_H

#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <map>
#include <list>
#include <mutex>
#include <thread>
#include <cstdint>
#include <sys/types.h>

#include "errors.h"
#include "refbase.h"

#include "log_util.h"

namespace OHOS {
namespace Utils {

using OHOS::CompConfigCommon::HiLog;
using OHOS::CompConfigCommon::CLABEL;

class EventReactor {
public:
    EventReactor() = default;
    ~EventReactor() = default;
};

class Timer {
public:
    using TimerCallback = std::function<void ()>;
    using TimerCallbackPtr = std::shared_ptr<TimerCallback>;
    using TimerListCallback = std::function<void (int timerFd)>;

public:
    explicit Timer(const std::string& name, int timeoutMs = 1000) : name_(name),
        timeoutMs_(timeoutMs), reactor_(nullptr)
    {
        MDC_LOGI("Timer::Create - name: %{public}s, timeoutMs: %{public}d mocked!", name.c_str(), timeoutMs);
    }
    inline virtual ~Timer()
    {
        MDC_LOGI("Timer::~Timer mocked!");
    }

    inline virtual uint32_t Setup()
    {
        MDC_LOGI("Timer::Setup mocked!");
        return 0;
    }

    inline virtual void Shutdown(bool useJoin = true)
    {
        MDC_LOGI("Timer::Shutdown mocked! useJoin: %{public}s", useJoin ? "true" : "false");
    }

    inline uint32_t Register(const TimerCallback& callback, uint32_t interval, bool once = false)
    {
        (void)callback;
        (void)interval;
        (void)once;
        MDC_LOGI("Timer::Register mocked! interval: %{public}u, once: %{public}s", interval, once ? "true" : "false");
        return 0;
    }

    inline void Unregister(uint32_t timerId)
    {
        (void)timerId;
        MDC_LOGI("Timer::Unregister mocked! timerId: %{public}u", timerId);
    }

    inline static void SetRunSync(bool runSync)
    {
        g_runSync = runSync;
        MDC_LOGI("Timer::SetRunSync(%{public}s) mocked!", runSync ? "true" : "false");
    }

    inline static void RunRegisteredCallbacks()
    {
        MDC_LOGI("Timer::RunRegisteredCallbacks - executing %{public}zu callbacks mocked!",
            g_registeredCallbacks.size());
        for (auto& callback : g_registeredCallbacks) {
            if (callback) {
                callback();
            }
        }
    }

    inline static void ClearRegisteredCallbacks()
    {
        MDC_LOGI("Timer::ClearRegisteredCallbacks mocked!");
        g_registeredCallbacks.clear();
    }

protected:
    struct TimerEntry {
        uint32_t       timerId;
        uint32_t       interval;
        TimerCallback  callback;
        bool           once;
        int            timerFd;
    };

    using TimerEntryPtr = std::shared_ptr<TimerEntry>;
    using TimerEntryList = std::list<TimerEntryPtr>;

    std::string name_;
    int timeoutMs_;
    std::thread thread_;
    EventReactor *reactor_;
    std::map<uint32_t, uint32_t> timers_;
    std::mutex mutex_;
    static inline std::vector<std::function<void()>> g_registeredCallbacks;
    static inline bool g_runSync = false;
};

}
}

#endif
