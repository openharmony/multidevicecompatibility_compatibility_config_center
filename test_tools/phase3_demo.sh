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

run_demo_validation() {
    local hap_file="$1"
    local test_id="$2"
    local hap_flag="$3"
    if [ "$hap_flag" = true ]; then
        log_info "Installing $hap_file..."
        hdc install "$hap_file"
        sleep 3
        log_info "Starting demo app..."
        hdc shell aa start -a "$DEMO_ABILITY" -b "$DEMO_BUNDLE"
        log_info "Waiting for demo test to complete (max 60s)..."
        sleep 8
        REPORT_CONTENT=""
        DEMO_DONE=false
        for i in $(seq 1 15); do
            for path in \
                "${DEMO_APP_BASE}/el2/100/${DEMO_BUNDLE}/files/test_report.json" \
                "${DEMO_APP_BASE}/el2/100/${DEMO_BUNDLE}/entry/files/test_report.json" \
                "${DEMO_APP_BASE}/el2/100/base/${DEMO_BUNDLE}/haps/entry/files/test_report.json" \
                "${DEMO_APP_BASE}/el2/0/${DEMO_BUNDLE}/files/test_report.json" \
                "${DEMO_APP_BASE}/el1/100/${DEMO_BUNDLE}/files/test_report.json"; do
                content=$(hdc shell cat "$path" 2>/dev/null | tr -d '\r\n')
                if [ -n "$content" ] && echo "$content" | grep -q "allPassed"; then
                    REPORT_CONTENT="$content"
                    DEMO_DONE=true
                    log_info "Found test report at: $path"
                    break 2
                fi
            done
            found=$(hdc shell find "${DEMO_APP_BASE}/" -name test_report.json 2>/dev/null | tr -d '\r')
            if [ -n "$found" ]; then
                for f in $found; do
                    f_clean=$(echo "$f" | tr -d '\r\n ')
                    content=$(hdc shell cat "$f_clean" 2>/dev/null | tr -d '\r\n')
                    if [ -n "$content" ] && echo "$content" | grep -q "allPassed"; then
                        REPORT_CONTENT="$content"
                        DEMO_DONE=true
                        log_info "Found test report at: $f_clean"
                        break 2
                    fi
                done
            fi
            sleep 3
        done
        if [ "$DEMO_DONE" = false ]; then
            log_case_fail "Demo test ($hap_file): timed out, test_report.json not found"
            return
        fi
        mkdir -p demo_report
        echo "$REPORT_CONTENT" > ./demo_report/test_report.json
        total=$(python -c "import json; d=json.load(open('./demo_report/test_report.json')); print(d.get('total','0'))" 2>/dev/null)
        passed=$(python -c "import json; d=json.load(open('./demo_report/test_report.json')); print(d.get('passed','0'))" 2>/dev/null)
        failed=$(python -c "import json; d=json.load(open('./demo_report/test_report.json')); print(d.get('failed','0'))" 2>/dev/null)
        all_passed=$(python -c "import json; d=json.load(open('./demo_report/test_report.json')); print(d.get('allPassed','false'))" 2>/dev/null)
        results=$(python -c "import json; d=json.load(open('./demo_report/test_report.json')); print(d.get('results',''))" 2>/dev/null)
        echo ""
        echo "========================================================"
        echo "           Demo HAP Test Report ($hap_file)"
        echo "========================================================"
        if [ -n "$results" ]; then
            echo "$results" | tr ',' '\n' | while read -r item; do
                echo "  TEST_RESULT: $item"
            done
        else
            echo "  No individual test results found"
        fi
        echo "  Total: $total, Passed: $passed, Failed: $failed"
        if [ "$all_passed" = "true" ]; then
            echo "  ALL TESTS PASSED"
        else
            echo "  ${failed} TESTS FAILED"
        fi
        echo "========================================================"
        echo ""
        if [ "$all_passed" = "true" ] && [ "$passed" -gt 0 ] 2>/dev/null; then
            log_case_pass "Demo HAP ($hap_file): all ${passed} API tests PASSED"
        else
            log_case_fail "Demo HAP ($hap_file): ${passed} passed, ${failed} failed"
        fi
        [ -d "demo_report" ] && rm -rf "demo_report"
    else
        log_case_skip "Test $test_id: $hap_file not found"
    fi
}

run_3_4() {
    section "Test 3.4: Reboot + Demo HAP v1 API-level validation"
    log_info "Rebooting device for config merge..."
    hdc shell reboot
    wait_for_device
    log_info "Waiting 10s for DB init..."
    sleep 10
    hdc shell setenforce 0
    run_demo_validation "$HAP_DEMO_FILE" "3.4" "$HAS_HAP_DEMO"
}

run_3_5() {
    section "Test 3.5: Demo HAP v2 API-level validation"
    run_demo_validation "$HAP_DEMO_V2_FILE" "3.5" "$HAS_HAP_DEMO_V2"
}