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

#ifndef COMP_CONFIG_SERVICE_MOCK_ACCOUNT_MGR_H
#define COMP_CONFIG_SERVICE_MOCK_ACCOUNT_MGR_H

#include <vector>

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK

namespace OHOS {
namespace AccountSA {

using ErrCode = int;
constexpr ErrCode ERR_OK = 0;
constexpr ErrCode ERR_OS_ACCOUNT_SERVICE_EXCEPTION = 1;

class OsAccountInfo {
public:
    OsAccountInfo() : createTime_(0) {}
    void SetCreateTime(int64_t time) { createTime_ = time; }
    int64_t GetCreateTime() const { return createTime_; }
private:
    int64_t createTime_ = 0;
};

extern std::vector<int32_t> g_mockActiveOsAccountIds;
extern ErrCode g_mockQueryActiveOsAccountIdsRet;
extern OsAccountInfo g_mockOsAccountInfo;
extern ErrCode g_mockQueryOsAccountByIdRet;
extern bool g_useMockOsAccountMgr;

class OsAccountManager {
public:
    static ErrCode QueryActiveOsAccountIds(std::vector<int32_t>& ids);
    static ErrCode QueryOsAccountById(int32_t id, OsAccountInfo& info);
};

}
}

#else

#include "os_account_manager.h"
#include "os_account_info.h"

namespace OHOS {
namespace AccountSA {
using ErrCode = int;
constexpr ErrCode ERR_OK = 0;
constexpr ErrCode ERR_OS_ACCOUNT_SERVICE_EXCEPTION = 1;

extern std::vector<int32_t> g_mockActiveOsAccountIds;
extern ErrCode g_mockQueryActiveOsAccountIdsRet;

class OsAccountManager {
public:
    static ErrCode QueryActiveOsAccountIds(std::vector<int32_t>& ids);
};
}
}

#endif

#endif
