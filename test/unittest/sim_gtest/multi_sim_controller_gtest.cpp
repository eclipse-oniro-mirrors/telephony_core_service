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
#define private public
#define protected public

#include <string>
#include <unistd.h>
#include "gtest/gtest.h"
#include "sim_constant.h"
#include "sim_manager.h"
#include "core_manager_inner.h"
#include "core_service.h"
#include "core_service_client.h"
#include "enum_convert.h"

#include "multi_sim_controller.h"
#include "sim_data.h"
#include "mock_sim_fil_manage.h"
#include "mock_multi_sim_controller.h"
#include "mock_sim_rdb_helper.h"
#include "mock_sim_manager.h"
#include "tel_ril_manager.h"
#include "telephony_errors.h"
#include "telephony_ext_wrapper.h"
#include "mock_sim_manager.h"
#include "multi_sim_helper.h"
#include "sim_cache_sync_manager.h"
#include "tel_profile_util.h"

namespace OHOS {
namespace Telephony {
using namespace testing::ext;
using namespace testing;
const int SLOT_COUNT = 2;
static const std::string ESIM_SUPPORT_PARAM = "const.ril.esim_type";
const std::string LAST_DEACTIVE_PROFILE_SLOT0 = "persist.telephony.last_deactive_profile0";
const std::string LAST_DEACTIVE_PROFILE_SLOT1 = "persist.telephony.last_deactive_profile1";
const std::string SUPPORT_ESIM_MEP = "const.ril.sim.esim_support_mep";
const std::string TSTS_MODE_PARAM = "persist.telephony.tsts_mode";
const std::string MAINTENANCE_MODE_PARAM = "persist.hiviewcare.maintenancemode";
const std::string MAINTENANCE_MODE_PROFILE_KEY = "maintenancemode";
constexpr int32_t PSIM1 = 1;
constexpr int32_t PSIM2 = 2;
constexpr int32_t ESIM1 = 1;

class TestRilManager : public TelRilManager {
public:
    int32_t GetCurrentSerialId() override
    {
        return 0;
    }
};

static std::shared_ptr<SimFile> CreateTestSimFile(std::shared_ptr<SimStateManager> simStateManager)
{
    auto simFile = std::make_shared<SimFile>(simStateManager);
    simFile->SetRilAndFileController(std::make_shared<TestRilManager>(), nullptr, nullptr);
    return simFile;
}

class MultiSimControllerTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp();
    void TearDown();
};


void MultiSimControllerTest::SetUpTestCase() {}

void MultiSimControllerTest::TearDownTestCase() {}

void MultiSimControllerTest::SetUp() {}

void MultiSimControllerTest::TearDown() {}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_Init_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    auto radioProtocolController =
        std::make_shared<RadioProtocolController>(std::weak_ptr<TelRilManager>(telRilManager));
    multiSimController->simDbHelper_ = std::make_unique<SimRdbHelper>();
    multiSimController->ResetDataShareError();
    multiSimController->radioProtocolController_ = nullptr;
    multiSimController->Init();
    multiSimController->radioProtocolController_ = radioProtocolController;
    multiSimController->GetRadioProtocol(1);
    multiSimController->UpdateActiveSimInProgress(0, 0);
    
    EXPECT_EQ(multiSimController->isSetActiveSimInProgress_.size(), SIM_SLOT_COUNT_MD + 1);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_ForgetAllData_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = nullptr;
    bool ret = multiSimController->ForgetAllData();
    multiSimController->ResetDataShareError();
    EXPECT_FALSE(ret);
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "true");
    ret = multiSimController->ForgetAllData();
    multiSimController->ResetDataShareError();
    EXPECT_FALSE(ret);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_ForgetAllDataWithSlotId_001, Function | MediumTest | Level1)
{
    int slotId = -1;
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager(SIM_SLOT_COUNT_REAL + 1, nullptr);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager(SIM_SLOT_COUNT_REAL + 1, nullptr);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = nullptr;
    bool ret = multiSimController->ForgetAllData(slotId);
    multiSimController->simDbHelper_ = std::make_unique<SimRdbHelper>();
    multiSimController->ForgetAllData(slotId);
    multiSimController->tstsMode_ = 1;
    slotId = 2;
    multiSimController->ForgetAllData(slotId);
    multiSimController->tstsMode_ = 0;
    slotId = 2;
    multiSimController->ForgetAllData(slotId);
    multiSimController->tstsMode_ = 1;
    slotId = 1;
    multiSimController->ForgetAllData(slotId);
    multiSimController->tstsMode_ = 0;
    slotId = 1;
    multiSimController->ForgetAllData(slotId);
    multiSimController->IsAllModemInitDone();
    EXPECT_FALSE(ret);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_UpdateOpKeyInfo_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = nullptr;
    bool ret = multiSimController->UpdateOpKeyInfo();
    multiSimController->simDbHelper_ = std::make_unique<SimRdbHelper>();
    multiSimController->UpdateOpKeyInfo();
    EXPECT_TRUE(ret);
    multiSimController->simDbHelper_ = nullptr;
    EXPECT_EQ(multiSimController->UpdateOpKeyInfo(), TELEPHONY_ERROR);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_InitData_001, Function | MediumTest | Level1)
{
    int32_t slotId = DEFAULT_SIM_SLOT_ID - 1;
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    bool ret = multiSimController->InitData(slotId);
    EXPECT_FALSE(ret);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_InitData_002, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "2164181618486135";
    newCache[1].iccId.clear();
    multiSimController->localCacheInfo_ = newCache;

    bool ret = multiSimController->InitData(0);
    EXPECT_FALSE(ret);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_InitData_003, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "2164181618486135";
    newCache[1].iccId.clear();
    multiSimController->localCacheInfo_ = newCache;

    auto multiSimControllerMock = std::make_shared<MultiSimControllerMock>(telRilManager,
        simStateManager, simFileManager_);
    EXPECT_CALL(*multiSimControllerMock, InitIccId(0)).WillRepeatedly(Return(true));
    EXPECT_CALL(*multiSimControllerMock, IsValidData(0)).WillRepeatedly(Return(true));

    bool ret = multiSimController->InitData(0);
    EXPECT_FALSE(ret);
}

// ===== SetSimLabelInfo tests =====

HWTEST_F(MultiSimControllerTest, SetSimLabelInfo_ClearCache, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_[0] = {1, 1, true};
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.size(), 1);
    int32_t ret = multiSimController->SetSimLabelInfo(0, INVALID_VALUE, 0, false);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 0);
}

HWTEST_F(MultiSimControllerTest, SetSimLabelInfo_CacheForLater, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    // localCacheInfo_ empty → should cache for later
    multiSimController->localCacheInfo_.clear();
    int32_t ret = multiSimController->SetSimLabelInfo(0, 1, 2, true);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 1);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_[0].simLabelIndex, 2);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_[0].isEsim, true);
}

HWTEST_F(MultiSimControllerTest, SetSimLabelInfo_CacheSlotNotInit, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    // localCacheInfo_ has entry but iccId empty → should cache for later
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId.clear();
    multiSimController->localCacheInfo_ = newCache;
    int32_t ret = multiSimController->SetSimLabelInfo(0, 1, 3, false);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 1);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_[0].simLabelIndex, 3);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_[0].isEsim, false);
}

HWTEST_F(MultiSimControllerTest, SetSimLabelInfo_SlotAlreadyInit, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<SimRdbHelper>();
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "89860123456789012345";
    multiSimController->localCacheInfo_ = newCache;
    int32_t ret = multiSimController->SetSimLabelInfo(0, 1, 5, true);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 1);
    EXPECT_EQ(multiSimController->localCacheInfo_[0].isEsim, true);
    EXPECT_EQ(multiSimController->localCacheInfo_[0].simLabelIndex, 5);
}

HWTEST_F(MultiSimControllerTest, SetSimLabelInfo_SlotOutOfRange, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "89860123456789012345";
    multiSimController->localCacheInfo_ = newCache;
    // slotId=5 out of range → should cache but not update DB
    int32_t ret = multiSimController->SetSimLabelInfo(5, 1, 7, true);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(5), 1);
}

// ===== InitIccId emptyiccid tests =====

HWTEST_F(MultiSimControllerTest, InitIccId_EmptyIccId_ReturnsFalse, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    // GetSimIccId returns empty → should return false (new behavior: retry)
    bool ret = multiSimController->InitIccId(0);
    EXPECT_FALSE(ret);
}

HWTEST_F(MultiSimControllerTest, InitIccId_EmptyIccidPrefix_ReturnsFalse, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->simStateHandle_ = std::make_shared<SimStateHandle>(simStateManager0);
    simStateManager0->simStateHandle_->observerHandler_ = std::make_unique<ObserverHandler>();
    simStateManager0->simStateHandle_->iccid_ = "emptyiccid0";
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    // iccid starts with "emptyiccid" → simDbHelper_ is nullptr → should return false
    bool ret = multiSimController->InitIccId(0);
    EXPECT_FALSE(ret);
}

// ===== InitData with pending simlabel cache =====

HWTEST_F(MultiSimControllerTest, InitData_AppliesPendingSimLabel, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, QueryDataByIccId(_, _)).WillRepeatedly(Return(0));
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "89860123456789012345";
    multiSimController->localCacheInfo_ = newCache;
    multiSimController->virtualSimLabelCache_[0] = {1, 2, true};
    // UpdateDataByIccId should route to UpdateDataByIccIdForVirtualModem due to pending cache
    auto ret = multiSimController->UpdateDataByIccId(0, "89860123456789012345", 0);
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
    // virtualSimLabelCache_ should still be present (UpdateDataByIccIdForVirtualModem doesn't erase it)
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 1);
}

HWTEST_F(MultiSimControllerTest, InitData_NoPendingSimLabel, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    multiSimController->simDbHelper_ = std::make_unique<SimRdbHelper>();
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "89860123456789012345";
    multiSimController->localCacheInfo_ = newCache;
    multiSimController->virtualSimLabelCache_.clear();
    auto multiSimControllerMock = std::make_shared<MultiSimControllerMock>(telRilManager,
        simStateManager, simFileManager_);
    EXPECT_CALL(*multiSimControllerMock, InitIccId(0)).WillRepeatedly(Return(true));
    EXPECT_CALL(*multiSimControllerMock, IsValidData(0)).WillRepeatedly(Return(true));
    // No pending cache → should not modify simLabelIndex
    int32_t origIndex = multiSimController->localCacheInfo_[0].simLabelIndex;
    multiSimController->InitData(0);
    EXPECT_EQ(multiSimController->localCacheInfo_[0].simLabelIndex, origIndex);
}

// ===== GetSimLabel from dmodem pending cache (pending cache is the judge, no connection flag) =====

HWTEST_F(MultiSimControllerTest, GetSimLabel_FromDmodemCache, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_[0] = {1, 2, true};
    SimLabel simLabel;
    int32_t ret = multiSimController->GetSimLabel(0, simLabel);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(simLabel.index, 2);
}

HWTEST_F(MultiSimControllerTest, GetSimLabel_VirtualModemNoCache_Fallback, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_.clear();
    SimLabel simLabel;
    int32_t ret = multiSimController->GetSimLabel(0, simLabel);
    // No pending cache → falls through to normal GetParameter path
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, IsEsim_FromDmodemCache_True, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_[0] = {1, 2, true};
    bool ret = multiSimController->IsEsim(0);
    EXPECT_TRUE(ret);
}

HWTEST_F(MultiSimControllerTest, IsEsim_FromDmodemCache_False, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_[1] = {0, 1, false};
    bool ret = multiSimController->IsEsim(1);
    EXPECT_FALSE(ret);
}

HWTEST_F(MultiSimControllerTest, IsEsim_VirtualModemNoCache_Fallback, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_.clear();
    // No pending cache → falls through to multiSimHelper_->IsEsim
    bool ret = multiSimController->IsEsim(0);
    EXPECT_FALSE(ret);
}

// GetSimLabel_VirtualModemNotConnected_NormalPath / IsEsim_VirtualModemNotConnected_NormalPath 已删除:

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_InitActive_001, Function | MediumTest | Level1)
{
    int32_t slotId = 0;
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { simStateManager0, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    bool ret = multiSimController->InitActive(slotId);
    EXPECT_TRUE(ret);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_ReCheckPrimary_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { simStateManager0, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->maxCount_ = 1;
    multiSimController->ReCheckPrimary();
    EXPECT_NE(multiSimController->simStateManager_[0], nullptr);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_IsAllCardsLoaded_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { simStateManager0, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "2164181618486135";
    newCache[1].iccId.clear();
    multiSimController->localCacheInfo_ = newCache;
    bool ret = multiSimController->IsAllCardsLoaded();
    EXPECT_FALSE(ret);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_IsAllCardsLoaded_002, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { simStateManager0, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "2164181618486135";
    newCache[1].iccId.clear();
    multiSimController->localCacheInfo_ = newCache;
    bool ret = multiSimController->IsAllCardsLoaded();
    newCache[0].iccId = "2164181618486135";
    newCache[1].iccId = "2164181618486135";
    multiSimController->localCacheInfo_ = newCache;
    multiSimController->IsAllCardsLoaded();
    EXPECT_FALSE(ret);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_InitIccId_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "2164181618486135";
    newCache[1].iccId.clear();
    EXPECT_TRUE(newCache[1].iccId.empty());
    multiSimController->localCacheInfo_ = newCache;
    
    bool ret = multiSimController->InitIccId(0);
    EXPECT_FALSE(ret);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_InitIccId_002, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "2164181618486135";
    newCache[1].iccId.clear();
    multiSimController->localCacheInfo_ = newCache;

    auto mockSimRdbHelper = std::make_shared<MockSimRdbHelper>();
    EXPECT_CALL(*mockSimRdbHelper, QueryDataByIccId(_, _)).WillRepeatedly(Return(INVALID_VALUE));
    multiSimController->simDbHelper_ = std::make_unique<SimRdbHelper>();
    bool ret = multiSimController->InitIccId(0);
    EXPECT_FALSE(ret);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_InitIccId_003, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "2164181618486135";
    newCache[1].iccId.clear();
    multiSimController->localCacheInfo_ = newCache;

    auto mockSimRdbHelper = std::make_shared<MockSimRdbHelper>();
    EXPECT_CALL(*mockSimRdbHelper, QueryDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    EXPECT_CALL(*mockSimRdbHelper, UpdateDataByIccId(_, _)).WillRepeatedly(Return(INVALID_VALUE));
    multiSimController->simDbHelper_ = std::make_unique<SimRdbHelper>();
    bool ret = multiSimController->InitIccId(0);
    EXPECT_FALSE(ret);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_GetShowNumber_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->Init(0);
    simStateManager0->simStateHandle_->iccState_.simStatus_ = ICC_CONTENT_READY;
 
    auto simStateManager1 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager1->Init(1);
    simStateManager1->simStateHandle_->iccState_.simStatus_ = ICC_CONTENT_READY;
 
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager_ = { simStateManager0, simStateManager1 };
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    simFileManager->simFile_->msisdn_ = "2164181618486135";
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_ = { simFileManager, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager_, simFileManager_);
    multiSimController->maxCount_ = 2;
    multiSimController->Init();

    std::vector<SimRdbInfo> newCache;
    newCache.resize(1);
    std::u16string showNumber = u"";
    newCache[0].phoneNumber = "2164181618486135";
    multiSimController->simStateManager_ = { simStateManager0, simStateManager1 };
    multiSimController->localCacheInfo_ = newCache;
    int32_t result = multiSimController->GetShowNumber(0, showNumber);
    EXPECT_EQ(result, TELEPHONY_ERR_SUCCESS);
    result = multiSimController->GetShowNumber(1, showNumber);
 
    newCache[0].phoneNumber = "2164181618486139";
    multiSimController->localCacheInfo_ = newCache;
    result = multiSimController->GetShowNumber(0, showNumber);
    EXPECT_EQ(result, TELEPHONY_ERR_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_UpdateDataByIccId_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    auto radioProtocolController =
        std::make_shared<RadioProtocolController>(std::weak_ptr<TelRilManager>(telRilManager));
    radioProtocolController->Init();
    multiSimController->simDbHelper_ = nullptr;

    multiSimController->maxCount_ = 2;
    multiSimController->Init();
    auto ret = multiSimController->UpdateDataByIccId(0, "000011111", 0);

    multiSimController->simDbHelper_ = std::make_unique<SimRdbHelper>();
    multiSimController->UpdateDataByIccId(1, "000011111", 0);

    EXPECT_EQ(ret, INVALID_VALUE);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_UpdateDataByIccId_002, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    auto radioProtocolController =
        std::make_shared<RadioProtocolController>(std::weak_ptr<TelRilManager>(telRilManager));
    radioProtocolController->Init();
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());

    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "true");
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    auto ret = multiSimController->UpdateDataByIccId(0, "00002222", 0);
    multiSimController->UpdateDataByIccId(1, "00002222", 0);
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_InsertData_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    auto radioProtocolController =
        std::make_shared<RadioProtocolController>(std::weak_ptr<TelRilManager>(telRilManager));
    multiSimController->simDbHelper_ = nullptr;

    multiSimController->maxCount_ = 2;
    multiSimController->Init();
    auto ret = multiSimController->InsertData(0, "000011111");

    multiSimController->simDbHelper_ = std::make_unique<SimRdbHelper>();
    multiSimController->InsertData(1, "000011111");

    multiSimController->UpdateSubState(0, 1);

    EXPECT_EQ(ret, INVALID_VALUE);

    multiSimController->InsertData(0, "01234567890");
    EXPECT_EQ(ret, INVALID_VALUE);

    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "true");
    multiSimController->InsertData(0, "01234567890");
    EXPECT_EQ(ret, INVALID_VALUE);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_GetEsimLabelIdx_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    auto radioProtocolController =
        std::make_shared<RadioProtocolController>(std::weak_ptr<TelRilManager>(telRilManager));
    multiSimController->simDbHelper_ = nullptr;
    multiSimController->maxCount_ = 2;
    multiSimController->Init();

    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "2164181618486135";
    newCache[0].isEsim = 1;
    newCache[0].simLabelIndex = 2;
    newCache[1].iccId.clear();
    multiSimController->allLocalCacheInfo_ = newCache;
    multiSimController->isAllLocalCacheFinished_ = true;

    auto ret = multiSimController->GetEsimLabelIdx();
    EXPECT_EQ(ret, 2);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_InsertDataMep_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    auto radioProtocolController =
        std::make_shared<RadioProtocolController>(std::weak_ptr<TelRilManager>(telRilManager));
    multiSimController->simDbHelper_ = nullptr;

    multiSimController->maxCount_ = 2;
    multiSimController->Init();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "true");
    auto ret = multiSimController->InsertData(0, "000011111");
    EXPECT_EQ(ret, INVALID_VALUE);

    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    ret = multiSimController->InsertData(1, "00002222");
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_SetPrimarySlotId_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    // SetPrimarySlotId -> PreCheckSetPrimarySlot -> IsAnyCardInMultiCardSwitchChange loops to
    // SIM_SLOT_COUNT_REAL + 1; vector must cover the full range to avoid OOB access.
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager(SIM_SLOT_COUNT_REAL + 1, nullptr);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager(SIM_SLOT_COUNT_REAL + 1, nullptr);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->RefreshSimManagerCache();
    auto radioProtocolController =
        std::make_shared<RadioProtocolController>(std::weak_ptr<TelRilManager>(telRilManager));
    multiSimController->simDbHelper_ = nullptr;

    multiSimController->maxCount_ = 2;
    multiSimController->Init();
    auto ret = multiSimController->SetPrimarySlotId(0, false);

    multiSimController->simDbHelper_ = std::make_unique<SimRdbHelper>();
    multiSimController->SetPrimarySlotId(1, false);

    EXPECT_EQ(ret, TELEPHONY_ERR_NO_SIM_CARD);

    multiSimController->isRilSetPrimarySlotSupport_ = true;
    multiSimController->SetPrimarySlotId(1, true);
    EXPECT_EQ(ret, TELEPHONY_ERR_NO_SIM_CARD);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_SetPrimarySlotId_002, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    auto radioProtocolController =
        std::make_shared<RadioProtocolController>(std::weak_ptr<TelRilManager>(telRilManager));
    multiSimController->simDbHelper_ = nullptr;
    multiSimController->maxCount_ = 2;
    multiSimController->Init();
    multiSimController->isRilSetPrimarySlotSupport_ = true;
    multiSimController->isSettingPrimarySlotToRil_ = true;
    EXPECT_FALSE(multiSimController->SetPrimarySlotToRil(0));

    multiSimController->isSettingPrimarySlotToRil_ = false;
    telRilManager = nullptr;
    multiSimController->SetPrimarySlotToRil(0);
    multiSimController->SendSetPrimarySlotEvent(0);
}

HWTEST_F(MultiSimControllerTest, GetSimLabelMeptest_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "true");
    OHOS::system::SetParameter("persist.ril.sim_switch", "0");
    int32_t slotId = 0;
    SimLabel simLabel;
    OHOS::system::SetParameter(ESIM_SUPPORT_PARAM, "0");
    EXPECT_EQ(multiSimController->GetSimLabel(slotId, simLabel), TELEPHONY_ERR_SUCCESS);
 
    std::shared_ptr<MockSimManager> mockeSimManager = std::make_shared<MockSimManager>();
    EXPECT_CALL(*mockeSimManager, IsEsim(_)).WillRepeatedly(
        Return(false));
    EXPECT_EQ(multiSimController->GetSimLabel(slotId, simLabel), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(simLabel.index, PSIM1);

    slotId = 1;
    EXPECT_EQ(multiSimController->GetSimLabel(slotId, simLabel), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(simLabel.index, PSIM2);
}

HWTEST_F(MultiSimControllerTest, GetSimLabelMeptest_002, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "true");
    OHOS::system::SetParameter("persist.ril.sim_switch", "1");
    int32_t slotId = 0;
    SimLabel simLabel;
    OHOS::system::SetParameter(ESIM_SUPPORT_PARAM, "0");
    EXPECT_EQ(multiSimController->GetSimLabel(slotId, simLabel), TELEPHONY_ERR_SUCCESS);
 
    std::shared_ptr<MockSimManager> mockeSimManager = std::make_shared<MockSimManager>();
    EXPECT_CALL(*mockeSimManager, IsEsim(_)).WillRepeatedly(
        Return(false));
    EXPECT_EQ(multiSimController->GetSimLabel(slotId, simLabel), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(simLabel.index, PSIM1);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_ProcessEvent_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    auto radioProtocolController =
        std::make_shared<RadioProtocolController>(std::weak_ptr<TelRilManager>(telRilManager));
    multiSimController->simDbHelper_ = nullptr;

    multiSimController->maxCount_ = 2;
    multiSimController->Init();
    multiSimController->isRilSetPrimarySlotSupport_ = true;
    AppExecFwk::InnerEvent::Pointer event1 = AppExecFwk::InnerEvent::
        Get(RADIO_SIM_SET_PRIMARY_SLOT, 0);
    multiSimController->ProcessEvent(event1);
    AppExecFwk::InnerEvent::Pointer event2 = AppExecFwk::InnerEvent::
        Get(RADIO_SIM_SET_PRIMARY_SLOT, 0);
    multiSimController->ProcessEvent(event2);
    auto nullEvent = AppExecFwk::InnerEvent::Pointer(nullptr, nullptr);
    multiSimController->OnRilSetPrimarySlotDone(nullEvent);
    multiSimController->OnRilSetPrimarySlotTimeout(nullEvent);
    EXPECT_FALSE(multiSimController->setPrimarySlotResponseResult_);
}

HWTEST_F(MultiSimControllerTest, GetSimLabelIdxFromAllLocalCache, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = nullptr;
 
    int32_t simIdx = 0;
    SimRdbInfo simRdb1;
    simRdb1.simLabelIndex = 3;
    std::vector<SimRdbInfo> cache;
    {
        std::unique_lock<ffrt::shared_mutex> lock(multiSimController->mutex_);
        cache = multiSimController->allLocalCacheInfo_;
        cache.push_back(simRdb1);
    }
    multiSimController->GetSimLabelIdxFromAllLocalCache(simIdx, 1);
    EXPECT_EQ(simIdx, 1);
 
    OHOS::system::SetParameter("persist.telephony.last_deactive_profile1", "1");
    multiSimController->GetSimLabelIdxFromAllLocalCache(simIdx, 1);
    EXPECT_EQ(simIdx, 1);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_SendMainCardBroadCast_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    auto radioProtocolController =
        std::make_shared<RadioProtocolController>(std::weak_ptr<TelRilManager>(telRilManager));
    multiSimController->simDbHelper_ = nullptr;

    multiSimController->maxCount_ = 2;
    multiSimController->Init();
    multiSimController->SendMainCardBroadCast(1);

    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "2164181618486135";
    newCache[1].iccId.clear();
    multiSimController->localCacheInfo_ = newCache;
    multiSimController->ResetSetPrimarySlotRemain(0);
    multiSimController->ResetSetPrimarySlotRemain(-1);
    multiSimController->ResetSetPrimarySlotRemain(5);
    multiSimController->SendMainCardBroadCast(0);
    multiSimController->primarySlotId_ = 1;
    multiSimController->SendMainCardBroadCast(0);
    multiSimController->primarySlotId_ = 0;
    multiSimController->SendMainCardBroadCast(0);
    multiSimController->SendDefaultCellularDataBroadCast(0);
    EXPECT_EQ(multiSimController->localCacheInfo_.size(), 2);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_GetSimTelephoneNumber_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->Init(0);
    simStateManager0->simStateHandle_->iccState_.simStatus_ = ICC_CONTENT_READY;
 
    auto simStateManager1 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager1->Init(1);
    simStateManager1->simStateHandle_->iccState_.simStatus_ = ICC_CONTENT_READY;
 
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager_ = { simStateManager0, simStateManager1 };
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    simFileManager->simFile_->msisdn_ = "2164181618486135";
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_ = { simFileManager, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager_, simFileManager_);
    multiSimController->maxCount_ = 2;
    multiSimController->Init();

    std::vector<SimRdbInfo> newCache;
    newCache.resize(1);
    std::u16string showNumber = u"";
    newCache[0].phoneNumber = "2164181618486135";
    multiSimController->simStateManager_ = { simStateManager0, simStateManager1 };
    multiSimController->localCacheInfo_ = newCache;
    int32_t result = multiSimController->GetSimTelephoneNumber(0, showNumber);
    EXPECT_EQ(result, TELEPHONY_ERR_SUCCESS);
    result = multiSimController->GetSimTelephoneNumber(1, showNumber);
 
    newCache[0].phoneNumber = "2164181618486139";
    multiSimController->localCacheInfo_ = newCache;
    result = multiSimController->GetSimTelephoneNumber(0, showNumber);
    EXPECT_EQ(result, TELEPHONY_ERR_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, BuildRadioProtocolForCommunication_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    auto radioProtocolController =
        std::make_shared<RadioProtocolController>(std::weak_ptr<TelRilManager>(telRilManager));
    radioProtocolController->slotCount_ = 2;
    radioProtocolController->Init();
    radioProtocolController->BuildRadioProtocolForCommunication(
        RadioProtocolPhase::RADIO_PROTOCOL_PHASE_CHECK, RadioProtocolStatus::RADIO_PROTOCOL_STATUS_FAIL);
    EXPECT_EQ(multiSimController->localCacheInfo_.size(), 0);
}

HWTEST_F(MultiSimControllerTest, WhenForgetAllDataReturnsValidValue, Function | MediumTest | Level1)
{
    MockSimRdbHelper mockSimRdbHelper;
    EXPECT_CALL(mockSimRdbHelper, ForgetAllData())
        .WillRepeatedly(Return(1));
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    EXPECT_FALSE(multiSimController->ForgetAllData());
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_SetPrimarySlotId_003, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    telRilManager->OnInit();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager;
    // IsAnyCardInMultiCardSwitchChange loops to SIM_SLOT_COUNT_REAL + 1; reserve the full range,
    // real managers are only created for SLOT_COUNT slots below.
    simStateManager.resize(SIM_SLOT_COUNT_REAL + 1);
    simFileManager.resize(SIM_SLOT_COUNT_REAL + 1);
    for (int32_t slotId = 0; slotId < SLOT_COUNT; slotId++) {
        simStateManager[slotId] = std::make_shared<SimStateManager>(telRilManager);
        simStateManager[slotId]->Init(slotId);
        simStateManager[slotId]->simStateHandle_->externalState_ = SimState::SIM_STATE_READY;
        simStateManager[slotId]->simStateHandle_->externalType_ = CardType::SINGLE_MODE_USIM_CARD;
        simFileManager[slotId] = SimFileManager::CreateInstance(
            std::weak_ptr<ITelRilManager>(telRilManager), std::weak_ptr<SimStateManager>(simStateManager[slotId]));
        simFileManager[slotId]->Init(slotId);
    }
    std::shared_ptr<MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->Init();
    auto ret = multiSimController->SetPrimarySlotId(2, false);
    EXPECT_EQ(ret, TELEPHONY_ERR_NO_SIM_CARD);
    IccState iccState;
    iccState.iccid_ = "012345678901234";
    iccState.simStatus_ = ICC_CONTENT_READY;
    iccState.simType_ = ICC_USIM_TYPE;
    multiSimController->simStateManager_[0]->simStateHandle_->iccState_ = iccState;
    multiSimController->simStateManager_[0]->simStateHandle_->iccid_ = "012345678901234";
    ret = multiSimController->SetPrimarySlotId(0, false);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
    TELEPHONY_EXT_WRAPPER.isHandleVSim_ = []() { return true; };
    TELEPHONY_EXT_WRAPPER.isVSimInDisableProcess_ = []() { return false; };
    ret = multiSimController->SetPrimarySlotId(0, false);
    EXPECT_EQ(ret, TELEPHONY_ERR_FAIL);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_SetActiveCommonSim_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->isSetActiveSimInProgress_.resize(2, 0);
    multiSimController->radioProtocolController_ = nullptr;
    int32_t slotId = 0;
    int32_t enable = 1;
    bool force = false;
    int32_t curSimId = 0;
    int32_t result = multiSimController->SetActiveCommonSim(slotId, enable, force, curSimId);

    force = true;
    result = multiSimController->SetActiveCommonSim(slotId, enable, force, curSimId);

    EXPECT_EQ(result, TELEPHONY_ERR_RIL_CMD_FAIL);
}
 
HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_UpdataCacheSetActiveState_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->isSetActiveSimInProgress_.resize(2, 0);
    multiSimController->radioProtocolController_ = nullptr;
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "2164181618486135";
    newCache[1].iccId.clear();
    multiSimController->localCacheInfo_ = newCache;
 
    auto result = multiSimController->UpdataCacheActiveState(0, 1, 0);

    result = multiSimController->UpdataCacheActiveState(0, 1, 0);
    EXPECT_EQ(result, TELEPHONY_ERR_ARRAY_OUT_OF_BOUNDS);

}
 
HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_UpdateDBSetActiveResult_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->isSetActiveSimInProgress_.resize(2, 0);
    multiSimController->radioProtocolController_ = nullptr;
    auto result = multiSimController->UpdateDBActiveResult(0, 1, 0);
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "2164181618486135";
    newCache[1].iccId.clear();
    multiSimController->localCacheInfo_ = newCache;
 
    result = multiSimController->UpdateDBActiveResult(0, 1, 0);

    EXPECT_EQ(result, TELEPHONY_ERR_LOCAL_PTR_NULL);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_ClearSimLabel_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = nullptr;
    EXPECT_EQ(multiSimController->ClearSimLabel(SimType::ESIM), TELEPHONY_ERR_LOCAL_PTR_NULL);
    multiSimController->simDbHelper_ = std::make_unique<SimRdbHelper>();
    std::shared_ptr<MockSimRdbHelper> mocksimrdbhelper =std::make_shared<MockSimRdbHelper>();
    EXPECT_CALL(*mocksimrdbhelper, ClearSimLabel(_))
        .WillRepeatedly(Return(TELEPHONY_ERR_SUCCESS));
    EXPECT_EQ(multiSimController->ClearSimLabel(SimType::PSIM), INVALID_VALUE);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_UpdateSimPresent_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = nullptr;
    int32_t ret = multiSimController->UpdateSimPresent(1, true);
    EXPECT_EQ(ret, INVALID_VALUE);
    std::shared_ptr<MockSimRdbHelper> mocksimrdbhelper =std::make_shared<MockSimRdbHelper>();
    EXPECT_CALL(*mocksimrdbhelper, InsertData(_, _))
        .WillRepeatedly(Return(0));
    EXPECT_CALL(*mocksimrdbhelper, ClearData(_))
        .WillRepeatedly(Return(0));
    ret = multiSimController->UpdateSimPresent(1, true);
    ret = multiSimController->UpdateSimPresent(1, false);
    EXPECT_EQ(ret, TELEPHONY_ERROR);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_UpdateEsimOpName_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = nullptr;
    std::string iccId = "12345123451234512345";
    std::string opName = "中国移动";
    EXPECT_EQ(multiSimController->UpdateEsimOpName(iccId, opName), TELEPHONY_ERR_LOCAL_PTR_NULL);
    MockSimRdbHelper mockSimRdbHelper;
    EXPECT_CALL(mockSimRdbHelper, UpdateEsimOpName(_, _))
        .WillRepeatedly(Return(0));
    multiSimController->simDbHelper_ = std::make_unique<SimRdbHelper>();
    EXPECT_EQ(multiSimController->UpdateEsimOpName(iccId, opName), INVALID_VALUE);
}

HWTEST_F(MultiSimControllerTest, Telephony_MultiSimController_020, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    int32_t imsSwitchValue = 0;
    const int32_t imsSwitchValueUnknown = -1;
    int32_t result = multiSimController->QueryImsSwitch(-1, imsSwitchValue);
    EXPECT_EQ(result, TELEPHONY_ERROR);
    EXPECT_EQ(imsSwitchValue, imsSwitchValueUnknown);
}
 
HWTEST_F(MultiSimControllerTest, Telephony_MultiSimController_021, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    int32_t imsSwitchValue = 0;
    const int32_t imsSwitchValueUnknown = -1;
    int32_t result =  multiSimController->QueryImsSwitch(0, imsSwitchValue);
    EXPECT_EQ(result, TELEPHONY_ERROR);
    EXPECT_EQ(imsSwitchValue, imsSwitchValueUnknown);
}
 
HWTEST_F(MultiSimControllerTest, Telephony_MultiSimController_022, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    int32_t imsSwitchValue = 0;
    const int32_t imsSwitchValueUnknown = -1;
    int32_t result = multiSimController->QueryImsSwitch(0, imsSwitchValue);
    EXPECT_EQ(result, TELEPHONY_ERROR);
    EXPECT_EQ(imsSwitchValue, imsSwitchValueUnknown);
}
 
HWTEST_F(MultiSimControllerTest, Telephony_MultiSimController_023, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    int32_t imsSwitchValue = 0;
    int32_t result = multiSimController->QueryImsSwitch(0, imsSwitchValue);
    EXPECT_NE(result, TELEPHONY_SUCCESS);
    EXPECT_NE(imsSwitchValue, 1); // 假设查询成功时imsSwitch为1
}
 
HWTEST_F(MultiSimControllerTest, Telephony_MultiSimController_024, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    int32_t imsSwitchValue = 0;
    const int32_t imsSwitchValueUnknown = -1;
    int32_t result = multiSimController->QueryImsSwitch(0, imsSwitchValue);
    EXPECT_EQ(result, TELEPHONY_ERROR);
    EXPECT_EQ(imsSwitchValue, imsSwitchValueUnknown);
}
 
HWTEST_F(MultiSimControllerTest, Telephony_MultiSimController_025, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    std::vector<IccAccountInfo> iccAccountInfoList;
    int32_t result = multiSimController->GetActiveSimAccountInfoList(false, iccAccountInfoList);
    EXPECT_EQ(result, TELEPHONY_ERR_NO_SIM_CARD);
    EXPECT_TRUE(iccAccountInfoList.empty());
}
 
HWTEST_F(MultiSimControllerTest, Telephony_MultiSimController_026, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    int32_t result = multiSimController->SetPrimarySlotIdWithoutModemReboot(0);
    EXPECT_EQ(result, TELEPHONY_ERR_FAIL);
}
 
HWTEST_F(MultiSimControllerTest, Telephony_MultiSimController_027, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    int32_t result = multiSimController->SetPrimarySlotIdWithoutModemReboot(-1);
    EXPECT_NE(result, TELEPHONY_ERR_NO_SIM_CARD);
}
 
HWTEST_F(MultiSimControllerTest, Telephony_MultiSimController_028, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    int32_t result = multiSimController->SetPrimarySlotIdWithoutModemReboot(0);
    EXPECT_NE(result, TELEPHONY_ERR_SUCCESS);
    EXPECT_FALSE(multiSimController->isSetPrimarySlotIdInProgress_);
}

HWTEST_F(MultiSimControllerTest, InsertEsimDatatest_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    string iccId;
    int32_t esimLabel = 3;
    string operatorName;
    int32_t labelIndex = 0;
    multiSimController->simDbHelper_ = nullptr;
    int32_t result = multiSimController->InsertEsimData(iccId, esimLabel, operatorName);
    EXPECT_EQ(result, INVALID_VALUE);
    result = multiSimController->SetSimLabelIndexByIccId(iccId, labelIndex);
    EXPECT_EQ(result, INVALID_VALUE);

    multiSimController->simDbHelper_ = {};
    result = multiSimController->InsertEsimData(iccId, esimLabel, operatorName);
    EXPECT_EQ(result, INVALID_VALUE);
    multiSimController->simDbHelper_ = std::make_unique<SimRdbHelper>();
    result = multiSimController->SetSimLabelIndexByIccId(iccId, labelIndex);
    EXPECT_NE(result, INVALID_VALUE);

    auto mocksimdbhelper = std::make_shared<MockSimRdbHelper>();
    EXPECT_CALL(*mocksimdbhelper, InsertData(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    auto multiSimControllerMock = std::make_shared<MultiSimControllerMock>(telRilManager,
        simStateManager, simFileManager);
    EXPECT_CALL(*multiSimControllerMock, GetAllListFromDataBase(_)).WillRepeatedly(Return(false));
    result = multiSimController->InsertEsimData(iccId, esimLabel, operatorName);
    EXPECT_EQ(result, INVALID_VALUE);
}

HWTEST_F(MultiSimControllerTest, InsertEsimDatatest_002, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    string iccId;
    int32_t esimLabel = 3;
    string operatorName;
    multiSimController->simDbHelper_ = {};
    auto multiSimControllerMock = std::make_shared<MultiSimControllerMock>(telRilManager,
        simStateManager, simFileManager);
    EXPECT_CALL(*multiSimControllerMock, GetAllListFromDataBase(_)).WillRepeatedly(Return(false));
    int32_t result = multiSimController->InsertEsimData(iccId, esimLabel, operatorName);
    EXPECT_NE(result, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, SetSimLabelIndeeAndSetTargetPrimarySlotIdtest, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = {};
    auto mocksimdbhelper = std::make_shared<MockSimRdbHelper>();
    EXPECT_CALL(*mocksimdbhelper, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->allLocalCacheInfo_.clear();
    EXPECT_EQ(multiSimController->SetSimLabelIndexByIccId("iccId", 1), INVALID_VALUE);

    EXPECT_EQ(multiSimController->SetTargetPrimarySlotId(true, 0), TELEPHONY_SUCCESS);

    EXPECT_EQ(multiSimController->SetTargetPrimarySlotId(false, 0), TELEPHONY_SUCCESS);
}
 
HWTEST_F(MultiSimControllerTest, IsAllCardsReadytest, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->Init(0);
    auto simStateManager1 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager1->Init(1);
    multiSimController->simStateManager_ = { simStateManager0, simStateManager1 };
    multiSimController->simStateManager_[0]->simStateHandle_ = std::make_shared<SimStateHandle>(simStateManager0);
    multiSimController->simStateManager_[0]->simStateHandle_->externalState_ = SimState::SIM_STATE_NOT_PRESENT;
    multiSimController->waitCardsReady_ = true;
    EXPECT_TRUE(multiSimController->IsAllCardsReady());
 
    multiSimController->waitCardsReady_ = false;
    EXPECT_FALSE(multiSimController->IsAllCardsReady());
 
    multiSimController->simStateManager_[0]->simStateHandle_->externalState_ = SimState::SIM_STATE_READY;
    EXPECT_FALSE(multiSimController->IsAllCardsReady());
}
 
HWTEST_F(MultiSimControllerTest, SetTargetPrimarySlotIdtest, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    EXPECT_EQ(multiSimController->SetTargetPrimarySlotId(true, 0), TELEPHONY_SUCCESS);
    EXPECT_EQ(multiSimController->SetTargetPrimarySlotId(false, 0), TELEPHONY_SUCCESS);
}
 
HWTEST_F(MultiSimControllerTest, GetSimLabeltest, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    int32_t slotId = 0;
    SimLabel simLabel;
    OHOS::system::SetParameter(ESIM_SUPPORT_PARAM, "6");
    EXPECT_EQ(multiSimController->GetSimLabel(slotId, simLabel), TELEPHONY_SUCCESS);
    slotId = 1;
    EXPECT_EQ(multiSimController->GetSimLabel(slotId, simLabel), TELEPHONY_ERR_SUCCESS);
    OHOS::system::SetParameter(ESIM_SUPPORT_PARAM, "0");
    EXPECT_EQ(multiSimController->GetSimLabel(slotId, simLabel), TELEPHONY_ERR_SUCCESS);
 
    std::shared_ptr<MockSimManager> mockeSimManager = std::make_shared<MockSimManager>();
    EXPECT_CALL(*mockeSimManager, IsEsim(_)).WillRepeatedly(
        Return(true));
    EXPECT_FALSE(CoreManagerInner::GetInstance().IsSupported(slotId));
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "2164181618486135";
    newCache[1].iccId.clear();
    multiSimController->localCacheInfo_ = newCache;
    multiSimController->allLocalCacheInfo_ = newCache;
    OHOS::system::SetParameter(LAST_DEACTIVE_PROFILE_SLOT0, "3");
    EXPECT_EQ(multiSimController->GetSimLabel(slotId, simLabel), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(simLabel.index, 1);
 
    OHOS::system::SetParameter(LAST_DEACTIVE_PROFILE_SLOT0, "");
    EXPECT_EQ(multiSimController->GetSimLabel(slotId, simLabel), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(simLabel.index, 1);
 
    OHOS::system::SetParameter(LAST_DEACTIVE_PROFILE_SLOT0, "1");
    EXPECT_EQ(multiSimController->GetSimLabel(slotId, simLabel), TELEPHONY_ERR_SUCCESS);
}
 
HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_ProcessEvent_002, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    auto radioProtocolController =
        std::make_shared<RadioProtocolController>(std::weak_ptr<TelRilManager>(telRilManager));
    AppExecFwk::InnerEvent::Pointer event = AppExecFwk::InnerEvent::
        Get(MultiSimController::WAIT_FOR_ALL_CARDS_READY_EVENT, 0);
    multiSimController->ProcessEvent(event);
    EXPECT_FALSE(multiSimController->waitCardsReady_);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_GetSimLabelIdxFromAllLocalCache, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = nullptr;
 
    int32_t simIdx = 0;
    SimRdbInfo simRdb1;
    simRdb1.simLabelIndex = 3;
    multiSimController->allLocalCacheInfo_.push_back(simRdb1);
    OHOS::system::SetParameter("persist.telephony.last_deactive_profile1", "0");
    multiSimController->GetSimLabelIdxFromAllLocalCache(simIdx, 1);
    EXPECT_EQ(simIdx, 1);
 
    OHOS::system::SetParameter("persist.telephony.last_deactive_profile0", "1");
    multiSimController->GetSimLabelIdxFromAllLocalCache(simIdx, 0);
    EXPECT_EQ(simIdx, 3);
}

HWTEST_F(MultiSimControllerTest, SavePrimaryCardInfoTest_SetPrimarySlotid, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    auto mocksimFileManager = std::make_shared<MockSimFileManager>(telRilManager, simStateManager0);
 
    EXPECT_CALL(*mocksimFileManager, GetSimIccId()).WillRepeatedly(Return(u"123456789012345678"));
    multiSimController->SavePrimaryCardInfo(0);
    EXPECT_EQ(multiSimController->lastPrimarySlotId_, 0);
 
    EXPECT_CALL(*mocksimFileManager, GetSimIccId()).WillRepeatedly(Return(u""));
    multiSimController->SavePrimaryCardInfo(0);
    EXPECT_EQ(multiSimController->lastPrimarySlotId_, 0);
 
    multiSimController->simFileManager_[0] = nullptr;
    multiSimController->SavePrimaryCardInfo(0);
    EXPECT_EQ(multiSimController->lastPrimarySlotId_, 0);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_CheckIfNeedSwitchMainSlotId, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = nullptr;

    multiSimController->targetPrimarySlotId_ = SIM_SLOT_1;
    multiSimController->CheckIfNeedSwitchMainSlotId(true);
    EXPECT_EQ(multiSimController->targetPrimarySlotId_, 1);
    multiSimController->CheckIfNeedSwitchMainSlotId(false);
    std::vector<SimRdbInfo> newCache;
    newCache.resize(1);
    newCache[0].iccId = "2164181618486135";
    newCache[0].isActive = 1;
    newCache[0].slotIndex = SIM_SLOT_3;
    multiSimController->localCacheInfo_ = newCache;
    multiSimController->CheckIfNeedSwitchMainSlotId(true);
    EXPECT_EQ(multiSimController->targetPrimarySlotId_, INVALID_VALUE);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_SetTargetPrimarySlotId001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = nullptr;
    
    multiSimController->SetTargetPrimarySlotId(true, SIM_SLOT_1);
    bool ret = multiSimController->HasInnerEvent(MultiSimController::WAIT_FOR_ALL_CARDS_READY_EVENT);
    EXPECT_TRUE(ret);
    multiSimController->RemoveEvent(MultiSimController::WAIT_FOR_ALL_CARDS_READY_EVENT);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_SavePrimarySlotId001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    int32_t maxSlotCount = SIM_SLOT_COUNT_MD + 1;
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager(maxSlotCount, nullptr);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager(maxSlotCount, nullptr);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = nullptr;

    EXPECT_EQ(multiSimController->SavePrimarySlotId(maxSlotCount), TELEPHONY_ERR_ARGUMENT_INVALID);
    EXPECT_EQ(multiSimController->SavePrimarySlotId(SIM_SLOT_1), TELEPHONY_ERR_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_GetListFromDataBase001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<MockSimRdbHelper> mocksimrdbhelper =std::make_shared<MockSimRdbHelper>();
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->Init();
    auto radioProtocolController =
        std::make_shared<RadioProtocolController>(std::weak_ptr<TelRilManager>(telRilManager));
    radioProtocolController->Init();
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, QueryAllValidData(_)).Times(AnyNumber()).WillOnce(Return(TELEPHONY_SUCCESS));
    std::vector<SimRdbInfo> newCache;
    multiSimController->localCacheInfo_ = newCache;
    bool ret1 = multiSimController->GetListFromDataBase(false);
    EXPECT_EQ(ret1, true);
    EXPECT_CALL(*simDb, QueryAllValidData(_)).Times(AnyNumber()).WillRepeatedly(Return(TELEPHONY_ERROR));
    multiSimController->refreshLocalCacheRemainCount_ = 1;
    bool ret2 = multiSimController->GetListFromDataBase(true);
    EXPECT_EQ(ret2, false);
    bool ret3 = multiSimController->GetListFromDataBase(false);
    EXPECT_EQ(ret3, false);
}
 
HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_GetAllListFromDataBase001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<MockSimRdbHelper> mocksimrdbhelper =std::make_shared<MockSimRdbHelper>();
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->Init();
    auto radioProtocolController =
        std::make_shared<RadioProtocolController>(std::weak_ptr<TelRilManager>(telRilManager));
    radioProtocolController->Init();
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, QueryAllData(_)).Times(AnyNumber()).WillOnce(Return(TELEPHONY_SUCCESS));
    std::vector<SimRdbInfo> newCache;
    multiSimController->allLocalCacheInfo_ = newCache;
    bool ret1 = multiSimController->GetAllListFromDataBase(false);
    EXPECT_EQ(ret1, true);
    EXPECT_CALL(*simDb, QueryAllData(_)).Times(AnyNumber()).WillRepeatedly(Return(TELEPHONY_ERROR));
    multiSimController->refreshLocalCacheRemainCount_ = 1;
    bool ret2 = multiSimController->GetAllListFromDataBase(true);
    EXPECT_EQ(ret2, false);
    bool ret3 = multiSimController->GetAllListFromDataBase(false);
    EXPECT_EQ(ret3, false);
}

HWTEST_F(MultiSimControllerTest, SimCacheSyncManager_SyncCacheOnUserSwitch_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    
    auto cacheSyncManager = std::make_unique<SimCacheSyncManager>(multiSimController);
    
    int32_t result = cacheSyncManager->SyncCacheOnUserSwitch(100, -1);
    EXPECT_EQ(result, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, SimCacheSyncManager_SyncCacheOnUserSwitch_002, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    
    auto cacheSyncManager = std::make_unique<SimCacheSyncManager>(multiSimController);
    
    int32_t result = cacheSyncManager->SyncCacheOnUserSwitch(101, 100);
    EXPECT_EQ(result, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, SimCacheSyncManager_SyncCacheOnUserSwitch_003, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    
    auto cacheSyncManager = std::make_unique<SimCacheSyncManager>(multiSimController);
    
    int32_t result = cacheSyncManager->SyncCacheOnUserSwitch(100, 101);
    EXPECT_EQ(result, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, SimCacheSyncManager_SyncCacheOnUserSwitch_004, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    
    auto cacheSyncManager = std::make_unique<SimCacheSyncManager>(multiSimController);
    
    SimRdbInfo localRecord;
    localRecord.iccId = "12345123451234512345";
    localRecord.showName = "主空间卡";
    localRecord.phoneNumber = "13800138000";
    localRecord.slotIndex = 0;
    localRecord.cardType = 1;
    localRecord.imsSwitch = 1;
    localRecord.isMainCard = 1;
    localRecord.isVoiceCard = 1;
    localRecord.isMessageCard = 1;
    localRecord.isCellularDataCard = 1;
    localRecord.isActive = 1;
    localRecord.isEsim = 0;
    localRecord.simLabelIndex = 1;
    
    std::vector<SimRdbInfo> cache;
    {
        std::unique_lock<ffrt::shared_mutex> lock(multiSimController->mutex_);
        cache = multiSimController->allLocalCacheInfo_;
        cache.push_back(localRecord);
    }
    
    int32_t result = cacheSyncManager->SyncCacheOnUserSwitch(101, 100);
    EXPECT_EQ(result, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, SimCacheSyncManager_SyncCacheOnUserSwitch_005, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    
    auto cacheSyncManager = std::make_unique<SimCacheSyncManager>(multiSimController);
    
    SimRdbInfo localRecord;
    localRecord.iccId = "12345123451234512345";
    localRecord.showName = "隐私空间卡";
    localRecord.phoneNumber = "13900139000";
    localRecord.slotIndex = 0;
    localRecord.cardType = 1;
    localRecord.imsSwitch = 1;
    localRecord.isMainCard = 1;
    localRecord.isVoiceCard = 1;
    localRecord.isMessageCard = 1;
    localRecord.isCellularDataCard = 1;
    localRecord.isActive = 1;
    localRecord.isEsim = 0;
    localRecord.simLabelIndex = 1;
    
    std::vector<SimRdbInfo> cache;
    {
        std::unique_lock<ffrt::shared_mutex> lock(multiSimController->mutex_);
        cache = multiSimController->allLocalCacheInfo_;
        cache.push_back(localRecord);
    }
    
    int32_t result = cacheSyncManager->SyncCacheOnUserSwitch(100, 101);
    EXPECT_EQ(result, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, SimCacheSyncManager_SyncCacheOnUserSwitch_006, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    
    auto cacheSyncManager = std::make_unique<SimCacheSyncManager>(multiSimController);
    
    SimRdbInfo localRecord;
    localRecord.iccId = "12345123451234512345";
    localRecord.showName = "主空间卡";
    localRecord.phoneNumber = "13800138000";
    localRecord.slotIndex = 0;
    localRecord.cardType = 1;
    localRecord.imsSwitch = 1;
    localRecord.isMainCard = 1;
    localRecord.isVoiceCard = 1;
    localRecord.isMessageCard = 1;
    localRecord.isCellularDataCard = 1;
    localRecord.isActive = 1;
    localRecord.isEsim = 0;
    localRecord.simLabelIndex = 1;
    
    std::vector<SimRdbInfo> cache;
    {
        std::unique_lock<ffrt::shared_mutex> lock(multiSimController->mutex_);
        cache = multiSimController->allLocalCacheInfo_;
        cache.push_back(localRecord);
    }
    
    int32_t result1 = cacheSyncManager->SyncCacheOnUserSwitch(101, 100);
    EXPECT_EQ(result1, TELEPHONY_SUCCESS);
    
    localRecord.showName = "隐私空间卡";
    localRecord.phoneNumber = "13900139000";
    
    {
        std::unique_lock<ffrt::shared_mutex> lock(multiSimController->mutex_);
        cache = multiSimController->allLocalCacheInfo_;
        cache[0].showName = "隐私空间卡";
        cache[0].phoneNumber = "13900139000";
    }
    
    int32_t result2 = cacheSyncManager->SyncCacheOnUserSwitch(100, 101);
    EXPECT_EQ(result2, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, SimCacheSyncManager_SyncCacheOnUserSwitch_007, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    
    auto cacheSyncManager = std::make_unique<SimCacheSyncManager>(multiSimController);
    
    SimRdbInfo localRecord;
    localRecord.iccId = "12345123451234512345";
    localRecord.showName = "主空间卡";
    localRecord.phoneNumber = "13800138000";
    localRecord.slotIndex = 0;
    localRecord.cardType = 1;
    localRecord.imsSwitch = 1;
    localRecord.isMainCard = 1;
    localRecord.isVoiceCard = 1;
    localRecord.isMessageCard = 1;
    localRecord.isCellularDataCard = 1;
    localRecord.isActive = 1;
    localRecord.isEsim = 0;
    localRecord.simLabelIndex = 1;
    
    std::vector<SimRdbInfo> cache;
    {
        std::unique_lock<ffrt::shared_mutex> lock(multiSimController->mutex_);
        cache = multiSimController->allLocalCacheInfo_;
        cache.push_back(localRecord);
    }
    
    int32_t result = cacheSyncManager->SyncCacheOnUserSwitch(101, 100);
    EXPECT_EQ(result, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, SimCacheSyncManager_SyncCacheOnUserSwitch_008, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    
    auto cacheSyncManager = std::make_unique<SimCacheSyncManager>(multiSimController);
    
    SimRdbInfo localRecord;
    localRecord.iccId = "12345123451234512345";
    localRecord.showName = "主空间卡";
    localRecord.phoneNumber = "13800138000";
    localRecord.slotIndex = 0;
    localRecord.cardType = 1;
    localRecord.imsSwitch = 1;
    localRecord.isMainCard = 1;
    localRecord.isVoiceCard = 1;
    localRecord.isMessageCard = 1;
    localRecord.isCellularDataCard = 1;
    localRecord.isActive = 1;
    localRecord.isEsim = 0;
    localRecord.simLabelIndex = 1;
    
    std::vector<SimRdbInfo> cache;
    {
        std::unique_lock<ffrt::shared_mutex> lock(multiSimController->mutex_);
        cache = multiSimController->allLocalCacheInfo_;
        cache.push_back(localRecord);
    }
    
    int32_t result = cacheSyncManager->SyncCacheOnUserSwitch(101, 100);
    EXPECT_EQ(result, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, SimCacheSyncManager_SyncCacheOnUserSwitch_009, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    
    auto cacheSyncManager = std::make_unique<SimCacheSyncManager>(multiSimController);
    
    int32_t result = cacheSyncManager->SyncCacheOnUserSwitch(100, 100);
    EXPECT_EQ(result, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, SimCacheSyncManager_SyncCacheOnUserSwitch_010, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    
    auto cacheSyncManager = std::make_unique<SimCacheSyncManager>(multiSimController);
    
    int32_t result = cacheSyncManager->SyncCacheOnUserSwitch(102, 100);
    EXPECT_EQ(result, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, SimCacheSyncManager_SyncCacheOnUserSwitch_011, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    
    auto cacheSyncManager = std::make_unique<SimCacheSyncManager>(multiSimController);
    
    int32_t result = cacheSyncManager->SyncCacheOnUserSwitch(100, 102);
    EXPECT_EQ(result, TELEPHONY_SUCCESS);
}


HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_IsDataShareReady_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    
    // Default value should be false
    EXPECT_FALSE(multiSimController->IsDataShareReady());
    
    // Set to true
    multiSimController->SetDataShareReady(true);
    EXPECT_TRUE(multiSimController->IsDataShareReady());
    
    // Set to false
    multiSimController->SetDataShareReady(false);
    EXPECT_FALSE(multiSimController->IsDataShareReady());
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_SetDataShareReady_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    
    // Test setting to true
    multiSimController->SetDataShareReady(true);
    EXPECT_TRUE(multiSimController->IsDataShareReady());
    
    // Test setting to false
    multiSimController->SetDataShareReady(false);
    EXPECT_FALSE(multiSimController->IsDataShareReady());
    
    // Test setting to true again
    multiSimController->SetDataShareReady(true);
    EXPECT_TRUE(multiSimController->IsDataShareReady());
}

HWTEST_F(MultiSimControllerTest, MultiSimController_ClearModifiedRecords_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    
    multiSimController->MarkCacheModified();
    
    multiSimController->ClearModifiedFlag();
    
    EXPECT_FALSE(multiSimController->IsCacheModified());
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_UpdateDBActiveByIccId001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    TELEPHONY_EXT_WRAPPER.retrieveSimActiveState_ = nullptr;
    bool isActive = false;
    TELEPHONY_EXT_WRAPPER.RetrieveSimActiveState(0, isActive);
    TELEPHONY_EXT_WRAPPER.retrieveSimActiveState_ = [](int32_t slotId, bool &isActive) { return false; };
    TELEPHONY_EXT_WRAPPER.RetrieveSimActiveState(0, isActive);
    multiSimController->simDbHelper_ = nullptr;
    std::string iccid = "123456";
    multiSimController->UpdateDBActiveByIccId(iccid, 0);
    auto mockSimRdbHelper = std::make_unique<MockSimRdbHelper>();
    EXPECT_CALL(*(mockSimRdbHelper), UpdateDataByIccId(_, _)).WillRepeatedly(Return(INVALID_VALUE));
    multiSimController->simDbHelper_ = std::move(mockSimRdbHelper);
    int32_t ret = multiSimController->UpdateDBActiveByIccId(iccid, 0);
    EXPECT_NE(ret, TELEPHONY_ERR_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, SetActiveSim001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->Init(0);
    simStateManager0->simStateHandle_->iccState_.simStatus_ = ICC_CONTENT_READY;
 
    auto simStateManager1 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager1->Init(1);
    simStateManager1->simStateHandle_->iccState_.simStatus_ = ICC_CONTENT_READY;
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager_ = { simStateManager0, simStateManager1 };
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_ = { simFileManager, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager_, simFileManager_);
    multiSimController->maxCount_ = 2;
    multiSimController->radioProtocolController_ = nullptr;
    multiSimController->Init();

    auto multiSimControllerMock = std::make_shared<MultiSimControllerMock>(telRilManager,
        simStateManager_, simFileManager_);
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "21641816184861385";
    newCache[1].iccId.clear();
    newCache[0].simId = 1;
    newCache[1].simId = 2;
    multiSimController->localCacheInfo_ = newCache;
    multiSimController->isSetPrimarySlotIdInProgress_ = true;
    multiSimController->isSetActiveSimInProgress_.resize(2, 0);
    multiSimController->SetActiveSim(0, 0);
    multiSimController->SetActiveSim(-1, 1);
    EXPECT_CALL(*multiSimControllerMock, SetActiveCommonSim(0, 0, true, 0)).Times(AnyNumber())
        .WillRepeatedly(Return(TELEPHONY_ERR_SUCCESS));
    int32_t ret = multiSimController->SetActiveSim(0, 0, true);
    multiSimController->SetActiveSim(-1, 1);
    EXPECT_TRUE(ret != TELEPHONY_ERR_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_UpdateDataByIccIdRetry_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    auto multiSimController = std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<SimRdbHelper>();
    multiSimController->UpdateDataByIccIdRetryCount_ = 3;
    
    auto event = AppExecFwk::InnerEvent::Get(0);
    multiSimController->UpdateDataByIccIdRetry(event);
    
    EXPECT_EQ(multiSimController->UpdateDataByIccIdRetryCount_, 2);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_UpdateDataByIccIdRetry_002, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    auto multiSimController = std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->UpdateDataByIccIdRetryCount_ = 0;
    
    auto event = AppExecFwk::InnerEvent::Get(0);
    multiSimController->UpdateDataByIccIdRetry(event);
    
    EXPECT_EQ(multiSimController->UpdateDataByIccIdRetryCount_, 0);
}

HWTEST_F(MultiSimControllerTest, MultiSimControllerTest_IsEsimTstsMode_001, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    
    multiSimController->Init();
    
    constexpr int32_t SLOT_ID_0 = 0;
    constexpr int32_t SLOT_ID_1 = 1;
    constexpr int32_t THREE_CARD_COUNT = 2;
    
    multiSimController->tstsMode_ = 0;
    bool ret1 = multiSimController->IsEsim(SLOT_ID_0);
    
    multiSimController->tstsMode_ = SLOT_ID_1;
    bool ret2 = multiSimController->IsEsim(SLOT_ID_0);
    
    multiSimController->tstsMode_ = SLOT_ID_1;
    bool ret3 = multiSimController->IsEsim(THREE_CARD_COUNT);
    
    EXPECT_TRUE(multiSimController->localCacheInfo_.empty() || ret1 == false || ret2 == false || ret3 == false);
}

// ===== UpdateDataByIccIdForVirtualModem tests =====

HWTEST_F(MultiSimControllerTest, UpdateDataByIccIdForVirtualModem_NullDb, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = nullptr;
    multiSimController->virtualSimLabelCache_[0] = {1, 2, true};
    auto ret = multiSimController->UpdateDataByIccId(0, "12345678901234567890", 0);
    EXPECT_EQ(ret, INVALID_VALUE);
}

HWTEST_F(MultiSimControllerTest, UpdateDataByIccIdForVirtualModem_WithCache, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_[0] = {1, 3, true};
    auto ret = multiSimController->UpdateDataByIccId(0, "89860123456789012345", 0);
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 1);
}

HWTEST_F(MultiSimControllerTest, UpdateDataByIccIdForVirtualModem_NoCache_Defaults, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    // virtualSimLabelCache_ has entry for slot 0 but we test slot 1 which has no entry
    multiSimController->virtualSimLabelCache_[0] = {1, 3, true};
    auto ret = multiSimController->UpdateDataByIccIdForVirtualModem(1, "89860123456789012345");
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, UpdateDataByIccIdForVirtualModem_NullDb_Direct, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = nullptr;
    auto ret = multiSimController->UpdateDataByIccIdForVirtualModem(0, "89860123456789012345");
    EXPECT_EQ(ret, INVALID_VALUE);
}

HWTEST_F(MultiSimControllerTest, UpdateDataByIccIdForVirtualModem_EsimFalse, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_[0] = {0, 1, false};
    auto ret = multiSimController->UpdateDataByIccIdForVirtualModem(0, "89860123456789012345");
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
}

// ===== UpdateDataByIccId normal path branch tests =====

HWTEST_F(MultiSimControllerTest, UpdateDataByIccId_NoPending_NormalPath, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_.clear();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "false");
    OHOS::system::SetParameter("persist.ril.sim_switch", "0");
    auto ret = multiSimController->UpdateDataByIccId(0, "89860123456789012345", 0);
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, UpdateDataByIccId_NoMep_Slot0_Psim2Esim, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_.clear();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "false");
    OHOS::system::SetParameter("persist.ril.sim_switch", "2");
    auto ret = multiSimController->UpdateDataByIccId(0, "89860123456789012345", 0);
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, UpdateDataByIccId_NoMep_Slot1_Psim1Psim2, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_.clear();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "false");
    OHOS::system::SetParameter("persist.ril.sim_switch", "0");
    auto ret = multiSimController->UpdateDataByIccId(1, "89860123456789012345", 0);
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, UpdateDataByIccId_NoMep_Slot1_Esim, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_.clear();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "false");
    OHOS::system::SetParameter("persist.ril.sim_switch", "2");
    auto ret = multiSimController->UpdateDataByIccId(1, "89860123456789012345", 0);
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, UpdateDataByIccId_EmptyIccidPrefix, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_.clear();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "false");
    auto ret = multiSimController->UpdateDataByIccId(0, "emptyiccid0", 0);
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
}

// ===== InitIccId branch tests =====

HWTEST_F(MultiSimControllerTest, InitIccId_OldSim_UpdateDataByIccId, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->simStateHandle_ = std::make_shared<SimStateHandle>(simStateManager0);
    simStateManager0->simStateHandle_->observerHandler_ = std::make_unique<ObserverHandler>();
    simStateManager0->simStateHandle_->iccid_ = "89860123456789012345";
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    SimRdbInfo simRdbInfo;
    simRdbInfo.iccId = "89860123456789012345";
    simRdbInfo.isEsim = 0;
    EXPECT_CALL(*simDb, QueryDataByIccId(_, _))
        .WillRepeatedly(DoAll(SetArgReferee<1>(simRdbInfo), Return(0)));
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_.clear();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "false");
    bool ret = multiSimController->InitIccId(0);
    EXPECT_TRUE(ret);
}

HWTEST_F(MultiSimControllerTest, InitIccId_NewSim_InsertData, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->simStateHandle_ = std::make_shared<SimStateHandle>(simStateManager0);
    simStateManager0->simStateHandle_->observerHandler_ = std::make_unique<ObserverHandler>();
    simStateManager0->simStateHandle_->iccid_ = "89860123456789012345";
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    SimRdbInfo simRdbInfo;
    simRdbInfo.iccId.clear();
    EXPECT_CALL(*simDb, QueryDataByIccId(_, _))
        .WillRepeatedly(DoAll(SetArgReferee<1>(simRdbInfo), Return(0)));
    EXPECT_CALL(*simDb, InsertData(_, _)).WillRepeatedly(Return(1));
    multiSimController->virtualSimLabelCache_.clear();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "false");
    bool ret = multiSimController->InitIccId(0);
    EXPECT_TRUE(ret);
}

HWTEST_F(MultiSimControllerTest, InitIccId_OldSim_EsimMismatch, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->simStateHandle_ = std::make_shared<SimStateHandle>(simStateManager0);
    simStateManager0->simStateHandle_->observerHandler_ = std::make_unique<ObserverHandler>();
    simStateManager0->simStateHandle_->iccid_ = "89860123456789012345";
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    SimRdbInfo simRdbInfo;
    simRdbInfo.iccId = "89860123456789012345";
    simRdbInfo.isEsim = 1;
    EXPECT_CALL(*simDb, QueryDataByIccId(_, _))
        .WillRepeatedly(DoAll(SetArgReferee<1>(simRdbInfo), Return(0)));
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_.clear();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "false");
    bool ret = multiSimController->InitIccId(0);
    // IsEsim(slotId) returns true in test env (simRdbInfo.isEsim=1 matches) → no mismatch → returns true
    EXPECT_TRUE(ret);
}

HWTEST_F(MultiSimControllerTest, InitIccId_OldSim_WithPendingCache_VirtualModem, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->simStateHandle_ = std::make_shared<SimStateHandle>(simStateManager0);
    simStateManager0->simStateHandle_->observerHandler_ = std::make_unique<ObserverHandler>();
    simStateManager0->simStateHandle_->iccid_ = "89860123456789012345";
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    SimRdbInfo simRdbInfo;
    simRdbInfo.iccId = "89860123456789012345";
    simRdbInfo.isEsim = 0;
    EXPECT_CALL(*simDb, QueryDataByIccId(_, _))
        .WillRepeatedly(DoAll(SetArgReferee<1>(simRdbInfo), Return(0)));
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_[0] = {1, 2, true};
    bool ret = multiSimController->InitIccId(0);
    EXPECT_TRUE(ret);
}

HWTEST_F(MultiSimControllerTest, InitIccId_SlotIdGEMaxCount, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->simStateHandle_ = std::make_shared<SimStateHandle>(simStateManager0);
    simStateManager0->simStateHandle_->observerHandler_ = std::make_unique<ObserverHandler>();
    simStateManager0->simStateHandle_->iccid_ = "89860123456789012345";
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    SimRdbInfo simRdbInfo;
    simRdbInfo.iccId = "89860123456789012345";
    simRdbInfo.isEsim = 0;
    EXPECT_CALL(*simDb, QueryDataByIccId(_, _))
        .WillRepeatedly(DoAll(SetArgReferee<1>(simRdbInfo), Return(0)));
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_.clear();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "false");
    multiSimController->maxCount_ = 0;
    bool ret = multiSimController->InitIccId(0);
    EXPECT_TRUE(ret);
}

HWTEST_F(MultiSimControllerTest, InitIccId_WithMepSupport, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->simStateHandle_ = std::make_shared<SimStateHandle>(simStateManager0);
    simStateManager0->simStateHandle_->observerHandler_ = std::make_unique<ObserverHandler>();
    simStateManager0->simStateHandle_->iccid_ = "89860123456789012345";
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    SimRdbInfo simRdbInfo;
    simRdbInfo.iccId = "89860123456789012345";
    simRdbInfo.isEsim = 0;
    EXPECT_CALL(*simDb, QueryDataByIccId(_, _))
        .WillRepeatedly(DoAll(SetArgReferee<1>(simRdbInfo), Return(0)));
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_.clear();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "true");
    bool ret = multiSimController->InitIccId(0);
    EXPECT_TRUE(ret);
}

HWTEST_F(MultiSimControllerTest, InitIccId_UpdateDataByIccIdFail, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->simStateHandle_ = std::make_shared<SimStateHandle>(simStateManager0);
    simStateManager0->simStateHandle_->observerHandler_ = std::make_unique<ObserverHandler>();
    simStateManager0->simStateHandle_->iccid_ = "89860123456789012345";
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    SimRdbInfo simRdbInfo;
    simRdbInfo.iccId = "89860123456789012345";
    simRdbInfo.isEsim = 0;
    EXPECT_CALL(*simDb, QueryDataByIccId(_, _))
        .WillRepeatedly(DoAll(SetArgReferee<1>(simRdbInfo), Return(0)));
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(INVALID_VALUE));
    multiSimController->virtualSimLabelCache_.clear();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "false");
    bool ret = multiSimController->InitIccId(0);
    EXPECT_FALSE(ret);
}

HWTEST_F(MultiSimControllerTest, InitIccId_OldSim_EsimMatch, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->simStateHandle_ = std::make_shared<SimStateHandle>(simStateManager0);
    simStateManager0->simStateHandle_->observerHandler_ = std::make_unique<ObserverHandler>();
    simStateManager0->simStateHandle_->iccid_ = "89860123456789012345";
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    SimRdbInfo simRdbInfo;
    simRdbInfo.iccId = "89860123456789012345";
    simRdbInfo.isEsim = 0;
    EXPECT_CALL(*simDb, QueryDataByIccId(_, _))
        .WillRepeatedly(DoAll(SetArgReferee<1>(simRdbInfo), Return(0)));
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_.clear();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "true");
    bool ret = multiSimController->InitIccId(0);
    EXPECT_TRUE(ret);
}

HWTEST_F(MultiSimControllerTest, UpdateDataByIccId_WithMep_EsimTrue, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_.clear();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "true");
    auto ret = multiSimController->UpdateDataByIccId(0, "89860123456789012345", 0);
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, UpdateDataByIccId_WithMep_EmptyIccid, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_.clear();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "true");
    auto ret = multiSimController->UpdateDataByIccId(0, "emptyiccid0", 0);
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
}

// ===== GetSimLabelFromVirtualModem branch tests (pending cache is the judge) =====

HWTEST_F(MultiSimControllerTest, GetSimLabelFromVirtualModem_FromLocalCache, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_.clear();
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "89860123456789012345";
    newCache[0].isEsim = true;
    newCache[0].simLabelIndex = ESIM1;
    multiSimController->localCacheInfo_ = newCache;
    SimLabel simLabel;
    int32_t ret = multiSimController->GetSimLabel(0, simLabel);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, GetSimLabelFromVirtualModem_NoCacheNoLocal_Fail, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_.clear();
    multiSimController->localCacheInfo_.clear();
    SimLabel simLabel;
    // No pending cache, no localCache → GetSimLabelFromVirtualModem returns FAIL
    // → falls through to GetParameter path
    int32_t ret = multiSimController->GetSimLabel(0, simLabel);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
}

HWTEST_F(MultiSimControllerTest, GetSimLabelFromVirtualModem_PendingCacheAlways_ReturnSuccess, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_[0] = {1, 2, true};
    SimLabel simLabel;
    int32_t ret = multiSimController->GetSimLabel(0, simLabel);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(simLabel.index, 2);
}

// ===== ApplySimLabelToCache branch tests =====

HWTEST_F(MultiSimControllerTest, ApplySimLabelToCache_NoPending_Return, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_.clear();
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "89860123456789012345";
    multiSimController->localCacheInfo_ = newCache;
    // No pending cache → ApplySimLabelToCache returns immediately
    multiSimController->ApplySimLabelToCache(0);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 0);
    // localCacheInfo_ should be unchanged
    EXPECT_EQ(multiSimController->localCacheInfo_[0].simLabelIndex, 0);
}

HWTEST_F(MultiSimControllerTest, ApplySimLabelToCache_LocalCacheEmpty_NoApply, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_[0] = {1, 3, true};
    multiSimController->localCacheInfo_.clear();
    multiSimController->ApplySimLabelToCache(0);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 1);
}

HWTEST_F(MultiSimControllerTest, ApplySimLabelToCache_LocalCacheIccIdEmpty_NoApply, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_[0] = {1, 3, true};
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId.clear();
    multiSimController->localCacheInfo_ = newCache;
    multiSimController->ApplySimLabelToCache(0);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 1);
}

HWTEST_F(MultiSimControllerTest, ApplySimLabelToCache_SlotOutOfRange_NoApply, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_[5] = {1, 7, true};
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "89860123456789012345";
    multiSimController->localCacheInfo_ = newCache;
    multiSimController->ApplySimLabelToCache(5);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(5), 1);
}

// ===== UpdateDataByIccIdForVirtualModem default values test =====

HWTEST_F(MultiSimControllerTest, UpdateDataByIccIdForVirtualModem_NoCache_DefaultValues, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->simStateHandle_ = std::make_shared<SimStateHandle>(simStateManager0);
    simStateManager0->simStateHandle_->observerHandler_ = std::make_unique<ObserverHandler>();
    simStateManager0->simStateHandle_->iccid_ = "89860123456789012345";
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, QueryDataByIccId(_, _)).WillRepeatedly(Return(0));
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_.clear();
    // No pending cache → default isEsim=false, simLabelIndex=PSIM1
    auto ret = multiSimController->UpdateDataByIccId(0, "89860123456789012345", 0);
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
}

// ===== SetSimLabelInfo with simType != INVALID_VALUE and ApplySimLabelToCache =====

HWTEST_F(MultiSimControllerTest, SetSimLabelInfo_Normal_WithLocalCache_Applied, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<SimRdbHelper>();
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "89860123456789012345";
    multiSimController->localCacheInfo_ = newCache;
    // simType != INVALID_VALUE → set cache, then ApplySimLabelToCache
    int32_t ret = multiSimController->SetSimLabelInfo(0, 0, PSIM1, false);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 1);
    EXPECT_EQ(multiSimController->localCacheInfo_[0].simLabelIndex, PSIM1);
    EXPECT_EQ(multiSimController->localCacheInfo_[0].isEsim, false);
    // Idempotency: re-apply with same values → early return, localCache unchanged
    multiSimController->ApplySimLabelToCache(0);
    EXPECT_EQ(multiSimController->localCacheInfo_[0].simLabelIndex, PSIM1);
    EXPECT_EQ(multiSimController->localCacheInfo_[0].isEsim, false);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 1);
}

// ===== IsEsim with no pending cache → helper fallback =====

HWTEST_F(MultiSimControllerTest, IsEsim_VirtualModemConnected_NoCache_Fallback, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_.clear();
    // No pending cache → falls through to multiSimHelper_->IsEsim
    bool ret = multiSimController->IsEsim(0);
    EXPECT_FALSE(ret);
}

// ===== UpdateDataByIccId with pending cache triggers virtual modem path =====

HWTEST_F(MultiSimControllerTest, UpdateDataByIccId_WithPendingCache_VirtualModemPath, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->simStateHandle_ = std::make_shared<SimStateHandle>(simStateManager0);
    simStateManager0->simStateHandle_->observerHandler_ = std::make_unique<ObserverHandler>();
    simStateManager0->simStateHandle_->iccid_ = "89860123456789012345";
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, QueryDataByIccId(_, _)).WillRepeatedly(Return(0));
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_[0] = {0, PSIM1, false};
    // Has pending cache → should trigger UpdateDataByIccIdForVirtualModem
    auto ret = multiSimController->UpdateDataByIccId(0, "89860123456789012345", 0);
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
    // virtualSimLabelCache_ should still exist (UpdateDataByIccIdForVirtualModem doesn't erase)
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 1);
}

// ===== UpdateDataByIccIdForVirtualModem with isEsim=true from cache =====

HWTEST_F(MultiSimControllerTest, UpdateDataByIccIdForVirtualModem_CacheIsEsimTrue, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->simStateHandle_ = std::make_shared<SimStateHandle>(simStateManager0);
    simStateManager0->simStateHandle_->observerHandler_ = std::make_unique<ObserverHandler>();
    simStateManager0->simStateHandle_->iccid_ = "89860123456789012345";
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, QueryDataByIccId(_, _)).WillRepeatedly(Return(0));
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_[0] = {1, ESIM1, true};
    auto ret = multiSimController->UpdateDataByIccId(0, "89860123456789012345", 0);
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
}

// ===== SetSimLabelInfo with simType=INVALID_VALUE on non-existent slot =====

HWTEST_F(MultiSimControllerTest, SetSimLabelInfo_ClearCache_NoExistingSlot, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_.clear();
    // Clearing non-existent slot → should still return SUCCESS
    int32_t ret = multiSimController->SetSimLabelInfo(0, INVALID_VALUE, 0, false);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 0);
}

// ===== GetSimLabel with localCache but no pending cache =====

HWTEST_F(MultiSimControllerTest, GetSimLabel_VirtualModem_LocalCache_Psim, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_.clear();
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "89860123456789012345";
    newCache[0].isEsim = false;
    newCache[0].simLabelIndex = PSIM1;
    multiSimController->localCacheInfo_ = newCache;
    SimLabel simLabel;
    int32_t ret = multiSimController->GetSimLabel(0, simLabel);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
}

// ===== GetSimLabelFromVirtualModem: pending cache returns success =====

HWTEST_F(MultiSimControllerTest, GetSimLabelFromVirtualModem_PendingCache_ReturnSuccess, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_[0] = {static_cast<int32_t>(SimType::ESIM), ESIM1, true};
    multiSimController->localCacheInfo_.clear();
    SimLabel simLabel;
    // Pending cache has entry → returns SUCCESS from pending cache
    int32_t ret = multiSimController->GetSimLabel(0, simLabel);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(simLabel.index, ESIM1);
    EXPECT_EQ(simLabel.simType, SimType::ESIM);
}

// ===== IsEsim: pending cache has isEsim=true =====

HWTEST_F(MultiSimControllerTest, IsEsim_VirtualModemConnected_PendingCache_True, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_[0] = {0, ESIM1, true};
    // Pending cache has isEsim=true → returns true from cache
    bool ret = multiSimController->IsEsim(0);
    EXPECT_TRUE(ret);
}

// ===== UpdateDataByIccIdForVirtualModem: simDbHelper_ nullptr =====

HWTEST_F(MultiSimControllerTest, UpdateDataByIccIdForVirtualModem_NullDbHelper, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = nullptr;
    multiSimController->virtualSimLabelCache_[0] = {1, ESIM1, true};
    // simDbHelper_ is null → UpdateDataByIccIdForVirtualModem returns INVALID_VALUE
    auto ret = multiSimController->UpdateDataByIccId(0, "89860123456789012345", 0);
    EXPECT_EQ(ret, INVALID_VALUE);
}

// ===== GetSimLabel: localCache with isEsim=true but no pending cache =====

HWTEST_F(MultiSimControllerTest, GetSimLabel_VirtualModem_LocalCache_Esim, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_.clear();
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "89860123456789012345";
    newCache[0].isEsim = true;
    newCache[0].simLabelIndex = ESIM1;
    multiSimController->localCacheInfo_ = newCache;
    SimLabel simLabel;
    int32_t ret = multiSimController->GetSimLabel(0, simLabel);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
}

// ===== ApplySimLabelToCache: successful apply path (pending → localCache, no erase) =====

HWTEST_F(MultiSimControllerTest, ApplySimLabelToCache_SuccessfulApply, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_ERR_SUCCESS));
    multiSimController->virtualSimLabelCache_[0] = {static_cast<int32_t>(SimType::ESIM), ESIM1, true};
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "89860123456789012345";
    newCache[0].isEsim = false;
    newCache[0].simLabelIndex = PSIM1;
    multiSimController->localCacheInfo_ = newCache;
    // All conditions met → apply to localCache, call SetSimLabelIndexByIccId (internally uses UpdateDataByIccId);
    multiSimController->ApplySimLabelToCache(0);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 1);
    EXPECT_EQ(multiSimController->localCacheInfo_[0].simLabelIndex, ESIM1);
    EXPECT_EQ(multiSimController->localCacheInfo_[0].isEsim, true);
}

// ===== SetSimLabelInfo: simType != INVALID_VALUE + no localCacheInfo → cache set but not applied =====

HWTEST_F(MultiSimControllerTest, SetSimLabelInfo_Normal_NoLocalCache_PendingOnly, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->virtualSimLabelCache_.clear();
    multiSimController->localCacheInfo_.clear();
    // simType != INVALID_VALUE → cache set, ApplySimLabelToCache called but localCache empty → not applied
    int32_t ret = multiSimController->SetSimLabelInfo(0, static_cast<int32_t>(SimType::PSIM), PSIM1, false);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 1);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_[0].simLabelIndex, PSIM1);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_[0].isEsim, false);
}

// ===== UpdateDataByIccId: no pending cache → normal path with isSupportEsimMep_ true =====

HWTEST_F(MultiSimControllerTest, UpdateDataByIccId_NoPending_MepPath, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_.clear();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "true");
    // No pending cache → normal path; isSupportEsimMep_ true → simLabelIndex from GetPsimLabelIndex
    auto ret = multiSimController->UpdateDataByIccId(0, "89860123456789012345", 0);
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
}

// ===== UpdateDataByIccId: no pending cache → normal path, non-MEP, slotId=0 =====

HWTEST_F(MultiSimControllerTest, UpdateDataByIccId_NoPending_NonMep_Slot0, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    multiSimController->virtualSimLabelCache_.clear();
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "false");
    // No pending → normal path; non-MEP; simLabelState defaults to PSIM1_PSIM2
    auto ret = multiSimController->UpdateDataByIccId(0, "89860123456789012345", 0);
    EXPECT_EQ(ret, TELEPHONY_SUCCESS);
    OHOS::system::SetParameter(SUPPORT_ESIM_MEP, "true");
}

// ===== SetIsEsimByIccId: DB IS_ESIM column + cache sync =====

HWTEST_F(MultiSimControllerTest, SetIsEsimByIccId_NullDb, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = nullptr;
    auto ret = multiSimController->SetIsEsimByIccId("89860123456789012345", true);
    EXPECT_EQ(ret, INVALID_VALUE);
}

HWTEST_F(MultiSimControllerTest, SetIsEsimByIccId_Success, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    DataShare::DataShareValuesBucket captured;
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _))
        .WillOnce(DoAll(SaveArg<1>(&captured), Return(TELEPHONY_ERR_SUCCESS)));
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "89860123456789012345";
    newCache[0].isEsim = 0;
    newCache[1].iccId = "89860987654321098765";
    newCache[1].isEsim = 0;
    multiSimController->localCacheInfo_ = newCache;
    multiSimController->allLocalCacheInfo_ = newCache;
    auto ret = multiSimController->SetIsEsimByIccId("89860123456789012345", true);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
    // DB bucket carries exactly the IS_ESIM column set to true
    EXPECT_EQ(captured.valuesMap.count(SimData::IS_ESIM), 1u);
    EXPECT_TRUE(std::get<bool>(captured.valuesMap.at(SimData::IS_ESIM)));
    // Matching-iccId cache entries are synced, non-matching untouched
    EXPECT_EQ(multiSimController->localCacheInfo_[0].isEsim, 1);
    EXPECT_EQ(multiSimController->allLocalCacheInfo_[0].isEsim, 1);
    EXPECT_EQ(multiSimController->localCacheInfo_[1].isEsim, 0);
    EXPECT_EQ(multiSimController->allLocalCacheInfo_[1].isEsim, 0);
}

HWTEST_F(MultiSimControllerTest, SetIsEsimByIccId_DbFail, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_ERR_DATABASE_WRITE_FAIL));
    std::vector<SimRdbInfo> newCache;
    newCache.resize(1);
    newCache[0].iccId = "89860123456789012345";
    newCache[0].isEsim = 0;
    multiSimController->localCacheInfo_ = newCache;
    auto ret = multiSimController->SetIsEsimByIccId("89860123456789012345", true);
    // DB write failure → INVALID_VALUE and cache not synced
    EXPECT_EQ(ret, INVALID_VALUE);
    EXPECT_EQ(multiSimController->localCacheInfo_[0].isEsim, 0);
}

// ===== SetSimLabelInfo INVALID_VALUE branch: also resets DB is_esim for the slot =====

HWTEST_F(MultiSimControllerTest, SetSimLabelInfo_ClearCache_ResetsDbIsEsim, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    DataShare::DataShareValuesBucket captured;
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _))
        .WillOnce(DoAll(SaveArg<1>(&captured), Return(TELEPHONY_ERR_SUCCESS)));
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "89860123456789012345";
    newCache[0].isEsim = 1;
    multiSimController->localCacheInfo_ = newCache;
    multiSimController->virtualSimLabelCache_[0] = {1, 2, true};
    int32_t ret = multiSimController->SetSimLabelInfo(0, INVALID_VALUE, 0, false);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 0);
    // Slot has iccId in localCache → DB is_esim reset to false for that iccId
    EXPECT_EQ(captured.valuesMap.count(SimData::IS_ESIM), 1u);
    EXPECT_FALSE(std::get<bool>(captured.valuesMap.at(SimData::IS_ESIM)));
    // localCacheInfo_ isEsim also synced by SetIsEsimByIccId
    EXPECT_EQ(multiSimController->localCacheInfo_[0].isEsim, 0);
}

// ===== ApplySimLabelToCache: idempotent early-exit + dual DB write (SIM_LABEL_INDEX + IS_ESIM) =====

HWTEST_F(MultiSimControllerTest, ApplySimLabelToCache_Idempotent_NoDbWrite, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).Times(0);
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "89860123456789012345";
    newCache[0].simLabelIndex = 5;
    newCache[0].isEsim = 1;
    multiSimController->localCacheInfo_ = newCache;
    // Cache already matches localCache (index 5, isEsim true) → early return, no DB write
    multiSimController->virtualSimLabelCache_[0] = {1, 5, true};
    multiSimController->ApplySimLabelToCache(0);
}

HWTEST_F(MultiSimControllerTest, SetSimLabelInfo_SlotInit_WritesLabelAndIsEsimToDb, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    DataShare::DataShareValuesBucket labelBucket;
    DataShare::DataShareValuesBucket esimBucket;
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _))
        .WillOnce(DoAll(SaveArg<1>(&labelBucket), Return(TELEPHONY_ERR_SUCCESS)))
        .WillOnce(DoAll(SaveArg<1>(&esimBucket), Return(TELEPHONY_ERR_SUCCESS)));
    std::vector<SimRdbInfo> newCache;
    newCache.resize(2);
    newCache[0].iccId = "89860123456789012345";
    newCache[0].simLabelIndex = PSIM1;
    newCache[0].isEsim = 0;
    multiSimController->localCacheInfo_ = newCache;
    multiSimController->allLocalCacheInfo_ = newCache;
    int32_t ret = multiSimController->SetSimLabelInfo(0, 1, 5, true);
    EXPECT_EQ(ret, TELEPHONY_ERR_SUCCESS);
    // ApplySimLabelToCache wrote both SIM_LABEL_INDEX and IS_ESIM to DB for the iccId
    EXPECT_EQ(labelBucket.valuesMap.count(SimData::SIM_LABEL_INDEX), 1u);
    EXPECT_EQ(std::get<int64_t>(labelBucket.valuesMap.at(SimData::SIM_LABEL_INDEX)), 5);
    EXPECT_EQ(esimBucket.valuesMap.count(SimData::IS_ESIM), 1u);
    EXPECT_TRUE(std::get<bool>(esimBucket.valuesMap.at(SimData::IS_ESIM)));
    // localCache applied + pending cache kept as dmodem judge
    EXPECT_EQ(multiSimController->localCacheInfo_[0].simLabelIndex, 5);
    EXPECT_EQ(multiSimController->localCacheInfo_[0].isEsim, 1);
    EXPECT_EQ(multiSimController->virtualSimLabelCache_.count(0), 1);
}

// ===== InitIccId: HasVirtualSimLabel gate on the esim-mismatch guard =====

HWTEST_F(MultiSimControllerTest, InitIccId_OldSim_EsimMismatch_WithVirtualCache, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    auto simStateManager0 = std::make_shared<Telephony::SimStateManager>(telRilManager);
    simStateManager0->simStateHandle_ = std::make_shared<SimStateHandle>(simStateManager0);
    simStateManager0->simStateHandle_->observerHandler_ = std::make_unique<ObserverHandler>();
    simStateManager0->simStateHandle_->iccid_ = "89860123456789012345";
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager;
    simStateManager.push_back(simStateManager0);
    simStateManager.push_back(nullptr);
    auto simFileManager = std::make_shared<SimFileManager>(telRilManager, simStateManager0);
    simFileManager->simFile_ = CreateTestSimFile(simStateManager0);
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager_;
    simFileManager_.push_back(simFileManager);
    simFileManager_.push_back(nullptr);
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager_);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    SimRdbInfo simRdbInfo;
    simRdbInfo.iccId = "89860123456789012345";
    simRdbInfo.isEsim = 1;
    EXPECT_CALL(*simDb, QueryDataByIccId(_, _))
        .WillRepeatedly(DoAll(SetArgReferee<1>(simRdbInfo), Return(0)));
    EXPECT_CALL(*simDb, UpdateDataByIccId(_, _)).WillRepeatedly(Return(TELEPHONY_SUCCESS));
    // Virtual cache present with isEsim=false while DB says isEsim=1 → guard fires → return false
    // (G674 deadlock branch, only reachable when HasVirtualSimLabel(slotId) is true)
    multiSimController->virtualSimLabelCache_[0] = {0, 1, false};
    bool ret = multiSimController->InitIccId(0);
    multiSimController->InitIccId(1);
    EXPECT_FALSE(ret);
}

// ===== InsertData: virtual sim label overrides geometric label for new cards =====

HWTEST_F(MultiSimControllerTest, InsertData_UseVirtualSimLabel, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    DataShare::DataShareValuesBucket captured;
    EXPECT_CALL(*simDb, InsertData(_, _))
        .WillOnce(DoAll(SaveArg<1>(&captured), Return(1)));
    multiSimController->virtualSimLabelCache_[0] = {1, 5, true};
    // New card in slot 0: geometric label would be PSIM1(1); virtual cache holds 5 → 5 wins
    auto ret = multiSimController->InsertData(0, "89860000000000000001");
    EXPECT_EQ(ret, 1);
    EXPECT_EQ(captured.valuesMap.count(SimData::SIM_LABEL_INDEX), 1u);
    EXPECT_EQ(std::get<int64_t>(captured.valuesMap.at(SimData::SIM_LABEL_INDEX)), 5);
}

HWTEST_F(MultiSimControllerTest, InsertData_EmptyIccId_KeepsInvalidLabel, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);
    multiSimController->simDbHelper_ = std::make_unique<MockSimRdbHelper>();
    auto simDb = static_cast<MockSimRdbHelper*>(multiSimController->simDbHelper_.get());
    DataShare::DataShareValuesBucket captured;
    EXPECT_CALL(*simDb, InsertData(_, _))
        .WillOnce(DoAll(SaveArg<1>(&captured), Return(1)));
    multiSimController->virtualSimLabelCache_[0] = {1, 5, true};
    // emptyiccid prefix → simLabelIndex forced INVALID_VALUE; virtual cache must NOT override
    auto ret = multiSimController->InsertData(0, "emptyiccid0");
    EXPECT_EQ(ret, 1);
    EXPECT_EQ(captured.valuesMap.count(SimData::SIM_LABEL_INDEX), 1u);
    EXPECT_EQ(std::get<int64_t>(captured.valuesMap.at(SimData::SIM_LABEL_INDEX)),
        static_cast<int64_t>(INVALID_VALUE));
}

/**
 * @tc.number   Telephony_Sim_MultiSimController_GetSlotIdBySimLabel_0100
 * @tc.name     MultiSimController::GetSlotIdBySimLabel
 * @tc.desc     Branch coverage: empty cache, psim/esim match, no match, invalid iccid skip
 */
HWTEST_F(MultiSimControllerTest, GetSlotIdBySimLabelTest, Function | MediumTest | Level1)
{
    std::shared_ptr<TelRilManager> telRilManager = std::make_shared<TelRilManager>();
    std::vector<std::shared_ptr<Telephony::SimStateManager>> simStateManager = { nullptr, nullptr };
    std::vector<std::shared_ptr<Telephony::SimFileManager>> simFileManager = { nullptr, nullptr };
    std::shared_ptr<Telephony::MultiSimController> multiSimController =
        std::make_shared<MultiSimController>(telRilManager, simStateManager, simFileManager);

    // empty cache -> INVALID_VALUE
    SimLabel psimQuery;
    psimQuery.simType = SimType::PSIM;
    psimQuery.index = 1;
    EXPECT_EQ(multiSimController->GetSlotIdBySimLabel(psimQuery), INVALID_VALUE);

    // populate cache: slot0 = PSIM index1, slot1 = ESIM index1
    SimRdbInfo info0;
    info0.iccId = "89860123456789012345";
    info0.isEsim = 0;
    info0.simLabelIndex = 1;
    SimRdbInfo info1;
    info1.iccId = "89860123456789099999";
    info1.isEsim = 1;
    info1.simLabelIndex = 1;
    multiSimController->localCacheInfo_.push_back(info0);
    multiSimController->localCacheInfo_.push_back(info1);

    EXPECT_EQ(multiSimController->GetSlotIdBySimLabel(psimQuery), 0);

    SimLabel esimQuery;
    esimQuery.simType = SimType::ESIM;
    esimQuery.index = 1;
    EXPECT_EQ(multiSimController->GetSlotIdBySimLabel(esimQuery), 1);

    // no matching index -> INVALID_VALUE
    SimLabel noMatch;
    noMatch.simType = SimType::PSIM;
    noMatch.index = 9;
    EXPECT_EQ(multiSimController->GetSlotIdBySimLabel(noMatch), INVALID_VALUE);

    // invalid iccid entry is skipped -> still no match
    SimRdbInfo bad;
    bad.iccId = INVALID_ICCID;
    bad.isEsim = 0;
    bad.simLabelIndex = 9;
    multiSimController->localCacheInfo_.push_back(bad);
    EXPECT_EQ(multiSimController->GetSlotIdBySimLabel(noMatch), INVALID_VALUE);
}
} // namespace Telephony
} // namespace OHOS
