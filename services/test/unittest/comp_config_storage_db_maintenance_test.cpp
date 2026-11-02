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

#include <gtest/gtest.h>
#include <sqlite3.h>
#include <memory>
#include <string>
#include <fstream>
#include <sys/stat.h>
#include "comp_config_storage_db_maintenance_test_utils.h"
#include "comp_config_storage.h"
#include "storage_constants.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigService::DBMaintenance;

class DBMaintenanceTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static std::string testDbDir_;
    static std::string testDbPath_;
};

std::string DBMaintenanceTest::testDbDir_;
std::string DBMaintenanceTest::testDbPath_;

void DBMaintenanceTest::SetUpTestCase()
{
    testDbDir_ = "/data/service/el1/public/database/compatibility_config_center/test_db_maintenance/";
    testDbPath_ = testDbDir_ + "test_maintenance.db";
    mkdir(testDbDir_.c_str(), S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH);
}

void DBMaintenanceTest::TearDownTestCase()
{
}

void DBMaintenanceTest::SetUp()
{
    if (!testDbDir_.empty()) {
        mkdir(testDbDir_.c_str(), S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH);
    }
}

void DBMaintenanceTest::TearDown()
{
}

namespace {

HWTEST_F(DBMaintenanceTest, TestVerifyDB_DBNotExist, TestSize.Level1)
{
    std::string nonExistPath = testDbDir_ + "non_exist.db";
    bool result = OHOS::CompConfigService::DBMaintenance::internal::VerifyDB(nonExistPath);
    EXPECT_TRUE(result);
}

HWTEST_F(DBMaintenanceTest, TestVerifyDB_ValidDB, TestSize.Level1)
{
    std::string dbPath = testDbDir_ + "valid_test.db";
    sqlite3* rawDb = nullptr;
    int ret = sqlite3_open(dbPath.c_str(), &rawDb);
    ASSERT_EQ(ret, SQLITE_OK);
    sqlite3_close(rawDb);

    bool result = OHOS::CompConfigService::DBMaintenance::internal::VerifyDB(dbPath);
    EXPECT_TRUE(result);

    std::remove(dbPath.c_str());
}

HWTEST_F(DBMaintenanceTest, TestVerifyDB_CorruptedDB, TestSize.Level1)
{
    std::string dbPath = testDbDir_ + "corrupted_test.db";
    {
        std::ofstream ofs(dbPath);
        ofs << "This is not a valid SQLite database";
        ofs.close();
    }

    bool result = OHOS::CompConfigService::DBMaintenance::internal::VerifyDB(dbPath);
    EXPECT_FALSE(result);

    std::remove(dbPath.c_str());
}

HWTEST_F(DBMaintenanceTest, TestVerifyOrPurgeDB_DBNotExist, TestSize.Level1)
{
    std::string nonExistPath = testDbDir_ + "non_exist_purge.db";
    auto result = VerifyOrPurgeDB(nonExistPath);
    EXPECT_EQ(result, std::nullopt);
}

HWTEST_F(DBMaintenanceTest, TestVerifyOrPurgeDB_ValidDB, TestSize.Level1)
{
    std::string dbPath = testDbDir_ + "valid_purge.db";
    {
        sqlite3* rawDb = nullptr;
        int ret = sqlite3_open(dbPath.c_str(), &rawDb);
        ASSERT_EQ(ret, SQLITE_OK);
        sqlite3_close(rawDb);
    }

    auto result = VerifyOrPurgeDB(dbPath);
    EXPECT_EQ(result, std::nullopt);

    std::remove(dbPath.c_str());
}

}
