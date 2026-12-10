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

install_hap() {
    local hap_file="$1"
    local bundle_name="$2"
    local test_name="${3:-}"
    local reinstall_mode="${4:-}"

    if [ -z "$hap_file" ] || [ -z "$bundle_name" ]; then
        log_case_fail "install_hap: missing hap_file or bundle_name"
        return 1
    fi

    if [ ! -f "$hap_file" ]; then
        if [ -n "$test_name" ]; then
            log_case_fail "${test_name}: HAP file not found: $hap_file"
        else
            log_case_fail "HAP file not found: $hap_file"
        fi
        return 1
    fi

    log_info "Checking if ${bundle_name} is installed..."
    local installed_dump
    installed_dump=$(hdc shell "bm dump -n ${bundle_name}" 2>/dev/null | tr -d '\r' | head -1)
    if echo "$installed_dump" | grep -q -i "failed"; then
        log_info "${bundle_name} not installed, will install..."
        reinstall_mode="force_reinstall"
    elif [ "$reinstall_mode" = "force_reinstall" ]; then
        log_info "${bundle_name} is installed, uninstalling first..."
        hdc uninstall "${bundle_name}" 2>/dev/null || true
        sleep 1
    elif [ "$reinstall_mode" = "force_reinstall_likeIDE" ]; then
        log_info "${bundle_name} is installed, performing IDE-style reinstall..."
        hdc shell aa force-stop "$bundle_name" 2>/dev/null || true
        hdc uninstall "$bundle_name" 2>/dev/null || true
        sleep 1
    else
        log_info "${bundle_name} is already installed, skipping reinstall"
        return 0
    fi

    if [ "$reinstall_mode" = "force_reinstall_likeIDE" ]; then
        log_info "Installing ${bundle_name} in IDE style (bm install -p)..."
        local temp_dir="data/local/tmp/$$_$(date +%N)"
        hdc shell mkdir -p "$temp_dir" 2>/dev/null || true
        hdc file send "$(get_hap_path "$hap_file")" "$temp_dir/" 2>/dev/null || {
            [ -n "$temp_dir" ] && hdc shell rm -rf "$temp_dir" 2>/dev/null || true
            if [ -n "$test_name" ]; then
                log_case_fail "${test_name}: Failed to send ${bundle_name} to device"
            else
                log_case_fail "Failed to send ${bundle_name} to device"
            fi
            return 1
        }
        hdc shell "bm install -p $temp_dir" 2>/dev/null || {
            [ -n "$temp_dir" ] && hdc shell rm -rf "$temp_dir" 2>/dev/null || true
            if [ -n "$test_name" ]; then
                log_case_fail "${test_name}: Failed to install ${bundle_name}"
            else
                log_case_fail "Failed to install ${bundle_name}"
            fi
            return 1
        }
        [ -n "$temp_dir" ] && hdc shell rm -rf "$temp_dir" 2>/dev/null || true
    else
        log_info "Installing ${bundle_name} from ${hap_file}..."
        hdc install "$(get_hap_path "$hap_file")" 2>/dev/null || {
            if [ -n "$test_name" ]; then
                log_case_fail "${test_name}: Failed to install ${bundle_name}"
            else
                log_case_fail "Failed to install ${bundle_name}"
            fi
            return 1
        }
    fi

    sleep 1

    log_info "Verifying ${bundle_name} installation..."
    local verified_dump
    verified_dump=$(hdc shell "bm dump -n ${bundle_name}" 2>/dev/null | tr -d '\r' | head -1)
    if echo "$verified_dump" | grep -q -i "failed"; then
        if [ -n "$test_name" ]; then
            log_case_fail "${test_name}: ${bundle_name} not found after install"
        else
            log_case_fail "${bundle_name} not found after install"
        fi
        return 1
    fi

    log_info "${bundle_name} installed and verified successfully"
    return 0
}
