# 客户端接口调用说明

## 1、接口定义

```cpp
#include <unordered_map>
#include <string>
#include <memory>

// key -> value
typedef std::unordered_map<std::string, std::string> PropertyValueMap;
// bundlename -> key -> value
typedef std::unordered_map<std::string, PropertyValueMap> AppPropertyValueMap;

// Utility class for reading configuration, the caller needs to handle cache and events by themselves.
class CompConfigReadUtil {
public:
    CompConfigReadUtil() = delete;
    CompConfigReadUtil(const CompConfigReadUtil&) = delete;
    CompConfigReadUtil(CompConfigReadUtil&&) = delete;
    static std::pair<int, PropertyValueMap> GetConfigByApp(const std::string& bundleName);
    static std::pair<int, AppPropertyValueMap> GetConfigByKeys(const std::unordered_set<std::string>& keys);
};

// This class handles configuration cache and change events automatically.
class AppSpaceCompConfigReader {
public:
    AppSpaceCompConfigReader() = delete;
    AppSpaceCompConfigReader(const AppSpaceCompConfigReader&) = delete;
    AppSpaceCompConfigReader(AppSpaceCompConfigReader&&) = delete;
    // Preload configuration, it will also start to monitor configuration change.
    // Only the first call will proceed, other calls will get ignored.
    static int32_t Init(const std::string& bundleName);

    // Fetches cached data for the specified key, returning a std::string.
    // The first field of the pair indicates status: E_OK for success,
    // any other value for failure.
    static std::pair<int, std::string> GetConfig(const std::string& key);
};

// This class handle configuration cache and change events automatically.
class SystemCompConfigReader {
public:
    SystemCompConfigReader(const SystemCompConfigReader&) = delete;
    SystemCompConfigReader(SystemCompConfigReader&&) = delete;
    SystemCompConfigReader();
    ~SystemCompConfigReader();
    // Init will load configuration and setup subscriber for change events.
    // It could take some time, better to use async method to call the constructor.
    int32_t Init(const std::vector<std::string>& keys);

    // Fetches cached data for the specified bundle and keys (or all data specified
    // during init for the bundle if keys is empty), returning a PropertyValueMap.
    // Success is indicated by E_OK in the first field of the returned std::pair;
    // while any other value represents a failure.
    // Init must be called before GetConfig method.
    std::pair<int, PropertyValueMap> GetConfig(
        const std::string& bundleName, const std::vector<std::string>& keys = {});
};
```

## 2、接口功能描述

| **函数**                                                                                                                                | **功能描述**                                                                                                                                                                                                                                                                                                                                                                                               | **是否会检查服务端配置** | **是否会自行订阅更新事件并维持缓存更新**               | **返回值中json部分的参考结构**                                                                                                                                                                                                                                                                   |
| ----------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | -------------------------------- | -------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| static std::pair<int, PropertyValueMap>CompConfigReadUtil::GetConfigByApp(const std::string& bundleName);                                     | 获取指定应用的全部配置集合**注意：**1、只能查询到 文档开头数据表中 is_app_space_visible为1 的键值对**2、使用此函数请自行订阅并消费我们的自定义事件，具体自定义事件规格另请参阅【**[兼容配置中心的自定义公共事件](./common-event-guide.md)**】**​**3、本函数为对Datashare静默访问接口的封装，该接口可能会遇到单次执行失败的情况，建议本函数的调用方增加重试机制；具体静默访问规格以Datashare领域wiki为准；** | 是                             | **否**​**需要调用方自己订阅事件及维持缓存更新** | `{`<br/>`    "testOptionA": "{\"wideWindowMode\":4,\"supportSplit\":false}"`<br/>`}`                                                                                                                                                                                                                           |
| static std::pair<int, AppPropertyValueMap>  CompConfigReadUtil::GetConfigByKeys(const std::vector<std::string>& keys)                         | 获取具有指定keys属性的所有应用的该keys配置集合**注意：**​**1、使用此函数请自行订阅并消费我们的自定义事件，具体自定义事件规格另请参阅【**[兼容配置中心的自定义公共事件](./common-event-guide.md)**】章节**​**2、本函数为对datashare静默访问接口的封装，该接口可能会遇到单次执行失败的情况，建议本函数的调用方增加重试机制；具体静默访问规格以相关领域wiki为准；**                                                  | 是                             | **否**​**需要调用方自己订阅事件及维持缓存更新** | `{`<br/>`    "com.demo.bundle2": {`<br/>`        "modeOptions": "{\"wideWindowMode\":4,\"supportSplit\":false}"`<br/>`    },`<br/>`    "com.demo.bundle3": {`<br/>`        "modeOptions": "{\"wideWindowMode\":6,\"squareWindowMode\":6,\"windowOptions\":{\"supportLandscapeFullscreen\":true}}"`<br/>`    }`<br/>`}` |
| static int32_t AppSpaceCompConfigReader::Init(const std::string& bundleName);                                                                | AppSpaceCompConfigReader类针对bundleName对应应用进行初始化；不建议在三方应用进程外使用这个类；**注意：**​**1、此类采用单例模式，在三方应用进程内bundleName只能使用该三方应用的bundleName值；**​**​2、​**此函数执行有一定成本，推荐用异步多线程方式调用；**但请避免多个线程【同时】调用这个init方法；**                                                                               | 是                             | 是                                                           |                                                                                                                                                                                                                                                                                                        |
| static std::pair<int, std::string> AppSpaceCompConfigReader::GetConfig(const std::string& key)                                                | 通过AppSpaceCompConfigReader类获取指定配置**​注意：​**只能查询到 文档开头数据表中is_app_space_visible为1 的键值对                                                                                                                                                                                                                                                                                     | **否**                   | 是                                                           | `"{\"wideWindowMode\":4,\"supportSplit\":false}"`                                                                                                                                                                                                                                                      |
| SystemCompConfigReader::SystemCompConfigReader();                                                                                             | SystemCompConfigReader类的构造函数                                                                                                                                                                                                                                                                                                                                                                               | **否**                   | 是                                                           |                                                                                                                                                                                                                                                                                                        |
| int32_t SystemCompConfigReader::Init(const std::vector<std::string>& keys);                                                                  | SystemCompConfigReader类的实例初始化；**​注意：​**此函数执行有一定成本，推荐在异步线程中调用Init；**但请避免多个线程【同时】调用【一个】实例对象上的Init方法；**                                                                                                                                                                                                                                   | 是                             | 是                                                           |                                                                                                                                                                                                                                                                                                        |
| std::pair<int, PropertyValueMap> SystemCompConfigReader::GetConfig(const std::string& bundleName, const std::vector<std::string>& keys = {}); | SystemCompConfigReader类实例获取bundleName对应应用的，keys集合内的配置；如果keys入参为空，则返回与该bundleName匹配的所有已初始化的（即通过init函数的keys入参指定的）配置                                                                                                                                                                                                                                         | **否**                   | 是                                                           | `{`<br/>`    "modeOptions": "{\"wideWindowMode\":6,\"squareWindowMode\":6,\"windowOptions\":{\"supportLandscapeFullscreen\":true}}"`<br/>`}`                                                                                                                                                                   |

## 3、开发步骤

### 【重要！】公共步骤 - 兼容配置中心接口的使用条件

**在使用配置中心的任何接口、类前均需同时满足下述条件：**

**1、已监听到公共事件data_share_ready**

**2、已【监听到公共事件custom.event.CompConfigServiceReady且这个事件的__result_code==0】或【已查询到系统参数compConfigService.isServiceReady的值为true】**

**如未达到上述条件，则说明兼容配置中心的数据尚未完成初始化，请耐心等待；**

其中data_share_ready为粘性事件，启动较晚的应用依然可以正常收到；

custom.event.CompConfigServiceReady为非粘性事件；对于启动较晚的应用，可以自行查询compConfigService.isServiceReady取值是否为true的方式确认是否custom.event.CompConfigServiceReady已被下发过；

在一次正常开机中，custom.event.CompConfigServiceReady事件至少会下发一次（但本次事件携带的参数，可能为成功或失败）

并且在首次custom.event.CompConfigServiceReady事件下发不成功的情况下，配置中心会按照一定策略尝试获取正确的数据并在获取到正确数据后再次下发（携带了表示成功的参数时的）此通知；

### CompConfigReadUtil内的接口

直接使用相关GetConfigByApp或GetConfigByKeys接口读取配置即可

**注意：**

**1、使用此函数请自行订阅并消费我们的自定义事件，具体自定义事件规格另请参阅【**[兼容配置中心的自定义公共事件](./common-event-guide.md)**】**

**2、本函数为对Datashare静默访问接口的封装，该接口可能会遇到单次执行失败的情况，建议本函数的调用方增加重试机制；具体静默访问规格以Datashare领域wiki为准；**

**特别的，datashare侧有个静默访问只能保留32个查询结果的限制，请各个业务方获取查询结果后尽快释放，不然会阻塞其他模块调用查询能力。**

### AppSpaceCompConfigReader内的接口

1、使用Init接口确定后续需使用的指定BundleName，这个步骤会初始化内部cache，并开始监听对应数据的变更事件，实现cache的及时更新

2、使用GetConfig接口读取所需配置即可

### SystemCompConfigReader内的接口

1、实例化

2、使用Init接口确定后续需要使用的keys的范围，这个步骤会初始化内部cache，并开始监听对应数据的变更事件，实现cache的及时更新

3、使用GetConfig接口读取所需配置即可

## 4、接口使用示例

**注意：**

1、下述示例只提供本模块的接口、类的使用示例；**前序需要自行确保已达到【公共步骤 - 兼容配置中心接口的使用条件】所述的必要条件**；

具体实现可以参考对应领域的示例代码；

2、​**如果使用了Util接口，请自行订阅兼容配置中心的自定义事件**​，以保证相关配置的持续更新；具体自定义事件规格另请参阅【[兼容配置中心的自定义公共事件](./common-event-guide.md)】；

下文中的运行返回值示例，均是在具有如下内容的【示例t_process_config数据表】的设备上输出的：

| **bundle_name**   | **is_app_space_visible** | **key_name** | **value**                                                                               |
| -------------------------- | ----------------------------------- | --------------------- | ----------------------------------------------------------------------------------------------- |
| com.demo.bundle1    | 1                                 | testOptionA         | {"wideWindowMode":4,"supportSplit":false}                                                     |
| com.demo.bundle1    | 0                                 | testOptionB         | true                                                                                          |
| com.demo.bundle2     | 0                                 | modeOptions         | {"wideWindowMode":4,"supportSplit":false}                                                     |
| com.demo.bundle3 | 0                                 | modeOptions         | {"wideWindowMode":6,"squareWindowMode":6,"windowOptions":{"supportLandscapeFullscreen":true}} |

### Util类下的函数使用示例

```cpp
#include "comp_config_read_util.h"

// TODO: Wait for compatibility_config_center service data initialization. Refer to [【重要！】公共步骤 - 兼容配置中心接口的使用条件] for specific standards
// TODO: Remember to register and utilize custom.event.AppCompConfigChange on your own
auto [ret, val] = CompConfigReadUtil::GetConfigByApp("BundleName");
if (ret != CompConfigClient::E_OK) {
    // sth wrong happend
    // a retry mechanism should be implemented here for production readiness
} else {
    // Using variable val for subsequent operations
}

// TODO: Wait for compatibility_config_center service data initialization. Refer to [【重要！】公共步骤 - 兼容配置中心接口的使用条件] for specific standards
// TODO: Remember to register and utilize custom.event.CompConfigChange on your own
auto [ret, val] = CompConfigReadUtil::GetConfigByKeys({"key1", "key2", "key3"});
if (ret != CompConfigClient::E_OK) {
    // sth wrong happend
    // a retry mechanism should be implemented here for production readiness
} else {
    // Using variable val for subsequent operations
}
```

在具有【示例t_process_config数据表】的设备上的运行结果：

```cpp
auto [ret, val] = CompConfigReadUtil::GetConfigByApp("com.demo.bundle1");

// 正常场景下的val返回值如下
// {
//    "testOptionA": "{\"wideWindowMode\":4,\"supportSplit\":false}"
// }
// 注意 testOptionB 的 is_app_space_visible 列取值为0，因此不会被此函数读取


auto [ret, val] = CompConfigReadUtil::GetConfigByKeys(["modeOptions"]);

// 正常场景下的val返回值如下
// {
//     "com.demo.bundle2": {
//         "modeOptions": "{\"wideWindowMode\":4,\"supportSplit\":false}"
//     },
//     "com.demo.bundle3": {
//         "modeOptions": "{\"wideWindowMode\":6,\"squareWindowMode\":6,\"windowOptions\":{\"supportLandscapeFullscreen\":true}}"
//     }
// }
// 注意虽然 modeOptions 的 is_app_space_visible 列取值为0，但GetConfigByKeys的读取范围不会受到 is_app_space_visible 取值的影响
```

### AppSpaceCompConfigReader类的使用示例

```cpp
#include "app_space_comp_config_reader.h"

// TODO: Wait for compatibility_config_center service data initialization. Refer to [【重要！】公共步骤 - 兼容配置中心接口的使用条件] for specific standards
auto retInit = CompConfigClient::AppSpaceCompConfigReader::Init("bundleName"); // NOTE: This is just an example. It is recommended to call the init function in a multi-threaded environment
if (retInit != CompConfigClient::E_OK) {
    // sth wrong happend during init
    // a retry mechanism should be implemented here for production readiness
} else {
    auto [retGet, val] = AppSpaceCompConfigReader::GetConfig("key");
    if (retGet != CompConfigClient::E_OK) {
        // sth wrong happend during fetching configs
    } else {
        // Using variable val for subsequent operations
    }
}
```

在具有【示例t_process_config数据表】的设备上的运行结果：

```cpp
// 前序已经CompConfigClient::AppSpaceCompConfigReader::Init("com.demo.bundle1"); 并且成功
auto [ret, val] = CompConfigClient::AppSpaceCompConfigReader::GetConfig("testOptionA");

// 正常场景下的val取值
// {"wideWindowMode":4,"supportSplit":false}
// 注意这个类的读取范围会受到 is_app_space_visible 管控
```

### SystemCompConfigReader类的使用示例

```cpp
#include "system_comp_config_reader.h"

// TODO: Wait for compatibility_config_center service data initialization. Refer to [【重要！】公共步骤 - 兼容配置中心接口的使用条件] for specific standards
CompConfigClient::SystemCompConfigReader sccr;
auto retInit = sccr.Init({"key1", "key2", "key3"}); // NOTE: This is just an example. It is recommended to call the init function in a multi-threaded environment
if (retInit != CompConfigClient::E_OK) {
    // sth wrong happend during init
    // a retry mechanism should be implemented here for production readiness
} else {
    auto [retGet, val] = sccr.GetConfig("bundleName", {"key1", "key2", "key3"}); // Requested keys must be a subset of initialized keys
    // Specifically, to retrieve all data associated with a specific bundleName, use auto [retGet, val] = sccr.GetConfig("bundleName");
    if (retGet != CompConfigClient::E_OK) {
        // sth wrong happend during fetching configs
    } else {
        // Using variable val for subsequent operations
    }
}
```

在具有【示例t_process_config数据表】的设备上的运行结果：

```cpp
// 前序已经：
// CompConfigClient::SystemCompConfigReader sccr;
// sccr.Init({"modeOptions"}); 
// 并且成功
auto [ret, val] = sccr.GetConfig("com.demo.bundle2", {"modeOptions"});

// 正常场景下的val取值
// {
//    "modeOptions": "{\"wideWindowMode\":4,\"supportSplit\":false}"
// }
// 注意这个类的读取范围不会受到 is_app_space_visible 的影响
```

编译时的操作

build.gn内external_deps中的依赖为：compatibility_config_center:compconfigclient；

将“compatibility_config_center”添加到对应模块的bundle.json 的 components部分内；