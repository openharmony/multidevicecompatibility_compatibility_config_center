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

find_and_pull_read_report() {
    local read_report_local="$1"
    local error_msg="${2:-read_report.json not found in any expected path}"
    local found_report=false
    local report_path=""

    for path in "${READ_REPORT_PATHS[@]}"; do
        local check_result
        check_result=$(hdc shell "ls -la '$path'" 2>&1 | tr -d '\r')
        if echo "$check_result" | grep -q "No such file"; then
            continue
        fi
        local filename=$(basename "$path")
        if echo "$check_result" | grep -q "$filename"; then
            hdc file recv "$path" "$read_report_local" 2>/dev/null
            if [ -f "$read_report_local" ]; then
                found_report=true
                report_path="$path"
                log_info "Found read_report.json at: $path"
                break
            fi
        fi
    done

    if [ "$found_report" = false ]; then
        log_case_fail "$error_msg"
        return 1
    fi
    return 0
}

capture_faultlog_state() {
    local output_var="$1"
    local crash_files
    crash_files=$(hdc shell "find $FAULTLOG_DIR $FAULTLOG_DEBUG_DIR -type f \( -name '*.date' -o -name '*.txt' -o -name '*.log' \) 2>/dev/null" | tr -d '\r')
    if [ -n "$crash_files" ]; then
        eval "$output_var=\"$crash_files\""
    else
        eval "$output_var=\"\""
    fi
}

check_faultlog_new_crashes() {
    local pre_crash_files="$1"
    local test_name="${2:-}"
    local crash_found=false
    local new_crashes=()

    local post_crash_files
    post_crash_files=$(hdc shell "find $FAULTLOG_DIR $FAULTLOG_DEBUG_DIR -type f \( -name '*.date' -o -name '*.txt' -o -name '*.log' \) 2>/dev/null" | tr -d '\r')

    if [ -n "$post_crash_files" ]; then
        while IFS= read -r file; do
            local filename=$(basename "$file" | tr -d '\r\n ')
            if [ -n "$filename" ]; then
                if echo "$pre_crash_files" | grep -q "$filename"; then
                    continue
                fi
                new_crashes+=("$filename")
                crash_found=true
            fi
        done <<< "$post_crash_files"
    fi

    if [ "$crash_found" = true ]; then
        if [ -n "$test_name" ]; then
            log_case_fail "$test_name: Found ${#new_crashes[@]} new crash report(s):"
        else
            log_case_fail "Found ${#new_crashes[@]} new crash report(s):"
        fi
        for crash in "${new_crashes[@]}"; do
            log_info "  - $crash"
        done
        return 1
    fi
    return 0
}
