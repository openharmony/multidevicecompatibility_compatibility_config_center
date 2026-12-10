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

needs_phase3_setup() {
    for x in 3.1 3.2 3.3 3.4 3.5 3.6.1 3.6.2 3.6.3 3.6.4 3.6.5 3.6.6 3.6.7 3.6.8; do
        if should_run "$x"; then return 0; fi
    done
    return 1
}

run_3_1() {
    section "Step 3.1: Push config_meta.json & fold_status.json"
    log_info "Remounting root filesystem..."
    hdc shell mount -o remount,rw /
    hdc target mount
    hdc_mkdir "$ROM_CONFIG_DIR"
    hdc_mkdir "$CLOUD_CONFIG_DIR"
    log_info "Pushing ROM files..."
    hdc_send config_meta.json "${ROM_CONFIG_DIR}/config_meta.json" "ROM config_meta.json"
    if [ $? -ne 0 ]; then log_fail "ROM config_meta.json push failed"; SKIP_PHASE3=true; return 1; fi
    hdc_send fold_status.json "${ROM_CONFIG_DIR}/fold_status.json" "ROM fold_status.json"
    log_info "Pushing CLOUD files..."
    hdc_send config_meta.json "${CLOUD_CONFIG_DIR}/config_meta.json" "CLOUD config_meta.json"
    hdc_send fold_status.json "${CLOUD_CONFIG_DIR}/fold_status.json" "CLOUD fold_status.json"
}

run_3_2() {
    section "Step 3.2: Push ROM forcesplit_applist.json & logic_device_applist.json"
    hdc_mkdir "${ROM_CONFIG_DIR}/WIDE_FOLD"
    hdc_mkdir "${ROM_CONFIG_DIR}/LARGE_FOLD"
    hdc_send forcesplit_applist.json "${ROM_CONFIG_DIR}/forcesplit_applist.json" "ROM forcesplit_applist.json (root)"
    hdc_send forcesplit_applist.json "${ROM_CONFIG_DIR}/WIDE_FOLD/forcesplit_applist.json" "ROM forcesplit_applist.json (WIDE_FOLD)"
    hdc_send forcesplit_applist.json "${ROM_CONFIG_DIR}/LARGE_FOLD/forcesplit_applist.json" "ROM forcesplit_applist.json (LARGE_FOLD)"
    hdc_send logic_device_applist.json "${ROM_CONFIG_DIR}/logic_device_applist.json" "ROM logic_device_applist.json (root)"
    hdc_send logic_device_applist.json "${ROM_CONFIG_DIR}/WIDE_FOLD/logic_device_applist.json" "ROM logic_device_applist.json (WIDE_FOLD)"
    hdc_send logic_device_applist.json "${ROM_CONFIG_DIR}/LARGE_FOLD/logic_device_applist.json" "ROM logic_device_applist.json (LARGE_FOLD)"
}

run_3_3() {
    section "Step 3.3: Push CLOUD forcesplit_applist.json & logic_device_applist.json"
    hdc_mkdir "$CLOUD_CONFIG_DIR"
    hdc_mkdir "${CLOUD_CONFIG_DIR}/WIDE_FOLD"
    hdc_mkdir "${CLOUD_CONFIG_DIR}/LARGE_FOLD"
    hdc_send forcesplit_applist.json "${CLOUD_CONFIG_DIR}/forcesplit_applist.json" "CLOUD forcesplit_applist.json (root)"
    hdc_send forcesplit_applist.json "${CLOUD_CONFIG_DIR}/WIDE_FOLD/forcesplit_applist.json" "CLOUD forcesplit_applist.json (WIDE_FOLD)"
    hdc_send forcesplit_applist.json "${CLOUD_CONFIG_DIR}/LARGE_FOLD/forcesplit_applist.json" "CLOUD forcesplit_applist.json (LARGE_FOLD)"
    hdc_send logic_device_applist.json "${CLOUD_CONFIG_DIR}/logic_device_applist.json" "CLOUD logic_device_applist.json (root)"
    hdc_send logic_device_applist.json "${CLOUD_CONFIG_DIR}/WIDE_FOLD/logic_device_applist.json" "CLOUD logic_device_applist.json (WIDE_FOLD)"
    hdc_send logic_device_applist.json "${CLOUD_CONFIG_DIR}/LARGE_FOLD/logic_device_applist.json" "CLOUD logic_device_applist.json (LARGE_FOLD)"
}