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

 #include <native_engine/native_engine.h>

 #include "napi_comp_config_read_util.h"
 #include "napi_app_space_comp_config_reader.h"
 #include "napi_system_comp_config_reader.h"

 static napi_value Init(napi_env env, napi_value exports)
 {
    OHOS::CompConfigClient::NapiSystemCompConfigReader::SystemCompConfigReaderInit(env, exports);
    OHOS::CompConfigClient::NapiAppSpaceCompConfigReader::AppSpaceCompConfigReaderInit(env, exports);
    OHOS::CompConfigClient::NapiCompConfigReadUtil::CompConfigReadUtilInit(env, exports);
    return exports;
 }
 
 static napi_module g_compConfigCenterReaderModule = {
     .nm_filename = "libcompconfigcenterreader_napi.so/compConfigCenterReader.js",
     .nm_register_func = Init,
     .nm_modname = "compConfigCenterReader",
 };
 
 extern "C" __attribute__((constructor)) void NAPI_compConfigCenterReader_AutoRegister()
 {
     napi_module_register(&g_compConfigCenterReaderModule);
 }