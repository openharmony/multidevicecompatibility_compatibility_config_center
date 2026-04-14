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

#ifndef COMPCONFIG_UT_PROXY_BUILD_HELPER_H
#define COMPCONFIG_UT_PROXY_BUILD_HELPER_H

#include <functional>

namespace OHOS {
namespace CompConfigCommon {

// Type trait to extract the function signature from a member function pointer for std::function compatibility.
template <typename T> struct ToFunction;

template <typename Class, typename Ret, typename... Args>
struct ToFunction<Ret(Class::*)(Args...)> {
    using type = std::function<Ret(Args...)>;
};

template <typename Class, typename Ret, typename... Args>
struct ToFunction<Ret (Class::*)(Args...) const> {
    using type = std::function<Ret(Args...)>;
};

} // CompConfigCommon
} // OHOS
#endif