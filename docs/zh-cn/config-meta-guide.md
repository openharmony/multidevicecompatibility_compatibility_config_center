# config_meta.json内容说明

config_meta.json是用于解析预置配置、更新数据库的指导文件，解析时需放置在预置配置目录（/system/etc/multDeviceCenter/）下。

## config_meta.json内容概览

config_meta.json文件结构如下：

```json
{
    "预置配置文件名1": { // 注意此处预置配置文件名不包含.json扩展名
        "appSpaceVisibleKeys": [ // 用于标注当前预置配置文件的哪些字段对于AppSpaceCompConfigReader类和GetConfigByApp函数可见
            "预置配置中被写入SQLite数据表中key_name列的字符串",
            "预置配置中另一个被写入SQLite数据表中key_name列的字符串"
        ],
        "easyGoMapping" : {
            "displayModeOptions": {
                "systemConfigName": "modeOptions"
            }
        }
        // displayModeOptions为easyGo中的字段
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
表示easyGo配置中的displayModeOptions和系统预置配置中的modeOptions建立关联关系。


## config_meta.json中appSpaceVisibleKeys字段与数据库is_app_space_visible列的关联

数据库中is_app_space_visible列的数据来源于config_meta.json。

**假设预置配置compat_applist.json内容如下：**

```json
{
    "com.bundle.name": {
        "keyA": {
            "number": 1
        },
        "keyB": { // 注意这个keyB的名字出现在下面【appSpaceVisibleKeys】字段内了
            "bool": true
        }
    }
}
```

**假设config_meta.json如下：**

```json
{
    "compat_applist": {
        "appSpaceVisibleKeys": [
            "keyB" // 重点关注这个key
        ]
    }
}
```

**则由于：**

**keyA不在**："appSpaceVisibleKeys"数组中，因此keyA的is_app_space_visible列赋值为0

**keyB在**："appSpaceVisibleKeys"数组中，因此keyB的is_app_space_visible列赋值为1

**产生如下结果：**

| **bundle_name**<br/>**类型为TEXT** | **is_app_space_visible**<br/>**类型为INTEGER**<br/>**取值为0或1** | **key_name**<br/>**类型为TEXT** | **value**<br/>**类型为TEXT**            |
| ----------------------------- | ------------------------------------------------------- | -------------------------- | ---------------------------------- |
| com.bundle.name               | 0                                                       | keyA                       | `{`<br/>`    "number": 1`<br/>`}`  |
| com.bundle.name               | 1                                                       | keyB                       | `{`<br/>`    "bool": true`<br/>`}` |

