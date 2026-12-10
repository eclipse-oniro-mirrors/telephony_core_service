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

#include "simlock_fuzzer.h"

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

void SetLockStateFunc(std::shared_ptr<FuzzedDataProvider> provider)
{
    if (provider == nullptr || !IsServiceInited()) {
        return;
    }

    int32_t slotId = provider->ConsumeIntegral<int32_t>() % SLOT_NUM;
    LockInfo options;
    options.lockType = static_cast<LockType>(provider->ConsumeIntegral<int32_t>() % 10);
    std::u16string password = u"";
    size_t passwordLen = static_cast<size_t>(provider->ConsumeIntegral<int32_t>() % 50);
    for (size_t i = 0; i < passwordLen; i++) {
        password += u'a';
    }
    options.password = password;
    options.lockState = static_cast<LockState>(provider->ConsumeIntegral<int32_t>() % 3);
    DelayedSingleton<CoreService>::GetInstance()->SetLockState(slotId, options, nullptr);
}

void GetLockStateFunc(std::shared_ptr<FuzzedDataProvider> provider)
{
    if (provider == nullptr || !IsServiceInited()) {
        return;
    }

    int32_t slotId = provider->ConsumeIntegral<int32_t>() % SLOT_NUM;
    LockType lockType = static_cast<LockType>(provider->ConsumeIntegral<int32_t>() % 10);
    DelayedSingleton<CoreService>::GetInstance()->GetLockState(slotId, lockType, nullptr);
}

void UnlockSimLockFunc(std::shared_ptr<FuzzedDataProvider> provider)
{
    if (provider == nullptr || !IsServiceInited()) {
        return;
    }

    int32_t slotId = provider->ConsumeIntegral<int32_t>() % SLOT_NUM;
    PersoLockInfo lockInfo;
    lockInfo.lockType = static_cast<PersoLockType>(provider->ConsumeIntegral<int32_t>() % 10);
    std::u16string password = u"";
    size_t passwordLen = static_cast<size_t>(provider->ConsumeIntegral<int32_t>() % 50);
    for (size_t i = 0; i < passwordLen; i++) {
        password += u'a';
    }
    lockInfo.password = password;
    LockStatusResponse response;
    DelayedSingleton<CoreService>::GetInstance()->UnlockSimLock(slotId, lockInfo, response);
}

void SimLockFuzzTest(const uint8_t *data, size_t size)
{
    if (data == nullptr || size == 0) {
        return;
    }

    std::shared_ptr<FuzzedDataProvider> provider = std::make_shared<FuzzedDataProvider>(data, size);
    SetLockStateFunc(provider);
    GetLockStateFunc(provider);
    UnlockSimLockFunc(provider);
}

void DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    if (data == nullptr || size == 0) {
        return;
    }

    SimLockFuzzTest(data, size);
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
