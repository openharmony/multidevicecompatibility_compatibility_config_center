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

if [[ "$MSYSTEM" == "MINGW64" ]] || [[ "$MSYSTEM" == "MSYS" ]]; then
    alias sqlite3='winpty sqlite3'
fi

PHASE2_DIR="$(cd "$(dirname "$0")" && pwd)"

source "${PHASE2_DIR}/phase2_db_helpers.sh"
source "${PHASE2_DIR}/phase2_db_send.sh"
source "${PHASE2_DIR}/phase2_db_basic.sh"
source "${PHASE2_DIR}/phase2_db_corrupt.sh"
source "${PHASE2_DIR}/phase2_db_cleanup.sh"
source "${PHASE2_DIR}/phase2_db_patch.sh"
source "${PHASE2_DIR}/phase2_db_recover_helpers.sh"
source "${PHASE2_DIR}/phase2_db_recover.sh"

run_phase2() {
    if should_run "2.1" || should_run "2.2" || should_run "2.3" || should_run "2.4" || should_run "2.5" || should_run "2.6" || should_run "2.7"; then
        echo ""
        echo "========================================================"
        echo "  Phase 2: Database Initialization"
        echo "========================================================"
        log_info "Targets: DB file exists with tables $TABLE_PROCESSED_CONFIG, $TABLE_RAW_SYSTEM_CONFIG, $TABLE_APP_VERSION"
    fi
    for case_id in 2.1 2.2 2.3 2.4 2.5 2.6 2.7; do
        if should_run "$case_id"; then
            run_case_with_repeat "$case_id"
        fi
    done
}
