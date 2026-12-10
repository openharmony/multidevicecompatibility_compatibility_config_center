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

#ifndef COMP_CONFIG_SERVICE_MOCK_RDB_STORE_H
#define COMP_CONFIG_SERVICE_MOCK_RDB_STORE_H

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "abs_shared_result_set.h"
#include "rdb_errno.h"
#include "rdb_store.h"
#include "rdb_store_config.h"

#include "storage_constants.h"

namespace OHOS {
namespace CompConfigService {

// 集中控制 MockRdbStore / MockResultSet 的返回值
struct RdbMockContext {
    int executeSqlRet = NativeRdb::E_OK;
    int batchInsertRet = NativeRdb::E_OK;
    int deleteRet = NativeRdb::E_OK;
    int deleteChanged = 0;
    int beginRet = NativeRdb::E_OK;
    int commitRet = NativeRdb::E_OK;
    int rollbackRet = NativeRdb::E_OK;

    // 按序消费，耗尽后回落到上面的标量返回值；用于驱动“先失败后成功”的重试路径
    std::vector<int> executeSqlSeq;
    std::vector<int> batchInsertSeq;
    std::vector<int> deleteSeq;
    std::vector<int> beginSeq;
    std::vector<int> commitSeq;
    std::vector<int> rollbackSeq;

    bool querySqlReturnsNull = false;
    bool queryReturnsNull = false;

    int goToFirstRowRet = NativeRdb::E_OK;
    // 按序消费，耗尽后一直返回最后一个元素
    std::vector<int> goToNextRowResults = {NativeRdb::E_NO_MORE_ROWS};

    std::string pragmaResult = "ok";
    int appVersionTableCount = 1;
    int rawSystemConfigTableCount = 1;
    int processedConfigTableCount = 1;
};

inline RdbMockContext g_rdbMockContext;

inline int NextRdbRet(std::vector<int> &seq, int fallback)
{
    if (seq.empty()) {
        return fallback;
    }
    int ret = seq.front();
    if (seq.size() > 1) {
        seq.erase(seq.begin());
    }
    return ret;
}

using RdbStoreFactory = std::function<std::shared_ptr<NativeRdb::RdbStore>(
    const NativeRdb::RdbStoreConfig &config, int &errCode)>;

// 为空时走真实的 RdbHelper::GetRdbStore
inline RdbStoreFactory g_rdbStoreFactory;
// 构造成功后强制将 rdbStore_ 置空，用于覆盖防御分支
inline bool g_forceClearRdbStoreAfterCreate = false;

class MockResultSet : public NativeRdb::AbsSharedResultSet {
public:
    MockResultSet(std::string stringValue, int intValue, int goToFirstRowRet, std::vector<int> nextRows)
        : stringValue_(std::move(stringValue)),
          intValue_(intValue),
          goToFirstRowRet_(goToFirstRowRet),
          nextRows_(std::move(nextRows))
    {
    }

    ~MockResultSet() override = default;

    int GoToFirstRow() override
    {
        return goToFirstRowRet_;
    }

    int GoToNextRow() override
    {
        if (nextRows_.empty()) {
            return NativeRdb::E_NO_MORE_ROWS;
        }
        int result = nextRows_.front();
        if (nextRows_.size() > 1) {
            nextRows_.erase(nextRows_.begin());
        }
        return result;
    }

    int GetString(int columnIndex, std::string &value) override
    {
        (void)columnIndex;
        value = stringValue_;
        return NativeRdb::E_OK;
    }

    int GetInt(int columnIndex, int &value) override
    {
        (void)columnIndex;
        value = intValue_;
        return NativeRdb::E_OK;
    }

    int GetRowCount(int &count) override
    {
        count = static_cast<int>(nextRows_.size());
        return NativeRdb::E_OK;
    }

    int Close() override
    {
        return NativeRdb::E_OK;
    }

private:
    std::string stringValue_;
    int intValue_ = 0;
    int goToFirstRowRet_ = NativeRdb::E_OK;
    std::vector<int> nextRows_;
};

class MockRdbStore : public NativeRdb::RdbStore {
public:
    MockRdbStore() = default;
    ~MockRdbStore() override = default;

    std::pair<int, int64_t> BatchInsert(const std::string &table, const RefRows &rows,
        Resolution resolution) override
    {
        (void)table;
        (void)resolution;
        return {NextRdbRet(g_rdbMockContext.batchInsertSeq, g_rdbMockContext.batchInsertRet),
            static_cast<int64_t>(rows.RowSize())};
    }

    std::pair<int32_t, NativeRdb::Results> Delete(const NativeRdb::AbsRdbPredicates &predicates,
        const NativeRdb::ReturningConfig &config) override
    {
        (void)predicates;
        (void)config;
        return {NextRdbRet(g_rdbMockContext.deleteSeq, g_rdbMockContext.deleteRet),
            NativeRdb::Results(g_rdbMockContext.deleteChanged)};
    }

    std::shared_ptr<NativeRdb::AbsSharedResultSet> Query(const NativeRdb::AbsRdbPredicates &predicates,
        const Fields &columns) override
    {
        (void)predicates;
        (void)columns;
        if (g_rdbMockContext.queryReturnsNull) {
            return nullptr;
        }
        return std::make_shared<MockResultSet>("", 0, g_rdbMockContext.goToFirstRowRet,
            g_rdbMockContext.goToNextRowResults);
    }

    std::shared_ptr<NativeRdb::AbsSharedResultSet> QuerySql(const std::string &sql,
        const Values &args) override
    {
        (void)args;
        if (g_rdbMockContext.querySqlReturnsNull) {
            return nullptr;
        }
        if (sql == SQL_PRAGMA_INTEGRITY_CHECK) {
            return std::make_shared<MockResultSet>(g_rdbMockContext.pragmaResult, 0,
                g_rdbMockContext.goToFirstRowRet, g_rdbMockContext.goToNextRowResults);
        }
        if (sql == SQL_CHECK_APP_VERSION_TABLE_EXIST) {
            return std::make_shared<MockResultSet>("", g_rdbMockContext.appVersionTableCount,
                g_rdbMockContext.goToFirstRowRet, g_rdbMockContext.goToNextRowResults);
        }
        if (sql == SQL_CHECK_RAW_SYSTEM_CONFIG_TABLE_EXIST) {
            return std::make_shared<MockResultSet>("", g_rdbMockContext.rawSystemConfigTableCount,
                g_rdbMockContext.goToFirstRowRet, g_rdbMockContext.goToNextRowResults);
        }
        if (sql == SQL_CHECK_PROCESSED_CONFIG_TABLE_EXIST) {
            return std::make_shared<MockResultSet>("", g_rdbMockContext.processedConfigTableCount,
                g_rdbMockContext.goToFirstRowRet, g_rdbMockContext.goToNextRowResults);
        }
        return std::make_shared<MockResultSet>("", 0, g_rdbMockContext.goToFirstRowRet,
            g_rdbMockContext.goToNextRowResults);
    }

    int ExecuteSql(const std::string &sql, const Values &args) override
    {
        (void)sql;
        (void)args;
        return NextRdbRet(g_rdbMockContext.executeSqlSeq, g_rdbMockContext.executeSqlRet);
    }

    int BeginTransaction() override
    {
        return NextRdbRet(g_rdbMockContext.beginSeq, g_rdbMockContext.beginRet);
    }

    int Commit() override
    {
        return NextRdbRet(g_rdbMockContext.commitSeq, g_rdbMockContext.commitRet);
    }

    int RollBack() override
    {
        return NextRdbRet(g_rdbMockContext.rollbackSeq, g_rdbMockContext.rollbackRet);
    }

    int GetVersion(int &version) override
    {
        version = 0;
        return NativeRdb::E_OK;
    }

    int SetVersion(int version) override
    {
        (void)version;
        return NativeRdb::E_OK;
    }
};

} // CompConfigService
} // OHOS

#endif

#endif // COMP_CONFIG_SERVICE_MOCK_RDB_STORE_H
