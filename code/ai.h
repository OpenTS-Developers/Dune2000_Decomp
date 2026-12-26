/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_AI_H
#define DUNE_AI_H

#include "always.h"

struct TObject;
struct TUnit;

struct TAIGroup
{
	u1 targetSide;
	u2 targetIndex;
	u1 unknown0004[4]; // Only copied with the whole group.
	s4 retargetAttemptsRemaining;
	s4 currentStrength;
	s4 initialStrength;
	u4 idleCount;
	u4 operationAge;
	u1 task;
	u1 operationState;
	u4 flags;
	u1 targetX;
	u1 targetY;
	bf occupied;
	u1 operationMode;
	u1 defenceAreaIndex;
};
LAYOUT_CHECK(AIGroupStrideCheck, sizeof(TAIGroup) == 0x2C);
LAYOUT_CHECK(AIGroupActivityCountersCheck, offsetof(TAIGroup, idleCount) == 0x14 && sizeof(((TAIGroup *)0)->idleCount) == 4 &&
	offsetof(TAIGroup, operationAge) == 0x18 && sizeof(((TAIGroup *)0)->operationAge) == 4);
LAYOUT_CHECK(AIGroupAdditionalOffsetsCheck, offsetof(TAIGroup, targetSide) == 0 &&
	offsetof(TAIGroup, unknown0004) == 4 && offsetof(TAIGroup, retargetAttemptsRemaining) == 8 &&
	offsetof(TAIGroup, flags) == 0x20 && offsetof(TAIGroup, targetX) == 0x24 && offsetof(TAIGroup, targetY) == 0x25 &&
	offsetof(TAIGroup, operationMode) == 0x27 && sizeof(((TAIGroup *)0)->flags) == 4 &&
	sizeof(((TAIGroup *)0)->operationMode) == 1);
LAYOUT_CHECK(AIGroupOffsetsCheck, offsetof(TAIGroup, targetIndex) == 2 && offsetof(TAIGroup, currentStrength) == 0xC &&
	offsetof(TAIGroup, initialStrength) == 0x10 && offsetof(TAIGroup, task) == 0x1C && offsetof(TAIGroup, operationState) == 0x1D &&
	offsetof(TAIGroup, occupied) == 0x26 && offsetof(TAIGroup, defenceAreaIndex) == 0x28);

enum eAIGroupFlag
{
	AIGROUPFLAGS_RESTARTPENDING = 0x00000001,
	AIGROUPFLAGS_DELIVERYASSIGNED = 0x00000004,
	AIGROUPFLAGS_RESUMEDEFENCEAREA = 0x00000008
};

#define kAIGroupTaskCount 19
#define kNoAIGroup 0xFF
#define kMaxAIGroups 32

struct TAIInitialBuildingPosition
{
	u1 x;
	u1 y;
	u2 index;
	s4 unknown0004; // Set to 0 when the building is destroyed; never read.
	s4 rebuildDelay;
	u1 type;
	bf present;
};
LAYOUT_CHECK(AIInitialBuildingPositionCheck, sizeof(TAIInitialBuildingPosition) == 0x10 &&
	offsetof(TAIInitialBuildingPosition, index) == 2 && offsetof(TAIInitialBuildingPosition, unknown0004) == 4 &&
	offsetof(TAIInitialBuildingPosition, rebuildDelay) == 8 && offsetof(TAIInitialBuildingPosition, type) == 0xC &&
	offsetof(TAIInitialBuildingPosition, present) == 0xD);

struct TAIDefenceArea
{
	u1 minX;
	u1 maxX;
	u1 minY;
	u1 maxY;
	u1 group;
	s4 strength;
	u4 reinforcementIntervalTicks;
	s4 timeout;
};
LAYOUT_CHECK(AIDefenceAreaLayoutCheck, sizeof(TAIDefenceArea) == 0x14 && offsetof(TAIDefenceArea, group) == 4 &&
	offsetof(TAIDefenceArea, strength) == 8 && offsetof(TAIDefenceArea, reinforcementIntervalTicks) == 0xC && offsetof(TAIDefenceArea, timeout) == 0x10);

class CEnemyAI
{
public:
	u1 fSide;
	bf fIsAI;
	s1 fBestTargetSide;
	bf fPractice;
	bf fBuyUnitsFromStarportEnabled;
	bf fUpgradeBuildingsEnabled;
	bf fNoFundsOverride;
	bf fSellingDisabled;
	bf fDefenceOverride;
	bf fBuildingCashOverride;
	u1 fBuildSelectionRandomRange;
	bf fPlacementExclusionEnabled;
	s4 fBuildingPickWaitCount;
	u4 fUnitRepairTickCount;
	u4 fSquishRangeSquared;
	s4 fSideAttackCountdown;
	bf fSquishInfantry;
	bf fBaseDefenceEnabled;
	u1 fGoBerserk;
	bf fBuildingPickPending;
	u1 fUnknown0020[4]; // Never read or written.
	s4 fFallbackBaseX;
	s4 fFallbackBaseY;
	TAIGroup fGroups[kMaxAIGroups];
	TAIInitialBuildingPosition fInitialBuildingPositions[150];
	u1 fInitialBuildingCount;
	u1 fFreePercentage;
	u4 fFirstAttackBuildingDelay;
	u4 fTimeBetweenBuildingAttacks;
	s4 fBuildingAttackCountdown;
	u4 fFirstAttackUnitDelay;
	s4 fTimeBetweenUnitAttacks;
	s4 fUnitAttackCountdown;
	u4 fEmergencyBuildRate;
	s4 fPlacementExclusionMinX;
	s4 fPlacementExclusionMinY;
	s4 fPlacementExclusionMaxX;
	s4 fPlacementExclusionMaxY;
	u1 fAttackUnitStrength;
	u1 fAttackBuildingStrength;
	u1 fProtectStrength;
	u1 fDefendStrength;
	u1 fGuardStrength;
	u1 fMaxAttackUnitGroups;
	u1 fMaxAttackBuildingGroups;
	u1 fMaxProtectGroups;
	u1 fMaxDefendGroups;
	u1 fMaxGuardGroups;
	u1 fUnknown0F46; // InitAI sets it to 10; never read.
	u1 fAttackSideRetentionThreshold;
	s4 fMinBaseStrength;
	u4 fMaxBaseStrength;
	u4 fBaseDefenceRadiusSquared;
	bf fNeedsHarvesters;
	u1 fUnknown0F55; // InitAI sets it to 0; never read.
	bf fGuardBuildingsEnabled;
	u1 fBaseX;
	u1 fBaseY;
	s4 fGuardGroupStrengthScale;
	float fUnitTargetDistanceWeight;
	float fBuildingTargetDistanceWeight;
	float fStarportPriceFactor;
	u1 fAttackBuildingRandomPercentage;
	u1 fBuildUnitRandomPercentage;
	u1 fTimingRandomPercentage; /// #BUG Zero divides by zero when setting the initial attack timers.
	u1 fGroupSizeRandomPercentage;
	float fSpeedWeight[kAIGroupTaskCount];
	float fHPWeight[kAIGroupTaskCount];
	float fFirePowerWeight[kAIGroupTaskCount];
	s4 fCashStash[9];
	u1 fMorale[kAIGroupTaskCount];
	float fDefendBuildingPriority[100];
	float fAttackBuildingPriority[100];
	float fBuildingRepairThreshold[100];
	s4 fBuildingRebuildDelay[100];
	float fBuildingBuildRatio[100];
	u4 fMaxBuildings[100];
	bf fDefendAreaEnabled;
	u1 fAttackSidePriority[8];
	/// #BUG ReadAISection accepts a missing side as index 8 and writes the first padding byte after fAttackSidePriority.
	float fUnitBuildPriority[60];
	float fUnitRepairThreshold[60];
	float fUnitTargetPriority[60];
	bf fProtectUnit[60];
	u1 fHarvestersPerRefinery;
	u1 fCarryallsPerRefinery;
	bf fRecogniseThreatEnabled;
	u1 fBaseDefenceGroup;
	u1 fMaxRepairUnits;
	u4 fBuildingRepairTicks;
	u4 fUnitRepairTicks;
	bf fRepairUnitsEnabled;
	bf fRepairGuardingUnits;
	u4 fSpecialWeaponStartTick;
	u1 fMoraleModifier;
	bf fEmergency;
	u1 fMinMorale;
	u1 fAirliftPercentage;
	bf fUseMaxBaseStrength;
	u2 fUnknown1D22; // InitAI sets it to -1; never read.
	u1 fUnknown1D24[4]; // Never read or written.
	u4 fBuildDelay;
	u4 fUnitBuildRate;
	u1 fUnknown1D30[4]; // Never read or written.
	u4 fProtectTicks;
	u4 fDefendTicks;
	u1 fReserveGroup;
	u1 fBaseGroup;
	s4 fSelectedUnitIndex;
	bf fAirliftAndAttack;
	bf fRebuildBuildingsEnabled;
	u1 fRepairBuildingGroup;
	u1 fBuildingPlacementX;
	u1 fBuildingPlacementY;
	bf fConcrete;
	u1 fBuildingPlacementType;
	u4 fBuildingPlacementAttempts;
	u1 fConcretePlacementMask;
	u1 fDefenceAreaCount;
	s1 fBaseDefenceAreaIndex;
	TAIDefenceArea fDefenceAreas[5];

public:
	/// #DECOMP Call InitAI on gAIArray[side]. It clears that element and writes the defaults through this.
	void InitAI(u1 side);
	void ActivateAI(void);
	void DoAI(void);
	void DoBuildBuildings(void);
	void DoProtection(void);
	void DoDefence(void);
	void RebuildBuildings(void);
	void MonitorHarvesters(void);
	void DoSpecialWeapons(void);
	void CheckForBerserk(void);
	void DoUnitFacings(u1 unused);
	bf NoHostileUnitsWithinRange(u1 x, u1 y, s4 range);
	bf ShouldIBuyUnit(u1 type);

	void DoMCVs(void);
	void DealWithMCV(TUnit *unit);
	bf DoOverrides(void);
	void DoAttackApproachers(void);
	void DoAttackBuildings(void);
	void DoDefendChecks(void);
	void UpgradeBuildings(void);
	void BuyUnitsFromStarport(void);
	u1 GetBestBuildingToBuild(void);
	bf NeedBuilding(u1 group);
	bf FindNewPositonForBuilding(u1 *x, u1 *y, u1 type, u1 unusedTries);
	bf FindAlternativePlace(u1 &x, u1 &y);
	bf KickUnitsOutofArea(u1 minX, u1 minY, u1 maxX, u1 maxY, TUnit *excluded);
	bf ItemReady(u1 behavior, ch *jobSlot);
	TObject *GetBestTarget(u1 side, u1 behavior);

	/// #BUG ActivateAI passes 0xFF for free units, outside the group array.
	bf CreateSplinterGroup(u1 sourceGroup, u1 destinationGroup, s4 strength);

	s4 GetUnitStrength(TUnit *unit, u1 task);

	bf CanIDeployMCVHere(s4 x, s4 y);
	bf GetPlaceToMoveTo(u1 minX, u1 minY, u1 maxX, u1 maxY,
		u1 radius, u1 *x, u1 *y);
	bf NoFriendlyUnits(u1 buildingType, u1 x, u1 y);
	void TakeOver(void);

	u1 FindFirstFreeGroup(void);
	bf MoraleCheck(u1 group);
	bf CanSpendCash(u1 job, u4 amount);
	s1 FindGroupForDelivery(u1 deliveryIndex);
	u1 NumberOfGroupsDoingTask(u1 task);
	s1 GetDefendGroupId(u1 defenceAreaIndex);

	s4 GetGroupStrength(u1 group, u1 task);
	void GroupNewUnits(u1 group, bf force);
	void ReturnToBase(u1 group);
	void SendGroupToPoint(u1 x, u1 y, u1 group);
	void SetGroupToGuard(u1 group);
	void CommenceOperation(u1 group);
	void DoSaboteur(bf force);
	void DoFremen(bf force);
	bf GetBestBasePosition(u1 &x, u1 &y);
	u1 GetBestSideToAttack(void);
	u1 RecalculateSideToAttack(void);
	void MonitorGroups(u1 offset);
	bf GetUnitInBase(u1 side, TObject **unit);
	void GetMyBaseWaypoint(u1 group, u1 *x, u1 *y, u1 targetX, u1 targetY);
	void GetEnemyBaseWaypoint(u1 group, u1 *x, u1 *y, u1 targetX, u1 targetY);
	bf SendNearestUnit(u1 group, u1 x, u1 y, s4 unused);
	bf SendSomeUnitsToAttackBuilding(u1 group, u1 unusedX, u1 unusedY, u2 index, u1 side, u1 selectionThreshold);
	bf GroupNearTarget(u1 group, s4 distance);
	bf DoStopStartStuff(u1 group, u1 interval, bf findTarget);
	/// #BUG Index 1000 passes the guard and returns a pointer one past the building owner's object pool.
	TObject *GetBestBuilding(u1 side, u1 x, u1 y, float distanceWeightScale);
	TObject *GetBestUnit(u1 side, u1 x, u1 y);
	bf AttackBestBuilding(u1 group, u1 side, u1 x, u1 y);
	void AttackObject(TUnit *unit, u1 side, u2 index);
	void FindMostAppropriateTarget(TUnit *unit, u2 &index, u1 &side);
	bf AttackBestUnit(u1 group, u1 side, u1 x, u1 y);
	void GetSelected(void);
	void ResetSelected(void);
	bf SelectedGroup(u1 group, bf includeAttackObjectUnits);
	bf SelectUnit(u2 index);
	void ClearUnits(void);
	bf GroupStable(u1 group, s4 unusedX, s4 unusedY);
	bf RecentlyInAction(u1 group);
	bf UnitRecentlyInAction(TUnit *unit);
	bf UnitRecentlyHit(TUnit *unit);
	s4 GetPercentage(u1 group, u1 percentage);
	bf GroupAtFullHealth(u1 group);
	bf GroupExists(u1 group);
	void GetAveragePositionOfGroup(u1 group, u1 &x, u1 &y);
	void MergeGroups(u1 sourceGroup, u1 destinationGroup);

	void DoRepairs(void);
	void DoRepairUnits(s4 unused, u1 reserveGroup, u1 baseGroup);
	void GetInitialBuildingPositions(void);
	void MonitorBuildings(void);

	void SetUnitToGuard(TUnit *unit);
	void ValidateGroupTarget(u1 group);
	bf GetNearestHostileThing(u1 group, u1 &x, u1 &y, u2 &index, u1 &side);
	void PlaceBuilding(void);
	void PickBuilding(void);
	bf ClearConcrete(void);
	s4 CanAIPlaceBuilding(u1 type, u1 x, u1 y);
	bf CanAIPlaceConcrete(u1 type, u1 x, u1 y);
	bf FindRandomBuildingPosition(u1 &x, u1 &y, u1 type, u1 tries);
	bf ConcreteAlready(u1 x, u1 y);

	bf CanBuildUnit(u1);
	s4 FindBestUnitToBuild(void);
	bf ShouldIBuildNow(s4);
	void DoBuildUnits(void);
	bf ShouldIBuildHarvester(void);
	bf ShouldIBuildCarryall(void);
	bf ShouldIBuildUnit(u1);
	bf DoBuildCarryalls(void);
	bf InIconList(u1);

	s4 HowManyUnitsSelected(u1 group);
	bf GrabExistingUnits(void);
	s4 GetGroupUnitCount(u1 group);
	void SetWaitingGroupsToGuard(u1 group);
	void DoBuildingTest(void);
	bf CheckForPower(void);
#ifdef PSX
	void BuildUnit(u1 type);
	void SwitchGroup(u1 sourceGroup, u1 destinationGroup);
	void GuardGroup(u1 group);
	void GetPositionOfUnitInAction(u1 &x, u1 &y);
	void DoAttackUnits(void);
#endif
};
LAYOUT_CHECK(AIInitialBuildingStorageCheck, offsetof(CEnemyAI, fInitialBuildingPositions) == 0x5AC &&
	sizeof(((CEnemyAI *)0)->fInitialBuildingPositions) == 0x960 && offsetof(CEnemyAI, fInitialBuildingCount) == 0xF0C);
LAYOUT_CHECK(AIOffset_fGroups, offsetof(CEnemyAI, fGroups) == 0x2C);
LAYOUT_CHECK(AIOffset_fSpeedWeight, offsetof(CEnemyAI, fSpeedWeight) == 0xF70);
LAYOUT_CHECK(AIOffset_fHPWeight, offsetof(CEnemyAI, fHPWeight) == 0xFBC);
LAYOUT_CHECK(AIWeightColumnsCheck, sizeof(((CEnemyAI *)0)->fSpeedWeight) == 0x4C && sizeof(((CEnemyAI *)0)->fHPWeight) == 0x4C);
LAYOUT_CHECK(AIOffset_fCashStash, offsetof(CEnemyAI, fCashStash) == 0x1054);
LAYOUT_CHECK(AIOffset_fMorale, offsetof(CEnemyAI, fMorale) == 0x1078);
LAYOUT_CHECK(AIOffset_fMoraleModifier, offsetof(CEnemyAI, fMoraleModifier) == 0x1D1C);
LAYOUT_CHECK(AIObservedSlotStrideCheck, sizeof(CEnemyAI) == 0x1DB8);
LAYOUT_CHECK(AIConcreteLayoutCheck, offsetof(CEnemyAI, fConcrete) == 0x1D49 && sizeof(((CEnemyAI *)0)->fConcrete) == 1 &&
	offsetof(CEnemyAI, fBuildingPlacementType) == 0x1D4A);
LAYOUT_CHECK(AIOffset_fSide, offsetof(CEnemyAI, fSide) == 0x0);
LAYOUT_CHECK(AIOffset_fIsAI, offsetof(CEnemyAI, fIsAI) == 0x1);
LAYOUT_CHECK(AIOffset_fPractice, offsetof(CEnemyAI, fPractice) == 0x3);
LAYOUT_CHECK(AIOffset_fDefenceOverride, offsetof(CEnemyAI, fDefenceOverride) == 0x8);
LAYOUT_CHECK(AIOffset_fBuildSelectionRandomRange, offsetof(CEnemyAI, fBuildSelectionRandomRange) == 0xA);
LAYOUT_CHECK(AIOffset_fGoBerserk, offsetof(CEnemyAI, fGoBerserk) == 0x1E);
LAYOUT_CHECK(AIOffset_fTimeBetweenBuildingAttacks, offsetof(CEnemyAI, fTimeBetweenBuildingAttacks) == 0xF14);
LAYOUT_CHECK(AIOffset_fEmergencyBuildRate, offsetof(CEnemyAI, fEmergencyBuildRate) == 0xF28);
LAYOUT_CHECK(AIOffset_fNeedsHarvesters, offsetof(CEnemyAI, fNeedsHarvesters) == 0xF54);
LAYOUT_CHECK(AICashStashGeometryCheck, sizeof(((CEnemyAI *)0)->fCashStash) == 0x24 &&
	offsetof(CEnemyAI, fCashStash) + 6 * sizeof(s4) == 0x106C && sizeof(((CEnemyAI *)0)->fCashStash[0]) == 4);
LAYOUT_CHECK(AIOffset_fUnitBuildPriority, offsetof(CEnemyAI, fUnitBuildPriority) == 0x19F8);
LAYOUT_CHECK(AIOffset_fHarvestersPerRefinery, offsetof(CEnemyAI, fHarvestersPerRefinery) == 0x1D04);
LAYOUT_CHECK(AIOffset_fCarryallsPerRefinery, offsetof(CEnemyAI, fCarryallsPerRefinery) == 0x1D05);
LAYOUT_CHECK(AIOffset_fEmergency, offsetof(CEnemyAI, fEmergency) == 0x1D1D);
LAYOUT_CHECK(AIOffset_fBuildDelay, offsetof(CEnemyAI, fBuildDelay) == 0x1D28);
LAYOUT_CHECK(AIOffset_fUnitBuildRate, offsetof(CEnemyAI, fUnitBuildRate) == 0x1D2C);
LAYOUT_CHECK(AIInitColumnsCheck, offsetof(CEnemyAI, fFirePowerWeight) == 0x1008 && offsetof(CEnemyAI, fDefendBuildingPriority) == 0x108C &&
	offsetof(CEnemyAI, fAttackBuildingPriority) == 0x121C && offsetof(CEnemyAI, fBuildingRepairThreshold) == 0x13AC && offsetof(CEnemyAI, fBuildingRebuildDelay) == 0x153C &&
	offsetof(CEnemyAI, fBuildingBuildRatio) == 0x16CC && offsetof(CEnemyAI, fMaxBuildings) == 0x185C && offsetof(CEnemyAI, fDefendAreaEnabled) == 0x19EC &&
	offsetof(CEnemyAI, fUnitRepairThreshold) == 0x1AE8 && offsetof(CEnemyAI, fUnitTargetPriority) == 0x1BD8 && offsetof(CEnemyAI, fProtectUnit) == 0x1CC8);
LAYOUT_CHECK(AIParameterColumnGeometryCheck, sizeof(((CEnemyAI *)0)->fDefendBuildingPriority) == 0x190 &&
	sizeof(((CEnemyAI *)0)->fAttackBuildingPriority) == 0x190 && sizeof(((CEnemyAI *)0)->fBuildingRepairThreshold) == 0x190 &&
	sizeof(((CEnemyAI *)0)->fBuildingRebuildDelay) == 0x190 && sizeof(((CEnemyAI *)0)->fBuildingBuildRatio) == 0x190 &&
	sizeof(((CEnemyAI *)0)->fMaxBuildings) == 0x190 && sizeof(((TAIGroup *)0)->retargetAttemptsRemaining) == 4 &&
	sizeof(((TAIGroup *)0)->operationState) == 1 && sizeof(((CEnemyAI *)0)->fBuildingAttackCountdown) == 4);
LAYOUT_CHECK(AIInitLowFieldsCheck, offsetof(CEnemyAI, fBuildingPickWaitCount) == 0xC && offsetof(CEnemyAI, fUnitRepairTickCount) == 0x10 &&
	offsetof(CEnemyAI, fSquishRangeSquared) == 0x14 && offsetof(CEnemyAI, fSideAttackCountdown) == 0x18 && offsetof(CEnemyAI, fSquishInfantry) == 0x1C &&
	offsetof(CEnemyAI, fBaseDefenceEnabled) == 0x1D && offsetof(CEnemyAI, fBuildingPickPending) == 0x1F && offsetof(CEnemyAI, fFallbackBaseX) == 0x24 &&
	offsetof(CEnemyAI, fFallbackBaseY) == 0x28);
LAYOUT_CHECK(AIInitMidFieldsCheck, offsetof(CEnemyAI, fFreePercentage) == 0xF0D && offsetof(CEnemyAI, fFirstAttackBuildingDelay) == 0xF10 &&
	offsetof(CEnemyAI, fFirstAttackUnitDelay) == 0xF1C && offsetof(CEnemyAI, fTimeBetweenUnitAttacks) == 0xF20 && offsetof(CEnemyAI, fAttackUnitStrength) == 0xF3C &&
	offsetof(CEnemyAI, fMaxAttackUnitGroups) == 0xF41 && offsetof(CEnemyAI, fUnknown0F46) == 0xF46 && offsetof(CEnemyAI, fAttackSideRetentionThreshold) == 0xF47 &&
	offsetof(CEnemyAI, fBaseDefenceRadiusSquared) == 0xF50 && offsetof(CEnemyAI, fUnknown0F55) == 0xF55 && offsetof(CEnemyAI, fGuardBuildingsEnabled) == 0xF56 &&
	offsetof(CEnemyAI, fGuardGroupStrengthScale) == 0xF5C && offsetof(CEnemyAI, fUnitTargetDistanceWeight) == 0xF60 && offsetof(CEnemyAI, fBuildingTargetDistanceWeight) == 0xF64 &&
	offsetof(CEnemyAI, fAttackBuildingRandomPercentage) == 0xF6C && offsetof(CEnemyAI, fBuildUnitRandomPercentage) == 0xF6D && offsetof(CEnemyAI, fTimingRandomPercentage) == 0xF6E &&
	offsetof(CEnemyAI, fGroupSizeRandomPercentage) == 0xF6F);
LAYOUT_CHECK(AIInitHighFieldsCheck, offsetof(CEnemyAI, fBaseDefenceGroup) == 0x1D07 && offsetof(CEnemyAI, fMaxRepairUnits) == 0x1D08 &&
	offsetof(CEnemyAI, fBuildingRepairTicks) == 0x1D0C && offsetof(CEnemyAI, fUnitRepairTicks) == 0x1D10 && offsetof(CEnemyAI, fRepairUnitsEnabled) == 0x1D14 &&
	offsetof(CEnemyAI, fRepairGuardingUnits) == 0x1D15 && offsetof(CEnemyAI, fSpecialWeaponStartTick) == 0x1D18 && offsetof(CEnemyAI, fMinMorale) == 0x1D1E &&
	offsetof(CEnemyAI, fAirliftPercentage) == 0x1D1F && offsetof(CEnemyAI, fUnknown1D22) == 0x1D22 && offsetof(CEnemyAI, fProtectTicks) == 0x1D34 &&
	offsetof(CEnemyAI, fDefendTicks) == 0x1D38 && offsetof(CEnemyAI, fBaseGroup) == 0x1D3D && offsetof(CEnemyAI, fAirliftAndAttack) == 0x1D44 &&
	offsetof(CEnemyAI, fRebuildBuildingsEnabled) == 0x1D45 && offsetof(CEnemyAI, fConcrete) == 0x1D49 && offsetof(CEnemyAI, fDefenceAreaCount) == 0x1D51);
LAYOUT_CHECK(AIGroupParameterLayoutCheck, offsetof(CEnemyAI, fFirstAttackBuildingDelay) == 0xF10 &&
	sizeof(((CEnemyAI *)0)->fFirstAttackBuildingDelay) == 4 && offsetof(CEnemyAI, fAttackBuildingStrength) == 0xF3D &&
	sizeof(((CEnemyAI *)0)->fAttackBuildingStrength) == 1 && offsetof(CEnemyAI, fProtectStrength) == 0xF3E &&
	sizeof(((CEnemyAI *)0)->fProtectStrength) == 1 && offsetof(CEnemyAI, fDefendStrength) == 0xF3F &&
	sizeof(((CEnemyAI *)0)->fDefendStrength) == 1 && sizeof(((CEnemyAI *)0)->fGuardStrength) == 1 && offsetof(CEnemyAI, fMaxProtectGroups) == 0xF43 &&
	sizeof(((CEnemyAI *)0)->fMaxProtectGroups) == 1 && offsetof(CEnemyAI, fMaxDefendGroups) == 0xF44 &&
	sizeof(((CEnemyAI *)0)->fMaxDefendGroups) == 1 && sizeof(((CEnemyAI *)0)->fMaxGuardGroups) == 1 &&
	offsetof(TAIGroup, operationAge) == 0x18 && sizeof(((TAIGroup *)0)->operationAge) == 4);
LAYOUT_CHECK(AISelectionStrengthLayoutCheck, offsetof(CEnemyAI, fSelectedUnitIndex) == 0x1D40 &&
	sizeof(((CEnemyAI *)0)->fSelectedUnitIndex) == 4 && offsetof(CEnemyAI, fMaxBaseStrength) == 0xF4C &&
	sizeof(((CEnemyAI *)0)->fMaxBaseStrength) == 4 && offsetof(CEnemyAI, fUseMaxBaseStrength) == 0x1D20 &&
	sizeof(((CEnemyAI *)0)->fUseMaxBaseStrength) == 1);
LAYOUT_CHECK(AISquishLayoutCheck, offsetof(CEnemyAI, fSquishRangeSquared) == 0x14 && sizeof(((CEnemyAI *)0)->fSquishRangeSquared) == 4 &&
	offsetof(CEnemyAI, fSideAttackCountdown) == 0x18 && sizeof(((CEnemyAI *)0)->fSideAttackCountdown) == 4 &&
	offsetof(CEnemyAI, fSquishInfantry) == 0x1C && sizeof(((CEnemyAI *)0)->fSquishInfantry) == 1);
LAYOUT_CHECK(AIFloatColumnWidthCheck, sizeof(((CEnemyAI *)0)->fUnitTargetPriority[0]) == 4 &&
	sizeof(((CEnemyAI *)0)->fUnitTargetPriority) == 0xF0);
LAYOUT_CHECK(AIPlacementLayoutCheck, offsetof(CEnemyAI, fBuildingPlacementX) == 0x1D47 &&
	offsetof(CEnemyAI, fBuildingPlacementY) == 0x1D48 && offsetof(CEnemyAI, fBuildingPlacementType) == 0x1D4A &&
	offsetof(CEnemyAI, fBuildingPlacementAttempts) == 0x1D4C && sizeof(((CEnemyAI *)0)->fBuildingPlacementAttempts) == 4 &&
	offsetof(CEnemyAI, fConcretePlacementMask) == 0x1D50);
LAYOUT_CHECK(AITargetAndBaseLayoutCheck, offsetof(CEnemyAI, fBestTargetSide) == 2 && sizeof(((CEnemyAI *)0)->fBestTargetSide) == 1 &&
	offsetof(CEnemyAI, fSideAttackCountdown) == 0x18 && offsetof(CEnemyAI, fBuildingAttackCountdown) == 0xF18 &&
	offsetof(CEnemyAI, fPlacementExclusionMinX) == 0xF2C && offsetof(CEnemyAI, fPlacementExclusionMinY) == 0xF30 &&
	offsetof(CEnemyAI, fPlacementExclusionMaxX) == 0xF34 && offsetof(CEnemyAI, fPlacementExclusionMaxY) == 0xF38 &&
	offsetof(CEnemyAI, fBaseX) == 0xF57 && offsetof(CEnemyAI, fBaseY) == 0xF58 &&
	offsetof(CEnemyAI, fBaseDefenceAreaIndex) == 0x1D52 && offsetof(CEnemyAI, fDefenceAreas) == 0x1D54 &&
	sizeof(((CEnemyAI *)0)->fDefenceAreas) == 0x64 && sizeof(CEnemyAI) == 0x1DB8);
LAYOUT_CHECK(AIReviewedFlatFieldsCheck,
	offsetof(CEnemyAI, fDefendStrength) == 0xF3F && sizeof(((CEnemyAI *)0)->fDefendStrength) == 1 && offsetof(CEnemyAI, fGuardStrength) == 0xF40
	&& sizeof(((CEnemyAI *)0)->fGuardStrength) == 1 && offsetof(CEnemyAI, fMaxAttackUnitGroups) == 0xF41 && sizeof(((CEnemyAI *)0)->fMaxAttackUnitGroups) == 1
	&& offsetof(CEnemyAI, fMaxAttackBuildingGroups) == 0xF42 && sizeof(((CEnemyAI *)0)->fMaxAttackBuildingGroups) == 1
	&& offsetof(CEnemyAI, fMaxDefendGroups) == 0xF44 && sizeof(((CEnemyAI *)0)->fMaxDefendGroups) == 1 && offsetof(CEnemyAI, fMaxGuardGroups) == 0xF45
	&& sizeof(((CEnemyAI *)0)->fMaxGuardGroups) == 1 && offsetof(CEnemyAI, fMinBaseStrength) == 0xF48 && sizeof(((CEnemyAI *)0)->fMinBaseStrength) == 4
	&& offsetof(CEnemyAI, fAttackSidePriority) == 0x19ED && sizeof(((CEnemyAI *)0)->fAttackSidePriority) == 8
	&& offsetof(CEnemyAI, fUnitBuildPriority) == 0x19F8 && offsetof(CEnemyAI, fRepairBuildingGroup) == 0x1D46
	&& sizeof(((CEnemyAI *)0)->fRepairBuildingGroup) == 1 && sizeof(CEnemyAI) == 0x1DB8 && sizeof(TAIGroup) == 0x2C
	&& sizeof(TAIInitialBuildingPosition) == 0x10 && sizeof(TAIDefenceArea) == 0x14);
LAYOUT_CHECK(AIAdditionalFieldLayoutCheck, offsetof(CEnemyAI, fUnitAttackCountdown) == 0xF24 && sizeof(((CEnemyAI *)0)->fUnitAttackCountdown) == 4 &&
	offsetof(CEnemyAI, fStarportPriceFactor) == 0xF68 && sizeof(((CEnemyAI *)0)->fStarportPriceFactor) == 4 &&
	offsetof(CEnemyAI, fProtectStrength) == 0xF3E && offsetof(CEnemyAI, fMaxProtectGroups) == 0xF43 &&
	sizeof(((CEnemyAI *)0)->fMaxBuildings[0]) == 4 && sizeof(CEnemyAI) == 0x1DB8);

extern const s4 gAIGroupUnitLimits[kAIGroupTaskCount];
extern CEnemyAI gAIArray[8];

u4 GetSquaredTileDistanceFromUnit(TUnit *unit, u1 x, u1 y);
s4 GetAIGroupRetargetBudget(void);
void AIDebugPrint(const ch *text, s4 unused);
LAYOUT_CHECK(AIScalarWidthsCheck, sizeof(u4) == 4 && sizeof(float) == 4 && sizeof(void *) == 4);

#endif
