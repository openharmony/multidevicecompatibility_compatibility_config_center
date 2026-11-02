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

#ifndef SQLITE_STMT_H
#define SQLITE_STMT_H

#include <string>
#include <memory>

#include "sqlite3sym.h"

#include "sqlite_conn.h"

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#include "mock_sqlite.h"
#endif

namespace OHOS {
namespace CompConfigService {

enum class SqliteStmtResultCode { OK, ROW, DONE, ERROR };

template<const char* sql, const char* sqlDescription>
class SqliteStmt {
public:
    explicit SqliteStmt(SqliteConn& conn)
    {
        // Don't use `conn.PrepareV2(sql, &statement_, sqlDescription)` as the initializer;
        // or there will be a problem about initialization order.
        isPrepareSuccess_ = conn.PrepareV2(sql, &statement_, sqlDescription);
    }
    ~SqliteStmt();

    bool IsPrepareSuccess() const { return isPrepareSuccess_; }
    virtual SqliteStmtResultCode Execute();

protected:
    static constexpr const char* GetSqlDescription() { return sqlDescription; }

    bool BindText(const int index, const std::string& text, const std::string& textDescription);
    bool BindInt64(const int index, const int64_t num, const std::string& numDescription);
    sqlite3_stmt* GetStatement() { return statement_; }
    int StatementStep() { return sqlite3_step(GetStatement()); }
    void Reset();

    virtual bool BindParams() = 0;
    virtual SqliteStmtResultCode Run() = 0;

private:
    sqlite3_stmt* statement_{nullptr};
    bool isPrepareSuccess_{false};
};

template<const char* sql, const char* sqlDescription>
class NonQuerySqliteStmt : public SqliteStmt<sql, sqlDescription> {
public:
    using SqliteStmt<sql, sqlDescription>::SqliteStmt;

    SqliteStmtResultCode Run() override;
};

template<const char* sql, const char* sqlDescription>
SqliteStmt<sql, sqlDescription>::~SqliteStmt()
{
    if (!statement_) {
        MDC_LOGD("%{public}s was never prepared, no need to sqlite3_finalize", sqlDescription);
        return;
    }

    const int resultCode{sqlite3_finalize(statement_)};
    if (resultCode != SQLITE_OK) {
        MDC_LOGE_REPORT("%{public}s sqlite3_finalize failed, resultCode=%{public}d", sqlDescription, resultCode);
    }
    MDC_LOGD("%{public}s sqlite3_finalize successful", sqlDescription);
}

template<const char* sql, const char* sqlDescription>
SqliteStmtResultCode SqliteStmt<sql, sqlDescription>::Execute()
{
    if (!IsPrepareSuccess()) {
        MDC_LOGE_REPORT("%{public}s execution failed, because it was failed to prepare", sqlDescription);
        return SqliteStmtResultCode::ERROR;
    }
    if (!BindParams()) {
        return SqliteStmtResultCode::ERROR;
    }
    const SqliteStmtResultCode result{Run()};
    Reset();
    return result;
}

template<const char* sql, const char* sqlDescription>
bool SqliteStmt<sql, sqlDescription>::BindText(
    const int index, const std::string& text, const std::string& textDescription)
{
    const int resultCode{sqlite3_bind_text(GetStatement(), index, text.c_str(), text.size(), SQLITE_TRANSIENT)};
    if (resultCode == SQLITE_OK) {
        MDC_LOGD("%{public}s binding %{public}s successful", sqlDescription, textDescription.c_str());
        return true;
    }
    MDC_LOGE_REPORT("%{public}s binding %{public}s failed, resultCode=%{public}d",
        sqlDescription, textDescription.c_str(), resultCode);
    return false;
}

template<const char* sql, const char* sqlDescription>
bool SqliteStmt<sql, sqlDescription>::BindInt64(const int index, const int64_t num, const std::string& numDescription)
{
    const int resultCode{sqlite3_bind_int64(GetStatement(), index, num)};
    if (resultCode == SQLITE_OK) {
        MDC_LOGD("%{public}s binding %{public}s successful", sqlDescription, numDescription.c_str());
        return true;
    }
    MDC_LOGE_REPORT("%{public}s binding %{public}s failed, resultCode=%{public}d",
        sqlDescription, numDescription.c_str(), resultCode);
    return false;
}

template<const char* sql, const char* sqlDescription>
void SqliteStmt<sql, sqlDescription>::Reset()
{
    const int resultCode{sqlite3_reset(GetStatement())};
    if (resultCode == SQLITE_OK) {
        MDC_LOGD("SQL(%{public}s) successful", sqlDescription);
        return;
    }
    MDC_LOGE_REPORT("SQL(%{public}s) failed, resultCode=%{public}d", sqlDescription, resultCode);
}

template<const char* sql, const char* sqlDescription>
SqliteStmtResultCode NonQuerySqliteStmt<sql, sqlDescription>::Run()
{
    const int resultCode{this->StatementStep()};
    if (resultCode != SQLITE_DONE) {
        MDC_LOGE_REPORT("%{public}s failed, resultCode=%{public}d", sqlDescription, resultCode);
        return SqliteStmtResultCode::ERROR;
    }
    MDC_LOGD("%{public}s successful", sqlDescription);
    return SqliteStmtResultCode::DONE;
}

} // CompConfigService
} // OHOS

#endif // SQLITE_STMT_H
