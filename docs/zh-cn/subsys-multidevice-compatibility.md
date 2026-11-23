# 多设备兼容配置子系统

## 概述

多设备兼容子系统位于 OpenHarmony 系统服务层，通过兼容配置中心部件统一管理系统侧兼容配置与应用侧开发者配置，为同一应用在直板手机、折叠屏、平板、2in1 等不同设备形态上以不同窗口模式、布局或输入方式运行提供配置支撑。

子系统向下依赖包管理、事件通知、系统服务管理、账户子系统及分布式数据库等配套服务，向上为窗口、ArkUI、相机等模块提供配置查询接口。

### 适用范围

本指导介绍多设备兼容子系统的配置管理、使用与开发方式，内容涵盖系统侧配置维护、应用侧 easyGo 配置、功能调用方接入及子系统源码开发。

### 基本概念及包含关系

- **子系统与部件**：兼容配置中心部件属于多设备兼容子系统，包含 `compconfigclient` 与 `compconfigservice` 两个模块。
- **系统预置配置**：位于 `/system/etc/multDeviceCenter/`。
- **easyGo 配置**：应用在 `easy_go.json` 中声明的适配选项，由子系统通过包管理服务读取。
- **配置元数据**：`config_meta.json`，声明 `appSpaceVisibleKeys`、`excludeProductSeries` 等。
- **easyGoMapping**：通过固定字段 `systemConfigName` 声明开发者字段与系统配置 Key 的关联关系；存在关联时应用配置优先。

### 约束限制

- 子系统需在完整 OpenHarmony 源码环境中编译，开发语言 C++17 及以上。
- 源码落位：`foundation/multidevicecompatibility/compatibility_config_center/`。
- 子系统将合并后的配置持久化至本地 SQLite 数据库。
- 子系统不定义配置字段的业务含义，字段含义由使用方与提供方协商确定。

### 环境配置

- 准备完整 OpenHarmony 源码环境，依赖关系见 `bundle.json`。
- 在产品或芯片方案工程中通过部件依赖引入构建目标，写法以所属产品工程规范为准。
- 准备设备调试环境及 `hdc` 调试工具。

## 配置规则

子系统按以下规则管理配置：

- **配置来源**：系统预置配置与应用 easyGo 配置；存在关联关系的应用 easyGo 配置项优先级高于系统预置配置。
- **文件配套**：`config_meta.json` 中每个 `configName` 必须对应同名 `<configName>.json`。
- **可见性**：仅 `appSpaceVisibleKeys` 中登记的 Key 会通过 `AppSpaceCompConfigReader` 和 `CompConfigReadUtil::GetConfigByApp` 返回给应用进程。
- **设备过滤**：`excludeProductSeries` 指定在哪些设备形态下跳过该配置文件。
- **版本控制**：`version.txt` 决定是否重新导入；新增或修改配置后必须更新版本号。

## 使用指导

子系统的使用涉及编译构建、系统侧配置维护、应用侧 easyGo 配置声明、功能调用方 Inner API 接入及子系统源码开发等场景。其中：

- **编译构建**：在 OpenHarmony 源码根目录编译 `compatibility_config_center` 目标，并可按需编译测试目标（如 `compconfigcenter_services_test`）。
- **系统侧配置维护**：按配置规则维护 `<configName>.json`、`config_meta.json` 与 `version.txt`。
- **应用侧 easyGo 配置**：应用在 `easy_go.json` 中声明适配选项，无需修改子系统代码。
- **功能调用方接入**：系统进程推荐使用 `SystemCompConfigReader`，应用进程推荐使用 `AppSpaceCompConfigReader`，一次性查询可使用 `CompConfigReadUtil`；调用前需等待服务数据初始化完成并检查返回错误码。
- **服务开发方**：inner API 接口位于 `clients/native/`，数据获取、更新、存储等 SA 主逻辑位于 `services/`，设备信息与日志等公共能力位于 `utils/`。

编译命令、配置项与配置文件维护步骤、接口选型与调用示例、服务开发改动落点等详细说明，请参见[兼容配置中心说明文档](https://gitcode.com/openharmony/multidevicecompatibility_compatibility_config_center/blob/master/README_zh.md)。

## 常见问题

1. **新增配置后未生效**：检查 `version.txt` 是否已更新。
2. **应用读不到配置项**：检查该 Key 是否已加入 `appSpaceVisibleKeys`。
3. **查询返回服务未就绪**：等待服务数据初始化完成后再查询，并检查返回错误码。
4. **系统预置配置未加载**：确认 `config_meta.json` 与 `<configName>.json` 同时存在且条目名一致。

## 相关仓

[兼容配置中心](https://gitcode.com/openharmony/multidevicecompatibility_compatibility_config_center)
