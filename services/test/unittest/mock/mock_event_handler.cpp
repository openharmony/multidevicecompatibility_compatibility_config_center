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

#include "mock_event_handler.h"
#include "log_util.h"

namespace OHOS {
namespace AppExecFwk {

EventHandler::EventHandler()
{
    MDC_LOGI("EventHandler::Create - 1 mocked!");
}

EventHandler::EventHandler(const std::shared_ptr<EventRunner>& runner)
{
    (void)runner;
    MDC_LOGI("EventHandler::Create - 2 mocked!");
}

void EventHandler::PostTask1()
{
    MDC_LOGI("EventHandler::PostTask1 called!");
}

void EventHandler::PostTask(std::function<void()>&& task, int64_t delayTime, Priority priority)
{
    (void)delayTime;
    (void)priority;
    if (g_runSync && task) {
        MDC_LOGI("EventHandler::PostTask executing synchronously!");
        task();
    } else {
        MDC_LOGI("EventHandler::PostTask mocked (task discarded)!");
        if (task) {
            g_postedTasks.push_back(std::move(task));
        }
    }
}

void EventHandler::SetRunSync(bool runSync)
{
    g_runSync = runSync;
    MDC_LOGI("EventHandler::SetRunSync(%{public}s)", runSync ? "true" : "false");
}

void EventHandler::RunPostedTasks()
{
    MDC_LOGI("EventHandler::RunPostedTasks - executing %{public}zu tasks", g_postedTasks.size());
    for (auto& task : g_postedTasks) {
        if (task) {
            task();
        }
    }
}

void EventHandler::ClearPostedTasks()
{
    g_postedTasks.clear();
}

void EventHandler::PostSyncTask(std::function<void()>&& task, Priority priority)
{
    (void)task;
    (void)priority;
}

std::string EventHandler::GetEventName() const
{
    return name_;
}

int32_t EventHandler::GetInstanceId() const
{
    return instanceId_;
}

bool EventHandler::RemoveAllEvents()
{
    return true;
}

bool EventHandler::RemoveEvent(uint32_t eventId)
{
    (void)eventId;
    return true;
}

bool EventHandler::HasEvent(uint32_t eventId) const
{
    (void)eventId;
    return false;
}

EventRunner* EventHandler::Current()
{
    return nullptr;
}

EventRunner* EventRunner::Current()
{
    return nullptr;
}

std::shared_ptr<EventRunner> EventRunner::Create(const std::string& name, bool useExistingIfExists)
{
    (void)name;
    (void)useExistingIfExists;
    MDC_LOGI("EventRunner::Create(const std::string&, bool) mocked!");
    return std::make_shared<EventRunner>();
}

void EventRunner::Run()
{
}

void EventRunner::Stop()
{
}

bool EventRunner::IsRunning() const
{
    return running_;
}

}
}
