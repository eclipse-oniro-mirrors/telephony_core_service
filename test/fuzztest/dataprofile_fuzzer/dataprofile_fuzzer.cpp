/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#include "dataprofile_fuzzer.h"

#include <cstddef>
#include <cstdint>
#include <thread>

#define private public
#include "addcoreservicetoken_fuzzer.h"
#include "core_service.h"
#include "napi_util.h"
#include "system_ability_definition.h"
#include "tel_event_handler.h"
#include "unistd.h"
#include "tel_ril_manager.h"
#include "tel_ril_data.h"
#include "telephony_types.h"
#include "inner_event.h"

using namespace OHOS::Telephony;
namespace OHOS {
constexpr int32_t SLOT_NUM = 2;
constexpr int32_t MAX_APN_LEN = 255;
constexpr int32_t MAX_USERNAME_LEN = 127;
constexpr int32_t MAX_PASSWORD_LEN = 127;
constexpr int32_t MAX_PROTOCOL_LEN = 32;
constexpr int32_t MAX_SNSSAI_LEN = 64;
constexpr uint32_t MAX_PROFILE_ID = 255;
constexpr uint32_t MAX_AUTH_TYPE = 3;
constexpr uint32_t MAX_SSC_MODE = 3;
constexpr uint64_t MAX_APN_TYPE_BITMAP = 0xFFFFFFFFULL;
constexpr int32_t SLEEP_TIME_SECONDS = 100000;

static int32_t GetInt(const uint8_t *data, size_t size, int index = 0)
{
    size_t typeSize = sizeof(int32_t);
    uintptr_t align = reinterpret_cast<uintptr_t>(data) % typeSize;
    const uint8_t *base = data + (align > 0 ? typeSize - align : 0);
    if (size - align < typeSize * index + (typeSize - align)) {
        return 0;
    }
    return *reinterpret_cast<const int32_t*>(base + index * typeSize);
}

void DataProfileFunc(const uint8_t *data, size_t size)
{
    int index = 0;
    auto telRilManager = std::make_shared<TelRilManager>();
    int32_t slotId = static_cast<int32_t>(*data % SLOT_NUM);
    
    // Create data profile with fuzzer data
    DataProfile dataProfile;
    dataProfile.profileId = static_cast<uint32_t>(*data % MAX_PROFILE_ID);
    size_t apnLen = size > MAX_APN_LEN ? MAX_APN_LEN : size;
    size_t protocolLen = size > MAX_PROTOCOL_LEN ? MAX_PROTOCOL_LEN : size;
    size_t userNameLen = size > MAX_USERNAME_LEN ? MAX_USERNAME_LEN : size;
    size_t passwordLen = size > MAX_PASSWORD_LEN ? MAX_PASSWORD_LEN : size;
    size_t snssaiLen = size > MAX_SNSSAI_LEN ? MAX_SNSSAI_LEN : size;
    
    dataProfile.apn = std::string(reinterpret_cast<const char *>(data), apnLen);
    dataProfile.protocol = std::string(reinterpret_cast<const char *>(data), protocolLen);
    dataProfile.roamingProtocol = std::string(reinterpret_cast<const char *>(data), protocolLen);
    dataProfile.userName = std::string(reinterpret_cast<const char *>(data), userNameLen);
    dataProfile.password = std::string(reinterpret_cast<const char *>(data), passwordLen);
    dataProfile.verType = static_cast<uint32_t>(*data % MAX_AUTH_TYPE);
    dataProfile.supportedApnTypesBitmap = static_cast<uint64_t>(*data % MAX_APN_TYPE_BITMAP);
    dataProfile.snssai = std::string(reinterpret_cast<const char *>(data), snssaiLen);
    dataProfile.sscMode = static_cast<uint32_t>(*data % MAX_SSC_MODE);

    // Test TelRilData transformations
    auto telRilData = telRilManager->GetTelRilData(slotId);
    if (telRilData != nullptr) {
        telRilData->ChangeDPToHalDataProfile(dataProfile);
        telRilData->ChangeDPToHalDataProfileWithApnTypes(dataProfile);
        telRilData->ChangeDPToHalDataProfileWithApnTypesforSlice(dataProfile);
    }
    
    // Create event pointer for API calls
    int32_t eventId = GetInt(data, size, index++);
    std::unique_ptr<uint8_t> object = std::make_unique<uint8_t>(*data);
    AppExecFwk::InnerEvent::Pointer event = AppExecFwk::InnerEvent::Get(eventId, object);
    
    // Test PDP context operations
    int32_t radioTechnology = GetInt(data, size, index++);
    bool isRoaming = static_cast<bool>(*data % 2);
    bool allowRoaming = static_cast<bool>(*data % 2);
    int32_t cid = GetInt(data, size, index++);
    int32_t reason = GetInt(data, size, index++);
    
    if (telRilData != nullptr) {
        telRilData->ActivatePdpContext(radioTechnology, dataProfile, isRoaming, allowRoaming, event);
        telRilData->DeactivatePdpContext(cid, reason, event);
        telRilData->GetPdpContextList(event);
        telRilData->SetInitApnInfo(dataProfile, event);
        telRilData->GetLinkBandwidthInfo(cid, event);
        telRilData->SetDataPermitted(GetInt(data, size, index++), event);
        telRilData->GetLinkCapability(event);
        telRilData->CleanAllConnections(event);
    }
    
    // Test network slice operations with raw data
    std::vector<uint8_t> testBuffer(data, data + size);
    if (telRilData != nullptr && !testBuffer.empty()) {
        telRilData->SendUrspDecodeResult(testBuffer, event);
        telRilData->SendUePolicySectionIdentifier(testBuffer, event);
        telRilData->SendImsRsdList(testBuffer, event);
        telRilData->GetNetworkSliceAllowedNssai(testBuffer, event);
        telRilData->GetNetworkSliceEhplmn(event);
    }
}

void DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    if (data == nullptr || size == 0) {
        return;
    }

    DataProfileFunc(data, size);
    return;
}
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    OHOS::AddCoreServiceTokenFuzzer token;
    return 0;
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    /* Run your code on data */
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}
