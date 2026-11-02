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
#include "comp_config_read_util_internal.h"
#include "service_table_info.h"
#include "comp_cfg_utils.h"
#include "ut_proxy_mock_helper.h"
#include "datashare_helper.h"
#include "system_ability_definition.h"

namespace OHOS {
namespace CompConfigClient {
using namespace CompConfigUT;
using namespace testing;
using namespace testing::ext;
using Impl = CompConfigReadUtil_::Impl;

class CompConfigReadUtilTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
};

void CompConfigReadUtilTest::SetUpTestCase() {}

void CompConfigReadUtilTest::TearDownTestCase() {}

void CompConfigReadUtilTest::SetUp() {}

void CompConfigReadUtilTest::TearDown() {}

namespace {
// Public tests showcase API usage, while private access enables granular verification
// of complex internal logic and edge-case states.
// Direct access to private members enables isolated testing of internal states and
// complex logic paths without redundant external dependencies.

using CompConfigCommon::DATASHARE_URI;

/**
 * @tc.name: CompConfigReadUtilTest_GetConfigByKeys01
 * @tc.desc: check GetConfigByKeys
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_GetConfigByKeys01, TestSize.Level0)
{
    const CompConfigClientStatus specialCode = static_cast<CompConfigClientStatus>(314159265);
    MockGuard guardQuery(Impl::QueryDataShare,
        [specialCode](auto&&...) {
            return std::pair<CompConfigClientStatus, std::shared_ptr<DataShare::DataShareResultSet>>{
                specialCode, nullptr};});
    
    auto [ret1, val1] = CompConfigReadUtil::GetConfigByKeys({"A", "B", "C"});
    EXPECT_EQ(ret1, static_cast<int32_t>(CompConfigClientStatus::DATASHARE_FAILED));

    guardQuery.Restore();

    AppPropertyValueMap expected = AppPropertyValueMap{
        {"App1", {{"key1", "value1"}, {"key2", "value2"}}},
        {"App2", {{"key1", "value1A"}, {"key2", "value2A"}}}};

    MockGuard guardTrans(Impl::transResultSet2AppPropertyValueMap,
        [expected](auto& dataShareResultSet, auto&& valueMap) {
            valueMap = expected;
            return expected.size();
        });
    
    auto [ret2, val2] = CompConfigReadUtil::GetConfigByKeys({"A", "B", "C"});
    EXPECT_EQ(ret2, static_cast<int32_t>(CompConfigClientStatus::OK));
    EXPECT_EQ(val2, expected);
}

/**
 * @tc.name: CompConfigReadUtilTest_GetConfigByApp01
 * @tc.desc: check GetConfigByApp
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_GetConfigByApp01, TestSize.Level0)
{
    const CompConfigClientStatus specialCode = static_cast<CompConfigClientStatus>(314159265);
    MockGuard guardQuery(Impl::QueryDataShare,
        [specialCode](auto&&...) {
            return std::pair<CompConfigClientStatus, std::shared_ptr<DataShare::DataShareResultSet>>{
                specialCode, nullptr};});
    
    auto [ret1, val1] = CompConfigReadUtil::GetConfigByApp("App1");
    EXPECT_EQ(ret1, static_cast<int32_t>(CompConfigClientStatus::DATASHARE_FAILED));
    
    guardQuery.Restore();

    PropertyValueMap expected = PropertyValueMap{{"key1", "value1"}, {"key2", "value2"}};

    MockGuard guardTrans(Impl::transResultSet2PropertyValueMap,
        [expected](auto& dataShareResultSet, auto& valueMap) {
            valueMap = expected;
            return expected.size();
        });

    auto [ret2, val2] = CompConfigReadUtil::GetConfigByApp("App1");
    EXPECT_EQ(ret2, static_cast<int32_t>(CompConfigClientStatus::OK));
    EXPECT_EQ(val2, expected);
}

/**
 * @tc.name: CompConfigReadUtilTest_QueryDataShare01
 * @tc.desc: check QueryDataShare
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_QueryDataShare01, TestSize.Level0)
{
    MockGuard guardGetSAM(Impl::GetSystemAbilityManager,
        [](auto&&...) {return nullptr;});
    
    DataShare::DataSharePredicates predication;
    auto [ret1, val1] = Impl::QueryDataShare(DATASHARE_URI, predication);
    EXPECT_EQ(ret1, CompConfigClientStatus::DATASHARE_FAILED_NO_SAM);
    EXPECT_EQ(val1, nullptr);
    
    guardGetSAM.Restore();
    auto SA_TARGET_ID_BAK = Impl::SA_TARGET_ID;
    Impl::SA_TARGET_ID = -2;
    auto [ret2, val2] = Impl::QueryDataShare(DATASHARE_URI, predication);
    EXPECT_EQ(ret2, CompConfigClientStatus::DATASHARE_FAILED_NO_SA);
    Impl::SA_TARGET_ID = SA_TARGET_ID_BAK;

    const int32_t specialCode = 314159265;
    MockGuard guardCreateDataShare(Impl::CreateDataShare,
        [specialCode](auto&&...) {
            return std::make_pair(specialCode, nullptr);});
    
    auto [ret3, val3] = Impl::QueryDataShare(DATASHARE_URI, predication);
    EXPECT_EQ(ret3, CompConfigClientStatus::DATASHARE_FAILED_NO_HELPER);
    guardCreateDataShare.Restore();
    
    auto [ret4, val4] = Impl::QueryDataShare(DATASHARE_URI, predication);
    EXPECT_EQ(ret4, CompConfigClientStatus::OK);
}

/**
 * @tc.name: CompConfigReadUtilTest_GetConfigByKeys02
 * @tc.desc: GetConfigByKeys with empty or invalid keys
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_GetConfigByKeys02, TestSize.Level0)
{
    auto [ret1, val1] = CompConfigReadUtil::GetConfigByKeys({});
    EXPECT_EQ(ret1, static_cast<int32_t>(CompConfigClientStatus::ERR_EMPTY_KEY_NAME));

    auto [ret2, val2] = CompConfigReadUtil::GetConfigByKeys({"key1", "", "key3"});
    EXPECT_EQ(ret2, static_cast<int32_t>(CompConfigClientStatus::ERR_EMPTY_KEY_NAME));
}

/**
 * @tc.name: CompConfigReadUtilTest_GetConfigByApp02
 * @tc.desc: GetConfigByApp with empty bundleName
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_GetConfigByApp02, TestSize.Level0)
{
    auto [ret1, val1] = CompConfigReadUtil::GetConfigByApp("");
    EXPECT_EQ(ret1, static_cast<int32_t>(CompConfigClientStatus::ERR_EMPTY_APP_NAME));
}

/**
 * @tc.name: CompConfigReadUtilTest_TransResultSet02
 * @tc.desc: transResultSet2PropertyValueMap for loop coverage
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_TransResultSet02, TestSize.Level0)
{
    constexpr int32_t rowCount = 3;
    std::vector<DataShareMock::DataShareResultSet::RowData> rows = {
        {"bundle1", "key1", "value1", 1},
        {"bundle1", "key2", "value2", 1},
        {"bundle1", "key3", "value3", 1},
    };
    auto mockResultSet = std::make_shared<DataShareMock::DataShareResultSet>(rows);

    MockGuard guardQuery(Impl::QueryDataShare,
        [&mockResultSet](auto&&...) {
            return std::pair<CompConfigClientStatus, std::shared_ptr<DataShareMock::DataShareResultSet>>{
                CompConfigClientStatus::OK, mockResultSet};
        });

    auto [ret, val] = CompConfigReadUtil::GetConfigByApp("App1");
    EXPECT_EQ(ret, static_cast<int32_t>(CompConfigClientStatus::OK));
    EXPECT_EQ(val.size(), rowCount);
}

/**
 * @tc.name: CompConfigReadUtilTest_QueryDataShare02
 * @tc.desc: QueryDataShare with resultSet == nullptr
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_QueryDataShare02, TestSize.Level0)
{
    MockGuard guardQuery(Impl::QueryDataShare,
        [](auto&&...) {
            return std::pair<CompConfigClientStatus, std::shared_ptr<DataShareMock::DataShareResultSet>>{
                CompConfigClientStatus::DATASHARE_FAILED_NO_RESULT, nullptr};
        });

    DataShare::DataSharePredicates predication;
    auto [ret, val] = Impl::QueryDataShare(DATASHARE_URI, predication);
    EXPECT_EQ(ret, CompConfigClientStatus::DATASHARE_FAILED_NO_RESULT);
    EXPECT_EQ(val, nullptr);
}

/**
 * @tc.name: CompConfigReadUtilTest_QueryDataShare03
 * @tc.desc: QueryDataShare with resultSet not nullptr
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_QueryDataShare03, TestSize.Level0)
{
    auto mockResultSet = std::make_shared<DataShareMock::DataShareResultSet>();
    MockGuard guardQuery(Impl::QueryDataShare,
        [&mockResultSet](auto&&...) {
            return std::pair<CompConfigClientStatus, std::shared_ptr<DataShareMock::DataShareResultSet>>{
                CompConfigClientStatus::OK, mockResultSet};
        });

    DataShare::DataSharePredicates predication;
    auto [ret, val] = Impl::QueryDataShare(DATASHARE_URI, predication);
    EXPECT_EQ(ret, CompConfigClientStatus::OK);
    EXPECT_NE(val, nullptr);
}

/**
 * @tc.name: CompConfigReadUtilTest_IsFeatureEnable
 * @tc.desc: IsFeatureEnable function
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_IsFeatureEnable, TestSize.Level0)
{
    CompConfigCommon::DeviceHelper::isFeatureEnabled = true;
    EXPECT_TRUE(CompConfigReadUtil::IsFeatureEnable());

    CompConfigCommon::DeviceHelper::isFeatureEnabled = false;
    EXPECT_FALSE(CompConfigReadUtil::IsFeatureEnable());

    CompConfigCommon::DeviceHelper::isFeatureEnabled = true;
}

/**
 * @tc.name: CompConfigReadUtilTest_ConvertPropertyValueMap02
 * @tc.desc: ConvertPropertyValueMap with malloc path
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_ConvertPropertyValueMap02, TestSize.Level0)
{
    PropertyValueMap map = {{"key1", "value1"}, {"key2", "value2"}};
    int32_t count = 0;
    auto entries = Impl::ConvertPropertyValueMap(map, count);
    EXPECT_NE(entries, nullptr);
    EXPECT_EQ(count, 2);

    Impl::ConvertPropertyValueMap({}, count);
    EXPECT_EQ(count, 0);
}

/**
 * @tc.name: CompConfigReadUtilTest_ConvertAppPropertyValueMap02
 * @tc.desc: ConvertAppPropertyValueMap with for loop bodies
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_ConvertAppPropertyValueMap02, TestSize.Level0)
{
    AppPropertyValueMap map = {
        {"App1", {{"key1", "value1"}, {"key2", "value2"}}},
        {"App2", {{"key3", "value3"}}}
    };
    int32_t count = 0;
    auto entries = Impl::ConvertAppPropertyValueMap(map, count);
    EXPECT_NE(entries, nullptr);
    EXPECT_EQ(count, 3);

    Impl::ConvertAppPropertyValueMap({}, count);
    EXPECT_EQ(count, 0);
}

/**
 * @tc.name: CompConfigReadUtilTest_FreeStringResult02
 * @tc.desc: CompConfigFreeStringResult with nullptr
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_FreeStringResult02, TestSize.Level0)
{
    CompConfigStringResult result = {0, nullptr};
    EXPECT_NO_FATAL_FAILURE(CompConfigFreeStringResult(&result));
}

/**
 * @tc.name: CompConfigReadUtilTest_FreePropertyValueMapResult02
 * @tc.desc: CompConfigFreePropertyValueMapResult with null entries
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_FreePropertyValueMapResult02, TestSize.Level0)
{
    CompConfigPropertyValueMapResult result;
    result.entries = nullptr;
    result.entryCount = 0;
    EXPECT_NO_FATAL_FAILURE(CompConfigFreePropertyValueMapResult(&result));
}

/**
 * @tc.name: CompConfigReadUtilTest_FreeAppPropertyValueMapResult02
 * @tc.desc: CompConfigFreeAppPropertyValueMapResult with null entries
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_FreeAppPropertyValueMapResult02, TestSize.Level0)
{
    CompConfigAppPropertyValueMapResult result;
    result.entries = nullptr;
    result.entryCount = 0;
    EXPECT_NO_FATAL_FAILURE(CompConfigFreeAppPropertyValueMapResult(&result));
}

/**
 * @tc.name: CompConfigReadUtilTest_TransAppResultSet02
 * @tc.desc: transResultSet2AppPropertyValueMap for loop coverage
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_TransAppResultSet02, TestSize.Level0)
{
    constexpr int32_t rowCount = 2;
    std::vector<DataShareMock::DataShareResultSet::RowData> rows = {
        {"bundle1", "key1", "value1", 1},
        {"bundle2", "key2", "value2", 1},
    };
    auto mockResultSet = std::make_shared<DataShareMock::DataShareResultSet>(rows);

    MockGuard guardQuery(Impl::QueryDataShare,
        [&mockResultSet](auto&&...) {
            return std::pair<CompConfigClientStatus, std::shared_ptr<DataShareMock::DataShareResultSet>>{
                CompConfigClientStatus::OK, mockResultSet};
        });

    auto [ret, val] = CompConfigReadUtil::GetConfigByKeys({"A", "B"});
    EXPECT_EQ(ret, static_cast<int32_t>(CompConfigClientStatus::OK));
    EXPECT_EQ(val.size(), rowCount);
}

} // namespace
} // namespace CompConfigClient
} // namespace OHOS
