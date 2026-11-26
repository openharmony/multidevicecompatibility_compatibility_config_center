# 多设备兼容配置中心的知识地图


多设备兼容配置中心包括客户端和服务端两个模块。

## 多设备兼容配置中心的客户端介绍

客户端只承担了读取配置的工作，具体信息可以参考[接口调用说明](api-guide.md)。


## 多设备兼容配置中心的服务端介绍

服务端负责配置的读取、合并和写入。

读取来源包括[系统预置配置](config-file-guide.md)与应用的[easyGo配置](easyGo-configuration-guide.md)，两者的字段通过[config_meta.json](config_meta-guide.md)产生关联。

两个来源的配置会在进行[合并](config-merging-guide.md)后写入到[数据库](database-guide.md)中，并发出对应的[自定义事件](common-event-guide.md)。

服务端的整体运行流程以及一些常见的下游读取时机，可以参考[流程图](workflow-guide.md)。