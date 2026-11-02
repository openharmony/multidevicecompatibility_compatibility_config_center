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

run_1_1() {
    local reboot_status
    section "Test 1.1: Reboot triggers BUNDLE_SCAN_FINISHED"
    log_info "Rebooting device..."
    hdc shell reboot
    wait_for_device
    reboot_status=0
    check_process; record_result "Reboot-process" $?
    check_process || reboot_status=1
    check_sa || reboot_status=1
    [ $reboot_status -eq 0 ] && log_case_pass "Test 1.1: reboot trigger passed" || log_case_fail "Test 1.1: reboot trigger failed"
}

run_1_2() {
    section "Test 1.2: SA unloaded after 90s idle"
    log_info "Waiting 90s for idle unload..."
    sleep 90
    check_unloaded "Idle-unload"
    [ $? -eq 0 ] && log_case_pass "Test 1.2: idle unload passed" || log_case_fail "Test 1.2: idle unload failed"
}

run_1_3() {
    local install_status
    if [ "$HAS_HAP_DEMO" = true ]; then
        section "Test 1.3: Install triggers PACKAGE_INSTALLATION_STARTED / PACKAGE_ADDEN"
        log_info "Installing $HAP_DEMO_FILE..."
        hdc install "$HAP_DEMO_FILE"
        install_status=0
        check_process; record_result "Install-process" $?
        check_process || install_status=1
        check_sa || install_status=1
        [ $install_status -eq 0 ] && log_case_pass "Test 1.3: install trigger passed" || log_case_fail "Test 1.3: install trigger failed"
    else
        log_skip "Test 1.3: $HAP_DEMO_FILE not found"
    fi
}

run_1_4() {
    local upgrade_status
    if [ "$HAS_HAP_DEMO_V2" = true ]; then
        section "Test 1.4: Upgrade triggers PACKAGE_CHANGED"
        log_info "Upgrade-installing $HAP_DEMO_V2_FILE..."
        hdc install "$HAP_DEMO_V2_FILE"
        upgrade_status=0
        check_process; record_result "Upgrade-process" $?
        check_process || upgrade_status=1
        check_sa || upgrade_status=1
        [ $upgrade_status -eq 0 ] && log_case_pass "Test 1.4: upgrade trigger passed" || log_case_fail "Test 1.4: upgrade trigger failed"
    else
        log_skip "Test 1.4: $HAP_DEMO_V2_FILE not found"
    fi
}

run_phase1() {
    if should_run "1.1" || should_run "1.2" || should_run "1.3" || should_run "1.4"; then
        echo ""
        echo "========================================================"
        echo "  Phase 1: SA 8620 Startup & Registration"
        echo "========================================================"
    fi
    for case_id in 1.1 1.2 1.3 1.4; do
        if should_run "$case_id"; then
            run_case_with_repeat "$case_id"
        fi
    done
}