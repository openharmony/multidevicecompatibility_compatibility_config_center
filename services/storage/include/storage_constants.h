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

#ifndef STORAGE_CONSTANTS_H
#define STORAGE_CONSTANTS_H

#include "service_table_info.h"

namespace OHOS {
namespace CompConfigService {

using CompConfigCommon::COL_BUNDLENAME_NAME;
using CompConfigCommon::COL_KEYNAME_NAME;
using CompConfigCommon::COL_APPVISIBLE_NAME;
using CompConfigCommon::COL_VALUE_NAME;

inline constexpr const char* COMPATIBILITY_CONFIG_DB_PATH{
    "/data/service/el1/public/database/compatibility_config_center/rdb/compatibility_config.db"
};

inline constexpr const int64_t VERSION_CODE_FOR_NOT_INSTALLED_BUNDLE{-1};

inline constexpr const char* PROCESS_NAME = "compatibility_config_center";
inline constexpr int32_t RDB_AREA_EL1 = 0;
inline constexpr int VERSION_NOT_CHANGE = -1;
inline constexpr int32_t SQLITE_BOOLEAN_TRUE = 1;
inline constexpr int32_t SQLITE_BOOLEAN_FALSE = 0;

inline constexpr const char* TABLE_PROCESSED_CONFIG = "t_processed_config";
inline constexpr const char* TABLE_RAW_SYSTEM_CONFIG = "t_raw_system_config";
inline constexpr const char* TABLE_APP_VERSION = "t_app_version";

inline constexpr const char* COL_VERSION_CODE = "version_code";
inline constexpr const char* COL_HAS_PROFILE_OVERRIDE = "has_profile_override";

inline constexpr int COL_IDX_BUNDLE_NAME = 0;
inline constexpr int COL_IDX_VALUE = 1;
inline constexpr int COL_IDX_VERSION_CODE = 1;
inline constexpr int COL_IDX_HAS_PROFILE_OVERRIDE = 2;
inline constexpr int COL_IDX_PRAGMA_RESULT = 0;

inline const std::string SQL_CREATE_PROCESSED_CONFIG_TABLE =
    "CREATE TABLE IF NOT EXISTS t_processed_config ("
    "bundle_name TEXT NOT NULL, "
    "is_app_space_visible BOOLEAN NOT NULL, "
    "key_name TEXT NOT NULL, "
    "value TEXT NOT NULL, "
    "PRIMARY KEY (bundle_name, is_app_space_visible, key_name));";

inline const std::string SQL_CREATE_RAW_SYSTEM_CONFIG_TABLE =
    "CREATE TABLE IF NOT EXISTS t_raw_system_config ("
    "bundle_name TEXT NOT NULL, "
    "value TEXT NOT NULL, "
    "PRIMARY KEY (bundle_name));";

inline const std::string SQL_CREATE_APP_VERSION_TABLE =
    "CREATE TABLE IF NOT EXISTS t_app_version ("
    "bundle_name TEXT NOT NULL, "
    "version_code INTEGER NOT NULL, "
    "has_profile_override BOOLEAN NOT NULL, "
    "PRIMARY KEY (bundle_name));";

inline const std::string SQL_DELETE_ALL_PROCESSED_CONFIG = "DELETE FROM t_processed_config;";
inline const std::string SQL_DELETE_ALL_APP_VERSION = "DELETE FROM t_app_version;";
inline const std::string SQL_DELETE_ALL_RAW_SYSTEM_CONFIG = "DELETE FROM t_raw_system_config;";

inline const std::string SQL_PRAGMA_INTEGRITY_CHECK = "PRAGMA integrity_check;";

inline const std::string SQL_CHECK_APP_VERSION_TABLE_EXIST =
    "SELECT COUNT(*) FROM sqlite_master WHERE TYPE = 'table' AND NAME = 't_app_version'";
inline const std::string SQL_CHECK_RAW_SYSTEM_CONFIG_TABLE_EXIST =
    "SELECT COUNT(*) FROM sqlite_master WHERE TYPE = 'table' AND NAME = 't_raw_system_config'";
inline const std::string SQL_CHECK_PROCESSED_CONFIG_TABLE_EXIST =
    "SELECT COUNT(*) FROM sqlite_master WHERE TYPE = 'table' AND NAME = 't_processed_config'";

} // CompConfigService
} // OHOS

#endif // STORAGE_CONSTANTS_H