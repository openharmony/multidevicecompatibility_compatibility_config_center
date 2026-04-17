#ifndef COMP_CONFIG_DATA_SERVICE_H
#define COMP_CONFIG_DATA_SERVICE_H
#include <string>
#include <sqlite3.h>
#include <vector>
#include <memory>
#include <mutex>
#include "sqlite3sym.h"
namespace OHOS {
namespace CompConfigDataStorage {
struct ProcessedConfigData {
    std::string bundle_name;
    bool is_app_space_visible;
    std::string key_name;
    std::string value;
};
struct RawSystemConfigData
{
    std::string bundle_name;
    std::string value;
};
struct AppVersionData {
    std::string bundle_name;
    std::string version;
    bool has_profile_override;
};
class CompConfigDataStorage {
public:
    explicit CompConfigDataStorage();
    ~CompConfigDataStorage() = default;

    static void SetSharedDB(std::shared_ptr<sqlite3> db);
    static std::shared_ptr<sqlite3> GetSharedDB();
    static void ReleaseSharedDB();

    int32_t initDB(std::shared_ptr<sqlite3>& db);
    int32_t upgradeDB(std::shared_ptr<sqlite3>& db);

    int32_t createProcessedConfigTable(std::shared_ptr<sqlite3>& db);
    int32_t insertProcessedConfig(std::shared_ptr<sqlite3>& db, const ProcessedConfigData& data);
    int32_t batchInsertProcessedConfig(std::shared_ptr<sqlite3>& db, const std::vector<ProcessedConfigData>& configs);
    int32_t getProcessedConfigByBundle(std::shared_ptr<sqlite3>& db, const std::string& bundleName,
        std::vector<ProcessedConfigData>& configs);
    int32_t getProcessedConfigByKey(std::shared_ptr<sqlite3>& db, const std::string& keyName,
        std::vector<ProcessedConfigData>& configs);


    int32_t createRawSystemConfigTable(std::shared_ptr<sqlite3>& db);
    int32_t insertRawSystemConfig(std::shared_ptr<sqlite3>& db, const RawSystemConfigData& config);
    int32_t mergeRawSystemConfig(std::shared_ptr<sqlite3>& db, const RawSystemConfigData& config);
    int32_t getRawSystemConfigByBundle(std::shared_ptr<sqlite3>& db, const std::string& bundleName,
        std::vector<RawSystemConfigData>& configs);

    int32_t createAppVersionTable(std::shared_ptr<sqlite3>& db);
    int32_t insertAppVersion(std::shared_ptr<sqlite3>& db, const AppVersionData& version);
    int32_t batchInsertOrUpdateAppVersion(std::shared_ptr<sqlite3>& db, const std::vector<AppVersionData>& versions);
    int32_t updateAppVersion(std::shared_ptr<sqlite3>& db, const AppVersionData& version);
    int32_t getAppVersionByBundle(std::shared_ptr<sqlite3>& db, const std::string& bundleName, AppVersionData& version);
    int32_t getAllAppVersion(std::shared_ptr<sqlite3>& db, std::vector<AppVersionData>& versions);
    int32_t deleteAppVersionByBundle(std::shared_ptr<sqlite3>& db, const std::string& bundleName);
    int32_t batchDeleteAppVersionByBundles(std::shared_ptr<sqlite3>& db, const std::vector<std::string>& bundleNames);

private:
    const char* DATABASE_STORAGE_PATH = "/data/JV.db";
    const char* DATABASE_STORAGE_DIR = "/data";
    const std::string CREATE_PROCESSED_CONFIG_TABLE_SQL = 
    "CREATE TABLE IF NOT EXISTS ProcessedConfig ("
        "bundle_name TEXT NOT NULL,"
        "is_app_space_visible INTEGER NOT NULL,"
        "key_name TEXT NOT NULL,"
        "value TEXT NOT NULL,"
        "PRIMARY KEY (bundle_name, is_app_space_visible, key_name)"
        ");";
    
    const std::string CREATE_RAW_SYSTEM_CONFIG_TABLE_SQL =
    "CREATE TABLE IF NOT EXISTS RawSystemConfig ("
        "bundle_name TEXT PRIMARY KEY,"
        "value TEXT NOT NULL"
        ");";

    const std::string CREATE_APP_VERSION_TABLE_SQL =
    "CREATE TABLE IF NOT EXISTS AppVersion ("  
        "bundle_name TEXT PRIMARY KEY,"
        "version TEXT NOT NULL,"
        "has_profile_override BOOLEAN NOT NULL DEFAULT FALSE"
        ");";

    static std::shared_ptr<sqlite3> sharedDB_;
    static std::mutex dbMutex_;

    int32_t executeSQL(std::shared_ptr<sqlite3>& db, const std::string& sql, std::string& error_msg);
    int32_t beginTransaction(std::shared_ptr<sqlite3>& db);
    int32_t commitTransaction(std::shared_ptr<sqlite3>& db);
    int32_t rollbackTransaction(std::shared_ptr<sqlite3>& db);

    std::string mergeJsonObjects(const std::string& existingJson, const std::string& newJson);
};
} // namespace compconfig
} // namespace OHOS
#endif // COMP_CONFIG_DATA_SERVICE_H