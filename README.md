# Compatibility Config Center

[简体中文](./README_zh.md) | English

## Introduction

**Compatibility Config Center** is a foundational component of the system. It provides unified management of **system compatibility configurations** and **application developer configurations**, supporting compatible application runtime behavior across devices.

The component loads ROM preset configuration, manually placed configuration, and application easyGo configuration, merges them, and persists the results to a SQLite database. Configuration in the database is exposed through client interfaces.

**Typical scenario**: The same application needs to run with different window modes, layouts, or input methods on bar phones, foldable phones, tablets, and personal computers. The system side provides default compatibility configuration (via ROM presets or manual updates), while application developers declare their adaptation options in easyGo. Compatibility Config Center merges the two, and modules such as window, ArkUI, and camera query the corresponding configuration by Bundle Name and configuration key at runtime to decide the application's behavior.

### Roles and Responsibilities

| Role | Typical identity | What to do |
| --- | --- | --- |
| Configuration provider | Module compatibility configuration maintainer | Update `config_meta.json`, the configuration JSON files, and `version.txt` in the configuration directory; declare configuration fields such as `namespace`, `appSpaceVisibleKeys`, and `excludeProductSeries` in `config_meta.json`; update `version.txt` when configuration changes to trigger a reload. See the [Configuration Provider Guide](#configuration-provider-guide) for the detailed steps. |
| Service developer | Compatibility Config Center module developer | Extend the source code in this repository: add client interfaces, add configuration file loading, add merge rules, or extend storage and event subscription. See the [Service Development Guide](#service-development-guide) for the detailed steps. |
| Application developer | Third-party application developer | Declare easyGo compatibility adaptation options (such as `cameraOptions` and `displayModeOptions`) in the application profile (`EASY_GO_PROFILE`). See [easyGo compatibility configuration options](docs/en/easyGo-configuration-guide.md) for the detailed steps. |
| Functional caller | System service | Choose the client API based on the business scenario; query by Bundle Name and configuration key; check returned error codes. See the [API calling guide](docs/en/api-guide.md) for the detailed steps. |

### Core Capabilities

**Configuration Management Service**
- Runs as a system service process (`compatibility_config_center`), starting on system boot and on application install/update.
- After startup, loads system configuration and application configuration by device type, merges the two, and writes them to the local database.

**Client Query Interfaces**
- **SystemCompConfigReader**: Recommended for system modules. Provides built-in caching and change subscription, supports batch queries by configuration key. Callers construct the object and call `Init()`, then call `GetConfig()` repeatedly; the client library refreshes the cache automatically on configuration updates.
- **AppSpaceCompConfigReader**: Recommended for application processes. Returns only configuration items visible to the current application (app-space visible). Callers invoke the static `Init()` once during process startup, then query via the static `GetConfig()`.
- **CompConfigReadUtil**: Utility class without built-in caching, suitable for one-shot queries or when the caller manages caching. Callers issue queries directly and decide their own caching and refresh strategy.

**API Exposure**

- **Inner API (C++)**: Headers located at [`interfaces/inner_api/clients/include/`](interfaces/inner_api/clients/include/).


## Architecture Overview
### Position of Compatibility Config Center in the Overall OpenHarmony Architecture
![alt text](docs/en/figures/image-4.png)
Compatibility Config Center belongs to the multi-device compatibility subsystem in the OpenHarmony system service layer.

### Level-0 Architecture of Compatibility Config Center
![alt text](docs/en/figures/image-5.png)
The module depends on bundle management, common events, the account subsystem, and the distributed database, and provides services to system modules such as ArkUI, window, and camera framework.

### Level-1 Architecture of Compatibility Config Center
![alt text](docs/en/figures/image-2.png)
The module consists of a server part and a client part. The server exposes two system common events and one system parameter; the client exposes three Inner API interfaces.

### Level-2 Architecture of Compatibility Config Center
![alt text](docs/en/figures/image-3.png)
The dependencies of the module on other modules are shown above.

### Module Overview

| Module | Path | Description |
| --- | --- | --- |
| SA Service | [`services/core/`](services/core/) | Main service logic, bundle and config processors |
| Storage | [`services/storage/`](services/storage/) | SQLite database operations |
| Data Parser | [`services/data_parser/`](services/data_parser/) | Configuration parsing and merge processor |
| Config Merger | [`services/merge_config/`](services/merge_config/) | Core merge logic and bundle refresh |
| Native Client | [`clients/native/`](clients/native/) | C++ client implementation |
| Utilities | [`utils/`](utils/) | Utility classes |
| Inner API | [`interfaces/inner_api/clients/`](interfaces/inner_api/clients/) | Public C++ headers |
| Init Config | [`etc/`](etc/) | Init process service configuration |
| SA Profile | [`sa_profile/`](sa_profile/) | System Ability profile (SA 8620) |

## Build and Compilation

Compatibility Config Center is a system component. Build it within the full OpenHarmony source tree.

### Source Location

The module is located in the system source tree at:

```text
foundation/multidevicecompatibility/compatibility_config_center/
```

See [`bundle.json`](bundle.json) for dependency relationships.

### Product Integration

In a product or chipset solution project, include the build target through component dependencies. The exact dependency syntax follows the component integration specification of the distribution or product project in use.

### Build Target

Execute build command from the OpenHarmony source root directory:

```text
./build.sh --product-name rk3568 --ccache --build-target compatibility_config_center
```

| Parameter | Description |
| --- | --- |
| `--product-name` | Product name, e.g. `rk3568` |
| `--ccache` | Enables compilation cache to speed up repeated builds |
| `--build-target` | Name of the component to build |

## Development Guide

Compatibility Config Center provides C++ Inner API for configuration queries.

### Inner API (C++)

Header files are located at [`interfaces/inner_api/clients/include/`](interfaces/inner_api/clients/include/).

| API | Use Case | Key Methods |
| --- | --- | --- |
| `SystemCompConfigReader` | Recommended for system processes, with caching and change subscription | `Init(keys)` / `GetConfig(bundleName, keys?)` |
| `AppSpaceCompConfigReader` | Recommended for application processes, reads app-space visible configs | `Init(bundleName)` / `GetConfig(key)` |
| `CompConfigReadUtil` | One-shot query, caller-managed cache | `GetConfigByApp(bundleName)` / `GetConfigByKeys(keys)` / `IsFeatureEnable()` |

> **Initialization differences**: `SystemCompConfigReader` is constructed as an object and then initialized via `Init()`. `AppSpaceCompConfigReader` has a deleted constructor and can only be initialized via the static `Init()`; all its query methods are static calls. `CompConfigReadUtil` is a pure static utility class that requires no initialization.

**Choosing an API**:

- A system service (such as window or ArkUI) that reads configuration for many applications frequently and over a long period → use `SystemCompConfigReader`. Call `Init()` once with the keys of interest; subsequent queries use the cache and receive changes automatically.
- A subsystem running inside an application process that only cares about its own visible configuration → use `AppSpaceCompConfigReader` with a single `Init(bundleName)`, where `bundleName` is the application's own bundle name.
- Limited initialization timing or only a limited number of queries → use `CompConfigReadUtil` and subscribe to events and control cache refresh yourself.

**SystemCompConfigReader** — Recommended for system processes:

```cpp
#include "system_comp_config_reader.h"

using namespace OHOS::CompConfigClient;

// Wait for compatibility_config_center service data initialization. Refer to docs/en/api-guide.md.

SystemCompConfigReader reader;
reader.Init({"namespace:key1", "namespace:key2"});

auto [ret, configMap] = reader.GetConfig("com.example.app");
if (ret == E_OK) {
    // configMap: key -> value
}
```

**AppSpaceCompConfigReader** — Recommended for application processes:

```cpp
#include "app_space_comp_config_reader.h"

// Wait for compatibility_config_center service data initialization. Refer to docs/en/api-guide.md.

AppSpaceCompConfigReader::Init("com.example.app");
auto [ret, value] = AppSpaceCompConfigReader::GetConfig("namespace:key1");
```

**CompConfigReadUtil** — Stateless utility for one-shot queries:

```cpp
#include "comp_config_read_util.h"

// Wait for compatibility_config_center service data initialization. Refer to docs/en/api-guide.md.

// Remember to register and utilize custom.event.AppCompConfigChange on your own.
auto [ret, appConfig] = CompConfigReadUtil::GetConfigByApp("com.example.app");

// Remember to register and utilize custom.event.CompConfigChange on your own.
auto [ret2, multiAppConfig] = CompConfigReadUtil::GetConfigByKeys({"key1", "key2"});
bool enabled = CompConfigReadUtil::IsFeatureEnable();
```

### Configuration Provider Guide

Configuration provider work is configuration-only and involves no code.

#### 1. Adding a Configuration Item

Use this when reusing an existing configuration file and only adding one queryable item.

1. Add the key/value under the target Bundle in the corresponding `<configName>.json`; no new file is needed.
2. If the item must be readable by applications, add the key to `appSpaceVisibleKeys` of the matching entry in `config_meta.json`.
3. Declare the mapping from developer field to system configuration key in `easyGoMapping` in `config_meta.json`:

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
4. Bump the version in `version.txt`. The service compares versions to decide whether to reload; an unchanged version means the configuration is not re-imported.

For the preset configuration format and the version comparison mechanism, see [the document](docs/en/white-list-guide.md).

#### 2. Adding or Modifying Configuration Files

Use this when introducing a new configuration source file or changing the content of an existing one.

1. Add `<configName>.json` to the configuration directory (ROM preset or manually placed). The file is keyed by Bundle Name at the top level, with configuration items as the second level:

   ```json
   {
       "com.example.app": {
           "someKey": "someValue",
           "anotherKey": 1
       }
   }
   ```

2. Add an entry with the same name to `config_meta.json`. The entry name must match the file name without `.json`:

   ```json
   {
       "configName": {
           "appSpaceVisibleKeys": ["someKey"],
           "excludeProductSeries": ["WIDE_FOLD"]
       }
   }
   ```

   - `appSpaceVisibleKeys`: declares which keys are visible to applications; keys not listed here cannot be read by `AppSpaceCompConfigReader`.
   - `excludeProductSeries`: skips loading this file on the listed device form factors.

3. Bump the version in `version.txt`. The service compares versions to decide whether to reload; an unchanged version means the configuration is not re-imported.

### Service Development Guide

This section is for service developers (developers contributing to this component) and describes how to extend the existing layered structure.

#### Layers and Change Locations

| Requirement | Main change location |
| --- | --- |
| Change a public query interface | `interfaces/inner_api/clients/include/` + `clients/native/` + `clients/clients.versionscript` |
| Change configuration file loading | `services/core/src/config_processor.cpp` (loading and metadata parsing) |
| Change configuration merge rules | `services/merge_config/` (`ConfigMetaHelper`, `ConfigMerger`) |
| Change single-bundle incremental refresh logic | `services/merge_config/src/single_bundle_update.cpp` |
| Change a storage table or column | `services/storage/` (`*_dao.h`, `comp_config_storage.cpp`) |
| Change event subscription or startup flow | `services/core/src/comp_config_service.cpp` |
| Change shared capabilities (device information retrieval, logging) | `utils/` |

### Configuration Storage Paths

| Type | Path |
| --- | --- |
| ROM Presets | `/system/etc/multDeviceCenter/` |
| Manually Placed | `/data/service/el1/public/update/param_service/install/system/etc/multDeviceCenter/` |
| Runtime Persistence | `/data/service/el1/public/multidevicecompatibility/compatibility_config_center/` |

"Manually Placed" means developers or administrators place configuration files into the above directory as needed; the service loads and merges them when it starts or refreshes configuration.

Key files: `config_meta.json` (configuration metadata), `version.txt` (version number).

### Service Process and Startup Mechanism

- **Process Name**: `compatibility_config_center`
- **SA ID**: 8620
- **Configuration Files**: [`sa_profile/compatibility_config_center.json`](sa_profile/compatibility_config_center.json), [`etc/compatibility_config_center.cfg`](etc/compatibility_config_center.cfg)

The service updates configuration by default at system startup and when bundle manager publishes common events (`PACKAGE_ADDED`, `PACKAGE_CHANGED`, `PACKAGE_INSTALLATION_STARTED`).

For the detailed execution flow, see [the flowchart](docs/en/workflow-guide.md).

### Error Codes

Return value `0` (`E_OK`) indicates success, while other return values indicate failure. Error codes are defined in [`client_interface_public.h`](interfaces/inner_api/clients/include/client_interface_public.h).

### Running Tests

Test targets are defined in subdirectory `BUILD.gn` files and in the `test` field of [`bundle.json`](bundle.json).

For performance tests, execute build command from the OpenHarmony source root directory:

```text
./build.sh --product-name rk3568 --ccache --build-target compconfigcenter_services_test
```

Here `--product-name` specifies the product name and `--build-target` specifies the test target.

| Test target | Description |
| --- | --- |
| `compconfigcenter_services_test` | Service-side tests |
| `compconfigcenter_utils_test` | Utility tests |
| `compconfigcenter_clients_test` | Client-side tests |

Place the compiled artifact `compconfigcenter_services_test` on the corresponding device and execute it in the same directory:

```text
hdc shell compconfigcenter_services_test
```

## Directory Structure

```text
compatibility_config_center/
├── bundle.json                 # Component description and build targets
├── compconfigcenter.gni        # Path constants and build switches
├── hisysevent.yaml             # System event definitions
├── OAT.xml                     # Open source compliance scan configuration
├── clients/                    # Native client library (libcompconfigclient.z.so)
│   └── native/
├── services/                   # SA service implementation
│   ├── core/                   # Config processing main flow
│   ├── storage/                # SQLite storage layer
│   ├── data_parser/            # Configuration parsing and merge processor
│   └── merge_config/           # Core configuration merger and bundle refresh
├── interfaces/
│   └── inner_api/clients/      # C++ public headers
├── utils/                      # Version, device, and utility helpers
├── etc/                        # Init process configuration
├── sa_profile/                 # SA profile (8620)
├── scripts/                    # Processing scripts
├── test/                       # Shared test dependencies
└── test_tools/                 # Smoke test
```

## Constraints

- **Language**: C++17 and above
- **Version**: This component evolves with the OpenHarmony master branch and has no standalone version number. For integration, refer to the OpenHarmony release your product is based on.

## Contributing

Issues and pull requests are welcome on GitCode. Before submitting, ensure the code passes the repository build and tests, and follow the OpenHarmony community contribution guidelines.

## Repositories Involved

[bundlemanager_bundle_framework](https://gitcode.com/openharmony/bundlemanager_bundle_framework)<br>
[account_os_account](https://gitcode.com/openharmony/account_os_account)<br>
[distributeddatamgr_relational_store](https://gitcode.com/openharmony/distributeddatamgr_relational_store)<br>
[window_window_manager](https://gitcode.com/openharmony/window_window_manager)<br>
[arkui_ace_engine](https://gitcode.com/openharmony/arkui_ace_engine)<br>
**[multidevicecompatibility_compatibility_config_center](https://gitcode.com/openharmony/multidevicecompatibility_compatibility_config_center)**
