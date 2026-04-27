/*
 * Copyright (c) 2026-2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef COMP_CONFIG_SERVICE_ERROR_INFO_H
#define COMP_CONFIG_SERVICE_ERROR_INFO_H

namespace OHOS {
namespace CompConfigService {
enum class CompConfigServiceStatus : int32_t {
    OK = 0,
    INVALID_PARAM,
    FILE_NOT_FOUND,
    FILE_READ_ERROR,
    JSON_PARSE_ERROR,
    DB_ERROR,
    DB_INIT_FAILED,
    DB_QUERY_FAILED,
    DB_INSERT_FAILED,
    DB_UPDATE_FAILED,
    DB_DELETE_FAILED,
    INTERNAL_ERROR,
    NOT_FOUND,
};
} // namespace CompConfigService
} // namespace OHOS

#endif // COMP_CONFIG_SERVICE_ERROR_INFO_H