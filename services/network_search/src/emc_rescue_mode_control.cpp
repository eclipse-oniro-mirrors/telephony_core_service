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

#include "emc_rescue_mode_control.h"

#include "want.h"
#include "uri.h"
#include "parameters.h"
#include "common_event.h"
#include "telephony_types.h"
#include "telephony_errors.h"
#include "core_manager_inner.h"
#include "core_service_client.h"
#include "common_event_manager.h"
#include "common_event_support.h"
#include "telephony_log_wrapper.h"
#include "telephony_permission.h"
#include "network_search_manager.h"
#include "emc_rescue_mode_observer.h"
#include "accesstoken_kit.h"
#include "ipc_skeleton.h"
#include "hap_token_info.h"
#include "core_service_hisysevent.h"

#include <charconv>

namespace OHOS {
namespace Telephony {
constexpr const char *NEW_EMC_RESCUE_CALL_EVENT = "usual.event.EMC_RESCUE_RECEIVE_CALL";
constexpr const char *RESCUE_SIGNAL_DETECTED_EVENT = "usual.event.EMC_RESCUE_SIGNAL_DETECTED";
constexpr int ENABLE = 1;
constexpr int DISABLE = 0;
constexpr int CELLULAR_MODE = 0;
constexpr int EMC_RESCUE_MODE = 1;
constexpr int RSRP_CHG_REPORT_THRESH = 5;
constexpr int EMC_RESCUE_MODE_CHANGE_TIMEOUT_MS = 1000;
constexpr int START_EMC_RESCUE_TIMEOUT_MS = 3000;
constexpr int DEFAULT_SOLTID = 0;
constexpr int INIT_VALUE = -1;
constexpr int32_t RSRP_SIGNAL_THRESHOLD_3BAR[] = {-1128, -934, -740, -352};
constexpr int SIGNAL_LEVEL_NUM = 3;
constexpr int SIGNAL_LEVEL_INVALID = 0;
constexpr int SIM_SOLT1 = 0;
constexpr int SIM_SOLT2 = 1;
constexpr int INVALID_SLOTID = -1;
constexpr int DEACTIVE_SIM = 0;
constexpr int ACTIVE_SIM = 1;
constexpr int EMC_RESCUE_SIGNAL = 1;
constexpr int CELLULAR_SIGNAL = 2;
constexpr int DEFAULT_ERR_CODE = -1;
constexpr int64_t CELLULAR_DETECT_DURATION = 5;
constexpr int RIL_ADAPTER_DIED = 3;
constexpr int64_t INIT_TIME = -1;
constexpr const char *EMC_RESCUE_TYPE = "3";
constexpr const char *SATE_OFF = "0";
constexpr const char *SATE_STATE_PROP = "persist.telephony.satellite.satelliteStatus";
constexpr const int64_t RUNNING_LOCK_DEFAULT_TIMEOUT_MS = 10 * 1000;
const std::string APP_TERMINATE_CALLID = "-2";

bool EmcRescueModeControl::isInEmcRescueMode_ = false;

EmcRescueModeControl::EmcRescueModeControl() {};

EmcRescueModeControl::~EmcRescueModeControl() {};

void EmcRescueModeControl::InitEventSender(std::shared_ptr<ITelRilManager> &telRilManager,
    const std::weak_ptr<NetworkSearchManager> &networkSearchManager)
{
    networkSearchManager_ = networkSearchManager;
    eventSender_ = std::make_unique<EventSender>(telRilManager, networkSearchManager);
}

void EmcRescueModeControl::HandleEmcRescueStatusChanged(int status)
{
    std::unique_lock<ffrt::mutex> lock(enableMutex_);
    TELEPHONY_LOGI("HandleEmcRescueStatusChanged EnableEmcRescue: %{public}d, EnableSearchNet_: %{public}d",
        isEnableEmcRescue_, isEnableSearchNet_);
    if (status == ENABLE) {
        if (!isEnableEmcRescue_) {
            EnableEmcRescueMode(ENABLE);
        }
        if (isEnableEmcRescue_ && !isEnableSearchNet_) {
            EnableEmcRescueNetworkSearch(ENABLE);
        }
    } else if (status == DISABLE && isInEmcRescueMode_) {
        ConfigEmcRescueStatusDelay(false);
    } else if (status == DISABLE && !isInEmcRescueMode_) {
        DisableEmcRescueInner();
    }
}

void EmcRescueModeControl::DisableEmcRescueInner()
{
    TELEPHONY_LOGI("DisableEmcRescueInner EnableEmcRescue: %{public}d, EnableSearchNet_: %{public}d",
        isEnableEmcRescue_, isEnableSearchNet_);
    if (isEnableSearchNet_) {
        EnableEmcRescueNetworkSearch(DISABLE);
    }
    if (!isEnableSearchNet_ && isEnableEmcRescue_) {
        EnableEmcRescueMode(DISABLE);
    }
}

void EmcRescueModeControl::ConfigEmcRescueStatusDelay(bool isEnable)
{
    if (networkSearchManager_.expired()) {
        TELEPHONY_LOGE("ConfigEmcRescueStatusDelay networkSearchManager_ nullptr");
        return;
    }
    std::shared_ptr<NetworkSearchManager> manager = networkSearchManager_.lock();
    if (manager == nullptr) {
        TELEPHONY_LOGE("failed to get NetworkSearchManager");
        return;
    }
    int32_t primarySlot = CoreManagerInner::GetInstance().GetEmcRescueSlot();
    manager->ConfigEmcRescueStatusDelay(primarySlot, EMC_RESCUE_MODE_CHANGE_TIMEOUT_MS, isEnable);
}

void EmcRescueModeControl::HandleEmcRescueModeChanged(int32_t state)
{
    TELEPHONY_LOGI("HandleEmcRescueModeChanged state: %{public}d", state);
    std::unique_lock<ffrt::mutex> lock(emcRescueMutex_);
    if (state == EMC_RESCUE_MODE) {
        isInEmcRescueMode_ = true;
        ConfigRescueSignalQualityReport(ENABLE, RSRP_CHG_REPORT_THRESH);
    } else if (state == CELLULAR_MODE) {
        isInEmcRescueMode_ = false;
        RecoverSimAccountStatus();
        StopEmcRescueServiceInner();
    }
    TELEPHONY_LOGI("HandleEmcRescueModeChanged end");
    emcRescueCon_.notify_one();
}

int32_t EmcRescueModeControl::StopEmcRescueServiceInner()
{
    netStatus_ = INIT_VALUE;
    netDomainId_ = INIT_VALUE;
    managerId_ = INIT_VALUE;
    hasNoticedToApp_ = false;
    signalLevel_ = 0;
    std::string tempStatus = std::to_string(CELLULAR_MODE);
    SetParameter(TEL_EMC_RESCUE_MODE_STATUS, tempStatus.c_str());
    return TELEPHONY_SUCCESS;
}

void EmcRescueModeControl::HandleAirplaneModeChange(int32_t slotId, bool isAirplaneModeOn)
{
    TELEPHONY_LOGI("HandleAirplaneModeChange slotId %{public}d, isAirplaneModeOn %{public}d",
        slotId, isAirplaneModeOn);
    if (slotId != DEFAULT_SOLTID) {
        return;
    }
    bool needEnable = DelayedSingleton<EmcRescueModeObserver>::GetInstance()->IsEnableSearchFirstBoot();
    if (!needEnable) {
        return;
    }
    int operate = isAirplaneModeOn ? DISABLE : ENABLE;
    HandleEmcRescueStatusChanged(operate);
}

int32_t EmcRescueModeControl::EnableEmcRescueMode(int state)
{
    TELEPHONY_LOGI("EnableEmcRescueMode state %{public}d", state);
    if (eventSender_ == nullptr) {
        TELEPHONY_LOGE("eventSender_ is null");
        return TELEPHONY_ERROR;
    }
    int32_t primarySlot = CoreManagerInner::GetInstance().GetEmcRescueSlot();
    eventSender_->SendBase(primarySlot, RadioEvent::RADIO_ENABLE_HID2D, state);
    isEnableEmcRescue_ = (state == ENABLE) ? true : false;
    return TELEPHONY_SUCCESS;
}

int32_t EmcRescueModeControl::EnableEmcRescueNetworkSearch(int state)
{
    TELEPHONY_LOGI("EmcRescueModeControl  EnableEmcRescueNetworkSearch: %{public}d", state);
    if (eventSender_ == nullptr) {
        TELEPHONY_LOGE("eventSender_ is null");
        return TELEPHONY_ERROR;
    }
    int32_t primarySlot = CoreManagerInner::GetInstance().GetEmcRescueSlot();
    eventSender_->SendBase(primarySlot, RadioEvent::RADIO_SEARCH_HID2D_NET, state);
    isEnableSearchNet_ = (state == ENABLE) ? true : false;
    return TELEPHONY_SUCCESS;
}

int32_t EmcRescueModeControl::StartEmcRescueService(int64_t ueId)
{
    TELEPHONY_LOGI("StartEmcRescueService isEnableEmcRescue %{public}d, isEnableSearchNet %{public}d",
        isEnableEmcRescue_, isEnableSearchNet_);
    if (eventSender_ == nullptr) {
        TELEPHONY_LOGE("StartEmcRescueService eventSender_ is null");
        return TELEPHONY_ERROR;
    }
    EnableEmcRescueNetworkSearch(DISABLE);
    SetParameter(SATE_STATE_PROP, EMC_RESCUE_TYPE);
    DelayedSingleton<EmcRescueModeObserver>::GetInstance()->RegisterAppStateChangeCallback();
    std::unique_lock<ffrt::mutex> lock(emcRescueMutex_);
    callingPkg_ = GetCallingPkgName();
    std::string tempStatus = std::to_string(EMC_RESCUE_MODE);
    SetParameter(TEL_EMC_RESCUE_MODE_STATUS, tempStatus.c_str());
    DisableSimAccountStatus();
    int32_t primarySlot = CoreManagerInner::GetInstance().GetEmcRescueSlot();
    eventSender_->SendBase(primarySlot, RadioEvent::RADIO_START_HID2D_SERVICE, ENABLE, ueId);
    auto wait = emcRescueCon_.wait_for(lock, std::chrono::milliseconds(START_EMC_RESCUE_TIMEOUT_MS),
        [this] { return isInEmcRescueMode_ == true; });
    TELEPHONY_LOGI("StartEmcRescueService ueId: %{public}lld", static_cast<long long>(ueId));
    if (!wait) {
        CoreServiceHiSysEvent::WriteEmcRescueFaultEvent(
            EmcRescueErrorCode::EMC_RESCUE_MODE_SET_ERROR, DEFAULT_ERR_CODE);
        return TELEPHONY_ERROR;
    }
    ueId_ = ueId;
    return TELEPHONY_SUCCESS;
}

int32_t EmcRescueModeControl::StopEmcRescueService(int64_t ueId)
{
    ReleaseRunningLock();
    DelayedSingleton<EmcRescueModeObserver>::GetInstance()->UpdateEmcRescueMode(CELLULAR_MODE);
    if (isInEmcRescueMode_ == false) {
        TELEPHONY_LOGI("StopEmcRescueService fail, emcRescue service not start!");
        return TELEPHONY_ERROR;
    }
    if (eventSender_ == nullptr) {
        TELEPHONY_LOGE("StopEmcRescueService eventSender_ is null");
        return TELEPHONY_ERROR;
    }
    lastNoticeTime_ = INIT_TIME;
    SetParameter(SATE_STATE_PROP, SATE_OFF);
    std::unique_lock<ffrt::mutex> lock(emcRescueMutex_);
    callingPkg_ = "";
    DelayedSingleton<EmcRescueModeObserver>::GetInstance()->UnRegisterAppStateChangeCallback();
    int32_t primarySlot = CoreManagerInner::GetInstance().GetEmcRescueSlot();
    eventSender_->SendBase(primarySlot, RadioEvent::RADIO_START_HID2D_SERVICE, DISABLE, ueId);
    TELEPHONY_LOGI("StopEmcRescueService enter");
    auto wait = emcRescueCon_.wait_for(lock, std::chrono::milliseconds(EMC_RESCUE_MODE_CHANGE_TIMEOUT_MS),
        [this] { return isInEmcRescueMode_ == false; });
    if (!wait) {
        return TELEPHONY_ERROR;
    }
    CoreServiceHiSysEvent::WriteEmcRescueStateBehaviorEvent(
        EmcRescueStateCode::EMC_RESCUE_EXIT, hasCellSignalDetected_);
    return TELEPHONY_SUCCESS;
}

void EmcRescueModeControl::DisableSimAccountStatus()
{
    int32_t simNum = CoreManagerInner::GetInstance().GetMaxSimCount();
    int32_t tempSlotId = INVALID_SLOTID;
    int32_t ret = CoreServiceClient::GetInstance().GetPrimarySlotId(tempSlotId);
    if (ret != 0) {
        TELEPHONY_LOGE("GetPrimarySlotId fail, ret: %{public}d", ret);
    }
    priSlotId_ = tempSlotId;
    for (int32_t slotId = 0; slotId < simNum; ++slotId) {
        bool isSimActive = CoreServiceClient::GetInstance().IsSimActive(slotId);
        isOriSimActive_.push_back(isSimActive);
        if (isSimActive) {
            CoreServiceClient::GetInstance().SetActiveSimSatellite(slotId, DEACTIVE_SIM);
        }
        TELEPHONY_LOGI("GetActiveSim slot:%{public}d is %{public}d", slotId, isSimActive);
    }
}

void EmcRescueModeControl::RecoverSimAccountStatus()
{
    SetParameter(SATE_STATE_PROP, SATE_OFF);
    TELEPHONY_LOGI("RecoverSimAccountStatus priSlotId:%{public}d ", priSlotId_);
    if (priSlotId_ == INVALID_SLOTID) {
        return;
    }
    if (isOriSimActive_[priSlotId_]) {
        CoreServiceClient::GetInstance().SetActiveSimSatellite(priSlotId_, ACTIVE_SIM);
        isOriSimActive_[priSlotId_] = false;
    }
    for (size_t slotId = 0; slotId < isOriSimActive_.size(); ++slotId) {
        if (isOriSimActive_[slotId]) {
            CoreServiceClient::GetInstance().SetActiveSimSatellite(slotId, ACTIVE_SIM);
        }
    }
    isOriSimActive_.clear();
}

void EmcRescueModeControl::HandleEmcRescueAppTerminated(std::string &pkgName)
{
    std::unique_lock<ffrt::mutex> lock(emcRescueMutex_);
    if (pkgName != callingPkg_) {
        TELEPHONY_LOGE("HandleEmcRescueAppTerminated not calling pkg");
        return;
    }
    if (networkSearchManager_.expired()) {
        TELEPHONY_LOGE("HandleEmcRescueAppTerminated networkSearchManager_ nullptr");
        return;
    }
    std::shared_ptr<NetworkSearchManager> manager = networkSearchManager_.lock();
    if (manager == nullptr) {
        TELEPHONY_LOGE("failed to get NetworkSearchManager");
        return;
    }
    int32_t primarySlot = CoreManagerInner::GetInstance().GetEmcRescueSlot();
    manager->GetEmcRescueCalls(primarySlot);
    CoreServiceHiSysEvent::WriteEmcRescueFaultEvent(EmcRescueErrorCode::EMC_RESCUE_APP_CRASH_ERROR, DEFAULT_ERR_CODE);
}

void EmcRescueModeControl::HandleAppDiedhasEmcRescueCall(const CallInfoList &callInfoList)
{
    int32_t callSize = static_cast<int32_t>(callInfoList.calls.size());
    if (callInfoList.callSize != callSize) {
        TELEPHONY_LOGE("HandleAppDiedhasEmcRescueCall call size error");
        return;
    }
    if (callInfoList.callSize == 0) {
        TELEPHONY_LOGE("HandleAppDiedhasEmcRescueCall has no call");
        StopEmcRescueService(ueId_);
        HandleEmcRescueStatusChanged(ENABLE);
        ueId_ = 0;
        callingPkg_ = "";
        lastNoticeTime_ = INIT_TIME;
        return;
    }
    int32_t callState = callInfoList.calls[0].state;
    PublicEmcRescueCallStateCommonEvent(callState);
    TELEPHONY_LOGI("HandleAppDiedhasEmcRescueCall call state %{public}d", callState);
}

void EmcRescueModeControl::HandleRilAdapterDied(int32_t slotId)
{
    std::unique_lock<ffrt::mutex> lock(emcRescueMutex_);
    if (slotId != DEFAULT_SOLTID || !isEnableEmcRescue_) {
        return;
    }
    TELEPHONY_LOGI("HandleRilAdapterDied isInEmcRescueMode:%{public}d", isInEmcRescueMode_);
    DelayedSingleton<EmcRescueModeObserver>::GetInstance()->UpdateEmcRescueMode(CELLULAR_MODE);
    if (!isInEmcRescueMode_ && !hasNoticedToApp_) {
        isEnableSearchNet_ = false;
        isEnableEmcRescue_ = false;
        ConfigEmcRescueStatusDelay(true);
        return;
    }
    //In EmcRescueMode: 1-clear all status, 2-enable EmcRescue switch
    PublishSignalDetectedCommonEvent(RIL_ADAPTER_DIED);
    ReleaseRunningLock();
    lastNoticeTime_ = INIT_TIME;
    callingPkg_ = "";
    DelayedSingleton<EmcRescueModeObserver>::GetInstance()->UnRegisterAppStateChangeCallback();
    RecoverSimAccountStatus();
    StopEmcRescueServiceInner();
    isEnableSearchNet_ = false;
    isEnableEmcRescue_ = false;
    ConfigEmcRescueStatusDelay(true);
}

void EmcRescueModeControl::HandleEmcRescueNetStatusUpdate(int32_t status, int32_t networkId)
{
    TELEPHONY_LOGI("UpdateNetStatus status:%{public}d, networkId:%{public}d", status, networkId);
    std::lock_guard<ffrt::mutex> lock(mutexInner_);
    netStatus_ = status;
    netDomainId_ = networkId;
    signalStatus_ = status;
    int32_t tempSignalLevel = (status == 0) ? SIGNAL_LEVEL_INVALID : GetSignalLevel(rsrp_);
    ReportEmcRescueSignalLevel(tempSignalLevel);
    CoreServiceHiSysEvent::WriteEmcRescueStateBehaviorEvent(
        EmcRescueStateCode::EMC_RESCUE_NET_INFO_REPORT, netStatus_);
    ReportEmcRescueNetInfo();
}

void EmcRescueModeControl::HandleEmcRescueNetGroupUpdate(int32_t remoteId, int32_t localId)
{
    TELEPHONY_LOGI("UpdateNetGroup remoteId:%{public}d, localId:%{public}d", remoteId, localId);
    std::lock_guard<ffrt::mutex> lock(mutexInner_);
    managerId_ = remoteId;
    localId_ = localId;
    ReportEmcRescueNetInfo();
}

void EmcRescueModeControl::HandleEmcRescueRsrpUpdate(int32_t rsrp)
{
    TELEPHONY_LOGI("HandleEmcRescueRsrpUpdate rsrp:%{public}d", rsrp);
    std::lock_guard<ffrt::mutex> lock(mutexInner_);
    rsrp_ = rsrp;
    int32_t tempSignalLevel = GetSignalLevel(rsrp);
    if (signalLevel_ != tempSignalLevel) {
        ReportEmcRescueSignalLevel(tempSignalLevel);
    }
}

int32_t EmcRescueModeControl::GetSignalLevel(int32_t rsrp)
{
    int32_t level = SIGNAL_LEVEL_INVALID;
    if (signalStatus_ == 0) {
        return level;
    }
    for (int32_t i = SIGNAL_LEVEL_NUM - 1; i >= 0; --i) {
        if (rsrp >= RSRP_SIGNAL_THRESHOLD_3BAR[i]) {
            level = i + 1;
            break;
        }
    }
    return level;
}

void EmcRescueModeControl::ReportEmcRescueSignalLevel(int32_t signalLevel)
{
    int32_t callbackCounts = 0;
    for (auto iter : listEmcRescueNetInfoCallbackRecord_) {
        if (iter.callback == nullptr || iter.type != NET_SIGNAL_LEVEL) {
            continue;
        }
        iter.callback->OnEmcRescueSignalLevelChanged(signalLevel);
        signalLevel_ = signalLevel;
        callbackCounts++;
    }
    if (callbackCounts == 0) {
        CoreServiceHiSysEvent::WriteEmcRescueFaultEvent(
            EmcRescueErrorCode::EMC_RESCUE_INFO_REPORT_ERROR, DEFAULT_ERR_CODE);
    }
    CoreServiceHiSysEvent::WriteEmcRescueStateBehaviorEvent(
        EmcRescueStateCode::EMC_RESCUE_SIGNAL_LEVEL_REPORT, signalLevel);
    TELEPHONY_LOGI("ReportEmcRescueSignalLevel callbackCounts:%{public}d, signalLevel:%{public}d",
        callbackCounts, signalLevel);
}

void EmcRescueModeControl::ReportEmcRescueNetInfo()
{
    if (netStatus_ == INIT_VALUE || netDomainId_ == INIT_VALUE || managerId_ == INIT_VALUE) {
        TELEPHONY_LOGE("ReportEmcRescueNetStatus data init value");
        return;
    }
    TELEPHONY_LOGI("ReportEmcRescueNetInfo netStatus:%{public}d, netDomainId:%{public}d, managerId:%{public}d",
        netStatus_, netDomainId_, managerId_);
    int32_t callbackCounts = 0;
    for (auto iter : listEmcRescueNetInfoCallbackRecord_) {
        if (iter.callback == nullptr || iter.type != NET_INFO_DETAIL) {
            continue;
        }
        iter.callback->OnEmcRescueNetInfoChanged(netStatus_, netDomainId_, managerId_);
        callbackCounts++;
    }
    if (callbackCounts == 0) {
        CoreServiceHiSysEvent::WriteEmcRescueFaultEvent(
            EmcRescueErrorCode::EMC_RESCUE_INFO_REPORT_ERROR, DEFAULT_ERR_CODE);
    }
    TELEPHONY_LOGI("ReportEmcRescueNetInfo callbackCounts:%{public}d", callbackCounts);
    netStatus_ = INIT_VALUE;
    netDomainId_ = INIT_VALUE;
    managerId_ = INIT_VALUE;
}

int32_t EmcRescueModeControl::ConfigRescueSignalQualityReport(int32_t enable, int32_t chgThresh)
{
    if (eventSender_ == nullptr) {
        TELEPHONY_LOGE("ConfigRescueSignalQualityReport eventSender_ is null");
        return TELEPHONY_ERROR;
    }
    int32_t primarySlot = CoreManagerInner::GetInstance().GetEmcRescueSlot();
    eventSender_->SendBase(primarySlot, RadioEvent::RADIO_CONFIG_HID2D_RSRP_REPORT, enable, chgThresh);
    return TELEPHONY_SUCCESS;
}

int32_t EmcRescueModeControl::RegisterEmcRescueNetInfoCallback(const int32_t tokenId, int32_t type,
    const sptr<EmcRescueNetInfoCallback> &callback)
{
    if (callback == nullptr) {
        TELEPHONY_LOGE("RegisterEmcRescueNetInfoCallback callback is nullptr");
        CoreServiceHiSysEvent::WriteEmcRescueFaultEvent(
            EmcRescueErrorCode::EMC_RESCUE_INFO_REPORT_ERROR, DEFAULT_ERR_CODE);
        return TELEPHONY_ERR_ARGUMENT_NULL;
    }
    std::lock_guard<ffrt::mutex> lock(mutexInner_);
    auto iter = listEmcRescueNetInfoCallbackRecord_.begin();
    for (; iter != listEmcRescueNetInfoCallbackRecord_.end(); ++iter) {
        if (iter->tokenId == tokenId && iter->type == type) {
            listEmcRescueNetInfoCallbackRecord_.erase(iter);
            TELEPHONY_LOGI("callback is existent, delete old callback");
            break;
        }
    }
    TELEPHONY_LOGI("RegisterEmcRescueNetInfoCallback type:%{public}d", type);
    EmcRescueNetInfoCallbackRecord record;
    record.tokenId = tokenId;
    record.type = type;
    record.callback = callback;
    listEmcRescueNetInfoCallbackRecord_.push_back(record);
    return TELEPHONY_SUCCESS;
}

int32_t EmcRescueModeControl::UnRegisterEmcRescueNetInfoCallback(const int32_t tokenId, int32_t type)
{
    bool isSuccess = false;
    std::lock_guard<ffrt::mutex> lock(mutexInner_);
    auto iter = listEmcRescueNetInfoCallbackRecord_.begin();
    for (; iter != listEmcRescueNetInfoCallbackRecord_.end(); ++iter) {
        if (iter->tokenId == tokenId && iter->type == type) {
            listEmcRescueNetInfoCallbackRecord_.erase(iter);
            isSuccess = true;
            break;
        }
    }
    if (!isSuccess) {
        TELEPHONY_LOGI("Ignore unregister action, since callback is nonexistent");
        return TELEPHONY_SUCCESS;
    }
    return TELEPHONY_SUCCESS;
}

void EmcRescueModeControl::PublishSignalDetectedCommonEvent(int signalType)
{
    int64_t currentTime = GetCurrentTimeSeconds();
    if (signalType == CELLULAR_SIGNAL) {
        hasCellSignalDetected_ = -1;
        if (lastNoticeTime_ == INIT_TIME) {
            lastNoticeTime_ = currentTime;
        } else if ((currentTime - lastNoticeTime_) < CELLULAR_DETECT_DURATION) {
            TELEPHONY_LOGE("time interval limit, not allow report");
            return;
        }
    }
    AAFwk::Want want;
    want.SetAction(RESCUE_SIGNAL_DETECTED_EVENT);
    std::string signalTypeStr = std::to_string(signalType);
    EventFwk::CommonEventData data;
    data.SetWant(want);
    data.SetData(signalTypeStr);
    EventFwk::CommonEventPublishInfo publishInfo;
    std::vector<std::string> permissions;
    permissions.emplace_back(Permission::GET_TELEPHONY_STATE);
    publishInfo.SetSubscriberPermissions(permissions);
    bool result = EventFwk::CommonEventManager::PublishCommonEvent(data, publishInfo, nullptr);
    if (!result) {
        CoreServiceHiSysEvent::WriteEmcRescueFaultEvent(
            EmcRescueErrorCode::EMC_RESCUE_COMMON_EVENT_PUBLISH_ERROR, signalType);
    }
    TELEPHONY_LOGI("PublishSignalDetectedCommonEvent type:%{public}d, result:%{public}d.",
        signalType, result);
}

void EmcRescueModeControl::PublicEmcRescueCallStateCommonEvent(int32_t state)
{
    AAFwk::Want want;
    want.SetAction(NEW_EMC_RESCUE_CALL_EVENT);
    std::string stateStr = std::to_string(state);
    want.SetParam("callId", APP_TERMINATE_CALLID);
    want.SetParam("state", stateStr);
    EventFwk::CommonEventData data;
    data.SetWant(want);
    EventFwk::CommonEventPublishInfo publishInfo;
    std::vector<std::string> permissions;
    permissions.emplace_back(Permission::GET_TELEPHONY_STATE);
    publishInfo.SetSubscriberPermissions(permissions);
    bool result = EventFwk::CommonEventManager::PublishCommonEvent(data, publishInfo, nullptr);
    TELEPHONY_LOGI("PublicEmcRescueCallStateCommonEvent result:%{public}d, state:%{public}d.", result, state);
}

void EmcRescueModeControl::HandleReportEmcRescueNetList(const EmcRescueNetList &netList)
{
    TELEPHONY_LOGI("NotifySignalFound hasNoticedToApp_:%{public}d", hasNoticedToApp_);
    bool isAirplaneModeOn = false;
    GetAirplaneMode(isAirplaneModeOn);
    if (isAirplaneModeOn) {
        TELEPHONY_LOGI("Airplane mode on, not need to notice app");
        return;
    }
    DelayedSingleton<EmcRescueModeObserver>::GetInstance()->UpdateEmcRescueMode(EMC_RESCUE_MODE);
    ApplyRunningLock();
    if (!hasNoticedToApp_) {
        hasNoticedToApp_ = true;
    }
    PublishSignalDetectedCommonEvent(EMC_RESCUE_SIGNAL);
    emcRescueNetworks_ = netList;
    EnableEmcRescueNetworkSearch(DISABLE);
}

void EmcRescueModeControl::CreateRunningLockInner()
{
#ifdef ABILITY_POWER_SUPPORT
    auto &powerMgrClient = PowerMgr::PowerMgrClient::GetInstance();
    std::lock_guard<ffrt::mutex> lockGuard(mutexRunningLock_);
    emcRunningLock_ = powerMgrClient.CreateRunningLock("telEmcRescueRunningLock",
        PowerMgr::RunningLockType::RUNNINGLOCK_BACKGROUND_PHONE);
#endif
}

void EmcRescueModeControl::ApplyRunningLock()
{
#ifdef ABILITY_POWER_SUPPORT
    if (emcRunningLock_ == nullptr) {
        CreateRunningLockInner();
    }
    std::lock_guard<ffrt::mutex> lockGuard(mutexRunningLock_);
    if (emcRunningLock_ != nullptr) {
        TELEPHONY_LOGI("emcRunningLock_ locked");
        emcRunningLock_->Lock(RUNNING_LOCK_DEFAULT_TIMEOUT_MS); // AUtomatic release after the 10s.
    }
#endif
}

void EmcRescueModeControl::ReleaseRunningLock()
{
#ifdef ABILITY_POWER_SUPPORT
    std::lock_guard<ffrt::mutex> lockGuard(mutexRunningLock_);
    if (emcRunningLock_ == nullptr || !emcRunningLock_->IsUsed()) {
        TELEPHONY_LOGE("emcRunningLock_ is nullptr or not used");
        return;
    }
    emcRunningLock_->UnLock();
    TELEPHONY_LOGI("emcRunningLock_ unlocked");
#endif
}

void EmcRescueModeControl::GetAirplaneMode(bool &isAirplaneModeOn)
{
    std::shared_ptr<NetworkSearchManager> manager = networkSearchManager_.lock();
    if (manager != nullptr) {
        manager->GetAirplaneMode(isAirplaneModeOn);
    }
}

bool EmcRescueModeControl::IsInEmcRescueMode()
{
    return isInEmcRescueMode_;
}

int64_t EmcRescueModeControl::GetCurrentTimeSeconds()
{
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::steady_clock::now().time_since_epoch()
    ).count();
}

std::string EmcRescueModeControl::GetCallingPkgName()
{
    uint32_t pid = IPCSkeleton::GetCallingTokenID();
    Security::AccessToken::HapTokenInfo tokenInfo = Security::AccessToken::HapTokenInfo();
    Security::AccessToken::AccessTokenKit::GetHapTokenInfo(pid, tokenInfo);
    return tokenInfo.bundleName;
}
} // namespace Telephony
} // namespace OHOS