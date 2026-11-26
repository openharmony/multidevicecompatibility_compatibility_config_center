# config_meta.json内容说明

config_meta.json 是用于解析预置配置、更新数据库的指导文件，解析时需放置在预置配置目录（/system/etc/multDeviceCenter/）下。

## config_meta.json内容概览

config_meta.json 文件结构如下：

```json
{   
    "预置配置文件名1": { // 注意此处预置配置文件名不包含.json扩展名，
        "appSpaceVisibleKeys": [ // 用于标注当前预置配置文件的哪些字段对于AppSpaceCompConfigReader类和GetConfigByApp函数可见
            "预置配置中被写入SQLite数据表中 key_name列 的字符串",
            "预置配置中另一个被写入SQLite数据表中 key_name列 的字符串"
        ],
        "easyGoMapping" : {
            "displayModeOptions": {
                "systemConfigName": "modeOptions"
            }
        }
        // displayModeOptions 为 easyGo中的字段
        // modeOptions为系统预置配置中的字段
    },
    "预置配置文件名2": { // 注意此处预置配置文件名不包含.json扩展名
        ...
    }
}
```
示例结构中`预置配置文件名1`为变量名称，说明该配置文件的配置解析情况，如此处变量命名为 `applist` 则属于说明配置目录下 `applist.json` 配置文件的解析逻辑；

`appSpaceVisibleKeys` 为固定名称字段，用于标注当前预置配置文件的哪些字段对于AppSpaceCompConfigReader类和GetConfigByApp函数可见；

`easyGoMapping` 为固定名称字段，用于明确标识需要合并的预置配置字段与easyGo字段的匹配关系。`easyGoMapping`内的配置，其key名称为easyGo中的字段名，内部的`systemConfigName`字段的值为这个easyGo字段对应的系统预置配置的字段名。

以上述示例为例，其中
```json
"easyGoMapping" : {
    "displayModeOptions": {
        "systemConfigName": "modeOptions"
    }
}
```
表示系统预置配置中的displayodeOptions和easyGo配置中的modeOptions建立关联关系。


## config_meta.json中appSpaceVisibleKeys字段与数据库is_app_space_visible列的关联

数据库中is_app_space_visible列的数据来源于 config_meta.json。

**假设预置配置 compat_applist.json 内容如下：**

```json
{
    "com.bundle.name": {
        "KeyA": {
            "number": 1
        },
        "KeyB": { // 注意这个KeyB的名字出现在下面【appSpaceVisibleKeys】字段内了
            "bool": true
        }
    }
}
```

**假设 config_meta.json 如下：**

```json
{
    "compat_applist": {
        "appSpaceVisibleKeys": [
            "KeyB" // 重点关注这个key
        ]
    }
}
```

**则由于：**

**KeyA不在** "appSpaceVisibleKeys"数组中，因此 KeyA的 is_app_space_visible 列赋值为 0

**KeyB在** "appSpaceVisibleKeys"数组中，因此 KeyB 的 is_app_space_visible 列赋值为 1

**​ 产生如下结果：**

| **bundle_name**​**类型为 TEXT** | **is_app_space_visible**​**类型为 INTEGER**​**取值为 0 或 1** | **key_name**​**类型为 TEXT** | **value**​**类型为 TEXT** |
| ----------------------------------------------- | -------------------------------------------------------------------------------------- | -------------------------------------------- | ---------------------------------------- |
| com.bundle.name                               | 0                                                                                    | keyA                                     | `{`<br/>`    "number": 1`<br/>`}`              |
| com.bundle.name                               | 1                                                                                    | keyB                                 | `{`<br/>`    "bool": true`<br/>`}`             |

