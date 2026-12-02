# 系统预置配置和easyGo配置的合并策略

三方应用配置（来自[easy_go.json](easyGo-configuration-guide.md)，通过包管理接口获取）优先级高于系统配置（来自[预置配置](config-file-guide.md)，通过读取配置文件方式获取）。

__合并规则为：针对相同的配置项，优先使用应用的easyGo配置项；应用没有的配置项，以系统配置项为准__

**举例说明**

easy_go.json如下

```json
{
    "common": {
        "numKeyOptions": {
            "autoConsumeNumKeysAndInsert": true
        },
        "contextMenuOptions": {
            "rightMouse2LongPress": false
        }
    }
}
```

系统预置配置keyboardmouse_applist.json如下

```json
{
    "com.bundle.name": {
        "multiModalInputOptions": {
            "mouse2TouchEventmode": "disabled"
        },
        "contextMenuOptions": {
            "rightMouse2LongPress": true,
            "needTransferComponent": ["All"]
        }
    }
}
```

如果 easyGo 和 预置配置 如上所示，那么t_processed_config数据表会包含如下内容

| **bundle_name**​**类型为 TEXT** | **is_app_space_visible**​**类型为 INTEGER**​**取值为 0 或 1** | **key_name**​**类型为 TEXT** | **value**​**类型为 TEXT**            | **含义说明**                                                   |
| ----------------------------------------------- | -------------------------------------------------------------------------------------- | -------------------------------------------- | --------------------------------------------------- | ---------------------------------------------------------------------- |
| com.bundle.name                               | 1                                                                                    | multiModalInputOptions                     | `{`<br/>`    "mouse2TouchEventMode": "disabled"`<br/>`}`  | multiModalInputOptions只存在于预置配置中，以预置配置为准                 |
| com.bundle.name                               | 0                                                                                    | numKeyOptions                              | `{`<br/>`    "autoConsumeNumKeysAndInsert": true`<br/>`}` | numKeyOptions只存在于easy_go中，以easy_go为准                      |
| com.bundle.name                               | 1                                                                                    | contextMenuOptions                         | `{`<br/>`    "rightMouse2LongPress": false`<br/>`}`       | contextMenuOptions既存在于预置配置中，也存在于easy_go中以easy_go为准 |
