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

import json
import os
import logging
from typing import Dict, List, Any, Tuple

logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(levelname)s - %(message)s'
)
logger = logging.getLogger(__name__)


class ConfigError(Exception):
    """配置处理相关异常"""
    pass


def read_json(path: str) -> Dict[str, Any]:
    """
    读取JSON文件

    Args:
        path: 文件路径

    Returns:
        解析后的字典

    Raises:
        ConfigError: 文件不存在或JSON格式错误
    """
    if not os.path.exists(path):
        raise ConfigError(f"输入文件 '{path}' 不存在")
    try:
        with open(path, 'r', encoding='utf-8') as f:
            return json.load(f)
    except json.JSONDecodeError as e:
        raise ConfigError(f"JSON格式不正确 - {e}")


def write_json(path: str, data: Any) -> None:
    """
    写入JSON文件

    Args:
        path: 文件路径
        data: 要写入的数据

    Raises:
        ConfigError: 写入失败
    """
    try:
        with open(path, 'w', encoding='utf-8') as f:
            json.dump(data, f, ensure_ascii=False, indent=2)
    except Exception as e:
        raise ConfigError(f"写入文件失败 '{path}' - {e}")


def write_temp_file(path: str, data: Any) -> None:
    """
    原子写入JSON文件（先写临时文件再重命名）

    Args:
        path: 文件路径
        data: 要写入的数据
    """
    output_dir = os.path.dirname(path)
    if output_dir and not os.path.exists(output_dir):
        os.makedirs(output_dir, exist_ok=True)

    temp_path = path + '.tmp'
    write_json(temp_path, data)
    os.replace(temp_path, path)


MODE_OPTIONS_FIELD_MAP = {
    "mode": "wideWindowMode",
    "squareMode": "squareWindowMode",
    "supportEnableModes": "supportEnableModes",
    "priorityMode": "priorityWideWindowMode",
    "prioritySquareMode": "prioritySquareWindowMode",
    "priorityPcMode": "priorityFreeWindowMode",
    "modeInFreeWindows": "freeWindowMode",
    "supportSplit": "supportSplit",
}

WINDOW_OPTIONS_FIELD_MAP = {
    "enableHook": "enableHook",
    "isLandscapeFullScreen": "supportLandscapeFullscreen",
    "drawableRectHook": "drawableRectHook",
    "enableInSplitScreen": "enableInSplitScreen",
}

ARKUI_OPTIONS_FIELD_MAP = {
    "homePage": "homePage",
    "relatedPage": "relatedPage",
    "fullScreenPages": "fullScreenPages",
    "enableHook": "enableReducedContainerSize",
    "mode": "mode",
    "transPages": "transPages",
    "pagePairs": "pagePairs",
    "dialogSupportSplit": "dialogSupportSplit",
    "splitDividerColor": "splitDividerColor",
    "wideSplit": "wideSplit",
    "squareSplit": "squareSplit",
}

ARKUI_NAVIGATION_OPTIONS_FIELD_MAP = {
    "id": "homeNavigationId",
    "depth": "homeNavigationDepth",
    "disablePlaceholder": "navigationDisablePlaceholder",
    "disableDivider": "navigationDisableDivider",
}

MODE_EXTEND_OPTIONS_FIELDS = [
    "deviceType",
    "isAdaptToImmersive",
    "isBindingPortraitAnd0Degree",
    "cameraPageDisable",
    "exemptNaturalDirectionCorrect",
]

ALL_MAPPED_FIELDS = set()
ALL_MAPPED_FIELDS.update(MODE_OPTIONS_FIELD_MAP.keys())
ALL_MAPPED_FIELDS.update(WINDOW_OPTIONS_FIELD_MAP.keys())
ALL_MAPPED_FIELDS.update(ARKUI_OPTIONS_FIELD_MAP.keys())
ALL_MAPPED_FIELDS.update(ARKUI_NAVIGATION_OPTIONS_FIELD_MAP.keys())
ALL_MAPPED_FIELDS.update(MODE_EXTEND_OPTIONS_FIELDS)
ALL_MAPPED_FIELDS.add("name")
ALL_MAPPED_FIELDS.add("homepage")
ALL_MAPPED_FIELDS.add("windowOptions")
ALL_MAPPED_FIELDS.add("arkUIOptions")

UNMAPPED_FIELDS = {}


def print_config_diff(diff_info: Dict[str, Any]) -> None:
    """打印配置差异信息"""
    package = diff_info['package']

    logger.info(f"  包名: {package}")
    logger.info(f"  摘要: {diff_info['summary']}")

    if diff_info['missing_in_config1']:
        logger.info(f"  在config2中缺失的字段: {', '.join(diff_info['missing_in_config1'])}")

    if diff_info['missing_in_config2']:
        logger.info(f"  在config1中缺失的字段: {', '.join(diff_info['missing_in_config2'])}")

    if diff_info['different_keys']:
        logger.info(f"  不同字段的详细对比:")
        for key, diff in diff_info['different_keys'].items():
            if diff['type'] == 'nested_object':
                logger.info(f"    - {key}: {diff['summary']}")
            else:
                logger.info(f"    - {key}: config1={diff['config1_value']}, config2={diff['config2_value']}")

    logger.info()


def merge_page_lists(page_list1: List[Any], page_list2: List[Any]) -> List[Any]:
    """合并两个 pageList 数组 - 简单拼接模式"""
    return page_list1 + page_list2
