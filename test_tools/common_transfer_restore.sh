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

restore_dirs() {
    log_info "Restoring original directories to device..."
    if [ ! -f "$BACKUP_ROOT/file_list.txt" ]; then
        log_info "No file list found, skipping restore"
        return
    fi
    if [ ! -f "$BACKUP_ROOT/unrestored_marker.txt" ]; then
        echo ""
        echo -n "  No unrestored marker found (backup may already be restored). Force restore anyway? (y/n): "
        read -r answer
        case "$answer" in
            y|Y)
                log_info "User opted to force restore..."
                ;;
            *)
                log_info "Skipping restore"
                return
                ;;
        esac
    fi
    while IFS='|' read -r device_path local_path; do
        if [ -z "$device_path" ] || [ -z "$local_path" ]; then continue; fi
        if [ -f "$local_path" ]; then
            local filename=$(basename "$device_path")
            local parent_dir=$(dirname "$device_path")
            local had_local=false
            if [ -f "./$filename" ]; then
                mv "./$filename" "./_${filename}_localbak"
                had_local=true
            fi
            cp "$local_path" "./$filename"
            hdc shell mkdir -p "$parent_dir/" 2>/dev/null || true
            log_info "Pushing $filename -> $parent_dir/"
            hdc file send "$filename" "$parent_dir/" > /dev/null 2>&1
            rm -f "./$filename"
            if [ "$had_local" = true ]; then
                mv "./_${filename}_localbak" "./$filename"
            fi
        else
            log_info "Local file $local_path not found, skipping"
        fi
    done < "$BACKUP_ROOT/file_list.txt"

    if [ -f "$BACKUP_ROOT/dir_list.txt" ]; then
        while IFS='|' read -r dir status; do
            if [ -z "$dir" ] || [ -z "$status" ]; then continue; fi
            if [ "$status" = "EMPTY" ]; then
                log_info "Cleaning up test-pushed files in empty directory: $dir"
                hdc shell find "$dir/" -type f 2>/dev/null | tr -d '\r' | while IFS= read -r f; do
                    hdc shell rm -f "$f" 2>/dev/null || true
                done
            elif [ "$status" = "NOTEXIST" ]; then
                log_info "Removing directory that didn't exist originally: $dir"
                [ -n "$dir" ] && hdc shell rm -rf "$dir" 2>/dev/null || true
            fi
        done < "$BACKUP_ROOT/dir_list.txt"
    fi

    for dir in "${BACKUP_DIRS[@]}"; do
        local ls_result
        ls_result=$(hdc shell "ls -la '$dir' 2>&1" | tr -d '\r')
        if echo "$ls_result" | grep -q "No such file or directory"; then
            log_info "Directory does not exist, skipping chmod: $dir"
        else
            hdc shell chmod 777 -R "$dir" 2>/dev/null || true
        fi
    done

    rm -f "$BACKUP_ROOT/unrestored_marker.txt"
    log_info "Restore complete (unrestored marker removed)"
}
