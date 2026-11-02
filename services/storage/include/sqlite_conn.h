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

#ifndef SQLITE_CONN_H
#define SQLITE_CONN_H

#include <memory>

#include "sqlite3sym.h"

#include "comp_config_service_common.h"

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#include "mock_sqlite.h"
#endif

namespace OHOS {
namespace CompConfigService {

class SqliteConn {
public:
    explicit SqliteConn(const char* const dbPath);
    ~SqliteConn();

    bool IsValid() const { return isValid_; }
    bool ExecuteSql(const std::string& sql, const std::string& sqlDescription);
    bool PrepareV2(const std::string& sql, sqlite3_stmt** stmt, const std::string& sqlDescription);
    void LogErrorDetail();
    std::shared_ptr<sqlite3> GetDb();

private:
    bool isValid_{false};
    sqlite3* dbHandle_{nullptr};
};

} // CompConfigService
} // OHOS

#endif // SQLITE_CONN_H
