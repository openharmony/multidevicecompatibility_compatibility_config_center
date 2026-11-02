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

#ifndef COMPCONFIG_CLIENT_ERROR_INFO_H
#define COMPCONFIG_CLIENT_ERROR_INFO_H

namespace OHOS {
namespace CompConfigClient {

enum class CompConfigClientStatus : int32_t {
    OK = 0,
    INVALID_KEY,
    DATASHARE_FAILED_NO_SA, // detailed reasons are restricted to function CompConfigReadUtil::QueryDataShare
    DATASHARE_FAILED_NO_SAM,
    DATASHARE_FAILED_NO_HELPER,
    DATASHARE_FAILED_NO_RESULT,
    DATASHARE_FAILED, // high-level error is exposed to external callers
    SUBSCRIBE_FAILED,
    ALREADY_SUBSCRIBED,
    NO_INIT_CALLED_BEFORE,
    INIT_RETRY_EXCEEDED,
    ERR_EMPTY_APP_NAME,
    ERR_EMPTY_KEY_NAME,
    SERVICE_NOT_READY,
};

}  // namespace CompConfigClient
}  // namespace OHOS

#endif  // COMPCONFIG_CLIENT_ERROR_INFO_H
