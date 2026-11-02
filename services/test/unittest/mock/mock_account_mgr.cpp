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

#include "mock_account_mgr.h"

namespace OHOS {
namespace AccountSA {

std::vector<int32_t> g_mockActiveOsAccountIds = {100};
ErrCode g_mockQueryActiveOsAccountIdsRet = ERR_OK;
OsAccountInfo g_mockOsAccountInfo;
ErrCode g_mockQueryOsAccountByIdRet = ERR_OK;
bool g_useMockOsAccountMgr = false;

ErrCode OsAccountManager::QueryActiveOsAccountIds(std::vector<int32_t>& ids)
{
    ids = g_mockActiveOsAccountIds;
    return g_mockQueryActiveOsAccountIdsRet;
}

ErrCode OsAccountManager::QueryOsAccountById(int32_t id, OsAccountInfo& info)
{
    (void)id;
    if (g_useMockOsAccountMgr) {
        info = g_mockOsAccountInfo;
    }
    return g_mockQueryOsAccountByIdRet;
}
}
}