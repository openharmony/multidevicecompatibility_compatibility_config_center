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

#include "sqlite3sym.h"
#include "mock_sqlite.h"
#include "log_util.h"

namespace OHOS {
namespace CompConfigService {

using OHOS::HiviewDFX::HiLog;
using OHOS::CompConfigCommon::CLABEL;

SqliteMockContext g_sqliteMockContext = {};

int Mock_Sqlite3BindText_Func(sqlite3_stmt* stmt, int index, const char* text, int n, void (*destructor)(void*))
{
    using namespace OHOS::CompConfigService;
    auto& ctx = g_sqliteMockContext;

    if (ctx.bindTextPreAction) {
        int injectedResult = ctx.bindTextPreAction(stmt, index, text);
        if (injectedResult != SQLITE_OK) {
            MDC_LOGI("bindTextPreAction injected failure, ret=%{public}d", injectedResult);
            return injectedResult;
        }
    }

    int result = sqlite3_api->bind_text(stmt, index, text, n, destructor);

    if (ctx.bindTextPostAction) {
        int modifiedResult = ctx.bindTextPostAction(result);
        MDC_LOGI("bindTextPostAction modified result %{public}d -> %{public}d", result, modifiedResult);
        result = modifiedResult;
    }

    return result;
}

int Mock_Sqlite3BindInt64_Func(sqlite3_stmt* stmt, int index, int64_t value)
{
    using namespace OHOS::CompConfigService;
    auto& ctx = g_sqliteMockContext;

    if (ctx.bindInt64PreAction) {
        int injectedResult = ctx.bindInt64PreAction(stmt, index, value);
        if (injectedResult != SQLITE_OK) {
            MDC_LOGI("bindInt64PreAction injected failure, ret=%{public}d", injectedResult);
            return injectedResult;
        }
    }

    int result = sqlite3_api->bind_int64(stmt, index, value);

    if (ctx.bindInt64PostAction) {
        int modifiedResult = ctx.bindInt64PostAction(result);
        MDC_LOGI("bindInt64PostAction modified result %{public}d -> %{public}d", result, modifiedResult);
        result = modifiedResult;
    }

    return result;
}

int Mock_Sqlite3Exec_Func(sqlite3* db, const char* sql, int (*callback)(void*, int, char**, char**), void* arg,
    char** errmsg)
{
    using namespace OHOS::CompConfigService;
    auto& ctx = g_sqliteMockContext;
    
    if (ctx.execPreAction) {
        int injectedResult = ctx.execPreAction(db, sql, callback, arg, errmsg);
        if (injectedResult != SQLITE_OK) {
            MDC_LOGI("execPreAction injected failure, ret=%{public}d", injectedResult);
            return injectedResult;
        }
    }
    
    int result = sqlite3_api->exec(db, sql, callback, arg, errmsg);
    
    if (ctx.execPostAction) {
        int modifiedResult = ctx.execPostAction(result);
        MDC_LOGI("execPostAction modified result %{public}d -> %{public}d", result, modifiedResult);
        result = modifiedResult;
    }
    
    return result;
}

int Mock_Sqlite3Step_Func(sqlite3_stmt* stmt)
{
    using namespace OHOS::CompConfigService;
    auto& ctx = g_sqliteMockContext;
    
    if (ctx.stepPreAction) {
        int injectedResult = ctx.stepPreAction(stmt);
        if (injectedResult != SQLITE_OK) {
            MDC_LOGI("stepPreAction injected failure, ret=%{public}d", injectedResult);
            return injectedResult;
        }
    }
    
    int result = sqlite3_api->step(stmt);
    
    if (ctx.stepPostAction) {
        int modifiedResult = ctx.stepPostAction(result);
        MDC_LOGI("stepPostAction modified result %{public}d -> %{public}d", result, modifiedResult);
        result = modifiedResult;
    }
    
    return result;
}

int Mock_Sqlite3PrepareV2_Func(sqlite3* db, const char* sql, int sqlLen, sqlite3_stmt** stmt, const char** sqlOut)
{
    using namespace OHOS::CompConfigService;
    auto& ctx = g_sqliteMockContext;
    
    if (ctx.preparePreAction) {
        int injectedResult = ctx.preparePreAction(db, sql, sqlLen, stmt, sqlOut);
        if (injectedResult != SQLITE_OK) {
            MDC_LOGI("preparePreAction injected failure, ret=%{public}d", injectedResult);
            return injectedResult;
        }
    }
    
    int result = sqlite3_api->prepare_v2(db, sql, sqlLen, stmt, sqlOut);
    
    if (ctx.preparePostAction) {
        int modifiedResult = ctx.preparePostAction(result);
        MDC_LOGI("preparePostAction modified result %{public}d -> %{public}d", result, modifiedResult);
        result = modifiedResult;
    }
    
    return result;
}

int Mock_Sqlite3Finalize_Func(sqlite3_stmt* stmt)
{
    using namespace OHOS::CompConfigService;
    auto& ctx = g_sqliteMockContext;
    
    if (ctx.finalizePreAction) {
        int injectedResult = ctx.finalizePreAction(stmt);
        if (injectedResult != SQLITE_OK) {
            MDC_LOGI("finalizePreAction injected failure, ret=%{public}d", injectedResult);
            return injectedResult;
        }
    }
    
    int result = sqlite3_api->finalize(stmt);
    
    if (ctx.finalizePostAction) {
        int modifiedResult = ctx.finalizePostAction(result);
        MDC_LOGI("finalizePostAction modified result %{public}d -> %{public}d", result, modifiedResult);
        result = modifiedResult;
    }
    
    return result;
}

int Mock_Sqlite3Reset_Func(sqlite3_stmt* stmt)
{
    using namespace OHOS::CompConfigService;
    auto& ctx = g_sqliteMockContext;
    
    if (ctx.resetPreAction) {
        int injectedResult = ctx.resetPreAction(stmt);
        if (injectedResult != SQLITE_OK) {
            MDC_LOGI("resetPreAction injected failure, ret=%{public}d", injectedResult);
            return injectedResult;
        }
    }
    
    int result = sqlite3_api->reset(stmt);
    
    if (ctx.resetPostAction) {
        int modifiedResult = ctx.resetPostAction(result);
        MDC_LOGI("resetPostAction modified result %{public}d -> %{public}d", result, modifiedResult);
        result = modifiedResult;
    }
    
    return result;
}

}
}
