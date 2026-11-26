# 兼容配置中心的自定义公共事件

## 限制条件（必读）

**注意：配置中心在更新数据时使用BMS接口获取bundle数据，如果这些接口的返回时间超过一些预设值，配置中心会触发重试机制，并按需先行下发一个带有失败标志的自定义事件。**

## 1、兼容配置中心的自定义事件简介

普通的三方应用（例如微博）、系统应用、元服务、hap、hsp包安装后

数据表 t_processed_config 和 t_app_version 会被更新

数据表更新成功后，兼容配置中心会发布2个自定义公共事件

1）用于更新SystemCompConfigReader类的缓存的CompConfigChange事件（事件名：custom.event.CompConfigChange）

2）用于更新AppSpaceCompConfigReader类的缓存的AppCompConfigChange事件（事件名：custom.event.AppCompConfigChange）

## 2、兼容配置中心的自定义事件包含的内容

事件会包含被安装应用的bundleName

事件的parameters中，包含 __result_code、__has_change 和 业务相关的兼容配置

| 参数字段 | 参数值 | 说明 |
| --- | --- | --- |
| __target_bundle_name | CompConfigChange事件的目标bundleName | 这个键只在CompConfigChange事件中才有 |
| __result_code | 0或1或2或3 | __result_code 为0，代表业务流程顺利完成；__result_code 为1，代表包管理接口调用失败；__result_code 为2，代表被处理的应用是系统应用；__result_code 为3，代表服务端内部错误 |
| __has_change | true或false | __has_change为true，代表数据表已被更新；__has_change为false，代表数据表未被更新；只有__has_change为true时，才会携带兼容配置 |

CompConfigChange事件携带该应用在t_processed_config数据表中的所有的兼容配置

AppCompConfigChange事件携带该应用在t_processed_config数据表中 is_app_space_visible 为 1 的兼容配置

![](./figures/b8ffa49c3cff47e2ba1468aec8bdc310.png)

## 3、兼容配置中心的自定义事件举例

**举例：一个包名为 com.aa.bb 的三方应用被安装时***

t_processed_config数据表被更新后，如下所示

| **bundle_name**​**类型为 TEXT** | **is_app_space_visible**​**类型为 INTEGER**​**值为 0 或 1** | **key_name**​**类型为 TEXT** | **value**​**类型为 TEXT** |
| ----------------------------------------------- | ------------------------------------------------------------------------------------ | -------------------------------------------- | ---------------------------------------- |
| com.aa.bb                                     | 1                                                                                  | modeOptions                                | `{`<br/>`    "wideWindowMode": 6`<br/>`}`      |
| com.aa.bb                                     | 0                                                                                  | anotherOptions                             | `{`<br/>`    "someKey": 1`<br/>`}`             |

CompConfigChange事件的内容如下

```json
{
    "event": "custom.event.CompConfigChange",
    "bundleName": "com.aa.bb",
    "parameters": {
        "__result_code": 0,
        "__has_change": true,
        "__target_bundle_name": "com.aa.bb",
        "modeOptions": {
            "wideWindowMode": 6
        },
        "anotherOptions": {
            "someKey": 1
        }
    }
}
```

AppCompConfigChange事件的内容如下

```json
{
  "event": "custom.event.AppCompConfigChange",
  "bundleName": "com.aa.bb",
  "parameters": {
    "__result_code": 0,
    "__has_change": true,
    "modeOptions": {
      "wideWindowMode": 6
    }
  }
}
```

**举例：不会被兼容配置中心处理的应用被安装时***

CompConfigChange事件的内容如下

```json
{
    "event": "custom.event.CompConfigChange",
    "bundleName": "com.system.app",
    "parameters": {
        "__target_bundle_name": "com.system.app",
        "__result_code": 2, // 注意这里的__result_code和上面会被兼容配置中心处理的应用的code不同
        "__has_change": false
    }
}
```

AppCompConfigChange事件的内容如下

```json
{
    "event": "custom.event.AppCompConfigChange",
    "bundleName": "com.system.app",
    "parameters": {
        "__result_code": 2,
        "__has_change": false
    }
}
```

* 兼容配置中心的应用处理范围，另请参阅本文【兼容配置中心处理的应用范围】内容
