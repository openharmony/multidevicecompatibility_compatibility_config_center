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

#ifndef COMPCONFIG_DIAG_REPORTER_MOCK
#define COMPCONFIG_DIAG_REPORTER_MOCK

#include "../include/diag_reporter.h"

#undef HiSysEventWrite
#define HiSysEventWrite(domain, eventName, type, ...) \
    OHOS::CompConfigCommon::MockHiSysEventWrite(domain, eventName, type, ##__VA_ARGS__)

namespace OHOS {
namespace CompConfigCommon {

int MockHiSysEventWrite(
    const char* domain, const char* eventName, HiviewDFX::HiSysEvent::EventType type,
    const char* stepKey, const std::string& step,
    const char* eventKey, const std::string& event,
    const char* bundleKey, const std::string& bundleName,
    const char* moduleKey, const std::string& module,
    const char* msgKey, const std::string& msg);

}
}
#endif