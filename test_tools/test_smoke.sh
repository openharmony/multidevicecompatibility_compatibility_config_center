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

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"

source "${SCRIPT_DIR}/common.sh"
source "${SCRIPT_DIR}/phase1_sa.sh"
source "${SCRIPT_DIR}/phase2_db.sh"
source "${SCRIPT_DIR}/phase3.sh"
source "${SCRIPT_DIR}/phase4_hap_stress.sh"

set +e

FORCE_RESTORE=false
FORCE_RESTORE_FIRST=false

while [ $# -gt 0 ]; do
    case "$1" in
        --only)   RUN_ONLY="$2"; shift 2 ;;
        --repeat) REPEAT_COUNT="$2"; shift 2 ;;
        --phase)  RUN_PHASE="$2"; shift 2 ;;
        --restore) FORCE_RESTORE=true; shift ;;
        --restore-first) FORCE_RESTORE_FIRST=true; shift ;;
        --list)   echo "Use --help for case list"; exit 0 ;;
        --help)   usage ;;
        *)        echo "Unknown option: $1"; usage ;;
    esac
done

clear_device_logs

if [ "$FORCE_RESTORE" = true ]; then
    if check_unrestored_backup; then
        log_info "Found unrestored backup, restoring..."
        restore_dirs
    else
        log_info "No unrestored backup found"
    fi
    [ -n "$BACKUP_ROOT" ] && [ -d "$BACKUP_ROOT" ] && rm -rf "$BACKUP_ROOT"
    exit 0
fi

if [ "$FORCE_RESTORE_FIRST" = true ]; then
    restore_from_first_backup
    [ -n "$BACKUP_ROOT" ] && [ -d "$BACKUP_ROOT" ] && rm -rf "$BACKUP_ROOT"
    exit 0
fi

if check_unrestored_backup; then
    prompt_restore_backup
fi

log_info "Backing up original device directories..."
backup_dirs

log_info "Pre-cleanup: removing residual DB and version files"
[ -n "${DB_PATH}" ] && hdc shell rm -rf "${DB_PATH}" 2>/dev/null || true
[ -n "${DB_PATH}" ] && hdc shell rm -rf "${DB_PATH}-dwr" 2>/dev/null || true
[ -n "${DB_PATH}" ] && hdc shell rm -rf "${DB_PATH}-shm" 2>/dev/null || true
[ -n "${DB_PATH}" ] && hdc shell rm -rf "${DB_PATH}-wal" 2>/dev/null || true


log_info "Checking required files..."
[ ! -f "$HAP_DEMO_FILE" ]   && { log_info "$HAP_DEMO_FILE not found"; HAS_HAP_DEMO=false; }
[ ! -f "$HAP_DEMO_V2_FILE" ] && { log_info "$HAP_DEMO_V2_FILE not found"; HAS_HAP_DEMO_V2=false; }
[ ! -f "config_meta.json" ] && { log_fail "config_meta.json not found"; SKIP_PHASE3=true; }
[ ! -f "forcesplit_applist.json" ] && { log_fail "forcesplit_applist.json not found"; SKIP_PHASE3=true; }
[ ! -f "fold_status.json" ] && { log_fail "fold_status.json not found"; SKIP_PHASE3=true; }

run_phase1
run_phase2
run_phase3
run_phase4

echo ""
echo "========================================================"
echo "                  TEST REPORT"
echo "========================================================"
echo "  Total : $(printf '%3d' $((MAIN_PASS_COUNT + MAIN_FAIL_COUNT + MAIN_SKIP_COUNT)))"
echo "  Pass  : $(printf '%3d' $MAIN_PASS_COUNT)"
echo "  Fail  : $(printf '%3d' $MAIN_FAIL_COUNT)"
echo "  Skip  : $(printf '%3d' $MAIN_SKIP_COUNT)"
echo "--------------------------------------------------------"

if [ -s "$CASE_SUMMARY_FILE" ]; then
    echo "  Case Summary:"
    cat "$CASE_SUMMARY_FILE"
    echo "--------------------------------------------------------"
fi

if [ -n "$MAIN_PASS_LIST" ]; then
    echo "  PASS Details:"
    echo -e "$MAIN_PASS_LIST"
fi

if [ -n "$MAIN_FAIL_LIST" ]; then
    echo "--------------------------------------------------------"
    echo "  FAIL Details:"
    echo -e "$MAIN_FAIL_LIST"
fi

if [ -n "$MAIN_SKIP_LIST" ]; then
    echo "--------------------------------------------------------"
    echo "  SKIP Details:"
    echo -e "$MAIN_SKIP_LIST"
fi

echo "========================================================"

log_info "Restoring original directories to device..."
restore_dirs
[ -n "$BACKUP_ROOT" ] && [ -d "$BACKUP_ROOT" ] && rm -rf "$BACKUP_ROOT"
[ -f "version.txt" ] && rm -f version.txt
[ -n "$CASE_SUMMARY_FILE" ] && rm -f "$CASE_SUMMARY_FILE"

[ $FAIL_COUNT -ne 0 ] && exit 1