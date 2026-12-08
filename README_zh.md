# 兼容配置中心

[English](./README.md) | 简体中文

## 简介

**兼容配置中心（Compatibility Config Center）**是系统的可选子部件，用于统一管理**系统兼容配置**与**应用开发者配置**，为应用在多种设备上的兼容运行提供能力支撑。兼容配置针对应用在不同屏幕场景下，无需适配即可保障其基础功能正常运行。

该部件负责系统预置配置与应用 easyGo 配置的读取，合并后持久化至 SQLite 数据库。数据库中的配置信息通过客户端接口进行查询。

**典型场景**：同一个应用需要在直板手机、折叠屏手机、平板电脑、个人电脑等设备上大小不一致的屏幕上运行和显示。系统侧提供默认兼容配置（通过系统预置的方式提供），应用开发者在 easyGo 中声明自身的配置项，兼容配置中心将两者合并，窗口、ArkUI、相机等系统子部件在运行和显示时按应用包名（Bundle Name）和配置键值（Key）查询对应的应用配置项信息，以决定应用的运行和显示行为。

| 开发者角色 | 开发场景 |
| --- | --- |
| 系统开发者 | 1、使用兼容配置中心提供的兼容配置项数据时，负责调用兼容配置中心接口(compconfigclient模块)；<br>2、负责维护系统预置配置，包含config_meta.json及系统侧配置文件；<br>3、扩展配置项来源、合并规则、Profile 类型或字段映射、新增业务接口、修改优化存量代码逻辑等业务场景时，负责修改本部件源码； |
| 应用开发者 | 应用开发过程中负责在 easy_go.json 中声明自身的配置项，无需修改系统服务代码 |

### 核心能力

**兼容配置中心接口(compconfigclient模块)**
- 负责为调用本服务能力的服务提供读取配置的接口，接口能力包括：1)根据应用包名查询应用的兼容配置项信息；2)根据配置键值名称查询配置了该键值对应的应用信息。

**兼容配置中心服务(compconfigservice模块)**
- 以系统服务进程（`compatibility_config_center`）形式运行，在系统开机和应用安装/更新时启动。
- 启动后，按设备类型加载系统预置配置和应用自定义配置，将两者合并，写入本地数据库。

## 架构说明
### 兼容配置中心部件在OpenHarmony整体架构中的位置
![alt text](docs/zh-cn/figures/image-4.png)

评估配置服务架构图说明：
- 兼容配置中心部件属于OpenHarmony系统服务层中的多设备兼容子系统。包含compconfigclient和compconfigservice两个模块。

### 模块功能说明

整体架构自上而下划分为应用层、框架层（compconfigclient模块）与系统服务层（系统服务层含compconfigservice模块与配套系统服务）。

* **应用层**
  * **应用**：应用需要完成[easyGo配置](docs/zh-cn/easyGo-configuration-guide.md)，应用安装/更新后通知兼容配置中心服务运行，兼容配置中心服务通过包管理服务相关接口获取到对应应用的easyGo配置项信息。

* **框架层**
  * **兼容配置中心接口(compconfigclient模块)**：负责为调用本服务能力的服务提供读取配置项的接口，整体情况如下，详细信息可以参考[接口调用说明](docs/zh-cn/api-guide.md)。
    * **SystemCompConfigReader**：推荐在系统子部件中使用，内置缓存与变更订阅，支持按配置 Key 批量查询。调用方需先构造对象并调用 `Init(keys)`初始化后，可反复调用 `GetConfig(bundleName, keys?)`；配置更新由客户端库自动刷新缓存。
    * **AppSpaceCompConfigReader**：推荐在应用进程中使用，仅返回对当前应用可见（app-space visible）的配置项。调用方需在进程启动阶段调用一次静态 `Init(bundleName)`后，再通过静态 `GetConfig(key)` 进行查询。
    * **CompConfigReadUtil**：无内置缓存的工具类，适合一次性查询或由调用方自行管理缓存。调用方直接发起查询，并自行决定缓存与刷新策略。
  * **ArkUI框架、相机框架、窗口(window_manager)**：上述部件属于其他系统子部件，通过调用兼容配置中心接口(compconfigclient模块)提供的内部接口获得所需要的兼容配置信息。

* **系统服务层**
  * **兼容配置中心服务(compconfigservice模块)**：
    * **兼容配置管理**：负责在开机、应用被安装或更新时进行兼容配置项的读取、合并，合并完成后调用**数据存储**模块完成配置项写入数据库及**事件发布**模块完成事件发送：
      兼容配置来源于两种配置方式，分别是[系统预置配置](docs/zh-cn/config-file-guide.md)与应用的[easyGo配置](docs/zh-cn/easyGo-configuration-guide.md)（其中系统预置配置通过配置文件直接进行读取，应用的easyGo配置通过包管理接口进行读取）；将两种来源的配置项进行合并，__配置合并策略：以配置项为单位，应用配置优先于系统配置项，系统配置文件和应用配置文件的不同的配置项合并为并集__。兼容配置项合并完成后，调用**数据存储**模块将配置数据写入到[数据库](docs/zh-cn/database-guide.md)中，同步调用**事件发布**模块发送对应的[自定义事件](docs/zh-cn/common-event-guide.md)；
    * **数据存储**：负责兼容配置数据库建库、建表及数据增删改查等基础操作，依赖分布式数据库部件，提供接口供**兼容配置管理**模块在兼容配置项写入数据库等场景调用。
    * **事件发布**：负责事件发布处理，依赖事件通知部件，对开机、应用安装或更新场景下的兼容配置项更新事件进行封装，提供接口供**兼容配置管理**模块在事件发布场景调用。
    * 服务端的整体运行流程以及一些常见的下游读取时机，可以参考[流程图](docs/zh-cn/workflow-guide.md)。

### 兼容配置中心运行期架构图
![alt text](docs/zh-cn/figures/image-3.png)
兼容配置中心部件依赖包管理、公共事件、账号部件及分布式数据库，对ArkUI、窗口(window_manager)、相机框架等系统部件提供服务，部件依赖关系如上图。

## 编译构建

兼容配置中心是系统部件，需在完整OpenHarmony源码环境中编译。

### 源码位置

本部件位于系统源码树中：

```text
foundation/multidevicecompatibility/compatibility_config_center/
```

依赖关系见[`bundle.json`](bundle.json)。

### 产品集成

在产品或芯片方案工程中，通过部件依赖引入构建目标。具体依赖写法以所属发行版或产品工程的部件集成规范为准。

说明：可以修改[`compconfigcenter.gni`](compconfigcenter.gni)中`compatibility_config_center_no_start`的取值为`true`，使本部件去使能。

### 编译目标

在 OpenHarmony 源码根目录执行编译命令：

```text
./build.sh --product-name rk3568 --ccache --build-target compatibility_config_center
```

## 开发指南
### 系统开发者场景
#### 1、多设备兼容配置中心集成开发指南
兼容配置中心为调用本服务能力的服务提供读取配置项的接口，通过C++ Inner API进行查询。

| 接口 | 适用场景 | 主要方法 |
| --- | --- | --- |
| `SystemCompConfigReader` | 推荐在系统进程中使用，使用缓存与变更订阅 | `Init(keys)` / `GetConfig(bundleName, keys?)` |
| `AppSpaceCompConfigReader` | 推荐在应用进程中使用，读取应用空间可见配置 | `Init(bundleName)` / `GetConfig(key)` |
| `CompConfigReadUtil` | 一次性查询，调用方自行管理缓存 | `GetConfigByApp(bundleName)` / `GetConfigByKeys(keys)` / `IsFeatureEnable()` |

> **初始化方式差异**：`SystemCompConfigReader` 需先构造对象再调用 `Init(keys)`；`AppSpaceCompConfigReader` 的构造函数已删除，只能通过静态方法 `Init(bundleName)` 初始化，所有查询方法均为静态调用；`CompConfigReadUtil` 为纯静态工具类，提供一次性查询应用配置项信息的方法。

**选型建议**：

- 系统部件（如窗口、ArkUI 等）需要读取多个应用的配置项，建议使用 `SystemCompConfigReader`，通过指定的Key `Init(keys)` 初始化一次即可，后续查询走缓存并自动接收变更。
- 运行在应用进程内的子系统只关心自身可见配置项，建议用 `AppSpaceCompConfigReader`，`Init(bundleName)` 一次即可，此处bundleName为本应用的bundleName。
- 初始化时机受限或只需查询有限次，建议使用 `CompConfigReadUtil`，由调用方自行订阅事件并控制缓存刷新。

**SystemCompConfigReader** — 推荐在系统进程中使用：

```cpp
#include "system_comp_config_reader.h"

using namespace OHOS::CompConfigClient;

// Wait for compatibility_config_center service data initialization. Refer to docs/zh-cn/api-guide.md.

SystemCompConfigReader reader;
reader.Init({"key1", "key2"});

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
auto [ret, value] = AppSpaceCompConfigReader::GetConfig("key1");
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
##### 相关实例
[窗口(window_manager)集成开发实例](https://gitcode.com/openharmony/window_window_manager/pull/19337)

#### 2、系统开发者新增预置配置指南
>维护预置配置时需要保证在系统预置目录（/system/etc/multDeviceCenter/）中同时存在`config_meta.json`文件以及`config_meta.json`中`configName`为文件名的`<configName>.json`配置文件。__以[wukong100](https://gitcode.com/openharmony/vendor_revoview)产品为例，在产品vendor仓中进行配置，预置配置文件位置位于仓内 `wukong100/multdevice_config` 目录下。__

##### 新增系统预置配置项

1. 在对应 `<configName>.json` 的目标 Bundle 下增加 Key/Value，无需新建文件。其中    `<configName>.json`为已经存在的系统预置配置文件。
2. 若该配置项需要被应用读取，在 `config_meta.json` 对应条目的 `appSpaceVisibleKeys` 中加入该 Key。
3. 在 `config_meta.json` 中的 `easyGoMapping` 中声明开发者字段到系统配置 Key 的映射关系，__字段映射关系默认已初始化，如需新增/修改请按如下方式配置__：

   ```json
   {
       "configName": {
           "easyGoMapping": {
               "easyGoNewFieldName": {
                   "systemConfigName": "systemNewFieldName"
               }
           }
       }
   }
   ```
其中`easyGoNewFieldName`和`systemNewFieldName`为具体的字段名称，`systemConfigName`是一个固定字段，用于指定关联关系，__注意：新增字段时，`easyGoNewFieldName`和`systemNewFieldName`代表的具体字段名称值需保持一致__。详细的easyGoMapping字段配置方法，可以参考[文档](/docs/zh-cn/config_meta-guide.md)。

4. 更新 `version.txt` 中的版本号。服务通过版本比较判断是否需要重新加载，版本号不变，系统默认配置信息没有更新，不需要重新导入。

关于预置配置的格式说明及版本比较机制详见[文档](docs/zh-cn/config-file-guide.md)。

##### 新增或修改系统预置配置文件

1. 在系统预置目录（/system/etc/multDeviceCenter/）新增 `<configName>.json`。`<configName>.json`为要新添加的系统预置配置文件名称。文件内容以 Bundle Name 为一级 Key，配置项为二级 Key：

   ```json
   {
       "com.example.app": {
           "examplekey1": "exampleValue1",
           "exampleKey2": 2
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

   - `appSpaceVisibleKeys`：声明哪些 Key 对应用可见；未在此处登记等key不会被 `AppSpaceCompConfigReader`类下的函数及`CompConfigReadUtil::GetConfigByApp`函数读到。
   - `excludeProductSeries`：在指定设备形态下跳过该配置文件的加载。

3. 更新 `version.txt` 中的版本号。服务通过版本比较判断是否需要重新加载，版本不变则不会重新导入。

##### 目前已有的配置文件和预置配置清单

|预置配置文件名|支持的配置字段|使用方|
|---|---|---|
|forcesplit_applist.json|modeOptions| \ |
|keyboardmouse_applist.json|contextMenuOptions<br/>multiModalInputOptions<br/>numKeyOptions|[inputmethod_imf](https://gitcode.com/openharmony/inputmethod_imf)

兼容配置中心仅为传递配置的通道，具体配置含义由字段的使用方及提供方协商确定。

#### 3、多设备兼容配置中心部件开发指南

##### 分层与改动落点

| 业务模块 | 核心能力 | 主要目录 |
| --- | --- | --- |
| compconfigclient模块 | inner API接口 | `clients/native/` |
| compconfigservice模块 | 数据获取、更新、存储流程等SA主逻辑 | `services/`|
| compconfigservice模块 | 设备信息获取、日志打印等公共能力 | `utils/` |

说明：系统默认兼容配置对所有应用都生效，如果想只对三方应用生效，可以修改[`compconfigcenter.gni`](compconfigcenter.gni)中`compatibility_config_center_app_no_limit`的取值为`false`。

##### 配置存储路径

| 类型 | 路径 |
| --- | --- |
|系统预置 | `/system/etc/multDeviceCenter/` |

关键文件：`config_meta.json`（[配置元数据](./docs/zh-cn/config_meta-guide.md)）、`version.txt`（[版本号](./docs/zh-cn/config-file-guide.md)）。

##### 服务进程与启动机制

- **进程名**：`compatibility_config_center`
- **配置文件**：[`sa_profile/compatibility_config_center.json`](sa_profile/compatibility_config_center.json)、[`etc/compatibility_config_center.cfg`](etc/compatibility_config_center.cfg)

兼容配置中心服务默认在系统启动和包管理发出公共事件（`PACKAGE_ADDED`、`PACKAGE_CHANGED`、`PACKAGE_INSTALLATION_STARTED`）时启动，兼容配置中心服务启动后进行配置项更新并注册定时器，当配置项更新完成且定时器超时(默认1分钟)后，兼容配置中心服务自动停止运行并销毁。

详细执行流程见[流程图](docs/zh-cn/workflow-guide.md)。

##### 错误码

返回值 `0`（`E_OK`）表示成功，其它返回值表示失败。错误码定义见 [`client_interface_public.h`](interfaces/inner_api/clients/include/client_interface_public.h)。

##### 运行测试

测试目标定义见各子目录`BUILD.gn`及[`bundle.json`](bundle.json) 中的`test`字段。

以性能测试为例，在 OpenHarmony 源码根目录执行编译命令：

```text
./build.sh --product-name rk3568 --ccache --build-target compconfigcenter_services_test
```

将编译产物 `compconfigcenter_services_test` 置于对应设备中，在所在目录下执行：

```text
hdc shell compconfigcenter_services_test
```

### 应用开发者场景
应用开发者在应用开发过程中负责在 easy_go.json 中声明自身的配置项，无需修改系统服务代码，配置过程请参考[easyGo配置](docs/zh-cn/easyGo-configuration-guide.md) 

#### 相关实例
针对兼容配置中心相关应用开发，有以下相关实例可供参考：
- [兼容配置中心OpenHarmony应用实例](https://gitcode.com/openharmony/applications_app_samples/tree/master/code/SystemFeature/Compatibility/CompConfigCenter)

## 目录

```text
compatibility_config_center/
├── bundle.json                 # 部件描述与编译目标
├── compconfigcenter.gni        # 路径常量与编译开关
├── hisysevent.yaml             # 系统事件定义
├── OAT.xml                     # 开源合规扫描配置
├── clients/                    # Native客户端库 (libcompconfigclient.z.so)
│   └── native/
├── services/                   # SA服务实现 (libcompconfigservice.z.so)
│   ├── bms_proxy/              # 包管理部件
│   ├── core/                   # 配置处理主流程
│   ├── storage/                # SQLite存储层
│   ├── data_parser/            # 配置解析与合并处理器
│   └── merge_config/           # 核心配置合并与Bundle刷新
├── interfaces/
│   └── inner_api/clients/      # C++对外头文件
├── utils/                      # 获取系统信息、日志打印等工具函数
├── etc/                        # init进程配置
├── sa_profile/                 # SA配置文件
├── scripts/                    # 处理脚本
├── test/                       # 测试公共依赖
├── test_tools/                 # 冒烟测试
└── docs/                       # 部件文档
```

## 约束

- **开发语言**：C++17及以上

## 参与贡献

欢迎广大开发者贡献代码、文档等，具体的贡献流程和方式请参见[参与贡献](https://gitcode.com/openharmony/docs/blob/master/zh-cn/contribute/%E5%8F%82%E4%B8%8E%E8%B4%A1%E7%8C%AE.md)。

## 相关仓

[包管理子系统](https://gitcode.com/openharmony/bundlemanager_bundle_framework)<br>
[帐号子系统](https://gitcode.com/openharmony/account_os_account)<br>
[关系型数据库部件](https://gitcode.com/openharmony/distributeddatamgr_relational_store)<br>
[窗口子系统](https://gitcode.com/openharmony/window_window_manager)<br>
[ArkUI开发框架](https://gitcode.com/openharmony/arkui_ace_engine)<br>
**[兼容配置中心](https://gitcode.com/openharmony/multidevicecompatibility_compatibility_config_center)**
