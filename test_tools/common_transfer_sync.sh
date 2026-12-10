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
    echo "" > "$BACKUP_ROOT/dir_list.txt"
    for dir in "${BACKUP_DIRS[@]}"; do
        local rel_path="${dir#/}"
        log_info "Scanning $dir for files to backup..."

        local dir_check
        dir_check=$(hdc shell "ls -la '$dir' 2>&1" | tr -d '\r')
        local dir_exists=false
        if echo "$dir_check" | grep -q "total"; then
            dir_exists=true
        fi

        if [ "$dir_exists" = false ]; then
            echo "$dir|NOTEXIST" >> "$BACKUP_ROOT/dir_list.txt"
            log_info "Directory $dir does not exist, recorded"
            continue
        fi

        local device_files
        device_files=$(hdc shell find "$dir/" -type f 2>/dev/null | tr -d '\r')
        local has_files=false
        if [ -n "$device_files" ]; then
            has_files=true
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

        if [ "$has_files" = false ]; then
            echo "$dir|EMPTY" >> "$BACKUP_ROOT/dir_list.txt"
            log_info "Directory $dir is empty, recorded"
        fi
    done

    echo "UNRESTORED" > "$BACKUP_ROOT/unrestored_marker.txt"
    log_info "Backup complete (unrestored marker created)"

    if [ ! -d "./firstBackup" ]; then
        log_info "Creating firstBackup snapshot..."
        cp -r "$BACKUP_ROOT" "./firstBackup"
        log_info "firstBackup snapshot created"
    else
        log_info "firstBackup already exists, skipping snapshot"
    fi
}
