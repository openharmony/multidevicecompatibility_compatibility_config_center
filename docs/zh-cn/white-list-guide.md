# 关于预置配置的格式说明及版本比较机制

## 预置配置的存放位置

有三个目录存放预置配置

1）随ROM发布的预置配置存放在/system/etc/multDeviceCenter/（后续简称为 **ROM**目录）：

2）单独放置的更新的预置配置会放在/data/service/el1/public/update/param_service/install/system/etc/multDeviceCenter/（后续简称为 **更新**目录）

3）兼容配置中心会把预置配置备份到/data/service/el1/public/multidevicecompatibility/compatibility_config_center/（后续简称为 **备份**目录）：

## 预置配置的格式

预置配置均为标准的json格式文件，其内容示例如下：

```json
{
  "com.demo.bundlename1": { // bundle名称
    "modeOptions": { // 这个bundle对应的具体配置
      "wideWindowMode": 4,
      "supportSplit": false
    }
  },
  "com.demo.bundlename2": {
    "modeOptions": {
      "wideWindowMode": 6,
      "windowOptions": {
        "supportLandscapeFullscreen": true
      },
      "arkUIOptions": {
        "fullScreenPages": [
          "pageName1"
        ]
      }
    },
    "modeExtendOptions": {
      "cameraPageDisable": 2
    }
  }
}

```

## 预置配置的版本比较机制

**ROM**目录和**更新**目录下各自有一个version.txt文件，该文件格式如：

```
version=1.10.26.183
```

比较“**ROM**目录下的version.txt” 和 “**更新**目录下的version.txt”，把更大的版本号记为 vMax；

把 “**备份**目录下的version.txt” 记为 vBackup

如果某个 version.txt 不存在，那么版本号记为0（最小的版本号）

在开机启动时会比较vMax 和 vBackup：

1）如果 vMax > vBackup

那么 根据 **ROM** 和 **更新** 中版本号更大的预置配置，更新 t_processed_config、t_raw_system_config、t_app_version 这三张表

更新成功后，将所用的预置配置和version.txt复制到 **备份** 目录中

2）如果 vMax <= vBackup

那么更新 t_processed_config 和 t_app_version 这两张表