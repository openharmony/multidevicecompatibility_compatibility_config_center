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

find_db_file() {
    local dir="$1"
    local db_path
    db_path=$(find "$dir" -name "${DB_FILE}" -type f 2>/dev/null | head -1)
    if [ -z "$db_path" ] || [ ! -f "$db_path" ]; then
        db_path="$dir/${DB_FILE}"
    fi
    echo "$db_path"
}

cleanup_recover_files() {
    local db_local_dir="$1"
    local initial_db_file="$2"
    local corrupt_db_file="$3"
    local recovered_db_file="$4"
    [ -f "$initial_db_file" ] && rm -f "$initial_db_file"
    [ -f "$corrupt_db_file" ] && rm -f "$corrupt_db_file"
    [ -f "$recovered_db_file" ] && rm -f "$recovered_db_file"
    [ -d "$db_local_dir" ] && rm -rf "$db_local_dir"
}

corrupt_app_rows() {
    local db_path="$1"
    log_info "Step 2: Corrupting t_processed_config data for ${SPECIAL_TEST_BUNDLE}..."
    log_info "Columns: is_app_space_visible, key_name, value"

    log_info "Updating existing rows to corrupt values..."
    sqlite3 "$db_path" "UPDATE ${TABLE_PROCESSED_CONFIG} SET is_app_space_visible=999, key_name='CORRUPT_KEY', value='CORRUPT_VALUE' WHERE bundle_name='${SPECIAL_TEST_BUNDLE}'" 2>/dev/null || true

    log_info "Inserting 4 additional corrupt rows..."
    sqlite3 "$db_path" "INSERT INTO ${TABLE_PROCESSED_CONFIG} (bundle_name, is_app_space_visible, key_name, value) VALUES ('${SPECIAL_TEST_BUNDLE}', 111, 'CORRUPT_KEY_1', 'CORRUPT_VALUE_1')" 2>/dev/null || true
    sqlite3 "$db_path" "INSERT INTO ${TABLE_PROCESSED_CONFIG} (bundle_name, is_app_space_visible, key_name, value) VALUES ('${SPECIAL_TEST_BUNDLE}', 222, 'CORRUPT_KEY_2', 'CORRUPT_VALUE_2')" 2>/dev/null || true
    sqlite3 "$db_path" "INSERT INTO ${TABLE_PROCESSED_CONFIG} (bundle_name, is_app_space_visible, key_name, value) VALUES ('${SPECIAL_TEST_BUNDLE}', 333, 'CORRUPT_KEY_3', 'CORRUPT_VALUE_3')" 2>/dev/null || true
    sqlite3 "$db_path" "INSERT INTO ${TABLE_PROCESSED_CONFIG} (bundle_name, is_app_space_visible, key_name, value) VALUES ('${SPECIAL_TEST_BUNDLE}', 444, 'CORRUPT_KEY_4', 'CORRUPT_VALUE_4')" 2>/dev/null || true

    log_info "Step 3: Corrupting t_app_version data for ${SPECIAL_TEST_BUNDLE}..."
    log_info "Columns: version_code, has_profile_override"

    log_info "Updating existing rows to corrupt values..."
    sqlite3 "$db_path" "UPDATE ${TABLE_APP_VERSION} SET version_code=99999, has_profile_override=0 WHERE bundle_name='${SPECIAL_TEST_BUNDLE}'" 2>/dev/null || true
}
