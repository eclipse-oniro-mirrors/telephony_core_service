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

#ifndef EMC_RESCUE_MODE_CONTROL_H
#define EMC_RESCUE_MODE_CONTROL_H

#include <cstring>
#include <memory>
#include "singleton.h"
#include "network_utils.h"
#include "event_handler.h"
#include <condition_variable>
#include <mutex>
#include <ffrt.h>
#include "tel_ril_network_parcel.h"
#include "i_network_search.h"
#include "tel_ril_call_parcel.h"

#ifdef ABILITY_POWER_SUPPORT
#include "power_mgr_client.h"
#include "power_mgr_errors.h"
#endif

namespace OHOS {
namespace Telephony {
class EmcRescueModeControl {
    DECLARE_DELAYED_SINGLETON(EmcRescueModeControl);
public:
    int32_t EnableEmcRescueMode(int state);
    int32_t EnableEmcRescueNetworkSearch(int state);
    int32_t StartEmcRescueService(int64_t ueId);
    int32_t StopEmcRescueService(int64_t ueId);
    int32_t StopEmcRescueServiceInner();
    int32_t ConfigRescueSignalQualityReport(int32_t enable, int32_t chgThresh);
    void HandleEmcRescueStatusChanged(int status);
    void HandleEmcRescueModeChanged(int32_t state);
    void PublishSignalDetectedCommonEvent(int signalType);
    bool IsInEmcRescueMode();
    void InitEventSender(std::shared_ptr<ITelRilManager> &telRilManager,
        const std::weak_ptr<NetworkSearchManager> &networkSearchManager);
    void HandleReportEmcRescueNetList(const EmcRescueNetList &netList);
    void HandleEmcRescueNetStatusUpdate(int32_t status, int32_t networkId);
    void HandleEmcRescueNetGroupUpdate(int32_t remoteId, int32_t localId);
    void HandleEmcRescueRsrpUpdate(int32_t rsrp);
    int32_t UnRegisterEmcRescueNetInfoCallback(const int32_t tokenId, int32_t type);
    int32_t RegisterEmcRescueNetInfoCallback(const int32_t tokenId, int32_t type,
        const sptr<EmcRescueNetInfoCallback> &callback);
    void DisableEmcRescueInner();
    void HandleAirplaneModeChange(int32_t slotId, bool isAirplaneModeOn);
    void RecoverSimAccountStatus();
    void HandleEmcRescueAppTerminated(std::string &pkgName);
    void GetAirplaneMode(bool &isAirplaneModeOn);
    void HandleAppDiedhasEmcRescueCall(const CallInfoList &CallInfoList);
    void PublicEmcRescueCallStateCommonEvent(int32_t state);
    void HandleRilAdapterDied(int32_t slotId);

private:
    enum EmcRescueNetInfoType {
        NET_INFO_DETAIL = 0,
        NET_SIGNAL_LEVEL,
    };

    struct EmcRescueNetInfoCallbackRecord {
        int32_t tokenId = 0;
        int32_t type = 0;
        sptr<EmcRescueNetInfoCallback> callback;
    };

    void ReportEmcRescueNetInfo();
    void ReportEmcRescueSignalLevel(int32_t signalLevel);
    int32_t GetSignalLevel(int32_t rsrp);
    void ConfigEmcRescueStatusDelay(bool isEnable);
    void DisableSimAccountStatus();
    std::string GetCallingPkgName();
    int64_t GetCurrentTimeSeconds();
    void CreateRunningLockInner();
    void ReleaseRunningLock();
    void ApplyRunningLock();

    std::shared_ptr<ITelRilManager> telRilManager_ = nullptr;
    std::weak_ptr<NetworkSearchManager> networkSearchManager_;
    std::unique_ptr<EventSender> eventSender_ = nullptr;
    bool isEnableSearchNet_{ false };
    bool isEnableEmcRescue_{ false };
    ffrt::mutex emcRescueMutex_;
    ffrt::condition_variable emcRescueCon_;
    static bool isInEmcRescueMode_;
    ffrt::mutex enableMutex_;
    EmcRescueNetList emcRescueNetworks_;
    bool hasNoticedToApp_{false};
    int32_t signalStatus_{ 0 };
    int32_t netStatus_{ -1 };
    int32_t netDomainId_{ -1 };
    int32_t managerId_{ -1 };
    int32_t localId_{ -1 };
    int32_t signalLevel_{ -1 };
    int32_t hasCellSignalDetected_{ 0 };
    int32_t rsrp_{ -1 };
    ffrt::mutex mutexInner_;
    std::list<EmcRescueNetInfoCallbackRecord> listEmcRescueNetInfoCallbackRecord_;
    int priSlotId_{ -1 };
    std::vector<bool> isOriSimActive_ = {};
    int64_t ueId_{0};
    std::string callingPkg_ = "";
    int64_t lastNoticeTime_{ -1 };
    ffrt::mutex mutexRunningLock_;
#ifdef ABILITY_POWER_SUPPORT
    std::shared_ptr<PowerMgr::RunningLock> emcRunningLock_;
#endif
};
} // namespace Telephony
} // namespace OHOS

#endif // EMC_RESCUE_MODE_CONTROL_H