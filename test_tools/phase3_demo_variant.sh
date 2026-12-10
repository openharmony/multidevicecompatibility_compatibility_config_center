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

install_3_7_client() {
    local hap_file="$1"
    log_info "Installing ${CLIENT_PURE_READER_BUNDLE}..."
    if [ -f "$hap_file" ]; then
        hdc install "$(get_hap_path "$hap_file")" 2>/dev/null || true
    else
        log_case_fail "HAP file not found: $hap_file"
        return 1
    fi
    log_info "Waiting 5s for app to settle..."
    sleep 5

    log_info "Verifying ${CLIENT_PURE_READER_BUNDLE} is installed..."
    local client_dump
    client_dump=$(hdc shell "bm dump -n ${CLIENT_PURE_READER_BUNDLE}" 2>/dev/null | tr -d '\r' | head -1)
    if echo "$client_dump" | grep -q -i "failed"; then
        log_case_fail "Test 3.7: App ${CLIENT_PURE_READER_BUNDLE} not found after install"
        return 1
    fi
    log_info "App verified: ${CLIENT_PURE_READER_BUNDLE}"
    return 0
}

compare_read_report() {
    local compare_script_native="$1"
    local expected_json_native="$2"
    local read_report_native="$3"
    local compare_key="$4"
    log_info "Comparing read_report.json with expectedValues.json (${compare_key})..."
    python "$compare_script_native" "$expected_json_native" "$read_report_native" "$compare_key"
    if [ $? -eq 0 ]; then
        log_case_pass "Test 3.7: read_report.json content matches expected values (${compare_key})"
    else
        log_case_fail "Test 3.7: read_report.json content does not match expected values (${compare_key})"
    fi
}

run_3_7_variant() {
    local variant_hap="$1"
    local variant_name="$2"
    local mode="$3"
    local compare_script_native="$4"
    local expected_json_native="$5"
    local read_report_native="$6"
    local read_report_local="$7"

    log_info "--- Testing ${variant_name} variant ---"
    log_info "Reinstalling with ${variant_name} variant..."
    install_hap "$variant_hap" "jv.test.myapplication" "Test 3.7" "$mode" || return 1

    log_info "Waiting 5s for app to settle..."
    sleep 5

    log_info "Starting jv.test.clientPureReader..."
    hdc shell aa start -a EntryAbility -b jv.test.clientPureReader 2>/dev/null || true
    sleep 3

    log_info "Searching for read_report.json after ${variant_name} reinstall..."
    find_and_pull_read_report "$read_report_local" "Test 3.7: read_report.json not found after ${variant_name} reinstall" || return 1

    compare_read_report "$compare_script_native" "$expected_json_native" "$read_report_native" "$variant_name"
    return 0
}
