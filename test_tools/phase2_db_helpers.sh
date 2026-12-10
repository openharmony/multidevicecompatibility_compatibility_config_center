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

export_db_to_file() {
    local db_file="$1"
    local output_file="$2"
    local tables="${3:-${TABLE_PROCESSED_CONFIG} ${TABLE_RAW_SYSTEM_CONFIG} ${TABLE_APP_VERSION}}"
    echo "" > "$output_file"
    for table in $tables; do
        echo "=== TABLE: $table ===" >> "$output_file"
        sqlite3 "$db_file" "SELECT * FROM ${table}" 2>/dev/null | tr -d '\r' >> "$output_file"
        echo "" >> "$output_file"
    done
}

recv_db_from_device() {
    local remote_dir="$1"
    local local_dir="$2"
    log_info "Pulling database directory..."
    [ -d "$local_dir" ] && rm -rf "$local_dir"
    mkdir -p "$local_dir"
    hdc file recv "${remote_dir}/" "$local_dir/" > /dev/null 2>&1

    log_info "Checking for 0-byte files that may not have been recv'd..."
    local device_files
    device_files=$(hdc shell "ls -la ${remote_dir}/" 2>/dev/null | tr -d '\r')
    echo "$device_files" | while read -r line; do
        local size fname
        size=$(echo "$line" | awk '{print $5}')
        fname=$(echo "$line" | awk '{print $9}')
        if [ "$size" = "0" ] && [ -n "$fname" ] && [ ! -f "$local_dir/$fname" ]; then
            log_info "  Creating empty file for 0-byte: $fname"
            touch "$local_dir/$fname"
        fi
    done
}

get_hap_path() {
    local hap="$1"
    local hap_windows
    hap_windows="$(cygpath -w "$hap" 2>/dev/null)"
    if [ -n "$hap_windows" ]; then
        echo "$hap_windows"
    else
        echo "$hap"
    fi
}

UNINSTALL_TEST_BUNDLES=(
    "com.sina.weibo.stage"
    "com.ctrip.harmonynext"
)

SPECIAL_TEST_BUNDLE="jv.test.myapplication"
