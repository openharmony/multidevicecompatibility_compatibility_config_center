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

#ifndef PROCESSED_CONFIG_DAO_H
#define PROCESSED_CONFIG_DAO_H

#include <string>
#include <vector>

#include "sqlite_stmt.h"

namespace OHOS {
namespace CompConfigService {

inline constexpr char INSERT_PROCESSED_CONFIG_SQL[] =
    "INSERT INTO t_processed_config (bundle_name, is_app_space_visible, key_name, value) "
    "VALUES ($bundleName, $isAppSpaceVisible, $keyName, $value);";
inline constexpr char INSERT_PROCESSED_CONFIG_DESC[] = "SQL(InsertProcessedConfig)";

inline constexpr char DELETE_PROCESSED_CONFIG_SQL[] =
    "DELETE FROM t_processed_config WHERE bundle_name = $bundleName;";
inline constexpr char DELETE_PROCESSED_CONFIG_DESC[] = "SQL(DeleteFromTableProcessedConfig)";

class TableProcessedConfigSchema {
public:
    static constexpr const char* Sql()
    {
        // Note: is_app_space_visible is not part of the primary key.
        return "CREATE TABLE IF NOT EXISTS t_processed_config ("
            "bundle_name TEXT NOT NULL, "
            "is_app_space_visible BOOLEAN NOT NULL, "
            "key_name TEXT NOT NULL, "
            "value TEXT NOT NULL, "
            "PRIMARY KEY (bundle_name, key_name));";
    }
};

struct TableProcessedConfigPartialRow {
    bool isAppSpaceVisible;
    std::string keyName;
    std::string value;
};

class InsertProcessedConfig : public NonQuerySqliteStmt<INSERT_PROCESSED_CONFIG_SQL, INSERT_PROCESSED_CONFIG_DESC> {
public:
    explicit InsertProcessedConfig(SqliteConn& conn)
        : NonQuerySqliteStmt<INSERT_PROCESSED_CONFIG_SQL, INSERT_PROCESSED_CONFIG_DESC>(conn) {}

    void SetBundleName(const std::string& bundleName) { bundleName_ = bundleName; }
    void SetTableProcessedConfigPartialRow(const std::vector<TableProcessedConfigPartialRow>& rows) { rows_ = rows; }

    SqliteStmtResultCode Execute() override;

protected:
    bool BindParams() override { return true; }

private:
    bool BindParams(const TableProcessedConfigPartialRow& row);

    std::string bundleName_;
    std::vector<TableProcessedConfigPartialRow> rows_;
};

class DeleteFromTableProcessedConfig
    : public NonQuerySqliteStmt<DELETE_PROCESSED_CONFIG_SQL, DELETE_PROCESSED_CONFIG_DESC> {
public:
    explicit DeleteFromTableProcessedConfig(SqliteConn& conn)
        : NonQuerySqliteStmt<DELETE_PROCESSED_CONFIG_SQL, DELETE_PROCESSED_CONFIG_DESC>(conn) {}

    void SetBundleName(const std::string& bundleName) { bundleName_ = bundleName; }

protected:
    bool BindParams() override;

private:
    std::string bundleName_;
};

} // CompConfigService
} // OHOS

#endif // PROCESSED_CONFIG_DAO_H
