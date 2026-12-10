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

check_unrestored_backup() {
    if [ -n "$BACKUP_ROOT" ] && [ -f "$BACKUP_ROOT/unrestored_marker.txt" ]; then
        return 0
    fi
    return 1
}

prompt_restore_backup() {
    echo ""
    echo "  [WARNING] Previous backup was not restored!"
    echo "  Backup location: $BACKUP_ROOT"
    echo ""
    echo -n "  Do you want to restore the backup now? (y/n): "
    read -r answer
    case "$answer" in
        y|Y)
            log_info "User opted to restore backup..."
            restore_dirs
            ;;
        *)
            log_info "User skipped restore"
            ;;
    esac
}

restore_from_first_backup() {
    if [ ! -d "./firstBackup" ]; then
        log_fail "firstBackup directory not found"
        return 1
    fi
    if [ ! -f "./firstBackup/file_list.txt" ]; then
        log_fail "firstBackup does not contain a valid backup"
        return 1
    fi

    log_info "Restoring from firstBackup..."
    [ -n "$BACKUP_ROOT" ] && [ -d "$BACKUP_ROOT" ] && rm -rf "$BACKUP_ROOT"
    cp -r "./firstBackup" "$BACKUP_ROOT"
    echo "UNRESTORED" > "$BACKUP_ROOT/unrestored_marker.txt"
    log_info "Restored from firstBackup and marked as unrestored"
    restore_dirs
}
