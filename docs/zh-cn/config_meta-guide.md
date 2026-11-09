# config_meta.json内容说明

## config_meta.json内容概览

config_meta.json 是一个解析预置配置、更新数据库的指导文件，放置在配置目录下。
config_meta.json 文件结构如下

```json
{   
    "预置配置文件名1": { // 注意此处预置配置文件名不包含.json扩展名，
        "excludeProductSeries": [ // 用于标注当前预置配置文件在哪类机型上不使能
            "fold_status.json中代表产品折叠形态的字符串",
            "取值如WIDE_FOLD，LARGE_FOLD等"
        ],
        "appSpaceVisibleKeys": [ // 用于标注当前预置配置文件的哪些字段对于AppSpaceCompConfigReader类和GetConfigByApp函数可见
            "预置配置中被写入SQLite数据表中 key_name列 的字符串",
            "预置配置中另一个被写入SQLite数据表中 key_name列 的字符串"
        ],
        "easyGoMapping" : {
            "displayModeOptions": {
                "systemConfigName": "modeOptions"
            }
        }
        // displayModeOptions 为 easyGO中的字段
        // modeOptions为预置配置中的字段
    },
    "预置配置文件名2": { // 注意此处预置配置文件名不包含.json扩展名
        ...
    }
}
```

## config_meta.json中appSpaceVisibleKeys字段与数据库is_app_space_visible列的赋值规则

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
| com.bundle.name                               | 0                                                                                    | somKey                                     | `{`<br/>`    "number": 1`<br/>`}`              |
| com.bundle.name                               | 1                                                                                    | anotherKey                                 | `{`<br/>`    "bool": true`<br/>`}`             |

### config_meta.json中excludeProductSeries字段与预置配置使能范围控制

每台设备都可以通**过const.window.foldscreen.type这个系统参数的（被逗号分割的）首个数字获得它对应的**​**折叠屏类型**​**，命令如下：**

```powershell
hdc shell param get const.window.foldscreen.type
```

目前版本不同**折叠屏类型**取值对应的字符串关系如下：

```json
{
    "0": "NO_FOLD",
    "1": "LARGE_FOLD",
    "2": "MINI_FOLD",
    "3": "OUTER_FOLD",
    "4": "MINI_SQUARE_FOLD",
    "5": "PC_FOLD",
    "6": "TRI_FOLD",
    "7": "WIDE_FOLD",
    "8": "TRI_FOLD_2"
}
```

excludeProductSeries字段内填写对应的**折叠屏类型**即可让当前预置配置在对应设备上去使能。

**下面举例说明：**

假设 一个 config_meta.json文件内容如下，

```json
{
    "forcesplit_applist": {
        "excludeProductSeries": [
            "NO_FOLD" // NO_FOLD代表屏幕不可折叠的设备
        ]
    },
    "logic_device_applist": {
    }
}
```

则这个配置在直板机上，会使得forcesplit_applist.json去使能，只留 logic_device_applist.json会被写入数据表。

其他折叠设备类型上，forcesplit_applist.json 与 logic_device_applist.json 均会被写入数据表。

特别的，如果一个预置配置不会被写入数据表，则easy_go.json中与预置配置对应的部分也不会被写入数据表；
也即，excludeProductSeries同时管控预置配置与（有预置配置对应条目的）easyGO条目的生效范围。
