/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

#include "json_utils.h"

#include <map>
#include "cJSON.h"
#include "log_util.h"

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#include "json_utils_mock.h"
#define cJSON_Duplicate cJSON_Duplicate_Mock
#define cJSON_PrintUnformatted cJSON_PrintUnformatted_Mock
#endif

using namespace OHOS::CompConfigCommon;

namespace OHOS {
namespace CompConfigService {
namespace Utils {

inline constexpr const std::int32_t IDX_VALUE = 1;

namespace {
void MergeJsonObjectItems(cJSON* result, cJSON* jsonObject)
{
    if (!result || !jsonObject) {
        return;
    }

    cJSON *item = jsonObject->child;
    while (item) {
        cJSON *itemCopy = cJSON_Duplicate(item, IDX_VALUE);
        if (itemCopy != nullptr && item->string != nullptr) {
            if (cJSON_HasObjectItem(result, item->string)) {
                cJSON_DeleteItemFromObject(result, item->string);
            }
            cJSON_AddItemToObject(result, item->string, itemCopy);
        } else if (itemCopy != nullptr) {
            cJSON_Delete(itemCopy);
        }
        item = item->next;
    }
}
}

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
void MergeJsonObjectItemsForTest(cJSON* result, cJSON* jsonObject)
{
    MergeJsonObjectItems(result, jsonObject);
}
#endif

std::string MergeJsonObjects(const std::vector<std::string> &jsonList)
{
    if (jsonList.empty()) {
        return "";
    }
    if (jsonList.size() == 1) {
        return jsonList[0];
    }

    cJSON *result = cJSON_CreateObject();

    for (const auto &jsonStr : jsonList) {
        cJSON *root = cJSON_Parse(jsonStr.c_str());
        if (!root || !cJSON_IsObject(root)) {
            MDC_LOGE("Invalid JSON: '%{public}s'", jsonStr.c_str());
            if (root) {
                cJSON_Delete(root);
            }
            continue;
        }

        MergeJsonObjectItems(result, root);
        cJSON_Delete(root);
    }

    char *mergedStr = cJSON_PrintUnformatted(result);
    std::string ret(mergedStr ? mergedStr : "");
    if (mergedStr) {
        cJSON_free(mergedStr);
    }
    cJSON_Delete(result);
    return ret;
}

std::vector<RawSystemConfigData> MergeInternalConfigs(const std::vector<RawSystemConfigData> &configs)
{
    std::map<std::string, std::vector<std::string>> bundleValues;

    for (const auto &config : configs) {
        bundleValues[config.bundleName].push_back(config.value);
    }

    std::vector<RawSystemConfigData> result;
    for (const auto &[bundleName, values] : bundleValues) {
        RawSystemConfigData mergedConfig;
        mergedConfig.bundleName = bundleName;
        mergedConfig.value = MergeJsonObjects(values);
        result.push_back(mergedConfig);
    }

    MDC_LOGI("Merged %{public}zu configs to %{public}zu unique bundles", configs.size(), result.size());
    return result;
}

} // Utils
} // CompConfigService
} // OHOS

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
#undef cJSON_Duplicate
#undef cJSON_PrintUnformatted
#endif
