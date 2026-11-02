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

#ifndef APP_VERSION_DAO_H
#define APP_VERSION_DAO_H

#include <string>

#include "sqlite_stmt.h"
#include "storage_constants.h"

namespace OHOS {
namespace CompConfigService {

inline constexpr char QUERY_APP_VERSION_SQL[] =
    "SELECT version_code, has_profile_override FROM t_app_version WHERE bundle_name = $bundleName;";
inline constexpr char QUERY_APP_VERSION_DESC[] = "SQL(QueryAppVersion)";

inline constexpr char INSERT_APP_VERSION_SQL[] =
    "INSERT INTO t_app_version (bundle_name, version_code, has_profile_override) "
    "VALUES ($bundleName, $versionCode, $hasProfileOverride);";
inline constexpr char INSERT_APP_VERSION_DESC[] = "SQL(InsertAppVersion)";

inline constexpr char DELETE_APP_VERSION_SQL[] =
    "DELETE FROM t_app_version WHERE bundle_name = $bundleName;";
inline constexpr char DELETE_APP_VERSION_DESC[] = "SQL(DeleteBundleNameInAppVersion)";

class TableAppVersionSchema {
public:
    static constexpr const char* Sql()
    {
        return "CREATE TABLE IF NOT EXISTS t_app_version ("
            "bundle_name TEXT NOT NULL, "
            "version_code INTEGER NOT NULL, "
            "has_profile_override BOOLEAN NOT NULL, "
            "PRIMARY KEY (bundle_name));";
    }
};

struct TableAppVersionRow {
    std::string bundleName;
    int64_t versionCode;
    bool hasProfileOverride;
};

struct TableAppVersionPartialRow {
    int64_t versionCode;
    bool hasProfileOverride;
};

class QueryAppVersion : public SqliteStmt<QUERY_APP_VERSION_SQL, QUERY_APP_VERSION_DESC> {
public:
    explicit QueryAppVersion(SqliteConn& conn)
        : SqliteStmt<QUERY_APP_VERSION_SQL, QUERY_APP_VERSION_DESC>(conn) {}
    void SetBundleName(const std::string& bundleName) { bundleName_ = bundleName; }
    TableAppVersionPartialRow GetTableAppVersionPartialRow() const { return partialRow_; }

protected:
    bool BindParams() override;
    SqliteStmtResultCode Run() override;

private:
    std::string bundleName_;
    TableAppVersionPartialRow partialRow_{VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false};
};

class InsertAppVersion : public NonQuerySqliteStmt<INSERT_APP_VERSION_SQL, INSERT_APP_VERSION_DESC> {
public:
    explicit InsertAppVersion(SqliteConn& conn)
        : NonQuerySqliteStmt<INSERT_APP_VERSION_SQL, INSERT_APP_VERSION_DESC>(conn) {}
    void SetTableAppVersionRow(const TableAppVersionRow& row) { row_ = row; }

protected:
    bool BindParams() override;

private:
    TableAppVersionRow row_{"", VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE, false};
};

class DeleteBundleNameInAppVersion : public NonQuerySqliteStmt<DELETE_APP_VERSION_SQL, DELETE_APP_VERSION_DESC> {
public:
    explicit DeleteBundleNameInAppVersion(SqliteConn& conn)
        : NonQuerySqliteStmt<DELETE_APP_VERSION_SQL, DELETE_APP_VERSION_DESC>(conn) {}
    void SetBundleName(const std::string& bundleName) { bundleName_ = bundleName; }

protected:
    bool BindParams() override;

private:
    std::string bundleName_;
};

} // CompConfigService
} // OHOS

#endif // APP_VERSION_DAO_H
