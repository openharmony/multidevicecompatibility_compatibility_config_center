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

push_cloud_param() {
    log_info "Pushing signed cloud_param bundle -> $CLOUD_CONFIG_DIR"
    hdc_mkdir "$CLOUD_CONFIG_DIR"
    local f
    # hdc.exe on Windows cannot open POSIX absolute source paths; push with bare
    # filenames from inside the bundle dir (same pattern as send_version).
    for f in "${CLOUD_PARAM_FILES[@]}"; do
        ( cd "$CLOUD_PARAM_DIR" && hdc_send "$f" "${CLOUD_CONFIG_DIR}/${f}" "CLOUD ${f}" )
    done
    log_info "Setting permissions on cloud_param files..."
    hdc shell chmod 777 -R "$CLOUD_CONFIG_DIR"
}

restore_cloud_config_after_version() {
    log_info "Restoring unsigned CLOUD config after version tests"
    local f
    for f in version.txt keyboardmouse_applist.json MANIFEST.MF CERT.SF CERT.ENC; do
        hdc shell rm -f "${CLOUD_CONFIG_DIR}/${f}" 2>/dev/null || true
    done
    hdc_send config_meta.json        "${CLOUD_CONFIG_DIR}/config_meta.json"        "CLOUD config_meta.json"
    hdc_send fold_status.json        "${CLOUD_CONFIG_DIR}/fold_status.json"        "CLOUD fold_status.json"
    hdc_send forcesplit_applist.json "${CLOUD_CONFIG_DIR}/forcesplit_applist.json" "CLOUD forcesplit_applist.json"
}

# After the 3.6 version tests the device may hold the signed cloud_param config in
# its DB/SAVED (different from the top-level config 3.7 validates against), and all
# three version.txt files can be missing, so the next boot does NO_UPDATE and never
# rebuilds the DB. Re-push the top-level config and force a ROM_UPDATE so 3.7
# rebuilds the DB from the same config its read_report is compared against.
reset_config_baseline_for_3_7() {
    log_info "Resetting config baseline for 3.7 after version tests"
    local f
    for f in keyboardmouse_applist.json MANIFEST.MF CERT.SF CERT.ENC; do
        hdc shell rm -f "${CLOUD_CONFIG_DIR}/${f}" 2>/dev/null || true
    done
    run_3_1
    run_3_2
    run_3_3
    [ -n "$CLOUD_PATH" ] && hdc shell rm -f "$CLOUD_PATH" 2>/dev/null || true
    [ -n "$SAVED_PATH" ] && hdc shell rm -f "$SAVED_PATH" 2>/dev/null || true
    send_version 1.10.26.100 "$ROM_PATH" "ROM(baseline)"
}