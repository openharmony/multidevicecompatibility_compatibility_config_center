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
#include <dlfcn.h>
#include <cstdint>
#include <thread>
#include <chrono>
#include "comp_config_read_util.h"
#include "app_space_comp_config_reader.h"
#include "system_comp_config_reader.h"

namespace OHOS {
namespace CompConfigClient {
using namespace testing;
using namespace testing::ext;

#ifdef __LP64__
static constexpr const char *LIB_PATH = "/system/lib64/platformsdk/libcompconfigclient.z.so";
#else
static constexpr const char *LIB_PATH = "/system/lib/platformsdk/libcompconfigclient.z.so";
#endif

class CApiDynamicLoadTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
    static void* handle_;
};

void* CApiDynamicLoadTest::handle_ = nullptr;

void CApiDynamicLoadTest::SetUpTestCase()
{
    handle_ = dlopen(LIB_PATH, RTLD_NOW);
}

void CApiDynamicLoadTest::TearDownTestCase()
{
    if (handle_ != nullptr) {
        dlclose(handle_);
        handle_ = nullptr;
    }
}

void CApiDynamicLoadTest::SetUp() {}
void CApiDynamicLoadTest::TearDown() {}

template<typename Fn>
static Fn LoadSymbol(const char* name)
{
    return reinterpret_cast<Fn>(dlsym(CApiDynamicLoadTest::handle_, name));
}

HWTEST_F(CApiDynamicLoadTest, DlopenSuccess, TestSize.Level0)
{
    ASSERT_NE(handle_, nullptr) << "dlopen failed: " << dlerror();
}

HWTEST_F(CApiDynamicLoadTest, AllCSymbolsFound, TestSize.Level0)
{
    ASSERT_NE(handle_, nullptr);
    EXPECT_NE(LoadSymbol<CompConfigPropertyValueMapResult(*)(const char*)>(
        "CompConfigReadUtil_GetConfigByApp"), nullptr);
    EXPECT_NE(LoadSymbol<CompConfigAppPropertyValueMapResult(*)(const char**, int32_t)>(
        "CompConfigReadUtil_GetConfigByKeys"), nullptr);
    EXPECT_NE(LoadSymbol<int(*)(void)>(
        "CompConfigReadUtil_ShouldEnableFeature"), nullptr);
    EXPECT_NE(LoadSymbol<void(*)(CompConfigStringResult*)>(
        "CompConfigFreeStringResult"), nullptr);
    EXPECT_NE(LoadSymbol<void(*)(CompConfigPropertyValueMapResult*)>(
        "CompConfigFreePropertyValueMapResult"), nullptr);
    EXPECT_NE(LoadSymbol<void(*)(CompConfigAppPropertyValueMapResult*)>(
        "CompConfigFreeAppPropertyValueMapResult"), nullptr);
    EXPECT_NE(LoadSymbol<int32_t(*)(const char*)>(
        "AppSpaceCompConfigReader_Init"), nullptr);
    EXPECT_NE(LoadSymbol<CompConfigStringResult(*)(const char*)>(
        "AppSpaceCompConfigReader_GetConfig"), nullptr);
    EXPECT_NE(LoadSymbol<SystemCompConfigReaderHandle*(*)(void)>(
        "SystemCompConfigReader_Create"), nullptr);
    EXPECT_NE(LoadSymbol<void(*)(SystemCompConfigReaderHandle*)>(
        "SystemCompConfigReader_Destroy"), nullptr);
    EXPECT_NE(LoadSymbol<int32_t(*)(SystemCompConfigReaderHandle*, const char**, int32_t)>(
        "SystemCompConfigReader_Init"), nullptr);
    EXPECT_NE(LoadSymbol<CompConfigPropertyValueMapResult(*)(
        SystemCompConfigReaderHandle*, const char*, const char**, int32_t)>(
        "SystemCompConfigReader_GetConfig"), nullptr);
}

HWTEST_F(CApiDynamicLoadTest, CompConfigReadUtil_Api, TestSize.Level0)
{
    ASSERT_NE(handle_, nullptr);

    auto fnShouldEnableFeature = LoadSymbol<int(*)(void)>("CompConfigReadUtil_ShouldEnableFeature");
    auto fnGetConfigByApp = LoadSymbol<CompConfigPropertyValueMapResult(*)(const char*)>(
        "CompConfigReadUtil_GetConfigByApp");
    auto fnGetConfigByKeys = LoadSymbol<CompConfigAppPropertyValueMapResult(*)(const char**, int32_t)>(
        "CompConfigReadUtil_GetConfigByKeys");
    auto fnFreePvm = LoadSymbol<void(*)(CompConfigPropertyValueMapResult*)>(
        "CompConfigFreePropertyValueMapResult");
    auto fnFreeApvm = LoadSymbol<void(*)(CompConfigAppPropertyValueMapResult*)>(
        "CompConfigFreeAppPropertyValueMapResult");

    ASSERT_NE(fnShouldEnableFeature, nullptr);
    ASSERT_NE(fnGetConfigByApp, nullptr);
    ASSERT_NE(fnGetConfigByKeys, nullptr);
    ASSERT_NE(fnFreePvm, nullptr);
    ASSERT_NE(fnFreeApvm, nullptr);

    int enabled = fnShouldEnableFeature();
    EXPECT_TRUE(enabled == 0 || enabled == 1);

    auto appResult = fnGetConfigByApp("com.sina.weibo.stage");
    EXPECT_GE(appResult.entryCount, 0);
    if (appResult.entryCount > 0) {
        EXPECT_NE(appResult.entries, nullptr);
    }
    printf("\n\n\n[ DETAIL   ] fnGetConfigByApp weibo ret: %d\n", appResult.ret);
    for (int i = 0; i < appResult.entryCount; ++i) {
        // Safety check: Prevent potential null pointers for key or value.
        const char* k = appResult.entries[i].key ? appResult.entries[i].key : "NULL";
        const char* v = appResult.entries[i].value ? appResult.entries[i].value : "NULL";
        printf("[ DETAIL   ] %s -> %s\n", k, v);
    }

    fnFreePvm(&appResult);

    const char* keys[] = {"cameraOptions", "multiModalInputOptions"};
    auto keysResult = fnGetConfigByKeys(keys, 2);
    EXPECT_GE(keysResult.entryCount, 0);
    if (keysResult.entryCount > 0) {
        EXPECT_NE(keysResult.entries, nullptr);
    }
    printf("\n\n\n[ DETAIL   ] fnGetConfigByKeys cameraOptions x multiModalInputOptions ret: %d\n", keysResult.ret);
    for (int i = 0; i < keysResult.entryCount; ++i) {
        // Safety check: Prevent potential null pointers for key or value.
        const char* k = keysResult.entries[i].key ? keysResult.entries[i].key : "NULL";
        const char* v = keysResult.entries[i].value ? keysResult.entries[i].value : "NULL";
        const char* b = keysResult.entries[i].bundleName ? keysResult.entries[i].bundleName : "NULL";
        printf("[ DETAIL   ] %s: %s -> %s\n", b, k, v);
    }
    fnFreeApvm(&keysResult);
}

HWTEST_F(CApiDynamicLoadTest, AppSpaceCompConfigReader_Api, TestSize.Level0)
{
    ASSERT_NE(handle_, nullptr);

    auto fnInit = LoadSymbol<int32_t(*)(const char*)>("AppSpaceCompConfigReader_Init");
    auto fnGetConfig = LoadSymbol<CompConfigStringResult(*)(const char*)>(
        "AppSpaceCompConfigReader_GetConfig");
    auto fnFreeStr = LoadSymbol<void(*)(CompConfigStringResult*)>("CompConfigFreeStringResult");

    ASSERT_NE(fnInit, nullptr);
    ASSERT_NE(fnGetConfig, nullptr);
    ASSERT_NE(fnFreeStr, nullptr);

    fnInit("com.sina.weibo.stage");

    auto result = fnGetConfig("modeOptions");
    printf("\n\n\n[ DETAIL   ] Appspace fnGetConfig weibo.modeOptions ret: %d value: %s\n\n", result.ret, result.value);
    fnFreeStr(&result);
}

HWTEST_F(CApiDynamicLoadTest, SystemCompConfigReader_Api, TestSize.Level0)
{
    ASSERT_NE(handle_, nullptr);

    auto fnCreate = LoadSymbol<SystemCompConfigReaderHandle*(*)(void)>("SystemCompConfigReader_Create");
    auto fnDestroy = LoadSymbol<void(*)(SystemCompConfigReaderHandle*)>("SystemCompConfigReader_Destroy");
    auto fnInit = LoadSymbol<int32_t(*)(SystemCompConfigReaderHandle*, const char**, int32_t)>(
        "SystemCompConfigReader_Init");
    auto fnGetConfig = LoadSymbol<CompConfigPropertyValueMapResult(*)(
        SystemCompConfigReaderHandle*, const char*, const char**, int32_t)>(
        "SystemCompConfigReader_GetConfig");
    auto fnFreePvm = LoadSymbol<void(*)(CompConfigPropertyValueMapResult*)>(
        "CompConfigFreePropertyValueMapResult");

    ASSERT_NE(fnCreate, nullptr);
    ASSERT_NE(fnDestroy, nullptr);
    ASSERT_NE(fnInit, nullptr);
    ASSERT_NE(fnGetConfig, nullptr);
    ASSERT_NE(fnFreePvm, nullptr);

    SystemCompConfigReaderHandle* reader = fnCreate();
    SystemCompConfigReaderHandle* reader2 = fnCreate();
    ASSERT_NE(reader, nullptr);

    const char* sysKeys[] = {"cameraOptions", "multiModalInputOptions"};
    const char* sysKeys2[] = {"cameraOptions", "customLogicDirection"};
    const char* sysKeysAll[] = {"cameraOptions", "customLogicDirection", "multiModalInputOptions"};

    // Test nullptr branches
    EXPECT_EQ(fnInit(nullptr, sysKeys, 2), -1);
    EXPECT_EQ(fnGetConfig(nullptr, "com.sina.weibo.stage", nullptr, 0).ret, 0);

    fnInit(reader, sysKeys, 2);
    fnInit(reader2, sysKeys2, 2);

    auto result = fnGetConfig(reader, "com.sina.weibo.stage", nullptr, 0);
    auto result2 = fnGetConfig(reader2, "com.sina.weibo.stage", sysKeysAll, 3);
    EXPECT_GE(result.entryCount, 0);
    EXPECT_GE(result2.entryCount, 0);
    printf("\n\n\n[ DETAIL   ] System fnGetConfigByApp weibo "
        "cameraOptions x multiModalInputOptions ret: %d\n", result.ret);
    for (int i = 0; i < result.entryCount; ++i) {
        // Safety check: Prevent potential null pointers for key or value.
        const char* k = result.entries[i].key ? result.entries[i].key : "NULL";
        const char* v = result.entries[i].value ? result.entries[i].value : "NULL";
        printf("[ DETAIL   ] %s -> %s\n", k, v);
    }

    printf("\n\n\n[ DETAIL   ] System fnGetConfigByApp weibo "
        "cameraOptions x customLogicDirection ret: %d\n", result.ret);
    for (int i = 0; i < result2.entryCount; ++i) {
        // Safety check: Prevent potential null pointers for key or value.
        const char* k = result2.entries[i].key ? result2.entries[i].key : "NULL";
        const char* v = result2.entries[i].value ? result2.entries[i].value : "NULL";
        printf("[ DETAIL   ] %s -> %s\n", k, v);
    }
    fnFreePvm(&result);
    fnFreePvm(&result2);

    fnDestroy(reader);
    fnDestroy(reader2);
}


HWTEST_F(CApiDynamicLoadTest, SystemCompConfigReader_Dynamic_Memory_Manage, TestSize.Level1)
{
    ASSERT_NE(handle_, nullptr);

    auto fnCreate = LoadSymbol<SystemCompConfigReaderHandle*(*)(void)>("SystemCompConfigReader_Create");
    auto fnDestroy = LoadSymbol<void(*)(SystemCompConfigReaderHandle*)>("SystemCompConfigReader_Destroy");
    auto fnInit = LoadSymbol<int32_t(*)(SystemCompConfigReaderHandle*, const char**, int32_t)>(
        "SystemCompConfigReader_Init");
    auto fnGetConfig = LoadSymbol<CompConfigPropertyValueMapResult(*)(
        SystemCompConfigReaderHandle*, const char*, const char**, int32_t)>(
        "SystemCompConfigReader_GetConfig");
    auto fnFreePvm = LoadSymbol<void(*)(CompConfigPropertyValueMapResult*)>(
        "CompConfigFreePropertyValueMapResult");

    ASSERT_NE(fnCreate, nullptr);
    ASSERT_NE(fnDestroy, nullptr);
    ASSERT_NE(fnInit, nullptr);
    ASSERT_NE(fnGetConfig, nullptr);
    ASSERT_NE(fnFreePvm, nullptr);

    for (int count = 0; count < 5; count++) {
        std::cerr << "round: " << count + 1 << " - please create mem snapshot, powershell: "
            "hdc shell \"hidumper --mem `$(pidof compconfigcenter_clients_test)\"" << std::endl << std::flush;
        std::this_thread::sleep_for(std::chrono::seconds(3));
        printf("ok, let's continue; it may take some time\n");

        for (int i = 0; i < 1000; i++) {
            SystemCompConfigReaderHandle* reader = fnCreate();
            ASSERT_NE(reader, nullptr);
            const char* sysKeys[] = {"cameraOptions", "multiModalInputOptions", "modeOptions", "modeExtendOptions"};
            fnInit(reader, sysKeys, 4);

            auto result = fnGetConfig(reader, "com.sina.weibo.stage", nullptr, 0);
            EXPECT_GE(result.entryCount, 0);
            auto result2 = fnGetConfig(reader, "com.sina.weibo.stage", sysKeys, 4);
            EXPECT_GE(result2.entryCount, 0);

            fnFreePvm(&result);
            fnFreePvm(&result2);
            fnDestroy(reader);
        }
    }

    std::cout << "please create last mem snapshot, powershell: "
        "hdc shell \"hidumper --mem `$(pidof compconfigcenter_clients_test)\"" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(10));
}

}
}
