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

#ifndef DATASHARE_HELPER_H
#define DATASHARE_HELPER_H

#define DATASHARE_PREDICATES_H
#define DATASHARE_RESULT_SET_H

using Uri = std::string;

namespace OHOS {
class IRemoteObject;
template<typename T> class sptr;

namespace DataShareMock {
static constexpr int32_t E_OK = 0;

struct RowData {
    std::string bundleName;
    std::string keyName;
    std::string value;
    int32_t appVisible;
};

class DataShareResultSet {
public:
    using RowData = OHOS::DataShareMock::RowData;

    DataShareResultSet() : currentRow_(0), rowCount_(0) {}
    DataShareResultSet(const std::vector<RowData>& rows) : rows_(rows), currentRow_(0), rowCount_(rows.size()) {}

    int32_t GetRowCount(int32_t& count)
    {
        count = rowCount_;
        return 0;
    }

    int32_t GoToRow(int32_t rowIndex)
    {
        currentRow_ = rowIndex;
        return 0;
    }

    int32_t GetString(int32_t colIndex, std::string& value)
    {
        const int32_t nameColIndex = 1;
        const int32_t valColIndex = 2;
        if (currentRow_ >= 0 && currentRow_ < static_cast<int32_t>(rows_.size())) {
            if (colIndex == 0) {
                value = rows_[currentRow_].bundleName;
            } else if (colIndex == nameColIndex) {
                value = rows_[currentRow_].keyName;
            } else if (colIndex == valColIndex) {
                value = rows_[currentRow_].value;
            }
        }
        return 0;
    }

    int32_t GetInt(int32_t colIndex, int32_t& value)
    {
        const int32_t targetColIndexNum = 3;
        if (colIndex == targetColIndexNum && currentRow_ >= 0 && currentRow_ < static_cast<int32_t>(rows_.size())) {
            value = rows_[currentRow_].appVisible;
        }
        return 0;
    }

    int32_t Close()
    {
        return 0;
    }

private:
    std::vector<RowData> rows_;
    int32_t currentRow_;
    int32_t rowCount_;
};

class DataSharePredicates {
public:
    DataSharePredicates& EqualTo(const std::string& field, const std::string& value) { return *this; }
    template<typename T>
    DataSharePredicates& EqualTo(const std::string& field, T value) { return *this; }
    DataSharePredicates& And() { return *this; }
    DataSharePredicates& In(const std::string& field, const std::vector<std::string>& values) { return *this; }
};

class DataShareHelper {
public:
    static constexpr int32_t E_OK = 0;

    inline static bool g_mockReleaseReturnValue = true;
    inline static std::shared_ptr<DataShareResultSet> g_mockQueryResultSet = nullptr;

    std::shared_ptr<DataShareResultSet> Query(const Uri& uri, DataSharePredicates& predicates,
        const std::vector<std::string>& columns)
    {
        (void)uri;
        (void)predicates;
        (void)columns;
        if (g_mockQueryResultSet != nullptr) {
            return g_mockQueryResultSet;
        }
        return std::make_shared<DataShareResultSet>();
    }
    bool Release() { return g_mockReleaseReturnValue; }

    static std::pair<int32_t, std::shared_ptr<DataShareHelper>> Create(
        const OHOS::sptr<OHOS::IRemoteObject>& remoteObject, const std::string& uri,
        const std::string& extensibility, int32_t version) { return {0, nullptr}; }
};
}

namespace DataShare {
using OHOS::DataShareMock::DataShareResultSet;
using OHOS::DataShareMock::DataSharePredicates;
using OHOS::DataShareMock::DataShareHelper;
}
}

#endif