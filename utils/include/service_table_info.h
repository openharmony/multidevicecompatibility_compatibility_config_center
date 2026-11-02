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
#ifndef COMPCONFIG_SERVICE_TABLE_INFO_H
#define COMPCONFIG_SERVICE_TABLE_INFO_H

namespace OHOS {
namespace CompConfigCommon {

inline constexpr const char* COL_BUNDLENAME_NAME = "bundle_name";
inline constexpr int32_t COL_BUNDLENAME_INDEX = 0;
inline constexpr const char* COL_KEYNAME_NAME = "key_name";
inline constexpr int32_t COL_KEYNAME_INDEX = 2;
inline constexpr const char* COL_APPVISIBLE_NAME = "is_app_space_visible";
inline constexpr int32_t COL_APPVISIBLE_INDEX = 1;
inline constexpr const char* COL_VALUE_NAME = "value";
inline constexpr int32_t COL_VALUE_INDEX = 3;
inline constexpr const char* EVT_UPDATE_TARGET_KEY = "__target_bundle_name";
inline constexpr const char* EVT_UPDATE_CHANGE_KEY = "__has_change";
inline constexpr const char* EVT_UPDATE_ERROR_KEY = "__result_code";

inline constexpr const char* DATASHARE_URI =
    "datashareproxy://compatibility_config_center/SAID=8620/compatibility_config_t_processed_config";

inline constexpr const char* APPDATA_UPDATE_EVENT_NAME =
    "custom.event.AppCompConfigChange";

inline constexpr const char* SYSDATA_UPDATE_EVENT_NAME =
    "custom.event.CompConfigChange";

inline constexpr const int32_t UPDATE_EVENT_PUBLISHER_UID = 6703;

inline constexpr const int32_t COMPCONFIG_SERVICE_ID = 8620;

}  // namespace CompConfigCommon
}  // namespace OHOS

#endif  // COMPCONFIG_SERVICE_TABLE_INFO_H