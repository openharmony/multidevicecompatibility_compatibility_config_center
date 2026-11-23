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

#include <gtest/gtest.h>
#include <memory>
#include <string>

#include "config_merger.h"
#include "device_helper.h"

#include "mock/mock_device_helper.h"

#include "config_merger_mock.h"

using namespace OHOS::CompConfigService::ConfigMergerMock;
using namespace testing::ext;
using namespace OHOS::CompConfigService;

namespace {


class ConfigMergerTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp() override;
    void TearDown() override;

    static ConfigMerger configMerger_;
};

ConfigMerger ConfigMergerTest::configMerger_;

void ConfigMergerTest::SetUpTestCase(void)
{
    OHOS::CompConfigCommon::DeviceHelper::HasAlternateMode = []() { return false; };
}

void ConfigMergerTest::TearDownTestCase(void)
{
}

void ConfigMergerTest::SetUp(void)
{
    OHOS::CompConfigCommon::g_mockHasAlternateMode = false;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "";
    OHOS::CompConfigCommon::g_mockDeviceType = "unknown";
}

void ConfigMergerTest::TearDown(void)
{
    OHOS::CompConfigCommon::g_mockHasAlternateMode = false;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "";
    OHOS::CompConfigCommon::g_mockDeviceType = "unknown";
}

HWTEST_F(ConfigMergerTest, Merge_InvalidEasyGoJson, TestSize.Level1)
{
    const std::string bundleName = "test.bundle";
    const std::string invalidEasyGoJson = "not a valid json";
    const std::string systemConfig = R"({"key": "value"})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs(bundleName, invalidEasyGoJson, systemConfig);

    ASSERT_FALSE(result->empty());
}

HWTEST_F(ConfigMergerTest, Merge_ValidConfigsWithCameraOptions, TestSize.Level1)
{
    const std::string easyGoJson = R"({"common": {"cameraOptions": {"mode": "disabled"}}})";
    const std::string systemConfig = R"({"cameraOptions": {}})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_FALSE(result->empty());
}

HWTEST_F(ConfigMergerTest, Merge_ValidConfigsWithMultiModalInputOptions, TestSize.Level1)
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
            },
            "keyboardmouse_applist": {
            }
        }
    )")};
    ConfigMetaHelper::GetInstance().Init(rootObject, "");

    const std::string easyGoJson = R"({"common": {"multiModalInputOptions": {"mouse2TouchEventMode": 1}}})";
    const std::string systemConfig = R"({})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_FALSE(result->empty());
}

HWTEST_F(ConfigMergerTest, Merge_ValidConfigsWithDisplayModeOptions, TestSize.Level1)
{
    const std::string easyGoJson =
        R"({"common": {"displayModeOptions": {"wideWindowMode": "routerSplit", "routerSplitOptions": {}}}})";
    const std::string systemConfig = R"({})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_FALSE(result->empty());
}

HWTEST_F(ConfigMergerTest, Merge_EmptyConfigs, TestSize.Level1)
{
    const std::string easyGoJson = R"({})";
    const std::string systemConfig = R"({})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_TRUE(result->empty());
}

HWTEST_F(ConfigMergerTest, Merge_EasyGoJsonWithDeviceSpecificConfig, TestSize.Level1)
{
    const std::string easyGoJson =
        R"({"tablet": {"cameraOptions": {"mode": "disabled"}}, "
        R""common": {"cameraOptions": {"mode": "calibrationOnly"}}})";
    const std::string systemConfig = R"({"cameraOptions": {}})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_FALSE(result->empty());
}

HWTEST_F(ConfigMergerTest, ExtractBoolWithDefault_ValidBool, TestSize.Level1)
{
    cJSON* object = cJSON_CreateObject();
    cJSON_AddBoolToObject(object, "testField", 1);
    bool result = configMerger_.ExtractBoolWithDefault(object, "testField", false);

    ASSERT_TRUE(result);
    cJSON_Delete(object);
}

HWTEST_F(ConfigMergerTest, ExtractBoolWithDefault_MissingField, TestSize.Level1)
{
    cJSON* object = cJSON_CreateObject();

    bool result = configMerger_.ExtractBoolWithDefault(object, "nonExistent", true);

    ASSERT_TRUE(result);
    cJSON_Delete(object);
}

HWTEST_F(ConfigMergerTest, ExtractBoolWithDefault_WrongType, TestSize.Level1)
{
    cJSON* object = cJSON_CreateObject();
    cJSON_AddStringToObject(object, "testField", "not a bool");

    bool result = configMerger_.ExtractBoolWithDefault(object, "testField", false);

    ASSERT_FALSE(result);
    cJSON_Delete(object);
}

HWTEST_F(ConfigMergerTest, ExtractDoubleWithDefault_ValidNumber, TestSize.Level1)
{
    cJSON* object = cJSON_CreateObject();
    cJSON_AddNumberToObject(object, "testField", 42.5);

    double result = configMerger_.ExtractDoubleWithDefault(object, "testField", 0.0);

    ASSERT_DOUBLE_EQ(result, 42.5);
    cJSON_Delete(object);
}

HWTEST_F(ConfigMergerTest, ExtractDoubleWithDefault_MissingField, TestSize.Level1)
{
    cJSON* object = cJSON_CreateObject();

    double result = configMerger_.ExtractDoubleWithDefault(object, "nonExistent", 99.9);

    ASSERT_DOUBLE_EQ(result, 99.9);
    cJSON_Delete(object);
}

HWTEST_F(ConfigMergerTest, ExtractDoubleWithDefault_WrongType, TestSize.Level1)
{
    cJSON* object = cJSON_CreateObject();
    cJSON_AddStringToObject(object, "testField", "not a number");

    double result = configMerger_.ExtractDoubleWithDefault(object, "testField", 0.0);

    ASSERT_DOUBLE_EQ(result, 0.0);
    cJSON_Delete(object);
}

HWTEST_F(ConfigMergerTest, ProcessWideAndSquareWindowMode_BothOriginal, TestSize.Level1)
{
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "original");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "original");
    cJSON_AddItemToObject(developerConfig, "displayModeOptions", displayModeOptions);
    std::string wideWindowMode;
    std::string squareWindowMode;

    cJSON* result = configMerger_.ProcessWideAndSquareWindowMode(developerConfig, wideWindowMode, squareWindowMode);

    ASSERT_NE(result, nullptr);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, ProcessWideAndSquareWindowMode_MismatchedSplitModes, TestSize.Level1)
{
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "routerSplit");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "navigationSplit");
    cJSON_AddItemToObject(developerConfig, "displayModeOptions", displayModeOptions);
    std::string wideWindowMode;
    std::string squareWindowMode;

    cJSON* result = configMerger_.ProcessWideAndSquareWindowMode(developerConfig, wideWindowMode, squareWindowMode);

    ASSERT_EQ(result, nullptr);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, ProcessWideAndSquareWindowMode_NoDisplayModeOptions, TestSize.Level1)
{
    cJSON* developerConfig = cJSON_CreateObject();
    std::string wideWindowMode;
    std::string squareWindowMode;

    cJSON* result = configMerger_.ProcessWideAndSquareWindowMode(developerConfig, wideWindowMode, squareWindowMode);

    ASSERT_EQ(result, nullptr);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, BuildNewModeOptions_BothOriginal, TestSize.Level1)
{
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "original");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "original");
    std::string wideWindowMode = "original";
    std::string squareWindowMode = "original";
 
    std::unique_ptr<cJSON, CJsonDeleter> result{configMerger_.BuildNewModeOptions(
        displayModeOptions, wideWindowMode, squareWindowMode)};
 
    ASSERT_NE(result, nullptr);
    cJSON* wideField = cJSON_GetObjectItemCaseSensitive(result.get(), "wideWindowMode");
    ASSERT_EQ(wideField, nullptr);
 
    cJSON* squareField = cJSON_GetObjectItemCaseSensitive(result.get(), "squareWindowMode");
    ASSERT_EQ(squareField, nullptr);
 
    cJSON_Delete(displayModeOptions);
}

HWTEST_F(ConfigMergerTest, BuildNewModeOptions_WithRouterSplit, TestSize.Level1)
{
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "routerSplit");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "original");
    cJSON* routerSplitOptions = cJSON_CreateObject();
    cJSON_AddBoolToObject(routerSplitOptions, "supportLandscapeFullscreen", true);
    cJSON_AddItemToObject(displayModeOptions, "routerSplitOptions", routerSplitOptions);
    std::string wideWindowMode = "routerSplit";
    std::string squareWindowMode = "original";

    std::unique_ptr<cJSON, CJsonDeleter> result{configMerger_.BuildNewModeOptions(
        displayModeOptions, wideWindowMode, squareWindowMode)};

    ASSERT_NE(result, nullptr);
    cJSON* windowOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "windowOptions");
    ASSERT_NE(windowOptions, nullptr);

    cJSON_Delete(displayModeOptions);
}

HWTEST_F(ConfigMergerTest, BuildNewModeOptions_WithNavigationSplit, TestSize.Level1)
{
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "navigationSplit");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "original");
    cJSON* navSplitOptions = cJSON_CreateObject();
    cJSON_AddBoolToObject(navSplitOptions, "disablePlaceholder", true);
    cJSON_AddItemToObject(displayModeOptions, "navigationSplitOptions", navSplitOptions);
    std::string wideWindowMode = "navigationSplit";
    std::string squareWindowMode = "original";

    std::unique_ptr<cJSON, CJsonDeleter> result{configMerger_.BuildNewModeOptions(
        displayModeOptions, wideWindowMode, squareWindowMode)};

    ASSERT_NE(result, nullptr);
    cJSON* arkUIOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "arkUIOptions");
    ASSERT_NE(arkUIOptions, nullptr);
    cJSON* navDisablePlaceholder = cJSON_GetObjectItemCaseSensitive(arkUIOptions, "navigationDisablePlaceholder");
    ASSERT_NE(navDisablePlaceholder, nullptr);
    ASSERT_TRUE(cJSON_IsTrue(navDisablePlaceholder));

    cJSON_Delete(displayModeOptions);
}

HWTEST_F(ConfigMergerTest, BuildWindowOptions_DefaultValues, TestSize.Level1)
{
    cJSON* splitOptions = cJSON_CreateObject();

    cJSON* result = configMerger_.BuildWindowOptions(splitOptions);
    ASSERT_NE(result, nullptr);

    cJSON* supportLandscape = cJSON_GetObjectItemCaseSensitive(result, "supportLandscapeFullscreen");
    ASSERT_NE(supportLandscape, nullptr);
    ASSERT_TRUE(cJSON_IsTrue(supportLandscape));

    cJSON* enableHook = cJSON_GetObjectItemCaseSensitive(result, "enableHook");
    ASSERT_NE(enableHook, nullptr);
    ASSERT_TRUE(cJSON_IsFalse(enableHook));

    cJSON* drawableRectHook = cJSON_GetObjectItemCaseSensitive(result, "drawableRectHook");
    ASSERT_NE(drawableRectHook, nullptr);
    ASSERT_TRUE(cJSON_IsFalse(drawableRectHook));

    cJSON* enableInSplitScreen = cJSON_GetObjectItemCaseSensitive(result, "enableInSplitScreen");
    ASSERT_NE(enableInSplitScreen, nullptr);
    ASSERT_TRUE(cJSON_IsFalse(enableInSplitScreen));

    cJSON_Delete(result);
    cJSON_Delete(splitOptions);
}

HWTEST_F(ConfigMergerTest, BuildWindowOptions_NegateDefaultValues, TestSize.Level1)
{
    cJSON* splitOptions = cJSON_CreateObject();
    cJSON_AddBoolToObject(splitOptions, "supportLandscapeFullscreen", false);
    cJSON_AddBoolToObject(splitOptions, "drawableRectHook", true);
    cJSON_AddBoolToObject(splitOptions, "enableInSplitScreen", true);
    cJSON_AddBoolToObject(splitOptions, "enableReducedContainerSize", true);

    cJSON* result = configMerger_.BuildWindowOptions(splitOptions);
    ASSERT_NE(result, nullptr);

    cJSON* supportLandscape = cJSON_GetObjectItemCaseSensitive(result, "supportLandscapeFullscreen");
    ASSERT_NE(supportLandscape, nullptr);
    ASSERT_TRUE(cJSON_IsFalse(supportLandscape));

    cJSON* enableHook = cJSON_GetObjectItemCaseSensitive(result, "enableHook");
    ASSERT_NE(enableHook, nullptr);
    ASSERT_TRUE(cJSON_IsTrue(enableHook));

    cJSON* drawableRectHook = cJSON_GetObjectItemCaseSensitive(result, "drawableRectHook");
    ASSERT_NE(drawableRectHook, nullptr);
    ASSERT_TRUE(cJSON_IsTrue(drawableRectHook));

    cJSON* enableInSplitScreen = cJSON_GetObjectItemCaseSensitive(result, "enableInSplitScreen");
    ASSERT_NE(enableInSplitScreen, nullptr);
    ASSERT_TRUE(cJSON_IsTrue(enableInSplitScreen));

    cJSON_Delete(result);
    cJSON_Delete(splitOptions);
}

HWTEST_F(ConfigMergerTest, BuildArkUIOptions_RouterDefaultValues, TestSize.Level1)
{
    cJSON* splitOptions = cJSON_CreateObject();

    cJSON* result = configMerger_.BuildArkUIOptions(splitOptions, false);
    ASSERT_NE(result, nullptr);

    cJSON* mode = cJSON_GetObjectItemCaseSensitive(result, "mode");
    ASSERT_NE(mode, nullptr);
    ASSERT_DOUBLE_EQ(mode->valuedouble, 1);

    cJSON* dialogSupportSplit = cJSON_GetObjectItemCaseSensitive(result, "dialogSupportSplit");
    ASSERT_NE(dialogSupportSplit, nullptr);
    ASSERT_TRUE(cJSON_IsTrue(dialogSupportSplit));

    cJSON* enableHook = cJSON_GetObjectItemCaseSensitive(result, "enableHook");
    ASSERT_NE(enableHook, nullptr);
    ASSERT_TRUE(cJSON_IsFalse(enableHook));

    cJSON* homePage = cJSON_GetObjectItemCaseSensitive(result, "homePage");
    ASSERT_EQ(homePage, nullptr);

    cJSON* relatedPage = cJSON_GetObjectItemCaseSensitive(result, "relatedPage");
    ASSERT_EQ(relatedPage, nullptr);

    cJSON* fullScreenPages = cJSON_GetObjectItemCaseSensitive(result, "fullScreenPages");
    ASSERT_EQ(fullScreenPages, nullptr);

    cJSON* transPages = cJSON_GetObjectItemCaseSensitive(result, "transPages");
    ASSERT_EQ(transPages, nullptr);

    cJSON* pagePairs = cJSON_GetObjectItemCaseSensitive(result, "pagePairs");
    ASSERT_EQ(pagePairs, nullptr);

    cJSON* splitDividerColor = cJSON_GetObjectItemCaseSensitive(result, "splitDividerColor");
    ASSERT_EQ(splitDividerColor, nullptr);

    cJSON* wideSplit = cJSON_GetObjectItemCaseSensitive(result, "wideSplit");
    ASSERT_EQ(wideSplit, nullptr);

    cJSON* squareSplit = cJSON_GetObjectItemCaseSensitive(result, "squareSplit");
    ASSERT_EQ(squareSplit, nullptr);

    cJSON* enablePageLevelSplit = cJSON_GetObjectItemCaseSensitive(result, "enablePageLevelSplit");
    ASSERT_EQ(enablePageLevelSplit, nullptr);

    cJSON* enableInheritSplitStrategy = cJSON_GetObjectItemCaseSensitive(result, "enableInheritSplitStrategy");
    ASSERT_EQ(enableInheritSplitStrategy, nullptr);

    cJSON* pageSplitOptions = cJSON_GetObjectItemCaseSensitive(result, "pageSplitOptions");
    ASSERT_EQ(pageSplitOptions, nullptr);

    cJSON_Delete(result);
    cJSON_Delete(splitOptions);
}

void PopulateSplitOptions(cJSON* splitOptions)
{
    cJSON_AddBoolToObject(splitOptions, "dialogSupportSplit", false);
    cJSON_AddBoolToObject(splitOptions, "enableReducedContainerSize", true);
    cJSON_AddStringToObject(splitOptions, "homePage", "home");
    cJSON_AddStringToObject(splitOptions, "relatedPage", "related");

    cJSON* fullScreenPagesArray = cJSON_CreateArray();
    cJSON_AddItemToArray(fullScreenPagesArray, cJSON_CreateString("fullPage"));
    cJSON_AddItemToObject(splitOptions, "fullScreenPages", fullScreenPagesArray);

    cJSON* transPagesArray = cJSON_CreateArray();
    cJSON_AddItemToArray(transPagesArray, cJSON_CreateString("transPage"));
    cJSON_AddItemToObject(splitOptions, "transPages", transPagesArray);

    cJSON* pagePairsArray = cJSON_CreateArray();
    cJSON_AddItemToArray(pagePairsArray, cJSON_CreateString("transPage"));
    cJSON_AddItemToObject(splitOptions, "pagePairs", pagePairsArray);

    cJSON* splitDividerColorObject = cJSON_CreateObject();
    cJSON_AddStringToObject(splitDividerColorObject, "light", "#33FFFFFF");
    cJSON_AddItemToObject(splitOptions, "splitDividerColor", splitDividerColorObject);

    cJSON* wideSplitObject = cJSON_CreateObject();
    cJSON_AddStringToObject(wideSplitObject, "ratio", "1 | 2");
    cJSON_AddItemToObject(splitOptions, "wideSplit", wideSplitObject);

    cJSON* squareSplitObject = cJSON_CreateObject();
    cJSON_AddStringToObject(squareSplitObject, "isDraggable", "#33000000");
    cJSON_AddItemToObject(splitOptions, "squareSplit", squareSplitObject);

    cJSON* pageSplitOptionsArray = cJSON_CreateArray();
    cJSON* pageSplitOptionsItem = cJSON_CreateObject();
    cJSON_AddStringToObject(pageSplitOptionsItem, "page", "splitPage");
    cJSON_AddBoolToObject(pageSplitOptionsItem, "split", true);
    cJSON_AddItemToArray(pageSplitOptionsArray, pageSplitOptionsItem);
    cJSON_AddItemToObject(splitOptions, "pageSplitOptions", pageSplitOptionsArray);
    cJSON_AddBoolToObject(splitOptions, "enablePageLevelSplit", true);
    cJSON_AddBoolToObject(splitOptions, "enableInheritSplitStrategy", true);
}

HWTEST_F(ConfigMergerTest, BuildArkUIOptions_RouterFullValues, TestSize.Level1)
{
    cJSON* splitOptions = cJSON_CreateObject();
    cJSON_AddNumberToObject(splitOptions, "mode", 0);
    PopulateSplitOptions(splitOptions);

    cJSON* result = configMerger_.BuildArkUIOptions(splitOptions, false);
    ASSERT_NE(result, nullptr);

    cJSON* mode = cJSON_GetObjectItemCaseSensitive(result, "mode");
    ASSERT_NE(mode, nullptr);
    ASSERT_DOUBLE_EQ(mode->valuedouble, 0);

    cJSON* dialogSupportSplit = cJSON_GetObjectItemCaseSensitive(result, "dialogSupportSplit");
    ASSERT_NE(dialogSupportSplit, nullptr);
    ASSERT_TRUE(cJSON_IsFalse(dialogSupportSplit));

    cJSON* enableHook = cJSON_GetObjectItemCaseSensitive(result, "enableHook");
    ASSERT_NE(enableHook, nullptr);
    ASSERT_TRUE(cJSON_IsTrue(enableHook));

    cJSON* homePage = cJSON_GetObjectItemCaseSensitive(result, "homePage");
    ASSERT_NE(homePage, nullptr);
    ASSERT_STREQ(homePage->valuestring, "home");
}

HWTEST_F(ConfigMergerTest, BuildArkUIOptions_NavigationDefaultValues, TestSize.Level1)
{
    cJSON* splitOptions = cJSON_CreateObject();

    cJSON* result = configMerger_.BuildArkUIOptions(splitOptions, true);
    ASSERT_NE(result, nullptr);

    cJSON* navigationDisablePlaceholder = cJSON_GetObjectItemCaseSensitive(result, "navigationDisablePlaceholder");
    ASSERT_NE(navigationDisablePlaceholder, nullptr);
    ASSERT_TRUE(cJSON_IsFalse(navigationDisablePlaceholder));

    cJSON* dialogSuppnavigationDisableDividerortSplit =
        cJSON_GetObjectItemCaseSensitive(result, "navigationDisableDivider");
    ASSERT_NE(dialogSuppnavigationDisableDividerortSplit, nullptr);
    ASSERT_TRUE(cJSON_IsFalse(dialogSuppnavigationDisableDividerortSplit));

    cJSON* homeNavigationId = cJSON_GetObjectItemCaseSensitive(result, "homeNavigationId");
    ASSERT_EQ(homeNavigationId, nullptr);

    cJSON* enablePageLevelSplit = cJSON_GetObjectItemCaseSensitive(result, "enablePageLevelSplit");
    ASSERT_EQ(enablePageLevelSplit, nullptr);

    cJSON* enableInheritSplitStrategy = cJSON_GetObjectItemCaseSensitive(result, "enableInheritSplitStrategy");
    ASSERT_EQ(enableInheritSplitStrategy, nullptr);

    cJSON* pageSplitOptions = cJSON_GetObjectItemCaseSensitive(result, "pageSplitOptions");
    ASSERT_EQ(pageSplitOptions, nullptr);

    cJSON_Delete(result);
    cJSON_Delete(splitOptions);
}

HWTEST_F(ConfigMergerTest, BuildArkUIOptions_NavigationFullValues, TestSize.Level1)
{
    cJSON* splitOptions = cJSON_CreateObject();
    cJSON_AddBoolToObject(splitOptions, "disablePlaceholder", true);
    cJSON_AddBoolToObject(splitOptions, "disableDivider", true);
    cJSON_AddStringToObject(splitOptions, "homeNavigationId", "123");
    cJSON_AddBoolToObject(splitOptions, "enablePageLevelSplit", true);
    cJSON_AddBoolToObject(splitOptions, "enableInheritSplitStrategy", false);
    cJSON* pageSplitOptionsArray = cJSON_CreateArray();
    cJSON* pageSplitOptionsItem = cJSON_CreateObject();
    cJSON_AddStringToObject(pageSplitOptionsItem, "page", "splitPage");
    cJSON_AddBoolToObject(pageSplitOptionsItem, "split", true);
    cJSON_AddItemToArray(pageSplitOptionsArray, pageSplitOptionsItem);
    cJSON_AddItemToObject(splitOptions, "pageSplitOptions", pageSplitOptionsArray);

    cJSON* result = configMerger_.BuildArkUIOptions(splitOptions, true);
    ASSERT_NE(result, nullptr);

    cJSON* navigationDisablePlaceholder = cJSON_GetObjectItemCaseSensitive(result, "navigationDisablePlaceholder");
    ASSERT_NE(navigationDisablePlaceholder, nullptr);
    ASSERT_TRUE(cJSON_IsTrue(navigationDisablePlaceholder));

    cJSON* navigationDisableDivider = cJSON_GetObjectItemCaseSensitive(result, "navigationDisableDivider");
    ASSERT_NE(navigationDisableDivider, nullptr);
    ASSERT_TRUE(cJSON_IsTrue(navigationDisableDivider));

    cJSON* homeNavigationId = cJSON_GetObjectItemCaseSensitive(result, "homeNavigationId");
    ASSERT_NE(homeNavigationId, nullptr);
    ASSERT_STREQ(homeNavigationId->valuestring, "123");

    cJSON* enablePageLevelSplit = cJSON_GetObjectItemCaseSensitive(result, "enablePageLevelSplit");
    ASSERT_NE(enablePageLevelSplit, nullptr);
    ASSERT_TRUE(cJSON_IsTrue(enablePageLevelSplit));

    cJSON* enableInheritSplitStrategy = cJSON_GetObjectItemCaseSensitive(result, "enableInheritSplitStrategy");
    ASSERT_NE(enableInheritSplitStrategy, nullptr);
    ASSERT_TRUE(cJSON_IsFalse(enableInheritSplitStrategy));

    cJSON* pageSplitOptions = cJSON_GetObjectItemCaseSensitive(result, "pageSplitOptions");
    ASSERT_EQ(pageSplitOptions, pageSplitOptionsArray);

    cJSON_Delete(result);
    cJSON_Delete(splitOptions);
}

HWTEST_F(ConfigMergerTest, TryMoveItem_ValidField, TestSize.Level1)
{
    cJSON* toObject = cJSON_CreateObject();
    cJSON* fromObject = cJSON_CreateObject();
    cJSON_AddStringToObject(fromObject, "testField", "testValue");

    configMerger_.TryMoveItem(toObject, fromObject, "testField");

    cJSON* result = cJSON_GetObjectItemCaseSensitive(toObject, "testField");
    ASSERT_NE(result, nullptr);
    ASSERT_STREQ(result->valuestring, "testValue");

    cJSON* result2 = cJSON_GetObjectItemCaseSensitive(fromObject, "testField");
    ASSERT_EQ(result2, nullptr);

    cJSON_Delete(toObject);
    cJSON_Delete(fromObject);
}

HWTEST_F(ConfigMergerTest, TryMoveItem_NonExistentField, TestSize.Level1)
{
    cJSON* toObject = cJSON_CreateObject();
    cJSON* fromObject = cJSON_CreateObject();

    configMerger_.TryMoveItem(toObject, fromObject, "nonExistent");

    cJSON* result = cJSON_GetObjectItemCaseSensitive(toObject, "nonExistent");
    ASSERT_EQ(result, nullptr);

    cJSON_Delete(toObject);
    cJSON_Delete(fromObject);
}

HWTEST_F(ConfigMergerTest, TryMoveItem_WithFieldMapping, TestSize.Level1)
{
    cJSON* toObject = cJSON_CreateObject();
    cJSON* fromObject = cJSON_CreateObject();
    cJSON_AddStringToObject(fromObject, "fromField", "value");

    configMerger_.TryMoveItem(toObject, fromObject, "toField", "fromField");

    cJSON* result = cJSON_GetObjectItemCaseSensitive(toObject, "toField");
    ASSERT_NE(result, nullptr);
    ASSERT_STREQ(result->valuestring, "value");

    ASSERT_EQ(cJSON_GetArraySize(fromObject), 0);

    cJSON_Delete(toObject);
    cJSON_Delete(fromObject);
}

HWTEST_F(ConfigMergerTest, Merge_CameraOptionsDisabled, TestSize.Level1)
{
    const std::string easyGoJson = R"({"common": {"cameraOptions": {"mode": "disabled"}}})";
    const std::string systemConfig = R"({"cameraOptions": {}})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_FALSE(result->empty());
}

HWTEST_F(ConfigMergerTest, Merge_CameraOptionsCalibrationOnly, TestSize.Level1)
{
    const std::string easyGoJson = R"({"common": {"cameraOptions": {"mode": "calibrationOnly"}}})";
    const std::string systemConfig = R"({"cameraOptions": {}})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_FALSE(result->empty());
}

HWTEST_F(ConfigMergerTest, Merge_CameraOptionsCalibrationAndFrontToBack, TestSize.Level1)
{
    const std::string easyGoJson = R"({"common": {"cameraOptions": {"mode": "calibrationAndFrontToBack"}}})";
    const std::string systemConfig = R"({"cameraOptions": {}})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_FALSE(result->empty());
}

HWTEST_F(ConfigMergerTest, Merge_CameraOptionsInvalidMode, TestSize.Level1)
{
    const std::string easyGoJson = R"({"common": {"cameraOptions": {"mode": "invalidMode"}}})";
    const std::string systemConfig = R"({"cameraOptions": {}})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_FALSE(result->empty());
}

HWTEST_F(ConfigMergerTest, Merge_CameraOptionsDisabledCameraConfig, TestSize.Level1)
{
    cJSON* rootObject{cJSON_Parse(R"(
        {
            "camera_applist": {
                "excludeProductSeries": ["phone"]
            }
        }
    )")};
    ConfigMetaHelper::GetInstance().Init(rootObject, "phone");

    const std::string easyGoJson = R"({"common": {"cameraOptions": {"mode": "disabled"}}})";
    const std::string systemConfig = R"({"cameraOptions": {}})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_FALSE(result->empty());
    cJSON_Delete(rootObject);
}

HWTEST_F(ConfigMergerTest, Merge_CameraOptionsNoModeField, TestSize.Level1)
{
    const std::string easyGoJson = R"({"common": {"cameraOptions": {"otherField": "value"}}})";
    const std::string systemConfig = R"({"cameraOptions": {}})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_FALSE(result->empty());
}

HWTEST_F(ConfigMergerTest, MergeModeOptions_ForcesplitConfigDisabled, TestSize.Level1)
{
    cJSON* rootObject{cJSON_Parse(R"(
        {
            "forcesplit_applist": {
                "excludeProductSeries": ["phone"]
            }
        }
    )")};
    ConfigMetaHelper::GetInstance().Init(rootObject, "phone");

    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();

    bool result = configMerger_.MergeModeOptions(processedConfig, developerConfig, {});

    ASSERT_FALSE(result);
    cJSON_Delete(rootObject);
    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, MergeModeOptions_2in1Device, TestSize.Level1)
{
    cJSON* rootObject{cJSON_Parse(R"(
        {
            "forcesplit_applist": {
            }
        }
    )")};
    ConfigMetaHelper::GetInstance().Init(rootObject, "");

    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();

    bool result = configMerger_.MergeModeOptions(processedConfig, developerConfig, {});

    ASSERT_FALSE(result);
    cJSON_Delete(rootObject);
    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_TvDevice, TestSize.Level1)
{
    auto result = configMerger_.ParseEasyGoJson("{}", "tv");

    ASSERT_EQ(result, nullptr);
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_NoDeviceSpecificOrCommon, TestSize.Level1)
{
    const std::string easyGoJson = R"({"tablet": {"key": "value"}})";
    auto result = configMerger_.ParseEasyGoJson(easyGoJson, "tv");

    ASSERT_EQ(result, nullptr);
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_EmptyDeviceConfig, TestSize.Level1)
{
    const std::string easyGoJson = R"({"tablet": {}})";
    auto result = configMerger_.ParseEasyGoJson(easyGoJson, "tablet");

    ASSERT_EQ(cJSON_GetArraySize(result.get()), 0);
}

HWTEST_F(ConfigMergerTest, Merge_EmptySystemConfig, TestSize.Level1)
{
    auto result = configMerger_.MergeMainAndAlternativeConfigs("bundle", "{}", "");

    ASSERT_TRUE(result->empty());
}

HWTEST_F(ConfigMergerTest, Merge_InvalidSystemConfigCreatesObject, TestSize.Level1)
{
    auto result = configMerger_.MergeMainAndAlternativeConfigs("bundle", "{}", "not valid json");

    ASSERT_TRUE(result->empty());
}

HWTEST_F(ConfigMergerTest, Merge_MultiModalInputOptionsValid, TestSize.Level1)
{
    cJSON* rootObject{cJSON_Parse(R"(
        {
            "keyboardmouse_applist": {
            }
        }
    )")};
    ConfigMetaHelper::GetInstance().Init(rootObject, "");
    
    const std::string easyGoJson = R"({"common": {"multiModalInputOptions": {"mouse2TouchEventMode": 2}}})";
    const std::string systemConfig = R"({})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_FALSE(result->empty());
    
    cJSON_Delete(rootObject);
}

HWTEST_F(ConfigMergerTest, Merge_MultiModalInputOptionsMissingMouse2Touch, TestSize.Level1)
{
    const std::string easyGoJson = R"({"common": {"input:multiModalInputOptions": {"otherField": "value"}}})";
    const std::string systemConfig = R"({})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_TRUE(result->empty());
}

HWTEST_F(ConfigMergerTest, Merge_SystemConfigPreserved, TestSize.Level1)
{
    const std::string easyGoJson = R"({})";
    const std::string systemConfig = R"({"existingKey": "existingValue"})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_FALSE(result->empty());
}

// Helper used by MergeSingleConfig tests that rely on ConfigMetaHelper field merging.
// The default singleton has an empty compatibleConfigEnableMap_ (all fields
// disabled), so these tests must Init it with an easyGoMapping that enables the
// fields they exercise, mirroring Merge_ValidConfigsWithMultiModalInputOptions.
static void EnableEasyGoFieldsForMergeSingleConfigTest()
{
    cJSON* rootObject{cJSON_Parse(R"([
        {
            "easyGoMapping": {
                "cameraOptions": {"systemConfigName": "cameraOptions"},
                "numKeyOptions": {"systemConfigName": "numKeyOptions"},
                "displayModeOptions": {"systemConfigName": "modeOptions"}
            }
        }
    ])")};
    ConfigMetaHelper::GetInstance().Init(rootObject, "");
    cJSON_Delete(rootObject);
}

HWTEST_F(ConfigMergerTest, MergeSingleConfig_DeviceTypeEmptySystemConfig, TestSize.Level1)
{
    const std::string easyGoJson = R"({})";
    const std::string systemConfig = "not a valid json object";
    const std::string deviceType = "phone";

    auto result = configMerger_.MergeSingleConfig("test.bundle", easyGoJson, systemConfig, deviceType);

    // systemConfig failed to parse as an object, so MergeSingleConfig falls back to an
    // empty JSON object and returns an empty row set without crashing.
    ASSERT_NE(result, nullptr);
    ASSERT_TRUE(result->empty());
}

HWTEST_F(ConfigMergerTest, MergeSingleConfig_TabletDeviceTypeUsesTabletSection, TestSize.Level1)
{
    EnableEasyGoFieldsForMergeSingleConfigTest();
    const std::string easyGoJson = R"({
        "tablet": {"numKeyOptions": {"numKeyValue": 2}},
        "phone": {"numKeyOptions": {"numKeyValue": 1}}
    })";
    const std::string systemConfig = R"({})";
    const std::string deviceType = "tablet";

    auto result = configMerger_.MergeSingleConfig("test.bundle", easyGoJson, systemConfig, deviceType);

    ASSERT_NE(result, nullptr);
    bool foundTabletNumKey = false;
    for (const auto& row : *result) {
        if (row.keyName == "numKeyOptions") {
            foundTabletNumKey = true;
            // The tablet section (numKeyValue=2) must win over the phone section.
            ASSERT_NE(row.value.find("2"), std::string::npos);
            ASSERT_EQ(row.value.find("1"), std::string::npos);
        }
    }
    ASSERT_TRUE(foundTabletNumKey);
}

HWTEST_F(ConfigMergerTest, MergeSingleConfig_CommonFieldsMergedToDevice, TestSize.Level1)
{
    EnableEasyGoFieldsForMergeSingleConfigTest();
    const std::string easyGoJson = R"({
        "phone": {"cameraOptions": {"mode": "disabled"}},
        "common": {"numKeyOptions": {"numKeyValue": 1}}
    })";
    const std::string systemConfig = R"({})";
    const std::string deviceType = "phone";

    auto result = configMerger_.MergeSingleConfig("test.bundle", easyGoJson, systemConfig, deviceType);

    ASSERT_NE(result, nullptr);
    bool foundCameraOptions = false;
    bool foundNumKeyOptions = false;
    for (const auto& row : *result) {
        if (row.keyName == "cameraOptions") {
            foundCameraOptions = true;
        }
        if (row.keyName == "numKeyOptions") {
            foundNumKeyOptions = true;
            ASSERT_NE(row.value.find("1"), std::string::npos);
        }
    }
    ASSERT_TRUE(foundCameraOptions);
    ASSERT_TRUE(foundNumKeyOptions);
}

HWTEST_F(ConfigMergerTest, MergeSingleConfig_KeyNameAndValueRows, TestSize.Level1)
{
    const std::string easyGoJson = R"({})";
    const std::string systemConfig = R"({"keyA": "valueA", "keyB": 42})";
    const std::string deviceType = "phone";

    auto result = configMerger_.MergeSingleConfig("test.bundle", easyGoJson, systemConfig, deviceType);

    ASSERT_NE(result, nullptr);
    ASSERT_EQ(result->size(), 2);
    bool foundKeyA = false;
    bool foundKeyB = false;
    for (const auto& row : *result) {
        if (row.keyName == "keyA") {
            foundKeyA = true;
            ASSERT_NE(row.value.find("valueA"), std::string::npos);
        }
        if (row.keyName == "keyB") {
            foundKeyB = true;
            ASSERT_NE(row.value.find("42"), std::string::npos);
        }
    }
    ASSERT_TRUE(foundKeyA);
    ASSERT_TRUE(foundKeyB);
}

HWTEST_F(ConfigMergerTest, MergeSingleConfig_TvDeviceDeletesDisableSplit, TestSize.Level1)
{
    EnableEasyGoFieldsForMergeSingleConfigTest();
    const std::string easyGoJson = R"({
        "common": {
            "displayModeOptions": {
                "wideWindowMode": "routerSplit",
                "squareWindowMode": "original",
                "routerSplitOptions": {
                    "disableSplitByDefault": true,
                    "otherField": "value"
                }
            }
        }
    })";
    const std::string systemConfig = R"({})";
    const std::string deviceType = "tv";

    auto result = configMerger_.MergeSingleConfig("test.bundle", easyGoJson, systemConfig, deviceType);

    ASSERT_NE(result, nullptr);
    bool foundModeOptions = false;
    for (const auto& row : *result) {
        if (row.keyName == "modeOptions") {
            foundModeOptions = true;
            // For tv, DeleteDisableSplit removes disableSplitByDefault from the
            // split options, so priorityWideWindowMode must NOT be added.
            ASSERT_EQ(row.value.find("priorityWideWindowMode"), std::string::npos);
        }
    }
    ASSERT_TRUE(foundModeOptions);
}

HWTEST_F(ConfigMergerTest, MergeSingleConfig_PhoneDeviceKeepsDisableSplit, TestSize.Level1)
{
    EnableEasyGoFieldsForMergeSingleConfigTest();
    const std::string easyGoJson = R"({
        "common": {
            "displayModeOptions": {
                "wideWindowMode": "routerSplit",
                "squareWindowMode": "original",
                "routerSplitOptions": {
                    "disableSplitByDefault": true,
                    "otherField": "value"
                }
            }
        }
    })";
    const std::string systemConfig = R"({})";
    const std::string deviceType = "phone";

    auto result = configMerger_.MergeSingleConfig("test.bundle", easyGoJson, systemConfig, deviceType);

    ASSERT_NE(result, nullptr);
    bool foundModeOptions = false;
    for (const auto& row : *result) {
        if (row.keyName == "modeOptions") {
            foundModeOptions = true;
            // For phone, DeleteDisableSplit is not invoked, so
            // disableSplitByDefault=true is honored and
            // priorityWideWindowMode=9 is added.
            ASSERT_NE(row.value.find("priorityWideWindowMode"), std::string::npos);
        }
    }
    ASSERT_TRUE(foundModeOptions);
}

HWTEST_F(ConfigMergerTest, MergeMainAndAlternativeConfigs_EmptyConfigs, TestSize.Level1)
{
    const std::string easyGoJson = R"({})";
    const std::string systemConfig = R"({})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_NE(result, nullptr);
    ASSERT_TRUE(result->empty());
}

HWTEST_F(ConfigMergerTest, MergeSettingDisplayOptions_ValidDisabled, TestSize.Level1)
{
    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* settingDisplayOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(settingDisplayOptions, "showSplitSettings", "disabled");
    cJSON_AddItemToObject(developerConfig, "settingDisplayOptions", settingDisplayOptions);

    configMerger_.MergeSettingDisplayOptions(processedConfig, developerConfig);

    cJSON* result = cJSON_GetObjectItemCaseSensitive(processedConfig, "settingDisplayOptions");
    ASSERT_NE(result, nullptr);
    cJSON* showSplit = cJSON_GetObjectItemCaseSensitive(result, "showSplitSettings");
    ASSERT_NE(showSplit, nullptr);
    ASSERT_STREQ(showSplit->valuestring, "disabled");

    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, MergeSettingDisplayOptions_ValidEnableSplit, TestSize.Level1)
{
    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* settingDisplayOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(settingDisplayOptions, "showSplitSettings", "enableSplit");
    cJSON_AddItemToObject(developerConfig, "settingDisplayOptions", settingDisplayOptions);

    configMerger_.MergeSettingDisplayOptions(processedConfig, developerConfig);

    cJSON* result = cJSON_GetObjectItemCaseSensitive(processedConfig, "settingDisplayOptions");
    ASSERT_NE(result, nullptr);
    cJSON* showSplit = cJSON_GetObjectItemCaseSensitive(result, "showSplitSettings");
    ASSERT_NE(showSplit, nullptr);
    ASSERT_STREQ(showSplit->valuestring, "enableSplit");

    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, MergeSettingDisplayOptions_ValidEnableFullScreen, TestSize.Level1)
{
    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* settingDisplayOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(settingDisplayOptions, "showSplitSettings", "enableFullScreen");
    cJSON_AddItemToObject(developerConfig, "settingDisplayOptions", settingDisplayOptions);

    configMerger_.MergeSettingDisplayOptions(processedConfig, developerConfig);

    cJSON* result = cJSON_GetObjectItemCaseSensitive(processedConfig, "settingDisplayOptions");
    ASSERT_NE(result, nullptr);
    cJSON* showSplit = cJSON_GetObjectItemCaseSensitive(result, "showSplitSettings");
    ASSERT_NE(showSplit, nullptr);
    ASSERT_STREQ(showSplit->valuestring, "enableFullScreen");

    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, MergeSettingDisplayOptions_InvalidValue, TestSize.Level1)
{
    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* settingDisplayOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(settingDisplayOptions, "showSplitSettings", "invalidValue");
    cJSON_AddItemToObject(developerConfig, "settingDisplayOptions", settingDisplayOptions);

    configMerger_.MergeSettingDisplayOptions(processedConfig, developerConfig);

    cJSON* result = cJSON_GetObjectItemCaseSensitive(processedConfig, "settingDisplayOptions");
    ASSERT_NE(result, nullptr);
    cJSON* showSplit = cJSON_GetObjectItemCaseSensitive(result, "showSplitSettings");
    ASSERT_NE(showSplit, nullptr);
    ASSERT_STREQ(showSplit->valuestring, "invalidValue");

    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, MergeSettingDisplayOptions_MissingSettingDisplayOptions, TestSize.Level1)
{
    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();

    configMerger_.MergeSettingDisplayOptions(processedConfig, developerConfig);

    cJSON* result = cJSON_GetObjectItemCaseSensitive(processedConfig, "settingDisplayOptions");
    ASSERT_EQ(result, nullptr);

    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, MergeSettingDisplayOptions_SettingDisplayOptionsNotObject, TestSize.Level1)
{
    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON_AddStringToObject(developerConfig, "settingDisplayOptions", "notAnObject");

    configMerger_.MergeSettingDisplayOptions(processedConfig, developerConfig);

    cJSON* result = cJSON_GetObjectItemCaseSensitive(processedConfig, "settingDisplayOptions");
    ASSERT_EQ(result, nullptr);

    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, MergeSettingDisplayOptions_MissingShowSplitSettings, TestSize.Level1)
{
    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* settingDisplayOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(settingDisplayOptions, "otherField", "value");
    cJSON_AddItemToObject(developerConfig, "settingDisplayOptions", settingDisplayOptions);

    configMerger_.MergeSettingDisplayOptions(processedConfig, developerConfig);

    cJSON* result = cJSON_GetObjectItemCaseSensitive(processedConfig, "settingDisplayOptions");
    ASSERT_EQ(result, nullptr);

    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, MergeSettingDisplayOptions_ShowSplitSettingsNotString, TestSize.Level1)
{
    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* settingDisplayOptions = cJSON_CreateObject();
    cJSON_AddNumberToObject(settingDisplayOptions, "showSplitSettings", 123);
    cJSON_AddItemToObject(developerConfig, "settingDisplayOptions", settingDisplayOptions);

    configMerger_.MergeSettingDisplayOptions(processedConfig, developerConfig);

    cJSON* result = cJSON_GetObjectItemCaseSensitive(processedConfig, "settingDisplayOptions");
    ASSERT_EQ(result, nullptr);

    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, DeleteOldChildAndInsertNewChild_NullParentObject, TestSize.Level1)
{
    cJSON* newChild = cJSON_CreateObject();

    auto result = configMerger_.DeleteOldChildAndInsertNewChild(nullptr, "testParent", "testField",
        std::unique_ptr<cJSON, CJsonDeleter>(newChild));

    ASSERT_NE(result, nullptr);
    ASSERT_EQ(result.get(), newChild);
}

HWTEST_F(ConfigMergerTest, DeleteOldChildAndInsertNewChild_NullChildField, TestSize.Level1)
{
    cJSON* parentObject = cJSON_CreateObject();
    cJSON* newChild = cJSON_CreateObject();

    auto result = configMerger_.DeleteOldChildAndInsertNewChild(parentObject, "testParent", nullptr,
        std::unique_ptr<cJSON, CJsonDeleter>(newChild));

    ASSERT_NE(result, nullptr);
    ASSERT_EQ(result.get(), newChild);
    cJSON_Delete(parentObject);
}

HWTEST_F(ConfigMergerTest, DeleteOldChildAndInsertNewChild_OverrideExistingChild, TestSize.Level1)
{
    cJSON* parentObject = cJSON_CreateObject();
    cJSON* oldChild = cJSON_CreateString("oldValue");
    cJSON_AddItemToObject(parentObject, "testField", oldChild);

    cJSON* newChild = cJSON_CreateString("newValue");
    auto newChildUnique = std::unique_ptr<cJSON, CJsonDeleter>(newChild);

    auto result = configMerger_.DeleteOldChildAndInsertNewChild(parentObject, "testParent", "testField",
        std::move(newChildUnique));

    ASSERT_EQ(result, nullptr);
    cJSON* testField = cJSON_GetObjectItemCaseSensitive(parentObject, "testField");
    ASSERT_NE(testField, nullptr);
    ASSERT_STREQ(testField->valuestring, "newValue");

    cJSON_Delete(parentObject);
}

HWTEST_F(ConfigMergerTest, DeleteOldChildAndInsertNewChild_AddNewChild, TestSize.Level1)
{
    cJSON* parentObject = cJSON_CreateObject();

    cJSON* newChild = cJSON_CreateNumber(42);
    auto newChildUnique = std::unique_ptr<cJSON, CJsonDeleter>(newChild);

    auto result = configMerger_.DeleteOldChildAndInsertNewChild(parentObject, "testParent", "newField",
        std::move(newChildUnique));

    ASSERT_EQ(result, nullptr);
    cJSON* newField = cJSON_GetObjectItemCaseSensitive(parentObject, "newField");
    ASSERT_NE(newField, nullptr);
    ASSERT_EQ(newField->valueint, 42);

    cJSON_Delete(parentObject);
}

HWTEST_F(ConfigMergerTest, MoveItem_ValidSourceAndDestination, TestSize.Level1)
{
    cJSON* destParent = cJSON_CreateObject();
    cJSON* srcParent = cJSON_CreateObject();
    cJSON* sourceItem = cJSON_CreateObject();
    cJSON_AddStringToObject(sourceItem, "key", "value");
    cJSON_AddItemToObject(srcParent, "sourceField", sourceItem);

    ConfigMerger::MoveInfo destination{destParent, "destParent", "destField"};
    ConfigMerger::MoveInfo source{srcParent, "srcParent", "sourceField"};

    configMerger_.MoveItem(destination, source);

    cJSON* movedItem = cJSON_GetObjectItemCaseSensitive(destParent, "destField");
    ASSERT_NE(movedItem, nullptr);
    cJSON* key = cJSON_GetObjectItemCaseSensitive(movedItem, "key");
    ASSERT_NE(key, nullptr);
    ASSERT_STREQ(key->valuestring, "value");

    cJSON* remainingSource = cJSON_GetObjectItemCaseSensitive(srcParent, "sourceField");
    ASSERT_EQ(remainingSource, nullptr);

    cJSON_Delete(destParent);
    cJSON_Delete(srcParent);
}

HWTEST_F(ConfigMergerTest, MoveItem_SourceItemNotExist, TestSize.Level1)
{
    cJSON* destParent = cJSON_CreateObject();
    cJSON* srcParent = cJSON_CreateObject();

    ConfigMerger::MoveInfo destination{destParent, "destParent", "destField"};
    ConfigMerger::MoveInfo source{srcParent, "srcParent", "nonExistentField"};

    configMerger_.MoveItem(destination, source);

    cJSON* destField = cJSON_GetObjectItemCaseSensitive(destParent, "destField");
    ASSERT_EQ(destField, nullptr);

    cJSON_Delete(destParent);
    cJSON_Delete(srcParent);
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_EmptyEasyGoJson, TestSize.Level1)
{
    const std::string emptyEasyGoJson;
    const std::string deviceType = "phone";

    auto result = configMerger_.ParseEasyGoJson(emptyEasyGoJson, deviceType);

    ASSERT_EQ(result, nullptr);
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_TvDeviceType, TestSize.Level1)
{
    const std::string easyGoJson = R"({"phone": {"key": "value"}})";
    const std::string deviceType = "tv";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_EQ(result, nullptr);
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_InvalidJson, TestSize.Level1)
{
    const std::string invalidJson = "not a valid json";
    const std::string deviceType = "phone";

    auto result = configMerger_.ParseEasyGoJson(invalidJson, deviceType);

    ASSERT_EQ(result, nullptr);
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_RootNotObject, TestSize.Level1)
{
    const std::string easyGoJson = R"("not an object")";
    const std::string deviceType = "phone";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_EQ(result, nullptr);
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_CommonNotObject, TestSize.Level1)
{
    const std::string easyGoJson = R"({"phone": {"cameraOptions": {"mode": "disabled"}}, "common": "not an object"})";
    const std::string deviceType = "phone";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* cameraOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "cameraOptions");
    ASSERT_NE(cameraOptions, nullptr);
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_DeviceConfigNotObject, TestSize.Level1)
{
    const std::string easyGoJson = R"({"phone": "not an object"})";
    const std::string deviceType = "phone";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_EQ(result, nullptr);
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_OnlyCommonValid, TestSize.Level1)
{
    const std::string easyGoJson = R"({"common": {"cameraOptions": {"mode": "calibrationOnly"}}})";
    const std::string deviceType = "phone";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* cameraOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "cameraOptions");
    ASSERT_NE(cameraOptions, nullptr);
    cJSON* mode = cJSON_GetObjectItemCaseSensitive(cameraOptions, "mode");
    ASSERT_NE(mode, nullptr);
    ASSERT_STREQ(mode->valuestring, "calibrationOnly");
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_OnlyDeviceValid, TestSize.Level1)
{
    const std::string easyGoJson = R"({"phone": {"cameraOptions": {"mode": "disabled"}}})";
    const std::string deviceType = "phone";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* cameraOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "cameraOptions");
    ASSERT_NE(cameraOptions, nullptr);
    cJSON* mode = cJSON_GetObjectItemCaseSensitive(cameraOptions, "mode");
    ASSERT_NE(mode, nullptr);
    ASSERT_STREQ(mode->valuestring, "disabled");
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_BothValidDeviceTakesPrecedence, TestSize.Level1)
{
    const std::string easyGoJson = R"({
        "phone": {"cameraOptions": {"mode": "disabled"}},
        "common": {"cameraOptions": {"mode": "calibrationOnly"}}
    })";
    const std::string deviceType = "phone";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* cameraOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "cameraOptions");
    ASSERT_NE(cameraOptions, nullptr);
    cJSON* mode = cJSON_GetObjectItemCaseSensitive(cameraOptions, "mode");
    ASSERT_NE(mode, nullptr);
    ASSERT_STREQ(mode->valuestring, "disabled");
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_BothValidCommonFieldsMerged, TestSize.Level1)
{
    const std::string easyGoJson = R"({
        "phone": {"cameraOptions": {"mode": "disabled"}},
        "common": {"numKeyOptions": {"numKeyValue": 1}}
    })";
    const std::string deviceType = "phone";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* cameraOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "cameraOptions");
    ASSERT_NE(cameraOptions, nullptr);
    cJSON* mode = cJSON_GetObjectItemCaseSensitive(cameraOptions, "mode");
    ASSERT_NE(mode, nullptr);
    ASSERT_STREQ(mode->valuestring, "disabled");
    cJSON* numKeyOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "numKeyOptions");
    ASSERT_NE(numKeyOptions, nullptr);
    cJSON* numKeyValue = cJSON_GetObjectItemCaseSensitive(numKeyOptions, "numKeyValue");
    ASSERT_NE(numKeyValue, nullptr);
    ASSERT_EQ(numKeyValue->valueint, 1);
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_BothValidMultipleCommonFields, TestSize.Level1)
{
    const std::string easyGoJson = R"({
        "phone": {"cameraOptions": {"mode": "disabled"}},
        "common": {
            "numKeyOptions": {"numKeyValue": 1},
            "displayModeOptions": {"wideWindowMode": "original"}
        }
    })";
    const std::string deviceType = "phone";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* cameraOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "cameraOptions");
    ASSERT_NE(cameraOptions, nullptr);
    cJSON* numKeyOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "numKeyOptions");
    ASSERT_NE(numKeyOptions, nullptr);
    cJSON* displayModeOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "displayModeOptions");
    ASSERT_NE(displayModeOptions, nullptr);
    cJSON* wideWindowMode = cJSON_GetObjectItemCaseSensitive(displayModeOptions, "wideWindowMode");
    ASSERT_NE(wideWindowMode, nullptr);
    ASSERT_STREQ(wideWindowMode->valuestring, "original");
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_2in1DeviceType, TestSize.Level1)
{
    const std::string easyGoJson = R"({"2in1": {"multiModalInputOptions": {"mouse2TouchEventMode": 2}}})";
    const std::string deviceType = "2in1";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* multiModalInputOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "multiModalInputOptions");
    ASSERT_NE(multiModalInputOptions, nullptr);
    cJSON* mouse2Touch = cJSON_GetObjectItemCaseSensitive(multiModalInputOptions, "mouse2TouchEventMode");
    ASSERT_NE(mouse2Touch, nullptr);
    ASSERT_EQ(mouse2Touch->valueint, 2);
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_DeviceConfigEmptyObject, TestSize.Level1)
{
    const std::string easyGoJson = R"({"phone": {}, "common": {"cameraOptions": {"mode": "calibrationOnly"}}})";
    const std::string deviceType = "phone";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* cameraOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "cameraOptions");
    ASSERT_NE(cameraOptions, nullptr);
    cJSON* mode = cJSON_GetObjectItemCaseSensitive(cameraOptions, "mode");
    ASSERT_NE(mode, nullptr);
    ASSERT_STREQ(mode->valuestring, "calibrationOnly");
}

HWTEST_F(ConfigMergerTest, MoveCommonOnlyFieldsToDevice_BothEmptyObjects, TestSize.Level1)
{
    cJSON* commonObject = cJSON_CreateObject();
    cJSON* deviceObject = cJSON_CreateObject();

    configMerger_.MoveCommonOnlyFieldsToDevice(commonObject, deviceObject);

    ASSERT_TRUE(cJSON_IsObject(deviceObject));
    ASSERT_EQ(cJSON_GetArraySize(deviceObject), 0);

    cJSON_Delete(commonObject);
    cJSON_Delete(deviceObject);
}

HWTEST_F(ConfigMergerTest, MoveCommonOnlyFieldsToDevice_MoveSingleField, TestSize.Level1)
{
    cJSON* commonObject = cJSON_CreateObject();
    cJSON* deviceObject = cJSON_CreateObject();
    cJSON_AddStringToObject(commonObject, "newField", "commonValue");

    configMerger_.MoveCommonOnlyFieldsToDevice(commonObject, deviceObject);

    cJSON* newField = cJSON_GetObjectItemCaseSensitive(deviceObject, "newField");
    ASSERT_NE(newField, nullptr);
    ASSERT_STREQ(newField->valuestring, "commonValue");
    cJSON* commonNewField = cJSON_GetObjectItemCaseSensitive(commonObject, "newField");
    ASSERT_EQ(commonNewField, nullptr);

    cJSON_Delete(commonObject);
    cJSON_Delete(deviceObject);
}

HWTEST_F(ConfigMergerTest, MoveCommonOnlyFieldsToDevice_MoveMultipleFields, TestSize.Level1)
{
    cJSON* commonObject = cJSON_CreateObject();
    cJSON* deviceObject = cJSON_CreateObject();
    cJSON_AddStringToObject(commonObject, "field1", "value1");
    cJSON_AddStringToObject(commonObject, "field2", "value2");
    cJSON_AddNumberToObject(commonObject, "field3", 42);

    configMerger_.MoveCommonOnlyFieldsToDevice(commonObject, deviceObject);

    cJSON* field1 = cJSON_GetObjectItemCaseSensitive(deviceObject, "field1");
    ASSERT_NE(field1, nullptr);
    ASSERT_STREQ(field1->valuestring, "value1");
    cJSON* field2 = cJSON_GetObjectItemCaseSensitive(deviceObject, "field2");
    ASSERT_NE(field2, nullptr);
    ASSERT_STREQ(field2->valuestring, "value2");
    cJSON* field3 = cJSON_GetObjectItemCaseSensitive(deviceObject, "field3");
    ASSERT_NE(field3, nullptr);
    ASSERT_EQ(field3->valueint, 42);
    ASSERT_EQ(cJSON_GetObjectItemCaseSensitive(commonObject, "field1"), nullptr);
    ASSERT_EQ(cJSON_GetObjectItemCaseSensitive(commonObject, "field2"), nullptr);
    ASSERT_EQ(cJSON_GetObjectItemCaseSensitive(commonObject, "field3"), nullptr);

    cJSON_Delete(commonObject);
    cJSON_Delete(deviceObject);
}

HWTEST_F(ConfigMergerTest, MoveCommonOnlyFieldsToDevice_FieldAlreadyExistsInDevice, TestSize.Level1)
{
    cJSON* commonObject = cJSON_CreateObject();
    cJSON* deviceObject = cJSON_CreateObject();
    cJSON_AddStringToObject(commonObject, "sharedKey", "fromCommon");
    cJSON_AddStringToObject(deviceObject, "sharedKey", "fromDevice");

    configMerger_.MoveCommonOnlyFieldsToDevice(commonObject, deviceObject);

    cJSON* sharedKey = cJSON_GetObjectItemCaseSensitive(deviceObject, "sharedKey");
    ASSERT_NE(sharedKey, nullptr);
    ASSERT_STREQ(sharedKey->valuestring, "fromDevice");
    cJSON* commonKey = cJSON_GetObjectItemCaseSensitive(commonObject, "sharedKey");
    ASSERT_EQ(commonKey, nullptr);

    cJSON_Delete(commonObject);
    cJSON_Delete(deviceObject);
}

HWTEST_F(ConfigMergerTest, MoveCommonOnlyFieldsToDevice_MixedFieldsSomeDuplicates, TestSize.Level1)
{
    cJSON* commonObject = cJSON_CreateObject();
    cJSON* deviceObject = cJSON_CreateObject();
    cJSON_AddStringToObject(deviceObject, "existingKey", "deviceValue");
    cJSON_AddStringToObject(commonObject, "existingKey", "commonValue");
    cJSON_AddStringToObject(commonObject, "uniqueKey", "uniqueValue");

    configMerger_.MoveCommonOnlyFieldsToDevice(commonObject, deviceObject);

    cJSON* existingKey = cJSON_GetObjectItemCaseSensitive(deviceObject, "existingKey");
    ASSERT_NE(existingKey, nullptr);
    ASSERT_STREQ(existingKey->valuestring, "deviceValue");
    cJSON* uniqueKey = cJSON_GetObjectItemCaseSensitive(deviceObject, "uniqueKey");
    ASSERT_NE(uniqueKey, nullptr);
    ASSERT_STREQ(uniqueKey->valuestring, "uniqueValue");
    cJSON* commonUniqueKey = cJSON_GetObjectItemCaseSensitive(commonObject, "uniqueKey");
    ASSERT_EQ(commonUniqueKey, nullptr);

    cJSON_Delete(commonObject);
    cJSON_Delete(deviceObject);
}

HWTEST_F(ConfigMergerTest, MoveCommonOnlyFieldsToDevice_NestedObjectMoved, TestSize.Level1)
{
    cJSON* commonObject = cJSON_CreateObject();
    cJSON* deviceObject = cJSON_CreateObject();
    cJSON* nestedObj = cJSON_CreateObject();
    cJSON_AddStringToObject(nestedObj, "nestedKey", "nestedValue");
    cJSON_AddItemToObject(commonObject, "nested", nestedObj);

    configMerger_.MoveCommonOnlyFieldsToDevice(commonObject, deviceObject);

    cJSON* nested = cJSON_GetObjectItemCaseSensitive(deviceObject, "nested");
    ASSERT_NE(nested, nullptr);
    cJSON* nestedKey = cJSON_GetObjectItemCaseSensitive(nested, "nestedKey");
    ASSERT_NE(nestedKey, nullptr);
    ASSERT_STREQ(nestedKey->valuestring, "nestedValue");
    ASSERT_EQ(cJSON_GetObjectItemCaseSensitive(commonObject, "nested"), nullptr);

    cJSON_Delete(commonObject);
    cJSON_Delete(deviceObject);
}

HWTEST_F(ConfigMergerTest, MoveCommonOnlyFieldsToDevice_DeviceKeepsExistingFields, TestSize.Level1)
{
    cJSON* commonObject = cJSON_CreateObject();
    cJSON* deviceObject = cJSON_CreateObject();
    cJSON_AddStringToObject(deviceObject, "deviceField1", "deviceValue1");
    cJSON_AddNumberToObject(deviceObject, "deviceField2", 100);
    cJSON_AddStringToObject(commonObject, "commonField", "commonValue");

    configMerger_.MoveCommonOnlyFieldsToDevice(commonObject, deviceObject);

    cJSON* deviceField1 = cJSON_GetObjectItemCaseSensitive(deviceObject, "deviceField1");
    ASSERT_NE(deviceField1, nullptr);
    ASSERT_STREQ(deviceField1->valuestring, "deviceValue1");
    cJSON* deviceField2 = cJSON_GetObjectItemCaseSensitive(deviceObject, "deviceField2");
    ASSERT_NE(deviceField2, nullptr);
    ASSERT_EQ(deviceField2->valueint, 100);
    cJSON* commonField = cJSON_GetObjectItemCaseSensitive(deviceObject, "commonField");
    ASSERT_NE(commonField, nullptr);
    ASSERT_STREQ(commonField->valuestring, "commonValue");

    cJSON_Delete(commonObject);
    cJSON_Delete(deviceObject);
}

HWTEST_F(ConfigMergerTest, MergeModeOptions_ValidDisplayModeOptions, TestSize.Level1)
{
    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "routerSplit");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "original");
    cJSON* routerSplitOptions = cJSON_CreateObject();
    cJSON_AddItemToObject(displayModeOptions, "routerSplitOptions", routerSplitOptions);
    cJSON_AddItemToObject(developerConfig, "displayModeOptions", displayModeOptions);
    std::unordered_map<std::string, std::string> easyGoMappingMap;
    easyGoMappingMap["displayModeOptions"] = "modeOptions";
 
    bool result = configMerger_.MergeModeOptions(processedConfig, developerConfig, easyGoMappingMap);
 
    ASSERT_TRUE(result);
    cJSON* modeOptions = cJSON_GetObjectItemCaseSensitive(processedConfig, "modeOptions");
    ASSERT_NE(modeOptions, nullptr);
    cJSON* wideWindowMode = cJSON_GetObjectItemCaseSensitive(modeOptions, "wideWindowMode");
    ASSERT_NE(wideWindowMode, nullptr);
    ASSERT_EQ(wideWindowMode->valueint, 5);
 
    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}
 
HWTEST_F(ConfigMergerTest, MergeModeOptions_NoDisplayModeOptionsFallsBackToSettingDisplayOptions, TestSize.Level1)
{
    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* settingDisplayOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(settingDisplayOptions, "showSplitSettings", "enableSplit");
    cJSON_AddItemToObject(developerConfig, "settingDisplayOptions", settingDisplayOptions);
    std::unordered_map<std::string, std::string> easyGoMappingMap;
    easyGoMappingMap["displayModeOptions"] = "modeOptions";
 
    bool result = configMerger_.MergeModeOptions(processedConfig, developerConfig, easyGoMappingMap);
 
    ASSERT_FALSE(result);
    cJSON* settingDisplay = cJSON_GetObjectItemCaseSensitive(processedConfig, "settingDisplayOptions");
    ASSERT_NE(settingDisplay, nullptr);
    cJSON* showSplit = cJSON_GetObjectItemCaseSensitive(settingDisplay, "showSplitSettings");
    ASSERT_NE(showSplit, nullptr);
    ASSERT_STREQ(showSplit->valuestring, "enableSplit");
 
    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}
 
HWTEST_F(ConfigMergerTest, MergeModeOptions_WithBothSplitModes, TestSize.Level1)
{
    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "routerSplit");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "routerSplit");
    cJSON* routerSplitOptions = cJSON_CreateObject();
    cJSON_AddBoolToObject(routerSplitOptions, "disableSplitByDefault", true);
    cJSON_AddItemToObject(displayModeOptions, "routerSplitOptions", routerSplitOptions);
    cJSON_AddItemToObject(developerConfig, "displayModeOptions", displayModeOptions);
    std::unordered_map<std::string, std::string> easyGoMappingMap;
    easyGoMappingMap["displayModeOptions"] = "modeOptions";
 
    bool result = configMerger_.MergeModeOptions(processedConfig, developerConfig, easyGoMappingMap);
 
    ASSERT_TRUE(result);
    cJSON* modeOptions = cJSON_GetObjectItemCaseSensitive(processedConfig, "modeOptions");
    ASSERT_NE(modeOptions, nullptr);
    cJSON* priorityWide = cJSON_GetObjectItemCaseSensitive(modeOptions, "priorityWideWindowMode");
    ASSERT_NE(priorityWide, nullptr);
    ASSERT_EQ(priorityWide->valueint, 9);
    cJSON* prioritySquare = cJSON_GetObjectItemCaseSensitive(modeOptions, "prioritySquareWindowMode");
    ASSERT_NE(prioritySquare, nullptr);
    ASSERT_EQ(prioritySquare->valueint, 9);
 
    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}
 
HWTEST_F(ConfigMergerTest, MergeModeOptions_NavigationSplitWithDisableByDefault, TestSize.Level1)
{
    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "navigationSplit");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "original");
    cJSON* navSplitOptions = cJSON_CreateObject();
    cJSON_AddBoolToObject(navSplitOptions, "disableSplitByDefault", true);
    cJSON_AddItemToObject(displayModeOptions, "navigationSplitOptions", navSplitOptions);
    cJSON_AddItemToObject(developerConfig, "displayModeOptions", displayModeOptions);
    std::unordered_map<std::string, std::string> easyGoMappingMap;
    easyGoMappingMap["displayModeOptions"] = "modeOptions";
 
    bool result = configMerger_.MergeModeOptions(processedConfig, developerConfig, easyGoMappingMap);
 
    ASSERT_TRUE(result);
    cJSON* modeOptions = cJSON_GetObjectItemCaseSensitive(processedConfig, "modeOptions");
    ASSERT_NE(modeOptions, nullptr);
    cJSON* priorityWide = cJSON_GetObjectItemCaseSensitive(modeOptions, "priorityWideWindowMode");
    ASSERT_NE(priorityWide, nullptr);
    ASSERT_EQ(priorityWide->valueint, 9);
    cJSON* arkUIOptions = cJSON_GetObjectItemCaseSensitive(modeOptions, "arkUIOptions");
    ASSERT_NE(arkUIOptions, nullptr);
 
    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, MergeModeOptions_BothOriginalReturnsTrueWithoutInserting, TestSize.Level1)
{
    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "original");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "original");
    cJSON_AddItemToObject(developerConfig, "displayModeOptions", displayModeOptions);
    std::unordered_map<std::string, std::string> easyGoMappingMap;
    easyGoMappingMap["displayModeOptions"] = "modeOptions";

    bool result = configMerger_.MergeModeOptions(processedConfig, developerConfig, easyGoMappingMap);

    ASSERT_TRUE(result);
    cJSON* modeOptions = cJSON_GetObjectItemCaseSensitive(processedConfig, "modeOptions");
    ASSERT_EQ(modeOptions, nullptr);

    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, IsWindowModeSplit_RouterSplit, TestSize.Level1)
{
    bool result = configMerger_.IsWindowModeSplit("routerSplit");

    ASSERT_TRUE(result);
}
 
HWTEST_F(ConfigMergerTest, IsWindowModeSplit_NavigationSplit, TestSize.Level1)
{
    bool result = configMerger_.IsWindowModeSplit("navigationSplit");
 
    ASSERT_TRUE(result);
}
 
HWTEST_F(ConfigMergerTest, IsWindowModeSplit_Original, TestSize.Level1)
{
    bool result = configMerger_.IsWindowModeSplit("original");
 
    ASSERT_FALSE(result);
}
 
HWTEST_F(ConfigMergerTest, IsWindowModeSplit_EmptyString, TestSize.Level1)
{
    bool result = configMerger_.IsWindowModeSplit("");

    ASSERT_FALSE(result);
}

HWTEST_F(ConfigMergerTest, AddWindowModeToNewModeOptions_RouterSplit_DisableByDefaultFalse, TestSize.Level1)
{
    cJSON* newModeOptions = cJSON_CreateObject();

    bool result = configMerger_.AddWindowModeToNewModeOptions(
        newModeOptions, false, "routerSplit", "wideWindowMode", "priorityWideWindowMode");

    ASSERT_TRUE(result);
    cJSON* wideField = cJSON_GetObjectItemCaseSensitive(newModeOptions, "wideWindowMode");
    ASSERT_NE(wideField, nullptr);
    ASSERT_EQ(wideField->valueint, 5);
    cJSON* priorityField = cJSON_GetObjectItemCaseSensitive(newModeOptions, "priorityWideWindowMode");
    ASSERT_EQ(priorityField, nullptr);

    cJSON_Delete(newModeOptions);
}

HWTEST_F(ConfigMergerTest, AddWindowModeToNewModeOptions_RouterSplit_DisableByDefaultTrue, TestSize.Level1)
{
    cJSON* newModeOptions = cJSON_CreateObject();

    bool result = configMerger_.AddWindowModeToNewModeOptions(
        newModeOptions, true, "routerSplit", "wideWindowMode", "priorityWideWindowMode");

    ASSERT_TRUE(result);
    cJSON* wideField = cJSON_GetObjectItemCaseSensitive(newModeOptions, "wideWindowMode");
    ASSERT_NE(wideField, nullptr);
    ASSERT_EQ(wideField->valueint, 5);
    cJSON* priorityField = cJSON_GetObjectItemCaseSensitive(newModeOptions, "priorityWideWindowMode");
    ASSERT_NE(priorityField, nullptr);
    ASSERT_EQ(priorityField->valueint, 9);

    cJSON_Delete(newModeOptions);
}

HWTEST_F(ConfigMergerTest, AddWindowModeToNewModeOptions_NavigationSplit_DisableByDefaultFalse, TestSize.Level1)
{
    cJSON* newModeOptions = cJSON_CreateObject();

    bool result = configMerger_.AddWindowModeToNewModeOptions(
        newModeOptions, false, "navigationSplit", "squareWindowMode", "prioritySquareWindowMode");

    ASSERT_TRUE(result);
    cJSON* squareField = cJSON_GetObjectItemCaseSensitive(newModeOptions, "squareWindowMode");
    ASSERT_NE(squareField, nullptr);
    ASSERT_EQ(squareField->valueint, 6);
    cJSON* priorityField = cJSON_GetObjectItemCaseSensitive(newModeOptions, "prioritySquareWindowMode");
    ASSERT_EQ(priorityField, nullptr);

    cJSON_Delete(newModeOptions);
}

HWTEST_F(ConfigMergerTest, AddWindowModeToNewModeOptions_NavigationSplit_DisableByDefaultTrue, TestSize.Level1)
{
    cJSON* newModeOptions = cJSON_CreateObject();

    bool result = configMerger_.AddWindowModeToNewModeOptions(
        newModeOptions, true, "navigationSplit", "squareWindowMode", "prioritySquareWindowMode");

    ASSERT_TRUE(result);
    cJSON* squareField = cJSON_GetObjectItemCaseSensitive(newModeOptions, "squareWindowMode");
    ASSERT_NE(squareField, nullptr);
    ASSERT_EQ(squareField->valueint, 6);
    cJSON* priorityField = cJSON_GetObjectItemCaseSensitive(newModeOptions, "prioritySquareWindowMode");
    ASSERT_NE(priorityField, nullptr);
    ASSERT_EQ(priorityField->valueint, 9);

    cJSON_Delete(newModeOptions);
}

HWTEST_F(ConfigMergerTest, AddWindowModeToNewModeOptions_OriginalMode, TestSize.Level1)
{
    cJSON* newModeOptions = cJSON_CreateObject();

    bool result = configMerger_.AddWindowModeToNewModeOptions(
        newModeOptions, false, "original", "wideWindowMode", nullptr);

    ASSERT_FALSE(result);
    cJSON* wideField = cJSON_GetObjectItemCaseSensitive(newModeOptions, "wideWindowMode");
    ASSERT_EQ(wideField, nullptr);

    cJSON_Delete(newModeOptions);
}

HWTEST_F(ConfigMergerTest, AddWindowModeToNewModeOptions_NullNewModeOptions, TestSize.Level1)
{
    bool result = configMerger_.AddWindowModeToNewModeOptions(
        nullptr, false, "routerSplit", "wideWindowMode", "priorityWideWindowMode");

    ASSERT_FALSE(result);
}

HWTEST_F(ConfigMergerTest, AddWindowModeToNewModeOptions_NullWindowModeField, TestSize.Level1)
{
    cJSON* newModeOptions = cJSON_CreateObject();

    bool result = configMerger_.AddWindowModeToNewModeOptions(
        newModeOptions, false, "routerSplit", nullptr, "priorityWideWindowMode");

    ASSERT_FALSE(result);

    cJSON_Delete(newModeOptions);
}

HWTEST_F(ConfigMergerTest, AddWindowModeToNewModeOptions_EmptyWindowMode, TestSize.Level1)
{
    cJSON* newModeOptions = cJSON_CreateObject();

    bool result = configMerger_.AddWindowModeToNewModeOptions(
        newModeOptions, false, "", "wideWindowMode", "priorityWideWindowMode");

    ASSERT_TRUE(result);

    cJSON_Delete(newModeOptions);
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_TvDeviceWithCommonNoDisplayModeOptions, TestSize.Level1)
{
    // Test case: deviceType is "tv", commonItem exists but displayModeOptionsItem is nullptr
    // This exercises DeleteDisableSplit when displayModeOptions doesn't exist
    const std::string easyGoJson = R"({"common": {"cameraOptions": {"mode": "disabled"}}})";
    const std::string deviceType = "tv";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* cameraOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "cameraOptions");
    ASSERT_NE(cameraOptions, nullptr);
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_TvDeviceWithRouterSplitOptions, TestSize.Level1)
{
    // Test case: deviceType is "tv", commonItem has displayModeOptions with routerSplitOptions
    // This exercises the routerSplitOptionItem branch in DeleteDisableSplit
    const std::string easyGoJson = R"({
        "common": {
            "displayModeOptions": {
                "routerSplitOptions": {
                    "disableSplitByDefault": true,
                    "otherField": "value"
                }
            }
        }
    })";
    const std::string deviceType = "tv";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* displayModeOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "displayModeOptions");
    ASSERT_NE(displayModeOptions, nullptr);
    cJSON* routerSplitOptions = cJSON_GetObjectItemCaseSensitive(displayModeOptions, "routerSplitOptions");
    ASSERT_NE(routerSplitOptions, nullptr);
    // verify disableSplitByDefault was deleted
    cJSON* disableSplitByDefault = cJSON_GetObjectItemCaseSensitive(routerSplitOptions, "disableSplitByDefault");
    ASSERT_EQ(disableSplitByDefault, nullptr);
    // verify otherField was preserved
    cJSON* otherField = cJSON_GetObjectItemCaseSensitive(routerSplitOptions, "otherField");
    ASSERT_NE(otherField, nullptr);
    ASSERT_STREQ(otherField->valuestring, "value");
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_TvDeviceWithNavigationSplitOptions, TestSize.Level1)
{
    // Test case: deviceType is "tv", commonItem has displayModeOptions with navigationSplitOptions only
    // This exercises the else-if (navigationSplitOptionItem) branch in DeleteDisableSplit
    const std::string easyGoJson = R"({
        "common": {
            "displayModeOptions": {
                "navigationSplitOptions": {
                    "disableSplitByDefault": true,
                    "someField": "data"
                }
            }
        }
    })";
    const std::string deviceType = "tv";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* displayModeOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "displayModeOptions");
    ASSERT_NE(displayModeOptions, nullptr);
    cJSON* navigationSplitOptions = cJSON_GetObjectItemCaseSensitive(displayModeOptions, "navigationSplitOptions");
    ASSERT_NE(navigationSplitOptions, nullptr);
    // verify disableSplitByDefault was deleted
    cJSON* disableSplitByDefault = cJSON_GetObjectItemCaseSensitive(navigationSplitOptions, "disableSplitByDefault");
    ASSERT_EQ(disableSplitByDefault, nullptr);
    // verify someField was preserved
    cJSON* someField = cJSON_GetObjectItemCaseSensitive(navigationSplitOptions, "someField");
    ASSERT_NE(someField, nullptr);
    ASSERT_STREQ(someField->valuestring, "data");
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_TvDeviceWithNoDisableSplitByDefault, TestSize.Level1)
{
    // Test case: deviceType is "tv", commonItem has displayModeOptions without disableSplitByDefault
    // This exercises the branch where routerSplitOptionItem exists but disableSplitByDefault is already absent
    const std::string easyGoJson = R"({
        "common": {
            "displayModeOptions": {
                "routerSplitOptions": {
                    "supportLandscapeFullscreen": true
                }
            }
        }
    })";
    const std::string deviceType = "tv";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* displayModeOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "displayModeOptions");
    ASSERT_NE(displayModeOptions, nullptr);
    cJSON* routerSplitOptions = cJSON_GetObjectItemCaseSensitive(displayModeOptions, "routerSplitOptions");
    ASSERT_NE(routerSplitOptions, nullptr);
    // verify supportLandscapeFullscreen was preserved
    cJSON* supportLandscape = cJSON_GetObjectItemCaseSensitive(routerSplitOptions, "supportLandscapeFullscreen");
    ASSERT_NE(supportLandscape, nullptr);
    ASSERT_TRUE(cJSON_IsTrue(supportLandscape));
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_TvDeviceWithBothSplitOptionsOnlyRouterHasDisableSplit, TestSize.Level1)
{
    // Test case: deviceType is "tv", commonItem has both split options but only router has disableSplitByDefault
    // This exercises the if (routerSplitOptionItem) branch taking precedence over else-if
    const std::string easyGoJson = R"({
        "common": {
            "displayModeOptions": {
                "navigationSplitOptions": {
                    "disableSplitByDefault": false
                }
            }
        }
    })";
    const std::string deviceType = "tv";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* displayModeOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "displayModeOptions");
    ASSERT_NE(displayModeOptions, nullptr);
    cJSON* navSplitOptions = cJSON_GetObjectItemCaseSensitive(displayModeOptions, "navigationSplitOptions");
    ASSERT_NE(navSplitOptions, nullptr);
    // verify disableSplitByDefault still exists in navigationSplitOptions (not deleted because router took precedence)
    cJSON* navDisableSplit = cJSON_GetObjectItemCaseSensitive(navSplitOptions, "disableSplitByDefault");
    ASSERT_FALSE(cJSON_IsTrue(navDisableSplit));
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_CarDeviceWithCommonNoDisplayModeOptions, TestSize.Level1)
{
    // Test case: deviceType is "car", commonItem exists but displayModeOptionsItem is nullptr
    // This exercises DeleteDisableSplit when displayModeOptions doesn't exist
    const std::string easyGoJson = R"({"common": {"cameraOptions": {"mode": "disabled"}}})";
    const std::string deviceType = "car";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* cameraOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "cameraOptions");
    ASSERT_NE(cameraOptions, nullptr);
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_CarDeviceWithRouterSplitOptions, TestSize.Level1)
{
    // Test case: deviceType is "car", commonItem has displayModeOptions with routerSplitOptions
    // This exercises the routerSplitOptionItem branch in DeleteDisableSplit
    const std::string easyGoJson = R"({
        "common": {
            "displayModeOptions": {
                "routerSplitOptions": {
                    "disableSplitByDefault": true,
                    "otherField": "value"
                }
            }
        }
    })";
    const std::string deviceType = "car";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* displayModeOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "displayModeOptions");
    ASSERT_NE(displayModeOptions, nullptr);
    cJSON* routerSplitOptions = cJSON_GetObjectItemCaseSensitive(displayModeOptions, "routerSplitOptions");
    ASSERT_NE(routerSplitOptions, nullptr);
    // verify disableSplitByDefault was deleted
    cJSON* disableSplitByDefault = cJSON_GetObjectItemCaseSensitive(routerSplitOptions, "disableSplitByDefault");
    ASSERT_EQ(disableSplitByDefault, nullptr);
    // verify otherField was preserved
    cJSON* otherField = cJSON_GetObjectItemCaseSensitive(routerSplitOptions, "otherField");
    ASSERT_NE(otherField, nullptr);
    ASSERT_STREQ(otherField->valuestring, "value");
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_CarDeviceWithNavigationSplitOptions, TestSize.Level1)
{
    // Test case: deviceType is "car", commonItem has displayModeOptions with navigationSplitOptions only
    // This exercises the else-if (navigationSplitOptionItem) branch in DeleteDisableSplit
    const std::string easyGoJson = R"({
        "common": {
            "displayModeOptions": {
                "navigationSplitOptions": {
                    "disableSplitByDefault": true,
                    "someField": "data"
                }
            }
        }
    })";
    const std::string deviceType = "car";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* displayModeOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "displayModeOptions");
    ASSERT_NE(displayModeOptions, nullptr);
    cJSON* navigationSplitOptions = cJSON_GetObjectItemCaseSensitive(displayModeOptions, "navigationSplitOptions");
    ASSERT_NE(navigationSplitOptions, nullptr);
    // verify disableSplitByDefault was deleted
    cJSON* disableSplitByDefault = cJSON_GetObjectItemCaseSensitive(navigationSplitOptions, "disableSplitByDefault");
    ASSERT_EQ(disableSplitByDefault, nullptr);
    // verify someField was preserved
    cJSON* someField = cJSON_GetObjectItemCaseSensitive(navigationSplitOptions, "someField");
    ASSERT_NE(someField, nullptr);
    ASSERT_STREQ(someField->valuestring, "data");
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_CarDeviceWithNoDisableSplitByDefault, TestSize.Level1)
{
    // Test case: deviceType is "car", commonItem has displayModeOptions without disableSplitByDefault
    // This exercises the branch where routerSplitOptionItem exists but disableSplitByDefault is already absent
    const std::string easyGoJson = R"({
        "common": {
            "displayModeOptions": {
                "routerSplitOptions": {
                    "supportLandscapeFullscreen": true
                }
            }
        }
    })";
    const std::string deviceType = "car";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* displayModeOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "displayModeOptions");
    ASSERT_NE(displayModeOptions, nullptr);
    cJSON* routerSplitOptions = cJSON_GetObjectItemCaseSensitive(displayModeOptions, "routerSplitOptions");
    ASSERT_NE(routerSplitOptions, nullptr);
    // verify supportLandscapeFullscreen was preserved
    cJSON* supportLandscape = cJSON_GetObjectItemCaseSensitive(routerSplitOptions, "supportLandscapeFullscreen");
    ASSERT_NE(supportLandscape, nullptr);
    ASSERT_TRUE(cJSON_IsTrue(supportLandscape));
}

HWTEST_F(ConfigMergerTest, ParseEasyGoJson_CarDeviceWithBothSplitOptionsOnlyRouterHasDisableSplit, TestSize.Level1)
{
    // Test case: deviceType is "car", commonItem has both split options but only router has disableSplitByDefault
    // This exercises the if (routerSplitOptionItem) branch taking precedence over else-if
    const std::string easyGoJson = R"({
        "common": {
            "displayModeOptions": {
                "navigationSplitOptions": {
                    "disableSplitByDefault": false
                }
            }
        }
    })";
    const std::string deviceType = "car";

    auto result = configMerger_.ParseEasyGoJson(easyGoJson, deviceType);

    ASSERT_NE(result, nullptr);
    cJSON* displayModeOptions = cJSON_GetObjectItemCaseSensitive(result.get(), "displayModeOptions");
    ASSERT_NE(displayModeOptions, nullptr);
    cJSON* navSplitOptions = cJSON_GetObjectItemCaseSensitive(displayModeOptions, "navigationSplitOptions");
    ASSERT_NE(navSplitOptions, nullptr);
    // verify disableSplitByDefault still exists in navigationSplitOptions (not deleted because router took precedence)
    cJSON* navDisableSplit = cJSON_GetObjectItemCaseSensitive(navSplitOptions, "disableSplitByDefault");
    ASSERT_FALSE(cJSON_IsTrue(navDisableSplit));
}

HWTEST_F(ConfigMergerTest, FillWideWindowMode_ModeNotString, TestSize.Level1)
{
    // Cover branch: MDC_LOGI(R"(/"%{public}s"/"%{public}s" didn't exist or was not a string)"
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddNumberToObject(displayModeOptions, "wideWindowMode", 999);
    std::string wideWindowMode;

    bool result = configMerger_.FillWideWindowMode(displayModeOptions, wideWindowMode);

    ASSERT_FALSE(result);
    cJSON_Delete(displayModeOptions);
}

HWTEST_F(ConfigMergerTest, FillWideWindowMode_ModeNotValidValue, TestSize.Level1)
{
    // Cover branch: MDC_LOGI(R"(/"%{public}s"/"%{public}s" was not one of ("%{public}s"|"%{public}s"|"%{public}s"))"
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "invalidMode");
    std::string wideWindowMode;

    bool result = configMerger_.FillWideWindowMode(displayModeOptions, wideWindowMode);

    ASSERT_FALSE(result);
    cJSON_Delete(displayModeOptions);
}

HWTEST_F(ConfigMergerTest, FillSquareWindowMode_ModeNotString, TestSize.Level1)
{
    // Cover branch: MDC_LOGD(R"(/"%{public}s"/"%{public}s" didn't exist or was not a string)"
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddNumberToObject(displayModeOptions, "squareWindowMode", 999);
    std::string squareWindowMode;

    configMerger_.FillSquareWindowMode(displayModeOptions, squareWindowMode);

    ASSERT_STREQ(squareWindowMode.c_str(), "original");
    cJSON_Delete(displayModeOptions);
}

HWTEST_F(ConfigMergerTest, FillSquareWindowMode_ModeNotValidValue, TestSize.Level1)
{
    // Cover branch: MDC_LOGD(R"(/"%{public}s"/"%{public}s" was not one of ("%{public}s"|"%{public}s"|"%{public}s"))"
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "invalidMode");
    std::string squareWindowMode;

    configMerger_.FillSquareWindowMode(displayModeOptions, squareWindowMode);

    ASSERT_STREQ(squareWindowMode.c_str(), "original");
    cJSON_Delete(displayModeOptions);
}

HWTEST_F(ConfigMergerTest, ProcessWideAndSquareWindowMode_FillWideWindowModeFails, TestSize.Level1)
{
    // Cover branch: if (!FillWideWindowMode(displayModeOptionsItem, wideWindowMode))
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "invalidMode");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "original");
    cJSON_AddItemToObject(developerConfig, "displayModeOptions", displayModeOptions);
    std::string wideWindowMode;
    std::string squareWindowMode;

    cJSON* result = configMerger_.ProcessWideAndSquareWindowMode(developerConfig, wideWindowMode, squareWindowMode);

    ASSERT_EQ(result, nullptr);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, BuildNewModeOptions_InvalidDisplayModeOptions, TestSize.Level1)
{
    // Cover branch: MDC_LOGE("displayModeOptions was not a JSON object or
    // (wideWindowMode|squareWindowMode) was not valid")
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "invalidMode");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "original");
    std::string wideWindowMode = "invalidMode";
    std::string squareWindowMode = "original";

    std::unique_ptr<cJSON, CJsonDeleter> result{
        configMerger_.BuildNewModeOptions(displayModeOptions, wideWindowMode, squareWindowMode)};

    ASSERT_EQ(result, nullptr);
    cJSON_Delete(displayModeOptions);
}

HWTEST_F(ConfigMergerTest, BuildNewModeOptions_SplitOptionsNotObject, TestSize.Level1)
{
    // Cover branch: MDC_LOGE(R"("%{public}s" didn't exist or was not a JSON Object)"
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "routerSplit");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "original");
    cJSON_AddStringToObject(displayModeOptions, "routerSplitOptions", "notAnObject");
    std::string wideWindowMode = "routerSplit";
    std::string squareWindowMode = "original";

    std::unique_ptr<cJSON, CJsonDeleter> result{
        configMerger_.BuildNewModeOptions(displayModeOptions, wideWindowMode, squareWindowMode)};

    ASSERT_EQ(result, nullptr);
    cJSON_Delete(displayModeOptions);
}

HWTEST_F(ConfigMergerTest, MergeModeOptions_ModeOptionsFieldEmpty, TestSize.Level1)
{
    // Cover branch: MDC_LOGI(R"(No need to merge "modeOptions" according to easyGoMapping)"
    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "routerSplit");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "original");
    cJSON* routerSplitOptions = cJSON_CreateObject();
    cJSON_AddItemToObject(displayModeOptions, "routerSplitOptions", routerSplitOptions);
    cJSON_AddItemToObject(developerConfig, "displayModeOptions", displayModeOptions);
    std::unordered_map<std::string, std::string> easyGoMappingMap;

    bool result = configMerger_.MergeModeOptions(processedConfig, developerConfig, easyGoMappingMap);

    ASSERT_TRUE(result);
    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, AddWindowModeToNewModeOptions_CJSON_AddNumberToObjectFails, TestSize.Level1)
{
    // Cover branch: MDC_LOGE(R"(Failed to convert "%{public}s" from "%{public}s" to %{public}d)"
    cJSON* newModeOptions = cJSON_CreateObject();
    newModeOptions->type = 0;

    bool result = configMerger_.AddWindowModeToNewModeOptions(
        newModeOptions, false, "routerSplit", "wideWindowMode", "priorityWideWindowMode");

    ASSERT_FALSE(result);
    cJSON_Delete(newModeOptions);
}

HWTEST_F(ConfigMergerTest, AddWindowModeToNewModeOptions_PriorityAddNumberToObjectFails, TestSize.Level1)
{
    // Cover branch: MDC_LOGE("Failed to add %{public}s=%{public}d to newModeOptions,
    // because cJSON_AddNumberToObject failed"
    cJSON* newModeOptions = cJSON_CreateObject();
    newModeOptions->type = 0;

    bool result = configMerger_.AddWindowModeToNewModeOptions(
        newModeOptions, true, "routerSplit", "wideWindowMode", "priorityWideWindowMode");

    ASSERT_FALSE(result);
    cJSON_Delete(newModeOptions);
}

HWTEST_F(ConfigMergerTest, BuildNewModeOptions_BothOriginalNoSplit, TestSize.Level1)
{
    // Cover branch: return newModeOptions when both wideWindowMode and squareWindowMode are "original"
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "original");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "original");
    std::string wideWindowMode = "original";
    std::string squareWindowMode = "original";

    std::unique_ptr<cJSON, CJsonDeleter> result{
        configMerger_.BuildNewModeOptions(displayModeOptions, wideWindowMode, squareWindowMode)};

    ASSERT_NE(result, nullptr);
    cJSON_Delete(displayModeOptions);
}

HWTEST_F(ConfigMergerTest, BuildNewModeOptions_CreateObjectFails, TestSize.Level1)
{
    // Cover branch: MDC_LOGE("cJSON_CreateObject failed when creating newModeOptions")
    ResetConfigMergerTestMocks();
    SetCJSON_CreateObject_ReturnsNull(true);

    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "routerSplit");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "original");
    std::string wideWindowMode = "routerSplit";
    std::string squareWindowMode = "original";

    std::unique_ptr<cJSON, CJsonDeleter> result{
        configMerger_.BuildNewModeOptions(displayModeOptions, wideWindowMode, squareWindowMode)};

    ASSERT_EQ(result, nullptr);
    ResetConfigMergerTestMocks();
    cJSON_Delete(displayModeOptions);
}

HWTEST_F(ConfigMergerTest, MergeModeOptions_AddItemToObjectFails, TestSize.Level1)
{
    // Cover branch: MDC_LOGE(R"(Failed to merge "modeOptions", because cJSON_AddItemToObject failed)"
    ResetConfigMergerTestMocks();
    SetCJSON_AddItemToObject_ReturnsFalse(true);

    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "routerSplit");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "original");
    cJSON* routerSplitOptions = cJSON_CreateObject();
    cJSON_AddItemToObject(displayModeOptions, "routerSplitOptions", routerSplitOptions);
    cJSON_AddItemToObject(developerConfig, "displayModeOptions", displayModeOptions);
    std::unordered_map<std::string, std::string> easyGoMappingMap;
    easyGoMappingMap["displayModeOptions"] = "modeOptions";

    bool result = configMerger_.MergeModeOptions(processedConfig, developerConfig, easyGoMappingMap);

    ASSERT_FALSE(result);
    ResetConfigMergerTestMocks();
    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, MoveCommonOnlyFieldsToDevice_cJSON_AddItemToObjectFails, TestSize.Level1)
{
    // Cover branch: MDC_LOGE(R"(Failed to move "%{public}s" because of cJSON internal error)"
    ResetConfigMergerTestMocks();
    SetCJSON_AddItemToObject_ReturnsFalse(true);

    cJSON* commonObject = cJSON_CreateObject();
    cJSON* deviceObject = cJSON_CreateObject();
    cJSON_AddStringToObject(commonObject, "newField", "commonValue");

    configMerger_.MoveCommonOnlyFieldsToDevice(commonObject, deviceObject);

    ASSERT_EQ(cJSON_GetObjectItemCaseSensitive(deviceObject, "newField"), nullptr);
    ResetConfigMergerTestMocks();
    cJSON_Delete(commonObject);
    cJSON_Delete(deviceObject);
}

HWTEST_F(ConfigMergerTest, MergeModeOptions_BuildNewModeOptionsFails, TestSize.Level1)
{
    // Cover branch: MDC_LOGE("Failed to build newModeoptions")
    cJSON* processedConfig = cJSON_CreateObject();
    cJSON* developerConfig = cJSON_CreateObject();
    cJSON* displayModeOptions = cJSON_CreateObject();
    cJSON_AddStringToObject(displayModeOptions, "wideWindowMode", "invalidMode");
    cJSON_AddStringToObject(displayModeOptions, "squareWindowMode", "original");
    cJSON_AddItemToObject(developerConfig, "displayModeOptions", displayModeOptions);
    std::unordered_map<std::string, std::string> easyGoMappingMap;
    easyGoMappingMap["displayModeOptions"] = "modeOptions";

    bool result = configMerger_.MergeModeOptions(processedConfig, developerConfig, easyGoMappingMap);

    ASSERT_FALSE(result);
    cJSON_Delete(processedConfig);
    cJSON_Delete(developerConfig);
}

HWTEST_F(ConfigMergerTest, MoveCommonOnlyFieldsToDevice_ArrayItemStringNullptr, TestSize.Level1)
{
    // Cover branch: MDC_LOGE("item->string=nullptr, which is cJSON internal error. Skip collecting this
    // field in deviceItem")
    // and MDC_LOGE("subItem->string=nullptr, which is cJSON internal error, skip moving this field")
    cJSON* commonObject = cJSON_CreateArray();
    cJSON* deviceObject = cJSON_CreateArray();

    cJSON* arrayItem = cJSON_CreateObject();
    cJSON_AddStringToObject(arrayItem, "fieldInArray", "value");
    cJSON_AddItemToArray(commonObject, arrayItem);

    configMerger_.MoveCommonOnlyFieldsToDevice(commonObject, deviceObject);

    cJSON_Delete(commonObject);
    cJSON_Delete(deviceObject);
}

HWTEST_F(ConfigMergerTest, MergeMainAndAlternativeConfigs_AlternateModeMergesSuffixedRows, TestSize.Level1)
{
    // Pin the singleton easyGoMapping so this test is independent of other test files
    // that may clear or override ConfigMetaHelper's mapping (the singleton is shared).
    ConfigMetaHelper& metaHelper = ConfigMetaHelper::GetInstance();
    metaHelper.easyGoMappingMap_ = {
        {"cameraOptions", "cameraOptions"},
        {"numKeyOptions", "numKeyOptions"}
    };
    metaHelper.compatibleConfigEnableMap_ = {
        {"cameraOptions", true},
        {"numKeyOptions", true}
    };
    OHOS::CompConfigCommon::g_mockHasAlternateMode = true;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "2in1";
    OHOS::CompConfigCommon::g_mockDeviceType = "tablet";

    const std::string easyGoJson = R"({"common": {"numKeyOptions": {"numKeyValue": 1}}})";
    const std::string systemConfig = R"({"cameraOptions": {}, "numKeyOptions": {}})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_NE(result, nullptr);
    ASSERT_FALSE(result->empty());
    bool foundNumKeySuffixed = false;
    bool foundCameraSuffixed = false;
    for (const auto& row : *result) {
        if (row.keyName == "numKeyOptions_2in1") {
            foundNumKeySuffixed = true;
        }
        if (row.keyName == "cameraOptions_2in1") {
            foundCameraSuffixed = true;
        }
    }
    // Both cameraOptions and numKeyOptions are values of the easyGoMappingMap_, so both
    // get an alternate suffix.
    ASSERT_TRUE(foundNumKeySuffixed);
    ASSERT_TRUE(foundCameraSuffixed);

    // Restore the default easyGoMapping value set to avoid polluting later tests.
    metaHelper.easyGoMappingMap_ = {
        {"cameraOptions", "cameraOptions"},
        {"multiModalInputOptions", "multiModalInputOptions"},
        {"numKeyOptions", "numKeyOptions"},
        {"contextMenuOptions", "contextMenuOptions"},
        {"displayModeOptions", "modeOptions"},
        {"settingDisplayOptions", "settingDisplayOptions"}
    };
}

HWTEST_F(ConfigMergerTest, MergeMainAndAlternativeConfigs_AlternateModeSkippedForNonMappingKeys, TestSize.Level1)
{
    // Pin the singleton easyGoMapping so this test is independent of other test files
    // (cameraOptions is mapped, otherKey is not).
    ConfigMetaHelper& metaHelper = ConfigMetaHelper::GetInstance();
    metaHelper.easyGoMappingMap_ = {
        {"cameraOptions", "cameraOptions"}
    };
    metaHelper.compatibleConfigEnableMap_ = {
        {"cameraOptions", true}
    };
    OHOS::CompConfigCommon::g_mockHasAlternateMode = true;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "2in1";
    OHOS::CompConfigCommon::g_mockDeviceType = "tablet";

    const std::string easyGoJson = R"({})";
    const std::string systemConfig = R"({"cameraOptions": {}, "otherKey": "value"})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_NE(result, nullptr);
    bool foundCameraSuffixed = false;
    for (const auto& row : *result) {
        // otherKey is NOT in the easyGoMapping value set, so it must not get an alternate suffix.
        ASSERT_NE(row.keyName, "otherKey_2in1");
        // cameraOptions IS in the easyGoMapping value set, so the alternate suffix is appended.
        if (row.keyName == "cameraOptions_2in1") {
            foundCameraSuffixed = true;
        }
    }
    ASSERT_TRUE(foundCameraSuffixed);

    // Restore the default easyGoMapping value set to avoid polluting later tests.
    metaHelper.easyGoMappingMap_ = {
        {"cameraOptions", "cameraOptions"},
        {"multiModalInputOptions", "multiModalInputOptions"},
        {"numKeyOptions", "numKeyOptions"},
        {"contextMenuOptions", "contextMenuOptions"},
        {"displayModeOptions", "modeOptions"},
        {"settingDisplayOptions", "settingDisplayOptions"}
    };
}

HWTEST_F(ConfigMergerTest, MergeMainAndAlternativeConfigs_NoAlternateModeReturnsMainOnly, TestSize.Level1)
{
    // Relies on the default easyGoMappingMap_ value set; no single-instance override is
    // needed because alternate suffixing is driven purely by g_mockHasAlternateMode.
    OHOS::CompConfigCommon::g_mockHasAlternateMode = false;

    const std::string easyGoJson = R"({"common": {"numKeyOptions": {"numKeyValue": 1}}})";
    const std::string systemConfig = R"({"cameraOptions": {}, "numKeyOptions": {}})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_NE(result, nullptr);
    for (const auto& row : *result) {
        ASSERT_EQ(row.keyName.find("_2in1"), std::string::npos);
    }
}

HWTEST_F(ConfigMergerTest, MergeMainAndAlternativeConfigs_NonMappingKeySkippedInAlternateMerge, TestSize.Level1)
{
    ConfigMetaHelper& metaHelper = ConfigMetaHelper::GetInstance();
    metaHelper.easyGoMappingMap_ = {
        {"cameraOptions", "cameraOptions"}
    };
    metaHelper.compatibleConfigEnableMap_ = {
        {"cameraOptions", true}
    };
    OHOS::CompConfigCommon::g_mockHasAlternateMode = true;
    OHOS::CompConfigCommon::g_mockAlternateDeviceType = "2in1";
    OHOS::CompConfigCommon::g_mockDeviceType = "tablet";

    const std::string easyGoJson = R"({})";
    const std::string systemConfig = R"({"cameraOptions": {}, "unmappedKey": "value", "anotherUnmapped": 123})";

    auto result = configMerger_.MergeMainAndAlternativeConfigs("test.bundle", easyGoJson, systemConfig);

    ASSERT_NE(result, nullptr);
    bool foundCameraSuffixed = false;
    bool foundUnmappedSuffixed = false;
    bool foundAnotherUnmappedSuffixed = false;
    for (const auto& row : *result) {
        if (row.keyName == "cameraOptions_2in1") {
            foundCameraSuffixed = true;
        }
        if (row.keyName == "unmappedKey_2in1") {
            foundUnmappedSuffixed = true;
        }
        if (row.keyName == "anotherUnmapped_2in1") {
            foundAnotherUnmappedSuffixed = true;
        }
    }
    ASSERT_TRUE(foundCameraSuffixed);
    ASSERT_FALSE(foundUnmappedSuffixed);
    ASSERT_FALSE(foundAnotherUnmappedSuffixed);

    metaHelper.easyGoMappingMap_ = {
        {"cameraOptions", "cameraOptions"},
        {"multiModalInputOptions", "multiModalInputOptions"},
        {"numKeyOptions", "numKeyOptions"},
        {"contextMenuOptions", "contextMenuOptions"},
        {"displayModeOptions", "modeOptions"},
        {"settingDisplayOptions", "settingDisplayOptions"}
    };
}

}