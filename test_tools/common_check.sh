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

wait_for_device() {
    local alive_result
    local round=0
    log_info "Waiting for device to shut down..."
    while true; do
        alive_result=$(hdc shell echo "alive" 2>&1)
        [[ "$alive_result" != *"alive"* ]] && { log_info "Device shut down"; break; }
        round=$((round + 1))
        if [ $round -ge $WAIT_SHUTDOWN_MAX_ROUNDS ]; then
            log_fail "Device shutdown timeout (${WAIT_SHUTDOWN_MAX_ROUNDS} rounds)"
            return 1
        fi
        sleep 2
    done
    round=0
    log_info "Waiting for device to come online..."
    while true; do
        alive_result=$(hdc shell echo "alive" 2>&1)
        [[ "$alive_result" == *"alive"* ]] && { log_info "Device online"; break; }
        round=$((round + 1))
        if [ $round -ge $WAIT_ONLINE_MAX_ROUNDS ]; then
            log_fail "Device online timeout (${WAIT_ONLINE_MAX_ROUNDS} rounds)"
            return 1
        fi
        sleep 5
    done
    log_info "Stabilizing for 30s..."
    sleep 30
    log_info "hdc target mount"
    hdc target mount
    log_info "Device ready"
}

record_result() {
    local name="$1"
    local status="$2"
    if [ "$status" -eq 0 ]; then
        log_pass "$name"
    else
        log_fail "$name"
    fi
}

check_process() {
    local proc_result
    log_info "Checking compatibility_config_center process..."
    proc_result=$(hdc shell 'ps -ef | grep compatibility' 2>/dev/null | grep -v grep)
    if echo "$proc_result" | grep -q "compatibility_config_center"; then
        log_pass "Process exists"
        echo "$proc_result"
        return 0
    else
        log_fail "Process not found"
        return 1
    fi
}

check_sa() {
    local sa_result
    log_info "Checking SA ${SA_ID}..."
    sa_result=$(hdc shell 'hidumper -ls' 2>/dev/null | grep "$SA_ID")
    if echo "$sa_result" | grep -q "$SA_ID"; then
        log_pass "SA ${SA_ID} registered"
        echo "$sa_result"
        return 0
    else
        log_fail "SA ${SA_ID} not registered"
        return 1
    fi
}

check_unloaded() {
    local label="$1"
    local unloaded_result
    local status=0
    log_info "${label}: process should not exist"
    unloaded_result=$(hdc shell 'ps -ef | grep compatibility' 2>/dev/null | grep -v grep)
    if echo "$unloaded_result" | grep -q "compatibility_config_center"; then
        log_fail "${label}: process still exists (SA not unloaded)"
        echo "$unloaded_result"
        status=1
    else
        log_pass "${label}: process gone"
    fi
    record_result "${label}-process" $status
    log_info "${label}: SA should not exist"
    unloaded_result=$(hdc shell 'hidumper -ls' 2>/dev/null | grep "$SA_ID")
    if echo "$unloaded_result" | grep -q "$SA_ID"; then
        log_fail "${label}: SA still exists (not unloaded)"
        echo "$unloaded_result"
        record_result "${label}-SA" 1
        status=1
    else
        log_pass "${label}: SA gone"
        record_result "${label}-SA" 0
    fi
    return $status
}