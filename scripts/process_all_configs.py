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