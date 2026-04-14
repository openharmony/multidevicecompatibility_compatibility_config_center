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
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_GetConfigByKeys01, TestSize.Level1)
{
    const CompConfigClientStatus specialCode = static_cast<CompConfigClientStatus>(314159265);
    MockGuard guardQuery(Impl::QueryDataShare,
        [specialCode](auto&&...) {
            return std::pair<CompConfigClientStatus, std::shared_ptr<DataShare::DataShareResultSet>>{
                specialCode, nullptr};});
    
    auto [ret1, val1] = CompConfigReadUtil::GetConfigByKeys({"A", "B", "C"});
    EXPECT_EQ(
        ret1,
        static_cast<int32_t>(CompConfigClientStatus::DATASHARE_FAILED));

    guardQuery.Restore();

    AppPropertyValueMap expected = AppPropertyValueMap{
        {"App1", {{"key1", "value1"}, {"key2", "value2"}}},
        {"App2", {{"key1", "value1A"}, {"key2", "value2A"}}}};

    MockGuard guardTrans(Impl::transResultSet2AppPropertyValueMap,
        [expected](auto& dataShareResultSet, auto&& valueMap) {
            valueMap = expected;
            return 2;
        });
    
    auto [ret2, val2] = CompConfigReadUtil::GetConfigByKeys({"A", "B", "C"});
    EXPECT_EQ(
        ret2,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    EXPECT_EQ(
        val2,
        expected);
}

/**
 * @tc.name: CompConfigReadUtilTest_GetConfigByApp01
 * @tc.desc: check GetConfigByApp
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_GetConfigByApp01, TestSize.Level1)
{
    const CompConfigClientStatus specialCode = static_cast<CompConfigClientStatus>(314159265);
    MockGuard guardQuery(Impl::QueryDataShare,
        [specialCode](auto&&...) {
            return std::pair<CompConfigClientStatus, std::shared_ptr<DataShare::DataShareResultSet>>{
                specialCode, nullptr};});
    
    auto [ret1, val1] = CompConfigReadUtil::GetConfigByApp("App1");
    EXPECT_EQ(
        ret1,
        static_cast<int32_t>(CompConfigClientStatus::DATASHARE_FAILED));
    
    guardQuery.Restore();

    PropertyValueMap expected = PropertyValueMap{{"key1", "value1"}, {"key2", "value2"}};

    MockGuard guardTrans(Impl::transResultSet2PropertyValueMap,
        [expected](auto& dataShareResultSet, auto& valueMap) {
            valueMap = expected;
            return 2;
        });

    auto [ret2, val2] = CompConfigReadUtil::GetConfigByApp("App1");
    EXPECT_EQ(
        ret2,
        static_cast<int32_t>(CompConfigClientStatus::OK));
    EXPECT_EQ(
        val2,
        expected);
}

/**
 * @tc.name: CompConfigReadUtilTest_QueryDataShare01
 * @tc.desc: check QueryDataShare
 * @tc.type: FUNC
 */
HWTEST_F(CompConfigReadUtilTest, CompConfigReadUtilTest_QueryDataShare01, TestSize.Level1)
{
    MockGuard guardGetSAM(Impl::GetSystemAbilityManager,
        [](auto&&...) {return nullptr;});
    
    DataShare::DataSharePredicates predication;
    auto [ret1, val1] = Impl::QueryDataShare(DATASHARE_URI, predication);
    EXPECT_EQ(
        ret1,
        CompConfigClientStatus::DATASHARE_FAILED_NO_SAM);
    EXPECT_EQ(
        val1,
        nullptr);
    
    guardGetSAM.Restore();
    auto SA_TARGET_ID_BAK = Impl::SA_TARGET_ID;
    Impl::SA_TARGET_ID = -2; // Invalid ID
    auto [ret2, val2] = Impl::QueryDataShare(DATASHARE_URI, predication);
    EXPECT_EQ(
        ret2,
        CompConfigClientStatus::DATASHARE_FAILED_NO_SA);
    Impl::SA_TARGET_ID = SA_TARGET_ID_BAK;

    const int32_t specialCode = 314159265;
    MockGuard guardCreateDataShare(Impl::CreateDataShare,
        [specialCode](auto&&...) {
            return std::make_pair(specialCode, nullptr);});
    
    auto [ret3, val3] = Impl::QueryDataShare(DATASHARE_URI, predication);
    EXPECT_EQ(
        ret3,
        CompConfigClientStatus::DATASHARE_FAILED_NO_HELPER);
    guardCreateDataShare.Restore();
    
    auto [ret4, val4] = Impl::QueryDataShare(DATASHARE_URI, predication);
    EXPECT_EQ(
        ret4,
        CompConfigClientStatus::OK);
}

}
} // namespace CompConfigClient
} // namespace OHOS