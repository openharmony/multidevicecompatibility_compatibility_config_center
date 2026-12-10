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

usage() {
    echo "Usage: $0 [OPTIONS]"
    echo ""
    echo "Options:"
    echo "  --only <ID>      Run only the specified test case (e.g. 1.1, 2.3, 3.6.2)"
    echo "  --repeat <N>     Repeat the --only test case N times (default: 1)"
    echo "  --phase <N>      Run only the specified phase (1, 2, 3, or 4)"
    echo "  --restore        Restore backup to device and exit (used after interrupted run)"
    echo "  --restore-first  Restore from firstBackup snapshot to device and exit"
    echo "  --list           List all available test cases"
    echo "  --help           Show this help message"
    echo ""
    echo "Phase IDs: 1 (SA 8620), 2 (DB Init), 3 (Compat Center), 4 (HAP Stress)"
    exit 0
}

should_run() {
    local id="$1"
    local phase="${id%%.*}"
    if [ -n "$RUN_ONLY" ]; then
        [ "$RUN_ONLY" = "$id" ] && return 0 || return 1
    fi
    if [ -n "$RUN_PHASE" ]; then
        [ "$RUN_PHASE" = "$phase" ] && return 0 || return 1
    fi
    return 0
}

log_info()  { echo "  [INFO]  $1"; }
log_pass()  { echo "  [PASS]  $1"; PASS_COUNT=$((PASS_COUNT + 1)); }
log_fail()  { echo "  [FAIL]  $1"; FAIL_COUNT=$((FAIL_COUNT + 1)); }
log_skip()  { echo "  [SKIP]  $1"; SKIP_COUNT=$((SKIP_COUNT + 1)); }

log_case_pass() { echo "  [PASS]  $1"; PASS_COUNT=$((PASS_COUNT + 1)); MAIN_PASS_COUNT=$((MAIN_PASS_COUNT + 1)); MAIN_PASS_LIST="${MAIN_PASS_LIST}\n  ${MAIN_PASS_COUNT}. $1"; }
log_case_fail() { echo "  [FAIL]  $1"; FAIL_COUNT=$((FAIL_COUNT + 1)); MAIN_FAIL_COUNT=$((MAIN_FAIL_COUNT + 1)); MAIN_FAIL_LIST="${MAIN_FAIL_LIST}\n  ${MAIN_FAIL_COUNT}. $1"; }
log_case_skip() { echo "  [SKIP]  $1"; SKIP_COUNT=$((SKIP_COUNT + 1)); MAIN_SKIP_COUNT=$((MAIN_SKIP_COUNT + 1)); MAIN_SKIP_LIST="${MAIN_SKIP_LIST}\n  ${MAIN_SKIP_COUNT}. $1"; }

section() { echo ""; echo "--- $1 ---"; echo ""; }

run_case_with_repeat() {
    local case_id="$1"
    local round_pass=0
    local round_fail=0
    local i=1
    while [ $i -le $REPEAT_COUNT ]; do
        local fail_before=$FAIL_COUNT
        [ $REPEAT_COUNT -gt 1 ] && echo "" && log_info "=== Round $i/$REPEAT_COUNT for case $case_id ==="
        dispatch_case "$case_id"
        local fail_after=$FAIL_COUNT
        if [ $fail_after -eq $fail_before ]; then
            round_pass=$((round_pass + 1))
        else
            round_fail=$((round_fail + 1))
        fi
        i=$((i + 1))
    done
    local overall="PASS"
    [ $round_fail -gt 0 ] && overall="FAIL"
    echo "  ${case_id}: ${overall} (repeat: ${round_pass} passed, ${round_fail} failed out of ${REPEAT_COUNT})" >> "$CASE_SUMMARY_FILE"
}

dispatch_case() {
    local id="$1"
    case "$id" in
        1.1)    run_1_1 ;;
        1.2)    run_1_2 ;;
        1.3)    run_1_3 ;;
        1.4)    run_1_4 ;;
        2.1)    run_2_1 ;;
        2.2)    run_2_2 ;;
        2.3)    run_2_3 ;;
        2.4)    run_2_4 ;;
        2.5)    run_2_5 ;;
        2.6)    run_2_6 ;;
        2.7)    run_2_7 ;;
        3.1)    run_3_1 ;;
        3.2)    run_3_2 ;;
        3.3)    run_3_3 ;;
        3.4)    run_3_4 ;;
        3.5)    run_3_5 ;;
        3.6.1)  run_3_6_1 ;;
        3.6.2)  run_3_6_2 ;;
        3.6.3)  run_3_6_3 ;;
        3.6.4)  run_3_6_4 ;;
        3.6.5)  run_3_6_5 ;;
        3.6.6)  run_3_6_6 ;;
        3.6.7)  run_3_6_7 ;;
        3.6.8)  run_3_6_8 ;;
        3.7)    run_3_7 ;;
        4.1)    run_4_1 ;;
        *)      log_fail "Unknown case ID: $id" ;;
    esac
}