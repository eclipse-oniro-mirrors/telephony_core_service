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

#include "network_search_manager_test.h"

#include "cell_info.h"
#include "cell_location.h"
#include "common_event_manager.h"
#include "common_event_support.h"
#include "core_manager_inner.h"
#include "core_service_client.h"
#include "csim_file_controller.h"
#include "gtest/gtest.h"
#include "tel_ril_base_parcel.h"
#include "icc_file.h"
#include "icc_file_controller.h"
#include "icc_operator_rule.h"
#include "ims_core_service_callback_proxy.h"
#include "ims_core_service_callback_stub.h"
#include "ims_core_service_proxy.h"
#include "ims_reg_info_callback_proxy.h"
#include "isim_file_controller.h"
#include "multi_sim_controller.h"
#include "multi_sim_monitor.h"
#include "network_register.h"
#include "network_search_manager.h"
#include "network_search_state.h"
#include "operator_matching_rule.h"
#include "operator_name.h"
#include "radio_protocol_controller.h"
#include "ruim_file_controller.h"
#include "sim_file_controller.h"
#include "sim_file_manager.h"
#include "sim_manager.h"
#include "sim_number_decode.h"
#include "sim_rdb_helper.h"
#include "sim_sms_controller.h"
#include "sim_state_manager.h"
#include "sim_utils.h"
#include "stk_controller.h"
#include "stk_manager.h"
#include "tag_service.h"
#include "tel_ril_manager.h"
#include "telephony_errors.h"
#include "telephony_hisysevent.h"
#include "telephony_log_wrapper.h"
#include "usim_file_controller.h"
#include "telephony_data_helper.h"
#include "sim_data.h"
#include "accesstoken_kit.h"
#include "token_setproc.h"
#include "nativetoken_kit.h"
#include "ims_reg_info_callback_stub.h"
#include "emc_rescue_net_info_callback_stub.h"
#include "emc_rescue_mode_observer.h"

namespace OHOS {
namespace Telephony {
using namespace testing::ext;

namespace {
const int32_t SLOT_ID_0 = 0;
const int32_t SLOT_ID_1 = 1;
constexpr int32_t LTE_RSSI_GOOD = -80;
constexpr int32_t SLEEP_TIME_SECONDS = 3;

std::shared_ptr<NetworkSearchManager> MakeManager(std::shared_ptr<ITelRilManager> ril = nullptr)
{
    std::shared_ptr<ISimManager> sim = nullptr;
    return std::make_shared<NetworkSearchManager>(ril, sim);
}

std::shared_ptr<NetworkSearchManagerInner> AddInner(const std::shared_ptr<NetworkSearchManager> &manager,
    int32_t slotId)
{
    auto inner = std::make_shared<NetworkSearchManagerInner>();
    manager->AddManagerInner(slotId, inner);
    return inner;
}

std::shared_ptr<NetworkSearchHandler> AddHandler(const std::shared_ptr<NetworkSearchManager> &manager,
    const std::shared_ptr<NetworkSearchManagerInner> &inner, std::shared_ptr<ITelRilManager> ril, int32_t slotId)
{
    std::shared_ptr<ISimManager> sim = nullptr;
    inner->networkSearchHandler_ = std::make_shared<NetworkSearchHandler>(manager, ril, sim, slotId);
    return inner->networkSearchHandler_;
}
} // namespace

class NetworkSearchBranchTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp();
    void TearDown();
};

void NetworkSearchBranchTest::TearDownTestCase()
{
    sleep(SLEEP_TIME_SECONDS);
}

void NetworkSearchBranchTest::SetUp() {}

void NetworkSearchBranchTest::TearDown() {}

void NetworkSearchBranchTest::SetUpTestCase()
{
    constexpr int permissionNum = 2;
    const char *perms[permissionNum] = {"ohos.permission.GET_TELEPHONY_STATE",
        "ohos.permission.SET_TELEPHONY_STATE"};
    NativeTokenInfoParams infoInstance = {.dcapsNum = 0, .permsNum = permissionNum, .aclsNum = 0, .dcaps = nullptr,
        .perms = perms, .acls = nullptr, .processName = "NetworkSearchBranchTest", .aplStr = "system_basic",
    };
    uint64_t tokenId = GetAccessTokenId(&infoInstance);
    SetSelfTokenID(tokenId);
    auto result = Security::AccessToken::AccessTokenKit::ReloadNativeTokenInfo();
    EXPECT_EQ(result, Security::AccessToken::RET_SUCCESS);
}

class ImsRegInfoCallbackTest : public ImsRegInfoCallbackStub {
public:
    int32_t OnImsRegInfoChanged(int32_t slotId, ImsServiceType imsSrvType, const ImsRegInfo &info) override;
};

int32_t ImsRegInfoCallbackTest::OnImsRegInfoChanged(int32_t slotId, ImsServiceType imsSrvType, const ImsRegInfo &info)
{
    TELEPHONY_LOGI("slotId: %{public}d, imsSrvType: %{public}d, ImsRegState: %{public}d, ImsRegTech: %{public}d",
        slotId, imsSrvType, info.imsRegState, info.imsRegTech);
    return TELEPHONY_SUCCESS;
}

class EmcRescueNetInfoCallbackTest : public EmcRescueNetInfoCallbackStub {
public:
    int32_t OnEmcRescueNetInfoChanged(int32_t status, int32_t networkId, int32_t remoteId) override;
    int32_t OnEmcRescueSignalLevelChanged(int32_t signalLevel) override;
};

int32_t EmcRescueNetInfoCallbackTest::OnEmcRescueNetInfoChanged(int32_t status,
    int32_t networkId, int32_t remoteId)
{
    TELEPHONY_LOGI("status: %{public}d, networkId: %{public}d, remoteId: %{public}d",
        status, networkId, remoteId);
    return TELEPHONY_SUCCESS;
}

int32_t EmcRescueNetInfoCallbackTest::OnEmcRescueSignalLevelChanged(int32_t signalLevel)
{
    TELEPHONY_LOGI("signalLevel: %{public}d", signalLevel);
    return TELEPHONY_SUCCESS;
}

/**
 * @tc.number   Telephony_NetworkSearchManager2_001
 * @tc.name     test branch
 * @tc.desc     Function test
 */
HWTEST_F(NetworkSearchBranchTest, Telephony_NetworkSearchManager2_001, Function | MediumTest | Level1)
{
    AccessToken token;
    auto telRilManager = std::make_shared<TelRilManager>();
    EXPECT_TRUE(telRilManager->OnInit());
    CoreManagerInner::GetInstance().SetTelRilMangerObj(telRilManager);
    std::shared_ptr<SimManager> simManager = std::make_shared<SimManager>(telRilManager);
    EXPECT_TRUE(simManager->OnInit(3));
    auto networkSearchManager = std::make_shared<NetworkSearchManager>(telRilManager, simManager);
    EXPECT_TRUE(networkSearchManager->OnInit());

    std::shared_ptr<NetworkSearchManagerInner> inner = std::make_shared<NetworkSearchManagerInner>();
    EXPECT_TRUE(networkSearchManager->InitPointer(inner, SLOT_ID_0));
    networkSearchManager->RegisterCellularDataObject(nullptr);
    networkSearchManager->RegisterCellularCallObject(nullptr);
    networkSearchManager->UnRegisterCellularCallObject(nullptr);
    networkSearchManager->SavePreferredNetworkValue(SLOT_ID_0,
        static_cast<int32_t>(PreferredNetworkMode::CORE_NETWORK_MODE_NR_LTE_TDSCDMA_WCDMA_GSM_EVDO_CDMA));
    EXPECT_EQ(networkSearchManager->UpdateRadioOn(SLOT_ID_0), TELEPHONY_ERR_LOCAL_PTR_NULL);

    Rssi signalIntensity;
    signalIntensity.lte.rsrp = LTE_RSSI_GOOD;
    EXPECT_EQ(networkSearchManager->ProcessSignalIntensity(SLOT_ID_0, signalIntensity), TELEPHONY_ERR_SUCCESS);

    sptr<ImsRegInfoCallback> callback = new ImsRegInfoCallbackTest;
    int32_t tokenId = 0;
    EXPECT_EQ(networkSearchManager->RegisterImsRegInfoCallback(
        SLOT_ID_0, ImsServiceType::TYPE_SMS, tokenId, callback), TELEPHONY_SUCCESS);
    EXPECT_EQ(networkSearchManager->UnregisterImsRegInfoCallback(
        SLOT_ID_0, ImsServiceType::TYPE_SMS, tokenId), TELEPHONY_SUCCESS);
    EXPECT_EQ(networkSearchManager->StartRadioOnState(SLOT_ID_0), TELEPHONY_SUCCESS);
    EXPECT_EQ(networkSearchManager->StartGetRilSignalIntensity(SLOT_ID_0), TELEPHONY_SUCCESS);
    bool isGsm = false;
    EXPECT_EQ(networkSearchManager->IsGsm(SLOT_ID_0, isGsm), TELEPHONY_SUCCESS);
    EXPECT_EQ(networkSearchManager->IsCdma(SLOT_ID_0, isGsm), TELEPHONY_SUCCESS);
}

/**
 * @tc.number   Telephony_NetworkSearchManager2_002
 * @tc.name     test branch
 * @tc.desc     Function test
 */
HWTEST_F(NetworkSearchBranchTest, Telephony_NetworkSearchManager2_002, Function | MediumTest | Level1)
{
    AccessToken token;
    int32_t tokenId = 0;
    auto telRilManager = std::make_shared<TelRilManager>();
    EXPECT_TRUE(telRilManager->OnInit());
    CoreManagerInner::GetInstance().SetTelRilMangerObj(telRilManager);
    auto &client = CoreServiceClient::GetInstance();
    auto slotCount = client.GetMaxSimCount();
    std::shared_ptr<SimManager> simManager = std::make_shared<SimManager>(telRilManager);
    EXPECT_TRUE(simManager->OnInit(slotCount));
    auto networkSearchManager = std::make_shared<NetworkSearchManager>(telRilManager, simManager);
    EXPECT_TRUE(networkSearchManager->OnInit());
    std::shared_ptr<NetworkSearchManagerInner> inner = std::make_shared<NetworkSearchManagerInner>();
    EXPECT_TRUE(networkSearchManager->InitPointer(inner, SLOT_ID_0));

    sptr<EmcRescueNetInfoCallback> netCallback = new EmcRescueNetInfoCallbackTest;
    DelayedSingleton<EmcRescueModeObserver>::GetInstance()->emcRescueStatusObserver_ = nullptr;
    EXPECT_EQ(networkSearchManager->RegisterEmcRescueNetInfoCallback(tokenId, 0, netCallback),
        TELEPHONY_SUCCESS);
    EXPECT_NE(networkSearchManager->RegisterEmcRescueNetInfoCallback(tokenId, 0, nullptr),
        TELEPHONY_SUCCESS);
    int64_t ueId = 0;
    EXPECT_NE(networkSearchManager->StartEmcRescueService(ueId), TELEPHONY_SUCCESS);
    EXPECT_EQ(networkSearchManager->IsInEmcRescueMode(), false);
    EXPECT_NE(networkSearchManager->StopEmcRescueService(ueId), TELEPHONY_SUCCESS);
    EXPECT_EQ(networkSearchManager->ConfigEmcRescueStatusDelay(SLOT_ID_0, 0, true), TELEPHONY_SUCCESS);
    EXPECT_EQ(networkSearchManager->GetEmcRescueCalls(SLOT_ID_0), TELEPHONY_SUCCESS);
}

/**
 * @tc.number   Telephony_NetworkSearchManager2_001
 * @tc.name     test branch
 * @tc.desc     Function test
 */
HWTEST_F(NetworkSearchBranchTest, Telephony_NetworkSearchManager_002, Function | MediumTest | Level1)
{
    AccessToken token;
    auto telRilManager = std::make_shared<TelRilManager>();
    EXPECT_TRUE(telRilManager->OnInit());
    CoreManagerInner::GetInstance().SetTelRilMangerObj(telRilManager);
    std::shared_ptr<SimManager> simManager = std::make_shared<SimManager>(telRilManager);
    EXPECT_TRUE(simManager->OnInit(3));
    auto networkSearchManager = std::make_shared<NetworkSearchManager>(telRilManager, simManager);
    EXPECT_TRUE(networkSearchManager->OnInit());

    std::shared_ptr<NetworkSearchManagerInner> inner = std::make_shared<NetworkSearchManagerInner>();
    EXPECT_TRUE(networkSearchManager->InitPointer(inner, SLOT_ID_0));
    bool ret = networkSearchManager->SetForcePreferredNetwork(SLOT_ID_0, 1);
    EXPECT_FALSE(ret);
    ret = networkSearchManager->SetForcePreferredNetwork(SLOT_ID_0, -1);
    EXPECT_FALSE(ret);
    
    networkSearchManager->eventSender_.reset();
    networkSearchManager->eventSender_ = nullptr;
    ret = networkSearchManager->SetForcePreferredNetwork(SLOT_ID_0, 1);
    EXPECT_FALSE(ret);

    ret = networkSearchManager->SetForcePreferredNetwork(-1, 1);
    EXPECT_FALSE(ret);

    ret = networkSearchManager->SetForcePreferredNetwork(3, 1);
    EXPECT_FALSE(ret);
}

/**
 * @tc.number: NetworkSearchManager_UnRegisterSetting_NullObservers
 * @tc.name: UnRegisterSetting with null observers
 * @tc.desc: Verify UnRegisterSetting returns true and is idempotent when observers are null
 */
HWTEST_F(NetworkSearchBranchTest, UnRegisterSetting_NullObservers, Function | MediumTest | Level2)
{
    auto inner = std::make_shared<NetworkSearchManagerInner>();
    EXPECT_TRUE(inner->UnRegisterSetting());
    EXPECT_EQ(inner->settingAutoTimeObserver_, nullptr);
    EXPECT_EQ(inner->settingAutoTimezoneObserver_, nullptr);
    EXPECT_EQ(inner->airplaneModeObserver_, nullptr);
    EXPECT_TRUE(inner->UnRegisterSetting());
}

/**
 * @tc.number: NetworkSearchManager_UnRegisterSetting_WithObservers
 * @tc.name: UnRegisterSetting with registered observers
 * @tc.desc: Verify observers are unregistered and reset to null
 */
HWTEST_F(NetworkSearchBranchTest, UnRegisterSetting_WithObservers, Function | MediumTest | Level2)
{
    std::shared_ptr<NetworkSearchHandler> handler = nullptr;
    auto inner = std::make_shared<NetworkSearchManagerInner>();
    inner->settingAutoTimeObserver_ = new AutoTimeObserver(handler);
    inner->settingAutoTimezoneObserver_ = new AutoTimezoneObserver(handler);
    inner->airplaneModeObserver_ = new AirplaneModeObserver(handler);

    EXPECT_TRUE(inner->UnRegisterSetting());
    EXPECT_EQ(inner->settingAutoTimeObserver_, nullptr);
    EXPECT_EQ(inner->settingAutoTimezoneObserver_, nullptr);
    EXPECT_EQ(inner->airplaneModeObserver_, nullptr);
    EXPECT_TRUE(inner->UnRegisterSetting());
}

/**
 * @tc.number: NetworkSearchManagerInner_Destructor_UnRegisterSetting
 * @tc.name: destructor unregisters setting observers
 * @tc.desc: Verify NetworkSearchManagerInner destructor removes observers from SettingUtils
 */
HWTEST_F(NetworkSearchBranchTest, Destructor_UnRegisterSetting, Function | MediumTest | Level2)
{
    auto settingUtils = SettingUtils::GetInstance();
    ASSERT_NE(settingUtils, nullptr);
    std::shared_ptr<NetworkSearchHandler> handler = nullptr;
    sptr<AutoTimeObserver> autoTimeObserver = new AutoTimeObserver(handler);
    sptr<AutoTimezoneObserver> autoTimezoneObserver = new AutoTimezoneObserver(handler);
    sptr<AirplaneModeObserver> airplaneModeObserver = new AirplaneModeObserver(handler);
    Uri autoTimeUri(SettingUtils::NETWORK_SEARCH_SETTING_AUTO_TIME_URI);
    Uri autoTimezoneUri(SettingUtils::NETWORK_SEARCH_SETTING_AUTO_TIMEZONE_URI);
    Uri airplaneModeUri(SettingUtils::NETWORK_SEARCH_SETTING_AIRPLANE_MODE_URI);
    settingUtils->RegisterSettingsObserver(autoTimeUri, autoTimeObserver);
    settingUtils->RegisterSettingsObserver(autoTimezoneUri, autoTimezoneObserver);
    settingUtils->RegisterSettingsObserver(airplaneModeUri, airplaneModeObserver);

    auto containsObserver = [&settingUtils](const sptr<AAFwk::IDataAbilityObserver> &observer) {
        for (const auto &info : settingUtils->registerInfos_) {
            if (info.second == observer) {
                return true;
            }
        }
        return false;
    };
    EXPECT_TRUE(containsObserver(autoTimeObserver));
    EXPECT_TRUE(containsObserver(autoTimezoneObserver));
    EXPECT_TRUE(containsObserver(airplaneModeObserver));
    {
        auto inner = std::make_shared<NetworkSearchManagerInner>();
        inner->settingAutoTimeObserver_ = autoTimeObserver;
        inner->settingAutoTimezoneObserver_ = autoTimezoneObserver;
        inner->airplaneModeObserver_ = airplaneModeObserver;
    }
    EXPECT_FALSE(containsObserver(autoTimeObserver));
    EXPECT_FALSE(containsObserver(autoTimezoneObserver));
    EXPECT_FALSE(containsObserver(airplaneModeObserver));
}

/**
 * @tc.number: NetworkSearchManager_DeInit_UnRegisterSetting
 * @tc.name: DeInit unregisters setting observers
 * @tc.desc: Verify DeInit unregisters setting observers of existing inner
 */
HWTEST_F(NetworkSearchBranchTest, DeInit_UnRegisterSetting, Function | MediumTest | Level2)
{
    auto manager = MakeManager();
    auto inner = AddInner(manager, SLOT_ID_0);
    std::shared_ptr<NetworkSearchHandler> handler = nullptr;
    inner->settingAutoTimeObserver_ = new AutoTimeObserver(handler);
    inner->settingAutoTimezoneObserver_ = new AutoTimezoneObserver(handler);
    inner->airplaneModeObserver_ = new AirplaneModeObserver(handler);

    manager->DeInit();
    EXPECT_EQ(inner->settingAutoTimeObserver_, nullptr);
    EXPECT_EQ(inner->settingAutoTimezoneObserver_, nullptr);
    EXPECT_EQ(inner->airplaneModeObserver_, nullptr);
}

/**
 * @tc.number: NetworkSearchManager_ClearManagerInner_NullHandler
 * @tc.name: ClearManagerInner with null handler and registered observers
 * @tc.desc: Verify ClearManagerInner skips null handler, unregisters observers and clears inners
 */
HWTEST_F(NetworkSearchBranchTest, ClearManagerInner_NullHandler, Function | MediumTest | Level2)
{
    auto manager = MakeManager();
    std::shared_ptr<NetworkSearchHandler> handler = nullptr;
    auto inner0 = AddInner(manager, SLOT_ID_0);
    inner0->networkSearchHandler_ = nullptr;
    inner0->settingAutoTimeObserver_ = new AutoTimeObserver(handler);
    inner0->settingAutoTimezoneObserver_ = new AutoTimezoneObserver(handler);
    inner0->airplaneModeObserver_ = new AirplaneModeObserver(handler);
    auto inner1 = AddInner(manager, SLOT_ID_1);
    AddHandler(manager, inner1, nullptr, SLOT_ID_1);
    inner1->settingAutoTimeObserver_ = new AutoTimeObserver(handler);
    inner1->settingAutoTimezoneObserver_ = new AutoTimezoneObserver(handler);
    inner1->airplaneModeObserver_ = new AirplaneModeObserver(handler);

    manager->ClearManagerInner();
    EXPECT_EQ(inner0->settingAutoTimeObserver_, nullptr);
    EXPECT_EQ(inner0->settingAutoTimezoneObserver_, nullptr);
    EXPECT_EQ(inner0->airplaneModeObserver_, nullptr);
    EXPECT_EQ(inner1->settingAutoTimeObserver_, nullptr);
    EXPECT_EQ(inner1->settingAutoTimezoneObserver_, nullptr);
    EXPECT_EQ(inner1->airplaneModeObserver_, nullptr);
    EXPECT_EQ(manager->FindManagerInner(SLOT_ID_0), nullptr);
    EXPECT_EQ(manager->FindManagerInner(SLOT_ID_1), nullptr);
}
} // namespace Telephony
} // namespace OHOS
