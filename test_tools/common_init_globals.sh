#!/bin/bash
# Copyright (c) 2026-2026 Huawei Device Co., Ltd.
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
set -e

init_globals() {
    SA_ID="8620"
    HAP_DEMO_FILE="compat_center_demo_v1.hap"
    HAP_DEMO_V2_FILE="compat_center_demo_v2.hap"
    # DEMO_BUNDLE="com.example.CompatibilityConfig"
    DEMO_BUNDLE="jv.test.myapplication"
    DEMO_ABILITY="EntryAbility"
    DEVICE_SYSTEM_ROOT="system"
    ROM_CONFIG_DIR="/${DEVICE_SYSTEM_ROOT}/etc/multDeviceCenter"
    DEVICE_DATA_ROOT="data"
    DEVICE_STORAGE_ROOT="storage"
    DEVICE_DATA_DIR="/${DEVICE_DATA_ROOT}"
    DEVICE_STORAGE_DIR="/${DEVICE_STORAGE_ROOT}"
    SERVICE_BASE="/${DEVICE_DATA_ROOT}/service/el1/public"
    CLOUD_CONFIG_DIR="${SERVICE_BASE}/update/param_service/install/system/etc/multDeviceCenter"
    SAVED_CONFIG_DIR="${SERVICE_BASE}/multidevicecompatibility/compatibility_config_center"

    DB_PARENT_DIR="${SERVICE_BASE}/database"
    DEMO_APP_BASE="/${DEVICE_DATA_ROOT}/app"
    DB_DIR="${DB_PARENT_DIR}/compatibility_config_center/rdb"
    DB_FILE="compatibility_config.db"
    DB_PATH="${DB_DIR}/${DB_FILE}"
    TABLE_PROCESSED_CONFIG="t_processed_config"
    TABLE_RAW_SYSTEM_CONFIG="t_raw_system_config"
    TABLE_APP_VERSION="t_app_version"
    ROM_PATH="${ROM_CONFIG_DIR}/version.txt"
    CLOUD_PATH="${CLOUD_CONFIG_DIR}/version.txt"
    SAVED_PATH="${SAVED_CONFIG_DIR}/version.txt"

    # Signed cloud-push parameter bundle (fixed version=1.10.26.124, verified by device)
    CLOUD_PARAM_DIR="${SCRIPT_DIR}/cloud_param"
    CLOUD_PARAM_FILES=(
        version.txt
        config_meta.json
        fold_status.json
        forcesplit_applist.json
        keyboardmouse_applist.json
        MANIFEST.MF
        CERT.SF
        CERT.ENC
    )

    BACKUP_ROOT="./backup_orig"
    BACKUP_DIRS=(
        "${ROM_CONFIG_DIR}"
        "${CLOUD_CONFIG_DIR}"
        "${SAVED_CONFIG_DIR}"
        "${DB_DIR}"
    )
    PASS_COUNT=0
    FAIL_COUNT=0
    SKIP_COUNT=0
    MAIN_PASS_COUNT=0
    MAIN_FAIL_COUNT=0
    MAIN_SKIP_COUNT=0
    MAIN_PASS_LIST=""
    MAIN_FAIL_LIST=""
    MAIN_SKIP_LIST=""
    CASE_SUMMARY_FILE="./case_summary.txt"
    DEBUG_MODE=false
    RUN_ONLY=""
    RUN_PHASE=""
    REPEAT_COUNT=1
    HAS_HAP_DEMO=true
    HAS_HAP_DEMO_V2=true
    SKIP_PHASE3=false
    WAIT_SHUTDOWN_MAX_ROUNDS=60
    WAIT_ONLINE_MAX_ROUNDS=60
    CLIENT_PURE_READER_BUNDLE="jv.test.clientPureReader"
    READ_REPORT_PATHS=(
        "${DEMO_APP_BASE}/el2/100/${CLIENT_PURE_READER_BUNDLE}/files/read_report.json"
        "${DEMO_APP_BASE}/el2/100/${CLIENT_PURE_READER_BUNDLE}/entry/files/read_report.json"
        "${DEMO_APP_BASE}/el2/100/base/${CLIENT_PURE_READER_BUNDLE}/haps/entry/files/read_report.json"
        "${DEMO_APP_BASE}/el2/0/${CLIENT_PURE_READER_BUNDLE}/files/read_report.json"
        "${DEMO_APP_BASE}/el1/100/${CLIENT_PURE_READER_BUNDLE}/files/read_report.json"
    )
    FAULTLOG_DIR="${DEVICE_DATA_DIR}/log/faultlog/faultlogger"
    FAULTLOG_DEBUG_DIR="${DEVICE_DATA_DIR}/log/faultlog/debug"
}
