/*
 * Copyright (c) 2026-2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef COMP_CONFIG_SERVICE_MOCK_BUNDLE_MGR_H
#define COMP_CONFIG_SERVICE_MOCK_BUNDLE_MGR_H

#include "bundle_mgr_interface.h"

namespace OHOS {
namespace AppExecFwk {

class MockBundleMgr : public IBundleMgr {
public:
    ErrCode GetBundleInstallStatus(const std::string &bundleName, const int32_t userId,
        BundleInstallStatus &bundleInstallStatus) override;
    ErrCode GetApplicationInfoV9(const std::string &bundleName, const int32_t flags, const int32_t userId,
        ApplicationInfo &applicationInfo) override;
    ErrCode GetApplicationInfosV9(int32_t flags, int32_t userId,
        std::vector<ApplicationInfo> &appInfos) override;
    ErrCode GetJsonProfile(ProfileType profileType, const std::string &bundleName,
        const std::string &moduleName, std::string &jsonProfile, const int32_t userId) override;
    ErrCode GetAllJsonProfile(ProfileType profileType, int32_t userId,
        std::vector<JsonProfileInfo> &profileInfos) override;
    sptr<IRemoteObject> AsObject() override;
};

}
}

#endif