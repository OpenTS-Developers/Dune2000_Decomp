/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_SIDE_H
#define DUNE_SIDE_H

#include "always.h"
#include "unit.h"

#define kMaxSides 8
#define kStarportSlotCount 8
#define kUpgradeSlotCount 8
#define kMaxBuildIcons 60
#define MAX_BUILDABLE_UNITS 10
#define kMaxDeliveries 10
#define kMaxDeliverySize 40
#define kPickupQueueSize 32

struct TSideDelivery {
	u1 x;
	u1 y;
	bf dispatched;
	u1 status;
	u4 tick;
	u1 unitTypes[kMaxDeliverySize];
	u1 unknown0030[5]; // Never read or written.
	u1 type;
	u1 deployAction;
};
LAYOUT_CHECK(SideDeliverySizeCheck, sizeof(TSideDelivery) == 0x38);
LAYOUT_CHECK(SideDeliveryOffsetsCheck, offsetof(TSideDelivery, status) == 0x03 && offsetof(TSideDelivery, tick) == 0x04 &&
	offsetof(TSideDelivery, unitTypes) == 0x08 && offsetof(TSideDelivery, type) == 0x35 &&
	offsetof(TSideDelivery, deployAction) == 0x36);

enum eSidePickupQueueStatus {
	eSidePickupQueueFree = 0,
	eSidePickupQueueAwaitingCarrier = 1,
	eSidePickupQueueCarrierAssigned = 2,
	eSidePickupQueueReleasePending = 3,
	eSidePickupQueueTransporting = 4
};

struct TSideQueueEntry {
	u1 fromX;
	u1 fromY;
	u1 toX;
	u1 toY;
	u1 unknown0004; // AddToQueue sets it: 1 from the AI, 100 from the unit code; never read.
	u1 status;
	u2 unitIndex;
	u2 carrierIndex;
	u4 waitTicks;
	s4 resumeState;
};
LAYOUT_CHECK(SideQueueLayoutCheck, sizeof(TSideQueueEntry) == 0x14 && offsetof(TSideQueueEntry, status) == 5 &&
	offsetof(TSideQueueEntry, unitIndex) == 6 && offsetof(TSideQueueEntry, waitTicks) == 0x0C &&
	offsetof(TSideQueueEntry, resumeState) == 0x10);
LAYOUT_CHECK(SideQueueCarrierWidthCheck, offsetof(TSideQueueEntry, carrierIndex) == 8 && sizeof(((TSideQueueEntry *)0)->carrierIndex) == 2 &&
	offsetof(TSideQueueEntry, waitTicks) == 0x0C);

struct TSideBuildJob {
	s2 itemType;
	u2 progress;
	u2 previousProgress;
	float accruedCost;
	u4 paidCost;
	bf onHold;
	bf specialOrderPending;
};
LAYOUT_CHECK(SideResetRecordLayoutCheck, sizeof(TSideBuildJob) == 0x14 && offsetof(TSideBuildJob, previousProgress) == 4 &&
	sizeof(((TSideBuildJob *)0)->previousProgress) == 2 && offsetof(TSideBuildJob, accruedCost) == 8 &&
	sizeof(((TSideBuildJob *)0)->accruedCost) == 4 && offsetof(TSideBuildJob, paidCost) == 0x0C &&
	sizeof(((TSideBuildJob *)0)->paidCost) == 4 && offsetof(TSideBuildJob, onHold) == 0x10 &&
	sizeof(((TSideBuildJob *)0)->onHold) == 1 && offsetof(TSideBuildJob, specialOrderPending) == 0x11);
LAYOUT_CHECK(SideResetBuildOffsetsCheck, offsetof(TSideBuildJob, itemType) == 0 && offsetof(TSideBuildJob, progress) == 2 &&
	sizeof(((TSideBuildJob *)0)->itemType) == 2 && sizeof(((TSideBuildJob *)0)->progress) == 2);

#define kMaxUnitsPerSide 1000

struct TSide {
	TObject *freeObjectHead;
	TObject *freeObjectTail;
	TObject *unitHead;
	TObject *unitTail;
	TObject *buildingHead;
	TObject *buildingTail;
	TObject *bulletHead;
	TObject *bulletTail;
	TObject *explosionHead;
	TObject *explosionTail;
	/// #TODO Identify what, if anything, used this list. Save games preserve its links.
	TObject *auxiliaryObjectHead;
	TObject *auxiliaryObjectTail;
	TObject objectArray[kMaxUnitsPerSide];
	bf active;
	u1 fUnknown24251; // Init sets it to 0; never read.
	u1 sideId;
	u1 fHouseID;
	s4 spiceReal;
	u4 spiceCapacity;
	s4 cashReal;
	s4 cashDrip;
	s4 spiceDrip;
	u4 pendingUnitCounts[60];
	u4 stockCounts[60];
	u4 starportPrices[60];
	u4 fStarportPriceUpdateCountdown;
	u4 fStarportStockUpdateCountdown;
	s4 refund;
	u1 buildingUpgradeLevels[100];
	u4 powerProduced;
	u4 powerUsed;
	u4 powerPercent;
	u4 drawnPowerPercent;
	u1 harvesterCount;
	s4 fUnknown245BC; // Init sets it to -1; never read.
	u1 fCarryallCount;
	u1 buildingCounts[100];
	u4 currentUnits[60];
	bf buildableBuildings[100];
	u4 harvested;
	u4 fUnitsBuilt;
	u4 fBuildingsBuilt;
	u4 fUnitsBuiltByType[60];
	u4 fBuildingsBuiltByType[100];
	u4 unitsLost;
	u4 buildingsLost;
	u4 fUnitsLostByType[60];
	u4 fBuildingsLostByType[100];
	u4 unitsKilled;
	u4 buildingsDestroyed;
	u4 fUnitsKilledByTypeAndSide[60][kMaxSides];
	u4 fBuildingsDestroyedByTypeAndSide[100][kMaxSides];
	u2 primaryConyard;
	u2 primaryLightFactory;
	u2 primaryHeavyFactory;
	u2 primaryHighTech;
	u2 primaryAtHighTech;
	u2 primaryBarracks;
	u2 primaryWor;
	u2 primaryStarport;
	u2 fPrimaryAtreidesPalace;
	u2 fPrimaryHarkonnenPalace;
	u2 fPrimaryOrdosPalace;
	TUnit *fLastAddedUnit;
	u4 buildingIconCount;
	u4 fPreviousBuildingIconCount;
	u4 buildingIcons[kMaxBuildIcons];
	u4 unitIconCount;
	u4 fPreviousUnitIconCount;
	u4 unitIcons[kMaxBuildIcons];
	bf fStarportPurchasePending;
	bf fStarportDeliveryPending;
	s4 starportTypes[kStarportSlotCount];
	s4 upgradeTypes[kUpgradeSlotCount];
	u1 baseAreaMinY;
	u1 baseAreaMaxY;
	u1 baseAreaMinX;
	u1 baseAreaMaxX;
	TSideDelivery deliveries[kMaxDeliveries];
	TSideBuildJob fBuildingBuildJob;
	TSideBuildJob fUnitBuildJobs[MAX_BUILDABLE_UNITS];
	TSideBuildJob fUpgradeBuildJob;
	TSideQueueEntry queue[kPickupQueueSize];
	u1 queueCount;
	u1 queueMinimumCount;
	u4 fUnknown26890[64]; // Cleared by Init; never used after that.

	void Init(u1 side, u1 houseId);
	void SetInitialCash();
	TObject *TakePoolSlot();
	void AddThingToLists(TObject *slot, u4 kind);
	void RemoveThingFromLists(TObject *slot);
	void RecalcBuildings();
	u1 MyVersionOfBuilding(u1 group, bf skipPresent);
	u1 MyVersionOfUnit(u1 group, bf skipPresent);
	void ClearBuildIcons();
	void AddBuildingIcon(u1 icon);
	void AddUnitIcon(u1 icon);
	s1 GetFreeQueuePos(TUnit *unit);
	bf AddToQueue(TUnit *unit, u2 index, u1 position, u1 attribute, s4 resumeState);
	s1 FindPickupQueuePos(TUnit *carrier);
	bf IsClosestPickupCarrier(TUnit *carrier, u1 position);
	void GetBattleFieldPos(s4 *x, s4 *y, bf selectUnit);
	void UpdateQueue();
	void UpdateDeliveries();
	void RemovePrimaryBuilding(u1 type, u2 index);
	void UpdateStarport();
	void ClearUnitSelection();
	void ClearBuildingSelection();
	bf SelectUnitGroup(u1 group, bf clearOther);
	void GetUnitGroupViewport(u1 group, s4 *x, s4 *y);
	bf FindBestBasePosition(u1 *x, u1 *y);
	void BlowupAllSurrender();
#ifdef PSX
	s4 CountObjects(TObject *object);
	s4 CountUnitsTargeting(u2 index, u1 side);
#endif
	void LetAITakeOver();
	void ISideList();
	bf ApplyRefund();
	void ClearRefund();

	bf SpendMoney(s4 cost, const ch *context);
	bf AddSpiceDrip(s4 amount);
	void AddCashDrip(s4 amount);
	void UpdateCashDrip();
	void UpdatePower();
	void ResetEnemy(u1 side);

	// ADDRESS_UNRESOLVED
	s4 GetRealMoney(void)
	{
		return spiceReal + cashReal;
	}
};
LAYOUT_CHECK(SideSizeCheck, sizeof(TSide) == 0x26990);
LAYOUT_CHECK(SideHouseIDLayoutCheck, offsetof(TSide, fHouseID) == 0x24253 && sizeof(((TSide *)0)->fHouseID) == 1 &&
	offsetof(TSide, sideId) == 0x24252);
LAYOUT_CHECK(SideQueueOffsetCheck, offsetof(TSide, queue) == 0x2660C && offsetof(TSide, queueCount) == 0x2688C);
LAYOUT_CHECK(SideIconsOffsetCheck, offsetof(TSide, buildingIconCount) == 0x260B4 && offsetof(TSide, buildingIcons) == 0x260BC &&
	offsetof(TSide, fPreviousBuildingIconCount) == 0x260B8 && sizeof(((TSide *)0)->fPreviousBuildingIconCount) == 4 &&
	offsetof(TSide, fPreviousUnitIconCount) == 0x261B0 && sizeof(((TSide *)0)->fPreviousUnitIconCount) == 4 &&
	offsetof(TSide, unitIconCount) == 0x261AC && offsetof(TSide, unitIcons) == 0x261B4);
LAYOUT_CHECK(SideQueueGateOffsetCheck, offsetof(TSide, fCarryallCount) == 0x245C0);
LAYOUT_CHECK(SideQueueMinimumOffsetCheck, offsetof(TSide, queueMinimumCount) == 0x2688D);
LAYOUT_CHECK(SidePoolOffsetCheck, offsetof(TSide, objectArray) == 0x30 && sizeof(((TSide *)0)->objectArray) == 1000 * 0x94 &&
	offsetof(TSide, freeObjectHead) == 0x00 && offsetof(TSide, unitHead) == 0x08 &&
	offsetof(TSide, buildingHead) == 0x10 && offsetof(TSide, bulletHead) == 0x18 &&
	offsetof(TSide, explosionHead) == 0x20 && offsetof(TSide, auxiliaryObjectHead) == 0x28);
LAYOUT_CHECK(SideSpiceOffsetCheck, offsetof(TSide, spiceReal) == 0x24254);
LAYOUT_CHECK(SideCashOffsetCheck, offsetof(TSide, cashReal) == 0x2425C);
LAYOUT_CHECK(SidePowerOffsetCheck, offsetof(TSide, powerProduced) == 0x245A8);
LAYOUT_CHECK(SideConyardOffsetCheck, offsetof(TSide, primaryConyard) == 0x26098);
LAYOUT_CHECK(SideStarportOffsetCheck, offsetof(TSide, primaryStarport) == 0x260A6);
LAYOUT_CHECK(SideScoreFieldsOffsetCheck, offsetof(TSide, active) == 0x24250 && offsetof(TSide, fHouseID) == 0x24253 &&
	offsetof(TSide, harvested) == 0x2477C && offsetof(TSide, fUnitsBuilt) == 0x24780 &&
	offsetof(TSide, fBuildingsBuilt) == 0x24784 && offsetof(TSide, unitsLost) == 0x24A08 &&
	offsetof(TSide, buildingsLost) == 0x24A0C && offsetof(TSide, unitsKilled) == 0x24C90 &&
	offsetof(TSide, buildingsDestroyed) == 0x24C94);
LAYOUT_CHECK(SideDrawnPowerOffsetCheck, offsetof(TSide, drawnPowerPercent) == 0x245B4);
LAYOUT_CHECK(SideBaseAreaOffsetsCheck, offsetof(TSide, baseAreaMinY) == 0x262E8 && offsetof(TSide, baseAreaMaxY) == 0x262E9 &&
	offsetof(TSide, baseAreaMinX) == 0x262EA && offsetof(TSide, baseAreaMaxX) == 0x262EB);
LAYOUT_CHECK(SideDeliveriesOffsetCheck, offsetof(TSide, deliveries) == 0x262EC);
LAYOUT_CHECK(SideFlatBuildAndParticipationLayoutCheck, 
	offsetof(TSide, fBuildingBuildJob.itemType) == 0x2651C && sizeof(((TSide *)0)->fBuildingBuildJob.itemType) == 2 &&
	offsetof(TSide, fBuildingBuildJob.progress) == 0x2651E && sizeof(((TSide *)0)->fBuildingBuildJob.progress) == 2 &&
	offsetof(TSide, fBuildingBuildJob.previousProgress) == 0x26520 && sizeof(((TSide *)0)->fBuildingBuildJob.previousProgress) == 2 &&
	offsetof(TSide, fBuildingBuildJob.accruedCost) == 0x26524 && sizeof(((TSide *)0)->fBuildingBuildJob.accruedCost) == 4 &&
	offsetof(TSide, fBuildingBuildJob.paidCost) == 0x26528 && sizeof(((TSide *)0)->fBuildingBuildJob.paidCost) == 4 &&
	offsetof(TSide, fBuildingBuildJob.onHold) == 0x2652C && sizeof(((TSide *)0)->fBuildingBuildJob.onHold) == 1 &&
	offsetof(TSide, fBuildingBuildJob.specialOrderPending) == 0x2652D && sizeof(((TSide *)0)->fBuildingBuildJob.specialOrderPending) == 1 &&
	offsetof(TSide, active) == 0x24250 && sizeof(((TSide *)0)->active) == 1 &&
	offsetof(TSide, fUnknown24251) == 0x24251 && sizeof(((TSide *)0)->fUnknown24251) == 1 &&
	(s2)-1 < 0);
LAYOUT_CHECK(SideResetRecordsOffsetCheck, offsetof(TSide, fBuildingBuildJob.itemType) == 0x2651C &&
	offsetof(TSide, fUnitBuildJobs) == 0x26530 &&
	offsetof(TSide, fUpgradeBuildJob) == 0x265F8 && sizeof(((TSide *)0)->fUnitBuildJobs) == 0xC8);
LAYOUT_CHECK(SideResetLanesOffsetCheck, offsetof(TSide, fBuildingBuildJob.specialOrderPending) == 0x2652D &&
	offsetof(TSide, fUnitBuildJobs) + offsetof(TSideBuildJob, specialOrderPending) == 0x26541 &&
	offsetof(TSide, fUnitBuildJobs) + 9 * sizeof(TSideBuildJob) + offsetof(TSideBuildJob, specialOrderPending) == 0x265F5 &&
	offsetof(TSide, fUpgradeBuildJob) + sizeof(TSideBuildJob) == 0x2660C);
LAYOUT_CHECK(SideInitScalarOffsetsCheck, offsetof(TSide, fStarportPriceUpdateCountdown) == 0x24538 && offsetof(TSide, fStarportStockUpdateCountdown) == 0x2453C &&
	offsetof(TSide, fUnknown245BC) == 0x245BC && offsetof(TSide, fLastAddedUnit) == 0x260B0 && sizeof(((TSide *)0)->fLastAddedUnit) == 4 &&
	offsetof(TSide, fStarportPurchasePending) == 0x262A4 && offsetof(TSide, fStarportDeliveryPending) == 0x262A5);
LAYOUT_CHECK(SideBuildArraysOffsetsCheck, offsetof(TSide, buildingUpgradeLevels) == 0x24544 && offsetof(TSide, buildingCounts) == 0x245C1 &&
	offsetof(TSide, buildableBuildings) == 0x24718 && sizeof(((TSide *)0)->buildingUpgradeLevels) == 100 &&
	sizeof(((TSide *)0)->buildingCounts) == 100 && sizeof(((TSide *)0)->buildableBuildings) == 100);
LAYOUT_CHECK(SideInitArrayOffsetsCheck, offsetof(TSide, fUnitsBuiltByType) == 0x24788 && offsetof(TSide, fBuildingsBuiltByType) == 0x24878 &&
	offsetof(TSide, fUnitsLostByType) == 0x24A10 && offsetof(TSide, fBuildingsLostByType) == 0x24B00 &&
	offsetof(TSide, fUnitsKilledByTypeAndSide) == 0x24C98 && offsetof(TSide, fBuildingsDestroyedByTypeAndSide) == 0x25418 &&
	offsetof(TSide, fUnknown26890) == 0x26890 && sizeof(((TSide *)0)->fUnknown26890) == 0x100);
LAYOUT_CHECK(SidePrimaryLaneOffsetsCheck, offsetof(TSide, primaryLightFactory) == 0x2609A && offsetof(TSide, primaryHeavyFactory) == 0x2609C &&
	offsetof(TSide, primaryHighTech) == 0x2609E && offsetof(TSide, primaryAtHighTech) == 0x260A0 &&
	offsetof(TSide, primaryBarracks) == 0x260A2 && offsetof(TSide, primaryWor) == 0x260A4 &&
	offsetof(TSide, fPrimaryAtreidesPalace) == 0x260A8 && offsetof(TSide, fPrimaryHarkonnenPalace) == 0x260AA &&
	offsetof(TSide, fPrimaryOrdosPalace) == 0x260AC && sizeof(((TSide *)0)->primaryConyard) == 2);
LAYOUT_CHECK(SideStarportLanesOffsetsCheck, offsetof(TSide, pendingUnitCounts) == 0x24268 && offsetof(TSide, stockCounts) == 0x24358 &&
	offsetof(TSide, starportPrices) == 0x24448 && sizeof(((TSide *)0)->pendingUnitCounts) == 240 &&
	sizeof(((TSide *)0)->stockCounts) == 240 && sizeof(((TSide *)0)->starportPrices) == 240);
LAYOUT_CHECK(SideListLanesOffsetsCheck, offsetof(TSide, starportTypes) == 0x262A8 && offsetof(TSide, upgradeTypes) == 0x262C8 &&
	sizeof(((TSide *)0)->starportTypes) == 32 && sizeof(((TSide *)0)->upgradeTypes) == 32);

enum eSideDeliveryType {
	eSideDeliveryCarryall = 1,
	eSideDeliveryFrigate = 2
};

enum eSideDeliveryStatus {
	eSideDeliveryInactive = 0,
	eSideDeliveryPending = 1
};

enum eSideDiplomacy {
	eSideDiplomacyFriendly = 0,
	eSideDiplomacyHostile = 1,
	eSideDiplomacyNeutral = 2
};

enum eSideHouseID {
	eSideHouseAtreides = 0,
	eSideHouseHarkonnen = 1,
	eSideHouseOrdos = 2,
	eSideHouseEmperor = 3,
	eSideHouseFremen = 4,
	eSideHouseSmuggler = 5,
	eSideHouseMercenary = 6,
	eSideHouseOther = 7
};

#define kNoSideIndex 0xFF
#define kInvalidHouseID 0xFF
#define kDeliveryUnitTerminator 0xFF
#define kDeliveryUnitDelivered 0xFE
#define kNoTemplateVariant 0xFF
#define kNoPickupQueuePosition 0xFF
#define kNoQueuePosition -1
#define kNoBuildIconIndex 0xFF
#define kNoUpgradeTechLevel 0xFF
#define kUnusedBuildIcon 0xFFFFFFFF
#define kDrawnPowerPercentUnset 0xFFFF

/// #BUG Source occupancy is removed before allocation and not restored if allocation fails.
TUnit *TransferUnitToSide(u1 sourceSide, u1 destinationSide, u4 index, bf preserveState);
bf TransferBuildingToSide(u1 sourceSide, u1 destinationSide, u4 index);
u2 FindOtherGroupBuilding(u1 group, u1 side, u2 index);
void GenerateSurrenderOrder(bf aborted);

#endif
