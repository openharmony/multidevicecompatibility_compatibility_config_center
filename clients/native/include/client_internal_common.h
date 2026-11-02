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
#ifndef COMPCONFIG_CLIENT_PRIVATE_COMMON_H
#define COMPCONFIG_CLIENT_PRIVATE_COMMON_H

#include "log_util.h"
#include "device_helper.h"
#include "parameters.h"

namespace OHOS {
namespace CompConfigClient {
using CompConfigCommon::CLABEL;
using CompConfigCommon::UnorderedSetToString;
using CompConfigCommon::UnorderedMapToString;
using HiLog = CompConfigCommon::HiLog;
using DeviceHelper = CompConfigCommon::DeviceHelper;

inline constexpr int32_t CLIENT_MAX_INIT_RETRY_TIMES = 3;

inline static const std::string COMP_CONFIG_SERVICE_READY = "compConfigService.isServiceReady";
}
}

#endif