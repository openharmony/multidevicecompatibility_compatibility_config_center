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

#include <gtest/gtest.h>
#include <memory>
#include <string>
#include "mock_hilog.h"
#include "cJSON.h"
#include "config_meta_helper.h"
#include "comp_config_service_common.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigService;

namespace {
class ConfigMetaHelperTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static std::unique_ptr<cJSON, void(*)(cJSON*)> CreateTestConfigMetaJson();
};

std::unique_ptr<cJSON, void(*)(cJSON*)> ConfigMetaHelperTest::CreateTestConfigMetaJson()
{
    cJSON* root = cJSON_CreateArray();
    auto deleter = [](cJSON* p) { cJSON_Delete(p); };
    std::unique_ptr<cJSON, void(*)(cJSON*)> json(root, deleter);

    cJSON* item1 = cJSON_CreateObject();
    cJSON_AddStringToObject(item1, "namespace", "camera");
    cJSON* arr1 = cJSON_CreateArray();
    cJSON_AddItemToArray(arr1, cJSON_CreateString("visibleKey1"));
    cJSON_AddItemToArray(arr1, cJSON_CreateString("visibleKey2"));
    cJSON_AddItemToObject(item1, "appSpaceVisibleKeys", arr1);
    cJSON* easyGoMapping1 = cJSON_CreateObject();
    cJSON_AddStringToObject(easyGoMapping1, "cameraOptions", "cameraOptions");
    cJSON_AddItemToObject(item1, "easyGoMapping", easyGoMapping1);
    cJSON_AddItemToArray(root, item1);

    cJSON* item2 = cJSON_CreateObject();
    cJSON_AddStringToObject(item2, "namespace", "display");
    cJSON* arr2 = cJSON_CreateArray();
    cJSON_AddItemToArray(arr2, cJSON_CreateString("displayKey"));
    cJSON_AddItemToObject(item2, "appSpaceVisibleKeys", arr2);
    cJSON* easyGoMapping2 = cJSON_CreateObject();
    cJSON_AddStringToObject(easyGoMapping2, "displayModeOptions", "modeOptions");
    cJSON_AddItemToObject(item2, "easyGoMapping", easyGoMapping2);
    cJSON_AddItemToArray(root, item2);

    return json;
}

void ConfigMetaHelperTest::SetUpTestCase() {}

void ConfigMetaHelperTest::TearDownTestCase() {}

void ConfigMetaHelperTest::SetUp()
{
    g_mockHiLogIsLoggableReturnValue = true;
}

void ConfigMetaHelperTest::TearDown() {}

HWTEST_F(ConfigMetaHelperTest, GetInstance_ReturnsSameInstance, TestSize.Level1)
{
    ConfigMetaHelper& instance1 = ConfigMetaHelper::GetInstance();
    ConfigMetaHelper& instance2 = ConfigMetaHelper::GetInstance();

    ASSERT_EQ(&instance1, &instance2);
}

HWTEST_F(ConfigMetaHelperTest, Init_WithAppSpaceVisibleKeys, TestSize.Level1)
{
    cJSON* rootObject{cJSON_Parse(R"(
        {
            "forcesplit_applist": {
                "appSpaceVisibleKeys": [
                    "key1"
                ]
            },
            "camera_applist": {
                "appSpaceVisibleKeys": [
                    "key2"
                ]
            }
        }
    )")};
    ConfigMetaHelper::GetInstance().Init(rootObject, "");

    ASSERT_TRUE(ConfigMetaHelper::GetInstance().IsAppSpaceVisible("key1"));
    ASSERT_TRUE(ConfigMetaHelper::GetInstance().IsAppSpaceVisible("key2"));
    ASSERT_FALSE(ConfigMetaHelper::GetInstance().IsAppSpaceVisible("key3"));
    cJSON_Delete(rootObject);
}

HWTEST_F(ConfigMetaHelperTest, TestCompatibleConfigIsEnabled_NotObject, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    cJSON* notObject = cJSON_CreateString("not an object");

    bool result = helper.CompatibleConfigIsEnabled(notObject, "foldable");

    EXPECT_FALSE(result);
    cJSON_Delete(notObject);
}

HWTEST_F(ConfigMetaHelperTest, TestCompatibleConfigIsEnabled_NoExcludeProductSeries, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    cJSON* object = cJSON_CreateObject();
    cJSON_AddStringToObject(object, "someKey", "someValue");

    bool result = helper.CompatibleConfigIsEnabled(object, "foldable");

    EXPECT_TRUE(result);
    cJSON_Delete(object);
}

HWTEST_F(ConfigMetaHelperTest, TestCompatibleConfigIsEnabled_WithExcludeMatching, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    cJSON* object = cJSON_CreateObject();
    cJSON* excludeArray = cJSON_CreateArray();
    cJSON_AddItemToArray(excludeArray, cJSON_CreateString("foldable"));
    cJSON_AddItemToArray(excludeArray, cJSON_CreateString("tablet"));
    cJSON_AddItemToObject(object, "excludeProductSeries", excludeArray);

    bool result = helper.CompatibleConfigIsEnabled(object, "foldable");

    EXPECT_FALSE(result);
    cJSON_Delete(object);
}

HWTEST_F(ConfigMetaHelperTest, TestCompatibleConfigIsEnabled_WithExcludeNotMatching, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    cJSON* object = cJSON_CreateObject();
    cJSON* excludeArray = cJSON_CreateArray();
    cJSON_AddItemToArray(excludeArray, cJSON_CreateString("tablet"));
    cJSON_AddItemToArray(excludeArray, cJSON_CreateString("desktop"));
    cJSON_AddItemToObject(object, "excludeProductSeries", excludeArray);

    bool result = helper.CompatibleConfigIsEnabled(object, "foldable");

    EXPECT_TRUE(result);
    cJSON_Delete(object);
}

HWTEST_F(ConfigMetaHelperTest, TestCreateEasyGoMappingMap_WithValidData, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    auto json = CreateTestConfigMetaJson();

    helper.Init(json.get(), "foldable");

    auto mappingMap = helper.GetEasyGoMappingMap();
    EXPECT_FALSE(mappingMap.empty());
}

HWTEST_F(ConfigMetaHelperTest, TestCreateEasyGoMappingMap_EasyGoMappingEmpty, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    cJSON* root = cJSON_CreateArray();
    auto deleter = [](cJSON* p) { cJSON_Delete(p); };
    std::unique_ptr<cJSON, void(*)(cJSON*)> json(root, deleter);

    cJSON* item = cJSON_CreateObject();
    cJSON_AddStringToObject(item, "namespace", "test");
    cJSON* arr = cJSON_CreateArray();
    cJSON_AddItemToArray(arr, cJSON_CreateString("key"));
    cJSON_AddItemToObject(item, "appSpaceVisibleKeys", arr);
    cJSON_AddItemToArray(root, item);

    helper.Init(json.get(), "foldable");

    auto mappingMap = helper.GetEasyGoMappingMap();
    EXPECT_FALSE(mappingMap.empty());
}

HWTEST_F(ConfigMetaHelperTest, TestCreateCompatibleConfigEnabledMap_ConfigMetaItemStringIsNull, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    cJSON* root = cJSON_CreateArray();
    auto deleter = [](cJSON* p) { cJSON_Delete(p); };
    std::unique_ptr<cJSON, void(*)(cJSON*)> json(root, deleter);

    cJSON* item = cJSON_CreateObject();
    cJSON_AddStringToObject(item, "namespace", "test");
    cJSON* arr = cJSON_CreateArray();
    cJSON_AddItemToArray(arr, cJSON_CreateString("key"));
    cJSON_AddItemToObject(item, "appSpaceVisibleKeys", arr);
    cJSON* easyGoMapping = cJSON_CreateObject();
    cJSON_AddStringToObject(easyGoMapping, "testOptions", "testOptions");
    cJSON_AddItemToObject(item, "easyGoMapping", easyGoMapping);
    cJSON_AddItemToArray(root, item);

    helper.Init(json.get(), "foldable");
}

HWTEST_F(ConfigMetaHelperTest, TestIsAppSpaceVisible, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    cJSON* rootObject = cJSON_CreateObject();
    cJSON* item1 = cJSON_CreateObject();
    cJSON* arr1 = cJSON_CreateArray();
    cJSON_AddItemToArray(arr1, cJSON_CreateString("visibleKey1"));
    cJSON_AddItemToArray(arr1, cJSON_CreateString("visibleKey2"));
    cJSON_AddItemToObject(item1, "appSpaceVisibleKeys", arr1);
    cJSON_AddStringToObject(item1, "namespace", "camera");
    cJSON_AddItemToObject(rootObject, "camera_applist", item1);

    helper.Init(rootObject, "foldable");

    EXPECT_TRUE(helper.IsAppSpaceVisible("cameravisibleKey1"));
    EXPECT_TRUE(helper.IsAppSpaceVisible("cameravisibleKey2"));
    EXPECT_FALSE(helper.IsAppSpaceVisible("nonexistent"));

    cJSON_Delete(rootObject);
}

HWTEST_F(ConfigMetaHelperTest, TestIsCompatibleConfigEnable, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    auto json = CreateTestConfigMetaJson();

    helper.Init(json.get(), "foldable");

    bool result = helper.IsCompatibleConfigEnable("cameraOptions");
    EXPECT_TRUE(result);
}

HWTEST_F(ConfigMetaHelperTest, TestCompatibleConfigIsEnabled_ExcludeProductSeriesNotArray, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    cJSON* object = cJSON_CreateObject();
    cJSON_AddStringToObject(object, "excludeProductSeries", "not an array");

    bool result = helper.CompatibleConfigIsEnabled(object, "foldable");

    EXPECT_TRUE(result);
    cJSON_Delete(object);
}

HWTEST_F(ConfigMetaHelperTest, TestInit_HiLogIsLoggableTrue, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    g_mockHiLogIsLoggableReturnValue = true;

    auto json = CreateTestConfigMetaJson();
    helper.Init(json.get(), "foldable");

    EXPECT_FALSE(helper.GetEasyGoMappingMap().empty());
}

HWTEST_F(ConfigMetaHelperTest, TestInit_HiLogIsLoggableFalse, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    g_mockHiLogIsLoggableReturnValue = false;

    auto json = CreateTestConfigMetaJson();
    helper.Init(json.get(), "foldable");

    EXPECT_FALSE(helper.GetEasyGoMappingMap().empty());
}

HWTEST_F(ConfigMetaHelperTest, TestCreateEasyGoMappingMap_EasyGoMappingNotObject, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    cJSON* root = cJSON_CreateArray();
    auto deleter = [](cJSON* p) { cJSON_Delete(p); };
    std::unique_ptr<cJSON, void(*)(cJSON*)> json(root, deleter);

    cJSON* item = cJSON_CreateObject();
    cJSON_AddStringToObject(item, "namespace", "test");
    cJSON_AddStringToObject(item, "easyGoMapping", "not an object");
    cJSON_AddItemToArray(root, item);

    helper.easyGoMappingMap_.clear();
    helper.CreateEasyGoMappingMap(json.get(), "foldable");

    auto mappingMap = helper.GetEasyGoMappingMap();
    EXPECT_TRUE(mappingMap.empty());
}

HWTEST_F(ConfigMetaHelperTest, TestCreateEasyGoMappingMap_EasyGoMappingItemNotObject, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    cJSON* root = cJSON_CreateArray();
    auto deleter = [](cJSON* p) { cJSON_Delete(p); };
    std::unique_ptr<cJSON, void(*)(cJSON*)> json(root, deleter);

    cJSON* item = cJSON_CreateObject();
    cJSON_AddStringToObject(item, "namespace", "test");
    cJSON* easyGoMapping = cJSON_CreateArray();
    cJSON_AddItemToArray(easyGoMapping, cJSON_CreateString("not an object"));
    cJSON_AddItemToObject(item, "easyGoMapping", easyGoMapping);
    cJSON_AddItemToArray(root, item);

    helper.easyGoMappingMap_.clear();
    helper.CreateEasyGoMappingMap(json.get(), "foldable");

    auto mappingMap = helper.GetEasyGoMappingMap();
    EXPECT_TRUE(mappingMap.empty());
}

HWTEST_F(ConfigMetaHelperTest, TestCreateEasyGoMappingMap_SystemConfigNameNotString, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    cJSON* root = cJSON_CreateArray();
    auto deleter = [](cJSON* p) { cJSON_Delete(p); };
    std::unique_ptr<cJSON, void(*)(cJSON*)> json(root, deleter);

    cJSON* item = cJSON_CreateObject();
    cJSON_AddStringToObject(item, "namespace", "test");
    cJSON* easyGoMapping = cJSON_CreateObject();
    cJSON* mappingItem = cJSON_CreateObject();
    cJSON_AddNumberToObject(mappingItem, "systemConfigName", 123);
    cJSON_AddItemToObject(easyGoMapping, "testOptions", mappingItem);
    cJSON_AddItemToObject(item, "easyGoMapping", easyGoMapping);
    cJSON_AddItemToArray(root, item);

    helper.easyGoMappingMap_.clear();
    helper.CreateEasyGoMappingMap(json.get(), "foldable");

    auto mappingMap = helper.GetEasyGoMappingMap();
    EXPECT_TRUE(mappingMap.empty());
}

HWTEST_F(ConfigMetaHelperTest, TestCreateEasyGoMappingMap_WithNamespace, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    cJSON* root = cJSON_CreateArray();
    auto deleter = [](cJSON* p) { cJSON_Delete(p); };
    std::unique_ptr<cJSON, void(*)(cJSON*)> json(root, deleter);

    cJSON* item = cJSON_CreateObject();
    cJSON_AddStringToObject(item, "namespace", "camera");
    cJSON* easyGoMapping = cJSON_CreateObject();
    cJSON* mappingItem = cJSON_CreateObject();
    cJSON_AddStringToObject(mappingItem, "systemConfigName", "cameraOptions");
    cJSON_AddItemToObject(easyGoMapping, "cameraOptions", mappingItem);
    cJSON_AddItemToObject(item, "easyGoMapping", easyGoMapping);
    cJSON_AddItemToArray(root, item);

    helper.easyGoMappingMap_.clear();
    helper.CreateEasyGoMappingMap(json.get(), "foldable");

    auto mappingMap = helper.GetEasyGoMappingMap();
    EXPECT_FALSE(mappingMap.empty());
    EXPECT_EQ(mappingMap["cameraOptions"], "camera:cameraOptions");
}

HWTEST_F(ConfigMetaHelperTest, TestCreateEasyGoMappingMap_WithoutNamespace, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    cJSON* root = cJSON_CreateArray();
    auto deleter = [](cJSON* p) { cJSON_Delete(p); };
    std::unique_ptr<cJSON, void(*)(cJSON*)> json(root, deleter);

    cJSON* item = cJSON_CreateObject();
    cJSON* easyGoMapping = cJSON_CreateObject();
    cJSON* mappingItem = cJSON_CreateObject();
    cJSON_AddStringToObject(mappingItem, "systemConfigName", "displayOptions");
    cJSON_AddItemToObject(easyGoMapping, "displayOptions", mappingItem);
    cJSON_AddItemToObject(item, "easyGoMapping", easyGoMapping);
    cJSON_AddItemToArray(root, item);

    helper.easyGoMappingMap_.clear();
    helper.CreateEasyGoMappingMap(json.get(), "foldable");

    auto mappingMap = helper.GetEasyGoMappingMap();
    EXPECT_FALSE(mappingMap.empty());
    EXPECT_EQ(mappingMap["displayOptions"], "displayOptions");
}

HWTEST_F(ConfigMetaHelperTest, TestCreateEasyGoMappingMap_EmptyArray, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    cJSON* root = cJSON_CreateArray();
    auto deleter = [](cJSON* p) { cJSON_Delete(p); };
    std::unique_ptr<cJSON, void(*)(cJSON*)> json(root, deleter);

    helper.easyGoMappingMap_.clear();
    helper.CreateEasyGoMappingMap(json.get(), "foldable");

    auto mappingMap = helper.GetEasyGoMappingMap();
    EXPECT_TRUE(mappingMap.empty());
}

HWTEST_F(ConfigMetaHelperTest, TestCollectEasyGoMappingKeys_WithMapping, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    cJSON* root = cJSON_CreateArray();
    auto deleter = [](cJSON* p) { cJSON_Delete(p); };
    std::unique_ptr<cJSON, void(*)(cJSON*)> json(root, deleter);

    cJSON* item1 = cJSON_CreateObject();
    cJSON_AddStringToObject(item1, "namespace", "camera");
    cJSON* easyGoMapping1 = cJSON_CreateObject();
    cJSON* mappingItem1 = cJSON_CreateObject();
    cJSON_AddStringToObject(mappingItem1, "systemConfigName", "cameraOptions");
    cJSON_AddItemToObject(easyGoMapping1, "cameraOptions", mappingItem1);
    cJSON_AddItemToObject(item1, "easyGoMapping", easyGoMapping1);
    cJSON_AddItemToArray(root, item1);

    cJSON* item2 = cJSON_CreateObject();
    cJSON_AddStringToObject(item2, "namespace", "display");
    cJSON* easyGoMapping2 = cJSON_CreateObject();
    cJSON* mappingItem2 = cJSON_CreateObject();
    cJSON_AddStringToObject(mappingItem2, "systemConfigName", "modeOptions");
    cJSON_AddItemToObject(easyGoMapping2, "displayModeOptions", mappingItem2);
    cJSON_AddItemToObject(item2, "easyGoMapping", easyGoMapping2);
    cJSON_AddItemToArray(root, item2);

    helper.easyGoMappingMap_.clear();
    helper.CreateEasyGoMappingMap(json.get(), "foldable");

    // item1 maps cameraOptions -> camera:cameraOptions (namespace "camera"),
    // item2 maps displayModeOptions -> display:modeOptions (namespace "display"),
    // so the collected value set is {"camera:cameraOptions", "display:modeOptions"}.
    auto keys = helper.CollectEasyGoMappingKeys();
    EXPECT_EQ(keys.size(), 2);
    EXPECT_NE(keys.find("camera:cameraOptions"), keys.end());
    EXPECT_NE(keys.find("display:modeOptions"), keys.end());
}

HWTEST_F(ConfigMetaHelperTest, TestCollectEasyGoMappingKeys_EmptyMapping, TestSize.Level1)
{
    ConfigMetaHelper& helper = ConfigMetaHelper::GetInstance();
    cJSON* root = cJSON_CreateArray();
    auto deleter = [](cJSON* p) { cJSON_Delete(p); };
    std::unique_ptr<cJSON, void(*)(cJSON*)> json(root, deleter);

    helper.easyGoMappingMap_.clear();
    helper.easyGoMappingKeysCache_.clear();
    helper.CreateEasyGoMappingMap(json.get(), "foldable");

    auto keys = helper.CollectEasyGoMappingKeys();
    EXPECT_TRUE(keys.empty());
}
}
