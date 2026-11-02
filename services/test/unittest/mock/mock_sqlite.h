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

#ifndef COMP_CONFIG_SERVICE_MOCK_SQLITE_H
#define COMP_CONFIG_SERVICE_MOCK_SQLITE_H

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK

#include <sqlite3.h>
#include <functional>
#include <string>

#undef sqlite3_exec
#undef sqlite3_step
#undef sqlite3_prepare_v2
#undef sqlite3_finalize
#undef sqlite3_reset
#undef sqlite3_bind_text
#undef sqlite3_bind_int64

namespace OHOS {
namespace CompConfigService {

// Pre-action: 返回要注入的错误码（返回SQLITE_OK表示继续调用真实函数，不注入错误）
// Exec Pre-action参数: (db, sql, callback, arg, errmsg)
using Sqlite3ExecPreAction = std::function<int(sqlite3*, const char*, int (*)(void*, int, char**, char**),
    void*, char**)>;
// Step Pre-action参数: (stmt)
using Sqlite3StepPreAction = std::function<int(sqlite3_stmt*)>;
// Prepare Pre-action参数: (db, sql, sqlLen, stmt, sqlOut)
using Sqlite3PreparePreAction = std::function<int(sqlite3*, const char*, int, sqlite3_stmt**, const char**)>;
// Finalize Pre-action参数: (stmt)
using Sqlite3FinalizePreAction = std::function<int(sqlite3_stmt*)>;
// Reset Pre-action参数: (stmt)
using Sqlite3ResetPreAction = std::function<int(sqlite3_stmt*)>;
// BindText Pre-action参数: (stmt, index, text)
using Sqlite3BindTextPreAction = std::function<int(sqlite3_stmt*, int, const char*)>;
// BindInt64 Pre-action参数: (stmt, index, int64)
using Sqlite3BindInt64PreAction = std::function<int(sqlite3_stmt*, int, int64_t)>;

// Post-action: 返回修改后的值（参数是真实函数的返回值）
using Sqlite3ExecPostAction = std::function<int(int)>;
using Sqlite3StepPostAction = std::function<int(int)>;
using Sqlite3PreparePostAction = std::function<int(int)>;
using Sqlite3FinalizePostAction = std::function<int(int)>;
using Sqlite3ResetPostAction = std::function<int(int)>;
using Sqlite3BindTextPostAction = std::function<int(int)>;
using Sqlite3BindInt64PostAction = std::function<int(int)>;

struct SqliteMockContext {
    Sqlite3ExecPreAction execPreAction;
    Sqlite3StepPreAction stepPreAction;
    Sqlite3PreparePreAction preparePreAction;
    Sqlite3FinalizePreAction finalizePreAction;
    Sqlite3ResetPreAction resetPreAction;
    Sqlite3BindTextPreAction bindTextPreAction;
    Sqlite3BindInt64PreAction bindInt64PreAction;

    Sqlite3ExecPostAction execPostAction;
    Sqlite3StepPostAction stepPostAction;
    Sqlite3PreparePostAction preparePostAction;
    Sqlite3FinalizePostAction finalizePostAction;
    Sqlite3ResetPostAction resetPostAction;
    Sqlite3BindTextPostAction bindTextPostAction;
    Sqlite3BindInt64PostAction bindInt64PostAction;
};

extern SqliteMockContext g_sqliteMockContext;

int Mock_Sqlite3Exec_Func(sqlite3* db, const char* sql, int (*callback)(void*, int, char**, char**), void* arg,
    char** errmsg);
int Mock_Sqlite3Step_Func(sqlite3_stmt* stmt);
int Mock_Sqlite3PrepareV2_Func(sqlite3* db, const char* sql, int sqlLen, sqlite3_stmt** stmt, const char** sqlOut);
int Mock_Sqlite3Finalize_Func(sqlite3_stmt* stmt);
int Mock_Sqlite3Reset_Func(sqlite3_stmt* stmt);
int Mock_Sqlite3BindText_Func(sqlite3_stmt* stmt, int index, const char* text, int n, void (*destructor)(void*));
int Mock_Sqlite3BindInt64_Func(sqlite3_stmt* stmt, int index, int64_t value);

}
}

#define sqlite3_exec Mock_Sqlite3Exec_Func
#define sqlite3_step Mock_Sqlite3Step_Func
#define sqlite3_prepare_v2 Mock_Sqlite3PrepareV2_Func
#define sqlite3_finalize Mock_Sqlite3Finalize_Func
#define sqlite3_reset Mock_Sqlite3Reset_Func
#define sqlite3_bind_text Mock_Sqlite3BindText_Func
#define sqlite3_bind_int64 Mock_Sqlite3BindInt64_Func

#endif

#endif
