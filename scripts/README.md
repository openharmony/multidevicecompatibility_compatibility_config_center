# 配置转换工具

## 功能概述
- **forcesplit 配置转换**：将 `apps` 数组格式的老配置转换为新格式
- **页面级配置合并**：合并多个页面级配置文件（竖屏、DPI等）
- **未映射字段收集**：自动记录原始配置中未进行字段映射的键

## 目录结构

```
scripts/
├── config_converter.py         # 核心转换逻辑
└─ process_all_configs.py      # 批量处理入口
```

### 输入文件说明

| 文件 | 说明 |
|------|------|
| `configs/forcesplit_applist.json` | forcesplit 应用配置，JSON 格式，包含 `apps` 数组 |
| `configs/apps_page_level_config_verticaldisplay.json` | 页面级配置-竖屏 |
| `configs/apps_page_level_config_dpi.json` | 页面级配置-DPI |

### 输出文件说明

输出文件名遵循参数仓默认命名规则，**不建议修改**，输出文件路径可以按需修改。生成的输出文件包括：

| 文件                                          | 说明 |
|---------------------------------------------|------|
| `configConverted/forcesplit_applist.json`   | forcesplit 转换结果 |
| `configConverted/apps_page_level_configs.json` | 页面级配置合并结果 |
| `configConverted/no_mapping_forcesplit_applist.json` | 未映射字段收集结果 |

## 操作步骤

### 1. 配置要处理的配置文件

编辑 `process_all_configs.py` 的 `process_all_configs()` 函数：

#### forcesplit 配置（调用 `convert_forcesplit_file()` 函数）

```python
forcesplit_configs_to_process = [
    {
        "name": "forcesplit配置",           # 任务名称（用于日志显示）
        "input": "configs/forcesplit_applist.json",    # 输入文件路径
        "output": "configConverted/forcesplit_applist.json",  # 输出文件路径
        "array": "apps",                   # JSON中数据数组的key
        "key": "name"                      # 用于标识每条记录的key
    }
]
```

#### 页面级配置（调用 `merge_configs_and_convert()` 函数）

```python
page_level_configs_to_process = [
    {
        "input": [                          # 多个输入文件（会合并）
            "configs/apps_page_level_config_verticaldisplay.json",
            "configs/apps_page_level_config_dpi.json"
        ],
        "output": "configConverted/apps_page_level_configs.json",  # 输出文件路径
    }
]
```

### 2. 执行转换

```bash
cd scripts
python process_all_configs.py
```

### 3. 查看结果

查看 `configConverted/` 目录下生成的文件。

## 添加新的配置

### 添加新的 forcesplit 配置

在 `forcesplit_configs_to_process` 列表中添加新配置项：

```python
forcesplit_configs_to_process = [
    {
        "name": "forcesplit配置",
        "input": "configs/forcesplit_applist.json",
        "output": "configConverted/forcesplit_applist.json",
        "array": "apps",
        "key": "name"
    },
    {
        "name": "新配置",                    # 新增配置项
        "input": "configs_1/forcesplit_applist.json",  # 新输入文件
        "output": "configConverted_1/forcesplit_applist.json",
        "array": "apps",
        "key": "name"
    }
]
```

### 添加新的页面级配置

在 `page_level_configs_to_process` 列表中添加新配置项：

```python
page_level_configs_to_process = [
    {
        "input": [
            "configs/apps_page_level_config_verticaldisplay.json",
            "configs/apps_page_level_config_dpi.json"
        ],
        "output": "configConverted/apps_page_level_configs.json",
    },
    {
        "input": [                           # 新增配置项
            "configs_1/apps_page_level_config_verticaldisplay.json",
            "configs_1/apps_page_level_config_dpi.json"
        ],
        "output": "configConverted_1/apps_page_level_configs.json",
    }
]
```
