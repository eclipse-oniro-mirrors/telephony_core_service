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

#ifndef NAPI_EMC_RESCUE_CALLBACK_MANAGER_H
#define NAPI_EMC_RESCUE_CALLBACK_MANAGER_H

#include <uv.h>

#include "napi_radio.h"

namespace OHOS {
namespace Telephony {
class NapiEmcRescueCallbackManager {
public:
    int32_t RegisterEmcRescueNetInfoCallback(EmcRescueNetCallback &stateCallback);
    int32_t UnRegisterEmcRescueNetInfoCallback(napi_env env, int32_t type);
    int32_t ReportEmcRescueNetInfo(int32_t status, int32_t networkId, int32_t remoteId);
    int32_t ReportEmcRescueSignalLevel(int32_t signalLevel);

private:
    static int32_t ReportEmcRescueNetInfoTask(std::shared_ptr<EmcRescueNetInfoWorker> netInfoWorker);
    static int32_t ReportEmcRescueSignalLevelTask(std::shared_ptr<EmcRescueSignalLevelWorker> signalLevelWorker);

    EmcRescueNetCallback emcRescueNetCallback_;
    EmcRescueNetCallback emcRescueSignalLevelback_;
};
} // namespace Telephony
} // namespace OHOS
#endif // NAPI_EMC_RESCUE_CALLBACK_MANAGER_H