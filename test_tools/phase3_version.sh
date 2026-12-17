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

needs_version_setup() {
    for x in 3.6.1 3.6.2 3.6.3 3.6.4 3.6.5 3.6.6 3.6.7 3.6.8; do
        if should_run "$x"; then return 0; fi
    done
    return 1
}

# CLOUD is delivered via the signed cloud_param bundle (fixed version=1.10.26.124),
# because the cloud-push path now verifies signatures and rejects unsigned version.txt.

run_3_6_1() {
    section "Version test 3.6.1: ROM=5.0.0.0 CLOUD=1.10.26.124 SAVED=1.0.0.0 => SAVED=5.0.0.0 (ROM max)"
    hdc target mount
    clean_version_files
    push_cloud_param
    send_version 5.0.0.0 "$ROM_PATH" "ROM"
    send_version 1.0.0.0 "$SAVED_PATH" "SAVED"
    reboot_and_check 5.0.0.0
}

run_3_6_2() {
    section "Version test 3.6.2: ROM=1.0.0.0 CLOUD=1.10.26.124 SAVED=0.9.0.0 => SAVED=1.10.26.124 (CLOUD max)"
    hdc target mount
    clean_version_files
    push_cloud_param
    send_version 1.0.0.0 "$ROM_PATH" "ROM"
    send_version 0.9.0.0 "$SAVED_PATH" "SAVED"
    reboot_and_check 1.10.26.124
}

run_3_6_3() {
    section "Version test 3.6.3: ROM=1.0.0.0 CLOUD=1.10.26.124 SAVED=2.0.0.0 => SAVED=2.0.0.0 (SAVED max)"
    hdc target mount
    clean_version_files
    push_cloud_param
    send_version 1.0.0.0 "$ROM_PATH" "ROM"
    send_version 2.0.0.0 "$SAVED_PATH" "SAVED"
    reboot_and_check 2.0.0.0
}

run_3_6_4() {
    section "Version test 3.6.4: ROM=1.10.26.124 CLOUD=1.10.26.124 SAVED=1.0.0.0 => SAVED=1.10.26.124 (tie)"
    hdc target mount
    clean_version_files
    push_cloud_param
    send_version 1.10.26.124 "$ROM_PATH" "ROM"
    send_version 1.0.0.0 "$SAVED_PATH" "SAVED"
    reboot_and_check 1.10.26.124
}

run_3_6_5() {
    section "Version test 3.6.5: ROM=1.1.9.9 CLOUD=1.10.26.124 SAVED=1.11.0.0 => SAVED=1.11.0.0"
    hdc target mount
    clean_version_files
    push_cloud_param
    send_version 1.1.9.9 "$ROM_PATH" "ROM"
    send_version 1.11.0.0 "$SAVED_PATH" "SAVED"
    reboot_and_check 1.11.0.0
}

run_3_6_6() {
    section "Version test 3.6.6: ROM=CLOUD=SAVED=1.10.26.124 => SAVED=1.10.26.124"
    hdc target mount
    clean_version_files
    push_cloud_param
    send_version 1.10.26.124 "$ROM_PATH" "ROM"
    send_version 1.10.26.124 "$SAVED_PATH" "SAVED"
    reboot_and_check 1.10.26.124
}

run_3_6_7() {
    section "Version test 3.6.7: ROM=7.0.0.0 only => SAVED=7.0.0.0"
    hdc target mount
    clean_version_files
    send_version 7.0.0.0 "$ROM_PATH" "ROM"
    [ -n "$CLOUD_PATH" ] && hdc shell rm "$CLOUD_PATH" 2>/dev/null || true
    reboot_and_check 7.0.0.0
}

run_3_6_8() {
    section "Version test 3.6.8: CLOUD=1.10.26.124 only => SAVED=1.10.26.124"
    hdc target mount
    clean_version_files
    push_cloud_param
    [ -n "$ROM_PATH" ] && hdc shell rm "$ROM_PATH" 2>/dev/null || true
    [ -n "$SAVED_PATH" ] && hdc shell rm "$SAVED_PATH" 2>/dev/null || true
    reboot_and_check 1.10.26.124
}