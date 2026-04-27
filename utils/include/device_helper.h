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

#ifndef COMPCONFIG_DEVICE_HELPER_H
#define COMPCONFIG_DEVICE_HELPER_H

#include <string>
#include <optional>
#include <functional>

namespace OHOS {
namespace CompConfigCommon {

class DeviceHelper {
public:
    DeviceHelper() = delete;
    DeviceHelper(const DeviceHelper&) = delete;
    DeviceHelper(DeviceHelper&&) = delete;
    inline static std::optional<bool> isFeatureEnabled;
    static bool ShouldEnableFeature_();
    static std::string GetFoldScreenStatus(const std::string &configDir);
    inline static std::function<decltype(ShouldEnableFeature_)> ShouldEnableFeature = ShouldEnableFeature_;
};

} // CompConfigCommon
} // OHOS
#endif