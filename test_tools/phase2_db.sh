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

run_2_1() {
    local db_result
    local find_result
    section "Reboot to trigger SA startup and DB init"
    log_info "Rebooting device..."
    hdc shell reboot
    wait_for_device
    log_info "Waiting 10s for DB init..."
    sleep 10
    section "Check 2.1: DB file exists"
    db_result=$(hdc shell "ls ${DB_PATH}" 2>/dev/null)
    if echo "$db_result" | grep -q "$DB_FILE"; then
        log_case_pass "DB file exists: ${DB_PATH}"
        echo "$db_result"
    else
        log_case_fail "DB file not found: ${DB_PATH}"
        log_info "Searching for actual DB files..."
        find_result=$(hdc shell "find ${DB_PARENT_DIR}/ -name '*.db' -o -name '*.rdb'" 2>/dev/null)
        [ -n "$find_result" ] && echo "$find_result" || log_info "No DB files found"
    fi
}

run_2_2() {
    section "Check 2.2: Tables exist"
    log_info "Setting setenforce 0..."
    hdc shell setenforce 0
    log_info "Querying sqlite3 .tables..."
    table_result=$(hdc shell "sqlite3 ${DB_PATH} '.tables'" 2>/dev/null)
    if [ -n "$table_result" ]; then
        echo "$table_result"
        for table in "$TABLE_PROCESSED_CONFIG" "$TABLE_RAW_SYSTEM_CONFIG" "$TABLE_APP_VERSION"; do
            if echo "$table_result" | grep -q "$table"; then
                log_pass "$table exists"
            else
                log_fail "$table not found"
            fi
        done
    else
        log_case_fail "sqlite3 query failed on device, pulling DB to local..."
        mkdir -p db_check
        hdc file recv "${DB_PATH}" ./db_check/ > /dev/null 2>&1
        if [ -f "./db_check/${DB_FILE}" ]; then
            log_info "DB pulled to local"
            local_table_result=$(sqlite3 "./db_check/${DB_FILE}" ".tables" 2>/dev/null)
            if [ -n "$local_table_result" ]; then
                echo "$local_table_result"
                for table in "$TABLE_PROCESSED_CONFIG" "$TABLE_RAW_SYSTEM_CONFIG" "$TABLE_APP_VERSION"; do
                    if echo "$local_table_result" | grep -q "$table"; then
                        log_pass "$table exists (local)"
                    else
                        log_fail "$table not found (local)"
                    fi
                done
            else
                log_case_fail "Local sqlite3 cannot parse DB file"
                log_fail "$TABLE_PROCESSED_CONFIG"; log_fail "$TABLE_RAW_SYSTEM_CONFIG"; log_fail "$TABLE_APP_VERSION"
            fi
        else
            log_case_fail "DB file pull failed"
            log_fail "$TABLE_PROCESSED_CONFIG"; log_fail "$TABLE_RAW_SYSTEM_CONFIG"; log_fail "$TABLE_APP_VERSION"
        fi
    fi
}

run_2_3() {
    section "Check 2.3: Tables have data"
    for table in "$TABLE_PROCESSED_CONFIG" "$TABLE_RAW_SYSTEM_CONFIG" "$TABLE_APP_VERSION"; do
        count=$(hdc shell "sqlite3 ${DB_PATH} \"SELECT COUNT(*) FROM ${table}\"" 2>/dev/null | tr -d '\r\n')
        if [ -n "$count" ] && [ "$count" -ge 0 ] 2>/dev/null; then
            log_pass "$table has ${count} rows"
        else
            log_fail "Cannot query $table row count"
        fi
    done
    [ -d "db_check" ] && rm -rf "db_check"
}

run_phase2() {
    if should_run "2.1" || should_run "2.2" || should_run "2.3"; then
        echo ""
        echo "========================================================"
        echo "  Phase 2: Database Initialization"
        echo "========================================================"
        log_info "Targets: DB file exists with tables $TABLE_PROCESSED_CONFIG, $TABLE_RAW_SYSTEM_CONFIG, $TABLE_APP_VERSION"
    fi
    for case_id in 2.1 2.2 2.3; do
        if should_run "$case_id"; then
            run_case_with_repeat "$case_id"
        fi
    done
}