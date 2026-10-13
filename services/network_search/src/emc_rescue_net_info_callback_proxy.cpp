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

#include "emc_rescue_net_info_callback_proxy.h"

#include "telephony_errors.h"
#include "telephony_log_wrapper.h"
namespace OHOS {
namespace Telephony {

EmcRescueNetInfoCallbackProxy::EmcRescueNetInfoCallbackProxy(const sptr<IRemoteObject> &impl)
    : IRemoteProxy<EmcRescueNetInfoCallback>(impl)
{}

int32_t EmcRescueNetInfoCallbackProxy::OnEmcRescueNetInfoChanged(
    int32_t status, int32_t networkId, int32_t remoteId)
{
    MessageParcel data;
    MessageOption option;
    MessageParcel replyParcel;
    sptr<IRemoteObject> remote = Remote();
    if (remote == nullptr) {
        TELEPHONY_LOGE("remote is nullptr!");
        return TELEPHONY_ERR_IPC_CONNECT_STUB_FAIL;
    }
    if (!data.WriteInterfaceTOken(EmcRescueNetInfoCallbackProxy::GetDescriptor())) {
        TELEPHONY_LOGE("write interface token failed");
        return TELEPHONY_ERR_WRITE_DESCRIPTOR_TOKEN_FAIL;
    }
    data.WriteInt32(status);
    data.WriteInt32(networkId);
    data.WriteInt32(remoteId);
    return remote->SendRequest(0, data, replyParcel, option);

}

int32_t EmcRescueNetInfoCallbackProxy::OnEmcRescueSignalLevelChanged(int32_t signalLevel)
{
    MessageParcel data;
    MessageOption option;
    MessageParcel replyParcel;
    sptr<IRemoteObject> remote = Remote();
    if (remote == nullptr) {
        TELEPHONY_LOGE("remote is nullptr!");
        return TELEPHONY_ERR_IPC_CONNECT_STUB_FAIL;
    }
    if (!data.WriteInterfaceTOken(EmcRescueNetInfoCallbackProxy::GetDescriptor())) {
        TELEPHONY_LOGE("write interface token failed");
        return TELEPHONY_ERR_WRITE_DESCRIPTOR_TOKEN_FAIL;
    }
    data.WriteInt32(signalLevel);
    return remote->SendRequest(1, data, replyParcel, option);

}
} // namespace Telephony
} // namespace OHOS