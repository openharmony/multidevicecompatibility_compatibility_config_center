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

select_device() {
    local device_list
    local device_ids=()
    local device_count=0
    local selected_index
    local device_id
    local i

    device_list=$(hdc list targets 2>&1 | tr -d '\r')

    while IFS= read -r line; do
        device_id=$(echo "$line" | tr -d '[:space:]')
        if [ -n "$device_id" ]; then
            device_ids+=("$device_id")
            device_count=$((device_count + 1))
        fi
    done <<< "$device_list"

    if [ "$device_count" -eq 0 ]; then
        echo "  [ERROR] No device found. Please connect a device."
        exit 1
    fi

    if [ "$device_count" -eq 1 ]; then
        HDC_TARGET="${device_ids[0]}"
        echo "  [INFO] Single device detected: $HDC_TARGET"
        return 0
    fi

    echo "  [INFO] Multiple devices detected ($device_count devices):"
    echo ""
    for i in "${!device_ids[@]}"; do
        echo "    $((i+1))) ${device_ids[$i]}"
    done
    echo ""

    while true; do
        echo -n "  Select device [1-$device_count]: "
        read selected_index
        if [ -z "$selected_index" ]; then
            echo "  [ERROR] Input cannot be empty"
            continue
        fi
        if ! echo "$selected_index" | grep -q "^[0-9]*$"; then
            echo "  [ERROR] Please enter a valid number"
            continue
        fi
        if [ "$selected_index" -lt 1 ] || [ "$selected_index" -gt "$device_count" ]; then
            echo "  [ERROR] Please enter a number between 1 and $device_count"
            continue
        fi
        break
    done

    HDC_TARGET="${device_ids[$((selected_index - 1))]}"
    echo "  [INFO] Selected device: $HDC_TARGET"
}

clear_device_logs() {
    log_info "Clearing device logs..."
    hdc shell mount -o rw,remount / 2>/dev/null || true
    hdc shell mount -o rw,remount /vendor 2>/dev/null || true
    hdc shell mount -o rw,remount /chip_prod 2>/dev/null || true
    hdc shell hilog -r 2>/dev/null || true
    hdc shell hilog -G 16M -t core 2>/dev/null || true
    hdc shell hilog -G 16M -t app 2>/dev/null || true
    hdc shell hilog -p off 2>/dev/null || true
    hdc shell hilog -Q pidoff 2>/dev/null || true
    hdc shell hilog -Q domainoff 2>/dev/null || true
    hdc shell "rm -rf ${DEVICE_DATA_DIR}/media/log/*" 2>/dev/null || true
    hdc shell "rm -rf ${DEVICE_DATA_DIR}/log/hilog/hilog*" 2>/dev/null || true
    hdc shell "rm -rf ${DEVICE_DATA_DIR}/log/faultlog/debug/*" 2>/dev/null || true
    hdc shell "rm -rf ${DEVICE_DATA_DIR}/log/faultlog/faultlogger/*" 2>/dev/null || true
    hdc shell "rm -rf ${DEVICE_DATA_DIR}/log/faultlog/temp/*" 2>/dev/null || true
    hdc shell "rm -rf ${DEVICE_DATA_DIR}/log/faultlog.tgz" 2>/dev/null || true
    hdc shell "rm -rf ${DEVICE_DATA_DIR}/vendor/log/isp-log/*" 2>/dev/null || true
    hdc shell "rm -rf ${DEVICE_DATA_DIR}/vendor/camera/*" 2>/dev/null || true
    hdc shell "rm -rf ${DEVICE_DATA_DIR}/stream-*" 2>/dev/null || true
    hdc shell "rm -rf ${DEVICE_DATA_DIR}/preview/*" 2>/dev/null || true
    hdc shell "rm -rf ${DEVICE_DATA_DIR}/capture/*" 2>/dev/null || true
    hdc shell "rm -rf ${DEVICE_DATA_DIR}/video/*" 2>/dev/null || true
    hdc shell "rm -rf ${DEVICE_DATA_DIR}/log/tee/*" 2>/dev/null || true
    hdc shell "rm -rf ${DEVICE_STORAGE_DIR}/media/100/local/files/Photo/*" 2>/dev/null || true
    hdc shell dmesg -C 2>/dev/null || true
    hdc shell sync 2>/dev/null || true
    hdc shell param set persist.sys.hilog.binary.on false 2>/dev/null || true
    log_info "Device logs cleared"
}

hdc() {
    command hdc -t "${HDC_TARGET}" "$@"
}
