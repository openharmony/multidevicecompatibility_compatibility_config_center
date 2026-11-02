#!/usr/bin/env python3
# -*- coding: utf-8 -*-
#
# Copyright (c) 2026 Huawei Device Co., Ltd.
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

"""
统一配置处理工具
包括所有配置文件的转换和合并功能
"""

import sys
import os
import logging
from typing import List, Dict, Any

sys.path.append(os.path.dirname(os.path.abspath(__file__)))

from config_converter import merge_configs_and_convert, convert_forcesplit_file

logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(levelname)s - %(message)s'
)
logger = logging.getLogger(__name__)


def process_all_configs() -> bool:
    """处理所有配置文件"""
    logger.info("=" * 60)
    logger.info("统一配置处理工具")
    logger.info("=" * 60)

    forcesplit_configs_to_process: List[Dict[str, Any]] = [
        {
            "name": "forcesplit配置",
            "input": "configs/forcesplit_applist.json",
            "output": "configConverted/forcesplit_applist.json",
            "array": "apps",
            "key": "name"
        }
    ]

    page_level_configs_to_process: List[Dict[str, Any]] = [
        {
            "input": [
                        "configs/apps_page_level_config_verticaldisplay.json",
                        "configs/apps_page_level_config_dpi.json"
                     ],
            "output": "configConverted/apps_page_level_configs.json",
        }
    ]

    success_count = 0
    fail_count = 0

    for config in forcesplit_configs_to_process:
        logger.info(f"\n1. 处理{config['name']}:")
        try:
            result = convert_forcesplit_file(
                input_path=config['input'],
                output_path=config['output'],
                array_name=config['array'],
                package_key=config['key']
            )
            if result:
                logger.info("[OK] 完成")
                success_count += 1
            else:
                logger.error(f"[FAIL] {config['name']} 处理失败")
                fail_count += 1
        except Exception as e:
            logger.error(f"[FAIL] {config['name']} 异常 - {e}")
            fail_count += 1

    logger.info("\n2. 合并页面级配置文件")

    logger.info("输入文件:")
    for page_config in page_level_configs_to_process:
        try:
            merge_success = merge_configs_and_convert(
                input_files=page_config['input'],
                output_path=page_config['output'],
                package_key="bundleName"
            )

            if merge_success:
                logger.info("[OK] 页面级配置合并完成")
            else:
                logger.error("[ERROR] 页面级配置合并失败")
                return False
        except Exception as e:
            logger.error(f"[ERROR] 页面级配置合并异常 - {e}")
            return False

    return True


if __name__ == "__main__":
    import argparse

    parser = argparse.ArgumentParser(description='统一配置处理工具')
    parser.add_argument('--verbose', '-v', action='store_true', help='输出详细日志')
    args = parser.parse_args()

    if args.verbose:
        logging.getLogger().setLevel(logging.DEBUG)

    success = process_all_configs()

    logger.info("=" * 60)
    if success:
        logger.info("[SUCCESS] 所有配置处理完成!")
    else:
        logger.error("[ERROR] 配置处理过程中出现错误")
        sys.exit(1)