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

#ifndef COMPCONFIG_READ_UTIL_INTERNAL_H
#define COMPCONFIG_READ_UTIL_INTERNAL_H

#include <unordered_map>
#include <unordered_set>
#include <string>
#include <memory>
#include <mutex>
#include "iservice_registry.h"
#include "datashare_helper.h"
#include "system_ability_definition.h"
#include "common_event_manager.h"
#include "comp_config_read_util.h"
#include "service_table_info.h"

namespace OHOS {
namespace CompConfigClient {
namespace CompConfigReadUtil_ {
using CompConfigCommon::DATASHARE_URI;
using CommonEventSubscriber = OHOS::EventFwk::CommonEventSubscriber;
using CommonEventData = OHOS::EventFwk::CommonEventData;
using CommonEventSubscribeInfo = OHOS::EventFwk::CommonEventSubscribeInfo;
using QueryDataShareResult = std::pair<CompConfigClientStatus, std::shared_ptr<DataShare::DataShareResultSet>>;

class Impl {
public:
    static QueryDataShareResult QueryDataShare_(
        const char* dataShareURI, DataShare::DataSharePredicates& predicates);

    static int32_t transResultSet2PropertyValueMap_(
        const std::shared_ptr<DataShare::DataShareResultSet>& dataShareResultSet,
        PropertyValueMap& valueMap);
    
    static int32_t transResultSet2AppPropertyValueMap_(
        const std::shared_ptr<DataShare::DataShareResultSet>& dataShareResultSet,
        AppPropertyValueMap& valueMap);
    
    inline static sptr<ISystemAbilityManager> GetSystemAbilityManager_()
    {
        return SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    }

    inline static int32_t SA_TARGET_ID = BUNDLE_MGR_SERVICE_SYS_ABILITY_ID; // COMPCONFIG_SERVICE_ID;

    static std::pair<CompConfigClientStatus, PropertyValueMap> GetConfigByApp(const std::string& bundleName);
    static std::pair<CompConfigClientStatus, AppPropertyValueMap> GetConfigByKeys(
        const std::vector<std::string>& keys);

    inline static std::function<decltype(QueryDataShare_)> QueryDataShare = QueryDataShare_;
    inline static std::function<decltype(GetSystemAbilityManager_)> GetSystemAbilityManager = GetSystemAbilityManager_;
    inline static std::function<decltype(DataShare::DataShareHelper::Create)> CreateDataShare =
        &DataShare::DataShareHelper::Create;
    inline static std::function<decltype(transResultSet2PropertyValueMap_)> transResultSet2PropertyValueMap =
        transResultSet2PropertyValueMap_;
    inline static std::function<decltype(transResultSet2AppPropertyValueMap_)> transResultSet2AppPropertyValueMap =
        transResultSet2AppPropertyValueMap_;
};

}
}
}

#endif