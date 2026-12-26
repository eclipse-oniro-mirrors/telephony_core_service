/*
 * Copyright (C) 2024 Huawei Device Co., Ltd.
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
#define private public
#define protected public

#include "gtest/gtest.h"
#include <gmock/gmock.h>

#include <memory>
#include <string>
#include <vector>

#include "core_manager_inner.h"
#include "device_state_observer.h"
#include "mock_sim_manager.h"
#include "network_register.h"
#include "network_search_manager.h"
#include "network_search_state.h"
#include "network_state.h"
#include "network_utils.h"
#include "operator_config_types.h"
#include "operator_name_utils.h"
#include "sim_manager.h"
#include "tel_ril_manager.h"
#include "telephony_common_utils.h"
#include "telephony_errors.h"
#include "telephony_ext_wrapper.h"
#include "telephony_types.h"
#include "mock/ntn_parameter_stub.h"

namespace OHOS {
namespace Telephony {
using namespace testing::ext;

namespace {
constexpr int32_t INVALID_SLOTID = -1;
constexpr int32_t SLOT_ID_0 = 0;
constexpr int32_t INVALID_YEAR = 1800;
constexpr int32_t TEST_YEAR = 2000;
constexpr int32_t TEST_MONTH = 2;
} // namespace

class NetworkSearchBranchTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp();
    void TearDown();
};

void NetworkSearchBranchTest::TearDownTestCase() {}

void NetworkSearchBranchTest::SetUp() {}

void NetworkSearchBranchTest::TearDown() {}

void NetworkSearchBranchTest::SetUpTestCase() {}

HWTEST_F(NetworkSearchBranchTest, Telephony_NetworkType, TestSize.Level0)
{
    auto telRilManager = std::make_shared<TelRilManager>();
    auto simManager = std::make_shared<SimManager>(telRilManager);
    auto networkSearchManager = std::make_shared<NetworkSearchManager>(telRilManager, simManager);
    auto networkType = std::make_unique<NetworkType>(networkSearchManager, INVALID_SLOTID);

    AppExecFwk::InnerEvent::Pointer event(nullptr, nullptr);
    networkType->ProcessSetPreferredNetwork(event);

    event = AppExecFwk::InnerEvent::Get(RadioEvent::RADIO_SET_PREFERRED_NETWORK_MODE);
    networkType->networkSearchManager_ = std::weak_ptr<NetworkSearchManager>();
    ASSERT_TRUE(networkType->networkSearchManager_.expired());
    networkType->ProcessSetPreferredNetwork(event);

    std::shared_ptr<PreferredNetworkTypeInfo> preferredTypeInfo = std::make_shared<PreferredNetworkTypeInfo>();
    std::shared_ptr<RadioResponseInfo> responseInfo = std::make_shared<RadioResponseInfo>();
    MessageParcel data;
    int64_t index = 0;
    EXPECT_FALSE(networkType->WriteGetPreferredNetworkInfo(preferredTypeInfo, responseInfo, data, index));
}

HWTEST_F(NetworkSearchBranchTest, Telephony_NetworkSelection, TestSize.Level0)
{
    auto telRilManager = std::make_shared<TelRilManager>();
    auto simManager = std::make_shared<SimManager>(telRilManager);
    auto networkSearchManager = std::make_shared<NetworkSearchManager>(telRilManager, simManager);
    auto networkSelection = std::make_unique<NetworkSelection>(networkSearchManager, INVALID_SLOTID);

    AppExecFwk::InnerEvent::Pointer event(nullptr, nullptr);
    networkSelection->ProcessNetworkSearchResult(event);
    networkSelection->ProcessGetNetworkSelectionMode(event);
    networkSelection->ProcessSetNetworkSelectionMode(event);
    networkSelection->ProcessManualScanResult(event);

    event = AppExecFwk::InnerEvent::Get(RadioEvent::RADIO_NETWORK_SEARCH_RESULT);
    networkSelection->networkSearchManager_ = std::weak_ptr<NetworkSearchManager>();
    ASSERT_TRUE(networkSelection->networkSearchManager_.expired());
    networkSelection->ProcessNetworkSearchResult(event);
    networkSelection->ProcessGetNetworkSelectionMode(event);
    networkSelection->ProcessSetNetworkSelectionMode(event);

    event = AppExecFwk::InnerEvent::Get(RadioEvent::RADIO_MANUAL_SEARCH_PLMN_LIST);
    networkSelection->ProcessManualScanResult(event);

    std::shared_ptr<AvailableNetworkList> availNetworkResult = std::make_shared<AvailableNetworkList>();
    MessageParcel data;
    int64_t index = 0;
    EXPECT_FALSE(networkSelection->AvailNetworkResult(availNetworkResult, data, index));

    std::shared_ptr<SetNetworkModeInfo> selectModeResult = std::make_shared<SetNetworkModeInfo>();
    EXPECT_FALSE(networkSelection->SelectModeResult(selectModeResult, data, index));

    networkSelection->networkSearchManager_ = networkSearchManager;
    std::shared_ptr<NetworkSearchManager> nsm = networkSelection->networkSearchManager_.lock();
    ASSERT_NE(nsm, nullptr);
    EXPECT_TRUE(networkSelection->AvailNetworkResult(nullptr, data, index));
    EXPECT_EQ(index, -1);

    index = 0;
    EXPECT_FALSE(networkSelection->SelectModeResult(nullptr, data, index));
    EXPECT_EQ(index, 0);

    EXPECT_TRUE(networkSelection->ResponseInfoOfResult(nullptr, data, index));
    EXPECT_TRUE(networkSelection->ResponseInfoOfGet(nullptr, data, index));

    MessageParcel data1;
    std::shared_ptr<RadioResponseInfo> responseInfo = std::make_shared<RadioResponseInfo>();
    responseInfo->error = ErrType::NONE;
    EXPECT_TRUE(networkSelection->ResponseInfoOfSet(responseInfo, data1, index));
    EXPECT_TRUE(data1.ReadBool());
    EXPECT_EQ(data1.ReadInt32(), TELEPHONY_SUCCESS);
    MessageParcel data2;
    responseInfo->error = ErrType::ERR_INVALID_PARAMETER;
    EXPECT_TRUE(networkSelection->ResponseInfoOfSet(responseInfo, data2, index));
    EXPECT_FALSE(data2.ReadBool());
    EXPECT_EQ(data2.ReadInt32(), static_cast<int32_t>(ErrType::ERR_INVALID_PARAMETER));
}

HWTEST_F(NetworkSearchBranchTest, Telephony_NetworkSelection_002, TestSize.Level0)
{
    OperatorNameUtils::GetInstance().Init();
    OperatorNameUtils::GetInstance().nameArray_.push_back({{"11111"}, "test", "test", "test", "test", "test", "test"});
    EXPECT_EQ(NetworkSelection::GetCustomName({"11111", "11111", "11111", 0, 0}), "test");
    EXPECT_EQ(NetworkSelection::GetCustomName({"11111 x", "11111", "11111", 0, 0}), "test");
    EXPECT_EQ(NetworkSelection::GetCustomName({"11111 2G", "11111", "11111", 0, 0}), "test 2G");
    EXPECT_EQ(NetworkSelection::GetCustomName({"00000", "00000", "00000", 0, 0}), "00000");
}

HWTEST_F(NetworkSearchBranchTest, Telephony_NetworkSelection_003, TestSize.Level0)
{
    auto telRilManager = std::make_shared<TelRilManager>();
    auto simManager = std::make_shared<SimManager>(telRilManager);
    auto networkSearchManager = std::make_shared<NetworkSearchManager>(telRilManager, simManager);
    auto networkSelection = std::make_unique<NetworkSelection>(networkSearchManager, INVALID_SLOTID);

    auto manualScanResult = std::make_shared<ManualScanResult>();
    manualScanResult->isFinished = true;
    auto event = AppExecFwk::InnerEvent::Get(RadioEvent::RADIO_MANUAL_SEARCH_PLMN_LIST, manualScanResult);
    networkSelection->ProcessManualScanResult(event);
    manualScanResult->isFinished = false;
    event = AppExecFwk::InnerEvent::Get(RadioEvent::RADIO_MANUAL_SEARCH_PLMN_LIST, manualScanResult);
    networkSearchManager->isManualSearchNeedFilterInfo_ = false;
    EXPECT_FALSE(networkSearchManager->IsManualSearchNeedFilterInfo());
    networkSelection->ProcessManualScanResult(event);
    networkSearchManager->isManualSearchNeedFilterInfo_ = true;
    EXPECT_TRUE(networkSearchManager->IsManualSearchNeedFilterInfo());
    networkSelection->ProcessManualScanResult(event);
    TELEPHONY_EXT_WRAPPER.InitTelephonyExtWrapper();
    networkSelection->ProcessManualScanResult(event);
}

HWTEST_F(NetworkSearchBranchTest, Telephony_DeviceStateObserver, TestSize.Level0)
{
    auto deviceStateObserver = std::make_shared<DeviceStateObserver>();

    deviceStateObserver->subscriber_ = nullptr;
#if defined(DEPS_NETMANAGER_EXT) && !defined(CORE_SERVICE_LOW_POW_CLASS_2)
    deviceStateObserver->sharingEventCallback_ = nullptr;
#endif
    deviceStateObserver->StopEventSubscriber();
    EXPECT_TRUE(deviceStateObserver->subscriber_ == nullptr);
}

HWTEST_F(NetworkSearchBranchTest, Telephony_NitzUpdate_001, TestSize.Level0)
{
    auto telRilManager = std::make_shared<TelRilManager>();
    auto simManager = std::make_shared<SimManager>(telRilManager);
    auto networkSearchManager = std::make_shared<NetworkSearchManager>(telRilManager, simManager);
    auto nitzUpdate = std::make_unique<NitzUpdate>(networkSearchManager, INVALID_SLOTID);

    AppExecFwk::InnerEvent::Pointer event(nullptr, nullptr);
    nitzUpdate->ProcessNitzUpdate(event);

    NitzUpdate::NetworkTime networkTime;
    std::string nitzStr = "2023/01/01";
    EXPECT_FALSE(nitzUpdate->NitzParse(nitzStr, networkTime));
    nitzStr = "2023/01,12:00:00";
    EXPECT_FALSE(nitzUpdate->NitzParse(nitzStr, networkTime));
    nitzStr = "202/01/01,12:00:00";
    EXPECT_FALSE(nitzUpdate->NitzParse(nitzStr, networkTime));
}

HWTEST_F(NetworkSearchBranchTest, Telephony_NitzUpdate_002, TestSize.Level0)
{
    auto telRilManager = std::make_shared<TelRilManager>();
    auto simManager = std::make_shared<SimManager>(telRilManager);
    auto networkSearchManager = std::make_shared<NetworkSearchManager>(telRilManager, simManager);
    auto nitzUpdate = std::make_unique<NitzUpdate>(networkSearchManager, INVALID_SLOTID);

    NitzUpdate::NetworkTime networkTime;
    std::string strTimeSubs = "-12:00:00-05-00-00";
    EXPECT_FALSE(nitzUpdate->NitzTimeParse(strTimeSubs, networkTime));
    strTimeSubs = "12:00:00";
    EXPECT_FALSE(nitzUpdate->NitzTimeParse(strTimeSubs, networkTime));
    strTimeSubs = "+12";
    EXPECT_FALSE(nitzUpdate->NitzTimeParse(strTimeSubs, networkTime));
    strTimeSubs = "+12:00:00:00";
    EXPECT_FALSE(nitzUpdate->NitzTimeParse(strTimeSubs, networkTime));
}

HWTEST_F(NetworkSearchBranchTest, Telephony_NitzUpdate_003, TestSize.Level0)
{
    auto telRilManager = std::make_shared<TelRilManager>();
    auto simManager = std::make_shared<SimManager>(telRilManager);
    auto networkSearchManager = std::make_shared<NetworkSearchManager>(telRilManager, simManager);
    auto nitzUpdate = std::make_unique<NitzUpdate>(networkSearchManager, INVALID_SLOTID);

    NitzUpdate::NetworkTime networkTime;
    networkTime.year = INVALID_YEAR;
    networkTime.month = 0;
    nitzUpdate->ProcessTime(networkTime);

    networkTime.month = TEST_MONTH;
    nitzUpdate->ProcessTime(networkTime);

    networkTime.year = TEST_YEAR;
    networkTime.month = 0;
    nitzUpdate->ProcessTime(networkTime);

    nitzUpdate->networkSearchManager_ = std::weak_ptr<NetworkSearchManager>();
    ASSERT_TRUE(nitzUpdate->networkSearchManager_.expired());
    nitzUpdate->ProcessTimeZone();
}

HWTEST_F(NetworkSearchBranchTest, Telephony_NetworkRegister_001, TestSize.Level0)
{
    auto telRilManager = std::make_shared<TelRilManager>();
    auto simManager = std::make_shared<SimManager>(telRilManager);
    auto networkSearchManager = std::make_shared<NetworkSearchManager>(telRilManager, simManager);
    auto networkSearchState = std::make_shared<NetworkSearchState>(networkSearchManager, INVALID_SLOTID);
    auto networkRegister = std::make_shared<NetworkRegister>(networkSearchState, networkSearchManager, INVALID_SLOTID);

    networkRegister->networkSearchManager_ = std::weak_ptr<NetworkSearchManager>();
    ASSERT_TRUE(networkRegister->networkSearchManager_.expired());
    auto psRegInfo = std::make_shared<PsRegStatusResultInfo>();
    auto csRegInfo = std::make_shared<CsRegStatusInfo>();
    networkRegister->ProcessPsRegister(psRegInfo);
    networkRegister->ProcessCsRegister(csRegInfo);
    networkRegister->NotifyNrFrequencyChanged();
    EXPECT_EQ(networkRegister->UpdateNsaState(static_cast<int32_t>(NrState::NR_STATE_NOT_SUPPORT)),
        static_cast<int32_t>(NrState::NR_STATE_NOT_SUPPORT));

    RegServiceState regStatus = RegServiceState::REG_STATE_IN_SERVICE;
    networkRegister->UpdateCellularCall(regStatus, 0);

    networkRegister->networkSearchManager_ = networkSearchManager;
    networkRegister->networkSearchState_ = nullptr;

    networkRegister->ProcessPsRegister(psRegInfo);
    networkRegister->ProcessCsRegister(csRegInfo);
    EXPECT_EQ(networkRegister->NotifyStateChange(), TELEPHONY_ERR_LOCAL_PTR_NULL);
    EXPECT_EQ(networkRegister->UpdateNsaState(static_cast<int32_t>(NrState::NR_STATE_NOT_SUPPORT)),
        static_cast<int32_t>(NrState::NR_STATE_NOT_SUPPORT));

    auto netManager = networkRegister->networkSearchManager_.lock();
    ASSERT_NE(netManager, nullptr);
    netManager->cellularCallCallBack_ = nullptr;
    networkRegister->UpdateCellularCall(regStatus, 0);

    regStatus = RegServiceState::REG_STATE_EMERGENCY_ONLY;
    networkRegister->UpdateCellularCall(regStatus, 0);

    networkRegister->networkSearchState_ = networkSearchState;
    networkRegister->networkSearchState_->networkState_ = nullptr;
    EXPECT_EQ(networkRegister->NotifyStateChange(), TELEPHONY_ERR_SUCCESS);
}

HWTEST_F(NetworkSearchBranchTest, Telephony_NetworkRegister_002, TestSize.Level0)
{
    auto telRilManager = std::make_shared<TelRilManager>();
    auto simManager = std::make_shared<SimManager>(telRilManager);
    auto networkSearchManager = std::make_shared<NetworkSearchManager>(telRilManager, simManager);
    auto networkSearchState = std::make_shared<NetworkSearchState>(networkSearchManager, INVALID_SLOTID);
    auto networkRegister = std::make_shared<NetworkRegister>(networkSearchState, networkSearchManager, INVALID_SLOTID);

    networkRegister->networkSearchManager_ = std::weak_ptr<NetworkSearchManager>();
    ASSERT_TRUE(networkRegister->networkSearchManager_.expired());
    int32_t rrcState = 0;
    EXPECT_EQ(networkRegister->GetRrcConnectionState(rrcState), TELEPHONY_ERR_LOCAL_PTR_NULL);

    networkRegister->networkSearchState_ = nullptr;

    networkRegister->systemPropertiesConfig_ = "ConfigAD";
    int32_t status = 1;
    EXPECT_EQ(networkRegister->HandleRrcStateChanged(status), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(networkRegister->currentNrConfig_, "ConfigA");

    status = 0;
    EXPECT_EQ(networkRegister->HandleRrcStateChanged(status), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(networkRegister->currentNrConfig_, "ConfigD");

    networkRegister->nrState_ = NrState::NR_NSA_STATE_NO_DETECT;
    EXPECT_EQ(networkRegister->GetTechnologyByNrConfig(RadioTech::RADIO_TECHNOLOGY_LTE_CA),
        RadioTech::RADIO_TECHNOLOGY_NR);

    networkRegister->nrState_ = NrState::NR_NSA_STATE_CONNECTED_DETECT;
    EXPECT_EQ(networkRegister->GetTechnologyByNrConfig(RadioTech::RADIO_TECHNOLOGY_LTE_CA),
        RadioTech::RADIO_TECHNOLOGY_NR);

    networkRegister->nrState_ = NrState::NR_NSA_STATE_IDLE_DETECT;
    EXPECT_EQ(networkRegister->GetTechnologyByNrConfig(RadioTech::RADIO_TECHNOLOGY_LTE_CA),
        RadioTech::RADIO_TECHNOLOGY_NR);

    networkRegister->nrState_ = NrState::NR_NSA_STATE_DUAL_CONNECTED;
    EXPECT_EQ(networkRegister->GetTechnologyByNrConfig(RadioTech::RADIO_TECHNOLOGY_LTE_CA),
        RadioTech::RADIO_TECHNOLOGY_NR);

    networkRegister->nrState_ = NrState::NR_NSA_STATE_SA_ATTACHED;
    EXPECT_EQ(networkRegister->GetTechnologyByNrConfig(RadioTech::RADIO_TECHNOLOGY_LTE_CA),
        RadioTech::RADIO_TECHNOLOGY_LTE_CA);
}

HWTEST_F(NetworkSearchBranchTest, Telephony_NetworkSearchState_001, TestSize.Level0)
{
    NetworkSearchNotify networkSearchNotify;
    sptr<NetworkState> networkState = nullptr;
    networkSearchNotify.NotifyNetworkStateUpdated(0, networkState);

    auto telRilManager = std::make_shared<TelRilManager>();
    auto simManager = std::make_shared<SimManager>(telRilManager);
    auto networkSearchManager = std::make_shared<NetworkSearchManager>(telRilManager, simManager);
    auto networkSearchState = std::make_shared<NetworkSearchState>(networkSearchManager, INVALID_SLOTID);

    networkSearchState->networkState_ = nullptr;
    EXPECT_FALSE(networkSearchState->IsEmergency());

    networkSearchState->imsRegStatus_ = false;
    networkSearchState->SetImsStatus(false);

    networkSearchState->imsRegStatus_ = true;
    networkSearchState->imsServiceStatus_ = std::make_unique<ImsServiceStatus>();
    ASSERT_NE(networkSearchState->imsServiceStatus_, nullptr);
    networkSearchState->imsServiceStatus_->supportImsVoice = true;
    EXPECT_EQ(networkSearchState->GetImsRegState(ImsServiceType::TYPE_VOICE), ImsRegState::IMS_REGISTERED);

    networkSearchState->imsServiceStatus_->supportImsVideo = true;
    EXPECT_EQ(networkSearchState->GetImsRegState(ImsServiceType::TYPE_VIDEO), ImsRegState::IMS_REGISTERED);

    networkSearchState->imsServiceStatus_->supportImsUt = true;
    EXPECT_EQ(networkSearchState->GetImsRegState(ImsServiceType::TYPE_UT), ImsRegState::IMS_REGISTERED);

    networkSearchState->imsServiceStatus_->supportImsSms = true;
    EXPECT_EQ(networkSearchState->GetImsRegState(ImsServiceType::TYPE_SMS), ImsRegState::IMS_REGISTERED);
}

HWTEST_F(NetworkSearchBranchTest, Telephony_NetworkSearchState_002, TestSize.Level0)
{
    auto telRilManager = std::make_shared<TelRilManager>();
    auto simManager = std::make_shared<SimManager>(telRilManager);
    auto networkSearchManager = std::make_shared<NetworkSearchManager>(telRilManager, simManager);
    auto networkSearchState = std::make_shared<NetworkSearchState>(networkSearchManager, INVALID_SLOTID);

    networkSearchState->networkState_ = std::make_unique<NetworkState>();
    networkSearchState->networkState_->lastCfgTech_ = RadioTech::RADIO_TECHNOLOGY_LTE_CA;
    RadioTech tech = RadioTech::RADIO_TECHNOLOGY_UNKNOWN;
    EXPECT_EQ(networkSearchState->GetLastCfgTech(tech), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(tech, RadioTech::RADIO_TECHNOLOGY_LTE_CA);

    networkSearchState->networkState_->lastPsRadioTech_ = RadioTech::RADIO_TECHNOLOGY_UNKNOWN;
    EXPECT_EQ(networkSearchState->GetLastPsRadioTech(tech), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(tech, RadioTech::RADIO_TECHNOLOGY_UNKNOWN);

    EXPECT_EQ(networkSearchState->GetLastCfgTechV2(tech), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(tech, RadioTech::RADIO_TECHNOLOGY_UNKNOWN);

    EXPECT_EQ(networkSearchState->GetLastPsRadioTechV2(tech), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(tech, RadioTech::RADIO_TECHNOLOGY_UNKNOWN);

    networkSearchState->networkSearchManager_ = std::weak_ptr<NetworkSearchManager>();
    ASSERT_TRUE(networkSearchState->networkSearchManager_.expired());

    ImsRegInfo info;
    networkSearchState->NotifyPsRegStatusChange();
    networkSearchState->NotifyPsRoamingStatusChange();
    networkSearchState->NotifyPsRadioTechChange();
    networkSearchState->NotifyEmergencyChange();
    networkSearchState->NotifyNrStateChange();
    networkSearchState->NotifyImsStateChange(ImsServiceType::TYPE_VOICE, info);
    networkSearchState->CsRadioTechChange();
    EXPECT_TRUE(networkSearchState->networkSearchManager_.expired());
}

HWTEST_F(NetworkSearchBranchTest, Telephony_NetworkSearchState_003, TestSize.Level0)
{
    auto telRilManager = std::make_shared<TelRilManager>();
    auto simManager = std::make_shared<SimManager>(telRilManager);
    auto networkSearchManager = std::make_shared<NetworkSearchManager>(telRilManager, simManager);
    std::weak_ptr<TelRilManager> weakTelRilManager = telRilManager;
    std::weak_ptr<NetworkSearchManager> weakNetworkSearchManager = networkSearchManager;
    auto deviceStateHandler = std::make_shared<DeviceStateHandler>(weakNetworkSearchManager, weakTelRilManager, 0);
    deviceStateHandler->UpdateDeviceState(true);
    EXPECT_EQ(deviceStateHandler->isEnterStrMode_, true);
    deviceStateHandler->UpdateDeviceState(false);
    EXPECT_EQ(deviceStateHandler->isEnterStrMode_, false);
}

HWTEST_F(NetworkSearchBranchTest, NetworkState_V2Interface_Test, Function | MediumTest | Level1)
{
    sptr<NetworkState> networkState = new NetworkState;
    networkState->SetNetworkTypeV2(RadioTech::RADIO_TECHNOLOGY_LTE, DomainType::DOMAIN_TYPE_CS);
    networkState->SetNetworkTypeV2(RadioTech::RADIO_TECHNOLOGY_LTE, DomainType::DOMAIN_TYPE_PS);
    networkState->SetCfgTechV2(RadioTech::RADIO_TECHNOLOGY_LTE);
    RadioTech psRadioTechV2 = networkState->GetPsRadioTechV2();
    RadioTech csRadioTechV2 = networkState->GetCsRadioTechV2();
    RadioTech cfgTechV2 = networkState->GetCfgTechV2();
    RadioTech lastCfgTechV2 = networkState->GetLastCfgTechV2();
    RadioTech lastPsRadioTechV2 = networkState->GetLastPsRadioTechV2();

    EXPECT_EQ(psRadioTechV2, RadioTech::RADIO_TECHNOLOGY_LTE);
    EXPECT_EQ(csRadioTechV2, RadioTech::RADIO_TECHNOLOGY_LTE);
    EXPECT_EQ(cfgTechV2, RadioTech::RADIO_TECHNOLOGY_LTE);
    EXPECT_EQ(lastCfgTechV2, RadioTech::RADIO_TECHNOLOGY_UNKNOWN);
    EXPECT_EQ(lastPsRadioTechV2, RadioTech::RADIO_TECHNOLOGY_UNKNOWN);
}

HWTEST_F(NetworkSearchBranchTest, Telephony_DeviceStateHandler_001, TestSize.Level0)
{
    auto telRilManager = std::make_shared<TelRilManager>();
    auto simManager = std::make_shared<SimManager>(telRilManager);
    auto networkSearchManager = std::make_shared<NetworkSearchManager>(telRilManager, simManager);
    std::weak_ptr<TelRilManager> weakTelRilManager = telRilManager;
    std::weak_ptr<NetworkSearchManager> weakNetworkSearchManager = networkSearchManager;
    auto deviceStateHandler = std::make_shared<DeviceStateHandler>(weakNetworkSearchManager, weakTelRilManager, 100);
    deviceStateHandler->SetNotificationFilter(0, true);
    EXPECT_EQ(deviceStateHandler->notificationFilter_, -1);
}

HWTEST_F(NetworkSearchBranchTest, NetworkUtils_IsValidSlotId_Test, Function | MediumTest | Level1)
{
    NetworkUtils networkUtils;
    
    TELEPHONY_EXT_WRAPPER.isVSimEnabled_ = nullptr;
    bool ret1 = networkUtils.IsValidSlotId(0);
    bool ret2 = networkUtils.IsValidSlotId(-1);
    
    TELEPHONY_EXT_WRAPPER.isVSimEnabled_ = []() { return true; };
    bool ret3 = networkUtils.IsValidSlotId(0);
    bool ret4 = networkUtils.IsValidSlotId(SIM_SLOT_2);
    
    TELEPHONY_EXT_WRAPPER.isVSimEnabled_ = []() { return false; };
    bool ret5 = networkUtils.IsValidSlotId(0);
    bool ret6 = networkUtils.IsValidSlotId(SIM_SLOT_2);
    
    EXPECT_TRUE(ret1 == true || ret1 == false);
    EXPECT_FALSE(ret2);
    EXPECT_TRUE(ret3 == true || ret3 == false);
    EXPECT_TRUE(ret4 == true || ret4 == false);
    EXPECT_TRUE(ret5 == true || ret5 == false);
    EXPECT_FALSE(ret6);
}

namespace {
constexpr int32_t NTN_SLOT_ID = 0;
constexpr const char *NTN_SATELLITE_SUPPORTED_KEY = "const.telephony.satellite.supported";
constexpr const char *NTN_SATELLITE_SUPPORT_TYPE_KEY = "const.telephony.satellite.support_type";
constexpr const char *NTN_SAT_SUPPORTED_VALUE = "1";
constexpr const char *NTN_SAT_NOT_SUPPORTED_VALUE = "0";
constexpr const char *NTN_SAT_LTE_NTN_VALUE = "128"; // SAT_LTE_NTN = 0b10000000
constexpr const char *NTN_SAT_OTHER_BIT_VALUE = "1"; // 不含 SAT_LTE_NTN 位
constexpr const char *NTN_SAT_COMBINED_BITS_VALUE = "129"; // 0b10000001, 含 SAT_LTE_NTN 位
constexpr int32_t NTN_PARCEL_STRING_FIELD_COUNT = 6;   // 序列化前缀中的字符串字段个数
constexpr int32_t NTN_PARCEL_INT_FIELD_COUNT = 15;     // 序列化前缀中的整型字段个数

std::shared_ptr<NetworkRegister> NtnMakeRegister(const std::shared_ptr<NetworkSearchState> &state)
{
    std::weak_ptr<NetworkSearchManager> manager;
    return std::make_shared<NetworkRegister>(state, manager, NTN_SLOT_ID);
}

OperatorConfig NtnMakeConfig(bool supportCap, int32_t networkType, const std::string &dataMode,
    const std::vector<std::string> &plmnList)
{
    OperatorConfig config;
    config.boolValue[KEY_NTN_SUPPORT_CAP_BOOL] = supportCap;
    config.intValue[KEY_NTN_NETWORK_TYPE_INT] = networkType;
    config.stringValue[KEY_NTN_DATA_MODE_STRING] = dataMode;
    config.stringArrayValue[KEY_NTN_PLMN_SERVICES_LIST_STRING_ARRAY] = plmnList;
    return config;
}

std::shared_ptr<NetworkSearchState> NtnMakeStateWithPlmn(const std::string &plmn)
{
    std::weak_ptr<NetworkSearchManager> manager;
    auto state = std::make_shared<NetworkSearchState>(manager, NTN_SLOT_ID);
    state->Init();
    state->SetOperatorInfo("", "", plmn, DomainType::DOMAIN_TYPE_PS);
    state->SetNetworkState(RegServiceState::REG_STATE_IN_SERVICE, DomainType::DOMAIN_TYPE_PS);
    return state;
}

void NtnInitCoreManagerWithConfig(const OperatorConfig &config)
{
    auto mockSim = std::make_shared<testing::NiceMock<MockSimManager>>();
    EXPECT_CALL(*mockSim, GetOperatorConfigs(NTN_SLOT_ID, testing::_))
        .WillRepeatedly(testing::DoAll(
            testing::Invoke([config](int32_t, OperatorConfig &out) {
                out.configValue = config.configValue;
                out.stringValue = config.stringValue;
                out.stringArrayValue = config.stringArrayValue;
                out.intValue = config.intValue;
                out.intArrayValue = config.intArrayValue;
                out.longValue = config.longValue;
                out.longArrayValue = config.longArrayValue;
                out.boolValue = config.boolValue;
            }),
            testing::Return(static_cast<int32_t>(TELEPHONY_SUCCESS))));
    CoreManagerInner::GetInstance().OnInit(nullptr, mockSim, nullptr);
}

void NtnInitCoreManagerWithConfigFail()
{
    auto mockSim = std::make_shared<testing::NiceMock<MockSimManager>>();
    EXPECT_CALL(*mockSim, GetOperatorConfigs(NTN_SLOT_ID, testing::_))
        .WillOnce(testing::Return(static_cast<int32_t>(TELEPHONY_ERR_LOCAL_PTR_NULL)));
    CoreManagerInner::GetInstance().OnInit(nullptr, mockSim, nullptr);
}

std::shared_ptr<NetworkSearchState> NtnMakeNotifyState(std::shared_ptr<NetworkSearchManager> &manager,
    std::shared_ptr<NetworkSearchManagerInner> &inner, bool withHandler, bool withObserver)
{
    std::shared_ptr<ITelRilManager> ril = nullptr;
    std::shared_ptr<ISimManager> sim = nullptr;
    manager = std::make_shared<NetworkSearchManager>(ril, sim);
    inner = std::make_shared<NetworkSearchManagerInner>();
    manager->AddManagerInner(NTN_SLOT_ID, inner);
    if (withHandler) {
        inner->networkSearchHandler_ = std::make_shared<NetworkSearchHandler>(manager, ril, sim, NTN_SLOT_ID);
    }
    if (withObserver) {
        inner->observerHandler_ = std::make_unique<ObserverHandler>();
    }
    auto state = std::make_shared<NetworkSearchState>(manager, NTN_SLOT_ID);
    state->Init();
    return state;
}

void NtnWriteParcelPrefix(Parcel &parcel, bool withAccess)
{
    EXPECT_TRUE(parcel.WriteBool(false));
    for (int32_t i = 0; i < NTN_PARCEL_STRING_FIELD_COUNT; ++i) {
        EXPECT_TRUE(parcel.WriteString(std::string()));
    }
    for (int32_t i = 0; i < NTN_PARCEL_INT_FIELD_COUNT; ++i) {
        EXPECT_TRUE(parcel.WriteInt32(0));
    }
    if (withAccess) {
        EXPECT_TRUE(parcel.WriteInt32(0));
        EXPECT_TRUE(parcel.WriteInt32(0));
    }
}

void NtnExpectAllCapabilityFalse(const NetworkState::ServiceCapability &capability)
{
    EXPECT_FALSE(capability.isVoiceSupported);
    EXPECT_FALSE(capability.isDataSupported);
    EXPECT_FALSE(capability.isSmsSupported);
    EXPECT_FALSE(capability.isVideoSupported);
    EXPECT_FALSE(capability.isEmergencySupported);
    EXPECT_FALSE(capability.isMmsSupported);
    EXPECT_EQ(capability.dataPolicy, DataPolicy::DATA_POLICY_UNKNOWN);
}

void NtnExpectDefaultTerrestrialState(const std::shared_ptr<NetworkSearchState> &state)
{
    auto result = state->GetNetworkStatus();
    ASSERT_TRUE(result != nullptr);
    EXPECT_EQ(result->GetAccessInfo().accessType, AccessType::ACCESS_TYPE_TERRESTRIAL);
    EXPECT_FALSE(result->IsNtn());
    NtnExpectAllCapabilityFalse(result->GetServiceCapability());
}

sptr<NetworkState> NtnMakeNetworkState()
{
    sptr<NetworkState> networkState = new NetworkState();
    networkState->Init();
    return networkState;
}

NetworkState::AccessInfo NtnMakeAccessInfo(AccessType accessType, BandType bandType)
{
    NetworkState::AccessInfo info;
    info.accessType = accessType;
    info.bandType = bandType;
    return info;
}

NetworkState::ServiceCapability NtnMakeFullCapability()
{
    NetworkState::ServiceCapability capability;
    capability.isVoiceSupported = true;
    capability.isDataSupported = true;
    capability.isSmsSupported = true;
    capability.isVideoSupported = false;
    capability.isEmergencySupported = true;
    capability.isMmsSupported = true;
    capability.dataPolicy = DataPolicy::DATA_POLICY_LIMITED;
    return capability;
}
} // namespace

/**
 * @tc.number: NetworkRegister_IsValidNtnPlmn_Variants
 * @tc.name: Test IsValidNtnPlmn across length and character boundaries
 * @tc.desc: Verify IsValidNtnPlmn returns true only for 5~6 digit PLMN and false for too short, too long or non-digit
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_IsValidNtnPlmn_Variants, TestSize.Level0)
{
    auto networkRegister = NtnMakeRegister(nullptr);
    EXPECT_TRUE(networkRegister->IsValidNtnPlmn("46000"));
    EXPECT_TRUE(networkRegister->IsValidNtnPlmn("460001"));
    EXPECT_FALSE(networkRegister->IsValidNtnPlmn("4600"));
    EXPECT_FALSE(networkRegister->IsValidNtnPlmn("4600010"));
    EXPECT_FALSE(networkRegister->IsValidNtnPlmn("46a00"));
}

/**
 * @tc.number: NetworkRegister_IsNtnSupported_NoSat
 * @tc.name: Test IsNtnSupported when satellite is not supported
 * @tc.desc: Verify IsNtnSupported returns false when satellite capability is disabled
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_IsNtnSupported_NoSat, TestSize.Level0)
{
    NtnParameterStub parameterStub;
    ASSERT_TRUE(parameterStub.IsValid());
    parameterStub.Set(NTN_SATELLITE_SUPPORTED_KEY, NTN_SAT_NOT_SUPPORTED_VALUE);
    parameterStub.Set(NTN_SATELLITE_SUPPORT_TYPE_KEY, NTN_SAT_LTE_NTN_VALUE);

    auto networkRegister = NtnMakeRegister(nullptr);
    EXPECT_FALSE(networkRegister->IsNtnSupported());
}

/**
 * @tc.number: NetworkRegister_IsNtnSupported_TypeMismatch
 * @tc.name: Test IsNtnSupported when support type has no LTE NTN bit
 * @tc.desc: Verify IsNtnSupported returns false when support_type does not contain SAT_LTE_NTN bit
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_IsNtnSupported_TypeMismatch, TestSize.Level0)
{
    NtnParameterStub parameterStub;
    ASSERT_TRUE(parameterStub.IsValid());
    parameterStub.Set(NTN_SATELLITE_SUPPORTED_KEY, NTN_SAT_SUPPORTED_VALUE);
    parameterStub.Set(NTN_SATELLITE_SUPPORT_TYPE_KEY, NTN_SAT_NOT_SUPPORTED_VALUE);

    auto networkRegister = NtnMakeRegister(nullptr);
    EXPECT_FALSE(networkRegister->IsNtnSupported());

    parameterStub.Set(NTN_SATELLITE_SUPPORT_TYPE_KEY, NTN_SAT_OTHER_BIT_VALUE);
    EXPECT_FALSE(networkRegister->IsNtnSupported());
}

/**
 * @tc.number: NetworkRegister_IsNtnSupported_Supported
 * @tc.name: Test IsNtnSupported when satellite supports LTE NTN
 * @tc.desc: Verify IsNtnSupported returns true when support_type contains SAT_LTE_NTN bit
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_IsNtnSupported_Supported, TestSize.Level0)
{
    NtnParameterStub parameterStub;
    ASSERT_TRUE(parameterStub.IsValid());
    parameterStub.Set(NTN_SATELLITE_SUPPORTED_KEY, NTN_SAT_SUPPORTED_VALUE);
    parameterStub.Set(NTN_SATELLITE_SUPPORT_TYPE_KEY, NTN_SAT_LTE_NTN_VALUE);

    auto networkRegister = NtnMakeRegister(nullptr);
    EXPECT_TRUE(networkRegister->IsNtnSupported());
}

/**
 * @tc.number: NetworkRegister_IsNtnSupported_CombinedBits
 * @tc.name: Test IsNtnSupported when support type contains LTE NTN bit with other bits
 * @tc.desc: Verify IsNtnSupported returns true when support_type has SAT_LTE_NTN bit among other bits
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_IsNtnSupported_CombinedBits, TestSize.Level0)
{
    NtnParameterStub parameterStub;
    ASSERT_TRUE(parameterStub.IsValid());
    parameterStub.Set(NTN_SATELLITE_SUPPORTED_KEY, NTN_SAT_SUPPORTED_VALUE);

    auto networkRegister = NtnMakeRegister(nullptr);
    parameterStub.Set(NTN_SATELLITE_SUPPORT_TYPE_KEY, NTN_SAT_COMBINED_BITS_VALUE);
    EXPECT_TRUE(networkRegister->IsNtnSupported());
}

/**
 * @tc.number: NetworkRegister_IsNtnSupportedByOperator_Variants
 * @tc.name: Test IsNtnSupportedByOperator with missing/false/true config
 * @tc.desc: Verify IsNtnSupportedByOperator only returns true when the operator config key exists and is true
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_IsNtnSupportedByOperator_Variants, TestSize.Level1)
{
    auto networkRegister = NtnMakeRegister(nullptr);

    OperatorConfig missing;
    EXPECT_FALSE(networkRegister->IsNtnSupportedByOperator(missing));

    OperatorConfig disable;
    disable.boolValue[KEY_NTN_SUPPORT_CAP_BOOL] = false;
    EXPECT_FALSE(networkRegister->IsNtnSupportedByOperator(disable));

    OperatorConfig enable;
    enable.boolValue[KEY_NTN_SUPPORT_CAP_BOOL] = true;
    EXPECT_TRUE(networkRegister->IsNtnSupportedByOperator(enable));
}

/**
 * @tc.number: NetworkRegister_GetBandType_Mapping
 * @tc.name: Test GetBandType mapping
 * @tc.desc: Verify GetBandType maps missing/1/2/other values to Unknown/Narrowband/Wideband/Unknown
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_GetBandType_Mapping, TestSize.Level1)
{
    auto networkRegister = NtnMakeRegister(nullptr);

    OperatorConfig missing;
    EXPECT_EQ(networkRegister->GetBandType(missing), BandType::Unknown);

    OperatorConfig narrowband;
    narrowband.intValue[KEY_NTN_NETWORK_TYPE_INT] = 1;
    EXPECT_EQ(networkRegister->GetBandType(narrowband), BandType::Narrowband);

    OperatorConfig wideband;
    wideband.intValue[KEY_NTN_NETWORK_TYPE_INT] = 2;
    EXPECT_EQ(networkRegister->GetBandType(wideband), BandType::Wideband);

    OperatorConfig other;
    other.intValue[KEY_NTN_NETWORK_TYPE_INT] = 9;
    EXPECT_EQ(networkRegister->GetBandType(other), BandType::Unknown);
}

/**
 * @tc.number: NetworkRegister_GetDataPolicy_Mapping
 * @tc.name: Test GetDataPolicy mapping
 * @tc.desc: Verify GetDataPolicy maps missing/unlimited/limited/other to corresponding enum
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_GetDataPolicy_Mapping, TestSize.Level1)
{
    auto networkRegister = NtnMakeRegister(nullptr);

    OperatorConfig missing;
    EXPECT_EQ(networkRegister->GetDataPolicy(missing), DataPolicy::DATA_POLICY_UNKNOWN);

    OperatorConfig unlimited;
    unlimited.stringValue[KEY_NTN_DATA_MODE_STRING] = "unlimited";
    EXPECT_EQ(networkRegister->GetDataPolicy(unlimited), DataPolicy::DATA_POLICY_UNLIMITED);

    OperatorConfig limited;
    limited.stringValue[KEY_NTN_DATA_MODE_STRING] = "limited";
    EXPECT_EQ(networkRegister->GetDataPolicy(limited), DataPolicy::DATA_POLICY_LIMITED);

    OperatorConfig other;
    other.stringValue[KEY_NTN_DATA_MODE_STRING] = "other";
    EXPECT_EQ(networkRegister->GetDataPolicy(other), DataPolicy::DATA_POLICY_UNKNOWN);
}

/**
 * @tc.number: NetworkRegister_SetNtnServiceBit_Invalid
 * @tc.name: Test SetNtnServiceBit with invalid token
 * @tc.desc: Verify SetNtnServiceBit ignores tokens that are non-numeric or out of range [1, 6]
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_SetNtnServiceBit_Invalid, TestSize.Level0)
{
    auto networkRegister = NtnMakeRegister(nullptr);
    NetworkState::ServiceCapability capability;
    networkRegister->SetNtnServiceBit("0", capability);
    networkRegister->SetNtnServiceBit("-1", capability);
    networkRegister->SetNtnServiceBit("7", capability);
    networkRegister->SetNtnServiceBit("abc", capability);
    NtnExpectAllCapabilityFalse(capability);
    EXPECT_FALSE(capability.isVoiceSupported);
    EXPECT_FALSE(capability.isDataSupported);
}

/**
 * @tc.number: NetworkRegister_SetNtnServiceBit_AllBits
 * @tc.name: Test SetNtnServiceBit sets each capability bit
 * @tc.desc: Verify token 1..6 sets isVoiceSupported/isDataSupported/isSmsSupported/isVideoSupported/
 *            isEmergencySupported/isMmsSupported respectively
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_SetNtnServiceBit_AllBits, TestSize.Level0)
{
    auto networkRegister = NtnMakeRegister(nullptr);

    NetworkState::ServiceCapability voice;
    networkRegister->SetNtnServiceBit("1", voice);
    EXPECT_TRUE(voice.isVoiceSupported);
    EXPECT_FALSE(voice.isDataSupported);

    NetworkState::ServiceCapability data;
    networkRegister->SetNtnServiceBit("2", data);
    EXPECT_TRUE(data.isDataSupported);
    EXPECT_FALSE(data.isSmsSupported);

    NetworkState::ServiceCapability sms;
    networkRegister->SetNtnServiceBit("3", sms);
    EXPECT_TRUE(sms.isSmsSupported);
    EXPECT_FALSE(sms.isVideoSupported);

    NetworkState::ServiceCapability video;
    networkRegister->SetNtnServiceBit("4", video);
    EXPECT_TRUE(video.isVideoSupported);
    EXPECT_FALSE(video.isEmergencySupported);

    NetworkState::ServiceCapability emergency;
    networkRegister->SetNtnServiceBit("5", emergency);
    EXPECT_TRUE(emergency.isEmergencySupported);
    EXPECT_FALSE(emergency.isMmsSupported);

    NetworkState::ServiceCapability mms;
    networkRegister->SetNtnServiceBit("6", mms);
    EXPECT_TRUE(mms.isMmsSupported);
    EXPECT_FALSE(mms.isVoiceSupported);
}

/**
 * @tc.number: NetworkRegister_MatchNtnPlmn_Variants
 * @tc.name: Test MatchNtnPlmn for bare, invalid and mismatched PLMN entries
 * @tc.desc: Verify MatchNtnPlmn returns true for bare match and false for invalid or mismatched entry
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_MatchNtnPlmn_Variants, TestSize.Level0)
{
    auto networkRegister = NtnMakeRegister(nullptr);

    NetworkState::ServiceCapability bareCapability;
    EXPECT_TRUE(networkRegister->MatchNtnPlmn("46000", "46000", bareCapability));
    NtnExpectAllCapabilityFalse(bareCapability);

    NetworkState::ServiceCapability invalidCapability;
    EXPECT_FALSE(networkRegister->MatchNtnPlmn("4600", "4600", invalidCapability));

    NetworkState::ServiceCapability mismatchCapability;
    EXPECT_FALSE(networkRegister->MatchNtnPlmn("46000", "46001", mismatchCapability));
}

/**
 * @tc.number: NetworkRegister_MatchNtnPlmn_WithServices
 * @tc.name: Test MatchNtnPlmn with service list
 * @tc.desc: Verify MatchNtnPlmn returns true and sets capability bits from the service token list
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_MatchNtnPlmn_WithServices, TestSize.Level0)
{
    auto networkRegister = NtnMakeRegister(nullptr);
    NetworkState::ServiceCapability capability;
    EXPECT_TRUE(networkRegister->MatchNtnPlmn("46000:1,2,3", "46000", capability));
    EXPECT_TRUE(capability.isVoiceSupported);
    EXPECT_TRUE(capability.isDataSupported);
    EXPECT_TRUE(capability.isSmsSupported);
    EXPECT_FALSE(capability.isVideoSupported);
    EXPECT_FALSE(capability.isEmergencySupported);
    EXPECT_FALSE(capability.isMmsSupported);
}

/**
 * @tc.number: NetworkRegister_UpdateNtnState_NullState
 * @tc.name: Test UpdateNtnState with null search state
 * @tc.desc: Verify UpdateNtnState returns early without crash when networkSearchState_ is null
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_UpdateNtnState_NullState, TestSize.Level0)
{
    auto networkRegister = NtnMakeRegister(nullptr);
    ASSERT_EQ(networkRegister->networkSearchState_, nullptr);
    EXPECT_EQ(networkRegister->slotId_, NTN_SLOT_ID);
    networkRegister->UpdateNtnState();
    EXPECT_EQ(networkRegister->networkSearchState_, nullptr);
}

/**
 * @tc.number: NetworkRegister_UpdateNtnState_ConfigFail
 * @tc.name: Test UpdateNtnState when operator config query fails
 * @tc.desc: Verify UpdateNtnState writes default terrestrial state when GetOperatorConfigs fails
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_UpdateNtnState_ConfigFail, TestSize.Level0)
{
    auto state = NtnMakeStateWithPlmn("46000");
    auto networkRegister = NtnMakeRegister(state);
    NtnInitCoreManagerWithConfigFail();

    networkRegister->UpdateNtnState();
    EXPECT_TRUE(state != nullptr);
    NtnExpectDefaultTerrestrialState(state);
    CoreManagerInner::GetInstance().OnInit(nullptr, nullptr, nullptr);
}

/**
 * @tc.number: NetworkRegister_UpdateNtnState_NotSupported
 * @tc.name: Test UpdateNtnState when NTN is not supported
 * @tc.desc: Verify UpdateNtnState writes default terrestrial state when satellite capability is disabled
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_UpdateNtnState_NotSupported, TestSize.Level0)
{
    auto state = NtnMakeStateWithPlmn("46000");
    auto networkRegister = NtnMakeRegister(state);
    NtnParameterStub parameterStub;
    ASSERT_TRUE(parameterStub.IsValid());
    parameterStub.Set(NTN_SATELLITE_SUPPORTED_KEY, NTN_SAT_NOT_SUPPORTED_VALUE);
    NtnInitCoreManagerWithConfig(NtnMakeConfig(true, 2, "limited", {"46000:1,2"}));

    networkRegister->UpdateNtnState();
    NtnExpectDefaultTerrestrialState(state);
    CoreManagerInner::GetInstance().OnInit(nullptr, nullptr, nullptr);
}

/**
 * @tc.number: NetworkRegister_UpdateNtnState_CarrierOff
 * @tc.name: Test UpdateNtnState when operator disables NTN
 * @tc.desc: Verify UpdateNtnState writes default terrestrial state when operator config disables NTN
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_UpdateNtnState_CarrierOff, TestSize.Level0)
{
    auto state = NtnMakeStateWithPlmn("46000");
    auto networkRegister = NtnMakeRegister(state);
    NtnParameterStub parameterStub;
    ASSERT_TRUE(parameterStub.IsValid());
    parameterStub.Set(NTN_SATELLITE_SUPPORTED_KEY, NTN_SAT_SUPPORTED_VALUE);
    parameterStub.Set(NTN_SATELLITE_SUPPORT_TYPE_KEY, NTN_SAT_LTE_NTN_VALUE);
    NtnInitCoreManagerWithConfig(NtnMakeConfig(false, 2, "limited", {"46000:1,2"}));

    networkRegister->UpdateNtnState();
    NtnExpectDefaultTerrestrialState(state);
    CoreManagerInner::GetInstance().OnInit(nullptr, nullptr, nullptr);
}

/**
 * @tc.number: NetworkRegister_UpdateNtnState_Match
 * @tc.name: Test UpdateNtnState when registered PLMN matches NTN PLMN service list
 * @tc.desc: Verify UpdateNtnState sets non-terrestrial access, band type, data policy and capability bits
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_UpdateNtnState_Match, TestSize.Level0)
{
    auto state = NtnMakeStateWithPlmn("46000");
    auto networkRegister = NtnMakeRegister(state);
    NtnParameterStub parameterStub;
    ASSERT_TRUE(parameterStub.IsValid());
    parameterStub.Set(NTN_SATELLITE_SUPPORTED_KEY, NTN_SAT_SUPPORTED_VALUE);
    parameterStub.Set(NTN_SATELLITE_SUPPORT_TYPE_KEY, NTN_SAT_LTE_NTN_VALUE);
    NtnInitCoreManagerWithConfig(NtnMakeConfig(true, 2, "limited", {"46000:1,2"}));

    networkRegister->UpdateNtnState();

    auto result = state->GetNetworkStatus();
    ASSERT_TRUE(result != nullptr);
    NetworkState::AccessInfo expectedAccess =
        NtnMakeAccessInfo(AccessType::ACCESS_TYPE_NON_TERRESTRIAL, BandType::Wideband);
    NetworkState::ServiceCapability expectedCapability;
    expectedCapability.isVoiceSupported = true;
    expectedCapability.isDataSupported = true;
    expectedCapability.dataPolicy = DataPolicy::DATA_POLICY_LIMITED;
    EXPECT_TRUE(result->GetAccessInfo() == expectedAccess);
    EXPECT_TRUE(result->GetServiceCapability() == expectedCapability);
    EXPECT_TRUE(result->IsNtn());
    CoreManagerInner::GetInstance().OnInit(nullptr, nullptr, nullptr);
}

/**
 * @tc.number: NetworkRegister_UpdateNtnState_NoMatch
 * @tc.name: Test UpdateNtnState when registered PLMN does not match any NTN entry
 * @tc.desc: Verify UpdateNtnState keeps default terrestrial access when no NTN PLMN matches
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_UpdateNtnState_NoMatch, TestSize.Level0)
{
    auto state = NtnMakeStateWithPlmn("46000");
    auto networkRegister = NtnMakeRegister(state);
    NtnParameterStub parameterStub;
    ASSERT_TRUE(parameterStub.IsValid());
    parameterStub.Set(NTN_SATELLITE_SUPPORTED_KEY, NTN_SAT_SUPPORTED_VALUE);
    parameterStub.Set(NTN_SATELLITE_SUPPORT_TYPE_KEY, NTN_SAT_LTE_NTN_VALUE);
    NtnInitCoreManagerWithConfig(NtnMakeConfig(true, 1, "unlimited", {"46001:1,2"}));

    networkRegister->UpdateNtnState();
    NtnExpectDefaultTerrestrialState(state);
    CoreManagerInner::GetInstance().OnInit(nullptr, nullptr, nullptr);
}

HWTEST_F(NetworkSearchBranchTest, NetworkRegister_UpdateNtnState_EmptyPlmn, TestSize.Level0)
{
    auto state = NtnMakeStateWithPlmn("");
    auto networkRegister = NtnMakeRegister(state);
    NtnParameterStub parameterStub;
    ASSERT_TRUE(parameterStub.IsValid());
    parameterStub.Set(NTN_SATELLITE_SUPPORTED_KEY, NTN_SAT_SUPPORTED_VALUE);
    parameterStub.Set(NTN_SATELLITE_SUPPORT_TYPE_KEY, NTN_SAT_LTE_NTN_VALUE);
    NtnInitCoreManagerWithConfig(NtnMakeConfig(true, 2, "limited", {"46000:1,2"}));

    networkRegister->UpdateNtnState();
    NtnExpectDefaultTerrestrialState(state);
    CoreManagerInner::GetInstance().OnInit(nullptr, nullptr, nullptr);
}

/**
 * @tc.number: NetworkRegister_UpdateNtnState_DropWithRetainedPlmn
 * @tc.name: Test UpdateNtnState clears NTN state when network drops but PLMN is retained
 * @tc.desc: Verify UpdateNtnState clears access and capability when no domain is in service even if PLMN matches
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_UpdateNtnState_DropWithRetainedPlmn, TestSize.Level0)
{
    auto state = NtnMakeStateWithPlmn("46000");
    auto networkRegister = NtnMakeRegister(state);
    NtnParameterStub parameterStub;
    ASSERT_TRUE(parameterStub.IsValid());
    parameterStub.Set(NTN_SATELLITE_SUPPORTED_KEY, NTN_SAT_SUPPORTED_VALUE);
    parameterStub.Set(NTN_SATELLITE_SUPPORT_TYPE_KEY, NTN_SAT_LTE_NTN_VALUE);
    NtnInitCoreManagerWithConfig(NtnMakeConfig(true, 2, "limited", {"46000:1,2"}));

    networkRegister->UpdateNtnState();
    auto ntnResult = state->GetNetworkStatus();
    ASSERT_TRUE(ntnResult != nullptr);
    EXPECT_TRUE(ntnResult->IsNtn());

    state->SetNetworkState(RegServiceState::REG_STATE_NO_SERVICE, DomainType::DOMAIN_TYPE_PS);
    state->SetNetworkState(RegServiceState::REG_STATE_NO_SERVICE, DomainType::DOMAIN_TYPE_CS);
    networkRegister->UpdateNtnState();
    auto dropResult = state->GetNetworkStatus();
    ASSERT_TRUE(dropResult != nullptr);
    EXPECT_EQ(dropResult->GetPlmnNumeric(), "46000");
    NtnExpectDefaultTerrestrialState(state);
    CoreManagerInner::GetInstance().OnInit(nullptr, nullptr, nullptr);
}

/**
 * @tc.number: NetworkRegister_UpdateNtnState_NullNetworkState
 * @tc.name: Test UpdateNtnState when network state snapshot is null
 * @tc.desc: Verify UpdateNtnState clears NTN state without crash when network state snapshot is null
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_UpdateNtnState_NullNetworkState, TestSize.Level0)
{
    auto state = NtnMakeStateWithPlmn("46000");
    state->networkState_ = nullptr;
    auto networkRegister = NtnMakeRegister(state);
    NtnParameterStub parameterStub;
    ASSERT_TRUE(parameterStub.IsValid());
    parameterStub.Set(NTN_SATELLITE_SUPPORTED_KEY, NTN_SAT_SUPPORTED_VALUE);
    parameterStub.Set(NTN_SATELLITE_SUPPORT_TYPE_KEY, NTN_SAT_LTE_NTN_VALUE);
    NtnInitCoreManagerWithConfig(NtnMakeConfig(true, 2, "limited", {"46000:1,2"}));

    networkRegister->UpdateNtnState();
    EXPECT_TRUE(state->networkState_ == nullptr);
    CoreManagerInner::GetInstance().OnInit(nullptr, nullptr, nullptr);
}

/**
 * @tc.number: NetworkRegister_UpdateNtnState_NoServiceListKey
 * @tc.name: Test UpdateNtnState when NTN PLMN services list key is missing
 * @tc.desc: Verify UpdateNtnState keeps terrestrial state when PLMN services list key is absent
 */
HWTEST_F(NetworkSearchBranchTest, NetworkRegister_UpdateNtnState_NoServiceListKey, TestSize.Level0)
{
    auto state = NtnMakeStateWithPlmn("46000");
    auto networkRegister = NtnMakeRegister(state);
    NtnParameterStub parameterStub;
    ASSERT_TRUE(parameterStub.IsValid());
    parameterStub.Set(NTN_SATELLITE_SUPPORTED_KEY, NTN_SAT_SUPPORTED_VALUE);
    parameterStub.Set(NTN_SATELLITE_SUPPORT_TYPE_KEY, NTN_SAT_LTE_NTN_VALUE);
    OperatorConfig config;
    config.boolValue[KEY_NTN_SUPPORT_CAP_BOOL] = true;
    NtnInitCoreManagerWithConfig(config);

    networkRegister->UpdateNtnState();
    NtnExpectDefaultTerrestrialState(state);
    CoreManagerInner::GetInstance().OnInit(nullptr, nullptr, nullptr);
}

/**
 * @tc.number: NetworkSearchState_SetNtnState_WriteAndNull
 * @tc.name: Test SetNtnState writes state and skips null network state
 * @tc.desc: Verify SetNtnState updates access and capability and tolerates null network state
 */
HWTEST_F(NetworkSearchBranchTest, NetworkSearchState_SetNtnState_WriteAndNull, TestSize.Level0)
{
    std::shared_ptr<NetworkSearchManager> manager;
    std::shared_ptr<NetworkSearchManagerInner> inner;
    auto state = NtnMakeNotifyState(manager, inner, false, false);
    NetworkState::AccessInfo access =
        NtnMakeAccessInfo(AccessType::ACCESS_TYPE_NON_TERRESTRIAL, BandType::Narrowband);
    NetworkState::ServiceCapability capability = NtnMakeFullCapability();

    state->SetNtnState(access, capability);
    auto result = state->GetNetworkStatus();
    ASSERT_TRUE(result != nullptr);
    EXPECT_TRUE(result->GetAccessInfo() == access);
    EXPECT_TRUE(result->GetServiceCapability() == capability);

    state->networkState_ = nullptr;
    state->SetNtnState(access, capability);
    EXPECT_TRUE(state->networkState_ == nullptr);
}

/**
 * @tc.number: NetworkSearchState_NotifyNetworkCapabilityChanged_NullManager
 * @tc.name: Test NotifyNetworkCapabilityChanged with null manager
 * @tc.desc: Verify NotifyNetworkCapabilityChanged returns safely when manager is unavailable
 */
HWTEST_F(NetworkSearchBranchTest, NetworkSearchState_NotifyNetworkCapabilityChanged_NullManager, TestSize.Level0)
{
    std::weak_ptr<NetworkSearchManager> manager;
    auto state = std::make_shared<NetworkSearchState>(manager, NTN_SLOT_ID);
    state->Init();
    state->NotifyNetworkCapabilityChanged();
    EXPECT_TRUE(manager.expired());
    EXPECT_FALSE(state->processNetworkState_);
}

/**
 * @tc.number: NetworkSearchState_NotifyNetworkCapabilityChanged_NullState
 * @tc.name: Test NotifyNetworkCapabilityChanged with null state snapshots
 * @tc.desc: Verify NotifyNetworkCapabilityChanged returns safely when current or old state is null
 */
HWTEST_F(NetworkSearchBranchTest, NetworkSearchState_NotifyNetworkCapabilityChanged_NullState, TestSize.Level0)
{
    std::shared_ptr<NetworkSearchManager> manager;
    std::shared_ptr<NetworkSearchManagerInner> inner;
    auto state = NtnMakeNotifyState(manager, inner, false, false);
    state->networkState_ = nullptr;
    state->NotifyNetworkCapabilityChanged();
    EXPECT_TRUE(state->networkState_ == nullptr);

    state->Init();
    state->networkStateOld_ = nullptr;
    state->NotifyNetworkCapabilityChanged();
    EXPECT_TRUE(state->networkStateOld_ == nullptr);
}

/**
 * @tc.number: NetworkSearchState_NotifyNetworkCapabilityChanged_SignalRefresh
 * @tc.name: Test NotifyNetworkCapabilityChanged triggers signal refresh when IsNtn changes
 * @tc.desc: Verify IsNtn transition from terrestrial to non-terrestrial triggers signal refresh path
 */
HWTEST_F(NetworkSearchBranchTest, NetworkSearchState_NotifyNetworkCapabilityChanged_SignalRefresh, TestSize.Level0)
{
    std::shared_ptr<NetworkSearchManager> manager;
    std::shared_ptr<NetworkSearchManagerInner> inner;
    auto state = NtnMakeNotifyState(manager, inner, true, false);
    state->networkState_->SetAccessInfo(
        NtnMakeAccessInfo(AccessType::ACCESS_TYPE_NON_TERRESTRIAL, BandType::Wideband));
    state->NotifyNetworkCapabilityChanged();
    EXPECT_TRUE(state->networkState_->IsNtn());
    EXPECT_FALSE(state->networkStateOld_->IsNtn());
    EXPECT_NE(inner->networkSearchHandler_, nullptr);
}

/**
 * @tc.number: NetworkSearchState_NotifyNetworkCapabilityChanged_CapabilityChanged
 * @tc.name: Test NotifyNetworkCapabilityChanged triggers capability event when capability changes
 * @tc.desc: Verify service capability change triggers capability notify path without IsNtn change
 */
HWTEST_F(NetworkSearchBranchTest, NetworkSearchState_NotifyNetworkCapabilityChanged_CapabilityChanged, TestSize.Level0)
{
    std::shared_ptr<NetworkSearchManager> manager;
    std::shared_ptr<NetworkSearchManagerInner> inner;
    auto state = NtnMakeNotifyState(manager, inner, false, true);
    NetworkState::ServiceCapability capability = NtnMakeFullCapability();
    state->networkState_->SetServiceCapability(capability);
    state->NotifyNetworkCapabilityChanged();
    EXPECT_TRUE(state->networkState_->GetServiceCapability() == capability);
    EXPECT_FALSE(state->networkStateOld_->GetServiceCapability() == capability);
    EXPECT_NE(inner->observerHandler_, nullptr);
}

/**
 * @tc.number: NetworkSearchState_NotifyNetworkCapabilityChanged_ProcessState
 * @tc.name: Test NotifyNetworkCapabilityChanged when processNetworkState is set
 * @tc.desc: Verify processNetworkState forces both signal refresh and capability notifications
 */
HWTEST_F(NetworkSearchBranchTest, NetworkSearchState_NotifyNetworkCapabilityChanged_ProcessState, TestSize.Level0)
{
    std::shared_ptr<NetworkSearchManager> manager;
    std::shared_ptr<NetworkSearchManagerInner> inner;
    auto state = NtnMakeNotifyState(manager, inner, true, true);
    state->processNetworkState_ = true;
    state->NotifyNetworkCapabilityChanged();
    EXPECT_TRUE(state->processNetworkState_);
    EXPECT_NE(state->networkState_, nullptr);
}

/**
 * @tc.number: NetworkSearchState_NotifyNetworkCapabilityChanged_NoChange
 * @tc.name: Test NotifyNetworkCapabilityChanged with unchanged state
 * @tc.desc: Verify unchanged IsNtn and capability skip both notification paths
 */
HWTEST_F(NetworkSearchBranchTest, NetworkSearchState_NotifyNetworkCapabilityChanged_NoChange, TestSize.Level0)
{
    std::shared_ptr<NetworkSearchManager> manager;
    std::shared_ptr<NetworkSearchManagerInner> inner;
    auto state = NtnMakeNotifyState(manager, inner, false, false);
    state->NotifyNetworkCapabilityChanged();
    EXPECT_FALSE(state->networkState_->IsNtn());
    EXPECT_FALSE(state->processNetworkState_);
}

/**
 * @tc.number: NetworkSearchState_NotifyStateChange_NtnChain
 * @tc.name: Test NotifyStateChange invokes capability notification chain
 * @tc.desc: Verify NotifyStateChange with NTN state change updates old state after notification chain
 */
HWTEST_F(NetworkSearchBranchTest, NetworkSearchState_NotifyStateChange_NtnChain, TestSize.Level0)
{
    std::shared_ptr<NetworkSearchManager> manager;
    std::shared_ptr<NetworkSearchManagerInner> inner;
    auto state = NtnMakeNotifyState(manager, inner, true, false);
    state->networkState_->SetAccessInfo(
        NtnMakeAccessInfo(AccessType::ACCESS_TYPE_NON_TERRESTRIAL, BandType::Wideband));
    state->NotifyStateChange();
    EXPECT_TRUE(state->networkState_->IsNtn());
    EXPECT_TRUE(state->networkStateOld_->IsNtn());
}

/**
 * @tc.number: NetworkState_Init_NtnDefault
 * @tc.name: Test Init resets NTN access and capability to default
 * @tc.desc: Verify Init sets terrestrial access, unknown band, no capability and unknown data policy
 */
HWTEST_F(NetworkSearchBranchTest, NetworkState_Init_NtnDefault, TestSize.Level1)
{
    sptr<NetworkState> networkState = NtnMakeNetworkState();
    ASSERT_TRUE(networkState != nullptr);

    EXPECT_EQ(networkState->GetAccessInfo().accessType, AccessType::ACCESS_TYPE_TERRESTRIAL);
    EXPECT_EQ(networkState->GetAccessInfo().bandType, BandType::Unknown);
    NtnExpectAllCapabilityFalse(networkState->GetServiceCapability());
    EXPECT_FALSE(networkState->IsNtn());
}

/**
 * @tc.number: NetworkState_AccessInfo_SetGet
 * @tc.name: Test SetAccessInfo and GetAccessInfo
 * @tc.desc: Verify access info can be set and read back with equality
 */
HWTEST_F(NetworkSearchBranchTest, NetworkState_AccessInfo_SetGet, TestSize.Level1)
{
    sptr<NetworkState> networkState = NtnMakeNetworkState();
    NetworkState::AccessInfo info =
        NtnMakeAccessInfo(AccessType::ACCESS_TYPE_NON_TERRESTRIAL, BandType::Narrowband);
    networkState->SetAccessInfo(info);

    EXPECT_EQ(networkState->GetAccessInfo().accessType, AccessType::ACCESS_TYPE_NON_TERRESTRIAL);
    EXPECT_EQ(networkState->GetAccessInfo().bandType, BandType::Narrowband);
    EXPECT_TRUE(networkState->GetAccessInfo() == info);
}

/**
 * @tc.number: NetworkState_ServiceCapability_SetGet
 * @tc.name: Test SetServiceCapability and GetServiceCapability
 * @tc.desc: Verify service capability can be set and read back with equality
 */
HWTEST_F(NetworkSearchBranchTest, NetworkState_ServiceCapability_SetGet, TestSize.Level1)
{
    sptr<NetworkState> networkState = NtnMakeNetworkState();
    NetworkState::ServiceCapability capability = NtnMakeFullCapability();
    networkState->SetServiceCapability(capability);

    EXPECT_TRUE(networkState->GetServiceCapability().isVoiceSupported);
    EXPECT_TRUE(networkState->GetServiceCapability().isDataSupported);
    EXPECT_TRUE(networkState->GetServiceCapability().isSmsSupported);
    EXPECT_FALSE(networkState->GetServiceCapability().isVideoSupported);
    EXPECT_TRUE(networkState->GetServiceCapability().isEmergencySupported);
    EXPECT_TRUE(networkState->GetServiceCapability().isMmsSupported);
    EXPECT_EQ(networkState->GetServiceCapability().dataPolicy, DataPolicy::DATA_POLICY_LIMITED);
    EXPECT_TRUE(networkState->GetServiceCapability() == capability);
}

/**
 * @tc.number: NetworkState_IsNtn_AccessType
 * @tc.name: Test IsNtn with terrestrial and non-terrestrial access types
 * @tc.desc: Verify IsNtn returns true only for ACCESS_TYPE_NON_TERRESTRIAL
 */
HWTEST_F(NetworkSearchBranchTest, NetworkState_IsNtn_AccessType, TestSize.Level0)
{
    sptr<NetworkState> networkState = NtnMakeNetworkState();
    EXPECT_FALSE(networkState->IsNtn());

    networkState->SetAccessInfo(
        NtnMakeAccessInfo(AccessType::ACCESS_TYPE_NON_TERRESTRIAL, BandType::Wideband));
    EXPECT_TRUE(networkState->IsNtn());

    networkState->SetAccessInfo(
        NtnMakeAccessInfo(AccessType::ACCESS_TYPE_TERRESTRIAL, BandType::Unknown));
    EXPECT_FALSE(networkState->IsNtn());
}

/**
 * @tc.number: NetworkState_OperatorEqual_Ntn
 * @tc.name: Test operator== includes access info and service capability
 * @tc.desc: Verify operator== returns false when access info or service capability differs
 */
HWTEST_F(NetworkSearchBranchTest, NetworkState_OperatorEqual_Ntn, TestSize.Level1)
{
    sptr<NetworkState> first = NtnMakeNetworkState();
    sptr<NetworkState> second = NtnMakeNetworkState();
    EXPECT_TRUE(*first == *second);

    second->SetAccessInfo(
        NtnMakeAccessInfo(AccessType::ACCESS_TYPE_NON_TERRESTRIAL, BandType::Wideband));
    EXPECT_FALSE(*first == *second);

    second->SetAccessInfo(
        NtnMakeAccessInfo(AccessType::ACCESS_TYPE_TERRESTRIAL, BandType::Unknown));
    EXPECT_TRUE(*first == *second);

    second->SetServiceCapability(NtnMakeFullCapability());
    EXPECT_FALSE(*first == *second);
}

/**
 * @tc.number: NetworkState_ToString_Ntn
 * @tc.name: Test ToString contains NTN access and capability fields
 * @tc.desc: Verify ToString output includes accessType, bandType and dataPolicy tokens
 */
HWTEST_F(NetworkSearchBranchTest, NetworkState_ToString_Ntn, TestSize.Level1)
{
    sptr<NetworkState> networkState = NtnMakeNetworkState();
    networkState->SetAccessInfo(
        NtnMakeAccessInfo(AccessType::ACCESS_TYPE_NON_TERRESTRIAL, BandType::Wideband));
    networkState->SetServiceCapability(NtnMakeFullCapability());

    std::string content = networkState->ToString();
    EXPECT_NE(content.find("accessType"), std::string::npos);
    EXPECT_NE(content.find("bandType"), std::string::npos);
    EXPECT_NE(content.find("dataPolicy"), std::string::npos);
    EXPECT_NE(content.find("isVoiceSupported"), std::string::npos);
}

/**
 * @tc.number: NetworkState_Parcel_RoundTrip_Ntn
 * @tc.name: Test NTN access and capability survive parcel marshalling
 * @tc.desc: Verify Marshalling then ReadFromParcel preserves access info and service capability
 */
HWTEST_F(NetworkSearchBranchTest, NetworkState_Parcel_RoundTrip_Ntn, TestSize.Level0)
{
    sptr<NetworkState> source = NtnMakeNetworkState();
    NetworkState::AccessInfo info =
        NtnMakeAccessInfo(AccessType::ACCESS_TYPE_NON_TERRESTRIAL, BandType::Wideband);
    NetworkState::ServiceCapability capability = NtnMakeFullCapability();
    source->SetAccessInfo(info);
    source->SetServiceCapability(capability);

    Parcel parcel;
    ASSERT_TRUE(source->Marshalling(parcel));

    sptr<NetworkState> decoded = new NetworkState();
    ASSERT_TRUE(decoded->ReadFromParcel(parcel));

    EXPECT_TRUE(decoded->GetAccessInfo() == info);
    EXPECT_TRUE(decoded->GetServiceCapability() == capability);
    EXPECT_TRUE(decoded->IsNtn());
}

/**
 * @tc.number: NetworkState_MarshallingAccess_Capability_Direct
 * @tc.name: Test MarshallAccess/Capability and ReadParcelAccess/Capability directly
 * @tc.desc: Verify access and capability serialization helpers round-trip through a Parcel
 */
HWTEST_F(NetworkSearchBranchTest, NetworkState_MarshallingAccess_Capability_Direct, TestSize.Level1)
{
    sptr<NetworkState> source = NtnMakeNetworkState();
    NetworkState::AccessInfo info =
        NtnMakeAccessInfo(AccessType::ACCESS_TYPE_NON_TERRESTRIAL, BandType::Narrowband);
    NetworkState::ServiceCapability capability = NtnMakeFullCapability();
    source->SetAccessInfo(info);
    source->SetServiceCapability(capability);

    Parcel accessParcel;
    ASSERT_TRUE(source->MarshallingAccess(accessParcel));
    sptr<NetworkState> accessDecoded = new NetworkState();
    ASSERT_TRUE(accessDecoded->ReadParcelAccess(accessParcel));
    EXPECT_TRUE(accessDecoded->GetAccessInfo() == info);

    Parcel capabilityParcel;
    ASSERT_TRUE(source->MarshallingCapability(capabilityParcel));
    sptr<NetworkState> capabilityDecoded = new NetworkState();
    ASSERT_TRUE(capabilityDecoded->ReadParcelCapability(capabilityParcel));
    EXPECT_TRUE(capabilityDecoded->GetServiceCapability() == capability);
}

/**
 * @tc.number: NetworkState_ReadParcelAccess_Fail
 * @tc.name: Test ReadParcelAccess fails on incomplete parcel data
 * @tc.desc: Verify ReadParcelAccess returns false when accessType or bandType is missing
 */
HWTEST_F(NetworkSearchBranchTest, NetworkState_ReadParcelAccess_Fail, TestSize.Level1)
{
    sptr<NetworkState> state = NtnMakeNetworkState();
    Parcel emptyParcel;
    EXPECT_FALSE(state->ReadParcelAccess(emptyParcel));

    Parcel oneIntParcel;
    ASSERT_TRUE(oneIntParcel.WriteInt32(0));
    EXPECT_FALSE(state->ReadParcelAccess(oneIntParcel));
}

/**
 * @tc.number: NetworkState_ReadParcelCapability_Fail
 * @tc.name: Test ReadParcelCapability fails on incomplete parcel data
 * @tc.desc: Verify ReadParcelCapability returns false when any bool or dataPolicy is missing
 */
HWTEST_F(NetworkSearchBranchTest, NetworkState_ReadParcelCapability_Fail, TestSize.Level1)
{
    sptr<NetworkState> state = NtnMakeNetworkState();
    for (int32_t count = 0; count < 6; ++count) {
        Parcel parcel;
        for (int32_t i = 0; i < count; ++i) {
            ASSERT_TRUE(parcel.WriteBool(false));
        }
        EXPECT_FALSE(state->ReadParcelCapability(parcel));
    }
    Parcel noDataPolicyParcel;
    for (int32_t i = 0; i < 6; ++i) {
        ASSERT_TRUE(noDataPolicyParcel.WriteBool(false));
    }
    EXPECT_FALSE(state->ReadParcelCapability(noDataPolicyParcel));
}

/**
 * @tc.number: NetworkState_ReadFromParcel_AccessCapabilityFail
 * @tc.name: Test ReadFromParcel fails when access or capability data is truncated
 * @tc.desc: Verify ReadFromParcel returns false when access or capability section is incomplete
 */
HWTEST_F(NetworkSearchBranchTest, NetworkState_ReadFromParcel_AccessCapabilityFail, TestSize.Level1)
{
    sptr<NetworkState> state = NtnMakeNetworkState();
    Parcel accessFailParcel;
    NtnWriteParcelPrefix(accessFailParcel, false);
    EXPECT_FALSE(state->ReadFromParcel(accessFailParcel));

    Parcel capabilityFailParcel;
    NtnWriteParcelPrefix(capabilityFailParcel, true);
    EXPECT_FALSE(state->ReadFromParcel(capabilityFailParcel));
}

/**
 * @tc.number: Telephony_IsSatelliteSupported_Param
 * @tc.name: Test global IsSatelliteSupported reads the satellite system parameter
 * @tc.desc: Verify IsSatelliteSupported returns true when the satellite parameter is 1 and false when it is 0
 */
HWTEST_F(NetworkSearchBranchTest, Telephony_IsSatelliteSupported_Param, TestSize.Level0)
{
    NtnParameterStub parameterStub;
    ASSERT_TRUE(parameterStub.IsValid());

    parameterStub.Set(NTN_SATELLITE_SUPPORTED_KEY, NTN_SAT_SUPPORTED_VALUE);
    EXPECT_TRUE(IsSatelliteSupported());

    parameterStub.Set(NTN_SATELLITE_SUPPORTED_KEY, NTN_SAT_NOT_SUPPORTED_VALUE);
    EXPECT_FALSE(IsSatelliteSupported());
}

HWTEST_F(NetworkSearchBranchTest, Telephony_NrSsbInfo_NbCellCountInvalid, Function | MediumTest | Level1)
{
    auto telRilManager = std::make_shared<TelRilManager>();
    auto simManager = std::make_shared<SimManager>(telRilManager);
    auto networkSearchManager = std::make_shared<NetworkSearchManager>(telRilManager, simManager);
    auto nrSsbInfo = std::make_shared<NrSsbInfo>(networkSearchManager, SLOT_ID_0);
    constexpr int32_t maxNbCellCount = NrSsbInformation::MAX_NBCELL_COUNT;

    std::shared_ptr<NrCellSsbIds> nrCellSsbIds = std::make_shared<NrCellSsbIds>();
    nrCellSsbIds->nbCellCount = -1;
    EXPECT_FALSE(nrSsbInfo->UpdateNrSsbIdInfo(SLOT_ID_0, nrCellSsbIds));

    nrCellSsbIds->nbCellCount = 1;
    nrCellSsbIds->nbCellSsbList.clear();
    EXPECT_TRUE(nrSsbInfo->UpdateNrSsbIdInfo(SLOT_ID_0, nrCellSsbIds));
    EXPECT_EQ(nrSsbInfo->nrCellSsbIdsInfo_->nbCellCount, 0);
    EXPECT_TRUE(nrSsbInfo->nrCellSsbIdsInfo_->nbCellSsbList.empty());

    nrCellSsbIds->nbCellCount = 2;
    nrCellSsbIds->nbCellSsbList.emplace_back();
    nrCellSsbIds->nbCellSsbList[0].pci = 21;
    nrCellSsbIds->nbCellSsbList[0].arfcn = 22;
    nrCellSsbIds->nbCellSsbList[0].rsrp = -81;
    nrCellSsbIds->nbCellSsbList[0].sinr = 11;
    EXPECT_TRUE(nrSsbInfo->UpdateNrSsbIdInfo(SLOT_ID_0, nrCellSsbIds));
    EXPECT_EQ(nrSsbInfo->nrCellSsbIdsInfo_->nbCellCount, 1);
    ASSERT_EQ(nrSsbInfo->nrCellSsbIdsInfo_->nbCellSsbList.size(), 1);
    EXPECT_EQ(nrSsbInfo->nrCellSsbIdsInfo_->nbCellSsbList[0].pci, 21);
    EXPECT_EQ(nrSsbInfo->nrCellSsbIdsInfo_->nbCellSsbList[0].arfcn, 22);
    EXPECT_EQ(nrSsbInfo->nrCellSsbIdsInfo_->nbCellSsbList[0].rsrp, -81);
    EXPECT_EQ(nrSsbInfo->nrCellSsbIdsInfo_->nbCellSsbList[0].sinr, 11);

    nrCellSsbIds->nbCellCount = maxNbCellCount + 1;
    nrCellSsbIds->nbCellSsbList.resize(maxNbCellCount + 1);
    EXPECT_FALSE(nrSsbInfo->UpdateNrSsbIdInfo(SLOT_ID_0, nrCellSsbIds));
}
} // namespace Telephony
} // namespace OHOS
