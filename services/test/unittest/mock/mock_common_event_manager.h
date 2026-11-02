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

#ifndef MOCK_COMMON_EVENT_MANAGER_H
#define MOCK_COMMON_EVENT_MANAGER_H

#define FOUNDATION_EVENT_CESFWK_KITS_NATIVE_INCLUDE_COMMON_EVENT_MANAGER_H

#include <memory>
#include <string>
#include <vector>
#include <set>

#include "errors.h"
#include "refbase.h"

#include "log_util.h"
#include "common_event_data.h"
#include "common_event_publish_info.h"
#include "common_event_subscriber.h"
#include "comp_config_service_test_mock.h"

namespace OHOS {
namespace EventFwk {
inline bool g_mockNewUnSubscribeCommonEventResult = true;
inline bool g_mockNewSubscribeCommonEventResult = true;

using OHOS::CompConfigCommon::HiLog;
using OHOS::CompConfigCommon::CLABEL;

class CommonEventManager {
public:
    inline static bool PublishCommonEvent(const CommonEventData &data)
    {
        (void)data;
        MDC_LOGI("CommonEventManager::PublishCommonEvent mocked!");
        return OHOS::CompConfigService::NextPublishCommonEventResult();
    }

    inline static bool PublishCommonEventAsUser(const CommonEventData &data, const int32_t &userId)
    {
        (void)data;
        (void)userId;
        MDC_LOGI("CommonEventManager::PublishCommonEventAsUser mocked! userId: %{public}d", userId);
        return true;
    }

    inline static bool PublishCommonEvent(const CommonEventData &data, const CommonEventPublishInfo &publishInfo)
    {
        (void)data;
        (void)publishInfo;
        MDC_LOGI("CommonEventManager::PublishCommonEvent mocked!");
        return OHOS::CompConfigService::NextPublishCommonEventResult();
    }

    inline static int32_t NewPublishCommonEvent(const CommonEventData &data, const CommonEventPublishInfo &publishInfo)
    {
        (void)data;
        (void)publishInfo;
        MDC_LOGI("CommonEventManager::NewPublishCommonEvent mocked!");
        return 0;
    }

    inline static bool PublishCommonEventAsUser(const CommonEventData &data, const CommonEventPublishInfo &publishInfo,
        const int32_t &userId)
    {
        (void)data;
        (void)publishInfo;
        (void)userId;
        MDC_LOGI("CommonEventManager::PublishCommonEventAsUser mocked! userId: %{public}d", userId);
        return true;
    }

    inline static int32_t NewPublishCommonEventAsUser(
        const CommonEventData &data, const CommonEventPublishInfo &publishInfo, const int32_t &userId)
    {
        (void)data;
        (void)publishInfo;
        (void)userId;
        MDC_LOGI("CommonEventManager::NewPublishCommonEventAsUser mocked! userId: %{public}d", userId);
        return 0;
    }

    inline static bool PublishCommonEvent(const CommonEventData &data, const CommonEventPublishInfo &publishInfo,
        const std::shared_ptr<CommonEventSubscriber> &subscriber)
    {
        (void)data;
        (void)publishInfo;
        (void)subscriber;
        MDC_LOGI("CommonEventManager::PublishCommonEvent mocked!");
        return true;
    }

    inline static bool PublishCommonEventAsUser(const CommonEventData &data, const CommonEventPublishInfo &publishInfo,
        const std::shared_ptr<CommonEventSubscriber> &subscriber, const int32_t &userId)
    {
        (void)data;
        (void)publishInfo;
        (void)subscriber;
        (void)userId;
        MDC_LOGI("CommonEventManager::PublishCommonEventAsUser mocked! userId: %{public}d", userId);
        return true;
    }

    inline static int32_t NewPublishCommonEventAsUser(const CommonEventData &data,
        const CommonEventPublishInfo &publishInfo, const std::shared_ptr<CommonEventSubscriber> &subscriber,
        const int32_t &userId)
    {
        (void)data;
        (void)publishInfo;
        (void)subscriber;
        (void)userId;
        MDC_LOGI("CommonEventManager::NewPublishCommonEventAsUser mocked! userId: %{public}d", userId);
        return 0;
    }

    inline static bool PublishCommonEvent(const CommonEventData &data, const CommonEventPublishInfo &publishInfo,
        const std::shared_ptr<CommonEventSubscriber> &subscriber, const uid_t &uid, const int32_t &callerToken)
    {
        (void)data;
        (void)publishInfo;
        (void)subscriber;
        (void)uid;
        (void)callerToken;
        MDC_LOGI("CommonEventManager::PublishCommonEvent mocked!");
        return true;
    }

    inline static bool PublishCommonEventAsUser(const CommonEventData &data, const CommonEventPublishInfo &publishInfo,
        const std::shared_ptr<CommonEventSubscriber> &subscriber, const uid_t &uid, const int32_t &callerToken,
        const int32_t &userId)
    {
        (void)data;
        (void)publishInfo;
        (void)subscriber;
        (void)uid;
        (void)callerToken;
        (void)userId;
        MDC_LOGI("CommonEventManager::PublishCommonEventAsUser mocked! userId: %{public}d", userId);
        return true;
    }

    inline static bool SubscribeCommonEvent(const std::shared_ptr<CommonEventSubscriber> &subscriber)
    {
        (void)subscriber;
        MDC_LOGI("CommonEventManager::SubscribeCommonEvent mocked!");
        return true;
    }

    inline static int32_t Subscribe(const std::shared_ptr<CommonEventSubscriber> &subscriber)
    {
        (void)subscriber;
        MDC_LOGI("CommonEventManager::Subscribe mocked!");
        return 0;
    }

    inline static int32_t NewSubscribeCommonEvent(const std::shared_ptr<CommonEventSubscriber> &subscriber)
    {
        (void)subscriber;
        MDC_LOGI("CommonEventManager::NewSubscribeCommonEvent mocked!");
        return OHOS::EventFwk::g_mockNewSubscribeCommonEventResult ? 0 : -1;
    }

    inline static bool UnSubscribeCommonEvent(const std::shared_ptr<CommonEventSubscriber> &subscriber)
    {
        (void)subscriber;
        MDC_LOGI("CommonEventManager::UnSubscribeCommonEvent mocked!");
        return true;
    }

    inline static int32_t NewUnSubscribeCommonEvent(const std::shared_ptr<CommonEventSubscriber> &subscriber)
    {
        (void)subscriber;
        MDC_LOGI("CommonEventManager::NewUnSubscribeCommonEvent mocked!");
        return 0;
    }

    inline static int32_t NewUnSubscribeCommonEventSync(const std::shared_ptr<CommonEventSubscriber> &subscriber)
    {
        (void)subscriber;
        MDC_LOGI("CommonEventManager::NewUnSubscribeCommonEventSync mocked!");
        return OHOS::EventFwk::g_mockNewUnSubscribeCommonEventResult ? 0 : -1;
    }

    inline static bool GetStickyCommonEvent(const std::string &event, CommonEventData &data)
    {
        (void)event;
        (void)data;
        MDC_LOGI("CommonEventManager::GetStickyCommonEvent mocked! event: %{public}s", event.c_str());
        return true;
    }

    inline static bool Freeze(const uid_t &uid)
    {
        MDC_LOGI("CommonEventManager::Freeze mocked! uid: %{public}d", uid);
        return true;
    }

    inline static bool Unfreeze(const uid_t &uid)
    {
        MDC_LOGI("CommonEventManager::Unfreeze mocked! uid: %{public}d", uid);
        return true;
    }

    inline static bool UnfreezeAll()
    {
        MDC_LOGI("CommonEventManager::UnfreezeAll mocked!");
        return true;
    }

    inline static int32_t RemoveStickyCommonEvent(const std::string &event)
    {
        (void)event;
        MDC_LOGI("CommonEventManager::RemoveStickyCommonEvent mocked! event: %{public}s", event.c_str());
        return 0;
    }

    inline static int32_t SetStaticSubscriberState(bool enable)
    {
        MDC_LOGI("CommonEventManager::SetStaticSubscriberState mocked! enable: %{public}s", enable ? "true" : "false");
        return 0;
    }

    inline static int32_t SetStaticSubscriberState(const std::vector<std::string> &events, bool enable)
    {
        (void)events;
        MDC_LOGI("CommonEventManager::SetStaticSubscriberState mocked! enable: %{public}s", enable ? "true" : "false");
        return 0;
    }

    inline static bool SetFreezeStatus(std::set<int> pidList, bool isFreeze)
    {
        (void)pidList;
        MDC_LOGI("CommonEventManager::SetFreezeStatus mocked! isFreeze: %{public}s", isFreeze ? "true" : "false");
        return true;
    }
};

}  // namespace EventFwk
}  // namespace OHOS

#endif
