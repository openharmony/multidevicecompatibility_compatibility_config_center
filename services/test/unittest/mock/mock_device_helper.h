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

#ifndef DEVICE_HELPER_MOCK_H
#define DEVICE_HELPER_MOCK_H

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK

#include <string>
#include <cstdio>
#include <functional>
#include "cJSON.h"

namespace OHOS {
namespace CompConfigCommon {

inline std::string g_mockFoldScreenStatus = "NO_FOLD";

inline long g_mockFtellResult = 0;
inline bool g_mockFtellFail = false;
inline bool g_mockUseFtellMock = false;

inline int g_mockFseekResult = 0;
inline bool g_mockUseFseekMock = false;
inline int g_mockFseekFailAtCall = -1;
inline int g_mockFseekCallCount = 0;

inline int g_mockFcloseResult = 0;
inline bool g_mockUseFcloseMock = false;

inline bool g_mockCJSONPrintUnformattedFail = false;
inline bool g_mockUseCJSONPrintUnformattedMock = false;

inline bool g_mockCJSONCreateObjectFail = false;
inline bool g_mockUseCJSONCreateObjectMock = false;

inline std::string g_mockDeviceType = "unknown";
inline std::string g_mockAlternateDeviceType = "";
inline bool g_mockHasAlternateMode = false;

class DeviceHelperMock {
public:
    static std::string GetFoldScreenStatus(const std::string &configDir)
    {
        (void)configDir;
        return g_mockFoldScreenStatus;
    }

    static std::string GetDeviceType()
    {
        return g_mockDeviceType;
    }

    static std::string GetAlternateModeDeviceType()
    {
        return g_mockAlternateDeviceType;
    }

    static bool HasAlternateMode_()
    {
        return g_mockHasAlternateMode;
    }

    inline static std::function<bool()> HasAlternateMode = HasAlternateMode_;
};

}
}

inline long ftell_mock(FILE *stream)
{
    if (!OHOS::CompConfigCommon::g_mockUseFtellMock) {
        return ::ftell(stream);
    }
    if (OHOS::CompConfigCommon::g_mockFtellFail) {
        return -1;
    }
    return OHOS::CompConfigCommon::g_mockFtellResult;
}

inline int fseek_mock(FILE *stream, long offset, int whence)
{
    OHOS::CompConfigCommon::g_mockFseekCallCount++;
    if (!OHOS::CompConfigCommon::g_mockUseFseekMock) {
        return ::fseek(stream, offset, whence);
    }
    if (OHOS::CompConfigCommon::g_mockFseekCallCount == OHOS::CompConfigCommon::g_mockFseekFailAtCall) {
        return OHOS::CompConfigCommon::g_mockFseekResult;
    }
    return ::fseek(stream, offset, whence);
}

inline int fclose_mock(FILE *stream)
{
    if (!OHOS::CompConfigCommon::g_mockUseFcloseMock) {
        return ::fclose(stream);
    }
    return OHOS::CompConfigCommon::g_mockFcloseResult;
}

inline char* cJSON_PrintUnformatted_mock(const cJSON *item)
{
    if (!OHOS::CompConfigCommon::g_mockUseCJSONPrintUnformattedMock) {
        return ::cJSON_PrintUnformatted(item);
    }
    if (OHOS::CompConfigCommon::g_mockCJSONPrintUnformattedFail) {
        return nullptr;
    }
    return ::cJSON_PrintUnformatted(item);
}

inline cJSON* cJSON_CreateObject_mock(void)
{
    if (!OHOS::CompConfigCommon::g_mockUseCJSONCreateObjectMock) {
        return ::cJSON_CreateObject();
    }
    if (OHOS::CompConfigCommon::g_mockCJSONCreateObjectFail) {
        return nullptr;
    }
    return ::cJSON_CreateObject();
}

#endif

#endif
