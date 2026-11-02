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

#include "sqlite_conn.h"

#include "comp_config_service_common.h"


namespace OHOS {
namespace CompConfigService {

SqliteConn::SqliteConn(const char* const dbPath) : dbHandle_{nullptr}
{
    int resultCode{sqlite3_open(dbPath, &dbHandle_)};
    if (resultCode != SQLITE_OK || !dbHandle_) {
        MDC_LOGE_REPORT("sqlite3_open failed");
        isValid_ = false;
        return;
    }
    MDC_LOGI("sqlite3_open successful");
    // Currently, wal_checkpoint is called in the OnStop callback; It's better to limit the
    // timeout to ensure the subsequent close operation is executed
    constexpr int SQLITE_TIMEOUT = 50;
    int rc = sqlite3_busy_timeout(dbHandle_, SQLITE_TIMEOUT);
    if (rc != SQLITE_OK) {
        MDC_LOGW("sqlite3_busy_timeout failed, errcode: %{public}d", rc);
    }

    int bPersist = 1;
    rc = sqlite3_file_control(dbHandle_, "main", SQLITE_FCNTL_PERSIST_WAL, &bPersist);
    if (rc != SQLITE_OK) {
        MDC_LOGE_REPORT("sqlite3_file_control failed, errcode: %{public}d", rc);
    }
    isValid_ = true;
}

SqliteConn::~SqliteConn()
{
    if (!dbHandle_) {
        MDC_LOGI("No need to sqlite3_close dbHandle_ because it was not opened");
        return;
    }
    
    // WARNING: Potential risk here. The module may shut down without verifying whether all async threads have
    // completed their database-related operations;
    // Better to add synchronization checks
    int log_frames = 0;
    int ckpt_frames = 0;
    int rc_cp = sqlite3_wal_checkpoint_v2(dbHandle_, nullptr, SQLITE_CHECKPOINT_PASSIVE, &log_frames, &ckpt_frames);
    if (rc_cp != SQLITE_OK) {
        MDC_LOGW("database truncate failed, err: %{public}d, total: %{public}d, ckpt: %{public}d",
            rc_cp, log_frames, ckpt_frames);
    }

    int rc = sqlite3_close_v2(dbHandle_);
    if (rc != SQLITE_OK) {
        MDC_LOGW("database close failed, err: %{public}d", rc);
    } else {
        MDC_LOGI("database close succeed");
        dbHandle_ = nullptr;
    }
}

bool SqliteConn::ExecuteSql(const std::string& sql, const std::string& sqlDescription)
{
    if (!isValid_) {
        MDC_LOGE_REPORT("%{public}s failed because db is invalid", sqlDescription.c_str());
        return false;
    }

    char* errMsg{nullptr};
    sqlite3_exec(dbHandle_, sql.c_str(), nullptr, nullptr, &errMsg);
    if (errMsg) {
        MDC_LOGE_REPORT("%{public}s failed, extended_errcode=%{public}d, errmsg=%{public}s",
            sqlDescription.c_str(), sqlite3_extended_errcode(dbHandle_), errMsg);
        sqlite3_free(errMsg);
        return false;
    }
    MDC_LOGD("%{public}s successful", sqlDescription.c_str());
    sqlite3_free(errMsg);
    return true;
}

bool SqliteConn::PrepareV2(const std::string& sql, sqlite3_stmt** stmt, const std::string& sqlDescription)
{
    if (!isValid_) {
        MDC_LOGE_REPORT("%{public}s failed because db is invalid", sqlDescription.c_str());
        return false;
    }

    const int lengthUntilNullChar{sql.length() + sizeof('\n')};
    const int resultCode{sqlite3_prepare_v2(dbHandle_, sql.c_str(), lengthUntilNullChar, stmt, nullptr)};
    if (resultCode != SQLITE_OK) {
        MDC_LOGE_REPORT("%{public}s failed", sqlDescription.c_str());
        LogErrorDetail();
        return false;
    }
    MDC_LOGI("%{public}s successful", sqlDescription.c_str());
    return true;
}

void SqliteConn::LogErrorDetail()
{
    if (isValid_) {
        MDC_LOGE_REPORT("errMsg=(%{public}s), extended_errcode=(%{public}d)",
            sqlite3_errmsg(dbHandle_), sqlite3_extended_errcode(dbHandle_));
    } else {
        MDC_LOGE_REPORT("db is invalid");
    }
}

std::shared_ptr<sqlite3> SqliteConn::GetDb()
{
    if (!isValid_) {
        MDC_LOGE_REPORT("SqliteConn::GetDb() failed because db is invalid");
        return nullptr;
    }
    MDC_LOGD("SqliteConn::GetDb() successful");
    return std::shared_ptr<sqlite3>(dbHandle_, [](sqlite3*) {});
}

} // CompConfigService
} // OHOS