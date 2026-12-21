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

PHASE3_DIR="$(cd "$(dirname "$0")" && pwd)"

source "${PHASE3_DIR}/phase3_push.sh"
source "${PHASE3_DIR}/phase3_demo.sh"
source "${PHASE3_DIR}/phase3_version.sh"

run_phase3() {
    if needs_phase3_setup; then
        echo ""
        echo "========================================================"
        echo "  Phase 3: Compat Center Validation"
        echo "========================================================"
    fi
    if [ "$SKIP_PHASE3" = true ]; then
        if needs_phase3_setup; then
            log_skip "Phase 3: required files missing, skipping compat center tests"
        fi
        return
    fi
    PHASE3_SETUP_DONE=false
    for case_id in 3.1 3.2 3.3 3.4 3.5; do
        if should_run "$case_id"; then
            run_case_with_repeat "$case_id"
            [ "$case_id" = "3.1" ] && PHASE3_SETUP_DONE=true
        fi
    done
    if needs_version_setup && [ "$PHASE3_SETUP_DONE" = false ]; then
        log_info "Version tests require prior config push; running setup first..."
        run_3_1; run_3_2; run_3_3; PHASE3_SETUP_DONE=true
    fi
    VERSION_SETUP_DONE=false
    for case_id in 3.6.1 3.6.2 3.6.3 3.6.4 3.6.5 3.6.6 3.6.7 3.6.8; do
        if should_run "$case_id"; then
            if [ "$VERSION_SETUP_DONE" = false ]; then
                section "Step 3.6: Version comparison tests"
                log_info "Logic: compare version=<value>, write max of ROM/CLOUD/SAVED into SAVED"
                hdc_mkdir "$SAVED_CONFIG_DIR"
                hdc_mkdir "$CLOUD_CONFIG_DIR"
                log_info "Removing residual SAVED file..."
                [ -n "$SAVED_PATH" ] && hdc shell rm "$SAVED_PATH" 2>/dev/null || true
                VERSION_SETUP_DONE=true
            fi
            run_case_with_repeat "$case_id"
        fi
    done
    if [ "$VERSION_SETUP_DONE" = true ]; then
        restore_cloud_config_after_version
    fi
    if should_run "3.7"; then
        if [ "$VERSION_SETUP_DONE" = true ]; then
            # 3.6 polluted the DB/SAVED with the signed cloud_param config and may
            # have left no version.txt at all; reset to the top-level config and
            # force a ROM_UPDATE so 3.7 rebuilds the DB it validates against.
            reset_config_baseline_for_3_7
            PHASE3_SETUP_DONE=true
        elif [ "$PHASE3_SETUP_DONE" = false ]; then
            log_info "Test 3.7 requires 3.1, 3.2, 3.3 to run first, running setup now..."
            run_3_1; run_3_2; run_3_3; PHASE3_SETUP_DONE=true
        fi
        run_case_with_repeat "3.7"
    fi
}