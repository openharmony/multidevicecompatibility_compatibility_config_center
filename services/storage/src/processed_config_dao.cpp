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

#include "processed_config_dao.h"

#include "sqlite_conn.h"
#include "comp_config_service_common.h"

namespace OHOS {
namespace CompConfigService {

SqliteStmtResultCode InsertProcessedConfig::Execute()
{
    if (!IsPrepareSuccess()) {
        MDC_LOGE_REPORT("%{public}s execution failed, because it was failed to prepare", GetSqlDescription());
        return SqliteStmtResultCode::ERROR;
    }
    for (const auto& row : rows_) {
        if (!BindParams(row)) {
            return SqliteStmtResultCode::ERROR;
        }
        const SqliteStmtResultCode result{Run()};
        Reset();
        if (result != SqliteStmtResultCode::DONE) {
            return SqliteStmtResultCode::ERROR;
        }
    }
    return SqliteStmtResultCode::DONE;
}

bool InsertProcessedConfig::BindParams(const TableProcessedConfigPartialRow& row)
{
    static constexpr int bundleNameIndex{1};
    static constexpr int isAppSpaceVisibleIndex{2};
    static constexpr int keyNameIndex{3};
    static constexpr int valueIndex{4};
    return
        BindText(bundleNameIndex, bundleName_, "bundleName") &&
        BindInt64(isAppSpaceVisibleIndex, row.isAppSpaceVisible, "isAppSpaceVisible") &&
        BindText(keyNameIndex, row.keyName, "keyName") &&
        BindText(valueIndex, row.value, "value");
}

bool DeleteFromTableProcessedConfig::BindParams()
{
    static constexpr int bundleNameIndex{1};
    return BindText(bundleNameIndex, bundleName_, "bundleName");
}

} // CompConfigService
} // OHOS