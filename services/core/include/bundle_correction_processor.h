#ifndef BUNDLE_CORRECTION_PROCESSOR_H
#define BUNDLE_CORRECTION_PROCESSOR_H

#include <string>
#include <vector>
#include <map>
#include <memory>
#include "bundle_config_processor.h"
#include "compconfigstorage.h"

namespace OHOS {

namespace CompConfigService {

class BundleCorrectionProcessor {
public:
    BundleCorrectionProcessor() = default;
    ~BundleCorrectionProcessor() = default;

    int32_t PerformBundleCorrection(std::shared_ptr<sqlite3>& db);

    std::map<std::string, CompConfigDataStorage::AppVersionData> GetStoredAppVersionMap() const {return storedAppVersionMap_;}
    std::map<std::string, CompConfigDataStorage::AppVersionData> GetCurrentBundleVersionMap() const {return currentBundleVersionMap_;}

private:
    int32_t LoadCurrentBundleInfo(std::shared_ptr<sqlite3>& db);
    int32_t LoadStoredAppVersions(std::shared_ptr<sqlite3>& db);
    int32_t CompareAndCorrectBundles(std::shared_ptr<sqlite3>& db);

    std::vector<CompConfigDataStorage::AppVersionData> bundleInfoList_;
    std::map<std::string, CompConfigDataStorage::AppVersionData> storedAppVersionMap_;
    std::map<std::string, CompConfigDataStorage::AppVersionData> currentBundleVersionMap_;
};

} // namespace CompConfigService

} // namespace OHOS
#endif // BUNDLE_CORRECTION_PROCESSOR_H
