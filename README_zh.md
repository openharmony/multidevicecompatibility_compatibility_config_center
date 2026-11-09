# 兼容配置中心

[English](./README.md) | 简体中文

## 简介

**兼容配置中心（Compatibility Config Center）**是系统的基础部件，用于统一管理**系统兼容配置**与**应用开发者配置**，为应用在多种设备上的兼容运行提供配置支撑。

该组件负责 ROM 预置配置、手动放置的配置与应用 easyGo 配置的加载，合并后持久化至 SQLite 数据库。数据库中的配置信息通过客户端接口对外暴露。

**典型场景**：同一个应用需要在直板手机、折叠屏手机、平板电脑、个人电脑等设备上以不同的窗口模式、布局或输入方式运行。系统侧提供默认兼容配置（通过ROM 预置或手动更新的方式提供），应用开发者在 easyGo 中声明自身的适配选项，兼容配置中心将两者合并，窗口、ArkUI、相机等模块在运行时按 Bundle Name 和配置 Key 查询对应的配置信息，以决定应用的运行行为。

### 角色分工

| 角色 | 典型身份 | 需要做什么 |
| --- | --- | --- |
| 配置提供方 | 模块兼容信息配置人员 | 在配置目录更新 `config_meta.json`、各配置 JSON、`version.txt`；在 `config_meta.json` 中声明 `namespace`、`appSpaceVisibleKeys`、`excludeProductSeries` 等配置字段；配置变更时需同步更新 `version.txt` 以触发重新加载。具体步骤见[配置提供方指南](#配置提供方指南)。 |
| 服务开发方 | 兼容配置中心模块开发者 | 扩展本仓库源码：新增客户端接口、新增配置文件读取、新增合并规则、扩展存储或事件订阅。具体步骤见[服务开发指南](#服务开发指南)。 |
| 应用开发者 | 三方应用开发者 | 在应用 Profile（`EASY_GO_PROFILE`）中声明easyGo兼容适配选项（如 `cameraOptions`、`displayModeOptions` 等）。具体步骤见[easyGo兼容配置选项](docs/zh-cn/easyGo-configuration-guide.md) |
| 功能调用方 | 系统服务 | 根据业务场景选择客户端接口；按 Bundle Name 和配置 Key 查询；检查返回错误码。具体步骤见[API调用指引](docs/zh-cn/api-guide.md) |

### 核心能力

**配置管理服务**
- 以系统服务进程（`compatibility_config_center`）形式运行，在系统开机和应用安装/更新时启动。
- 启动后，按设备类型加载系统配置和应用配置，将两者合并，写入本地数据库。

**客户端查询接口**
- **SystemCompConfigReader**：推荐在系统模块中使用，内置配置缓存与变更订阅，支持按配置 Key 批量查询。调用方需先构造对象并调用 `Init()`，之后可反复调用 `GetConfig()`；配置更新由客户端库自动刷新缓存。
- **AppSpaceCompConfigReader**：推荐在应用进程中使用，仅返回对当前应用可见（app-space visible）的配置项。调用方需在进程启动阶段调用一次静态 `Init()`，之后通过静态 `GetConfig()` 查询。
- **CompConfigReadUtil**：无内置缓存的工具类，适合一次性查询或由调用方自行管理缓存。调用方直接发起查询，并自行决定缓存与刷新策略。

**API 暴露**

- **Inner API（C++）**：头文件位于[`interfaces/inner_api/clients/include/`](interfaces/inner_api/clients/include/)。


## 架构说明
### 兼容配置中心模块在OpenHarmony整体架构中的位置
![alt text](docs/zh-cn/figures/image-4.png)
兼容配置中心模块属于OpenHarmony系统服务层中的多设备兼容子系统。

### 兼容配置中心0层架构
![alt text](docs/zh-cn/figures/image-5.png)
兼容配置中心模块依赖包管理、公共事件、账户子系统及分布式数据库，对ArkUI、窗口、相机框架等系统模块提供服务。

### 兼容配置中心1层架构
![alt text](docs/zh-cn/figures/image-2.png)
兼容配置中心模块分为服务端和客户端两部分，通过服务端对外提供两个系统公共事件及一个系统参数，通过客户端对外提供3个Inner API接口。

### 兼容配置中心2层架构
![alt text](docs/zh-cn/figures/image-3.png)
兼容配置中心模块对其他模块依赖关系如上图。

### 模块概览

| 模块 | 路径 | 说明 |
| --- | --- | --- |
| SA 服务 | [`services/core/`](services/core/) | 服务主逻辑、Bundle 与配置处理器 |
| 存储层 | [`services/storage/`](services/storage/) | SQLite 数据库操作 |
| 数据解析 | [`services/data_parser/`](services/data_parser/) | 配置解析与合并处理器 |
| 配置合并 | [`services/merge_config/`](services/merge_config/) | 核心配置合并逻辑与 Bundle 刷新 |
| Native 客户端 | [`clients/native/`](clients/native/) | C++ 客户端实现 |
| 工具类 | [`utils/`](utils/) | 工具类 |
| Inner API | [`interfaces/inner_api/clients/`](interfaces/inner_api/clients/) | 对外 C++ 头文件 |
| Init 配置 | [`etc/`](etc/) | init 进程服务配置 |
| SA Profile | [`sa_profile/`](sa_profile/) | System Ability 配置（SA 8620） |

## 编译构建

兼容配置中心是系统部件，需在完整OpenHarmony源码环境中编译。

### 源码落位

本模块位于系统源码树中：

```text
foundation/multidevicecompatibility/compatibility_config_center/
```

依赖关系见[`bundle.json`](bundle.json)。

### 产品集成

在产品或芯片方案工程中，通过部件依赖引入构建目标。具体依赖写法以所属发行版或产品工程的部件集成规范为准。

### 编译目标

在 OpenHarmony 源码根目录执行编译命令：

```text
./build.sh --product-name rk3568 --ccache --build-target compatibility_config_center
```

| 参数 | 含义 |
| --- | --- |
| `--product-name` | 产品名，如 `rk3568` |
| `--ccache` | 启用编译缓存，加速重复编译 |
| `--build-target` | 编译目标组件名 |

## 开发指南

兼容配置中心提供C++ Inner API进行查询。

### Inner API（C++）

头文件位于[`interfaces/inner_api/clients/include/`](interfaces/inner_api/clients/include/)。

| 接口 | 适用场景 | 主要方法 |
| --- | --- | --- |
| `SystemCompConfigReader` | 推荐在系统进程中使用，使用缓存与变更订阅 | `Init(keys)` / `GetConfig(bundleName, keys?)` |
| `AppSpaceCompConfigReader` | 推荐在应用进程中使用，读取应用空间可见配置 | `Init(bundleName)` / `GetConfig(key)` |
| `CompConfigReadUtil` | 一次性查询，调用方自行管理缓存 | `GetConfigByApp(bundleName)` / `GetConfigByKeys(keys)` / `IsFeatureEnable()` |

> **初始化方式差异**：`SystemCompConfigReader` 需先构造对象再调用 `Init()`；`AppSpaceCompConfigReader` 的构造函数已删除，只能通过静态方法 `Init()` 初始化，所有查询方法均为静态调用；`CompConfigReadUtil` 为纯静态工具类，无需初始化。

**选型建议**：

- 系统服务（如窗口、ArkUI 等）需要长期、高频读取多个应用的配置 → 使用 `SystemCompConfigReader`，一次 `Init()` 指定关注的 Key，后续查询走缓存并自动接收变更。
- 运行在应用进程内的子系统只关心自身可见配置 → 使用 `AppSpaceCompConfigReader`，`Init(bundleName)` 一次即可，此处bundleName为本应用的bundleName。
- 初始化时机受限或只需查询有限次 → 使用 `CompConfigReadUtil`，由调用方自行订阅事件并控制缓存刷新。

**SystemCompConfigReader** — 推荐在系统进程中使用：

```cpp
#include "system_comp_config_reader.h"

using namespace OHOS::CompConfigClient;

// Wait for compatibility_config_center service data initialization. Refer to docs/zh-cn/api-guide.md.

SystemCompConfigReader reader;
reader.Init({"namespace:key1", "namespace:key2"});

auto [ret, configMap] = reader.GetConfig("com.example.app");
if (ret == E_OK) {
    // configMap: key -> value
}
```

**AppSpaceCompConfigReader** — 推荐在应用进程中使用：

```cpp
#include "app_space_comp_config_reader.h"

// Wait for compatibility_config_center service data initialization. Refer to docs/zh-cn/api-guide.md.

AppSpaceCompConfigReader::Init("com.example.app");
auto [ret, value] = AppSpaceCompConfigReader::GetConfig("namespace:key1");
```

**CompConfigReadUtil** — 无缓存一次性查询：

```cpp
#include "comp_config_read_util.h"

// Wait for compatibility_config_center service data initialization. Refer to docs/zh-cn/api-guide.md.

// Remember to register and utilize custom.event.AppCompConfigChange on your own.
auto [ret, appConfig] = CompConfigReadUtil::GetConfigByApp("com.example.app");

// Remember to register and utilize custom.event.CompConfigChange on your own.
auto [ret2, multiAppConfig] = CompConfigReadUtil::GetConfigByKeys({"key1", "key2"});
bool enabled = CompConfigReadUtil::IsFeatureEnable();
```

### 配置提供方指南

配置提供方的工作只涉及配置文件，不涉及代码。

#### 一、新增配置项

适用于复用已有配置文件，只增加一个可被查询的配置项。

1. 在对应 `<configName>.json` 的目标 Bundle 下增加 Key/Value，无需新建文件。
2. 若该配置项需要被应用读取，在 `config_meta.json` 对应条目的 `appSpaceVisibleKeys` 中加入该 Key。
3. 在 `config_meta.json` 中的 `easyGoMapping` 中声明开发者字段到系统配置 Key 的映射关系：

   ```json
   {
       "configName": {
           "easyGoMapping": {
               "developerFieldName": {
                   "systemConfigName": "systemKeyName"
               }
           }
       }
   }
   ```
4. 更新 `version.txt` 中的版本号。服务通过版本比较判断是否需要重新加载，版本不变则不会重新导入。

关于预置配置的格式说明及版本比较机制详见[文档](docs/zh-cn/white-list-guide.md)。

#### 二、新增或修改配置文件

适用于引入一份新的配置来源文件，或调整已有文件的内容。

1. 在配置目录（ROM 预置或手动放置目录）新增 `<configName>.json`。文件内容以 Bundle Name 为一级 Key，配置项为二级 Key：

   ```json
   {
       "com.example.app": {
           "someKey": "someValue",
           "anotherKey": 1
       }
   }
   ```

2. 在 `config_meta.json` 中增加同名条目，条目名必须与文件名（不含 `.json`）一致：

   ```json
   {
       "configName": {
           "appSpaceVisibleKeys": ["someKey"],
           "excludeProductSeries": ["WIDE_FOLD"]
       }
   }
   ```

   - `appSpaceVisibleKeys`：声明哪些 Key 对应用可见；未登记时 `AppSpaceCompConfigReader` 读不到。
   - `excludeProductSeries`：在指定设备形态下跳过该配置文件的加载。

3. 更新 `version.txt` 中的版本号。服务通过版本比较判断是否需要重新加载，版本不变则不会重新导入。

### 服务开发指南

本节面向服务开发方（参与本组件开发的开发者），说明在现有分层结构上做功能扩展的步骤。

#### 分层与改动落点

| 需求类型 | 主要改动位置 |
| --- | --- |
| 变更对外查询接口 | `interfaces/inner_api/clients/include/` + `clients/native/` + `clients/clients.versionscript` |
| 变更配置文件读取 | `services/core/src/config_processor.cpp`（读取与元数据解析） |
| 变更配置合并规则 | `services/merge_config/`（`ConfigMetaHelper`、`ConfigMerger`） |
| 变更单 Bundle 增量刷新逻辑 | `services/merge_config/src/single_bundle_update.cpp` |
| 变更存储表或字段 | `services/storage/`（`*_dao.h`、`comp_config_storage.cpp`） |
| 变更事件订阅或启动流程 | `services/core/src/comp_config_service.cpp` |
| 变更公共能力（设备信息获取、日志打印） | `utils/` |

### 配置存储路径

| 类型 | 路径 |
| --- | --- |
| ROM 预置 | `/system/etc/multDeviceCenter/` |
| 手动放置 | `/data/service/el1/public/update/param_service/install/system/etc/multDeviceCenter/` |
| 运行时持久化 | `/data/service/el1/public/multidevicecompatibility/compatibility_config_center/` |

手动放置指由开发者或运维人员按需将配置文件放入上述目录，服务启动或配置刷新时会一并加载并参与合并。

关键文件：`config_meta.json`（配置元数据）、`version.txt`（版本号）。

### 服务进程与启动机制

- **进程名**：`compatibility_config_center`
- **SA ID**：8620
- **配置文件**：[`sa_profile/compatibility_config_center.json`](sa_profile/compatibility_config_center.json)、[`etc/compatibility_config_center.cfg`](etc/compatibility_config_center.cfg)

服务默认在系统启动和包管理发出公共事件（`PACKAGE_ADDED`、`PACKAGE_CHANGED`、`PACKAGE_INSTALLATION_STARTED`）时进行配置更新。

详细执行流程见[流程图](docs/zh-cn/workflow-guide.md)。

### 错误码

返回值 `0`（`E_OK`）表示成功，其它返回值表示失败。错误码定义见 [`client_interface_public.h`](interfaces/inner_api/clients/include/client_interface_public.h)。

### 运行测试

测试目标定义见各子目录`BUILD.gn`及[`bundle.json`](bundle.json) 中的`test`字段。

以性能测试为例，在 OpenHarmony 源码根目录执行编译命令：

```text
./build.sh --product-name rk3568 --ccache --build-target compconfigcenter_services_test
```

其中 `--product-name` 指定产品名，`--build-target` 指定测试目标。

| 测试目标 | 含义 |
| --- | --- |
| `compconfigcenter_services_test` | 服务端测试 |
| `compconfigcenter_utils_test` | 工具类测试 |
| `compconfigcenter_clients_test` | 客户端测试 |

将编译产物 `compconfigcenter_services_test` 置于对应的设备中，在所在目录下执行：

```text
hdc shell compconfigcenter_services_test
```

## 目录

```text
compatibility_config_center/
├── bundle.json                 # 组件描述与编译目标
├── compconfigcenter.gni        # 路径常量与编译开关
├── hisysevent.yaml             # 系统事件定义
├── OAT.xml                     # 开源合规扫描配置
├── clients/                    # Native客户端库 (libcompconfigclient.z.so)
│   └── native/
├── services/                   # SA服务实现
│   ├── core/                   # 配置处理主流程
│   ├── storage/                # SQLite存储层
│   ├── data_parser/            # 配置解析与合并处理器
│   └── merge_config/           # 核心配置合并与Bundle刷新
├── interfaces/
│   └── inner_api/clients/      # C++对外头文件
├── utils/                      # 版本、设备等工具
├── etc/                        # init进程配置
├── sa_profile/                 # SA配置文件
├── scripts/                    # 处理脚本
├── test/                       # 测试公共依赖
└── test_tools/                 # 冒烟测试
```

## 约束

- **开发语言**：C++17及以上
- **版本说明**：本组件随 OpenHarmony 主干（master）演进，未单独发布版本号；集成时请以产品所基于的 OpenHarmony 版本为准。

## 参与贡献

欢迎通过 GitCode 提交 Issue 和 Pull Request。提交前请确保代码通过仓内构建与测试，并遵循 OpenHarmony 社区贡献规范。

## 相关仓

[包管理子系统](https://gitcode.com/openharmony/bundlemanager_bundle_framework)<br>
[帐号子系统](https://gitcode.com/openharmony/account_os_account)<br>
[关系型数据库部件](https://gitcode.com/openharmony/distributeddatamgr_relational_store)<br>
[窗口子系统](https://gitcode.com/openharmony/window_window_manager)<br>
[ArkUI开发框架](https://gitcode.com/openharmony/arkui_ace_engine)<br>
**[兼容配置中心](https://gitcode.com/openharmony/multidevicecompatibility_compatibility_config_center)**
