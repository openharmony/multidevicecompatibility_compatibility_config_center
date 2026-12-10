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

run_2_7() {
    local db_local_dir="./db_check_temp"
    local hap_dir="${SCRIPT_DIR}/stressHaps"
    local jv_hap_file="${hap_dir}/${SPECIAL_TEST_BUNDLE}.hap"
    local initial_db_file="./db_initial_correct.txt"
    local corrupt_db_file="./db_corrupt_verify.txt"
    local recovered_db_file="./db_recovered.txt"

    section "Test 2.7: App data auto-recovery after corruption"

    log_info "Installing special test app: ${SPECIAL_TEST_BUNDLE}..."
    if [ -f "$jv_hap_file" ]; then
        hdc install "$(get_hap_path "$jv_hap_file")" 2>/dev/null || true
    else
        log_case_fail "HAP file not found: $jv_hap_file"
    fi
    log_info "Waiting 5s for app to settle..."
    sleep 5

    log_info "Verifying ${SPECIAL_TEST_BUNDLE} is installed..."
    local recover_dump
    recover_dump=$(hdc shell "bm dump -n ${SPECIAL_TEST_BUNDLE}" 2>/dev/null | tr -d '\r' | head -1)
    if echo "$recover_dump" | grep -q -i "failed"; then
        log_case_fail "Test 2.7: App ${SPECIAL_TEST_BUNDLE} not found after install"
        return
    fi
    log_info "App verified: ${SPECIAL_TEST_BUNDLE}"

    log_info "Rebooting device..."
    hdc shell reboot
    wait_for_device
    log_info "Waiting 15s for app registration..."
    sleep 15

    log_info "Step 1: Pulling database and exporting initial correct version..."
    recv_db_from_device "${DB_DIR}" "$db_local_dir"
    local db_path
    db_path=$(find_db_file "$db_local_dir")
    export_db_to_file "$db_path" "$initial_db_file"
    log_info "Initial DB exported to $initial_db_file"

    corrupt_app_rows "$db_path"

    log_info "Step 4: Sending corrupted database back to device..."
    if send_db_to_device "$(dirname "$db_path")"; then
        log_info "Corrupted DB file sent successfully"
    else
        cleanup_recover_files "$db_local_dir" "$initial_db_file" "$corrupt_db_file" ""
        return
    fi

    log_info "Step 5: Verifying corruption was applied correctly..."
    [ -d "$db_local_dir" ] && rm -rf "$db_local_dir"
    mkdir -p "$db_local_dir"
    recv_db_from_device "${DB_DIR}" "$db_local_dir"
    local corrupt_db_path
    corrupt_db_path=$(find_db_file "$db_local_dir")
    export_db_to_file "$corrupt_db_path" "$corrupt_db_file"

    local corrupt_count
    corrupt_count=$(grep -c "CORRUPT" "$corrupt_db_file" 2>/dev/null | tr -d '[:space:]' || echo "0")
    log_info "Found $corrupt_count CORRUPT markers in database"

    if [ "$corrupt_count" -lt 1 ]; then
        log_case_fail "Test 2.7: Corruption verification failed - no CORRUPT markers found"
        cleanup_recover_files "$db_local_dir" "$initial_db_file" "$corrupt_db_file" ""
        return
    fi
    log_info "Corruption verified: found $corrupt_count CORRUPT markers"

    log_info "Step 6: Rebooting device..."
    hdc shell reboot
    wait_for_device
    log_info "Waiting 15s for data recovery..."
    sleep 15

    log_info "Step 7: Verifying database recovered to initial correct version..."
    [ -d "$db_local_dir" ] && rm -rf "$db_local_dir"
    mkdir -p "$db_local_dir"
    recv_db_from_device "${DB_DIR}" "$db_local_dir"
    local recovered_db_path
    recovered_db_path=$(find_db_file "$db_local_dir")
    export_db_to_file "$recovered_db_path" "$recovered_db_file"

    local recovered_count
    recovered_count=$(grep -c "CORRUPT" "$recovered_db_file" 2>/dev/null | tr -d '[:space:]' || echo "0")
    log_info "Found $recovered_count CORRUPT markers after reboot"

    if [ "$recovered_count" -gt 0 ]; then
        log_case_fail "Test 2.7: Data recovery failed - CORRUPT markers still present after reboot"
        cleanup_recover_files "$db_local_dir" "$initial_db_file" "$corrupt_db_file" "$recovered_db_file"
        return
    fi

    local initial_sorted recovered_sorted
    initial_sorted=$(sort "$initial_db_file" 2>/dev/null)
    recovered_sorted=$(sort "$recovered_db_file" 2>/dev/null)

    if [ "$initial_sorted" = "$recovered_sorted" ]; then
        log_case_pass "Test 2.7: App data recovered successfully after reboot"
    else
        log_case_fail "Test 2.7: Recovered data does not match initial correct version"
        log_info "Diff between initial and recovered:"
        diff <(echo "$initial_sorted") <(echo "$recovered_sorted") | head -20 || true
    fi

    cleanup_recover_files "$db_local_dir" "$initial_db_file" "$corrupt_db_file" "$recovered_db_file"
}
