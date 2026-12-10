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

local_to_windows_path() {
    local path="$1"
    echo "$path" | sed -E 's/^\/([a-z])\//\U\1:\//i' | sed 's/\//\\/g'
}

run_3_7() {
    local hap_file="${SCRIPT_DIR}/${CLIENT_PURE_READER_BUNDLE}.hap"
    local read_report_local="./read_report.json"
    local pre_crash_files=""

    section "Test 3.7: Verify read_report.json content matches expected values"

    capture_faultlog_state pre_crash_files
    log_info "Pre-existing crash files captured for Test 3.7"

    # TODO 审视一下这里
    hdc shell rm "${SAVED_PATH}"

    log_info "Rebooting device before test 3.7..."
    hdc shell reboot
    wait_for_device
    log_info "Waiting 10s for device to settle after reboot..."
    sleep 10

    local myapp_base_hap="${SCRIPT_DIR}/jv.test.myapplication_base.hap"
    local myapp_bundle="jv.test.myapplication"

    # ============================================================
    # Install prerequisite: com.taobao.idlefish4ohos
    # ============================================================
    local idlefish_hap="${SCRIPT_DIR}/com.taobao.idlefish4ohos.hap"
    local idlefish_bundle="com.taobao.idlefish4ohos"
    install_hap "$idlefish_hap" "$idlefish_bundle" "Test 3.7" || return

    # ============================================================
    # Section 1: Test with base variant
    # ============================================================
    log_info "--- Testing base variant ---"

    install_hap "$myapp_base_hap" "$myapp_bundle" "Test 3.7" "force_reinstall" || return

    install_3_7_client "$hap_file" || return

    log_info "Starting jv.test.clientPureReader..."
    hdc shell aa start -a EntryAbility -b jv.test.clientPureReader 2>/dev/null || true
    sleep 3

    log_info "Searching for read_report.json..."
    find_and_pull_read_report "$read_report_local" "Test 3.7: read_report.json not found in any expected path" || return

    local base_dir="${SCRIPT_DIR}/"
    local read_report_dir="$(pwd)/"

    if [[ "$MSYSTEM" == "MINGW64" ]] || [[ "$MSYSTEM" == "MSYS" ]]; then
        base_dir=$(local_to_windows_path "$base_dir")
        read_report_dir=$(local_to_windows_path "$read_report_dir")
    fi

    local compare_script_native="${base_dir}compare_json.py"
    local expected_json_native="${base_dir}expectedValues.json"
    local read_report_native="${read_report_dir}read_report.json"

    log_info "compare_script native: $compare_script_native"

    compare_read_report "$compare_script_native" "$expected_json_native" "$read_report_native" "base"

    run_3_7_variant "${SCRIPT_DIR}/jv.test.myapplication_homePage1.hap" "homePage1" "force_reinstall" \
        "$compare_script_native" "$expected_json_native" "$read_report_native" "$read_report_local" || return

    run_3_7_variant "${SCRIPT_DIR}/jv.test.myapplication_homePage2.hap" "homePage2" "force_reinstall_likeIDE" \
        "$compare_script_native" "$expected_json_native" "$read_report_native" "$read_report_local" || return

    run_3_7_variant "${SCRIPT_DIR}/jv.test.myapplication_wrongEasyGO.hap" "wrongEasyGO" "force_reinstall_likeIDE" \
        "$compare_script_native" "$expected_json_native" "$read_report_native" "$read_report_local" || return

    log_info "Checking for new crash reports in faultlog..."
    if check_faultlog_new_crashes "$pre_crash_files" "Test 3.7"; then
        log_info "No new crash detected in faultlog"
    fi

    [ -f "$read_report_local" ] && rm -f "$read_report_local"
}
