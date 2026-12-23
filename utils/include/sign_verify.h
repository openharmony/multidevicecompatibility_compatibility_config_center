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

#ifndef COMPCONFIG_SIGN_VERIFY_H
#define COMPCONFIG_SIGN_VERIFY_H

#include <cstdint>
#include <functional>
#include <string>
#include <utility>

struct EAL_PkeyCtx;

namespace OHOS {
namespace CompConfigCommon {

class SignVerify {
public:
    SignVerify() = delete;
    SignVerify(const SignVerify&) = delete;
    SignVerify(SignVerify&&) = delete;

    static constexpr const char *CERT_SIGN_FILE = "CERT.ENC";
    static constexpr const char *CERT_SF_FILE = "CERT.SF";
    static constexpr const char *MANIFEST_FILE = "MANIFEST.MF";
    static constexpr const char *VERSION_FILE = "version.txt";

    static constexpr const char *DEFAULT_PUB_KEY_PATH =
        "/system/etc/multDeviceCenter/hwkey_param_upgrade_v1.pem";

    static void CalcBase64(uint8_t *input, uint32_t inputLen, std::string &encodedStr);
    static int ForEachFileSegment(const std::string &fpath, std::function<void(char *, size_t)> executor);
    static std::pair<int, std::string> CalcFileSha256Digest(const std::string &fpath);
    static bool VerifyRsa(EAL_PkeyCtx *pubKey, const std::string &digest, const std::string &sign);

    // Verify `digestPath` with the SHA256withRSAANDMGF1 signature in `signPath`.
    static bool VerifyFileSign(const std::string &signPath, const std::string &digestPath);

    // Verify CERT.ENC over CERT.SF, then verify the MANIFEST.MF digest recorded in CERT.SF.
    static bool VerifyCertSfFile();

    // Verify one file's SHA-256 digest against MANIFEST.MF.
    static bool VerifyParamFile(const std::string &filePathStr);

    // Verify only version.txt of the fixed cloud package, through the full trust chain
    // CERT.ENC -> CERT.SF -> MANIFEST.MF -> version.txt.
    // Returns true when there is no cloud package, so callers can treat it as "no cloud version".
    static bool VerifyVersionFile();

    // Verify the whole fixed cloud package: CERT.SF, MANIFEST.MF and every listed file.
    // Returns false if any signature/digest/path check fails.
    static bool VerifyCloudPackage();
};

} // namespace CompConfigCommon
} // namespace OHOS

#endif // COMPCONFIG_SIGN_VERIFY_H
