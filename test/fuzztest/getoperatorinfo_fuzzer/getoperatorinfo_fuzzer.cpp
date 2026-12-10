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

#include "getoperatorinfo_fuzzer.h"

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
#include "fuzzer/FuzzedDataProvider.h"

using namespace OHOS::Telephony;
namespace OHOS {
static bool g_isInited = false;
constexpr int32_t SLOT_NUM = 2;

bool IsServiceInited()
{
    if (!g_isInited) {
        DelayedSingleton<CoreService>::GetInstance()->OnStart();
        if (DelayedSingleton<CoreService>::GetInstance()->GetServiceRunningState() ==
            static_cast<int32_t>(ServiceRunningState::STATE_RUNNING)) {
            g_isInited = true;
        }
    }
    return g_isInited;
}

void GetOperatorNumericFunc(std::shared_ptr<FuzzedDataProvider> provider)
{
    if (provider == nullptr || !IsServiceInited()) {
        return;
    }

    int32_t slotId = provider->ConsumeIntegral<int32_t>() % SLOT_NUM;
    std::u16string operatorNumeric = DelayedSingleton<CoreService>::GetInstance()->GetOperatorNumeric(slotId);
}

void GetOperatorNameFunc(std::shared_ptr<FuzzedDataProvider> provider)
{
    if (provider == nullptr || !IsServiceInited()) {
        return;
    }

    int32_t slotId = provider->ConsumeIntegral<int32_t>() % SLOT_NUM;
    std::u16string operatorName;
    DelayedSingleton<CoreService>::GetInstance()->GetOperatorName(slotId, operatorName);
}

void GetISOCountryCodeForSimFunc(std::shared_ptr<FuzzedDataProvider> provider)
{
    if (provider == nullptr || !IsServiceInited()) {
        return;
    }

    int32_t slotId = provider->ConsumeIntegral<int32_t>() % SLOT_NUM;
    std::u16string countryCode;
    DelayedSingleton<CoreService>::GetInstance()->GetISOCountryCodeForSim(slotId, countryCode);
}

void GetIsoCountryCodeForNetworkFunc(std::shared_ptr<FuzzedDataProvider> provider)
{
    if (provider == nullptr || !IsServiceInited()) {
        return;
    }

    int32_t slotId = provider->ConsumeIntegral<int32_t>() % SLOT_NUM;
    std::u16string countryCode;
    DelayedSingleton<CoreService>::GetInstance()->GetIsoCountryCodeForNetwork(slotId, countryCode);
}

void GetSimGid1Func(std::shared_ptr<FuzzedDataProvider> provider)
{
    if (provider == nullptr || !IsServiceInited()) {
        return;
    }

    int32_t slotId = provider->ConsumeIntegral<int32_t>() % SLOT_NUM;
    std::u16string gid1;
    DelayedSingleton<CoreService>::GetInstance()->GetSimGid1(slotId, gid1);
}

void GetSimGid2Func(std::shared_ptr<FuzzedDataProvider> provider)
{
    if (provider == nullptr || !IsServiceInited()) {
        return;
    }

    int32_t slotId = provider->ConsumeIntegral<int32_t>() % SLOT_NUM;
    DelayedSingleton<CoreService>::GetInstance()->GetSimGid2(slotId);
}

void GetOperatorInfoFuzzTest(const uint8_t *data, size_t size)
{
    if (data == nullptr || size == 0) {
        return;
    }

    std::shared_ptr<FuzzedDataProvider> provider = std::make_shared<FuzzedDataProvider>(data, size);
    GetOperatorNumericFunc(provider);
    GetOperatorNameFunc(provider);
    GetISOCountryCodeForSimFunc(provider);
    GetIsoCountryCodeForNetworkFunc(provider);
    GetSimGid1Func(provider);
    GetSimGid2Func(provider);
}

void DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    if (data == nullptr || size == 0) {
        return;
    }

    GetOperatorInfoFuzzTest(data, size);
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
