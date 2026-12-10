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
#include <memory>
#include <string>
#include <fstream>
#include <sys/stat.h>
#include <filesystem>
#include "comp_config_storage.h"
#include "storage_constants.h"
#include "rdb_helper.h"
#include "rdb_store_config.h"
#include "rdb_open_callback.h"
#include "mock_rdb_store.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigService;

namespace {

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
    std::filesystem::path dirPath(testDbDir_);
    if (std::filesystem::exists(dirPath)) {
        std::filesystem::remove_all(dirPath);
    }
}

void DBMaintenanceTest::SetUp()
{
    if (!testDbDir_.empty()) {
        mkdir(testDbDir_.c_str(), S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH);
    }
    OHOS::CompConfigService::g_rdbMockContext = {};
    OHOS::CompConfigService::g_rdbStoreFactory = nullptr;
}

void DBMaintenanceTest::TearDown()
{
    OHOS::CompConfigService::g_rdbMockContext = {};
    OHOS::CompConfigService::g_rdbStoreFactory = nullptr;
}

bool CreateValidRdbStore(const std::string& dbPath)
{
    OHOS::NativeRdb::RdbStoreConfig rdbStoreConfig{dbPath};
    rdbStoreConfig.SetBundleName("compatibility_config_center");
    rdbStoreConfig.SetArea(0);
    rdbStoreConfig.SetSecurityLevel(OHOS::NativeRdb::SecurityLevel::S1);
    rdbStoreConfig.SetSilentAccessible(true);
    OHOS::CompConfigService::CompConfigRdbOpenCallback rdbOpenCallback;

    int errCode;
    auto store = OHOS::NativeRdb::RdbHelper::GetRdbStore(rdbStoreConfig, -1, rdbOpenCallback, errCode);
    if (errCode != OHOS::NativeRdb::E_OK || !store) {
        return false;
    }
    int ret1 = store->ExecuteSql(OHOS::CompConfigService::SQL_CREATE_APP_VERSION_TABLE);
    int ret2 = store->ExecuteSql(OHOS::CompConfigService::SQL_CREATE_RAW_SYSTEM_CONFIG_TABLE);
    int ret3 = store->ExecuteSql(OHOS::CompConfigService::SQL_CREATE_PROCESSED_CONFIG_TABLE);
    return (ret1 == OHOS::NativeRdb::E_OK) && (ret2 == OHOS::NativeRdb::E_OK) && (ret3 == OHOS::NativeRdb::E_OK);
}

HWTEST_F(DBMaintenanceTest, TestVerifyOrPurgeDB_DBNotExist, TestSize.Level1)
{
    std::string nonExistPath = testDbDir_ + "non_exist_purge.db";
    auto result = DBMaintenance::VerifyOrPurgeDB(nonExistPath);
    EXPECT_EQ(result, std::nullopt);
}

HWTEST_F(DBMaintenanceTest, TestVerifyOrPurgeDB_ValidDB, TestSize.Level1)
{
    std::string dbPath = testDbDir_ + "valid_purge.db";
    bool created = CreateValidRdbStore(dbPath);
    ASSERT_TRUE(created);

    auto result = DBMaintenance::VerifyOrPurgeDB(dbPath);
    EXPECT_EQ(result, std::nullopt);

    std::remove(dbPath.c_str());
}

HWTEST_F(DBMaintenanceTest, TestVerifyOrPurgeDB_CorruptedDB, TestSize.Level1)
{
    std::string dbPath = testDbDir_ + "corrupted_purge.db";
    {
        std::ofstream ofs(dbPath);
        ofs << "This is not a valid SQLite database";
        ofs.close();
    }

    auto result = DBMaintenance::VerifyOrPurgeDB(dbPath);
    EXPECT_TRUE(result.has_value());
    EXPECT_TRUE(result.value());

    if (std::filesystem::exists(dbPath)) {
        std::remove(dbPath.c_str());
    }
}

HWTEST_F(DBMaintenanceTest, TestVerifyDB_NoRetry_ThenPurge, TestSize.Level1)
{
    std::string dbPath = testDbDir_ + "verify_no_retry.db";
    {
        std::ofstream ofs(dbPath);
        ofs << "placeholder";
        ofs.close();
    }
    int factoryCalls = 0;
    OHOS::CompConfigService::g_rdbStoreFactory =
        [&factoryCalls](const OHOS::NativeRdb::RdbStoreConfig &config, int &errCode)
            -> std::shared_ptr<OHOS::NativeRdb::RdbStore> {
        (void)config;
        factoryCalls++;
        errCode = OHOS::NativeRdb::E_SQLITE_BUSY;
        return nullptr;
    };

    auto result = DBMaintenance::VerifyOrPurgeDB(dbPath);
    EXPECT_TRUE(result.has_value());
    EXPECT_EQ(factoryCalls, 1);
    if (std::filesystem::exists(dbPath)) {
        std::remove(dbPath.c_str());
    }
}

}
