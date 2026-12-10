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
