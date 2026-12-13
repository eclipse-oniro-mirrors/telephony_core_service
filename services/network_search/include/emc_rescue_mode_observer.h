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

#ifndef EMC_RESCUE_MODE_OBSERVER_H
#define EMC_RESCUE_MODE_OBSERVER_H

#include <cstring>
#include <memory>

#include "data_ability_observer_stub.h"
#include "singleton.h"
#include "event_handler.h"
#include "common_event_subscriber.h"
#include "application_state_observer_stub.h"
#include "system_ability_status_change_stub.h"

namespace OHOS {
namespace Telephony {
class EmcRescueStatusObserver : public AAFwk::DataAbilityObserverStub {
public:
    EmcRescueStatusObserver() = default;
    ~EmcRescueStatusObserver() = default;
    void OnChange() override;
};

class DataShareReadyEventSubscriber : public OHOS::EventFwk::CommonEventSubscriber {
public:
    explicit DataShareReadyEventSubscriber(
        const OHOS::EventFwk::CommonEventSubscribeInfo &info)
        : OHOS::EventFwk::CommonEventSubscriber(info) {}
    ~DataShareReadyEventSubscriber() = default;
    void OnReceiveEvent(const OHOS::EventFwk::CommonEventData &data) override;
};

class EmcRescueModeObserver : public std::enable_shared_from_this<EmcRescueModeObserver> {
    DECLARE_DELAYED_SINGLETON(EmcRescueModeObserver);
public:
    void RegisterObserver();
    void UnRegisterObserver();
    void QuerySearchSwitch(std::string &searchSwitch);
    void UpdateEmcRescueMode(int32_t emcRescueMode);
    bool IsEnableSearchFirstBoot();
    void UnRegisterAppStateChangeCallback();
    void RegisterAppStateChangeCallback();
    static void OnPropChanged(const char *key, const char *value, void *context);
private:
    class AppAwareObserver : public AppExecFwk::ApplicationStateObserverStub {
    public:
        AppAwareObserver() = default;
        ~AppAwareObserver() = default;
        void OnProcessDied(const AppExecFwk::ProcessData& processdata) override;
    };

private:
    std::mutex registerMutex_;
    sptr<EmcRescueStatusObserver> emcRescueStatusObserver_ = nullptr;
    sptr<AppAwareObserver> appAwareObserver_;
};
} // namespace Telephony
} // namespace OHOS

#endif // EMC_RESCUE_MODE_OBSERVER_H