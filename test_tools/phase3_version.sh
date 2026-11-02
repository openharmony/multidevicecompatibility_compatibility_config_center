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

run_3_6_1() {
    section "Version test 3.6.1: ROM=5 CLOUD=3 SAVED=1 => SAVED=5 (ROM max)"
    hdc target mount
    clean_version_files
    send_version 5.0.0.0 "$ROM_PATH" "ROM"
    send_version 3.0.0.0 "$CLOUD_PATH" "CLOUD"
    send_version 1.0.0.0 "$SAVED_PATH" "SAVED"
    reboot_and_check 5.0.0.0
}

run_3_6_2() {
    section "Version test 3.6.2: ROM=2 CLOUD=8 SAVED=1 => SAVED=8 (CLOUD max)"
    hdc target mount
    clean_version_files
    send_version 2.0.0.0 "$ROM_PATH" "ROM"
    send_version 8.0.0.0 "$CLOUD_PATH" "CLOUD"
    send_version 1.0.0.0 "$SAVED_PATH" "SAVED"
    reboot_and_check 8.0.0.0
}

run_3_6_3() {
    section "Version test 3.6.3: ROM=1 CLOUD=2 SAVED=10 => SAVED=10 (SAVED max)"
    hdc target mount
    clean_version_files
    send_version 1.0.0.0 "$ROM_PATH" "ROM"
    send_version 2.0.0.0 "$CLOUD_PATH" "CLOUD"
    send_version 10.0.0.0 "$SAVED_PATH" "SAVED"
    reboot_and_check 10.0.0.0
}

run_3_6_4() {
    section "Version test 3.6.4: ROM=6 CLOUD=6 SAVED=3 => SAVED=6 (tie)"
    hdc target mount
    clean_version_files
    send_version 6.0.0.0 "$ROM_PATH" "ROM"
    send_version 6.0.0.0 "$CLOUD_PATH" "CLOUD"
    send_version 3.0.0.0 "$SAVED_PATH" "SAVED"
    reboot_and_check 6.0.0.0
}

run_3_6_5() {
    section "Version test 3.6.5: ROM=1.2 CLOUD=1.1.9.9 SAVED=1.3 => SAVED=1.3"
    hdc target mount
    clean_version_files
    send_version 1.2.0.0 "$ROM_PATH" "ROM"
    send_version 1.1.9.9 "$CLOUD_PATH" "CLOUD"
    send_version 1.3.0.0 "$SAVED_PATH" "SAVED"
    reboot_and_check 1.3.0.0
}

run_3_6_6() {
    section "Version test 3.6.6: ROM=CLOUD=SAVED=1.1.1.1 => SAVED=1.1.1.1"
    hdc target mount
    clean_version_files
    send_version 1.1.1.1 "$ROM_PATH" "ROM"
    send_version 1.1.1.1 "$CLOUD_PATH" "CLOUD"
    send_version 1.1.1.1 "$SAVED_PATH" "SAVED"
    reboot_and_check 1.1.1.1
}

run_3_6_7() {
    section "Version test 3.6.7: ROM=7 only => SAVED=7"
    hdc target mount
    clean_version_files
    send_version 7.0.0.0 "$ROM_PATH" "ROM"
    [ -n "$CLOUD_PATH" ] && hdc shell rm "$CLOUD_PATH" 2>/dev/null || true
    reboot_and_check 7.0.0.0
}

run_3_6_8() {
    section "Version test 3.6.8: CLOUD=9 only => SAVED=9"
    hdc target mount
    clean_version_files
    send_version 9.0.0.0 "$CLOUD_PATH" "CLOUD"
    [ -n "$ROM_PATH" ] && hdc shell rm "$ROM_PATH" 2>/dev/null || true
    reboot_and_check 9.0.0.0
}