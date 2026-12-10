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

PHASE4_SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
STRESS_HAP_DIR="${PHASE4_SCRIPT_DIR}/stressHaps"

STRESS_HAP_FILES=()
if [ -d "$STRESS_HAP_DIR" ]; then
    for hap in "$STRESS_HAP_DIR"/*.hap; do
        if [ -f "$hap" ]; then
            STRESS_HAP_FILES+=("$hap")
        fi
    done
fi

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

STRESS_CYCLE_COUNT=10

run_4_1() {
    local cycle round
    local pre_crash_files=""
    
    section "Test 4.1: HAP Install/Uninstall Stress Test"
    log_info "Will perform $STRESS_CYCLE_COUNT cycles of installing/uninstalling ${#STRESS_HAP_FILES[@]} HAPs"
    
    capture_faultlog_state pre_crash_files
    log_info "Pre-existing crash report files captured for Test 4.1"
    
    log_info "Pre-cleanup: ensuring no residual apps..."
    log_info "(Note: If uninstall fails here, it's normal - app may not exist yet)"
    for hap in "${STRESS_HAP_FILES[@]}"; do
        local bundle_name
        bundle_name=$(basename "$hap" .hap | sed 's/_[0-9]*$//')
        hdc uninstall "$bundle_name" 2>/dev/null || true
    done
    
    cycle=1
    while [ $cycle -le $STRESS_CYCLE_COUNT ]; do
        log_info "=== Cycle $cycle/$STRESS_CYCLE_COUNT ==="
        
        log_info "Installing HAPs..."
        for hap in "${STRESS_HAP_FILES[@]}"; do
            hdc install "$(get_hap_path "$hap")" 2>/dev/null || true
        done
        
        log_info "Waiting 5s for stability..."
        sleep 5
        
        log_info "Uninstalling HAPs after install..."
        for hap in "${STRESS_HAP_FILES[@]}"; do
            local bundle_name
            bundle_name=$(basename "$hap" .hap | sed 's/_[0-9]*$//')
            hdc uninstall "$bundle_name" 2>/dev/null || true
        done
        
        log_info "Waiting 3s between cycles..."
        sleep 3
        cycle=$((cycle + 1))
    done
    
    log_info "Checking for crash reports..."
    if check_faultlog_new_crashes "$pre_crash_files" "Test 4.1"; then
        log_pass "Test 4.1: HAP stress test - no crash detected"
        log_case_pass "Test 4.1: HAP install/uninstall stress passed"
    else
        log_case_fail "Test 4.1: HAP stress test - crash detected"
    fi
}

run_phase4() {
    if [ -z "$RUN_ONLY" ] && [ -z "$RUN_PHASE" ]; then
        return
    fi
    if should_run "4.1"; then
        echo ""
        echo "========================================================"
        echo "  Phase 4: HAP Install/Uninstall Stress Test"
        echo "========================================================"
    fi
    for case_id in 4.1; do
        if should_run "$case_id"; then
            run_case_with_repeat "$case_id"
        fi
    done
}
