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

#include "emc_rescue_net_info_callback_stub.h"

#include "telephony_log_wrapper.h"
#include "telephony_errors.h"

namespace OHOS {
namespace Telephony {
constexpr int REPORT_NET_INFO = 0;
constexpr int REPORT_SIGNAL_LEVEL_INFO = 1;

int32_t EmcRescueNetInfoCallbackStub::OnRemoteRequest(
    uint32_t code, MessageParcel &data, MessageParcel &reply, MessageOption &option)
{
    if (data.ReadInterfaceToken() != GetDescriptor()) {
        TELEPHONY_LOGE("descriptor checked fail");
        return TELEPHONY_ERR_DESCRIPTOR_MISMATCH;
    }
    int32_t ret = -1;
    if (code == REPORT_NET_INFO) {
        int32_t status = data.ReadInt32();
        int32_t networkId = data.ReadInt32();
        int32_t remoteId = data.ReadInt32();
        ret = OnEmcRescueNetInfoChanged(status, networkId, remoteId);
    } else if (code == REPORT_SIGNAL_LEVEL_INFO) {
        int32_t signalLevel = data.ReadInt32();
        ret = OnEmcRescueSignalLevelChanged(signalLevel);
    }
    return ret;
}
} // namespace Telephony
} // namespace OHOS

