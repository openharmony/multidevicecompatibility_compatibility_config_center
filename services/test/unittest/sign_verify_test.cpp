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

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "bsl_params.h"
#include "bsl_types.h"
#include "crypt_eal_codecs.h"
#include "crypt_eal_init.h"
#include "crypt_eal_pkey.h"
#include "crypt_errno.h"
#include "crypt_params_key.h"

#include "sign_verify.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::CompConfigCommon;

namespace OHOS {
namespace CompConfigCommon {
bool VerifyFileSignForTest(const std::string &pubKeyPath, const std::string &signPath,
    const std::string &digestPath);
bool VerifyCertSfFileForTest(const std::string &pubKeyPath, const std::string &certFile,
    const std::string &verifyFile, const std::string &manifestFile);
bool VerifyParamFileForTest(const std::string &cfgDirPath, const std::string &filePathStr);
bool VerifyVersionFileForTest(const std::string &packageDir, const std::string &pubKeyPath);
bool VerifyCloudPackageForTest(const std::string &packageDir, const std::string &pubKeyPath);
} // namespace CompConfigCommon
} // namespace OHOS

namespace {

const std::string TEST_DIR = "/data/local/tmp/sign_verify_test/";
const std::string PUB_KEY_PATH = TEST_DIR + "compconfig_pub.pem";
constexpr int TEST_RSA_KEY_BITS = 2048;

bool WriteTextFile(const std::string &path, const std::string &content)
{
    std::ofstream ofs(path, std::ios::binary);
    if (!ofs) {
        return false;
    }
    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    return ofs.good();
}

bool WriteBinaryFile(const std::string &path, const std::vector<unsigned char> &content)
{
    std::ofstream ofs(path, std::ios::binary);
    if (!ofs) {
        return false;
    }
    ofs.write(reinterpret_cast<const char *>(content.data()), static_cast<std::streamsize>(content.size()));
    return ofs.good();
}

bool ReadTextFile(const std::string &path, std::string &content)
{
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) {
        return false;
    }
    content.assign(std::istreambuf_iterator<char>(ifs), std::istreambuf_iterator<char>());
    return true;
}

void EnsureHitlsInit()
{
    static const bool inited = []() {
        return CRYPT_EAL_Init(CRYPT_EAL_INIT_ALL) == CRYPT_SUCCESS;
    }();
    (void)inited;
}

CRYPT_EAL_PkeyCtx *GenerateRsaKey()
{
    EnsureHitlsInit();
    CRYPT_EAL_PkeyCtx *pkey = CRYPT_EAL_PkeyNewCtx(CRYPT_PKEY_RSA);
    if (pkey == nullptr) {
        return nullptr;
    }
    uint8_t pubExp[] = {0x01, 0x00, 0x01};
    CRYPT_EAL_PkeyPara para = {};
    para.id = CRYPT_PKEY_RSA;
    para.para.rsaPara.e = pubExp;
    para.para.rsaPara.eLen = sizeof(pubExp);
    para.para.rsaPara.bits = TEST_RSA_KEY_BITS;
    if (CRYPT_EAL_PkeySetPara(pkey, &para) != CRYPT_SUCCESS || CRYPT_EAL_PkeyGen(pkey) != CRYPT_SUCCESS) {
        CRYPT_EAL_PkeyFreeCtx(pkey);
        return nullptr;
    }
    return pkey;
}

bool WritePublicKey(const std::string &path, CRYPT_EAL_PkeyCtx *pkey)
{
    return CRYPT_EAL_EncodeFileKey(pkey, nullptr, BSL_FORMAT_PEM, CRYPT_PUBKEY_SUBKEY,
        path.c_str()) == CRYPT_SUCCESS;
}

bool SignFile(const std::string &dataPath, const std::string &signPath, CRYPT_EAL_PkeyCtx *pkey)
{
    std::string data;
    if (!ReadTextFile(dataPath, data)) {
        return false;
    }
    // SHA256withRSAANDMGF1: RSA-PSS + MGF1-SHA256, salt length = digest length.
    int32_t mdId = CRYPT_MD_SHA256;
    int32_t saltLen = CRYPT_RSA_SALTLEN_TYPE_HASHLEN;
    BSL_Param pssParam[4] = {
        {CRYPT_PARAM_RSA_MD_ID, BSL_PARAM_TYPE_INT32, &mdId, sizeof(mdId), 0},
        {CRYPT_PARAM_RSA_MGF1_ID, BSL_PARAM_TYPE_INT32, &mdId, sizeof(mdId), 0},
        {CRYPT_PARAM_RSA_SALTLEN, BSL_PARAM_TYPE_INT32, &saltLen, sizeof(saltLen), 0},
        BSL_PARAM_END};
    if (CRYPT_EAL_PkeyCtrl(pkey, CRYPT_CTRL_SET_RSA_EMSA_PSS, pssParam, 0) != CRYPT_SUCCESS) {
        return false;
    }
    uint32_t sigLen = CRYPT_EAL_PkeyGetSignLen(pkey);
    if (sigLen == 0) {
        return false;
    }
    std::vector<unsigned char> signature(sigLen);
    if (CRYPT_EAL_PkeySign(pkey, CRYPT_MD_SHA256, reinterpret_cast<const uint8_t *>(data.data()),
        static_cast<uint32_t>(data.size()), signature.data(), &sigLen) != CRYPT_SUCCESS) {
        return false;
    }
    signature.resize(sigLen);
    return WriteBinaryFile(signPath, signature);
}

bool BuildManifest(const std::vector<std::string> &files, std::string &manifest)
{
    manifest.clear();
    for (const auto &file : files) {
        auto [ret, digest] = SignVerify::CalcFileSha256Digest(TEST_DIR + file);
        if (ret != 0 || digest.empty()) {
            return false;
        }
        manifest += "Name: " + file + "\n";
        manifest += "SHA-256-Digest: " + digest + "\n\n";
    }
    return true;
}

// Build MANIFEST.MF/CERT.SF/CERT.ENC from a caller-supplied manifest body.
// Used to craft manifests that are not simply "digest of every test file",
// e.g. manifests carrying an illegal path entry.
bool BuildPackageFromManifest(const std::string &manifest, CRYPT_EAL_PkeyCtx *pkey)
{
    if (!WriteTextFile(TEST_DIR + SignVerify::MANIFEST_FILE, manifest)) {
        return false;
    }
    auto [ret, manifestDigest] = SignVerify::CalcFileSha256Digest(TEST_DIR + SignVerify::MANIFEST_FILE);
    if (ret != 0 || manifestDigest.empty()) {
        return false;
    }
    std::string certSf = "SHA-256-Digest-Manifest: " + manifestDigest + "\n";
    if (!WriteTextFile(TEST_DIR + SignVerify::CERT_SF_FILE, certSf)) {
        return false;
    }
    return SignFile(TEST_DIR + SignVerify::CERT_SF_FILE, TEST_DIR + SignVerify::CERT_SIGN_FILE, pkey);
}

bool BuildPackage(const std::vector<std::string> &files, CRYPT_EAL_PkeyCtx *pkey)
{
    std::string manifest;
    if (!BuildManifest(files, manifest)) {
        return false;
    }
    return BuildPackageFromManifest(manifest, pkey);
}

class SignVerifyTest : public testing::Test {
public:
    static void SetUpTestCase()
    {
        std::filesystem::remove_all(TEST_DIR);
        std::filesystem::create_directories(TEST_DIR);
    }

    static void TearDownTestCase()
    {
        std::filesystem::remove_all(TEST_DIR);
    }

    void SetUp() override
    {
        std::filesystem::remove_all(TEST_DIR);
        std::filesystem::create_directories(TEST_DIR);
        WriteTextFile(TEST_DIR + "version.txt", "version=1.0.0.1\n");
        WriteTextFile(TEST_DIR + "config_meta.json", "{\"configs\":[]}\n");
        WriteTextFile(TEST_DIR + "fold_status.json", "{\"foldStatus\":\"unfold\"}\n");
        WriteTextFile(TEST_DIR + "config.json", "{\"key\":\"value\"}\n");
    }

    void TearDown() override
    {
        std::filesystem::remove_all(TEST_DIR);
    }
};

/**
 * @tc.name: SignVerifyTest_VerifyCloudPackage_Success
 * @tc.desc: A correctly signed package passes verification.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyCloudPackage_Success, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt", "config_meta.json", "fold_status.json", "config.json"}, pkey));

    EXPECT_TRUE(VerifyCloudPackageForTest(TEST_DIR, PUB_KEY_PATH));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyCloudPackage_TamperedFile_Fail
 * @tc.desc: Modifying a config file after signing makes verification fail.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyCloudPackage_TamperedFile_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt", "config_meta.json", "fold_status.json", "config.json"}, pkey));

    WriteTextFile(TEST_DIR + "config.json", "{\"key\":\"tampered\"}\n");
    EXPECT_FALSE(VerifyCloudPackageForTest(TEST_DIR, PUB_KEY_PATH));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyCloudPackage_BadSignature_Fail
 * @tc.desc: A corrupted signature fails verification.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyCloudPackage_BadSignature_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt", "config_meta.json", "fold_status.json", "config.json"}, pkey));

    std::vector<unsigned char> signature(256, 0x5A);
    ASSERT_TRUE(WriteBinaryFile(TEST_DIR + SignVerify::CERT_SIGN_FILE, signature));
    EXPECT_FALSE(VerifyCloudPackageForTest(TEST_DIR, PUB_KEY_PATH));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyCloudPackage_MissingRequiredFile_Fail
 * @tc.desc: A package missing a required file fails verification.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyCloudPackage_MissingRequiredFile_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt", "config_meta.json", "config.json"}, pkey));

    EXPECT_FALSE(VerifyCloudPackageForTest(TEST_DIR, PUB_KEY_PATH));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_CalcFileSha256Digest_Success
 * @tc.desc: Digest of an existing file is computed and stays deterministic across calls.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_CalcFileSha256Digest_Success, TestSize.Level1)
{
    auto first = SignVerify::CalcFileSha256Digest(TEST_DIR + "version.txt");
    EXPECT_EQ(first.first, 0);
    EXPECT_FALSE(first.second.empty());

    auto second = SignVerify::CalcFileSha256Digest(TEST_DIR + "version.txt");
    EXPECT_EQ(second.first, 0);
    EXPECT_EQ(first.second, second.second);
}

/**
 * @tc.name: SignVerifyTest_CalcFileSha256Digest_FileNotExist
 * @tc.desc: A missing file returns an error code and an empty digest.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_CalcFileSha256Digest_FileNotExist, TestSize.Level1)
{
    auto result = SignVerify::CalcFileSha256Digest(TEST_DIR + "missing.txt");
    EXPECT_TRUE(result.second.empty());
}

/**
 * @tc.name: SignVerifyTest_VerifyFileSign_Success
 * @tc.desc: A genuine RSA(SHA-256) signature over the data verifies successfully.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyFileSign_Success, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(SignFile(TEST_DIR + "version.txt", TEST_DIR + "version.sig", pkey));

    EXPECT_TRUE(VerifyFileSignForTest(PUB_KEY_PATH, TEST_DIR + "version.sig", TEST_DIR + "version.txt"));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyFileSign_BadSignature_Fail
 * @tc.desc: A corrupted signature fails verification.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyFileSign_BadSignature_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(SignFile(TEST_DIR + "version.txt", TEST_DIR + "version.sig", pkey));
    ASSERT_TRUE(WriteBinaryFile(TEST_DIR + "version.sig", std::vector<unsigned char>(256, 0x5A)));

    EXPECT_FALSE(VerifyFileSignForTest(PUB_KEY_PATH, TEST_DIR + "version.sig", TEST_DIR + "version.txt"));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyFileSign_MissingSignatureFile_Fail
 * @tc.desc: A missing signature file fails verification.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyFileSign_MissingSignatureFile_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));

    EXPECT_FALSE(VerifyFileSignForTest(PUB_KEY_PATH, TEST_DIR + "absent.sig", TEST_DIR + "version.txt"));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyFileSign_MissingDataFile_Fail
 * @tc.desc: A missing data file fails verification even when the signature exists.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyFileSign_MissingDataFile_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(SignFile(TEST_DIR + "version.txt", TEST_DIR + "version.sig", pkey));
    std::filesystem::remove(TEST_DIR + "version.txt");

    EXPECT_FALSE(VerifyFileSignForTest(PUB_KEY_PATH, TEST_DIR + "version.sig", TEST_DIR + "version.txt"));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyFileSign_InvalidPublicKey_Fail
 * @tc.desc: An unparsable PEM public key fails verification.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyFileSign_InvalidPublicKey_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(SignFile(TEST_DIR + "version.txt", TEST_DIR + "version.sig", pkey));
    ASSERT_TRUE(WriteTextFile(TEST_DIR + "bad.pem", "not a pem key"));

    EXPECT_FALSE(VerifyFileSignForTest(TEST_DIR + "bad.pem", TEST_DIR + "version.sig",
        TEST_DIR + "version.txt"));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyCertSfFile_Success
 * @tc.desc: A correctly signed CERT.SF whose manifest digest matches MANIFEST.MF passes.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyCertSfFile_Success, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt", "config_meta.json", "fold_status.json"}, pkey));

    EXPECT_TRUE(VerifyCertSfFileForTest(PUB_KEY_PATH, TEST_DIR + SignVerify::CERT_SIGN_FILE,
        TEST_DIR + SignVerify::CERT_SF_FILE, TEST_DIR + SignVerify::MANIFEST_FILE));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyCertSfFile_BadSignature_Fail
 * @tc.desc: A corrupted CERT.ENC fails the CERT.SF signature check.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyCertSfFile_BadSignature_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt", "config_meta.json", "fold_status.json"}, pkey));
    ASSERT_TRUE(WriteBinaryFile(TEST_DIR + SignVerify::CERT_SIGN_FILE, std::vector<unsigned char>(256, 0x5A)));

    EXPECT_FALSE(VerifyCertSfFileForTest(PUB_KEY_PATH, TEST_DIR + SignVerify::CERT_SIGN_FILE,
        TEST_DIR + SignVerify::CERT_SF_FILE, TEST_DIR + SignVerify::MANIFEST_FILE));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyCertSfFile_MissingManifestDigestHeader_Fail
 * @tc.desc: A validly signed CERT.SF without the manifest digest header fails.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyCertSfFile_MissingManifestDigestHeader_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt", "config_meta.json", "fold_status.json"}, pkey));
    // Re-sign a CERT.SF that has no "SHA-256-Digest-Manifest" header.
    ASSERT_TRUE(WriteTextFile(TEST_DIR + SignVerify::CERT_SF_FILE, "No-Digest: x\n"));
    ASSERT_TRUE(SignFile(TEST_DIR + SignVerify::CERT_SF_FILE, TEST_DIR + SignVerify::CERT_SIGN_FILE, pkey));

    EXPECT_FALSE(VerifyCertSfFileForTest(PUB_KEY_PATH, TEST_DIR + SignVerify::CERT_SIGN_FILE,
        TEST_DIR + SignVerify::CERT_SF_FILE, TEST_DIR + SignVerify::MANIFEST_FILE));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyCertSfFile_ManifestDigestMismatch_Fail
 * @tc.desc: Modifying MANIFEST.MF after CERT.SF was signed breaks the recorded digest.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyCertSfFile_ManifestDigestMismatch_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt", "config_meta.json", "fold_status.json"}, pkey));
    ASSERT_TRUE(WriteTextFile(TEST_DIR + SignVerify::MANIFEST_FILE, "Name: version.txt\nSHA-256-Digest: forged\n\n"));

    EXPECT_FALSE(VerifyCertSfFileForTest(PUB_KEY_PATH, TEST_DIR + SignVerify::CERT_SIGN_FILE,
        TEST_DIR + SignVerify::CERT_SF_FILE, TEST_DIR + SignVerify::MANIFEST_FILE));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyParamFile_Success
 * @tc.desc: A file whose digest matches MANIFEST.MF passes verification.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyParamFile_Success, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(BuildPackage({"version.txt"}, pkey));

    EXPECT_TRUE(VerifyParamFileForTest(TEST_DIR, "version.txt"));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyParamFile_NotInManifest_Fail
 * @tc.desc: A file not listed in MANIFEST.MF fails verification.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyParamFile_NotInManifest_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(BuildPackage({"version.txt"}, pkey));

    EXPECT_FALSE(VerifyParamFileForTest(TEST_DIR, "config.json"));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyParamFile_Tampered_Fail
 * @tc.desc: A file modified after signing fails the digest check.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyParamFile_Tampered_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(BuildPackage({"version.txt"}, pkey));
    ASSERT_TRUE(WriteTextFile(TEST_DIR + "version.txt", "version=9.9.9.9\n"));

    EXPECT_FALSE(VerifyParamFileForTest(TEST_DIR, "version.txt"));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyParamFile_MissingManifest_Fail
 * @tc.desc: Missing MANIFEST.MF fails verification.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyParamFile_MissingManifest_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(BuildPackage({"version.txt"}, pkey));
    std::filesystem::remove(TEST_DIR + SignVerify::MANIFEST_FILE);

    EXPECT_FALSE(VerifyParamFileForTest(TEST_DIR, "version.txt"));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyVersionFile_NoVersionFile_ReturnsTrue
 * @tc.desc: Without a cloud version.txt the check is skipped and returns true (no cloud version).
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyVersionFile_NoVersionFile_ReturnsTrue, TestSize.Level1)
{
    std::filesystem::remove(TEST_DIR + "version.txt");

    EXPECT_TRUE(VerifyVersionFileForTest(TEST_DIR, PUB_KEY_PATH));
}

/**
 * @tc.name: SignVerifyTest_VerifyVersionFile_Success
 * @tc.desc: A validly signed version.txt passes the full trust chain check.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyVersionFile_Success, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt"}, pkey));

    EXPECT_TRUE(VerifyVersionFileForTest(TEST_DIR, PUB_KEY_PATH));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyVersionFile_TamperedVersion_Fail
 * @tc.desc: A tampered version.txt fails the digest check.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyVersionFile_TamperedVersion_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt"}, pkey));
    ASSERT_TRUE(WriteTextFile(TEST_DIR + "version.txt", "version=2.0.0.0\n"));

    EXPECT_FALSE(VerifyVersionFileForTest(TEST_DIR, PUB_KEY_PATH));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyVersionFile_BadSignature_Fail
 * @tc.desc: A corrupted CERT.ENC fails the version.txt trust chain check.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyVersionFile_BadSignature_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt"}, pkey));
    ASSERT_TRUE(WriteBinaryFile(TEST_DIR + SignVerify::CERT_SIGN_FILE, std::vector<unsigned char>(256, 0x5A)));

    EXPECT_FALSE(VerifyVersionFileForTest(TEST_DIR, PUB_KEY_PATH));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyVersionFile_EmptyArgs_Fail
 * @tc.desc: Empty package dir or empty pub key path fails immediately.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyVersionFile_EmptyArgs_Fail, TestSize.Level1)
{
    EXPECT_FALSE(VerifyVersionFileForTest("", PUB_KEY_PATH));
    EXPECT_FALSE(VerifyVersionFileForTest(TEST_DIR, ""));
}

/**
 * @tc.name: SignVerifyTest_VerifyCloudPackage_TamperedVersionFile_Fail
 * @tc.desc: A tampered required version.txt fails full package verification.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyCloudPackage_TamperedVersionFile_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt", "config_meta.json", "fold_status.json"}, pkey));
    ASSERT_TRUE(WriteTextFile(TEST_DIR + "version.txt", "version=2.0.0.0\n"));

    EXPECT_FALSE(VerifyCloudPackageForTest(TEST_DIR, PUB_KEY_PATH));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyCloudPackage_TamperedConfigMeta_Fail
 * @tc.desc: A tampered required config_meta.json fails full package verification.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyCloudPackage_TamperedConfigMeta_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt", "config_meta.json", "fold_status.json"}, pkey));
    ASSERT_TRUE(WriteTextFile(TEST_DIR + "config_meta.json", "{\"configs\":[{\"x\":1}]}\n"));

    EXPECT_FALSE(VerifyCloudPackageForTest(TEST_DIR, PUB_KEY_PATH));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyCloudPackage_TamperedFoldStatus_Fail
 * @tc.desc: A tampered required fold_status.json fails full package verification.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyCloudPackage_TamperedFoldStatus_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt", "config_meta.json", "fold_status.json"}, pkey));
    ASSERT_TRUE(WriteTextFile(TEST_DIR + "fold_status.json", "{\"foldStatus\":\"fold\"}\n"));

    EXPECT_FALSE(VerifyCloudPackageForTest(TEST_DIR, PUB_KEY_PATH));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyCloudPackage_MissingManifest_Fail
 * @tc.desc: Missing MANIFEST.MF fails full package verification.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyCloudPackage_MissingManifest_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt", "config_meta.json", "fold_status.json"}, pkey));
    std::filesystem::remove(TEST_DIR + SignVerify::MANIFEST_FILE);

    EXPECT_FALSE(VerifyCloudPackageForTest(TEST_DIR, PUB_KEY_PATH));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyCloudPackage_PathTraversalEntry_Fail
 * @tc.desc: A manifest entry that escapes the package dir ("../evil") is rejected.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyCloudPackage_PathTraversalEntry_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    std::string manifest;
    ASSERT_TRUE(BuildManifest({"version.txt", "config_meta.json", "fold_status.json"}, manifest));
    manifest += "Name: ../evil\nSHA-256-Digest: forged\n\n";
    ASSERT_TRUE(BuildPackageFromManifest(manifest, pkey));

    EXPECT_FALSE(VerifyCloudPackageForTest(TEST_DIR, PUB_KEY_PATH));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyCloudPackage_EmptyArgs_Fail
 * @tc.desc: Empty package dir or empty pub key path fails immediately.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyCloudPackage_EmptyArgs_Fail, TestSize.Level1)
{
    EXPECT_FALSE(VerifyCloudPackageForTest("", PUB_KEY_PATH));
    EXPECT_FALSE(VerifyCloudPackageForTest(TEST_DIR, ""));
}

/**
 * @tc.name: SignVerifyTest_VerifyFileSign_PubKeyMissing_Fail
 * @tc.desc: A missing public key path is rejected by the existence pre-check.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyFileSign_PubKeyMissing_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(SignFile(TEST_DIR + "version.txt", TEST_DIR + "version.sig", pkey));

    EXPECT_FALSE(VerifyFileSignForTest(TEST_DIR + "absent.pem", TEST_DIR + "version.sig",
        TEST_DIR + "version.txt"));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyFileSign_EmptySignFile_Fail
 * @tc.desc: An empty signature file leaves signStr empty and skips the RSA verify step.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyFileSign_EmptySignFile_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(WriteTextFile(TEST_DIR + "empty.sig", ""));

    EXPECT_FALSE(VerifyFileSignForTest(PUB_KEY_PATH, TEST_DIR + "empty.sig", TEST_DIR + "version.txt"));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyFileSign_EmptyDigestFile_Fail
 * @tc.desc: An empty digest file leaves digestStr empty and skips the RSA verify step.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyFileSign_EmptyDigestFile_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(SignFile(TEST_DIR + "version.txt", TEST_DIR + "version.sig", pkey));
    ASSERT_TRUE(WriteTextFile(TEST_DIR + "empty.digest", ""));

    EXPECT_FALSE(VerifyFileSignForTest(PUB_KEY_PATH, TEST_DIR + "version.sig",
        TEST_DIR + "empty.digest"));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyVersionFile_MissingCertSf_Fail
 * @tc.desc: A version.txt without CERT.SF is rejected by the realpath check.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyVersionFile_MissingCertSf_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt"}, pkey));
    std::filesystem::remove(TEST_DIR + SignVerify::CERT_SF_FILE);

    EXPECT_FALSE(VerifyVersionFileForTest(TEST_DIR, PUB_KEY_PATH));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyVersionFile_NoTrailingSlash_Success
 * @tc.desc: A package dir without a trailing slash is normalized before use.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyVersionFile_NoTrailingSlash_Success, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt"}, pkey));
    std::string dirNoSlash = TEST_DIR;
    ASSERT_FALSE(dirNoSlash.empty());
    dirNoSlash.pop_back();

    EXPECT_TRUE(VerifyVersionFileForTest(dirNoSlash, PUB_KEY_PATH));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyCertSfFile_NoColonLine_Fail
 * @tc.desc: A validly signed CERT.SF whose first line has no ':' is rejected.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyCertSfFile_NoColonLine_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(WritePublicKey(PUB_KEY_PATH, pkey));
    ASSERT_TRUE(BuildPackage({"version.txt"}, pkey));
    ASSERT_TRUE(WriteTextFile(TEST_DIR + SignVerify::CERT_SF_FILE, "NoColonContent\n"));
    ASSERT_TRUE(SignFile(TEST_DIR + SignVerify::CERT_SF_FILE, TEST_DIR + SignVerify::CERT_SIGN_FILE, pkey));

    EXPECT_FALSE(VerifyCertSfFileForTest(PUB_KEY_PATH, TEST_DIR + SignVerify::CERT_SIGN_FILE,
        TEST_DIR + SignVerify::CERT_SF_FILE, TEST_DIR + SignVerify::MANIFEST_FILE));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_VerifyParamFile_InvalidManifestDigestLine_Fail
 * @tc.desc: A manifest entry whose digest line has no ':' is rejected.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyParamFile_InvalidManifestDigestLine_Fail, TestSize.Level1)
{
    CRYPT_EAL_PkeyCtx *pkey = GenerateRsaKey();
    ASSERT_NE(pkey, nullptr);
    ASSERT_TRUE(BuildPackage({"version.txt"}, pkey));
    ASSERT_TRUE(WriteTextFile(TEST_DIR + SignVerify::MANIFEST_FILE,
        "Name: version.txt\nNoColonDigest\n\n"));

    EXPECT_FALSE(VerifyParamFileForTest(TEST_DIR, "version.txt"));
    CRYPT_EAL_PkeyFreeCtx(pkey);
}

/**
 * @tc.name: SignVerifyTest_CalcFileSha256Digest_EmptyFile
 * @tc.desc: An empty file produces a valid SHA-256 digest (no data segment executed).
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_CalcFileSha256Digest_EmptyFile, TestSize.Level1)
{
    ASSERT_TRUE(WriteTextFile(TEST_DIR + "empty.txt", ""));

    auto result = SignVerify::CalcFileSha256Digest(TEST_DIR + "empty.txt");
    EXPECT_EQ(result.first, 0);
    EXPECT_FALSE(result.second.empty());
}

/**
 * @tc.name: SignVerifyTest_CalcFileSha256Digest_MultiPageFile
 * @tc.desc: A file larger than one page exercises the multi-segment read loop.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_CalcFileSha256Digest_MultiPageFile, TestSize.Level1)
{
    const size_t dataSize = 3 * 4096 + 17;
    ASSERT_TRUE(WriteTextFile(TEST_DIR + "large.txt", std::string(dataSize, 'a')));

    auto result = SignVerify::CalcFileSha256Digest(TEST_DIR + "large.txt");
    EXPECT_EQ(result.first, 0);
    EXPECT_FALSE(result.second.empty());
}

/**
 * @tc.name: SignVerifyTest_VerifyParamFile_EmptyDir_Fail
 * @tc.desc: An empty config dir is normalized to the empty string and fails path resolution.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyParamFile_EmptyDir_Fail, TestSize.Level1)
{
    EXPECT_FALSE(VerifyParamFileForTest("", "version.txt"));
}

/**
 * @tc.name: SignVerifyTest_CalcFileSha256Digest_DirectoryPath
 * @tc.desc: A directory path opens but fails on read, exercising the ferror branch.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_CalcFileSha256Digest_DirectoryPath, TestSize.Level1)
{
    auto result = SignVerify::CalcFileSha256Digest(TEST_DIR);
    EXPECT_NE(result.first, 0);
    EXPECT_TRUE(result.second.empty());
}

/**
 * @tc.name: SignVerifyTest_VerifyRsa_NullKey_Fail
 * @tc.desc: A null RSA key is rejected before any OpenSSL operation.
 * @tc.type: FUNC
 */
HWTEST_F(SignVerifyTest, SignVerifyTest_VerifyRsa_NullKey_Fail, TestSize.Level1)
{
    EXPECT_FALSE(SignVerify::VerifyRsa(nullptr, "digest", "signature"));
}

} // namespace
