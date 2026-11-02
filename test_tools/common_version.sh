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

write_version_file() {
    local version_value="$1"
    echo "version=${version_value}" > version.txt
    echo "type=multDeviceCenter" >> version.txt
    echo "subtype=generic" >> version.txt
    echo "compatibleVersion=1" >> version.txt
    echo "classify=1" >> version.txt
    echo "displayVersion=COMPAT.1.10.26.100" >> version.txt
}

send_version() {
    local version_value="$1"
    local path="$2"
    local label="$3"
    write_version_file "$version_value"
    hdc_send version.txt "$path" "${label}(version=${version_value})"
}

reboot_and_check() {
    local expected="$1"
    log_info "Rebooting device to apply config..."
    hdc shell reboot
    wait_for_device
    log_info "Reading SAVED version..."
    saved_raw=$(hdc shell cat "$SAVED_PATH" 2>/dev/null)
    echo "$saved_raw"
    saved_content=$(echo "$saved_raw" | tr -d '\r\n' | grep -o 'version=[0-9\.]*' | head -1 | sed 's/version=//')
    log_info "SAVED version = $saved_content, expected = $expected"
    if [ "$saved_content" = "$expected" ]; then
        log_case_pass "Version check: $saved_content == $expected"
    else
        log_case_fail "Version mismatch: got $saved_content, expected $expected"
    fi
}

clean_version_files() {
    log_info "Cleaning ROM/CLOUD/SAVED version files"
    [ -n "$ROM_PATH" ] && hdc shell rm "$ROM_PATH" 2>/dev/null || true
    [ -n "$CLOUD_PATH" ] && hdc shell rm "$CLOUD_PATH" 2>/dev/null || true
    [ -n "$SAVED_PATH" ] && hdc shell rm "$SAVED_PATH" 2>/dev/null || true
}