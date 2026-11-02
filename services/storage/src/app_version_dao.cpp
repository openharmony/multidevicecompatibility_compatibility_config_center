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

#include "app_version_dao.h"

#include "sqlite_conn.h"
#include "comp_config_service_common.h"

namespace OHOS {
namespace CompConfigService {

bool QueryAppVersion::BindParams()
{
    static constexpr int bundleNameIndex{1};
    return BindText(bundleNameIndex, bundleName_, "bundleName");
}

SqliteStmtResultCode QueryAppVersion::Run()
{
    static constexpr int versionCodeColumn{0};
    static constexpr int hasProfileOverrideColumn{1};
    const int resultCode{StatementStep()};
    if (resultCode == SQLITE_ROW) {
        MDC_LOGD("%{public}s had a row", GetSqlDescription());
        partialRow_.versionCode = sqlite3_column_int(GetStatement(), versionCodeColumn);
        partialRow_.hasProfileOverride = sqlite3_column_int(GetStatement(), hasProfileOverrideColumn);
        return SqliteStmtResultCode::ROW;
    }
    if (resultCode == SQLITE_DONE) {
        MDC_LOGD("%{public}s no more rows", GetSqlDescription());
        return SqliteStmtResultCode::DONE;
    }
    MDC_LOGE_REPORT("%{public}s failed, resultCode=%{public}d", GetSqlDescription(), resultCode);
    return SqliteStmtResultCode::ERROR;
}

bool InsertAppVersion::BindParams()
{
    static constexpr int bundleNameIndex{1};
    static constexpr int versionCodeIndex{2};
    static constexpr int hasProfileOverrideIndex{3};
    return
        BindText(bundleNameIndex, row_.bundleName, "bundleName") &&
        BindInt64(versionCodeIndex, row_.versionCode, "versionCode") &&
        BindInt64(hasProfileOverrideIndex, row_.hasProfileOverride, "hasProfileOverride");
}

bool DeleteBundleNameInAppVersion::BindParams()
{
    static constexpr int bundleNameIndex{1};
    return BindText(bundleNameIndex, bundleName_, "bundleName");
}

} // CompConfigService
} // OHOS