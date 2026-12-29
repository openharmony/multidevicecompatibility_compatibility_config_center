# Compatibility Config Center

[简体中文](./README_zh.md) | English

## Introduction

**Compatibility Config Center** is a foundational component of the system. It provides unified management of **system compatibility configurations** and **application developer configurations**, supporting compatible application runtime behavior across devices.

The component loads configuration from ROM presets, manually placed configuration files, and application profiles, merges them according to metadata rules, and persists the results in SQLite. The service-side configuration query capability is exposed via DataShare silent proxy. System processes and third-party applications can read merged configuration items via Inner API (C++) to drive compatibility runtime behavior.

### Core Capabilities

**Configuration Management Service**

- Runs as a system service process (`compatibility_config_center`), starting with the system by default, or on demand when the `no_start` configuration is used.
- Parses `config_meta.json`, merges JSON configuration from multiple sources, and writes to local database.
- Supports device form factor differences such as foldable screens, loading corresponding configuration directories based on device state.

**Client Query Interfaces**

- **SystemCompConfigReader**: Recommended for system processes. Provides built-in caching and change subscription, supports batch queries by Bundle Name and configuration keys.
- **AppSpaceCompConfigReader**: Recommended for application processes. Returns only configuration items visible to the current application (app-space visible).
- **CompConfigReadUtil**: Utility class without built-in caching, suitable for one-shot queries or when the caller manages caching.

**API Exposure**

- **Inner API (C++)**: Headers located at [`interfaces/inner_api/clients/include/`](interfaces/inner_api/clients/include/), linked against `libcompconfigclient.z.so`.

> **Note**: Compatibility Config Center is a system-layer component that must be compiled into the system image. Client APIs access configuration data via DataShare silent proxy without direct communication with the service.

## Architecture Overview

![alt text](docs/zh-cn/figures/architecture.png)

### Layered Design

The component follows a layered architecture:

```text
interfaces/          # External APIs (Inner API)
  ↓
clients/             # Native client library (cache and subscription)
  ↓
services/            # SA service (config processing, storage, parsing)
  ↓
utils/               # Version, device, and shared utilities
```

**Responsibilities**

1. **interfaces/**: Exposes Inner API headers for system developers.
2. **clients/**: Provides native client library, encapsulating DataShare queries, caching, and change event subscription.
3. **services/**: Hosts SA implementation, responsible for configuration loading and ingestion, merging, persistence, and DataShare exposure.
4. **utils/**: Provides shared capabilities such as version comparison, device form factor detection, and logging.

### Module Overview

| Module | Path | Description |
| --- | --- | --- |
| SA Service | [`services/core/`](services/core/) | Main service logic, bundle and config processors |
| Storage | [`services/storage/`](services/storage/) | SQLite database operations |
| Data Parser | [`services/data_parser/`](services/data_parser/) | Configuration parsing and merge processor |
| Config Merger | [`services/merge_config/`](services/merge_config/) | Core merge logic and bundle refresh |
| Native Client | [`clients/native/`](clients/native/) | C++ client implementation |
| Inner API | [`interfaces/inner_api/clients/`](interfaces/inner_api/clients/) | Public C++ headers |
| Init Config | [`etc/`](etc/) | Init process service configuration |
| SA Profile | [`sa_profile/`](sa_profile/) | System Ability profile (SA 8620) |

### Relationship with multidevicecompatibility Subsystem

Compatibility Config Center is a foundational component within the **multidevicecompatibility** subsystem. Other compatibility-related modules depend on it to obtain unified configuration data rather than parsing JSON files independently.

**Process dimension**:

1. The service runs in `compatibility_config_center` process, started on-demand when bundle lifecycle events occur.
2. Client libraries run in the caller's process (system service or application) and access configuration data via DataShare silent proxy, without requiring the SA process to be running.

**Responsibility dimension**:

1. The service is responsible for configuration loading and ingestion, merging, versioning, and persistence.
2. Client libraries are responsible for query encapsulation, caching, and change notification.
3. Callers (system modules or applications) consume configuration through client APIs without direct access to raw JSON files.

## Build and Compilation

Compatibility Config Center is a system component. Build it within the full OpenHarmony source tree.

### Prerequisites

- System source code
- Full build toolchain
- Target product includes `multidevicecompatibility` subsystem

### Integration Path

Place this repository under the system source tree:

```text
foundation/multidevicecompatibility/compatibility_config_center/
```

Ensure `compatibility_config_center` component is included in the corresponding product configuration. See [`bundle.json`](bundle.json) for dependency relationships.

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

Header files are located at [`interfaces/inner_api/clients/include/`](interfaces/inner_api/clients/include/). Link against `libcompconfigclient.z.so`.

| API | Use Case | Key Methods |
| --- | --- | --- |
| `SystemCompConfigReader` | Recommended for system processes, with caching and change subscription | `Init(keys)` / `GetConfig(bundleName, keys?)` |
| `AppSpaceCompConfigReader` | Recommended for application processes, reads app-space visible configs | `Init(bundleName)` / `GetConfig(key)` |
| `CompConfigReadUtil` | One-shot query, caller-managed cache | `GetConfigByApp()` / `GetConfigByKeys()` / `IsFeatureEnable()` |

> **Initialization differences**: `SystemCompConfigReader` is constructed as an object and then initialized via `Init()`. `AppSpaceCompConfigReader` has a deleted constructor and can only be initialized via the static `Init()`; all its query methods are static calls. `CompConfigReadUtil` is a pure static utility class that requires no initialization.

**SystemCompConfigReader** — Recommended for system processes:

```cpp
#include "system_comp_config_reader.h"

using namespace OHOS::CompConfigClient;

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

AppSpaceCompConfigReader::Init("com.example.app");
auto [ret, value] = AppSpaceCompConfigReader::GetConfig("namespace:key1");
```

**CompConfigReadUtil** — Stateless utility for one-shot queries:

```cpp
#include "comp_config_read_util.h"

auto [ret, appConfig] = CompConfigReadUtil::GetConfigByApp("com.example.app");
auto [ret2, multiAppConfig] = CompConfigReadUtil::GetConfigByKeys({"key1", "key2"});
bool enabled = CompConfigReadUtil::IsFeatureEnable();
```

### Configuration Storage Paths

| Type | Path |
| --- | --- |
| ROM Presets | `/system/etc/multDeviceCenter/` |
| Manually Placed | `/data/service/el1/public/update/param_service/install/system/etc/multDeviceCenter/` |
| Runtime Persistence | `/data/service/el1/public/multidevicecompatibility/compatibility_config_center/` |

"Manually Placed" means developers or administrators place configuration files into the above directory as needed; the service loads and merges them when it starts or refreshes configuration.

Key files: `config_meta.json` (configuration metadata), `version.txt` (version number), `fold_status.json` (device form factor identifier).

> **Note**: `multDeviceCenter` is a legacy directory name; its case difference from the subsystem name `multidevicecompatibility` does not affect usage.

### System Process and Startup Mechanism

- **Process Name**: `compatibility_config_center`
- **SA ID**: 8620
- **Configuration File**: [`sa_profile/compatibility_config_center.json`](sa_profile/compatibility_config_center.json)
- **Init Configuration**: [`etc/compatibility_config_center.cfg`](etc/compatibility_config_center.cfg)

The repository maintains two sets of SA profile and init configuration, switched by `compatibility_config_center_no_start` in [`compconfigcenter.gni`](compconfigcenter.gni):

| Item | Default (switch off) | no_start (switch on) |
| --- | --- | --- |
| init `ondemand` | `false`, starts at boot | `true`, starts on demand |
| SA profile `run-on-create` | `true` | `false` |
| SA profile `start-on-demand.commonevent` | `PACKAGE_ADDED`, `PACKAGE_CHANGED`, `PACKAGE_INSTALLATION_STARTED` | Empty, start on demand only |

In addition, the service subscribes to `usual.event.BUNDLE_SCAN_FINISHED` after startup (see [`services/core/src/comp_config_service.cpp`](services/core/src/comp_config_service.cpp)) to refresh configuration after package scanning completes. This event is an internal service listener, not an SA profile on-demand startup trigger.

### Error Codes

Return value `0` (`E_OK`) indicates success, while other return values indicate failure. Error codes are defined in [`client_interface_public.h`](interfaces/inner_api/clients/include/client_interface_public.h).

### Running Tests

Test targets are defined in subdirectory `BUILD.gn` files and in the `test` field of [`bundle.json`](bundle.json).

For performance tests, execute build command from the OpenHarmony source root directory:

```text
./build.sh --product-name rk3568 --ccache --build-target compconfigcenter_clients_benchmarktest
```

Here `--product-name` specifies the product name and `--build-target` specifies the test target.

Place the compiled artifact `compconfigcenter_clients_benchmarktest` on the corresponding device and execute it in the same directory:

```text
hdc shell compconfigcenter_clients_benchmarktest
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
