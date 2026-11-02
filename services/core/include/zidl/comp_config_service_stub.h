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

#ifndef COMP_CONFIG_SERVICE_STUB_H
#define COMP_CONFIG_SERVICE_STUB_H

#include "comp_config_service_interface.h"
#include "iremote_stub.h"

namespace OHOS {
namespace CompConfigService {

class CompConfigServiceStub : public IRemoteStub<ICompConfigService> {
public:
    CompConfigServiceStub() = default;
    ~CompConfigServiceStub() = default;
};

} // CompConfigService
} // OHOS

#endif // COMP_CONFIG_SERVICE_STUB_H