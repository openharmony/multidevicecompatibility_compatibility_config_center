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

#ifdef COMP_CONFIG_CLIENT_TEST_MOCK
#define DataShare DataShareMock
#endif

#include <unordered_set>
#include "securec.h"
#include "comp_config_read_util_internal.h"
#include "comp_cfg_utils.h"
#include "iservice_registry.h"
#include "datashare_helper.h"
#include "datashare_predicates.h"
#include "datashare_result_set.h"
#include "datashare_values_bucket.h"
#include "service_table_info.h"
#include "client_internal_common.h"

namespace OHOS {
namespace CompConfigClient {
using CompConfigCommon::VectorToString;
using CompConfigCommon::COL_KEYNAME_NAME;
using CompConfigCommon::COL_KEYNAME_INDEX;
using CompConfigCommon::COL_BUNDLENAME_NAME;
using CompConfigCommon::COL_BUNDLENAME_INDEX;
using CompConfigCommon::COL_VALUE_NAME;
using CompConfigCommon::COL_VALUE_INDEX;
using CompConfigCommon::COL_APPVISIBLE_NAME;
using CompConfigCommon::COL_APPVISIBLE_INDEX;
using CompConfigReadUtil_::QueryDataShareResult;

int32_t CompConfigReadUtil_::Impl::transResultSet2PropertyValueMap_(
    const std::shared_ptr<DataShare::DataShareResultSet> &resultSet,
    PropertyValueMap& pValueMap)
{
    int32_t totalRows;
    resultSet->GetRowCount(totalRows);
    for (int32_t curRow = 0; curRow < totalRows; curRow++) {
        resultSet->GoToRow(curRow);
        std::string bundleNameStr;
        resultSet->GetString(COL_BUNDLENAME_INDEX, bundleNameStr);
        std::string keyNameStr;
        resultSet->GetString(COL_KEYNAME_INDEX, keyNameStr);
        std::string valueStr;
        resultSet->GetString(COL_VALUE_INDEX, valueStr);
        int32_t appVisibleInt = 0;
        resultSet->GetInt(COL_APPVISIBLE_INDEX, appVisibleInt);
        pValueMap.insert_or_assign(keyNameStr, valueStr);
        MDC_LOGD("GetDataShareData %{public}d, %{public}s, %{public}s, %{public}s, %{public}d",
            curRow, bundleNameStr.c_str(), keyNameStr.c_str(), valueStr.c_str(), appVisibleInt);
    }
    return totalRows;
}

int32_t CompConfigReadUtil_::Impl::transResultSet2AppPropertyValueMap_(
    const std::shared_ptr<DataShare::DataShareResultSet> &resultSet,
    AppPropertyValueMap& AppValueMap)
{
    int32_t totalRows;
    resultSet->GetRowCount(totalRows);
    for (int32_t curRow = 0; curRow < totalRows; curRow++) {
        resultSet->GoToRow(curRow);
        std::string bundleNameStr;
        resultSet->GetString(COL_BUNDLENAME_INDEX, bundleNameStr);
        std::string keyNameStr;
        resultSet->GetString(COL_KEYNAME_INDEX, keyNameStr);
        std::string valueStr;
        resultSet->GetString(COL_VALUE_INDEX, valueStr);
        int32_t appVisibleInt = 0;
        resultSet->GetInt(COL_APPVISIBLE_INDEX, appVisibleInt);
        AppValueMap[bundleNameStr][keyNameStr] = valueStr;
        MDC_LOGD("GetDataShareData %{public}d, %{public}s, %{public}s, %{public}s, %{public}d",
            curRow, bundleNameStr.c_str(), keyNameStr.c_str(), valueStr.c_str(), appVisibleInt);
    }
    return totalRows;
}

QueryDataShareResult CompConfigReadUtil_::Impl::QueryDataShare_(
    const char* dataShareURI, DataShare::DataSharePredicates& predicates)
{
    auto sam = GetSystemAbilityManager();
    if (sam == nullptr) {
        MDC_LOGE("GetSystemAbilityManager return nullptr");
        return {CompConfigClientStatus::DATASHARE_FAILED_NO_SAM, nullptr};
    }

    auto remoteObj = sam->GetSystemAbility(SA_TARGET_ID);
    if (remoteObj == nullptr) {
        MDC_LOGE("GetSystemAbility return nullptr");
        return {CompConfigClientStatus::DATASHARE_FAILED_NO_SA, nullptr};
    }

    auto [retDataShare, helper] = CreateDataShare(remoteObj, dataShareURI, "", 2);
    if (retDataShare != DataShare::E_OK) {
        MDC_LOGE("DataShareHelper creation failed: %{public}d", retDataShare);
        return {CompConfigClientStatus::DATASHARE_FAILED_NO_HELPER, nullptr};
    }

    std::vector<std::string> columns = {
        COL_BUNDLENAME_NAME, COL_APPVISIBLE_NAME, COL_KEYNAME_NAME, COL_VALUE_NAME};
    Uri uri = Uri(dataShareURI);
    auto resultSet = helper->Query(uri, predicates, columns);

    if (!helper->Release()) {
        MDC_LOGW("Release helper failed");
    }
    if (resultSet == nullptr) {
        MDC_LOGE("DataShare query returns nullptr");
        return {CompConfigClientStatus::DATASHARE_FAILED_NO_RESULT, nullptr};
    }

    return {CompConfigClientStatus::OK, resultSet};
}

std::pair<int32_t, PropertyValueMap> CompConfigReadUtil::GetConfigByApp(const std::string& bundleName)
{
    auto [ret, val] = CompConfigReadUtil_::Impl::GetConfigByApp(bundleName);
    return {static_cast<int32_t>(ret), val};
}

std::pair<CompConfigClientStatus, PropertyValueMap> CompConfigReadUtil_::Impl::GetConfigByApp(
    const std::string& bundleName)
{
    if (!DeviceHelper::ShouldEnableFeature()) {
        return {CompConfigClientStatus::OK, {}};
    }

    MDC_LOGD("CompConfigReadUtil fetches data, app: %{public}s", bundleName.c_str());
    if (bundleName.empty()) {
        MDC_LOGE("GetConfigByApp failed: bundleName is empty");
        return {CompConfigClientStatus::ERR_EMPTY_APP_NAME, {}};
    }

    bool isServiceReady = OHOS::system::GetBoolParameter(COMP_CONFIG_SERVICE_READY, false);
    if (!isServiceReady) {
        MDC_LOGE("GetConfigByApp failed, service data not ready");
    }

    DataShare::DataSharePredicates predicates;
    predicates.EqualTo(COL_BUNDLENAME_NAME, bundleName);
    predicates.And();
    predicates.EqualTo(COL_APPVISIBLE_NAME, 1);

    auto [status, resultSet] = QueryDataShare(DATASHARE_URI, predicates);
    if (status != CompConfigClientStatus::OK) {
        MDC_LOGE("QueryDataShare fail: %{public}d", status);
        return {CompConfigClientStatus::DATASHARE_FAILED, {}};
    }

    PropertyValueMap pValueMap = {};
    int32_t totalRows = transResultSet2PropertyValueMap(resultSet, pValueMap);
    MDC_LOGI("GetDataShareData return %{public}d result, bundle %{public}s", totalRows, bundleName.c_str());
    resultSet->Close();
    return {CompConfigClientStatus::OK, pValueMap};
}

std::pair<int32_t, AppPropertyValueMap> CompConfigReadUtil::GetConfigByKeys(
    const std::vector<std::string>& keys)
{
    auto [ret, val] = CompConfigReadUtil_::Impl::GetConfigByKeys(keys);
    return {static_cast<int32_t>(ret), val};
}

bool CompConfigReadUtil::IsFeatureEnable()
{
    return CompConfigCommon::DeviceHelper::ShouldEnableFeature_();
}

std::pair<CompConfigClientStatus, AppPropertyValueMap> CompConfigReadUtil_::Impl::GetConfigByKeys(
    const std::vector<std::string>& keys)
{
    if (!DeviceHelper::ShouldEnableFeature()) {
        return {CompConfigClientStatus::OK, {}};
    }

    if (keys.empty()) {
        MDC_LOGE("GetConfigByKeys fail: keys is empty");
        return {CompConfigClientStatus::ERR_EMPTY_KEY_NAME, {}};
    }
    MDC_LOGD("CompConfigReadUtil fetches data, keys: %{public}s",
        VectorToString(keys).c_str());

    bool isServiceReady = OHOS::system::GetBoolParameter(COMP_CONFIG_SERVICE_READY, false);
    if (!isServiceReady) {
        MDC_LOGE("GetConfigByKeys failed, service data not ready");
    }

    if (std::any_of(keys.begin(), keys.end(), [](const std::string& key) { return key.empty(); })) {
        MDC_LOGE("GetConfigByKeys fail: keys contain empty string");
        return {CompConfigClientStatus::ERR_EMPTY_KEY_NAME, {}};
    }

    DataShare::DataSharePredicates predicates;
    predicates.In(COL_KEYNAME_NAME, keys);

    auto [status, resultSet] = QueryDataShare(DATASHARE_URI, predicates);
    if (status != CompConfigClientStatus::OK) {
        MDC_LOGE("QueryDataShare fail: %{public}d", status);
        return {CompConfigClientStatus::DATASHARE_FAILED, {}};
    }

    AppPropertyValueMap AppValueMap = {};
    int32_t totalRows = transResultSet2AppPropertyValueMap(resultSet, AppValueMap);
    MDC_LOGI("GetDataShareData return %{public}d rows, first key: %{public}s", totalRows, keys[0].c_str());
    resultSet->Close();
    return {CompConfigClientStatus::OK, AppValueMap};
}

}  // namespace CompConfigClient
}  // namespace OHOS

using OHOS::CompConfigClient::PropertyValueMap;
using OHOS::CompConfigClient::AppPropertyValueMap;
using OHOS::CompConfigClient::CompConfigReadUtil;
using CompConfigReadUtilImpl = OHOS::CompConfigClient::CompConfigReadUtil_::Impl;

char* CompConfigReadUtilImpl::DuplicateString(const std::string& str)
{
    auto len = str.size() + 1;
    char* result = static_cast<char*>(malloc(len));
    if (result != nullptr) {
        memcpy_s(result, len, str.c_str(), len);
    }
    return result;
}

CompConfigKvEntry* CompConfigReadUtilImpl::ConvertPropertyValueMap(const PropertyValueMap& map, int32_t& count)
{
    count = static_cast<int32_t>(map.size());
    if (count == 0) {
        return nullptr;
    }
    CompConfigKvEntry* entries = static_cast<CompConfigKvEntry*>(malloc(sizeof(CompConfigKvEntry) * count));
    if (entries == nullptr) {
        count = 0;
        return nullptr;
    }
    int32_t i = 0;
    for (const auto& [key, value] : map) {
        entries[i].key = DuplicateString(key);
        entries[i].value = DuplicateString(value);
        i++;
    }
    return entries;
}

CompConfigAppKvEntry* CompConfigReadUtilImpl::ConvertAppPropertyValueMap(const AppPropertyValueMap& map, int32_t& count)
{
    count = 0;
    for (const auto& [bundleName, propMap] : map) {
        count += static_cast<int32_t>(propMap.size());
    }
    if (count == 0) {
        return nullptr;
    }
    CompConfigAppKvEntry* entries = static_cast<CompConfigAppKvEntry*>(malloc(sizeof(CompConfigAppKvEntry) * count));
    if (entries == nullptr) {
        count = 0;
        return nullptr;
    }
    int32_t i = 0;
    for (const auto& [bundleName, propMap] : map) {
        for (const auto& [key, value] : propMap) {
            entries[i].bundleName = DuplicateString(bundleName);
            entries[i].key = DuplicateString(key);
            entries[i].value = DuplicateString(value);
            i++;
        }
    }
    return entries;
}

CompConfigPropertyValueMapResult CompConfigReadUtil_GetConfigByApp(const char* bundleName)
{
    auto [ret, val] = CompConfigReadUtil::GetConfigByApp(std::string(bundleName));
    CompConfigPropertyValueMapResult result;
    result.ret = ret;
    result.entries = CompConfigReadUtilImpl::ConvertPropertyValueMap(val, result.entryCount);
    return result;
}

CompConfigAppPropertyValueMapResult CompConfigReadUtil_GetConfigByKeys(const char** keys, int32_t keyCount)
{
    std::vector<std::string> keyVec;
    if (keys != nullptr && keyCount > 0) {
        for (int32_t i = 0; i < keyCount; ++i) {
            keyVec.emplace_back(keys[i]);
        }
    }
    auto [ret, val] = CompConfigReadUtil::GetConfigByKeys(keyVec);
    CompConfigAppPropertyValueMapResult result;
    result.ret = ret;
    result.entries = CompConfigReadUtilImpl::ConvertAppPropertyValueMap(val, result.entryCount);
    return result;
}

int CompConfigReadUtil_ShouldEnableFeature(void)
{
    return OHOS::CompConfigCommon::DeviceHelper::ShouldEnableFeature() ? 1 : 0;
}

void CompConfigFreeStringResult(CompConfigStringResult* result)
{
    if (result == nullptr) {
        return;
    }
    free(static_cast<void*>(const_cast<char*>(result->value)));
    result->value = nullptr;
}

void CompConfigFreePropertyValueMapResult(CompConfigPropertyValueMapResult* result)
{
    if (result == nullptr) {
        return;
    }
    if (result->entries != nullptr) {
        for (int32_t i = 0; i < result->entryCount; ++i) {
            free(static_cast<void*>(const_cast<char*>(result->entries[i].key)));
            free(static_cast<void*>(const_cast<char*>(result->entries[i].value)));
        }
        free(result->entries);
        result->entries = nullptr;
    }
    result->entryCount = 0;
}

void CompConfigFreeAppPropertyValueMapResult(CompConfigAppPropertyValueMapResult* result)
{
    if (result == nullptr) {
        return;
    }
    if (result->entries != nullptr) {
        for (int32_t i = 0; i < result->entryCount; ++i) {
            free(static_cast<void*>(const_cast<char*>(result->entries[i].bundleName)));
            free(static_cast<void*>(const_cast<char*>(result->entries[i].key)));
            free(static_cast<void*>(const_cast<char*>(result->entries[i].value)));
        }
        free(result->entries);
        result->entries = nullptr;
    }
    result->entryCount = 0;
}

#ifdef COMP_CONFIG_CLIENT_TEST_MOCK
#undef DataShare
#endif
