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

#ifndef RAW_SYSTEM_CONFIG_DAO_H
#define RAW_SYSTEM_CONFIG_DAO_H

#include <string>

#include "sqlite_stmt.h"

namespace OHOS {
namespace CompConfigService {

inline constexpr char QUERY_RAW_SYSTEM_CONFIG_SQL[] =
    "SELECT value FROM t_raw_system_config WHERE bundle_name = $bundleName;";
inline constexpr char QUERY_RAW_SYSTEM_CONFIG_DESC[] = "SQL(QueryRawSystemConfig)";

class TableRawSystemConfigSchema {
public:
    static constexpr const char* Sql()
    {
        return "CREATE TABLE IF NOT EXISTS t_raw_system_config ("
            "bundle_name TEXT NOT NULL, "
            "value TEXT NOT NULL, "
            "PRIMARY KEY (bundle_name));";
    }
};

struct TableRawSystemConfigRow {
    std::string bundleName;
    std::string value;
};

class QueryRawSystemConfig : public SqliteStmt<QUERY_RAW_SYSTEM_CONFIG_SQL, QUERY_RAW_SYSTEM_CONFIG_DESC> {
public:
    explicit QueryRawSystemConfig(SqliteConn& conn)
        : SqliteStmt<QUERY_RAW_SYSTEM_CONFIG_SQL, QUERY_RAW_SYSTEM_CONFIG_DESC>(conn) {}
    void SetBundleName(const std::string& bundleName) { row_.bundleName = bundleName; }
    std::string GetValue() const { return row_.value; }

protected:
    bool BindParams() override;
    SqliteStmtResultCode Run() override;

private:
    TableRawSystemConfigRow row_;
};

} // CompConfigService
} // OHOS

#endif // RAW_SYSTEM_CONFIG_DAO_H
