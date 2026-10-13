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

#include "emc_rescue_mode_observer.h"

#include "want.h"
#include "uri.h"
#include "parameters.h"
#include "common_event.h"
#include "setting_utils.h"
#include "telephony_errors.h"
#include "app_mgr_interface.h"
#include "os_account_manager.h"
#include "common_event_manager.h"
#include "common_event_support.h"
#include "telephony_log_wrapper.h"
#include "emc_rescue_mode_control.h"
#include "os_account_manager_wrapper.h"
#include "system_ability_definition.h"

#include <charconv>

namespace OHOS {
namespace Telephony {
const char *SETTINGS_DATASHARE_URI =
    "datashare:///com.ohos.settingsdata/entry/settingsdata/SETTINGSDATA?Proxy=true";
const char *USER_SETTINGS_DATASHARE_URI_SUFFIX = "?Proxy=true&key=";
const std::string ENABLE_EMC_RESCUE_SWITCH = "er_signal_search_oobe_switch";
const std::string EMC_RESCUE_MODE = "emergency_rescue_mode";
const int INVALID_ID = -1;
const std::string SWTICH_OFF_EXT = "false";
const std::string SWTICH_OFF = "0";
const std::string SWTICH_ON = "1";
const std::string EMC_RESUCE_PRODUCT_SWITCH= "const.emergencycommunication.enable_rescue";
const int32_t ACTIVE_USER_ID = 100;
const int32_t CELLULAR_MODE = 0;

constexpr int ENABLE = 1;
constexpr int DISABLE = 0;
constexpr const char *EMC_RESCUE_TYPE = "3";

constexpr const char *SATE_OFF = "0";
constexpr const char *SATE_STATE_PROP = "persist.telephony.satellite.satelliteStatus";

EmcRescueModeObserver::EmcRescueModeObserver() {};

EmcRescueModeObserver::~EmcRescueModeObserver() {};

void EmcRescueModeObserver::RegisterObserver()
{
    TELEPHONY_LOGI("RegisterObserver enter");
    std::string productSwitch = OHOS::system::GetParameter(EMC_RESUCE_PRODUCT_SWITCH, SWTICH_OFF_EXT);
    if (productSwitch == SWTICH_OFF_EXT) {
        TELEPHONY_LOGI("RegisterObserver productSwitch off");
        return;
    }
    std::unique_lock<std::mutex> lock(registerMutex_);
    if (emcRescueStatusObserver_ != nullptr) {
        return;
    }
    emcRescueStatusObserver_ = new (std::nothrow) EmcRescueStatusObserver();
    if (emcRescueStatusObserver_ == nullptr) {
        TELEPHONY_LOGE("emcRescueStatusObserver_ is null");
        return;
    }

    OHOS::Uri emergencyRescueUri(SETTINGS_DATASHARE_URI + std::string("&key=") + ENABLE_EMC_RESCUE_SWITCH);
    auto helper = DelayedSingleton<SettingUtils>::GetInstance();
    if (!helper->RegisterToDataShare(emergencyRescueUri, emcRescueStatusObserver_)) {
        TELEPHONY_LOGE("EmcRescueModeObserver registerObserver failed");
    }
    UpdateEmcRescueMode(CELLULAR_MODE);
    bool isAirplaneModeOn = false;
    std::string otherSysState = OHOS::system::GetParameter(SATE_STATE_PROP, SATE_OFF);
    DelayedSingleton<EmcRescueModeControl>::GetInstance()->GetAirplaneMode(isAirplaneModeOn);
    if (IsEnableSearchFirstBoot() && !isAirplaneModeOn && otherSysState == SATE_OFF) {
        DelayedSingleton<EmcRescueModeControl>::GetInstance()->HandleEmcRescueStatusChanged(ENABLE);
    }
    WatchParameter(SATE_STATE_PROP, OnPropChanged, this);
}

void EmcRescueModeObserver::OnPropChanged(const char *key, const char *value, void *context)
{
    if ((key == nullptr) || (value == nullptr)) {
        return;
    }
    if (strcmp(key, SATE_STATE_PROP) != 0) {
        TELEPHONY_LOGE("invalid key: %{public}s", key);
        return;
    }
    bool isAirplaneModeOn = false;
    DelayedSingleton<EmcRescueModeControl>::GetInstance()->GetAirplaneMode(isAirplaneModeOn);
    bool needEnable = DelayedSingleton<EmcRescueModeObserver>::GetInstance()->IsEnableSearchFirstBoot();
    if (!needEnable || isAirplaneModeOn) {
        return;
    }
    bool IsInEmcRescueMode = DelayedSingleton<EmcRescueModeControl>::GetInstance()->IsInEmcRescueMode();
    if (strcmp(SATE_OFF, value) != 0 && strcmp(EMC_RESCUE_TYPE, value) != 0) {
        DelayedSingleton<EmcRescueModeControl>::GetInstance()->HandleEmcRescueStatusChanged(DISABLE);
    } else if (strcmp(SATE_OFF, value) == 0 && !IsInEmcRescueMode) {
        DelayedSingleton<EmcRescueModeControl>::GetInstance()->HandleEmcRescueStatusChanged(ENABLE);
    }
    TELEPHONY_LOGI("EmcRescueModeControl OnPropChanged: value=%{public}s, rescueMode:%{public}d",
        value, IsInEmcRescueMode);
}

void EmcRescueModeObserver::UnRegisterObserver()
{
    std::unique_lock<std::mutex> lock(registerMutex_);
    if (emcRescueStatusObserver_ == nullptr) {
        return;
    }
    OHOS::Uri emergencyRescueUri(SETTINGS_DATASHARE_URI + std::string("&key=") + ENABLE_EMC_RESCUE_SWITCH);
    auto helper = DelayedSingleton<SettingUtils>::GetInstance();
    std::shared_ptr<SettingUtils> settingHelper = SettingUtils::GetInstance();
    if (settingHelper == nullptr) {
        TELEPHONY_LOGE("EmcRescueModeObserver::UnRegisterObserver is null");
        return;
    }
    if (!settingHelper->UnRegisterSettingsObserver(
        emergencyRescueUri, emcRescueStatusObserver_)) {
        TELEPHONY_LOGE("EmcRescueModeObserver UnRegisterObserver failed");
    }
    emcRescueStatusObserver_ = nullptr;
}

bool EmcRescueModeObserver::IsEnableSearchFirstBoot()
{
    TELEPHONY_LOGI("IsEnableSearchFirstBoot enter");
    std::string productSwitch = OHOS::system::GetParameter(
        EMC_RESUCE_PRODUCT_SWITCH, SWTICH_OFF_EXT);
    if (productSwitch == SWTICH_OFF_EXT ) {
        TELEPHONY_LOGI("IsEnableSearchFirstBoot productSwitch off");
        return false;
    }
    auto settingHelper = DelayedSingleton<SettingUtils>::GetInstance();
    if (settingHelper == nullptr) {
        TELEPHONY_LOGE("IsEnableSearchFirstBoot settingHelper nullptr");
        return false;
    }
    OHOS::Uri settingsUri(SETTINGS_DATASHARE_URI);
    std::string searchSwitch = "";
    settingHelper->Query(settingsUri, ENABLE_EMC_RESCUE_SWITCH, searchSwitch);
    TELEPHONY_LOGI("IsEnableSearchFirstBoot searchSwitch:%{public}s", searchSwitch.c_str());
    if (searchSwitch != SWTICH_ON) {
        return false;
    }
    return true;
}

void EmcRescueModeObserver::QuerySearchSwitch(std::string &searchSwitch)
{
    auto settingHelper = DelayedSingleton<SettingUtils>::GetInstance();
    if (settingHelper != nullptr) {
        OHOS::Uri settingUri(SETTINGS_DATASHARE_URI);
        int ret = settingHelper->Query(settingUri, ENABLE_EMC_RESCUE_SWITCH, searchSwitch);
        TELEPHONY_LOGI("QuerySearchSwitch result:%{public}s", searchSwitch.c_str());
    }
}

void EmcRescueModeObserver::UpdateEmcRescueMode(int32_t emcRescueMode)
{
    auto settingHelper = DelayedSingleton<SettingUtils>::GetInstance();
    if (settingHelper == nullptr) {
        TELEPHONY_LOGE("UpdateEmcRescueMode settingHelper is null");
        return;
    }
    TELEPHONY_LOGI("UpdateEmcRescueMode enter");
    OHOS::Uri settingUri(SETTINGS_DATASHARE_URI + std::string("&key=") + EMC_RESCUE_MODE);
    std::string value = std::to_string(emcRescueMode);
    int ret = settingHelper->Update(settingUri, EMC_RESCUE_MODE, value);
    if (emcRescueMode == 0) {
        userUri_ = "";
    }
    if (ret != TELEPHONY_SUCCESS) {
        TELEPHONY_LOGE("UpdateEmcRescueMode fail");
    }
}

void EmcRescueStatusObserver::OnChange()
{
    bool isAirplaneModeOn = false;
    DelayedSingleton<EmcRescueModeControl>::GetInstance()->GetAirplaneMode(isAirplaneModeOn);
    if (isAirplaneModeOn) {
        TELEPHONY_LOGE("OnChange emergency rescue search switch fail, airplane mode on");
        return;
    }
    std::string searchSwitch = "";
    DelayedSingleton<EmcRescueModeObserver>::GetInstance()->QuerySearchSwitch(searchSwitch);
    TELEPHONY_LOGI("OnChange emergency rescue search switch: %{public}s", searchSwitch.c_str());
    int tempValue = (searchSwitch == SWTICH_OFF) ? 0 : 1;
    DelayedSingleton<EmcRescueModeControl>::GetInstance()->HandleEmcRescueStatusChanged(tempValue);
}

void EmcRescueModeObserver::AppAwareObserver::OnProcessDied(const AppExecFwk::ProcessData &processData)
{
    std::string bundleName = processData.processName;
    TELEPHONY_LOGI("EmcRescueModeObserver OnProcessDied processName:%{public}s", bundleName.c_str());
    DelayedSingleton<EmcRescueModeControl>::GetInstance()->HandleEmcRescueAppTerminated(bundleName);
}

void EmcRescueModeObserver::RegisterAppStateChangeCallback()
{
    appAwareObserver_ = new (std::nothrow) AppAwareObserver();
    if (appAwareObserver_ == nullptr) {
        TELEPHONY_LOGE("failed to create appAwareObserver_ instance");
        return;
    }
    sptr<ISystemAbilityManager> samgrClient = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    if (samgrClient == nullptr) {
        TELEPHONY_LOGE("GetSystemAbilityManager failed!");
        return;
    }

    sptr<AppExecFwk::IAppMgr> iAppMgr =
        iface_cast<AppExecFwk::IAppMgr>(samgrClient->GetSystemAbility(OHOS::APP_MGR_SERVICE_ID));
    if (iAppMgr == nullptr) {
        TELEPHONY_LOGE("iAppMgr SA not ready, wait for the SA Added callback");
        return;
    }
    iAppMgr->RegisterApplicationStateObserver(appAwareObserver_);
    TELEPHONY_LOGI("RegisterApplicationStateObserver successfully");
}

void EmcRescueModeObserver::UnRegisterAppStateChangeCallback()
{
    if (appAwareObserver_ == nullptr) {
        return;
    }
    sptr<ISystemAbilityManager> samgrClient = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    if (samgrClient == nullptr) {
        TELEPHONY_LOGE("GetSystemAbilityManager failed!");
        return;
    }

    sptr<AppExecFwk::IAppMgr> iAppMgr =
        iface_cast<AppExecFwk::IAppMgr>(samgrClient->GetSystemAbility(APP_MGR_SERVICE_ID));
    if (iAppMgr == nullptr) {
        TELEPHONY_LOGE("iAppMgr SA not ready, wait for the SA Added callback");
        return;
    }
    iAppMgr->UnRegisterApplicationStateObserver(appAwareObserver_);
    TELEPHONY_LOGI("UnRegisterApplicationStateObserver successfully");
}
} // namespace Telephony
} // namespace OHOS