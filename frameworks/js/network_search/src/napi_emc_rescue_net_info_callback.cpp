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

#include "napi_emc_rescue_net_info_callback.h"

#include "napi_emc_rescue_callback_manager.h"
#include "singleton.h"
#include "telephony_errors.h"
#include "telephony_log_wrapper.h"

namespace OHOS {
namespace Telephony {
int32_t NapiEmcRescueNetInfoCallback::OnEmcRescueNetInfoChanged(int32_t status,
    int32_t networkId, int32_t remoteId)
{
    int32_t ret = DelayedSingleton<NapiEmcRescueCallbackManager>::GetInstance()->
            ReportEmcRescueNetInfo(status, networkId, remoteId);
        TELEPHONY_LOGI("OnEmcRescueNetInfoChanged result:%{public}d", ret);
    return ret;
}

int32_t NapiEmcRescueNetInfoCallback::OnEmcRescueSignalLevelChanged(int32_t signalLevel)
{
    int32_t ret = DelayedSingleton<NapiEmcRescueCallbackManager>::GetInstance()->
            ReportEmcRescueSignalLevel(signalLevel);
        TELEPHONY_LOGI("OnEmcRescueSignalLevelChanged result:%{public}d", ret);
    return ret;
}
} // namespace Telephony
} // namespace OHOS