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

run_2_6() {
    local db_local_dir="./db_check_temp"
    local hap_dir="${SCRIPT_DIR}/stressHaps"
    local jv_hap_file="${hap_dir}/${SPECIAL_TEST_BUNDLE}.hap"

    section "Test 2.6: Auto-patch App data upon loss"

    log_info "Installing special test app: ${SPECIAL_TEST_BUNDLE}..."
    if [ -f "$jv_hap_file" ]; then
        hdc install "$(get_hap_path "$jv_hap_file")" 2>/dev/null || true
    else
        log_case_fail "HAP file not found: $jv_hap_file"
    fi
    log_info "Waiting 5s for app to settle..."
    sleep 5

    log_info "Backing up and deleting ${SPECIAL_TEST_BUNDLE} data from DB tables..."
    recv_db_from_device "${DB_DIR}" "$db_local_dir"

    local db_backup="${db_local_dir}/rdb/${DB_FILE}.bak"
    cp "$db_local_dir/rdb/${DB_FILE}" "$db_backup"

    local jv_before_file="./jv_before.txt"
    sqlite3 "$db_local_dir/rdb/${DB_FILE}" "SELECT * FROM ${TABLE_APP_VERSION} WHERE bundle_name='${SPECIAL_TEST_BUNDLE}'" > "$jv_before_file" 2>/dev/null || true
    sqlite3 "$db_local_dir/rdb/${DB_FILE}" "SELECT * FROM ${TABLE_PROCESSED_CONFIG} WHERE bundle_name='${SPECIAL_TEST_BUNDLE}'" >> "$jv_before_file" 2>/dev/null || true

    log_info "Deleting ${SPECIAL_TEST_BUNDLE} rows from t_app_version..."
    sqlite3 "$db_local_dir/rdb/${DB_FILE}" "DELETE FROM ${TABLE_APP_VERSION} WHERE bundle_name='${SPECIAL_TEST_BUNDLE}'" 2>/dev/null || true
    log_info "Deleting ${SPECIAL_TEST_BUNDLE} rows from t_processed_config..."
    sqlite3 "$db_local_dir/rdb/${DB_FILE}" "DELETE FROM ${TABLE_PROCESSED_CONFIG} WHERE bundle_name='${SPECIAL_TEST_BUNDLE}'" 2>/dev/null || true

    if send_db_to_device "$db_local_dir/rdb"; then
        log_info "DB file sent successfully"
    else
        [ -f "$jv_before_file" ] && rm -f "$jv_before_file"
        [ -d "$db_local_dir" ] && rm -rf "$db_local_dir"
        return
    fi

    local db_after_delete_file="./db_after_delete.txt"
    export_db_to_file "$db_local_dir/rdb/${DB_FILE}" "$db_after_delete_file"

    if grep -q "$SPECIAL_TEST_BUNDLE" "$db_after_delete_file" 2>/dev/null; then
        log_case_fail "Test 2.6: ${SPECIAL_TEST_BUNDLE} data still found after deletion"
        [ -f "$jv_before_file" ] && rm -f "$jv_before_file"
        [ -f "$db_after_delete_file" ] && rm -f "$db_after_delete_file"
        [ -d "$db_local_dir" ] && rm -rf "$db_local_dir"
        return
    fi
    log_info "Verified: ${SPECIAL_TEST_BUNDLE} data removed from DB"
    [ -f "$db_after_delete_file" ] && rm -f "$db_after_delete_file"

    log_info "Rebooting device..."
    hdc shell reboot
    wait_for_device
    log_info "Waiting 15s for app registration..."
    sleep 15

    log_info "Verifying ${SPECIAL_TEST_BUNDLE} data recovered after reboot..."
    [ -d "$db_local_dir" ] && rm -rf "$db_local_dir"
    mkdir -p "$db_local_dir"
    recv_db_from_device "${DB_DIR}" "$db_local_dir"

    local jv_after_file="./jv_after.txt"
    sqlite3 "$db_local_dir/rdb/${DB_FILE}" "SELECT * FROM ${TABLE_APP_VERSION} WHERE bundle_name='${SPECIAL_TEST_BUNDLE}'" > "$jv_after_file" 2>/dev/null || true
    sqlite3 "$db_local_dir/rdb/${DB_FILE}" "SELECT * FROM ${TABLE_PROCESSED_CONFIG} WHERE bundle_name='${SPECIAL_TEST_BUNDLE}'" >> "$jv_after_file" 2>/dev/null || true

    local jv_before_sorted jv_after_sorted
    jv_before_sorted=$(sort "$jv_before_file" 2>/dev/null)
    jv_after_sorted=$(sort "$jv_after_file" 2>/dev/null)

    if [ "$jv_before_sorted" = "$jv_after_sorted" ]; then
        log_case_pass "Test 2.6: ${SPECIAL_TEST_BUNDLE} data recovered successfully after reboot"
    else
        log_case_fail "Test 2.6: ${SPECIAL_TEST_BUNDLE} data mismatch after recovery"
        [ -f "$jv_before_file" ] && rm -f "$jv_before_file"
        [ -f "$jv_after_file" ] && rm -f "$jv_after_file"
        [ -d "$db_local_dir" ] && rm -rf "$db_local_dir"
        return
    fi

    [ -f "$jv_before_file" ] && rm -f "$jv_before_file"
    [ -f "$jv_after_file" ] && rm -f "$jv_after_file"
    [ -d "$db_local_dir" ] && rm -rf "$db_local_dir"
}
