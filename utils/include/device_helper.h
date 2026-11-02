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
#define PATH_MAX 4096
#define STRINGIFY_HELPER(x) #x
#define STRINGIFY(x) STRINGIFY_HELPER(x)

namespace OHOS {
namespace CompConfigCommon {

class DeviceHelper {
public:
    DeviceHelper() = delete;
    DeviceHelper(const DeviceHelper&) = delete;
    DeviceHelper(DeviceHelper&&) = delete;
    #if defined(COMP_CONFIG_CLIENT_TEST_MOCK)
        inline static bool isFeatureEnabled = true;
        inline static const std::string NO_START_MACRO_CONTENT = "Test Mode";
    #else
        #if defined(COMPATIBILITY_CONFIG_CENTER_NO_START)
            inline static constexpr bool isFeatureEnabled = !COMPATIBILITY_CONFIG_CENTER_NO_START;
            inline static const std::string NO_START_MACRO_CONTENT = STRINGIFY(COMPATIBILITY_CONFIG_CENTER_NO_START);
        #else
            inline static constexpr bool isFeatureEnabled = true;
            inline static const std::string NO_START_MACRO_CONTENT = "No Start Macro NOT Defined";
        #endif
    #endif
    inline static const std::string MAIN_MODE_TABLET = "0";
    inline static const std::string MAIN_MODE_2IN1 = "1";
    inline static const std::string DEVICE_TYPE_TABLET = "tablet";
    inline static const std::string DEVICE_TYPE_2IN1 = "2in1";
    inline static const std::string PERSIST_SCENEBOARD_ISPCMODE_TRUE = "true";
    inline static const std::string PERSIST_SCENEBOARD_ISPCMODE_FALSE = "false";
    static bool ShouldEnableFeature_();
    static std::string GetFoldScreenStatus(const std::string &configDir);
    static std::string GetDeviceType();
    static std::string GetAlternateModeDeviceType();
    static std::string GetPersistSceneboardIspcmode();
    static std::string GetMainMode();
    static bool HasAlternateMode_();
    inline static std::function<decltype(ShouldEnableFeature_)> ShouldEnableFeature = ShouldEnableFeature_;
    inline static std::function<bool()> HasAlternateMode = HasAlternateMode_;
};

} // CompConfigCommon
} // OHOS
#endif