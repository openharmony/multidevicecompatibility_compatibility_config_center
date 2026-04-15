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

#ifndef COMPCONFIG_UPDATE_EVENT_H
#define COMPCONFIG_UPDATE_EVENT_H

#include <string>
#include "datashare_helper.h"
#include "common_event_manager.h"
#include "comp_config_read_util.h"

namespace OHOS {
namespace CompConfigClient {
using CommonEventSubscriber = OHOS::EventFwk::CommonEventSubscriber;
using CommonEventData = OHOS::EventFwk::CommonEventData;
using CommonEventSubscribeInfo = OHOS::EventFwk::CommonEventSubscribeInfo;

class CacheUpdateEventHandler : public CommonEventSubscriber {
    public:
        using EventCallback = std::function<void(const AAFwk::Want& want, const std::string& data)>;
        explicit CacheUpdateEventHandler(CommonEventSubscribeInfo& subscriberInfo)
            : CommonEventSubscriber(subscriberInfo) {};
        ~CacheUpdateEventHandler() = default;
        void RegisterCallback(EventCallback cb)
        {
            callback_ = cb;
        }
        void OnReceiveEvent(const CommonEventData& data) override
        {
            if (callback_) {
                callback_(data.GetWant(), data.GetData());
            }
        }

    private:
        EventCallback callback_;
};

}
}

#endif