# 兼容配置中心的数据库格式说明

数据库中有3张数据表，具体说明如下。

## t_processed_config

名为t_processed_config的数据表，存储着 **已安装的三方应用​**的兼容配置。兼容配置中心的inner API接口查询的也是这张数据表中的数据。

| **bundle_name**​**类型为 TEXT** | **is_app_space_visible**​<br/>**类型为 INTEGER**<br/>​**值为 0 或 1** | **key_name**<br/>​**类型为 TEXT** | **value**<br/>​**类型为 TEXT** |
| ----------------------------------------------- | ------------------------------------------------------------------------------------ | -------------------------------------------- | ---------------------------------------- |
| com.example.aaa                               | 1                                                                                  | contextMenuOptions                               | `{`<br/>`　"rightMouse2LongPress": true,`<br/>`　"needTransferComponent": ["RenderNode"]`<br/>&nbsp;&nbsp;`}`               |
| com.example.bbb                               | 0                                                                                  | multiModalInputOptions                           | `{`<br/>&nbsp;&nbsp;`    "mouse2TouchEventMode": "disabled"`<br/>`}`               |

其中 【is_app_space_visible】列的内容来自[config_meta.json](config_meta-guide.md)中的【appSpaceVisibleKeys】字段，用于控制按照应用维度查询的[接口](api-guide.md)，所能得到的数据范围。

## t_raw_system_config

数据表 t_raw_system_config，存储着所有系统预置配置，这张表的内容与应用是否安装无关。

| **bundle_name**<br/>​**类型为TEXT** | **value**<br/>​**类型为TEXT**​<br/>**某个应用的所有预置配置** |
| ---------------------------------------------- | ----------------------------------------------------------------------- |
| com.example.aaa                              | `{`<br/>`　"contextMenuOptions": {`<br/>`　　"rightMouse2LongPress": true,`<br/>`　　"needTransferComponent": ["RenderNode"]`<br/>`　}`<br/>`}`|
| com.example.bbb                              | `{`<br/>`　"multiModalInputOptions": {`<br/>`　　"mouse2TouchEventMode": "disabled"`<br/>`　}`<br/>`}`|

## t_app_version

数据表 t_app_version，存储着**已安装的三方应用**的版本信息。

| **bundle_name**<br/>​**类型为TEXT** | **version_code**<br/>​**类型为INTEGER** | **has_profile_override**​<br/>**类型为INTEGER**<br/>​**0代表应用没有接入easy_go.json**<br/>​**1代表应用接入easy_go.json** |
| ---------------------------------------------- | -------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------- |
| com.example.aaa                              | 1000000                                          | 1                                                                                                                                         |
| com.example.bbb                              | 1000001                                          | 0                                                                                                                                         |
