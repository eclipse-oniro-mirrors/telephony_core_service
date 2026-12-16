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
#include "napi_emc_rescue_callback_manager.h"

#include "core_service_client.h"
#include "napi_util.h"
#include "singleton.h"
#include "telephony_errors.h"
#include "telephony_log_wrapper.h"

#include <securec.h>

namespace OHOS {
namespace Telephony {
constexpr int NET_INFO_DATAIL = 0;
constexpr int NET_SIGNAL_LEVEL = 1;

int32_t NapiEmcRescueCallbackManager::RegisterEmcRescueNetInfoCallback(EmcRescueNetCallback &stateCallback)
{
    stateCallback.emcRescueCallback = new NapiEmcRescueNetInfoCallback();
    if (stateCallback.emcRescueCallback == nullptr) {
        TELEPHONY_LOGE("Creat EmcRescueCallback failed");
        return TELEPHONY_ERR_REGISTER_CALLBACK_FAIL;
    }
    if (stateCallback.type == NET_INFO_DATAIL) {
        emcRescueNetCallback_ = stateCallback;
    } else if (stateCallback.type == NET_SIGNAL_LEVEL) {
        emcRescueSignalLevelback_ = stateCallback;
    }
    int32_t ret = DelayedRefSingleton<CoreServiceClient>::GetInstance().RegisterEmcRescueNetInfoCallback(
        stateCallback.type, stateCallback.emcRescueCallback);
    if (ret == TELEPHONY_SUCCESS) {
        TELEPHONY_LOGI("RegisterEmcRescueNetInfoCallback successfully");
    } else {
        if (stateCallback.emcRescueCallback != nullptr) {
            stateCallback.emcRescueCallback = nullptr;
        }
        TELEPHONY_LOGE("RegisterEmcRescueNetInfoCallback failed,ret %{public}d", ret);
    }
    return ret;
}

int32_t NapiEmcRescueCallbackManager::UnRegisterEmcRescueNetInfoCallback(napi_env env, int32_t type)
{
    int32_t ret = TELEPHONY_SUCCESS;
    ret = DelayedRefSingleton<CoreServiceClient>::GetInstance().UnRegisterEmcRescueNetInfoCallback(type);
    if (type == NET_INFO_DATAIL) {
        (void)memset_s(&emcRescueNetCallback_, sizeof(EmcRescueNetCallback), 0, sizeof(EmcRescueNetCallback));
    } else if (type == NET_SIGNAL_LEVEL) {
        (void)memset_s(&emcRescueSignalLevelback_, sizeof(EmcRescueNetCallback), 0, sizeof(EmcRescueNetCallback));
    }
    TELEPHONY_LOGI("UnRegisterEmcRescueNetInfoCallback successfully");
    return ret;
}

int32_t NapiEmcRescueCallbackManager::ReportEmcRescueNetInfo(int32_t status, int32_t networkId, int32_t remoteId)
{
    TELEPHONY_LOGI("NapiEmcRescueCallbackManager::ReportEmcRescueNetInfo");
    if (emcRescueNetCallback_.thisVar == nullptr) {
        TELEPHONY_LOGE("emcRescueNetInfoCallback_ is null!");
        return TELEPHONY_ERROR;
    }
    auto netInfoWorker = std::make_shared<EmcRescueNetInfoWorker>();
    netInfoWorker->status = status;
    netInfoWorker->networkId = networkId;
    netInfoWorker->remoteId = remoteId;
    netInfoWorker->callback = emcRescueNetCallback_;

    auto task = [netInfoWorker]() {
        int32_t ret = ReportEmcRescueNetInfoTask(netInfoWorker);
        if (ret != TELEPHONY_SUCCESS) {
            TELEPHONY_LOGE("ReportEmcRescueNetInfo failed, result: %{public}d", ret);
            return;
        }
        TELEPHONY_LOGI("ReportEmcRescueNetInfo successfully");
    };
    int32_t resultCode = napi_send_event(emcRescueNetCallback_.env, task, napi_eprio_immediate);
    if (resultCode != TELEPHONY_SUCCESS) {
        TELEPHONY_LOGE("ReportEmcRescueNetInfo failed, result: %{public}d", resultCode);
        return TELEPHONY_ERROR;
    }
    return TELEPHONY_SUCCESS;
}

int32_t NapiEmcRescueCallbackManager::ReportEmcRescueSignalLevel(int32_t signalLevel)
{
    TELEPHONY_LOGI("NapiEmcRescueCallbackManager::ReportEmcRescueSignalLevel");
    if (emcRescueSignalLevelback_.thisVar == nullptr) {
        TELEPHONY_LOGE("emcRescueSignalLevelback_ is null!");
        return TELEPHONY_ERROR;
    }
    auto signalLevelWorker = std::make_shared<EmcRescueSignalLevelWorker>();
    signalLevelWorker->signalLevel = signalLevel;
    signalLevelWorker->callback = emcRescueSignalLevelback_;

    auto task = [signalLevelWorker]() {
        int32_t ret = ReportEmcRescueSignalLevelTask(signalLevelWorker);
        if (ret != TELEPHONY_SUCCESS) {
            TELEPHONY_LOGE("ReportEmcRescueSignalLevelTask failed, result: %{public}d", ret);
            return;
        }
        TELEPHONY_LOGI("ReportEmcRescueSignalLevel successfully");
    };
    int32_t resultCode = napi_send_event(emcRescueSignalLevelback_.env, task, napi_eprio_immediate);
    if (resultCode != TELEPHONY_SUCCESS) {
        TELEPHONY_LOGE("ReportEmcRescueSignalLevel failed, result: %{public}d", resultCode);
        return TELEPHONY_ERROR;
    }
    return TELEPHONY_SUCCESS;
}

int32_t NapiEmcRescueCallbackManager::ReportEmcRescueNetInfoTask(
    std::shared_ptr<EmcRescueNetInfoWorker> netInfoWorker)
{
    napi_env env = netInfoWorker->callback.env;
    napi_handle_scope scope = nullptr;
    napi_open_handle_scope(env, &scope);
    if (scope == nullptr) {
        TELEPHONY_LOGE("scope is nullptr");
        napi_close_handle_scope(env, scope);
        return TELEPHONY_ERROR;
    }
    napi_value callbackValues[CALLBACK_VALUES_SIZE] = { 0 };
    napi_create_object(env, &callbackValues[0]);
    NapiUtil::SetPropertyInt32(env, callbackValues[0], "status", netInfoWorker->status);
    NapiUtil::SetPropertyInt32(env, callbackValues[0], "domainId", netInfoWorker->networkId);
    NapiUtil::SetPropertyInt32(env, callbackValues[0], "managerL2Id", netInfoWorker->remoteId);
    napi_value thisVar = nullptr;
    napi_get_reference_value(env, netInfoWorker->callback.thisVar, &thisVar);
    napi_value callbackFunc = nullptr;
    napi_get_reference_value(env, netInfoWorker->callback.callbackRef, &callbackFunc);
    if (callbackFunc == nullptr) {
        TELEPHONY_LOGE("callbackFunc is nullptr!");
        napi_close_handle_scope(env, scope);
        return TELEPHONY_ERROR;
    }
    napi_value callbackResult = nullptr;
    napi_status ret =
        napi_call_function(env, thisVar, callbackFunc, std::size(callbackValues), callbackValues, &callbackResult);
    if (ret != napi_status::napi_ok) {
        TELEPHONY_LOGE("napi_call_function failed!");
        napi_close_handle_scope(env, scope);
        return TELEPHONY_ERROR;
    }
    napi_close_handle_scope(env, scope);
    return TELEPHONY_SUCCESS;
}

int32_t NapiEmcRescueCallbackManager::ReportEmcRescueSignalLevelTask(
    std::shared_ptr<EmcRescueSignalLevelWorker> signalLevelWorker)
{
    napi_env env = signalLevelWorker->callback.env;
    napi_handle_scope scope = nullptr;
    napi_open_handle_scope(env, &scope);
    if (scope == nullptr) {
        TELEPHONY_LOGE("scope is nullptr");
        napi_close_handle_scope(env, scope);
        return TELEPHONY_ERROR;
    }
    napi_value callbackValues[CALLBACK_VALUES_SIZE] = { 0 };
    napi_create_object(env, &callbackValues[0]);
    NapiUtil::SetPropertyInt32(env, callbackValues[0], "signalLevel", signalLevelWorker->signalLevel);
    napi_value thisVar = nullptr;
    napi_get_reference_value(env, signalLevelWorker->callback.thisVar, &thisVar);
    napi_value callbackFunc = nullptr;
    napi_get_reference_value(env, signalLevelWorker->callback.callbackRef, &callbackFunc);
    if (callbackFunc == nullptr) {
        TELEPHONY_LOGE("callbackFunc is nullptr!");
        napi_close_handle_scope(env, scope);
        return TELEPHONY_ERROR;
    }
    napi_value callbackResult = nullptr;
    napi_status ret =
        napi_call_function(env, thisVar, callbackFunc, std::size(callbackValues), callbackValues, &callbackResult);
    if (ret != napi_status::napi_ok) {
        TELEPHONY_LOGE("napi_call_function failed!");
        napi_close_handle_scope(env, scope);
        return TELEPHONY_ERROR;
    }
    napi_close_handle_scope(env, scope);
    return TELEPHONY_SUCCESS;
}
} // namespace Telephony
} // namespace OHOS