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

send_db_to_device() {
    local local_db_dir="$1"
    local db_stat db_perm db_owner db_group
    local send_temp_dir

    db_stat=$(hdc shell stat "${DB_PATH}" 2>&1 | tr -d '\r')
    log_info "Original DB stat: $db_stat"

    local stat_line
    stat_line=$(echo "$db_stat" | grep 'Uid:.*Gid:' | head -1)
    db_perm=$(echo "$stat_line" | sed -n 's/.*Access: (\([0-9]*\)\/.*/\1/p')
    db_owner=$(echo "$stat_line" | sed -n 's/.*Uid: ( *[0-9]*\/\([^)]*\)).*/\1/p')
    db_group=$(echo "$stat_line" | sed -n 's/.*Gid: ( *[0-9]*\/\([^)]*\)).*/\1/p')

    log_info "Extracted - perm: $db_perm, owner: $db_owner, group: $db_group"

    send_temp_dir="${local_db_dir}_send_temp"
    [ -n "$send_temp_dir" ] && rm -rf "$send_temp_dir" 2>/dev/null || true
    mkdir -p "$send_temp_dir"

    log_info "Copying database files to temp directory..."
    cp -r "$local_db_dir/." "$send_temp_dir/"

    log_info "Sending database files to device..."
    [ -n "${DB_DIR}" ] && hdc shell rm -rf "${DB_DIR}/*" || true
    local prev_dir
    prev_dir="$(pwd)"
    cd "$send_temp_dir" || true
    for f in * .[!.]*; do
        [ -e "$f" ] && hdc file send "$f" "${DB_DIR}/" || true
    done
    cd "$prev_dir" || true
    [ -n "$send_temp_dir" ] && rm -rf "$send_temp_dir"

    local top_level_name=$(basename "$(dirname "$local_db_dir")")
    local sent_subdir=$(basename "$send_temp_dir")

    log_info "Restoring ownership for all files in ${DB_DIR}: $db_owner:$db_group"
    hdc shell chown -R "$db_owner:$db_group" "${DB_DIR}/" || true
    log_info "Restoring permissions for all files in ${DB_DIR}: $db_perm"
    hdc shell chmod -R "$db_perm" "${DB_DIR}/" || true

    log_info "Verifying file permissions..."
    local verify_all=true
    for f in $(hdc shell "ls ${DB_DIR}/" 2>/dev/null | tr -d '\r'); do
        local verify_stat
        verify_stat=$(hdc shell "stat -c '%a %U %G' ${DB_DIR}/${f}" 2>/dev/null | tr -d '\r')
        log_info "  ${f}: $verify_stat"
        local actual_perm=$(echo "$verify_stat" | awk '{print $1}')
        local expected_perm_num=$(echo "$db_perm" | sed 's/^0*//')
        if [ "$actual_perm" != "$expected_perm_num" ]; then
            log_info "  Permission mismatch for ${f}: expected ${db_perm}, got ${actual_perm}"
            verify_all=false
        fi
    done
    if [ "$verify_all" = false ]; then
        log_case_fail "Test 2.5: File permissions mismatch after send"
        return 1
    fi
    return 0
}
