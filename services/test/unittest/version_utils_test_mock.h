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

#ifndef VERSION_UTILS_TEST_MOCK_H
#define VERSION_UTILS_TEST_MOCK_H

#include <string>
#include <vector>
#include <tuple>
#include <map>
#include <memory>
#include <functional>
#include <system_error>
#include <fstream>
#include "version_utils.h"

namespace OHOS {
namespace CompConfigService {

inline FullUpdateType g_mockUpdateType = NO_UPDATE;
inline std::string g_mockJsonPath = "";
inline bool g_mockCloudPackageVerifyResult = false;
inline bool g_mockCopyVersionAndConfigMetaResult = true;

inline bool g_mockFsExistsReturn = true;
inline bool g_mockFsIsRegularFileReturn = true;
inline bool g_mockFsIsDirectoryReturn = true;
inline bool g_mockFsCreateDirectoriesReturn = true;
inline bool g_mockFsExistsSetErrorCode = false;
inline bool g_mockFsIsRegularFileSetErrorCode = false;
inline std::string g_mockFsExistsErrorMessage = "mock exists error";
inline std::string g_mockFsIsRegularFileErrorMessage = "mock is_regular_file error";
inline std::string g_mockFsCreateDirectoriesErrorMessage = "mock create_directories error";
inline bool g_mockCopyFileReturn = true;
inline bool g_mockSafeCopyFileReturn = true;
inline std::string g_mockWeaklyCanonicalResult = "";
inline std::vector<std::string> g_mockWeaklyCanonicalResults = {};
inline size_t g_mockWeaklyCanonicalIndex = 0;
inline bool g_mockOfstreamGoodReturn = true;

class FsMockContext {
public:
    std::map<std::string, bool> existsResults;
    std::map<std::string, bool> isRegularFileResults;
    std::map<std::string, bool> isDirectoryResults;
};

inline FsMockContext g_fsMockContext;

}
}

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK

namespace std {
class ofstream_mock : public ::std::basic_ofstream<char> {
public:
    ofstream_mock() : ::std::basic_ofstream<char>() {}
    ofstream_mock(const ::std::string& path, std::ios_base::openmode mode = std::ios_base::out)
        : ::std::basic_ofstream<char>(path, mode) {}
    
    bool good() const
    {
        return ::OHOS::CompConfigService::g_mockOfstreamGoodReturn;
    }
    
    bool is_open() const
    {
        return ::OHOS::CompConfigService::g_mockOfstreamGoodReturn;
    }
};

class ifstream_mock : public ::std::basic_ifstream<char> {
public:
    ifstream_mock() : ::std::basic_ifstream<char>() {}
    ifstream_mock(const ::std::string& path, std::ios_base::openmode mode = std::ios_base::in)
        : ::std::basic_ifstream<char>(path, mode) {}
    
    bool good() const
    {
        return true;
    }
    
    bool is_open() const
    {
        return !(*this).fail();
    }
};
}

namespace fsmock {
namespace OHOS::CompConfigService {

class path {
public:
    std::string pathStr;
    
    path() : pathStr("") {}
    path(const std::string& p) : pathStr(p) {}
    path(const char* p) : pathStr(p) {}
    
    path parent_path() const
    {
        size_t pos = pathStr.find_last_of("/\\");
        if (pos == std::string::npos) {
            return path("");
        }
        return path(pathStr.substr(0, pos));
    }
    
    path filename() const
    {
        size_t pos = pathStr.find_last_of("/\\");
        if (pos == std::string::npos) {
            return path(pathStr);
        }
        return path(pathStr.substr(pos + 1));
    }
    
    std::string string() const
    {
        return pathStr;
    }
    
    friend path operator/(const path& lhs, const path& rhs)
    {
        if (lhs.pathStr.empty()) {
            return rhs;
        }
        if (rhs.pathStr.empty()) {
            return lhs;
        }
        bool lhsEndsWithSlash = !lhs.pathStr.empty() && lhs.pathStr.back() == '/';
        bool rhsStartsWithSlash = !rhs.pathStr.empty() && rhs.pathStr.front() == '/';
        if (lhsEndsWithSlash && rhsStartsWithSlash) {
            return path(lhs.pathStr + rhs.pathStr.substr(1));
        } else if (!lhsEndsWithSlash && !rhsStartsWithSlash) {
            return path(lhs.pathStr + "/" + rhs.pathStr);
        } else {
            return path(lhs.pathStr + rhs.pathStr);
        }
    }
};

path weakly_canonical(const path& p);

inline path weakly_canonical(const path& p, std::error_code& ec)
{
    ec.clear();
    return weakly_canonical(p);
}

inline bool exists(const path& p)
{
    return ::OHOS::CompConfigService::g_mockFsExistsReturn;
}

inline bool exists(const path& p, std::error_code& ec)
{
    ec.clear();
    if (::OHOS::CompConfigService::g_mockFsExistsSetErrorCode) {
        ec = std::make_error_code(std::errc::operation_not_permitted);
    }
    auto it = ::OHOS::CompConfigService::g_fsMockContext.existsResults.find(p.pathStr);
    if (it != ::OHOS::CompConfigService::g_fsMockContext.existsResults.end()) {
        return it->second;
    }
    return ::OHOS::CompConfigService::g_mockFsExistsReturn;
}

inline bool is_regular_file(const path& p)
{
    return ::OHOS::CompConfigService::g_mockFsIsRegularFileReturn;
}

inline bool is_regular_file(const path& p, std::error_code& ec)
{
    ec.clear();
    if (::OHOS::CompConfigService::g_mockFsExistsSetErrorCode) {
        ec = std::make_error_code(std::errc::operation_not_permitted);
    }
    auto it = ::OHOS::CompConfigService::g_fsMockContext.isRegularFileResults.find(p.pathStr);
    if (it != ::OHOS::CompConfigService::g_fsMockContext.isRegularFileResults.end()) {
        return it->second;
    }
    return ::OHOS::CompConfigService::g_mockFsIsRegularFileReturn;
}

inline bool is_directory(const path& p)
{
    return ::OHOS::CompConfigService::g_mockFsIsDirectoryReturn;
}

inline bool is_directory(const path& p, std::error_code& ec)
{
    ec.clear();
    auto it = ::OHOS::CompConfigService::g_fsMockContext.isDirectoryResults.find(p.pathStr);
    if (it != ::OHOS::CompConfigService::g_fsMockContext.isDirectoryResults.end()) {
        return it->second;
    }
    return ::OHOS::CompConfigService::g_mockFsIsDirectoryReturn;
}

inline bool create_directories(const path& p)
{
    return ::OHOS::CompConfigService::g_mockFsCreateDirectoriesReturn;
}

inline bool create_directories(const path& p, std::error_code& ec)
{
    ec.clear();
    if (::OHOS::CompConfigService::g_mockFsExistsSetErrorCode) {
        ec = std::make_error_code(std::errc::operation_not_permitted);
    }
    return ::OHOS::CompConfigService::g_mockFsCreateDirectoriesReturn;
}

class directory_entry {
public:
    using PathType = path;
    
    directory_entry() {}
    explicit directory_entry(const path& p) : pathStr_(p.pathStr) {}
    
    PathType path() const { return PathType(pathStr_); }
    
private:
    std::string pathStr_;
};

class directory_iterator {
public:
    directory_iterator() : currentPath_("") {}
    directory_iterator(const path& p) : currentPath_(p.pathStr) {}
    
    class iterator {
    public:
        using iterator_category = std::input_iterator_tag;
        using value_type = directory_entry;
        using difference_type = std::ptrdiff_t;
        using pointer = const directory_entry*;
        using reference = const directory_entry&;
        
        iterator() : isEnd_(true) {}
        iterator(const std::string& basePath, bool end) : basePath_(basePath), entry_(path("")), isEnd_(end) {}
        
        reference operator*() const
        {
            return entry_;
        }
        pointer operator->() const
        {
            return &entry_;
        }
        
        iterator& operator++()
        {
            isEnd_ = true;
            return *this;
        }

        iterator operator++(int)
        {
            iterator tmp = *this;
            ++(*this);
            return tmp;
        }
        
        bool operator==(const iterator& other) const { return isEnd_ == other.isEnd_; }
        bool operator!=(const iterator& other) const { return !(*this == other); }
        
    private:
        std::string basePath_;
        directory_entry entry_;
        bool isEnd_;
    };
    
    iterator begin() { return iterator(currentPath_, false); }
    iterator end() { return iterator(currentPath_, true); }
    
private:
    std::string currentPath_;
};

inline bool remove(const path& p)
{
    (void)p;
    return true;
}

}
}

namespace OHOS {
namespace CompConfigService {

class VersionUtilsMock {
public:
    static constexpr size_t VERSION_STRING_MIN_NUM = 2;
    static constexpr int32_t VERSION_LEN = 4;
    static constexpr int32_t DEC = 10;
    static const std::string DEFAULT_VERSION;

    static constexpr const char *ROM_JSON_PREFIX = "/system/etc/multDeviceCenter/";
    static constexpr const char *CLOUD_JSON_PREFIX =
        "/data/service/el1/public/update/param_service/install/system/etc/multDeviceCenter/";
    static constexpr const char *SAVED_PREFIX =
        "/data/service/el1/public/multidevicecompatibility/compatibility_config_center/";

    static constexpr const char *VERSION_FILENAME = "version.txt";
    static constexpr const char *CONFIG_META_FILENAME = "config_meta.json";
    static constexpr const char *FOLD_STATUS_FILENAME = "fold_status.json";

    struct VersionInfo {
        std::string rawVersion;
        std::vector<std::string> versionParts;

        VersionInfo() : rawVersion(DEFAULT_VERSION), versionParts(VERSION_LEN, "0") {}
    };

    static VersionInfo ReadVersionFromFile(const std::string &filePath)
    {
        (void)filePath;
        return VersionInfo();
    }

    static bool CompareVersions(const VersionInfo &v1, const VersionInfo &v2, bool lessThan)
    {
        (void)v1;
        (void)v2;
        (void)lessThan;
        return false;
    }

    static std::pair<FullUpdateType, std::string> GetFullUpdateInfo()
    {
        return {g_mockUpdateType, g_mockJsonPath};
    }

    static bool CopyVersionAndConfigMetaToTargetDir(const bool isRomUpdate,
        const std::vector<std::string> &configSourceFiles)
    {
        (void)isRomUpdate;
        (void)configSourceFiles;
        return g_mockCopyVersionAndConfigMetaResult;
    }

    static bool CopyFile(const std::string &srcFile)
    {
        (void)srcFile;
        return g_mockCopyFileReturn;
    }
};

}
}

#endif

#endif
