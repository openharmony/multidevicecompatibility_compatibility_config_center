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

#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <sqlite3.h>
#include "sqlite_conn.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigService;

namespace {

class SqliteConnTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static std::string testDbPath_;
};

std::string SqliteConnTest::testDbPath_ = "/data/local/tmp/sqlite_conn_test.db";

void SqliteConnTest::SetUpTestCase()
{
}

void SqliteConnTest::TearDownTestCase()
{
}

void SqliteConnTest::SetUp() {}

void SqliteConnTest::TearDown() {}

HWTEST_F(SqliteConnTest, TestConstructor_ValidPath, TestSize.Level1)
{
    SqliteConn conn(testDbPath_.c_str());
    EXPECT_TRUE(conn.IsValid());
}

HWTEST_F(SqliteConnTest, TestConstructor_InvalidPath, TestSize.Level1)
{
    SqliteConn conn("/proc/invalid_path/db.db");
    EXPECT_FALSE(conn.IsValid());
}

HWTEST_F(SqliteConnTest, TestDestructor_ValidDb, TestSize.Level1)
{
    {
        SqliteConn conn(testDbPath_.c_str());
        EXPECT_TRUE(conn.IsValid());
    }
}

HWTEST_F(SqliteConnTest, TestDestructor_NullDb, TestSize.Level1)
{
    {
        SqliteConn conn("/proc/null/db.db");
        EXPECT_FALSE(conn.IsValid());
    }
}

HWTEST_F(SqliteConnTest, TestExecuteSql_Valid, TestSize.Level1)
{
    SqliteConn conn(testDbPath_.c_str());
    ASSERT_TRUE(conn.IsValid());
    
    bool result = conn.ExecuteSql("CREATE TABLE IF NOT EXISTS test (id INTEGER PRIMARY KEY)", "Create test table");
    EXPECT_TRUE(result);
}

HWTEST_F(SqliteConnTest, TestExecuteSql_InvalidDb, TestSize.Level1)
{
    SqliteConn conn("/proc/invalid/db.db");
    ASSERT_FALSE(conn.IsValid());
    
    bool result = conn.ExecuteSql("CREATE TABLE test (id INTEGER)", "Create table");
    EXPECT_FALSE(result);
}

HWTEST_F(SqliteConnTest, TestExecuteSql_SyntaxError, TestSize.Level1)
{
    SqliteConn conn(testDbPath_.c_str());
    ASSERT_TRUE(conn.IsValid());
    
    bool result = conn.ExecuteSql("INVALID SQL SYNTAX", "Invalid SQL");
    EXPECT_FALSE(result);
}

HWTEST_F(SqliteConnTest, TestPrepareV2_Valid, TestSize.Level1)
{
    SqliteConn conn(testDbPath_.c_str());
    ASSERT_TRUE(conn.IsValid());
    
    sqlite3_stmt* stmt = nullptr;
    bool result = conn.PrepareV2("SELECT 1", &stmt, "Select test");
    EXPECT_TRUE(result);
    if (stmt) {
        sqlite3_finalize(stmt);
    }
}

HWTEST_F(SqliteConnTest, TestPrepareV2_InvalidDb, TestSize.Level1)
{
    SqliteConn conn("/proc/invalid/db.db");
    ASSERT_FALSE(conn.IsValid());
    
    sqlite3_stmt* stmt = nullptr;
    bool result = conn.PrepareV2("SELECT 1", &stmt, "Select test");
    EXPECT_FALSE(result);
}

HWTEST_F(SqliteConnTest, TestPrepareV2_SyntaxError, TestSize.Level1)
{
    SqliteConn conn(testDbPath_.c_str());
    ASSERT_TRUE(conn.IsValid());
    
    sqlite3_stmt* stmt = nullptr;
    bool result = conn.PrepareV2("INVALID SQL", &stmt, "Invalid SQL");
    EXPECT_FALSE(result);
}

HWTEST_F(SqliteConnTest, TestLogErrorDetail_Valid, TestSize.Level1)
{
    SqliteConn conn(testDbPath_.c_str());
    ASSERT_TRUE(conn.IsValid());
    
    EXPECT_NO_FATAL_FAILURE(conn.LogErrorDetail());
}

HWTEST_F(SqliteConnTest, TestLogErrorDetail_Invalid, TestSize.Level1)
{
    SqliteConn conn("/proc/invalid/db.db");
    ASSERT_FALSE(conn.IsValid());
    
    EXPECT_NO_FATAL_FAILURE(conn.LogErrorDetail());
}

HWTEST_F(SqliteConnTest, TestGetDb_Valid, TestSize.Level1)
{
    SqliteConn conn(testDbPath_.c_str());
    ASSERT_TRUE(conn.IsValid());
    
    auto db = conn.GetDb();
    EXPECT_TRUE(db != nullptr);
}

HWTEST_F(SqliteConnTest, TestGetDb_Invalid, TestSize.Level1)
{
    SqliteConn conn("/proc/invalid/db.db");
    ASSERT_FALSE(conn.IsValid());
    
    auto db = conn.GetDb();
    EXPECT_EQ(db, nullptr);
}

}
