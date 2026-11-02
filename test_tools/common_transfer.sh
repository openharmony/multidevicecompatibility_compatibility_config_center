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

hdc_send() {
    local src="$1"
    local dst="$2"
    local label="$3"
    log_info "Pushing $label -> $dst"
    hdc file send "$src" "$dst"
    if [ $? -ne 0 ]; then
        log_fail "Push failed: $label -> $dst"
        return 1
    fi
    log_info "Push succeeded: $dst"
    hdc shell chmod 777 "$dst"
    return 0
}

hdc_mkdir() {
    local dir="$1"
    log_info "Creating directory: $dir"
    hdc shell mkdir -p "$dir/"
    hdc shell chmod 777 -R "$dir"
}

backup_dirs() {
    log_info "Backing up original directories from device..."
    [ -n "$BACKUP_ROOT" ] && [ -d "$BACKUP_ROOT" ] && rm -rf "$BACKUP_ROOT"
    mkdir -p "$BACKUP_ROOT"
    echo "" > "$BACKUP_ROOT/file_list.txt"
    for dir in "${BACKUP_DIRS[@]}"; do
        local rel_path="${dir#/}"
        log_info "Scanning $dir for files to backup..."
        local device_files
        device_files=$(hdc shell find "$dir/" -type f 2>/dev/null | tr -d '\r')
        if [ -n "$device_files" ]; then
            for f in $device_files; do
                local f_path=$(echo "$f" | tr -d '\r\n ')
                local f_rel="${f_path#/}"
                mkdir -p "$BACKUP_ROOT/${f_rel%/*}"
                log_info "Pulling $f_path -> $BACKUP_ROOT/$f_rel"
                hdc file recv "$f_path" "$BACKUP_ROOT/$f_rel" > /dev/null 2>&1
                echo "$f_path|$BACKUP_ROOT/$f_rel" >> "$BACKUP_ROOT/file_list.txt"
            done
        else
            log_info "No files found in $dir"
        fi
    done
    log_info "Backup complete"
}

restore_dirs() {
    log_info "Restoring original directories to device..."
    if [ ! -f "$BACKUP_ROOT/file_list.txt" ]; then
        log_info "No file list found, skipping restore"
        return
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
    for dir in "${BACKUP_DIRS[@]}"; do
        hdc shell chmod 777 -R "$dir" 2>/dev/null || true
    done
    log_info "Restore complete"
}