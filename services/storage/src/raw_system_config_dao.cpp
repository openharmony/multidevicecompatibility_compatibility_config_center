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

#include "raw_system_config_dao.h"

#include "sqlite_conn.h"
#include "comp_config_service_common.h"

namespace OHOS {
namespace CompConfigService {

bool QueryRawSystemConfig::BindParams()
{
    static constexpr int bundleNameIndex{1};
    return BindText(bundleNameIndex, row_.bundleName, "bundleName");
}

SqliteStmtResultCode QueryRawSystemConfig::Run()
{
    static constexpr int valueColumn{0};
    const int resultCode{StatementStep()};
    if (resultCode == SQLITE_ROW) {
        MDC_LOGD("%{public}s had a row", GetSqlDescription());
        const unsigned char* text{sqlite3_column_text(GetStatement(), valueColumn)};
        if (!text) {
            MDC_LOGE_REPORT("%{public}s sqlite3_step return SQLITE_ROW but sqlite3_column_text return nullptr",
                GetSqlDescription());
            return SqliteStmtResultCode::ERROR;
        }
        row_.value = reinterpret_cast<const char*>(text);
        return SqliteStmtResultCode::ROW;
    }
    if (resultCode == SQLITE_DONE) {
        MDC_LOGD("%{public}s no more rows", GetSqlDescription());
        return SqliteStmtResultCode::DONE;
    }
    MDC_LOGE_REPORT("%{public}s failed, resultCode=%{public}d", GetSqlDescription(), resultCode);
    return SqliteStmtResultCode::ERROR;
}

} // CompConfigService
} // OHOS