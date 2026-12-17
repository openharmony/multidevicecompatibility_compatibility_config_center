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

#include <openssl/bio.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/rsa.h>
#include <openssl/sha.h>

#include "log_util.h"
#include "version_utils.h"

namespace OHOS {
namespace CompConfigCommon {

namespace {

constexpr const char *MANIFEST_NAME_PREFIX = "Name: ";
constexpr size_t MIN_KEY_VALUE_PARTS = 2;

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
    std::ifstream file(path, std::ios::binary);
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

    BIO *bio = BIO_new_file(pubKeyPath.c_str(), "r");
    if (bio == nullptr) {
        MDC_LOGE("SignVerify: failed to open pub key %{public}s", pubKeyPath.c_str());
        return false;
    }
    RSA *pubKey = nullptr;
    if (PEM_read_bio_RSA_PUBKEY(bio, &pubKey, nullptr, nullptr) == nullptr) {
        MDC_LOGE("SignVerify: get pubKey failed");
        BIO_free(bio);
        RSA_free(pubKey);
        return false;
    }

    bool verify = false;
    if (pubKey != nullptr && !signStr.empty() && !digestStr.empty()) {
        verify = SignVerify::VerifyRsa(pubKey, digestStr, signStr);
    } else {
        MDC_LOGE("SignVerify: pubKey == nullptr || signStr.empty() || digestStr.empty()");
    }
    BIO_free(bio);
    RSA_free(pubKey);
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
    if (err != 0) {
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
    if (err != 0) {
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
        "config_meta.json",
        "fold_status.json",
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
    size_t expectedLength = 4 * ((inputLen + 2) / 3); // 4 3 is Fixed algorithm
    encodedStr.resize(expectedLength);
    int lengthTemp = EVP_EncodeBlock(reinterpret_cast<uint8_t *>(&encodedStr[0]), input, inputLen);
    if (lengthTemp < 0) {
        encodedStr.clear();
        return;
    }
    encodedStr.resize(static_cast<size_t>(lengthTemp));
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
    auto res = std::make_unique<unsigned char[]>(SHA256_DIGEST_LENGTH);
    SHA256_CTX ctx;
    SHA256_Init(&ctx);
    auto sha256Update = [ctx = &ctx](char *buf, size_t len) { SHA256_Update(ctx, buf, len); };
    int err = ForEachFileSegment(fpath, sha256Update);
    SHA256_Final(res.get(), &ctx);
    if (err) {
        return {err, ""};
    }
    std::string dist;
    CalcBase64(res.get(), SHA256_DIGEST_LENGTH, dist);
    return {err, dist};
}

bool SignVerify::VerifyRsa(RSA *pubKey, const std::string &digest, const std::string &sign)
{
    if (pubKey == nullptr) {
        return false;
    }
    EVP_PKEY *evpKey = EVP_PKEY_new();
    if (evpKey == nullptr) {
        MDC_LOGE("SignVerify: evpKey is nullptr");
        return false;
    }
    if (EVP_PKEY_set1_RSA(evpKey, pubKey) != 1) {
        MDC_LOGE("SignVerify: EVP_PKEY_set1_RSA failed");
        EVP_PKEY_free(evpKey);
        return false;
    }
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    if (ctx == nullptr) {
        MDC_LOGE("SignVerify: ctx is nullptr");
        EVP_PKEY_free(evpKey);
        return false;
    }

    EVP_PKEY_CTX *pctx = nullptr;
    if (EVP_DigestVerifyInit(ctx, &pctx, EVP_sha256(), nullptr, evpKey) != 1) {
        MDC_LOGE("SignVerify: EVP_DigestVerifyInit failed");
        EVP_MD_CTX_free(ctx);
        EVP_PKEY_free(evpKey);
        return false;
    }
    // Signing algorithm is SHA256withRSAANDMGF1: RSA-PSS + MGF1-SHA256.
    if (EVP_PKEY_CTX_set_rsa_padding(pctx, RSA_PKCS1_PSS_PADDING) != 1 ||
        EVP_PKEY_CTX_set_rsa_pss_saltlen(pctx, -1) != 1 ||
        EVP_PKEY_CTX_set_rsa_mgf1_md(pctx, EVP_sha256()) != 1) {
        MDC_LOGE("SignVerify: PSS parameter setup failed");
        EVP_MD_CTX_free(ctx);
        EVP_PKEY_free(evpKey);
        return false;
    }

    bool verify = (EVP_DigestVerifyUpdate(ctx, digest.c_str(), digest.size()) == 1) &&
        (EVP_DigestVerifyFinal(ctx, reinterpret_cast<const unsigned char *>(sign.c_str()), sign.size()) == 1);
    if (!verify) {
        MDC_LOGE("SignVerify: RSA-PSS verify failed");
    }
    EVP_MD_CTX_free(ctx);
    EVP_PKEY_free(evpKey);
    return verify;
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
