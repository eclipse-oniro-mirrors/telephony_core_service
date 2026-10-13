/*
 * Copyright (C) 2025 Huawei Device Co., Ltd.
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

#ifndef NAPI_EMC_RESCUE_NET_INFO_CALLBACK_H
#define NAPI_EMC_RESCUE_NET_INFO_CALLBACK_H

#include "emc_rescue_net_info_callback_stub.h"

namespace OHOS {
namespace Telephony {
class NapiEmcRescueNetInfoCallback : public EmcRescueNetInfoCallbackStub {
public:
    int32_t OnEmcRescueNetInfoChanged(int32_t status, int32_t networkId, int32_t remoteId) override;
    int32_t OnEmcRescueSignalLevelChanged(int32_t signalLevel) override;
};
} // namespace Telephony
} // namespace OHOS
#endif // NAPI_EMC_RESCUE_NET_INFO_CALLBACK_H