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

#ifndef COMPCONFIG_UT_PROXY_MOCK_HELPER_H
#define COMPCONFIG_UT_PROXY_MOCK_HELPER_H

namespace OHOS {
namespace CompConfigUT {

template<typename T>
class MockGuard {
    T& target_;
    T  original_;
public:
    template<typename F>
    MockGuard(T& target, F&& mock_logic)
        : target_(target), original_(target)
    {
        target_ = std::forward<F>(mock_logic);
    }

    void Update(T new_mock)
    {
        target_ = std::move(new_mock);
    }

    void Restore()
    {
        target_ = std::move(original_);
    }

    ~MockGuard()
    {
        target_ = std::move(original_);
    }

    MockGuard(const MockGuard&) = delete;
    MockGuard& operator=(const MockGuard&) = delete;
};
} // namespace CompConfigUT
} // namespace OHOS
#endif