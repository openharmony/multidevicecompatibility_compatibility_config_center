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

run_2_5() {
    local db_after_file="./db_after_uninstall.txt"
    local db_local_dir="./db_check_temp"
    local hap_dir="${SCRIPT_DIR}/stressHaps"

    section "Test 2.5: App uninstall cleanup verification"

    log_info "Installing test apps..."
    for bundle in "${UNINSTALL_TEST_BUNDLES[@]}"; do
        local hap_file="${hap_dir}/${bundle}.hap"
        if [ -f "$hap_file" ]; then
            hdc install "$(get_hap_path "$hap_file")" 2>/dev/null || true
        else
            log_info "HAP file not found: $hap_file"
        fi
    done

    log_info "Verifying apps are installed..."
    local all_installed=true
    for bundle in "${UNINSTALL_TEST_BUNDLES[@]}"; do
        local install_dump
        install_dump=$(hdc shell "bm dump -n $bundle" 2>/dev/null | tr -d '\r' | head -1)
        if echo "$install_dump" | grep -q -i "failed"; then
            log_info "App not found: $bundle"
            all_installed=false
        else
            log_info "App verified: $bundle"
        fi
    done
    if [ "$all_installed" = false ]; then
        log_case_fail "Error: Some apps may not be installed, failed..."
    fi

    log_info "Pulling database to verify app data was recorded..."
    [ -d "$db_local_dir" ] && rm -rf "$db_local_dir"
    mkdir -p "$db_local_dir"
    hdc file recv "${DB_DIR}/" "$db_local_dir/" > /dev/null 2>&1

    local db_verify_file="./db_verify_install.txt"
    export_db_to_file "$db_local_dir/rdb/${DB_FILE}" "$db_verify_file" "${TABLE_PROCESSED_CONFIG} ${TABLE_APP_VERSION}"

    local found_count=0
    for bundle in "${UNINSTALL_TEST_BUNDLES[@]}"; do
        if grep -q "$bundle" "$db_verify_file" 2>/dev/null; then
            log_info "DB contains app data: $bundle"
            found_count=$((found_count + 1))
        else
            log_info "DB missing app data: $bundle"
        fi
    done

    [ -f "$db_verify_file" ] && rm -f "$db_verify_file"

    if [ $found_count -ne ${#UNINSTALL_TEST_BUNDLES[@]} ]; then
        log_case_fail "Test 2.5: App data not found in database after install"
        [ -f "$db_after_file" ] && rm -f "$db_after_file"
        [ -d "$db_local_dir" ] && rm -rf "$db_local_dir"
        return
    fi

    # TODO 审视一下这里
    hdc shell rm "${SAVED_PATH}"

    log_info "Rebooting device..."
    hdc shell reboot
    wait_for_device
    log_info "Waiting 15s for app registration..."
    sleep 15

    log_info "Uninstalling test apps..."
    for bundle in "${UNINSTALL_TEST_BUNDLES[@]}"; do
        hdc uninstall "$bundle" 2>/dev/null || true
    done

    log_info "Rebooting device..."
    hdc shell reboot
    wait_for_device
    log_info "Waiting 15s for cleanup..."
    sleep 15

    log_info "Pulling database directory..."
    [ -d "$db_local_dir" ] && rm -rf "$db_local_dir"
    mkdir -p "$db_local_dir"
    recv_db_from_device "${DB_DIR}" "$db_local_dir"

    log_info "Exporting database (using local sqlite3)..."
    export_db_to_file "$db_local_dir/rdb/${DB_FILE}" "$db_after_file" "${TABLE_PROCESSED_CONFIG} ${TABLE_APP_VERSION}"
    log_info "DB export saved to $db_after_file"

    log_info "Verifying uninstalled app data is cleaned up..."
    local found_bundles=""
    for bundle in "${UNINSTALL_TEST_BUNDLES[@]}"; do
        if grep -q "$bundle" "$db_after_file" 2>/dev/null; then
            found_bundles="${found_bundles} ${bundle}"
        fi
    done

    if [ -z "$found_bundles" ]; then
        log_case_pass "Test 2.5: Uninstalled app data properly cleaned up"
    else
        log_case_fail "Test 2.5: Found uninstalled app data in DB:${found_bundles}"
    fi

    [ -f "$db_after_file" ] && rm -f "$db_after_file"
    [ -d "$db_local_dir" ] && rm -rf "$db_local_dir"
}
