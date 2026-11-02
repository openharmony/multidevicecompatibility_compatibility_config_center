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

#ifndef MOCK_EVENT_HANDLER_H
#define MOCK_EVENT_HANDLER_H

#define BASE_EVENTHANDLER_INTERFACES_INNER_API_EVENT_HANDLER_H
#define BASE_EVENTHANDLER_INTERFACES_INNER_API_EVENT_RUNNER_H

#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "errors.h"
#include "refbase.h"

#include "log_util.h"

namespace OHOS {
namespace AppExecFwk {

using OHOS::CompConfigCommon::HiLog;
using OHOS::CompConfigCommon::CLABEL;
using Priority = int32_t;

class EventRunner {
public:
    EventRunner() = default;
    ~EventRunner() = default;

    static EventRunner* Current();
    static std::shared_ptr<EventRunner> Create(const std::string& name, bool useExistingIfExists = false);

    void Run();
    void Stop();
    bool IsRunning() const;

private:
    bool running_ = false;
};

class EventHandler {
public:
    EventHandler();
    explicit EventHandler(const std::shared_ptr<EventRunner>& runner);
    ~EventHandler() = default;

    void PostTask(std::function<void()>&& task, int64_t delayTime = 0, Priority priority = 0);
    void PostTask1();
    void PostSyncTask(std::function<void()>&& task, Priority priority = 0);

    std::string GetEventName() const;
    int32_t GetInstanceId() const;
    bool RemoveAllEvents();
    bool RemoveEvent(uint32_t eventId);
    bool HasEvent(uint32_t eventId) const;

    static EventRunner* Current();

    static void SetRunSync(bool runSync);
    static void RunPostedTasks();
    static void ClearPostedTasks();

protected:
    std::string name_;
    int32_t instanceId_ = 0;
    static inline std::vector<std::function<void()>> g_postedTasks;
    static inline bool g_runSync = true;
};

}
}

#endif
