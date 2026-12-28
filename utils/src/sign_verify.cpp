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

#include "sign_verify.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <sstream>
#include <vector>

#include <unistd.h>

#include "bsl_base64.h"
#include "bsl_errno.h"
#include "bsl_params.h"
#include "bsl_types.h"
#include "crypt_eal_codecs.h"
#include "crypt_eal_init.h"
#include "crypt_eal_md.h"
#include "crypt_eal_pkey.h"
#include "crypt_errno.h"
#include "crypt_params_key.h"

#include "log_util.h"
#include "version_utils.h"

namespace OHOS {
namespace CompConfigCommon {

namespace {

constexpr const char *MANIFEST_NAME_PREFIX = "Name: ";
constexpr size_t MIN_KEY_VALUE_PARTS = 2;
constexpr int FILE_SEGMENT_SUCCESS = 0;
constexpr int DIGEST_CALC_SUCCESS = 0;

// openHiTLS global initialization is idempotent and thread-safe.
void EnsureHitlsInit()
{
    static const bool inited = []() {
        int32_t ret = CRYPT_EAL_Init(CRYPT_EAL_INIT_ALL);
        if (ret != CRYPT_SUCCESS) {
            MDC_LOGE("SignVerify: CRYPT_EAL_Init failed, ret=%{public}d", ret);
        }
        return ret == CRYPT_SUCCESS;
    }();
    (void)inited;
}

void TrimString(std::string &inputStr)
{
    inputStr.erase(inputStr.begin(),
        std::find_if(inputStr.begin(), inputStr.end(), [](unsigned char ch) { return !std::isspace(ch); }));
    inputStr.erase(
        std::find_if(inputStr.rbegin(), inputStr.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(),
        inputStr.end());
}

std::vector<std::string> SplitStringWithPattern(const std::string &str, const char pattern)
{
    std::vector<std::string> result;
    std::istringstream ss(str);
    std::string item;
    while (std::getline(ss, item, pattern)) {
        result.emplace_back(item);
    }
    return result;
}

bool CheckPathExist(const std::string &path)
{
    return access(path.c_str(), F_OK) == 0;
}

bool ReadFileToString(const std::string &path, std::string &content)
{
    char resolved[PATH_MAX] = {0};
    if (realpath(path.c_str(), resolved) == nullptr) {
        return false;
    }
    std::ifstream file(resolved, std::ios::binary);
    if (!file.good()) {
        return false;
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    content = ss.str();
    return true;
}

std::vector<std::string> ParseManifestNames(const std::string &manifest)
{
    std::vector<std::string> names;
    std::istringstream stream(manifest);
    std::string line;
    while (std::getline(stream, line)) {
        TrimString(line);
        if (line.rfind(MANIFEST_NAME_PREFIX, 0) != 0) {
            continue;
        }
        std::string name = line.substr(std::strlen(MANIFEST_NAME_PREFIX));
        TrimString(name);
        if (name.empty()) {
            MDC_LOGE("SignVerify: invalid manifest entry");
            return {};
        }
        names.push_back(name);
    }
    return names;
}

std::string NormalizeDir(const std::string &dir)
{
    if (!dir.empty() && dir.back() != '/') {
        return dir + '/';
    }
    return dir;
}

bool VerifyFileSignImpl(const std::string &signPath, const std::string &digestPath,
    const std::string &pubKeyPath = SignVerify::DEFAULT_PUB_KEY_PATH)
{
    if (!(CheckPathExist(pubKeyPath) && CheckPathExist(signPath) && CheckPathExist(digestPath))) {
        MDC_LOGE("SignVerify: file not exist");
        return false;
    }

    std::string signStr;
    std::string digestStr;
    if (!ReadFileToString(signPath, signStr) || !ReadFileToString(digestPath, digestStr)) {
        MDC_LOGE("SignVerify: read sign or digest file failed");
        return false;
    }

    EnsureHitlsInit();
    CRYPT_EAL_PkeyCtx *pubKey = nullptr;
    // The key file is SPKI PEM ("-----BEGIN PUBLIC KEY-----"), matching the former PEM_read_bio_RSA_PUBKEY.
    int32_t ret = CRYPT_EAL_DecodeFileKey(BSL_FORMAT_PEM, CRYPT_PUBKEY_SUBKEY, pubKeyPath.c_str(),
        nullptr, 0, &pubKey);
    if (ret != CRYPT_SUCCESS || pubKey == nullptr) {
        MDC_LOGE("SignVerify: get pubKey failed, ret=%{public}d", ret);
        if (pubKey != nullptr) {
            CRYPT_EAL_PkeyFreeCtx(pubKey);
        }
        return false;
    }

    bool verify = false;
    if (!signStr.empty() && !digestStr.empty()) {
        verify = SignVerify::VerifyRsa(pubKey, digestStr, signStr);
    } else {
        MDC_LOGE("SignVerify: signStr.empty() || digestStr.empty()");
    }
    CRYPT_EAL_PkeyFreeCtx(pubKey);
    return verify;
}

bool VerifyCertSfFileImpl(const std::string &certFile, const std::string &verifyFile,
    const std::string &manifestFile, const std::string &pubKeyPath = SignVerify::DEFAULT_PUB_KEY_PATH)
{
    char canonicalPath[PATH_MAX] = {0x00};
    if (realpath(verifyFile.c_str(), canonicalPath) == nullptr) {
        MDC_LOGE("SignVerify: CERT.SF path is irregular %{public}s", verifyFile.c_str());
        return false;
    }
    if (!VerifyFileSignImpl(certFile, canonicalPath, pubKeyPath)) {
        MDC_LOGE("SignVerify: CERT.SF signature verification failed");
        return false;
    }

    std::ifstream file(canonicalPath);
    if (!file.good()) {
        MDC_LOGE("SignVerify: CERT.SF is not good %{public}s", verifyFile.c_str());
        return false;
    }
    std::string line;
    std::getline(file, line);
    file.close();

    auto parts = SplitStringWithPattern(line, ':');
    if (parts.size() < MIN_KEY_VALUE_PARTS) {
        MDC_LOGE("SignVerify: invalid CERT.SF content");
        return false;
    }
    std::string sha256Digest = parts[1];
    TrimString(sha256Digest);

    auto [err, manifestDigest] = SignVerify::CalcFileSha256Digest(manifestFile);
    if (err != DIGEST_CALC_SUCCESS) {
        MDC_LOGE("SignVerify: calc MANIFEST.MF digest failed, err=%{public}d", err);
        return false;
    }
    if (sha256Digest != manifestDigest) {
        MDC_LOGE("SignVerify: MANIFEST.MF digest mismatch");
        return false;
    }
    return true;
}

bool VerifyFileDigestInManifest(const std::string &manifestPath, const std::string &absFilePath,
    const std::string &filePathStr);

bool VerifyParamFileImpl(const std::string &cfgDirPath, const std::string &filePathStr)
{
    std::string cfgDir = NormalizeDir(cfgDirPath);

    char resolvedParamBuf[PATH_MAX] = {0x00};
    if (realpath((cfgDir + filePathStr).c_str(), resolvedParamBuf) == nullptr) {
        MDC_LOGE("SignVerify: param file path is irregular %{public}s", filePathStr.c_str());
        return false;
    }
    std::string absFilePath(resolvedParamBuf);

    std::string manifestFile = cfgDir + SignVerify::MANIFEST_FILE;
    char resolvedManifestBuf[PATH_MAX] = {0x00};
    if (realpath(manifestFile.c_str(), resolvedManifestBuf) == nullptr) {
        MDC_LOGE("SignVerify: MANIFEST.MF path is irregular %{public}s", manifestFile.c_str());
        return false;
    }
    std::string absManifestPath(resolvedManifestBuf);

    std::ifstream paramFile(absFilePath);
    if (!paramFile.good()) {
        MDC_LOGE("SignVerify: param file is not good %{public}s", absFilePath.c_str());
        return false;
    }

    return VerifyFileDigestInManifest(absManifestPath, absFilePath, filePathStr);
}

bool VerifyFileDigestInManifest(const std::string &manifestPath, const std::string &absFilePath,
    const std::string &filePathStr)
{
    std::ifstream file(manifestPath);
    if (!file.good()) {
        MDC_LOGE("SignVerify: MANIFEST.MF is not good %{public}s", manifestPath.c_str());
        return false;
    }

    std::string line;
    std::string sha256Digest;
    while (std::getline(file, line)) {
        if (line.find(MANIFEST_NAME_PREFIX + filePathStr) == std::string::npos) {
            continue;
        }
        std::string nextLine;
        std::getline(file, nextLine);
        auto parts = SplitStringWithPattern(nextLine, ':');
        if (parts.size() < MIN_KEY_VALUE_PARTS) {
            MDC_LOGE("SignVerify: invalid manifest digest line for %{public}s", filePathStr.c_str());
            return false;
        }
        sha256Digest = parts[1];
        TrimString(sha256Digest);
        break;
    }
    if (sha256Digest.empty()) {
        MDC_LOGE("SignVerify: no manifest digest for %{public}s", filePathStr.c_str());
        return false;
    }

    auto [err, digest] = SignVerify::CalcFileSha256Digest(absFilePath);
    if (err != DIGEST_CALC_SUCCESS) {
        MDC_LOGE("SignVerify: calc digest failed for %{public}s, err=%{public}d", absFilePath.c_str(), err);
        return false;
    }
    if (sha256Digest != digest) {
        MDC_LOGE("SignVerify: digest mismatch for %{public}s", filePathStr.c_str());
        return false;
    }
    return true;
}

bool VerifyVersionFileImpl(const std::string &packageDir,
    const std::string &pubKeyPath = SignVerify::DEFAULT_PUB_KEY_PATH)
{
    if (packageDir.empty() || pubKeyPath.empty()) {
        return false;
    }
    std::string dir = NormalizeDir(packageDir);
    // No cloud package at all: treat it as "no cloud version", not a verification failure.
    if (!CheckPathExist(dir + SignVerify::VERSION_FILE)) {
        MDC_LOGI("SignVerify: no cloud version.txt, skip verification");
        return true;
    }

    if (!VerifyCertSfFileImpl(dir + SignVerify::CERT_SIGN_FILE,
        dir + SignVerify::CERT_SF_FILE, dir + SignVerify::MANIFEST_FILE, pubKeyPath)) {
        MDC_LOGE("SignVerify: cloud version.txt trust chain verification failed");
        return false;
    }
    return VerifyParamFileImpl(dir, SignVerify::VERSION_FILE);
}

bool VerifyCloudPackageImpl(const std::string &packageDir,
    const std::string &pubKeyPath = SignVerify::DEFAULT_PUB_KEY_PATH)
{
    if (packageDir.empty() || pubKeyPath.empty()) {
        return false;
    }
    std::string dir = NormalizeDir(packageDir);
    if (!VerifyCertSfFileImpl(dir + SignVerify::CERT_SIGN_FILE,
        dir + SignVerify::CERT_SF_FILE, dir + SignVerify::MANIFEST_FILE, pubKeyPath)) {
        return false;
    }

    // Files that the service will read/copy must be listed and verified.
    const std::vector<std::string> requiredFiles = {
        SignVerify::VERSION_FILE,
        ::VersionUtils::CONFIG_META_FILENAME,
        ::VersionUtils::FOLD_STATUS_FILENAME,
    };
    for (const auto &name : requiredFiles) {
        if (!VerifyParamFileImpl(dir, name)) {
            MDC_LOGE("SignVerify: required file verification failed %{public}s", name.c_str());
            return false;
        }
    }

    // Verify every entry listed in MANIFEST.MF, including config source files.
    std::string manifest;
    if (!ReadFileToString(dir + SignVerify::MANIFEST_FILE, manifest)) {
        return false;
    }
    std::vector<std::string> names = ParseManifestNames(manifest);
    if (names.empty()) {
        MDC_LOGE("SignVerify: empty manifest");
        return false;
    }
    for (const auto &name : names) {
        if (!VerifyParamFileImpl(dir, name)) {
            MDC_LOGE("SignVerify: manifest entry verification failed %{public}s", name.c_str());
            return false;
        }
    }
    MDC_LOGI("SignVerify: cloud package verified, %{public}zu files", names.size());
    return true;
}

} // namespace

void SignVerify::CalcBase64(uint8_t *input, uint32_t inputLen, std::string &encodedStr)
{
    size_t expectedLength = 4 * ((static_cast<size_t>(inputLen) + 2) / 3); // 4 3 is Fixed algorithm
    // BSL_BASE64_Encode requires space for the trailing '\0'.
    encodedStr.resize(expectedLength + 1);
    uint32_t actualLength = static_cast<uint32_t>(expectedLength + 1);
    int32_t ret = BSL_BASE64_Encode(input, inputLen, &encodedStr[0], &actualLength);
    if (ret != BSL_SUCCESS) {
        MDC_LOGE("SignVerify: BSL_BASE64_Encode failed, ret=%{public}d", ret);
        encodedStr.clear();
        return;
    }
    encodedStr.resize(actualLength);
}

int SignVerify::ForEachFileSegment(const std::string &fpath, std::function<void(char *, size_t)> executor)
{
    char canonicalPath[PATH_MAX] = {0x00};
    if (realpath(fpath.c_str(), canonicalPath) == nullptr) {
        MDC_LOGE("SignVerify: filepath is irregular %{public}s", fpath.c_str());
        return errno;
    }
    std::unique_ptr<FILE, decltype(&fclose)> filp = { fopen(canonicalPath, "r"), fclose };
    if (filp == nullptr) {
        return errno;
    }
    const size_t pageSize { getpagesize() };
    auto buf = std::make_unique<char[]>(pageSize);
    size_t actLen;
    do {
        actLen = fread(buf.get(), 1, pageSize, filp.get());
        if (actLen > 0) {
            executor(buf.get(), actLen);
        }
    } while (actLen == pageSize);

    return ferror(filp.get()) ? errno : 0;
}

std::pair<int, std::string> SignVerify::CalcFileSha256Digest(const std::string &fpath)
{
    EnsureHitlsInit();
    const uint32_t digestLen = CRYPT_EAL_MdGetDigestSize(CRYPT_MD_SHA256);
    auto res = std::make_unique<unsigned char[]>(digestLen);
    CRYPT_EAL_MdCtx *ctx = CRYPT_EAL_MdNewCtx(CRYPT_MD_SHA256);
    if (ctx == nullptr) {
        MDC_LOGE("SignVerify: CRYPT_EAL_MdNewCtx failed");
        return {-1, ""};
    }
    // digestRet carries the first failure along the digest chain; 0 means "no error so far".
    // Stage 1: initialize the MD context, digestRet is a CRYPT error code.
    int32_t digestRet = CRYPT_EAL_MdInit(ctx);
    // MdUpdate runs inside the file-read callback, so its error is recorded separately.
    int32_t updateRet = CRYPT_SUCCESS;
    if (digestRet == CRYPT_SUCCESS) {
        auto sha256Update = [ctx, &updateRet](char *buf, size_t len) {
            int32_t mdUpdateRet = CRYPT_EAL_MdUpdate(ctx, reinterpret_cast<const uint8_t *>(buf),
                static_cast<uint32_t>(len));
            if (mdUpdateRet != CRYPT_SUCCESS) {
                updateRet = mdUpdateRet;
            }
        };
        // Stage 2: read the file chunk by chunk; ForEachFileSegment returns errno (0 on success).
        digestRet = ForEachFileSegment(fpath, sha256Update);
        // Reading succeeded but hashing failed: propagate the MD update error.
        if (digestRet == FILE_SEGMENT_SUCCESS && updateRet != CRYPT_SUCCESS) {
            digestRet = updateRet;
        }
    }
    // Stage 3: finalize only when all previous stages succeeded; digestRet becomes a CRYPT code again.
    if (digestRet == FILE_SEGMENT_SUCCESS) {
        uint32_t outLen = digestLen;
        digestRet = CRYPT_EAL_MdFinal(ctx, res.get(), &outLen);
    }
    CRYPT_EAL_MdFreeCtx(ctx);
    // Non-zero means one of the stages above failed; return its code to the caller.
    if (digestRet != DIGEST_CALC_SUCCESS) {
        return {digestRet, ""};
    }
    std::string dist;
    CalcBase64(res.get(), digestLen, dist);
    return {DIGEST_CALC_SUCCESS, dist};
}

bool SignVerify::VerifyRsa(EAL_PkeyCtx *pubKey, const std::string &digest, const std::string &sign)
{
    if (pubKey == nullptr) {
        return false;
    }
    auto pkey = reinterpret_cast<CRYPT_EAL_PkeyCtx *>(pubKey);

    // Signing algorithm is SHA256withRSAANDMGF1: RSA-PSS + MGF1-SHA256, salt length = digest length.
    int32_t mdId = CRYPT_MD_SHA256;
    int32_t saltLen = CRYPT_RSA_SALTLEN_TYPE_HASHLEN;
    BSL_Param pssParam[4] = {
        {CRYPT_PARAM_RSA_MD_ID, BSL_PARAM_TYPE_INT32, &mdId, sizeof(mdId), 0},
        {CRYPT_PARAM_RSA_MGF1_ID, BSL_PARAM_TYPE_INT32, &mdId, sizeof(mdId), 0},
        {CRYPT_PARAM_RSA_SALTLEN, BSL_PARAM_TYPE_INT32, &saltLen, sizeof(saltLen), 0},
        BSL_PARAM_END};
    int32_t pssCtrlRet = CRYPT_EAL_PkeyCtrl(pkey, CRYPT_CTRL_SET_RSA_EMSA_PSS, pssParam, 0);
    if (pssCtrlRet != CRYPT_SUCCESS) {
        MDC_LOGE("SignVerify: PSS parameter setup failed, ret=%{public}d", pssCtrlRet);
        return false;
    }

    int32_t verifyRet = CRYPT_EAL_PkeyVerify(pkey, CRYPT_MD_SHA256,
        reinterpret_cast<const uint8_t *>(digest.c_str()), static_cast<uint32_t>(digest.size()),
        reinterpret_cast<const uint8_t *>(sign.c_str()), static_cast<uint32_t>(sign.size()));
    if (verifyRet != CRYPT_SUCCESS) {
        MDC_LOGE("SignVerify: RSA-PSS verify failed, ret=%{public}d", verifyRet);
        return false;
    }
    return true;
}

bool SignVerify::VerifyFileSign(const std::string &signPath, const std::string &digestPath)
{
    return VerifyFileSignImpl(signPath, digestPath);
}

bool SignVerify::VerifyCertSfFile()
{
    std::string dir = NormalizeDir(::VersionUtils::CLOUD_JSON_PREFIX);
    return VerifyCertSfFileImpl(dir + CERT_SIGN_FILE, dir + CERT_SF_FILE, dir + MANIFEST_FILE);
}

bool SignVerify::VerifyParamFile(const std::string &filePathStr)
{
    return VerifyParamFileImpl(::VersionUtils::CLOUD_JSON_PREFIX, filePathStr);
}

bool SignVerify::VerifyVersionFile()
{
    return VerifyVersionFileImpl(::VersionUtils::CLOUD_JSON_PREFIX);
}

bool SignVerify::VerifyCloudPackage()
{
    return VerifyCloudPackageImpl(::VersionUtils::CLOUD_JSON_PREFIX);
}

#ifdef COMP_CONFIG_SERVICE_TEST_MOCK
bool VerifyFileSignForTest(const std::string &pubKeyPath, const std::string &signPath,
    const std::string &digestPath)
{
    return VerifyFileSignImpl(signPath, digestPath, pubKeyPath);
}

bool VerifyCertSfFileForTest(const std::string &pubKeyPath, const std::string &certFile,
    const std::string &verifyFile, const std::string &manifestFile)
{
    return VerifyCertSfFileImpl(certFile, verifyFile, manifestFile, pubKeyPath);
}

bool VerifyParamFileForTest(const std::string &cfgDirPath, const std::string &filePathStr)
{
    return VerifyParamFileImpl(cfgDirPath, filePathStr);
}

bool VerifyVersionFileForTest(const std::string &packageDir, const std::string &pubKeyPath)
{
    return VerifyVersionFileImpl(packageDir, pubKeyPath);
}

bool VerifyCloudPackageForTest(const std::string &packageDir, const std::string &pubKeyPath)
{
    return VerifyCloudPackageImpl(packageDir, pubKeyPath);
}
#endif

} // namespace CompConfigCommon
} // namespace OHOS
