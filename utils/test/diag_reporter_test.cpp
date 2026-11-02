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
#include <string>
#include <string_view>
#include "diag_reporter.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigCommon;

namespace OHOS {
namespace CompConfigCommon {

int g_hiSysEventWriteRet = 0;
std::string g_lastStep;
std::string g_lastEvent;
std::string g_lastBundleName;
std::string g_lastModule;
std::string g_lastMsg;

int MockHiSysEventWrite(
    const char* domain, const char* eventName, HiviewDFX::HiSysEvent::EventType type,
    const char* stepKey, const std::string& step,
    const char* eventKey, const std::string& event,
    const char* bundleKey, const std::string& bundleName,
    const char* moduleKey, const std::string& module,
    const char* msgKey, const std::string& msg)
{
    g_lastStep = step;
    g_lastEvent = event;
    g_lastBundleName = bundleName;
    g_lastModule = module;
    g_lastMsg = msg;
    MDC_LOGI("received val %{public}s, %{public}s, %{public}s, %{public}s, %{public}s, %{public}d",
        step.c_str(), event.c_str(), bundleName.c_str(), module.c_str(), msg.c_str(), g_hiSysEventWriteRet);
    return g_hiSysEventWriteRet;
}

}
}

class DiagReporterTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static void ResetGlobalVars();
};

void DiagReporterTest::SetUpTestCase()
{
    ResetGlobalVars();
}

void DiagReporterTest::TearDownTestCase()
{
    ResetGlobalVars();
}

void DiagReporterTest::SetUp()
{
    ResetGlobalVars();
}

void DiagReporterTest::TearDown()
{
    ResetGlobalVars();
}

void DiagReporterTest::ResetGlobalVars()
{
    OHOS::CompConfigCommon::g_hiSysEventWriteRet = 0;
    OHOS::CompConfigCommon::g_lastStep = "";
    OHOS::CompConfigCommon::g_lastEvent = "";
    OHOS::CompConfigCommon::g_lastBundleName = "";
    OHOS::CompConfigCommon::g_lastModule = "";
    OHOS::CompConfigCommon::g_lastMsg = "";
}

namespace OHOS {
namespace CompConfigCommon {

class DiagReporterWrapperForTest : public DiagReporter {
public:
    static void TestStrReplaceAll(std::string& buffer, std::string_view from, std::string_view to)
    {
        StrReplaceAll(buffer, from, to);
    }
};

}
}

using DiagReporterWrapperForTest = OHOS::CompConfigCommon::DiagReporterWrapperForTest;

HWTEST_F(DiagReporterTest, StrReplaceAll_Normal, TestSize.Level1)
{
    std::string buffer = "hello%{public}world%{public}test";
    DiagReporterWrapperForTest::TestStrReplaceAll(buffer, "%{public}", "%");
    EXPECT_EQ(buffer, "hello%world%test");
}

HWTEST_F(DiagReporterTest, StrReplaceAll_EmptyBuffer, TestSize.Level1)
{
    std::string buffer = "";
    DiagReporterWrapperForTest::TestStrReplaceAll(buffer, "%{public}", "%");
    EXPECT_EQ(buffer, "");
}

HWTEST_F(DiagReporterTest, StrReplaceAll_EmptyFrom, TestSize.Level1)
{
    std::string buffer = "hello world";
    DiagReporterWrapperForTest::TestStrReplaceAll(buffer, "", "%");
    EXPECT_EQ(buffer, "hello world");
}

HWTEST_F(DiagReporterTest, StrReplaceAll_EmptyTo, TestSize.Level1)
{
    std::string buffer = "hello%{public}world";
    DiagReporterWrapperForTest::TestStrReplaceAll(buffer, "%{public}", "");
    EXPECT_EQ(buffer, "helloworld");
}

HWTEST_F(DiagReporterTest, StrReplaceAll_NoMatch, TestSize.Level1)
{
    std::string buffer = "hello world";
    DiagReporterWrapperForTest::TestStrReplaceAll(buffer, "%{private}", "%");
    EXPECT_EQ(buffer, "hello world");
}

HWTEST_F(DiagReporterTest, StrReplaceAll_MultipleMatches, TestSize.Level1)
{
    std::string buffer = "a%{public}b%{public}c%{public}d";
    DiagReporterWrapperForTest::TestStrReplaceAll(buffer, "%{public}", "X");
    EXPECT_EQ(buffer, "aXbXcXd");
}

HWTEST_F(DiagReporterTest, AddErrorLog_Normal, TestSize.Level1)
{
    DiagBaseInfo info = {"event1", "bundle1", "step1"};
    DiagBaseInfoGuard guard(info);
    DiagReporter::AddErrorLog("module1", "test message %d", 123);
    DiagReporter::Report();
    EXPECT_EQ(g_lastBundleName, "bundle1");
    EXPECT_EQ(g_lastEvent, "event1");
    EXPECT_EQ(g_lastModule, "module1");
    EXPECT_EQ(g_lastStep, "step1");
}

HWTEST_F(DiagReporterTest, AddErrorLog_NullFmt, TestSize.Level1)
{
    DiagBaseInfo info = {"event1", "bundle1", "step1"};
    DiagBaseInfoGuard guard(info);
    DiagReporter::AddErrorLog("module1", nullptr);
}

HWTEST_F(DiagReporterTest, AddErrorLog_VsnprintfError, TestSize.Level1)
{
    DiagBaseInfo info = {"event1", "bundle1", "step1"};
    DiagBaseInfoGuard guard(info);
    DiagReporter::AddErrorLog("module1", "test");
    DiagReporter::Report();
    EXPECT_EQ(g_lastBundleName, "bundle1");
}

HWTEST_F(DiagReporterTest, AddErrorLog_FormatWithPercentPublic, TestSize.Level1)
{
    DiagBaseInfo info = {"event1", "bundle1", "step1"};
    DiagBaseInfoGuard guard(info);
    DiagReporter::AddErrorLog("module1", "value is %{public}d", 42);
    DiagReporter::Report();
    EXPECT_EQ(g_lastMsg, "value is 42");
}

HWTEST_F(DiagReporterTest, AddErrorLog_MultipleLogs, TestSize.Level1)
{
    {
        DiagBaseInfo info1 = {"event1", "bundle1", "step1"};
        DiagBaseInfoGuard guard1(info1);
        DiagReporter::AddErrorLog("module1", "msg1");
    }
    {
        DiagBaseInfo info2 = {"event2", "bundle2", "step2"};
        DiagBaseInfoGuard guard2(info2);
        DiagReporter::AddErrorLog("module2", "msg2");
    }
    DiagReporter::Report();
    std::string expectedStep = "step1\nstep2";
    std::string expectedEvent = "event1\nevent2";
    std::string expectedBundle = "bundle1\nbundle2";
    std::string expectedModule = "module1\nmodule2";
    std::string expectedMsg = "msg1\nmsg2";
    EXPECT_EQ(g_lastStep, expectedStep);
    EXPECT_EQ(g_lastEvent, expectedEvent);
    EXPECT_EQ(g_lastBundleName, expectedBundle);
    EXPECT_EQ(g_lastModule, expectedModule);
    EXPECT_EQ(g_lastMsg, expectedMsg);
}

HWTEST_F(DiagReporterTest, AddErrorLog_LongMessage, TestSize.Level1)
{
    DiagBaseInfo info = {"event1", "bundle1", "step1"};
    DiagBaseInfoGuard guard(info);
    std::string longMsg(2000, 'x');
    DiagReporter::AddErrorLog("module1", "%s", longMsg.c_str());
    DiagReporter::Report();
}

HWTEST_F(DiagReporterTest, Report_EmptyBucket, TestSize.Level1)
{
    int ret = DiagReporter::Report(false);
    EXPECT_EQ(ret, 0);
}

HWTEST_F(DiagReporterTest, Report_FinalWithNullBucket, TestSize.Level1)
{
    int ret = DiagReporter::Report(true);
    EXPECT_EQ(ret, 0);
}

HWTEST_F(DiagReporterTest, Report_NormalWithContent, TestSize.Level1)
{
    DiagBaseInfo info = {"event1", "bundle1", "step1"};
    DiagBaseInfoGuard guard(info);
    DiagReporter::AddErrorLog("module1", "test message");
    int ret = DiagReporter::Report(false);
    EXPECT_EQ(ret, 0);
}

HWTEST_F(DiagReporterTest, Report_HiSysEventWriteSuccess, TestSize.Level1)
{
    g_hiSysEventWriteRet = 0;
    DiagBaseInfo info = {"event1", "bundle1", "step1"};
    DiagBaseInfoGuard guard(info);
    DiagReporter::AddErrorLog("module1", "test message");
    int ret = DiagReporter::Report(false);
    EXPECT_EQ(ret, 0);
}

HWTEST_F(DiagReporterTest, Report_HiSysEventWriteFailure, TestSize.Level1)
{
    g_hiSysEventWriteRet = -1;
    DiagBaseInfo info = {"event1", "bundle1", "step1"};
    DiagBaseInfoGuard guard(info);
    DiagReporter::AddErrorLog("module1", "test message");
    int ret = DiagReporter::Report(false);
    EXPECT_EQ(ret, -1);
}

HWTEST_F(DiagReporterTest, Report_IsFinalTrue, TestSize.Level1)
{
    DiagBaseInfo info = {"event1", "bundle1", "step1"};
    DiagBaseInfoGuard guard(info);
    DiagReporter::AddErrorLog("module1", "test message");
    int ret = DiagReporter::Report(true);
    EXPECT_EQ(ret, 0);
}

HWTEST_F(DiagReporterTest, Report_IsFinalFalse, TestSize.Level1)
{
    DiagBaseInfo info = {"event1", "bundle1", "step1"};
    DiagBaseInfoGuard guard(info);
    DiagReporter::AddErrorLog("module1", "test message");
    int ret = DiagReporter::Report(false);
    EXPECT_EQ(ret, 0);
}

HWTEST_F(DiagReporterTest, Report_AfterMultipleAddErrorLog, TestSize.Level1)
{
    for (int i = 0; i < 5; ++i) {
        DiagBaseInfo info = {"event" + std::to_string(i), "bundle" + std::to_string(i), "step" + std::to_string(i)};
        DiagBaseInfoGuard guard(info);
        DiagReporter::AddErrorLog("module" + std::to_string(i), "msg%d", i);
    }
    int ret = DiagReporter::Report(false);
    EXPECT_EQ(ret, 0);
}

HWTEST_F(DiagReporterTest, AddErrorLog_SpecialCharacters, TestSize.Level1)
{
    DiagBaseInfo info = {"event\nname", "bundle\rname", "step\tname"};
    DiagBaseInfoGuard guard(info);
    DiagReporter::AddErrorLog("module\nname", "msg\n\r\t");
    DiagReporter::Report();
}

HWTEST_F(DiagReporterTest, AddErrorLog_EmptyStrings, TestSize.Level1)
{
    DiagBaseInfo info = {"", "", ""};
    DiagBaseInfoGuard guard(info);
    DiagReporter::AddErrorLog("", "empty test");
    DiagReporter::Report();
}

HWTEST_F(DiagReporterTest, AddErrorLog_FormatStringOnly, TestSize.Level1)
{
    DiagBaseInfo info = {"event1", "bundle1", "step1"};
    DiagBaseInfoGuard guard(info);
    DiagReporter::AddErrorLog("module1", "only format");
    DiagReporter::Report();
}

HWTEST_F(DiagReporterTest, AddErrorLog_PercentSign, TestSize.Level1)
{
    DiagBaseInfo info = {"event1", "bundle1", "step1"};
    DiagBaseInfoGuard guard(info);
    DiagReporter::AddErrorLog("module1", "100%% complete");
    DiagReporter::Report();
    EXPECT_NE(g_lastMsg, "");
}

HWTEST_F(DiagReporterTest, Report_SingleLogEntry, TestSize.Level1)
{
    DiagBaseInfo info = {"e", "b", "s"};
    DiagBaseInfoGuard guard(info);
    DiagReporter::AddErrorLog("m", "msg");
    int ret = DiagReporter::Report(false);
    EXPECT_EQ(ret, 0);
    EXPECT_EQ(g_lastBundleName, "b");
    EXPECT_EQ(g_lastEvent, "e");
    EXPECT_EQ(g_lastModule, "m");
    EXPECT_EQ(g_lastStep, "s");
    EXPECT_EQ(g_lastMsg, "msg");
}

#undef HiSysEventWrite
