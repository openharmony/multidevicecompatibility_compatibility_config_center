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

run_2_4() {
    local db_before_file="./db_before.txt"
    local db_after_file="./db_after.txt"
    local db_local_dir="./db_check_temp"
    local diff_result

    section "Test 2.4: Database corruption and recovery"
    # TODO 审视一下这里
    hdc shell rm "${SAVED_PATH}"

    log_info "Rebooting device..."
    hdc shell reboot
    wait_for_device

    log_info "Pulling database directory to local..."
    [ -d "$db_local_dir" ] && rm -rf "$db_local_dir"
    mkdir -p "$db_local_dir"
    hdc file recv "${DB_DIR}/" "$db_local_dir/" > /dev/null 2>&1

    log_info "Exporting database before corruption (using local sqlite3)..."
    log_info "Waiting for compatibility_config_center process to exit..."
    while true; do
        local proc_check
        proc_check=$(hdc shell 'ps -ef | grep compatibility_config_center' 2>/dev/null | grep -v grep | tr -d '\r')
        if [ -z "$proc_check" ]; then
            log_info "Process exited, proceeding..."
            break
        fi
        log_info "Process still running, waiting..."
        sleep 5
    done

    export_db_to_file "$db_local_dir/rdb/${DB_FILE}" "$db_before_file"
    log_info "DB export saved to $db_before_file"

    local corrupt_verified=false
    while [ "$corrupt_verified" = false ]; do
        log_info "Corrupting database at offset 2048..."
        hdc shell "dd if=/dev/urandom of=${DB_PATH} bs=1 seek=2048 count=10000 conv=notrunc"

        log_info "Checking and corrupting WAL file if exists..."
        hdc shell "test -f ${DB_PATH}-wal && dd if=/dev/urandom of=${DB_PATH}-wal bs=1 seek=2048 count=10000 conv=notrunc" 2>/dev/null || true

        log_info "Pulling corrupted database directory to local for verification..."
        hdc file recv "${DB_DIR}/" "$db_local_dir/" > /dev/null 2>&1
        log_info "Verifying corruption with local sqlite3..."

        local corrupt_check
        corrupt_check=$(sqlite3 "$db_local_dir/rdb/${DB_FILE}" '.tables' 2>&1)
        if echo "$corrupt_check" | grep -q -i "Error\|invalid\|malformed\|cannot\|unable"; then
            log_info "Corruption verified: local sqlite3 reports error"
            log_info "Error message: $corrupt_check"
            corrupt_verified=true
        else
            log_info "SQLite3 still reports tables, re-corrupting..."
            sleep 2
        fi
    done

    log_info "Rebooting device for recovery..."
    hdc shell reboot
    wait_for_device

    log_info "Pulling database directory after recovery..."
    hdc file recv "${DB_DIR}/" "$db_local_dir/" > /dev/null 2>&1

    log_info "Exporting database after recovery (using local sqlite3)..."
    export_db_to_file "$db_local_dir/rdb/${DB_FILE}" "$db_after_file"
    log_info "DB export saved to $db_after_file"

    log_info "Comparing database contents..."
    local sorted_before sorted_after
    sorted_before=$(sort "$db_before_file" 2>/dev/null) # It's a quick workaround. Considering the three tables have different column configurations,  this is currently used as a simplified solution
    sorted_after=$(sort "$db_after_file" 2>/dev/null)

    if [ "$sorted_before" = "$sorted_after" ]; then
        log_case_pass "Test 2.4: Database recovery successful - data matches"
    else
        log_case_fail "Test 2.4: Database recovery - data mismatch"
        diff_result=$(diff "$db_before_file" "$db_after_file" 2>/dev/null || true)
        if [ -n "$diff_result" ]; then
            log_info "Diff:"
            echo "$diff_result" | head -20
        fi
    fi

    [ -f "$db_before_file" ] && rm -f "$db_before_file" # shell we keep these result files ？
    [ -f "$db_after_file" ] && rm -f "$db_after_file"
    [ -d "$db_local_dir" ] && rm -rf "$db_local_dir"
}
