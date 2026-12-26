/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#line 11 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
#include "ai.h"
#include "coordinates.h"
#include "display.h"
#include "error.h"
#include "main.h"
#include "map.h"
#include "mission.h"
#include "model.h"
#include "order.h"
#include "setup.h"
#include "side.h"
#include "uimanager.h"
#include "uiobject.h"
#include "unit.h"
#include "winmain.h"
#include "world.h"

#include <cstdio>
#include <cstdlib>
#include <math.h>
#include <string.h>

#define kAIBuildingCandidateCapacity 200
#define kAIGroupActionDelay 10
#define kAIBuildingAttackThreshold 40
#define kAIRecentActivityAge 12

enum eAIGroupOperationMode
{
	eAIGroupOperationGuard = 0,
	eAIGroupOperationLastUnitPosition = 1,
	eAIGroupOperationReturnToBase = 2
};

enum eAIGroupTask
{
	eAIGroupTaskNoPurpose = 0,
	eAIGroupTaskBaseDefence = 1,
	eAIGroupTaskGuarding = 2,
	eAIGroupTaskProtect = 3,
	eAIGroupTaskDefend = 4,
	eAIGroupTaskAttackBuilding = 5,
	eAIGroupTaskAttackUnit = 6,
	eAIGroupTaskGuardBuilding = 7,
	eAIGroupTaskHarvesters = 8,
	eAIGroupTaskCarryalls = 9,
	eAIGroupTaskReturning = 10,
	eAIGroupTaskRepair = 11,
	eAIGroupTaskTempGuard = 12,
	eAIGroupTaskDeploying = 13,
	eAIGroupTaskRampaging = 14,
	eAIGroupTaskDefendArea = 15,
	eAIGroupTaskAttackBuildingAlternate = 16,
	eAIGroupTaskSaboteur = 18,
};

enum eAIConcretePlacementFlag
{
	AICONCRETEFLAGS_TOPLEFT = 0x01,
	AICONCRETEFLAGS_TOPRIGHT = 0x02,
	AICONCRETEFLAGS_BOTTOMLEFT = 0x04,
	AICONCRETEFLAGS_BOTTOMRIGHT = 0x08
};

enum eAISpecialWeaponScheduleSlot
{
	eAISpecialScheduleEngineer = 0,
	eAISpecialScheduleSaboteur = 1,
	eAISpecialScheduleFremen = 2,
	eAISpecialScheduleOrnithopter = 3,
	eAISpecialScheduleDeathHand = 4
};

/// #TODO Which AI job, if any, uses fCashStash[7]?
enum eAICashReserveJob {
	eAICashReserveNoJob = 0,
	eAICashReserveRepairBuildings = 1,
	eAICashReserveRepairUnits = 2,
	eAICashReserveBuildHarvesters = 3,
	eAICashReserveBuildCarryalls = 4,
	eAICashReserveBuildBuildings = 5,
	eAICashReserveBuildUnits = 6,
	eAICashReserveStarportPurchases = 8
};

// 0x004DD1F8
ch gAITaskNames[kAIGroupTaskCount][32] = {
	"NoPurpose",
	"BaseDefence",
	"Guarding",
	"Protect",
	"Defend",
	"AttackBuilding",
	"AttackUnit",
	"GuardBuildings",
	"Harvesters",
	"Carryalls",
	"Returning",
	"Repair",
	"TempGuard",
	"Deploying",
	"Rampaging",
	"DefendArea",
};

// 0x004BE350
const s4 gAIGroupUnitLimits[kAIGroupTaskCount] = {
	200, 400, 60, 30, 30, 20, 30, 30, 60, 60, 40, 20, 60, 60, 20, 500, 20, 10, 10
};

// 0x004F4118
CEnemyAI gAIArray[kMaxSides];
LAYOUT_CHECK(AIBackingExtentCheck, sizeof(gAIArray) == 0xEDC0);

// 0x004BE39C
extern const float kAIDefaultWeight = 1.0f;
// 0x004BE3A0
extern const float kAIDefaultBuildingRepairThreshold = 0.66f;
// 0x004BE3A4
extern const float kAIDefaultUnitRepairThreshold = 0.5f;
// 0x004BE3A8
extern const float kAIDefaultBuildingBuildRatio = 1.0f;
// 0x004BE3AC
extern const float kAIFewChoicesStarportPriceFactor = 1.2f;
// 0x004BE3B0
extern const float kAIDefaultUnitTargetDistanceWeight = 1.0f;
// 0x004BE3B4
extern const float kAIDefaultBuildingTargetDistanceWeight = 1.0f;
// 0x004BE3B8
extern const float kAIOverrideSellHealthRatio = 0.1f;

// 0x0041AF50
void CEnemyAI::InitAI(u1 side)
{
	AIDebugPrint("InitAI\n", 0);
	memset(&gAIArray[side], 0, sizeof(CEnemyAI));
	fSide = side;
	fIsAI = false;
	u4 i;
	for (i = 0; i < kAIGroupTaskCount; i++) {
		fSpeedWeight[i] = kAIDefaultWeight;
		fHPWeight[i] = kAIDefaultWeight;
		fFirePowerWeight[i] = kAIDefaultWeight;
	}
	fUnknown1D22 = -1;
	for (i = 0; i < kMaxAllowableBuildingTypes; i++) {
		fDefendBuildingPriority[i] = kAIDefaultWeight;
		fAttackBuildingPriority[i] = kAIDefaultWeight;
		fBuildingRepairThreshold[i] = kAIDefaultBuildingRepairThreshold;
		fBuildingRebuildDelay[i] = 850;
		fBuildingBuildRatio[i] = kAIDefaultBuildingBuildRatio;
		fMaxBuildings[i] = 1;
	}
	for (i = 0; i < kMaxAllowableUnitTypes; i++) {
		fUnitTargetPriority[i] = 0;
		fUnitBuildPriority[i] = kAIDefaultWeight;
		fUnitRepairThreshold[i] = kAIDefaultUnitRepairThreshold;
		fProtectUnit[i] = false;
	}
	for (i = 0; i < 9; i++) fCashStash[i] = 1800;
	fUnitBuildRate = 1000;
	fBuildDelay = 0;
	fAirliftPercentage = 25;
	fFirstAttackBuildingDelay = 6000;
	fTimeBetweenBuildingAttacks = 5000;
	fFirstAttackUnitDelay = 6000;
	fTimeBetweenUnitAttacks = 5000;
	fBuildingRepairTicks = 8;
	fUnitRepairTicks = 32;
	fUnitRepairTickCount = 0;
	fProtectTicks = 4;
	fDefendTicks = 25;
	fBaseDefenceRadiusSquared = 64;
	fUnitTargetDistanceWeight = kAIDefaultUnitTargetDistanceWeight;
	fBuildingTargetDistanceWeight = kAIDefaultBuildingTargetDistanceWeight;
	fRebuildBuildingsEnabled = false;
	fAirliftAndAttack = false;
	fRepairUnitsEnabled = false;
	fRepairGuardingUnits = false;
	fMaxRepairUnits = 5;
	for (i = 0; i < kAIGroupTaskCount; i++) fMorale[i] = 100;
	fProtectStrength = 15;
	fDefendStrength = 15;
	fGuardStrength = 15;
	fAttackBuildingStrength = 15;
	fAttackUnitStrength = 15;
	fMaxProtectGroups = 2;
	fMaxDefendGroups = 2;
	fMaxGuardGroups = 2;
	fMaxAttackBuildingGroups = 2;
	fMaxAttackUnitGroups = 2;
	fSpecialWeaponStartTick = 0;
	fMoraleModifier = 0;
	fMinMorale = 25;
	fGuardBuildingsEnabled = false;
	fNeedsHarvesters = false;
	fUnknown0F55 = 0;
	fHarvestersPerRefinery = 2;
	fCarryallsPerRefinery = 1;
	fAttackBuildingRandomPercentage = 50;
	fBuildUnitRandomPercentage = 50;
	fTimingRandomPercentage = 25;
	fGroupSizeRandomPercentage = 20;
	fUnknown0F46 = 10;
	fAttackSideRetentionThreshold = 10;
	fDefenceAreaCount = 0;
	fConcrete = false;
	fBestTargetSide = -1;
	fSideAttackCountdown = 1;
	fGoBerserk = 0;
	fPractice = false;
	fBuyUnitsFromStarportEnabled = false;
	fUpgradeBuildingsEnabled = true;
	fBuildingPickPending = false;
	fBaseDefenceEnabled = true;
	fFallbackBaseY = -1;
	fFallbackBaseX = -1;
	fSquishInfantry = false;
	fSquishRangeSquared = 9;
	fGuardGroupStrengthScale = 1000;
	fBuildingPickWaitCount = 0;
	fNoFundsOverride = false;
	fBuildSelectionRandomRange = 20;
	fPlacementExclusionEnabled = false;
	fSellingDisabled = false;
	fFreePercentage = 0;
	fDefendAreaEnabled = true;
	fBaseDefenceGroup = kNoAIGroup;
	fBaseGroup = kNoAIGroup;
	fEmergencyBuildRate = 1;
	fEmergency = false;
}

// 0x0041B250
void CEnemyAI::ActivateAI(void)
{
	AIDebugPrint("ActivateAI\n", 0);
	TSide *side = GetSide(fSide);
	if (gGameType != GameTypeSkirmish && (!gMissionSettings.tech[fSide] || !gMissionSettings.cash[fSide])) {
		DebugFatal("AI.CPP", "AI not initialised correctly for side %d. Tech %d, Cash %d [%s]", fSide,
			gMissionSettings.tech[fSide], gMissionSettings.cash[fSide], gMissionBriefingName);
	}
#line 226 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
	s4 roll = Random(__FILE__, __LINE__) % 30 + 60;
#line 256 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
	fStarportPriceFactor = roll;
	fStarportPriceFactor /= 100.0f;
	fBuildingAttackCountdown = fFirstAttackBuildingDelay;
	fRepairBuildingGroup = GetBuildingGroupOfBehavior(eBuildingBehaviorRepair, fSide);
#line 234 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
	roll = fTimingRandomPercentage - Random(__FILE__, __LINE__) % (fTimingRandomPercentage * 2);
#line 263 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
	float variation = (roll + 100) / 100.0f;
	fBuildingAttackCountdown = fFirstAttackBuildingDelay * variation;
#line 238 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
	roll = fTimingRandomPercentage - Random(__FILE__, __LINE__) % (fTimingRandomPercentage * 2);
#line 268 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
	variation = (roll + 100) / 100.0f;
	fUnitAttackCountdown = fFirstAttackUnitDelay * variation;
	if (gDifficultyLevel == 2) fUnitBuildRate = fUnitBuildRate * 0.75;
	GetInitialBuildingPositions();
	for (u1 i = 0; i < kMaxAIGroups; i++) {
		fGroups[i].occupied = false;
		fGroups[i].task = eAIGroupTaskNoPurpose;
		fGroups[i].currentStrength = 0;
		fGroups[i].idleCount = 0;
		fGroups[i].operationState = 0;
		fGroups[i].flags = 0;
		fGroups[i].operationAge = 0;
		fGroups[i].targetIndex = kNoPoolIndex;
	}
	fGroups[0].occupied = true;
	u1 group = FindFirstFreeGroup();
	fBaseGroup = group;
	fGroups[group].task = eAIGroupTaskGuarding;
	if (gGameType != GameTypeSkirmish && !gIsNetworkGame) GroupNewUnits(group, true);
	DoUnitFacings(group);
	fGroups[group].initialStrength = fGroups[group].currentStrength = GetGroupStrength(group, eAIGroupTaskBaseDefence);
	fGroups[group].occupied = true;
	group = FindFirstFreeGroup();
	fGroups[group].task = eAIGroupTaskBaseDefence;
	fReserveGroup = group;
	fGroups[group].currentStrength = 0;
	fGroups[group].initialStrength = 0;
	fGroups[group].occupied = true;
	if (fPractice) fDefendAreaEnabled = false;
	side->FindBestBasePosition(&fBaseX, &fBaseY);
	fGuardBuildingsEnabled = false;
	if (!fGuardGroupStrengthScale) fBaseDefenceEnabled = false;
	if (fBaseDefenceEnabled) {
		fDefenceAreas[fDefenceAreaCount].minY = side->baseAreaMinY;
		fDefenceAreas[fDefenceAreaCount].maxY = side->baseAreaMaxY;
		fDefenceAreas[fDefenceAreaCount].minX = side->baseAreaMinX;
		fDefenceAreas[fDefenceAreaCount].maxX = side->baseAreaMaxX;
		fDefenceAreas[fDefenceAreaCount].strength = 1000;
		fDefenceAreas[fDefenceAreaCount].reinforcementIntervalTicks = 100;
		fDefenceAreas[fDefenceAreaCount].timeout = -1;
		fBaseDefenceAreaIndex = fDefenceAreaCount;
		fDefenceAreaCount++;
	} else {
		fBaseDefenceAreaIndex = -1;
	}
	s4 freeStrength = fGroups[fBaseGroup].currentStrength * fFreePercentage / 100;
	if (freeStrength) CreateSplinterGroup(fBaseGroup, kNoAIGroup, freeStrength);
	ClearUnits();
}

// 0x0041B610
void CEnemyAI::DoAI(void)
{
	AIDebugPrint("DoAI\n", 0);
	if (!fIsAI) return;
	TSide *side = GetSide(fSide);
	u1 x, y;
	GetSelected();
	DoMCVs();
	GroupNewUnits(fReserveGroup, false);
	DoRepairs();
	MonitorHarvesters();
	DoBuildUnits();
	DoBuildBuildings();
	DoOverrides();
	if (fGuardBuildingsEnabled) DoAttackApproachers();
	if (fRepairUnitsEnabled && fRepairBuildingGroup != kNoBuildingTemplateGroup && side->buildingCounts[fRepairBuildingGroup])
		DoRepairUnits(0, fReserveGroup, fBaseGroup);
	DoAttackBuildings();
	DoProtection();
	DoSpecialWeapons();
	DoDefence();
	MonitorGroups(0);
	MonitorGroups(16);
	MonitorBuildings();
	DoDefendChecks();
	DoBuildCarryalls();
	if (fRebuildBuildingsEnabled) RebuildBuildings();
	if (fUpgradeBuildingsEnabled) UpgradeBuildings();
	if (fBuyUnitsFromStarportEnabled) BuyUnitsFromStarport();
	CheckForBerserk();
	if (fGoBerserk == 2 || fGoBerserk == 1) {
		TBuilding *building;
		for (TObject *buildingObject = side->buildingHead; buildingObject; buildingObject = buildingObject->next) {
			building = &buildingObject->building;
#line 448 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
			if (!(building->flags & (BFLAGS_AISELLREQUESTED | BFLAGS_BUILDUPMASK)) && !(Random(__FILE__, __LINE__) & 31) &&
#line 356 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
				gBuildingTemplateAttributes[building->type].behavior != eBuildingBehaviorWall) {
				GenerateBuildingSellOrder(fSide, buildingObject->index);
				building->flags |= BFLAGS_AISELLREQUESTED;
			}
		}
		u1 group = gGameTicks & 31;
		if (fGroups[group].task != eAIGroupTaskRampaging && fGroups[group].occupied == true) {
			fGroups[group].task = eAIGroupTaskRampaging;
			fGroups[group].retargetAttemptsRemaining = GetAIGroupRetargetBudget();
			fGroups[group].operationState = 4;
			fGroups[group].targetIndex = kNoPoolIndex;
			fGroups[group].targetSide = 0;
			GetAveragePositionOfGroup(group, x, y);
			fGroups[group].targetX = x;
			fGroups[group].targetY = y;
		}
	}
	ClearUnits();
	ResetSelected();
}

#ifdef PSX
// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x8001FB98
void CEnemyAI::BuildUnit(u1 type)
{
	AIDebugPrint("BuildUnit(AI)\n", 0);
	TSide *side = GetSide(fSide);
	u1 entry1X, entry1Y, entry2X, entry2Y;
	if (!FindUnitArrivalBuilding(type, fSide, &entry1X, &entry1Y, &entry2X, &entry2Y, true)) return;
	GenerateBuildUnitPickOrder(fSide, type);
#ifdef DUNE_PSX
	ch text[200];
	sprintf(text, "CEnemyAI::BuildUnit(%d)", type);
#else
	const ch *text = NULL;
#endif
	side->SpendMoney(GetUnitCost(type, fSide), text);
}
#endif

// 0x0041B850
bf CEnemyAI::CanBuildUnit(u1 type)
{
	AIDebugPrint("CanBuildUnit(AI)\n", 0);
	bf found = false;
	if (!CanUnitBeBuilt(fSide, type, true)) return false;
	TSide *side = GetSide(fSide);
	u4 available = side->GetRealMoney();
	u4 cost = GetUnitCost(type, fSide);
	if (cost > available) return false;

	for (u1 index = 0; index < side->unitIconCount; index++) {
		if (side->unitIcons[index] == type) found = true;
	}
	return found;
}

// 0x0041B910
s4 CEnemyAI::FindBestUnitToBuild(void)
{
	AIDebugPrint("FindBestUnitToBuild(AI)\n", 0);
	TSide *side = GetSide(fSide);
	if (side->harvesterCount
		< side->buildingCounts[gTemplateGroupIDs.refinery]
            * fHarvestersPerRefinery) {
		fNeedsHarvesters = true;
	} else {
		fNeedsHarvesters = false;
	}
	if (fNeedsHarvesters && ShouldIBuildHarvester() && CanBuildUnit(gTemplateGroupIDs.harvester))
		return gTemplateGroupIDs.harvester;
	if (fPractice && side->primaryConyard == kNoPoolIndex
		&& side->currentUnits[gTemplateGroupIDs.mcv] == 0
#line 591 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
		&& (Random(__FILE__, __LINE__) & 7) == 1)
#line 433 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
		return gTemplateGroupIDs.mcv;
	u1 bestUnit;
	u4 totalUnits = 0;
	float totalPriority = 0.0f;
	float unitScore[kMaxAllowableUnitTypes];
	u4 i;
	for (i = 0; i < kMaxAllowableUnitTypes; i++) {
		if (InIconList(i)) {
			totalUnits += side->currentUnits[i];
			unitScore[i] = 1.0f;
			totalPriority += fUnitBuildPriority[i];
		} else {
			unitScore[i] = 100000.0f;
		}
	}
	float bestScore = 100000.0f;
	bestUnit = 255;
	i = 0;
	do {
		if (unitScore[i] == 1.0f) {
			float currentUnitRatio = (float)((float)side->currentUnits[i] / totalUnits);
			float priorityRatio = (float)(fUnitBuildPriority[i] / totalPriority);
			float score;
			u1 randomPercent;
			if (priorityRatio == 0.0f) {
				score = 100000.0f;
			} else {
#line 635 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
				randomPercent = Random(__FILE__, __LINE__) % fBuildSelectionRandomRange;
#line 463 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
				score = currentUnitRatio / priorityRatio * (100 + randomPercent) / 100.0f;
			}
			if (score < bestScore) {
				bestScore = score;
				bestUnit = i;
			}
		}
		i++;
	} while (i < kMaxAllowableUnitTypes);
	if (bestUnit != 255) {
		if (ShouldIBuildUnit(bestUnit)) {
			if (!fNeedsHarvesters) return bestUnit;
			if (CanBuildUnit(bestUnit)) return bestUnit;
			else return -1;
		}
	}
	return -1;
}

#ifdef PSX
// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x80020158
void CEnemyAI::SwitchGroup(u1 sourceGroup, u1 destinationGroup)
{
	AIDebugPrint("SwitchGroup(AI)\n", 0);
	for (TObject *unitObject = GetSide(fSide)->unitHead; unitObject; unitObject = unitObject->next)
		if (unitObject->unit.aiGroup == sourceGroup) unitObject->unit.aiGroup = destinationGroup;
}
#endif

/// #BUG Index 1000 passes the guard and returns a pointer one past the building owner's object pool.
// 0x0041BBB0
TObject *CEnemyAI::GetBestBuilding(u1 side, u1 x, u1 y, float distanceWeightScale)
{
	AIDebugPrint("GetBestBuilding(AI)\n", 0);
	float bestValue = 0.0f;
	u4 count = 0;
	TObject *best = 0;
	TSide *owner = GetSide(side);
	u4 minDistance = -1;
	u4 maxDistance = 0;
	float randomizedPriorities[kAIBuildingCandidateCapacity];
	u4 buildingDistances[kAIBuildingCandidateCapacity];
	u4 buildingIndices[kAIBuildingCandidateCapacity];
	TBuilding *building;
	u4 variation, distance; /// #BUG A negative variation wraps and inflates the building priority. Zero variation range divides by zero.
	float priorityVariation, candidate;
	for (TObject *buildingObject = owner->buildingHead; buildingObject; buildingObject = buildingObject->next) {
		building = &buildingObject->building;
#line 727 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
		variation = fAttackBuildingRandomPercentage - Random(__FILE__, __LINE__) % (fAttackBuildingRandomPercentage * 2);
#line 515 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
		priorityVariation = variation / 100.0f;
		randomizedPriorities[count] = fAttackBuildingPriority[building->type] * (priorityVariation + 1.0f);
		if (randomizedPriorities[count] != 0.0f && count < kAIBuildingCandidateCapacity - 1) {
			distance = sqrt((x - building->x / kMapTilePixels / kPositionOnePixel) * (x - building->x / kMapTilePixels / kPositionOnePixel) + (y - building->y / kMapTilePixels / kPositionOnePixel) * (y - building->y / kMapTilePixels / kPositionOnePixel));
			buildingDistances[count] = distance;
			if (distance < minDistance) minDistance = distance;
			if (distance > maxDistance) maxDistance = distance;
			buildingIndices[count] = buildingObject->index;
			count++;
		}
	}
	for (u4 i = 0; i < count; i++) {
		candidate = randomizedPriorities[i] + distanceWeightScale * fBuildingTargetDistanceWeight * (maxDistance - buildingDistances[i]);
		if (candidate > bestValue) {
			bestValue = candidate;
			if (buildingIndices[i] != kNoPoolIndex && buildingIndices[i] <= kMaxUnitsPerSide)
				best = &owner->objectArray[buildingIndices[i]];
		}
	}
	return best;
}

// 0x0041BDB0
TObject *CEnemyAI::GetBestUnit(u1 side, u1 x, u1 y)
{
	AIDebugPrint("GetBestUnit(AI)\n", 0);
	float bestValue = 0.0f;
	TObject *best = NULL, *unitObject = GetSide(side)->unitHead;
	if (unitObject != NULL) {
		do {
			if (bestValue < fUnitTargetPriority[unitObject->unit.type]) {
				s4 distanceX = x - unitObject->unit.x / kMapTilePixels / kPositionOnePixel;
				s4 tileY = unitObject->unit.y / kMapTilePixels / kPositionOnePixel;
				s4 distanceY = y - tileY;
				u4 distance = sqrt(distanceX * distanceX + distanceY * distanceY);
				/// #BUG With a positive distance weight, a distant pick raises the priority needed to replace it. Later distances never enter the test.
				bestValue = distance * fUnitTargetDistanceWeight + fUnitTargetPriority[unitObject->unit.type];
				best = unitObject;
			}
			unitObject = unitObject->next;
		} while (unitObject != NULL);
	}
	return best;
}

// 0x0041BEA0
bf CEnemyAI::ShouldIBuildNow(s4 unused)
{
	AIDebugPrint("ShouldIBuildNow(AI)\n", 0);
	u4 rate = fEmergency ? fEmergencyBuildRate : fUnitBuildRate;

	fBuildDelay++;
	if (fBuildDelay >= rate) {
		fBuildDelay = 0;
		return true;
	}
	return false;
}

// 0x0041BF00
void CEnemyAI::DoRepairs(void)
{
	u1 type;
	AIDebugPrint("DoRepairs(AI)\n", 0);
	TSide *side = GetSide(fSide);
	for (TObject *buildingObject = side->buildingHead; buildingObject; buildingObject = buildingObject->next) {
		if (buildingObject->index % fBuildingRepairTicks == gGameTicks % fBuildingRepairTicks) {
			if (gBuildingTemplateAttributes[buildingObject->building.type].flags & BTFLAGS_SELECTABLE) {
				type = buildingObject->building.type;
				if ((s4)buildingObject->building.health < (s4)(gBuildingTemplateAttributes[type].hitPoints * fBuildingRepairThreshold[type]) && (u4)(side->spiceReal + side->cashReal) > 10) {
					buildingObject->building.flags |= BFLAGS_REPAIRENABLED;
				}
			}
		}
	}
}

// 0x0041BFE0
void CEnemyAI::DoBuildUnits(void)
{
	AIDebugPrint("DoBuildUnits(AI)\n", 0);
	TSide *side = GetSide(fSide);
	if (ShouldIBuildNow(0)) {
		s4 type = FindBestUnitToBuild();
		if (type != -1 && CanBuildUnit(type)) {
			u1 entry1X, entry1Y, entry2X, entry2Y;
			if (FindUnitArrivalBuilding(type, fSide, &entry1X, &entry1Y, &entry2X, &entry2Y, true))
				GenerateBuildUnitPickOrder(fSide, type);
		}
	}
}

// 0x0041C060
void CEnemyAI::DoBuildBuildings(void)
{
	AIDebugPrint("DoBuildBuildings(AI)\n", 0);
}

// 0x0041C070
void CEnemyAI::DoProtection(void)
{
	AIDebugPrint("DoProtection(AI)\n", 0);
	TSide *side = GetSide(fSide);
	TUnit *unit;
	bf queued;
	u1 position;
	s4 strength;
	u1 group;
	for (TObject *unitObject = side->unitHead; unitObject; unitObject = unitObject->next) {
		if (unitObject->index % fProtectTicks != gGameTicks % fProtectTicks) continue;
		unit = &unitObject->unit;
		if (!fProtectUnit[unit->type]) continue;
		if (NumberOfGroupsDoingTask(eAIGroupTaskProtect) >= fMaxProtectGroups) return;
		if (unit->activityAge >= fProtectTicks || (unit->flags & UFLAGS_PROTECTIONREQUESTED) || unit->state == esAwaitingPickup) continue;
		queued = false;
		unit->flags |= UFLAGS_PROTECTIONREQUESTED;
#line 1035 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
		if (Random(__FILE__, __LINE__) % 100 <= fAirliftPercentage) {
#line 634 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
			position = side->GetFreeQueuePos(unit);
			if (position != kNoPickupQueuePosition) {
				unit->targetX = gGameMap.width / 2;
				unit->targetY = gGameMap.height / 2;
				GetBestBasePosition(unit->targetX, unit->targetY);
				if (side->AddToQueue(unit, unitObject->index, position, 1, unit->state)) queued = true;
			}
		}
		if (queued && !fAirliftAndAttack) continue;

		position = fReserveGroup;
		strength = GetPercentage(position, fProtectStrength);
		group = FindFirstFreeGroup();
		if (!group) continue;
		CreateSplinterGroup(position, group, strength);
		fGroups[group].task = eAIGroupTaskRampaging;
		fGroups[group].retargetAttemptsRemaining = GetAIGroupRetargetBudget();
		fGroups[group].operationState = 4;
		fGroups[group].targetIndex = kNoPoolIndex;
		fGroups[group].targetX = unit->x / kMapTilePixels / kPositionOnePixel;
		fGroups[group].targetY = unit->y / kMapTilePixels / kPositionOnePixel;
	}
}

// 0x0041C270
void CEnemyAI::DoDefence(void)
{
	AIDebugPrint("DoDefence(AI)\n", 0);
	u1 group;
	TObject *object;
	for (TObject *buildingObject = GetSide(fSide)->buildingHead; buildingObject; buildingObject = buildingObject->next) {
		if (buildingObject->index % fDefendTicks == gGameTicks % fDefendTicks &&
			buildingObject->building.activityAge < fDefendTicks) {
			fDefenceOverride = true;
			if (fBaseDefenceEnabled) {
				group = fBaseDefenceGroup;
				if (buildingObject->building.damageSourceIndex != kNoPoolIndex) {
					object = &GetSide(buildingObject->building.damageSourceSide)->objectArray[buildingObject->building.damageSourceIndex];
					if (object->recordKind == eObjectKindUnit && !(object->unit.flags & UFLAGS_AIRBORNE)) {
						SendNearestUnit(group, object->unit.blockFromX, object->unit.blockFromY, 0);
					}
				}
			}
		}
	}
}

// 0x0041C340
s4 CEnemyAI::GetGroupStrength(u1 group, u1 task)
{
	AIDebugPrint("GetGroupStrength(AI)\n", 0);
	s4 strength = 0;
	TUnit *unit;
	for (TObject *unitObject = GetSide(fSide)->unitHead; unitObject; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (unit->aiGroup == group) strength += GetUnitStrength(unit, task);
	}
	return strength;
}

// 0x0041C3A0
u1 CEnemyAI::FindFirstFreeGroup(void)
{
	AIDebugPrint("FindFirstFreeGroup(AI)\n", 0);
	for (u1 group = 1; group < kMaxAIGroups; group++)
		if (!fGroups[group].occupied) return group;
	return 0;
}

static inline void StartRampaging(CEnemyAI *ai, u1 group)
{
	ai->fGroups[group].task = eAIGroupTaskRampaging;
	ai->fGroups[group].retargetAttemptsRemaining = GetAIGroupRetargetBudget();
	ai->fGroups[group].operationState = 4;
	ai->fGroups[group].occupied = true;
	ai->fGroups[group].operationAge = 0;
	ai->fGroups[group].targetIndex = kNoPoolIndex;
	ai->fGroups[group].currentStrength = ai->GetGroupStrength(group, ai->fGroups[group].task);
	ai->CommenceOperation(group);
}

// 0x0041C3E0
void CEnemyAI::GroupNewUnits(u1 group, bf force)
{
	AIDebugPrint("GroupNewUnits(AI)\n", 0);
	TSide *side;
	s4 groupIndex;
	bf restartGroup = false;
	u1 pendingCount = 0;
	u1 fremenCount, saboteurCount;
	u1 guardCount = 0;
	TUnit *unit = 0;
	ClearUnits();
	fremenCount = 0;
	saboteurCount = 0;
	if ((gGameTicks & 31) == fSide || force) {
		side = GetSide(fSide);
		groupIndex = group;
		TObject *unitObject = side->unitHead;
		u1 behavior;
		u1 newGroup = FindFirstFreeGroup();
		if (!newGroup) return;
		for (; unitObject; unitObject = unitObject->next) {
			unit = &unitObject->unit;
			switch (fGoBerserk) {
			case 0:
				if (unit->aiGroup != kNoAIGroup && !fGroups[unit->aiGroup].occupied) unit->aiGroup = kNoAIGroup;
				if (unit->aiGroup != kNoAIGroup || (unit->flags & (UFLAGS_AIRBORNE | UFLAGS_TEMPORARYAIRCRAFT))) continue;
				behavior = gUnitTemplateAttributes[unit->type].behavior;
				if (behavior == eUnitBehaviorHarvester) continue;
				if (behavior == eUnitBehaviorCarryall) continue;
				if (behavior == eUnitBehaviorMCV) continue;
				if (behavior == eUnitBehaviorSaboteur) {
					saboteurCount++;
					continue;
				}
				if (behavior == eUnitBehaviorFremen) {
					fremenCount++;
					continue;
				}
				if (unit->state == esMovingSimple || unit->state == esUnknownState20 || unit->state == esClearingTile || unit->movementSteps) {
					pendingCount++;
					continue;
				}
				if ((unit->flags & UFLAGS_DEVIATIONREGROUPPENDING) || (unit->flags & UFLAGS_DEVIATED)) {
					newGroup = FindFirstFreeGroup();
					if (!newGroup) continue;
					unit->aiGroup = newGroup;
					fGroups[newGroup].task = eAIGroupTaskRampaging;
					fGroups[newGroup].retargetAttemptsRemaining = 2;
					fGroups[newGroup].currentStrength = GetGroupStrength(newGroup, fGroups[newGroup].task);
					fGroups[newGroup].occupied = true;
					fGroups[newGroup].operationState = 4;
					fGroups[newGroup].operationAge = 0;
					fGroups[newGroup].targetIndex = kNoPoolIndex;
					unit->flags &= ~UFLAGS_DEVIATIONREGROUPPENDING;
					if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorDevastator &&
#line 1340 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
						(Random(__FILE__, __LINE__) & 1)) {
#line 774 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
						unit->selectedGroup = true;
						GenerateUnitDeployOrder(fSide, unitObject->index);
						unit->selectedGroup = false;
					}
				} else {
					if (unit->flags & UFLAGS_DELIVERED) {
						unit->flags &= ~UFLAGS_DELIVERED;
						if (side->deliveries[unit->deliveryOrDeviationData].type == eSideDeliveryFrigate) {
							unit->aiGroup = fReserveGroup;
						} else {
							unit->aiGroup = FindGroupForDelivery(unit->deliveryOrDeviationData); /// #BUG A failed lookup becomes group 255.
							fGroups[unit->aiGroup].flags |= AIGROUPFLAGS_DELIVERYASSIGNED;
						}
						if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorHarvester) fGroups[unit->aiGroup].flags = 0;
					} else {
						unit->aiGroup = groupIndex;

						if (gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorCarryall && gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorHarvester && unit->state != esDestroyed) {
							unit->selectedGroup = true;
							guardCount++;
						}
					}
				}
				break;
			case 1:
			case 2:
				if (unit->aiGroup != kNoAIGroup && !fGroups[unit->aiGroup].occupied) unit->aiGroup = kNoAIGroup;
				if (!(unit->flags & (UFLAGS_AIRBORNE | UFLAGS_TEMPORARYAIRCRAFT)) && unit->aiGroup == kNoAIGroup && !unit->movementSteps) {
					unit->aiGroup = newGroup;
					if (unit->state == esGuarding) {
						UnitAdjustState(unit, esWaiting);
						SelectUnit(unitObject->index);
					}
					pendingCount++;
				}
				break;
			}
		}
		fGroups[groupIndex].currentStrength = GetGroupStrength(groupIndex, fGroups[groupIndex].task);
		if (!pendingCount) {
			for (u1 candidate = 1; candidate < kMaxAIGroups; candidate++) {
				if (fGroups[candidate].flags & AIGROUPFLAGS_RESTARTPENDING) {
					fGroups[candidate].flags &= ~AIGROUPFLAGS_RESTARTPENDING;
					restartGroup = true;
					newGroup = candidate;
					candidate = kMaxAIGroups;
				}
			}
		}
		if (restartGroup) {
			switch (fGroups[newGroup].operationMode) {
			case eAIGroupOperationReturnToBase:
				ReturnToBase(newGroup);
				break;
			case eAIGroupOperationGuard:
				SetGroupToGuard(newGroup);
				break;
			case eAIGroupOperationLastUnitPosition:
				if (unit) {
					fGroups[newGroup].targetX = unit->x / kMapTilePixels / kPositionOnePixel;
					fGroups[newGroup].targetY = unit->y / kMapTilePixels / kPositionOnePixel;
					fGroups[newGroup].targetIndex = kNoPoolIndex;
					fGroups[newGroup].targetSide = 0;
					fGroups[newGroup].retargetAttemptsRemaining = GetAIGroupRetargetBudget();
					fGroups[newGroup].task = eAIGroupTaskRampaging;
					fGroups[newGroup].operationState = 4;
					fGroups[newGroup].operationAge = 0;
				}
				break;
			}
			SelectedGroup(newGroup, false);
			CommenceOperation(newGroup);
		}
		if (fGoBerserk == 1 && pendingCount) {
			StartRampaging(this, newGroup);
		}
	}
	if (fremenCount >= 5 && !fGoBerserk) DoFremen(force);
	if (saboteurCount && !fGoBerserk) DoSaboteur(force);
	if (guardCount) GenerateUnitGuardOrder(fSide);
}

// 0x0041C920
void CEnemyAI::DoAttackBuildings(void)
{
	AIDebugPrint("DoAttackBuildings(AI)\n", 0);
	u1 x, y;
	if (fBuildingAttackCountdown-- <= 0) { /// #BUG Negative variation wraps and distorts the next attack delay.
#line 1532 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
		float variation = (fTimingRandomPercentage - Random(__FILE__, __LINE__) % (2 * fTimingRandomPercentage)) / 100.0f;
#line 865 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
		fBuildingAttackCountdown = fTimeBetweenBuildingAttacks * (1.0f + variation);
		u1 sourceGroup = fReserveGroup;
		u1 group = FindFirstFreeGroup();
		if (group) {
			CreateSplinterGroup(sourceGroup, group, GetPercentage(sourceGroup, fAttackBuildingStrength));
			GetAveragePositionOfGroup(group, x, y);
			fGroups[group].task = eAIGroupTaskAttackBuilding;
			AttackBestBuilding(group, GetBestSideToAttack(), x, y);
			GetAveragePositionOfGroup(group, x, y);
			AttackBestBuilding(group, fGroups[group].targetSide, x, y);
		}
	}
}

// 0x0041CA60
bf CEnemyAI::CreateSplinterGroup(u1 sourceGroup, u1 destinationGroup, s4 strength)
{
	AIDebugPrint("CreateSplinterGroup(AI)\n", 0);
	s4 totalStrength = 0;
	/// #BUG A negative adjustment wraps to a large positive strength bonus. A zero percentage divides by zero.
#line 1605 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
	float variation = (fGroupSizeRandomPercentage - Random(__FILE__, __LINE__) % (2 * fGroupSizeRandomPercentage)) / 100.0f;
#line 888 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
	strength = (u4)strength * (1.0f + variation);
	TObject *unitObject = GetSide(fSide)->unitHead;
	TUnit *unit;
	while (unitObject && totalStrength < (u4)strength) {
		unit = &unitObject->unit;
		if (unit->aiGroup == sourceGroup && unit->state != esMovingSimple && gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorCarryall && gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorHarvester) {
			unit->aiGroup = destinationGroup;
			totalStrength += GetUnitStrength(unit, fGroups[destinationGroup].task);
		}
		unitObject = unitObject->next;
	}
	/// #BUG ActivateAI passes 0xFF for free units. The strength and state writes then run past the 32 groups.
	fGroups[destinationGroup].currentStrength = totalStrength;
	fGroups[destinationGroup].initialStrength = totalStrength;
	fGroups[destinationGroup].operationAge = 0;
	fGroups[destinationGroup].occupied = true;
	fGroups[destinationGroup].operationState = 0;
	if (fGroups[destinationGroup].currentStrength) return true;
	return false;
}

// 0x0041CB70
s4 CEnemyAI::GetUnitStrength(TUnit *unit, u1 task)
{
	AIDebugPrint("GetUnitStrength(AI)\n", 0);
	if (unit->state == esDestroyed) return 0;
	u1 type = unit->type;
	u4 speedStrength = (gUnitTemplateAttributes[type].speed / kPositionOnePixel) * fSpeedWeight[task];
	u4 hitPointStrength = gUnitTemplateAttributes[type].hitPoints * fHPWeight[task];
	return speedStrength + hitPointStrength;
}

// 0x0041CC20
void CEnemyAI::GetSelected(void)
{
	AIDebugPrint("GetSelected(AI)\n", 0);
	TSide *side = GetSide(fSide);
	fSelectedUnitIndex = -1;
	TUnit *unit;
	for (TObject *unitObject = side->unitHead; unitObject; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (unit->selectedGroup) {
			if (fSelectedUnitIndex != -1) {
				DebugWarning("AI.CPP", "More than one enemy unit selected");
			} else {
				fSelectedUnitIndex = unitObject->index;
				unit->selectedGroup = false;
			}
		}
	}
}

// 0x0041CC90
void CEnemyAI::ResetSelected(void)
{
	AIDebugPrint("ResetSelected(AI)\n", 0);
	TSide *side = GetSide(fSide);
	s4 index = fSelectedUnitIndex;
	if (index != -1) {
		if (side->objectArray[index].unit.state != esDestroyed) side->objectArray[index].unit.selectedGroup = true;
		fSelectedUnitIndex = -1;
	}
}

// 0x0041CCE0
bf CEnemyAI::SelectedGroup(u1 group, bf includeAttackObjectUnits)
{
	AIDebugPrint("SelectedGroup(AI)\n", 0);
	bf selected = false;
	TUnit *unit;
	for (TObject *unitObject = GetSide(fSide)->unitHead; unitObject; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (unit->aiGroup == group && unit->state != esMovingSimple &&
			(includeAttackObjectUnits || !(unit->flags & UFLAGS_ATTACKOBJECTMODE)) && unit->state != esDestroyed) {
			unit->selectedGroup = true;
			selected = true;
		}
	}
	return selected;
}

// 0x0041CD50
bf CEnemyAI::SelectUnit(u2 index)
{
	AIDebugPrint("SelectUnit(AI)\n", 0);
	if (index == kNoPoolIndex) return false;
	TSide *side = GetSide(fSide);
	if (side->objectArray[index].unit.state != esDestroyed) side->objectArray[index].unit.selectedGroup = true;
	return true;
}

// 0x0041CDB0
void CEnemyAI::ClearUnits(void)
{
	AIDebugPrint("ClearUnits(AI)\n", 0);
	for (TObject *unitObject = GetSide(fSide)->unitHead; unitObject; unitObject = unitObject->next) {
		unitObject->unit.selectedGroup = false;
	}
}

// 0x0041CDF0
u1 CEnemyAI::GetBestSideToAttack(void)
{
	AIDebugPrint("GetBestSideToAttack(AI)\n", 0);
	bf invalid = false;
	if (fBestTargetSide != -1 && gDiplomacy[fSide][fBestTargetSide] != eSideDiplomacyHostile) invalid = true;
	if (fSideAttackCountdown) fSideAttackCountdown--;
	if (!fSideAttackCountdown || fBestTargetSide == -1 || invalid) {
		fBestTargetSide = RecalculateSideToAttack();
		fSideAttackCountdown = 25;
	}
	return fBestTargetSide;
}

// 0x0041CE50
u1 CEnemyAI::RecalculateSideToAttack(void)
{
	AIDebugPrint("RecalculateSideToAttack(AI)\n", 0);
	u1 bestSide = kNoSideIndex;
	s4 bestScore = 0;
	TSide *ownSide = GetSide(fSide);
	TSide *candidate;
	for (u1 side = 0; side < kMaxSides; side++) {
		candidate = GetSide(side);
		s4 score = 0;
		if (side != fSide && candidate->active && gDiplomacy[fSide][side] == eSideDiplomacyHostile) {
			TUnit *unit;
			/// #BUG Swapping unit and building flags distorts the score used to choose the next enemy side.
			for (TObject *buildingObject = candidate->buildingHead; buildingObject; buildingObject = buildingObject->next) {
				unit = &buildingObject->unit;
				if (!(unit->flags & (UFLAGS_STEALTH | UFLAGS_AIRBORNE))) score++;
			}
			TBuilding *building;
			for (TObject *unitObject = candidate->unitHead; unitObject; unitObject = unitObject->next) {
				building = &unitObject->building;
				if (!(building->flags & BFLAGS_SCENERY)) score += 3;
			}
		}
		if (score) {
			s4 ownX = (ownSide->baseAreaMaxX - ownSide->baseAreaMinX) / 2 + ownSide->baseAreaMinX;
			s4 ownY = (ownSide->baseAreaMaxY - ownSide->baseAreaMinY) / 2 + ownSide->baseAreaMinY;
			s4 candidateX = (candidate->baseAreaMaxX - candidate->baseAreaMinX) / 2 + candidate->baseAreaMinX;
			s4 candidateY = (candidate->baseAreaMaxY - candidate->baseAreaMinY) / 2 + candidate->baseAreaMinY;
			u4 distance = sqrt((u4)((ownX - candidateX) * (ownX - candidateX) + (ownY - candidateY) * (ownY - candidateY)));
			if (distance > 0) score = score / (distance / 128.0f);
		}
		score = max(score, 1);
#line 1884 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
		score = score * (Random(__FILE__, __LINE__) % 40 + 80) / 100;
#line 1038 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
		if (!gAIArray[side].fIsAI) score *= 4;
		if (score > bestScore) {
			bestScore = score;
			bestSide = side;
		}
	}
	return bestSide;
}

// 0x0041D070
void CEnemyAI::MonitorGroups(u1 offset)
{
	AIDebugPrint("MonitorGroups(AI)\n", 0);
	TSide *side;
	u1 emergency = 0;
	side = GetSide(fSide);
	s1 group = (gGameTicks + offset) % 32U;
	u1 x, y, unitSide;
	u2 unitIndex;
	TObject *unitObject;
	u4 flags;
	bf idle;
	u1 outside;
	u1 count, newGroup;
	TUnit *unit;
	TUnit *patrolUnit, *enemyUnit;
	s4 minX, maxX, minY, maxY;
	s4 row, column;
	u1 behavior;
	u4 i, n;
	if (!group) {
		s4 counts[kMaxAIGroups];
		for (i = 0; i < kMaxAIGroups; i++) counts[i] = 0;
		for (unitObject = side->unitHead; unitObject; unitObject = unitObject->next)
			if (unitObject->unit.aiGroup != kNoAIGroup) counts[unitObject->unit.aiGroup]++;
		for (i = 0; i < kMaxAIGroups; i++) {
			if (!counts[i] && fGroups[i].occupied && i != fReserveGroup && i != fBaseDefenceGroup)
				fGroups[i].occupied = false;
		}
		for (i = 0; i < kMaxAIGroups; i++) {
			if (counts[i] > gAIGroupUnitLimits[fGroups[i].task]) {
				newGroup = FindFirstFreeGroup();
				if (newGroup) {
					CreateSplinterGroup(i, newGroup, GetPercentage(i, 50));
					fGroups[newGroup] = fGroups[i];
					CommenceOperation(newGroup);
				}
			}
		}
	}
	for (i = 0; i < kMaxAIGroups; i++) {
		if (fGroups[i].occupied != 0) {
			/// #BUG The same group is validated on every pass, leaving other occupied groups unchecked here.
			ValidateGroupTarget(group);
			if (fGroups[i].targetIndex != kNoPoolIndex) {
				TSide *targetSide = GetSide(fGroups[i].targetSide);
				if (gDiplomacy[fSide][fGroups[i].targetSide] != eSideDiplomacyHostile) {
					fGroups[i].operationState = 4;
					fGroups[i].targetIndex = kNoPoolIndex;
				} else if (fGroups[i].targetSide != fSide) {
					switch (targetSide->objectArray[fGroups[i].targetIndex].recordKind) {
					case eObjectKindUnit:
						if (targetSide->objectArray[fGroups[i].targetIndex].unit.state == esDestroyed) {
							fGroups[i].operationState = 4;
							fGroups[i].targetIndex = kNoPoolIndex;
						}
						break;
					case eObjectKindBuilding:
						if (targetSide->objectArray[fGroups[i].targetIndex].building.state == eBuildingStateDestroyed) {
							fGroups[i].operationState = 4;
							fGroups[i].targetIndex = kNoPoolIndex;
						}
						break;
					default:
						fGroups[i].targetIndex = kNoPoolIndex;
						break;
					}
				}
			}
		}
	}
	if (!group) return;
	if (fGoBerserk == 1 && group == fReserveGroup) {
		fGroups[group].task = eAIGroupTaskRampaging;
		fGroups[group].retargetAttemptsRemaining = GetAIGroupRetargetBudget();
		fGroups[group].operationState = 4;
		fGroups[group].targetIndex = kNoPoolIndex;
		fGroups[group].operationAge = 0;
		GetAveragePositionOfGroup(group, x, y);
		fGroups[group].targetX = x;
		fGroups[group].targetY = y;
		fGroups[group].occupied = true;
	}
	if (!fGroups[group].currentStrength && group != fReserveGroup && fGroups[group].occupied && group != fBaseDefenceGroup) {
		fGroups[group].occupied = false;
		return;
	}
	fGroups[group].operationAge++;
	fGroups[group].currentStrength = GetGroupStrength(group, fGroups[group].task);
	s1 task = fGroups[group].task;
	switch (task) {
	case eAIGroupTaskSaboteur:
		{
			unit = NULL;
			unitObject = side->unitHead;
			while (unitObject != NULL) {
				if (unitObject->unit.aiGroup == group) {
					unit = &unitObject->unit;
					unitObject = NULL;
				} else {
					unitObject = unitObject->next;
				}
			}
			bf enemy;
			if (unit != NULL) {
				s4 targetX, targetY;
				u1 targetSide;
				u2 index;
				enemy = FindEnemyUnitInRange(unit->x / kPositionOnePixel, unit->y / kPositionOnePixel, fSide, 192,
					&targetX, &targetY, &targetSide, &index, 9, -1, false, false, true);
			} else {
				enemy = false;
			}
			if (unit != NULL && (unit->activityAge < 10 || GetSquaredTileDistanceFromUnit(unit, fGroups[group].targetX, fGroups[group].targetY) < 64 || enemy != 0) &&
				unit->behaviorData == 160 && !(unit->flags & UFLAGS_CANCONCEAL)) unit->flags |= UFLAGS_CANCONCEAL;
		}
	case eAIGroupTaskAttackBuilding:
	case eAIGroupTaskAttackBuildingAlternate:
		{
			if (fGroups[group].operationAge > kAIGroupActionDelay && DoStopStartStuff(group, 8, true)) {
#line 2211 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
				if ((Random(__FILE__, __LINE__) & 63) && task == eAIGroupTaskAttackBuilding) {
#line 1171 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
					fGroups[group].retargetAttemptsRemaining = GetAIGroupRetargetBudget();
					fGroups[group].task = eAIGroupTaskRampaging;
					fGroups[group].operationState = 4;
					fGroups[group].targetIndex = kNoPoolIndex;
					fGroups[group].operationAge = 0;
					GetAveragePositionOfGroup(group, x, y);
					fGroups[group].targetX = x;
					fGroups[group].targetY = y;
				}
			}
			if (!MoraleCheck(group)) ReturnToBase(group);
			unitObject = side->unitHead;
			u1 state = fGroups[group].operationState;
			if (state == 7) {
				if (GroupStable(group, 0, 0) && fGroups[group].operationAge > kAIGroupActionDelay) {
#line 2246 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
					if (Random(__FILE__, __LINE__) % 100 > fAttackSideRetentionThreshold) {
#line 1189 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
						GetAveragePositionOfGroup(group, x, y);
						AttackBestBuilding(group, GetBestSideToAttack(), x, y);
						fGroups[group].operationAge = 0;
						fGroups[group].operationState = 8;
						GetEnemyBaseWaypoint(group, &x, &y, fGroups[group].targetX, fGroups[group].targetY);
						SendGroupToPoint(x, y, group);
						return;
					}
					GetAveragePositionOfGroup(group, x, y);
					AttackBestBuilding(group, fGroups[group].targetSide, x, y);
					return;
				}
			} else if (state == 8) {
				if (GroupStable(group, 0, 0) && fGroups[group].operationAge > kAIGroupActionDelay) {
					GetAveragePositionOfGroup(group, x, y);
					AttackBestBuilding(group, fGroups[group].targetSide, x, y);
					return;
				}
			} else if (state == 4) {
				bf groupIdle = true;
				if (RecentlyInAction(group)) {
					groupIdle = false;
					/// #BUG The group is still in state 4, so it can never switch from 2 to 3 here.
					if (fGroups[group].operationState == 2) fGroups[group].operationState = 3;
				}
				if (groupIdle == 0 || !GroupExists(group)) {
					fGroups[group].idleCount = 0;
					return;
				}
				if (fGroups[group].flags & AIGROUPFLAGS_RESUMEDEFENCEAREA) {
					fGroups[group].flags &= ~AIGROUPFLAGS_RESUMEDEFENCEAREA;
					if (GetDefendGroupId(fGroups[group].defenceAreaIndex) == -1) {
						fGroups[group].task = eAIGroupTaskDefendArea;
					} else {
						ReturnToBase(group);
						return;
					}
				}
				if (++fGroups[group].idleCount > 2) {
					GetAveragePositionOfGroup(group, x, y);
					AttackBestBuilding(group, fGroups[group].targetSide, x, y);
				}
			}
			return;
		}
	case eAIGroupTaskAttackUnit:
		if (fGroups[group].operationAge > kAIGroupActionDelay) DoStopStartStuff(group, 8, true);
		if (!MoraleCheck(group)) ReturnToBase(group);
		unitObject = side->unitHead;
		if (fGroups[group].operationState == 4) {
			idle = true;
			if (RecentlyInAction(group)) {
				idle = false;
				/// #BUG The group is still in state 4, so it can never switch from 2 to 3 here.
				if (fGroups[group].operationState == 2) fGroups[group].operationState = 3;
			}
			if (idle && GroupExists(group)) {
				if (++fGroups[group].idleCount > 2) {
					GetAveragePositionOfGroup(group, x, y);
					AttackBestUnit(group, fGroups[group].targetSide, x, y);
				}
			} else {
				fGroups[group].idleCount = 0;
			}
		}
		return;
	case eAIGroupTaskRampaging:
		if (!fGroups[group].retargetAttemptsRemaining) ReturnToBase(group);
		if (fGroups[group].operationAge > kAIGroupActionDelay) DoStopStartStuff(group, 8, true);
		if (fGroups[group].operationState == 4 && GetNearestHostileThing(group, fGroups[group].targetX, fGroups[group].targetY, fGroups[group].targetIndex, fGroups[group].targetSide)) {
			ClearUnits();
			SelectedGroup(group, false);
			if (fGroups[group].retargetAttemptsRemaining > 0) fGroups[group].retargetAttemptsRemaining--;
			switch (GetSide(fGroups[group].targetSide)->objectArray[fGroups[group].targetIndex].recordKind) {
			case eObjectKindUnit:
				fGroups[group].operationState = 2;
				GenerateUnitAttackUnitOrder(fSide, fGroups[group].targetSide, fGroups[group].targetIndex);
				break;
			case eObjectKindBuilding:
				fGroups[group].operationState = 2;
				GenerateUnitAttackBuildingOrder(fSide, fGroups[group].targetSide, fGroups[group].targetIndex);
				break;
			default:
				fGroups[group].targetIndex = kNoPoolIndex;
				break;
			}
		}
		return;
	case eAIGroupTaskReturning:
		{
			if (fGroups[group].operationAge > kAIGroupActionDelay) DoStopStartStuff(group, 8, true);
			for (unitObject = side->unitHead; unitObject; unitObject = unitObject->next) {
				unit = &unitObject->unit;
				if (unit->aiGroup == group && unit->blockFromX >= side->baseAreaMinX && unit->blockFromX <= side->baseAreaMaxX &&
					unit->blockFromY >= side->baseAreaMinY && unit->blockFromY <= side->baseAreaMaxY) unit->aiGroup = kNoAIGroup;
			}
			return;
		}
	case eAIGroupTaskProtect:
	case eAIGroupTaskDefend:
		if (!MoraleCheck(group)) ReturnToBase(group);
		DoStopStartStuff(group, 8, true);
		if (fGroups[group].operationState != 5) {
			if (!fGroups[group].operationState) {
				if (!GroupStable(group, 0, 0)) fGroups[group].operationState = 1;
			} else if (GroupNearTarget(group, 16)) {
				fGroups[group].operationState = 4;
				fGroups[group].operationAge = 0;
				fGroups[group].task = eAIGroupTaskRampaging;
				fGroups[group].retargetAttemptsRemaining = GetAIGroupRetargetBudget();
				fGroups[group].targetIndex = kNoPoolIndex;
				GetAveragePositionOfGroup(group, x, y);
				fGroups[group].targetX = x;
				fGroups[group].targetY = y;
			}
		}
		return;
	case eAIGroupTaskGuardBuilding:
		ClearUnits();
		if (fGroups[group].operationAge > kAIGroupActionDelay) DoStopStartStuff(group, 8, true);
		if (!MoraleCheck(group)) ReturnToBase(group);
		if (fGroups[group].operationState == 4) {
			idle = true;
			if (RecentlyInAction(group)) {
				idle = false;
				/// #BUG The group is still in state 4, so it can never switch from 2 to 3 here.
				if (fGroups[group].operationState == 2) fGroups[group].operationState = 3;
			}
			if (idle && GroupExists(group)) {
				if (++fGroups[group].idleCount > 2) {
					unitObject = 0;
					if (GetUnitInBase(fGroups[group].targetSide, &unitObject)) {
						fGroups[group].targetIndex = unitObject->index;
						SelectedGroup(group, true);
						/// #BUG The low byte of the target index becomes the side, so the order can attack the wrong side.
						GenerateUnitAttackUnitOrder(fSide, fGroups[group].targetIndex, unitObject->index);
					} else {
						ReturnToBase(group);
					}
				}
			} else {
				fGroups[group].idleCount = 0;
			}
		}
		return;
	case eAIGroupTaskDefendArea:
		{
			if (!fDefendAreaEnabled) return;
			DoStopStartStuff(group, 8, true);
#line 2635 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
			if (!RecentlyInAction(group) && !(Random(__FILE__, __LINE__) & 1) && (fDefenceAreas[fGroups[group].defenceAreaIndex].maxY - fDefenceAreas[fGroups[group].defenceAreaIndex].minY)) {
#line 1341 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
				s4 tileX, tileY;
				u4 tileFlags;
				for (unitObject = side->unitHead; unitObject; unitObject = unitObject->next) {
					patrolUnit = &unitObject->unit;
					outside = (patrolUnit->blockFromX <= side->baseAreaMaxX && patrolUnit->blockFromX >= side->baseAreaMinX &&
						patrolUnit->blockFromY <= side->baseAreaMaxY && patrolUnit->blockFromY >= side->baseAreaMinY &&
						(gGameMap.map[patrolUnit->blockFromX + gCellRows[patrolUnit->blockFromY]].flags & CFLAGS_SAND) == 0)
						? 0 : 1;
					if (patrolUnit->aiGroup == group) { /// #BUG An empty coordinate range divides by zero during patrol selection.
						if (patrolUnit->state == esWaiting || patrolUnit->state == esGuarding) {
#line 2647 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
							if (!(Random(__FILE__, __LINE__) & 127) || patrolUnit->blockFromAge > 200 || outside != 0) {
#line 1354 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
#line 2656 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
								tileX = fDefenceAreas[fGroups[group].defenceAreaIndex].minX + Random(__FILE__, __LINE__) % (fDefenceAreas[fGroups[group].defenceAreaIndex].maxX - fDefenceAreas[fGroups[group].defenceAreaIndex].minX);
								tileY = fDefenceAreas[fGroups[group].defenceAreaIndex].minY + Random(__FILE__, __LINE__) % (fDefenceAreas[fGroups[group].defenceAreaIndex].maxY - fDefenceAreas[fGroups[group].defenceAreaIndex].minY);
#line 1358 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
								tileFlags = gGameMap.map[tileX + gCellRows[tileY]].flags;
								/// #BUG With exclusion enabled only tiles below and to one side pass. No code here enables the check.
								if ((tileFlags & (CFLAGS_SAND | CFLAGS_DEPLOYOCCUPIEDMASK)) == 0) {
									if ((tileFlags & CFLAGS_DRIVEABLE) != 0 && (!fPlacementExclusionEnabled ||
										(tileX < fPlacementExclusionMinX || tileX > fPlacementExclusionMaxX || tileY < fPlacementExclusionMinY) &&
										tileY > fPlacementExclusionMaxY)) {
										ClearUnits();
										if (patrolUnit->state != esDestroyed) patrolUnit->selectedGroup = true;
										GenerateUnitMoveOrder(fSide, tileX, tileY);
									}
								}
							}
						}
					}
				}
			} else {
				TBuilding *building, *target;
				u1 targetSide;
				u2 index;
				minX = max(0, fDefenceAreas[fGroups[group].defenceAreaIndex].minX - 4);
				maxX = min(gGameMap.width - 1, fDefenceAreas[fGroups[group].defenceAreaIndex].maxX + 4);
				minY = max(0, fDefenceAreas[fGroups[group].defenceAreaIndex].minY - 4);
				maxY = min(gGameMap.height - 1, fDefenceAreas[fGroups[group].defenceAreaIndex].maxY + 4);
				for (i = 0; i < 4; i++) {
					row = minY + (gGameTicks / 32U + i) % (maxY - minY);
					row = min(maxY, row);
					row = max(minY, row);
					/// #BUG Restarting at minY on each pass prevents the search from rotating through the rows.
					for (row = minY; row < maxY; row++) {
						for (column = minX; column < maxX; column++) {
							flags = gGameMap.map[column + gCellRows[row]].flags;
							if (gDiplomacy[fSide][flags & kMapCellSideMask] == eSideDiplomacyHostile) {
								if (flags & CFLAGS_ARRIVALBLOCKEDMASK) {
									enemyUnit = GetUnitOnTile(column * kMapTilePixels, row * kMapTilePixels, &unitSide, &unitIndex, false);
									if (enemyUnit != NULL && (enemyUnit->flags & UFLAGS_STEALTH) == 0) {
										emergency = 1;
										behavior = gUnitTemplateAttributes[enemyUnit->type].behavior;
										if (behavior == eUnitBehaviorSaboteur) {
											count = 6;
										} else if (behavior == eUnitBehaviorEngineer) {
											count = 4;
										} else if (behavior == eUnitBehaviorDeviator) {
											count = 6;
										} else {
											count = 2;
										}
										for (n = 0; n < count; n++) {
											if (SendNearestUnit(group, column, row, 0) && fBaseDefenceEnabled &&
												fGroups[group].defenceAreaIndex == fBaseDefenceAreaIndex && !(gGameTicks & 15)) fBuildingAttackCountdown++;
										}
									}
								} else if (flags & CFLAGS_HASBUILDING) {
									if (GetBuildingOnTile(column, row, &building, &targetSide, &index)) {
										target = &GetSide(targetSide)->objectArray[index].building;
										if (target != NULL && (target->flags & BFLAGS_SCENERY) == 0 && gBuildingTemplateAttributes[target->type].behavior != eBuildingBehaviorWall) {
											SendSomeUnitsToAttackBuilding(group, column, row, index, targetSide, kAIBuildingAttackThreshold);
											return;
										}
									}
								}
							}
						}
					}
				}
			}
			if (fBaseDefenceEnabled && fGroups[group].defenceAreaIndex == fBaseDefenceAreaIndex) {
				if (emergency)
					fEmergency = true;
				else
					fEmergency = false;
			}
			if (fBaseDefenceEnabled) {
				if (fGroups[group].defenceAreaIndex == fBaseDefenceAreaIndex && !((gGameTicks >> 5) & 7)) {
					if (fBaseDefenceGroup == kNoAIGroup) fBaseDefenceGroup = group;
					fDefenceAreas[fGroups[group].defenceAreaIndex].minY = side->baseAreaMinY;
					fDefenceAreas[fGroups[group].defenceAreaIndex].maxY = side->baseAreaMaxY;
					fDefenceAreas[fGroups[group].defenceAreaIndex].minX = side->baseAreaMinX;
					fDefenceAreas[fGroups[group].defenceAreaIndex].maxX = side->baseAreaMaxX;
					if (!side->buildingHead) {
						fDefenceAreas[fGroups[group].defenceAreaIndex].strength = 0;
					} else {
						s4 size = (fDefenceAreas[fGroups[group].defenceAreaIndex].maxY - fDefenceAreas[fGroups[group].defenceAreaIndex].minY) *
							(fDefenceAreas[fGroups[group].defenceAreaIndex].maxX - fDefenceAreas[fGroups[group].defenceAreaIndex].minX);
						fDefenceAreas[fGroups[group].defenceAreaIndex].strength = (u4)fGuardGroupStrengthScale * sqrt(size);
					}
				}
			}
			return;
		}
	case eAIGroupTaskRepair:
		if (GroupAtFullHealth(group)) ReturnToBase(group);
		return;
	default:
		DoStopStartStuff(group, 8, false);
		return;
	}
}

// 0x0041E180
bf CEnemyAI::GetBestBasePosition(u1 &x, u1 &y)
{
	AIDebugPrint("GetBestBasePosition(AI)\n", 0);
	TSide *side = GetSide(fSide);
	side->FindBestBasePosition(&x, &y);
	if (x == 0 && y == 0 && fFallbackBaseX != -1) {
		x = fFallbackBaseX;
		y = fFallbackBaseY;
	} else if (fFallbackBaseX == -1) {
		fFallbackBaseX = x;
		fFallbackBaseY = y;
	}
	if (x >= gGameMap.width - 1) x = gGameMap.width - 1;
	if (y >= gGameMap.height - 1) y = gGameMap.height - 1;
	return true;
}

// 0x0041E220
bf CEnemyAI::GroupStable(u1 group, s4 unusedX, s4 unusedY)
{
	AIDebugPrint("GroupStable(AI)\n", 0);
	TSide *side = GetSide(fSide);
	TObject *unitObject = side->unitHead;
	bf stable = true;
	while (unitObject) {
		if (unitObject->unit.aiGroup == group && unitObject->unit.blockFromAge < 10) stable = false;
		unitObject = unitObject->next;
	}
	return stable;
}

// 0x0041E270
bf CEnemyAI::RecentlyInAction(u1 group)
{
	AIDebugPrint("RecentlyInAction(AI)\n", 0);
	TSide *side = GetSide(fSide);
	bf recent = false;
	bf inAction = false;
	for (TObject *unitObject = side->unitHead; unitObject; unitObject = unitObject->next)
		if (unitObject->unit.aiGroup == group && UnitRecentlyInAction(&unitObject->unit)) recent = true;
	if (inAction) return true;
	return recent;
}

// 0x0041E2C0
bf CEnemyAI::UnitRecentlyInAction(TUnit *unit)
{
	AIDebugPrint("UnitRecentlyInAction(AI)\n", 0);
	if (unit->state == esDestroyed) return false;
	if (unit->activityAge < kAIRecentActivityAge || unit->firingAge < gUnitTemplateAttributes[unit->type].rateOfFire / 16 * 3) return true;
	return false;
}

// 0x0041E310
bf CEnemyAI::UnitRecentlyHit(TUnit *unit)
{
	AIDebugPrint("UnitRecentlyHit(AI)\n", 0);
	if (unit->state == esDestroyed) return false;
	if (unit->activityAge < kAIRecentActivityAge) return true;
	return false;
}

// 0x0041E340
void CEnemyAI::ReturnToBase(u1 group)
{
	AIDebugPrint("ReturnToBase(AI)\n", 0);
	u1 x, y;

	GetBestBasePosition(x, y);
	fGroups[group].targetX = x;
	fGroups[group].targetY = y;
	fGroups[group].task = eAIGroupTaskReturning;
	fGroups[group].operationState = 1;
	fGroups[group].targetIndex = kNoPoolIndex;
	ClearUnits();
	SelectedGroup(group, false);
	CommenceOperation(group);
}

// 0x0041E3C0
void CEnemyAI::SendGroupToPoint(u1 x, u1 y, u1 group)
{
	AIDebugPrint("SendGroupToPoint(AI)\n", 0);
	ClearUnits();
	SelectedGroup(group, true);
	fGroups[group].targetX = x;
	fGroups[group].targetY = y;
	GenerateUnitMoveOrder(fSide, x, y);
}

// 0x0041E420
bf CEnemyAI::MoraleCheck(u1 group)
{
	AIDebugPrint("MoraleCheck(AI)\n", 0);
	s4 initial = fGroups[group].initialStrength;
	s4 current = fGroups[group].currentStrength;
	if (initial - current <= ((fMorale[fGroups[group].task] + fMoraleModifier) * initial) / 100) return true;
	return false;
}

// 0x0041E490
void CEnemyAI::SetGroupToGuard(u1 group)
{
	AIDebugPrint("SetGroupToGuard(AI)\n", 0);
	for (TObject *unitObject = GetSide(fSide)->unitHead; unitObject; unitObject = unitObject->next)
		if (unitObject->unit.aiGroup == group) SetUnitToGuard(&unitObject->unit);
}

#ifdef PSX
// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x80023F94
void CEnemyAI::GuardGroup(u1 group)
{
	u1 count = 0;
	TObject *unitObject = GetSide(fSide)->unitHead;
	ClearUnits();
	for (; unitObject; unitObject = unitObject->next) {
		if (unitObject->unit.aiGroup == group && unitObject->unit.state != esDestroyed) {
			unitObject->unit.selectedGroup = true;
			count++;
		}
	}
	if (count) GenerateUnitGuardOrder(fSide);
}
#endif

// 0x0041E4E0
bf CEnemyAI::GroupNearTarget(u1 group, s4 distance)
{
	AIDebugPrint("GroupNearTarget(AI)\n", 0);
	if (GroupStable(group, 0, 0)) return true;
	TObject *unitObject = GetSide(fSide)->unitHead;
	distance *= distance;
	bf allNear = true;
	TUnit *unit;
	if (unitObject != NULL) {
		do {
			unit = &unitObject->unit;
			if (unit->aiGroup == group) {
				u4 x = POSITION_TO_TILE(unit->x), y = POSITION_TO_TILE(unit->y);
				s4 targetX = fGroups[group].targetX, targetY = fGroups[group].targetY;
				if ((x - targetX) * (x - targetX) + (y - targetY) * (y - targetY) > distance) allNear = false;
			}
			unitObject = unitObject->next;
		} while (unitObject != NULL);
	}
	if (allNear == true) return true;
	return allNear;
}

// 0x0041E5D0
s4 CEnemyAI::GetPercentage(u1 group, u1 percentage)
{
	AIDebugPrint("GetPercentage(AI)\n", 0);
	if (fUseMaxBaseStrength) return fMaxBaseStrength * percentage / 100;
	return fGroups[group].currentStrength * percentage / 100;
}

// 0x0041E650
void CEnemyAI::DoRepairUnits(s4 unused, u1 reserveGroup, u1 baseGroup)
{
	AIDebugPrint("DoRepairUnits(AI)\n", 0);
	u1 repairGroup = 0;
	if (++fUnitRepairTickCount >= fUnitRepairTicks) {
		fUnitRepairTickCount = 0;
		for (u1 group = 0; group < kMaxAIGroups; group++)
			if (fGroups[group].occupied && fGroups[group].task == eAIGroupTaskRepair) return;
		TSide *side = GetSide(fSide);
		u4 remainingCash = side->GetRealMoney();
		u1 repairCount = 0;
		for (TObject *unitObject = side->unitHead; unitObject; unitObject = unitObject->next) {
			TUnit *unit = &unitObject->unit;
			if ((unit->aiGroup == reserveGroup || unit->aiGroup == baseGroup) && unit->activityAge > kAIRecentActivityAge
				&& unit->firingAge > 12) {
				bf damaged = false;
				if ((s4)unit->health < (s4)(gUnitTemplateAttributes[unit->type].hitPoints * fUnitRepairThreshold[unit->type])) damaged = true;
				if (damaged && (unit->state == esWaiting || (fRepairGuardingUnits && unit->state == esGuarding)) && repairCount < fMaxRepairUnits
					&& !gUnitTemplateAttributes[unit->type].isInfantry && (repairGroup = FindFirstFreeGroup()) != 0) {
					u4 cost = GetUnitCost(unit->type, fSide) / gUnitTemplateAttributes[unit->type].hitPoints / 2;
					if (CanSpendCash(eAICashReserveRepairUnits, cost)) {
						unit->aiGroup = repairGroup;
						repairCount++;
						remainingCash -= cost;
					}
				}
			}
		}
		if (repairCount && repairGroup) {
			fGroups[repairGroup].occupied = true;
			fGroups[repairGroup].task = eAIGroupTaskRepair;
			fGroups[repairGroup].currentStrength = GetGroupStrength(repairGroup, eAIGroupTaskRepair);
			fGroups[repairGroup].targetIndex = kNoPoolIndex;
			ClearUnits();
			SelectedGroup(repairGroup, true);
			GenerateUnitRepairOrder(fSide, kNoPoolIndex);
		}
	}
}

// 0x0041E860
bf CEnemyAI::GroupAtFullHealth(u1 group)
{
	AIDebugPrint("GroupAtFullHealth(AI)\n", 0);
	bf fullHealth = true;
	for (TObject *unitObject = GetSide(fSide)->unitHead; unitObject; unitObject = unitObject->next)
		if (unitObject->unit.aiGroup == group && unitObject->unit.health != gUnitTemplateAttributes[unitObject->unit.type].hitPoints) fullHealth = false;
	if (fullHealth) return fullHealth;
	return false;
}

// 0x0041E8C0
bf CEnemyAI::CanSpendCash(u1 job, u4 amount)
{
	AIDebugPrint("CanSpendCash(AI)\n", 0);
	TSide *side = GetSide(fSide);
	u4 available = max(side->GetRealMoney() - fCashStash[job], 0);
	if (available > amount)
		return true;
	return false;
}

// 0x0041E920
void CEnemyAI::GetInitialBuildingPositions(void)
{
	AIDebugPrint("GetInitialBuildingPositions(AI)\n", 0);
	if (fPractice) return;
	TSide *side = GetSide(fSide);
	TObject *buildingObject = side->buildingHead;
	for (u4 i = 0; i < kMaxAllowableBuildingTypes; i++) fMaxBuildings[i] = 0;
	fInitialBuildingCount = 0;
	TBuilding *building;
	while (buildingObject) {
		building = &buildingObject->building;
		if (gBuildingTemplateAttributes[building->type].behavior != eBuildingBehaviorWall) {
			fInitialBuildingPositions[fInitialBuildingCount].type = building->type;
			fInitialBuildingPositions[fInitialBuildingCount].x = (u1)POSITION_TO_TILE(building->x);
			fInitialBuildingPositions[fInitialBuildingCount].y = (u1)(POSITION_TO_TILE(building->y) -
				(gBuildingTemplateAttributes[building->type].artHeight >> kMapTilePixelShift));
			fInitialBuildingPositions[fInitialBuildingCount].index = buildingObject->index;
			fInitialBuildingPositions[fInitialBuildingCount].present = true;
			fMaxBuildings[gBuildingTemplateAttributes[building->type].logicalGroup]++;
			if (++fInitialBuildingCount >= ARRAY_SIZE(fInitialBuildingPositions))
				DebugFatal("AI.CPP", "Too many initial buildings for %s", gMissionSideNames[fSide]);
		}
		buildingObject = buildingObject->next;
	}
}

// 0x0041EAB0
void CEnemyAI::MonitorBuildings(void)
{
	AIDebugPrint("MonitorBuildings(AI)\n", 0);
	if ((gGameTicks & 7) != fSide) return;
	TSide *side = GetSide(fSide);
	TObject *buildingObject;
	for (buildingObject = side->buildingHead; buildingObject; buildingObject = buildingObject->next) {
		if ((buildingObject->building.flags & BFLAGS_AISELLPENDING) && !(buildingObject->building.flags & BFLAGS_AISELLREQUESTED)) {
			buildingObject->building.flags &= ~BFLAGS_AISELLPENDING;
			ModelBuildingSell(fSide, buildingObject->index);
			buildingObject->building.flags |= BFLAGS_AISELLREQUESTED;
		}
	}
	for (u1 index = 0; index < fInitialBuildingCount; index++) {
		buildingObject = &side->objectArray[fInitialBuildingPositions[index].index];
		if (buildingObject->building.state == eBuildingStateDestroyed) {
			if (fInitialBuildingPositions[index].present) {
				fInitialBuildingPositions[index].present = false;
				fInitialBuildingPositions[index].unknown0004 = 0;
				fInitialBuildingPositions[index].rebuildDelay = fBuildingRebuildDelay[fInitialBuildingPositions[index].type];
			}
		}
	}
}

// 0x0041EBC0
void CEnemyAI::RebuildBuildings(void)
{
	AIDebugPrint("RebuildBuildings(AI)\n", 0);
	if ((gGameTicks + fSide) & 15) return;
	ch lowerText[200];
	ch checkText[200];
	ch rightText[200];
	wsprintfA(checkText, "Side %d doing building check ...\n", fSide);
	AIDebugPrint(checkText, 0);
	TSide *side = GetSide(fSide);
	if (!side->buildingIconCount) return;
	u1 concreteType = side->buildingIcons[0];
	if (side->GetRealMoney() > (u4)fCashStash[eAICashReserveBuildBuildings]) fBuildingCashOverride = false;
	if (fConcrete) {
		ch text[200];
		KickUnitsOutofArea(fPlacementExclusionMinX, fPlacementExclusionMinY, fPlacementExclusionMaxX, fPlacementExclusionMaxY, 0);
		wsprintfA(text, "Side %d is building (%d - %d)...\n", fSide, side->fBuildingBuildJob.itemType, fBuildingPickWaitCount);
		AIDebugPrint(text, 0);
		if (!ClearConcrete()) {
			if (side->fBuildingBuildJob.itemType != -1 && side->fBuildingBuildJob.progress == kBuildProgressComplete && !side->fBuildingBuildJob.specialOrderPending) PlaceBuilding();
			if (fBuildingPickPending && side->fBuildingBuildJob.itemType == -1) PickBuilding();
		}
	} else {
		ch text[200];
		fBuildingPickPending = false;
		u1 group = GetBestBuildingToBuild();
		if (group == kNoBuildIconIndex) return;
		u1 type = side->MyVersionOfBuilding(group, false);
		u1 x, y;
		bf found;
		if (fPractice) found = FindRandomBuildingPosition(x, y, type, 8);
		else found = FindNewPositonForBuilding(&x, &y, type, 8);
		if (found && side->fBuildingBuildJob.itemType == -1) {
			fBuildingPlacementX = x;
			fBuildingPlacementY = y;
			fBuildingPlacementType = type;
			fConcrete = true;
			fBuildingPlacementAttempts = 0;
			GenerateBuildBuildingPickOrder(fSide, concreteType);
			fConcretePlacementMask = AICONCRETEFLAGS_TOPLEFT;
			wsprintfA(text, "AI Side %d setting to TL\n", fSide);
			AIDebugPrint(text, 0);
			fPlacementExclusionMinX = x;
			fPlacementExclusionMaxX = x + 2;
			fPlacementExclusionMinY = y;
			fPlacementExclusionMaxY = y + 2;
			if (gBuildingTemplateAttributes[type].artWidth > 64) {
				fConcretePlacementMask |= AICONCRETEFLAGS_TOPRIGHT;
				wsprintfA(lowerText, "AI Side %d |ing with TR\n", fSide);
				AIDebugPrint(lowerText, 0);
				fPlacementExclusionMaxX += 2;
			}
			if (gBuildingTemplateAttributes[type].artHeight > 64) {
				fPlacementExclusionMaxY += 2;
				fConcretePlacementMask |= AICONCRETEFLAGS_BOTTOMLEFT;
				wsprintfA(lowerText, "AI Side %d |ing with BL\n", fSide);
				AIDebugPrint(lowerText, 0);
				if (gBuildingTemplateAttributes[type].artWidth > 64) {
					wsprintfA(rightText, "AI Side %d |ing with BR\n", fSide);
					AIDebugPrint(rightText, 0);
					fConcretePlacementMask |= AICONCRETEFLAGS_BOTTOMRIGHT;
				}
			}
		}
	}
}

// 0x0041EF30
void CEnemyAI::PlaceBuilding(void)
{
	TSide *side = GetSide(fSide);
	u1 concreteType = side->buildingIcons[0];
	u1 x, y;
	ch text[200];
	ch status[200];
	if (fConcretePlacementMask) {
		wsprintfA(status, "Side %d CanPlace %d ConcreteAlready %d NoFriendlyUnits %d\n", fSide,
			CanAIPlaceConcrete(concreteType, fBuildingPlacementX, fBuildingPlacementY),
			ConcreteAlready(fBuildingPlacementX, fBuildingPlacementY),
			NoFriendlyUnits(concreteType, fBuildingPlacementX, fBuildingPlacementY));
		AIDebugPrint(status, 0);
		if ((fConcretePlacementMask & AICONCRETEFLAGS_TOPLEFT) &&
			(CanAIPlaceConcrete(concreteType, fBuildingPlacementX, fBuildingPlacementY) || ConcreteAlready(fBuildingPlacementX, fBuildingPlacementY)) &&
			NoFriendlyUnits(concreteType, fBuildingPlacementX, fBuildingPlacementY)) {
			if (!ConcreteAlready(fBuildingPlacementX, fBuildingPlacementY) && !side->fBuildingBuildJob.specialOrderPending) {
				GenerateBuildPlaceBuildingOrder(fSide, concreteType, fBuildingPlacementX, fBuildingPlacementY);
				side->fBuildingBuildJob.specialOrderPending = true;
			}
			wsprintfA(text, "AI Side %d &ing with TL\n", fSide);
			AIDebugPrint(text, 0);
			fConcretePlacementMask &= ~AICONCRETEFLAGS_TOPLEFT;
			fBuildingPickPending = true;
		}
		else if ((fConcretePlacementMask & AICONCRETEFLAGS_TOPRIGHT) &&
			(CanAIPlaceConcrete(concreteType, fBuildingPlacementX + 2, fBuildingPlacementY) || ConcreteAlready(fBuildingPlacementX + 2, fBuildingPlacementY)) &&
			NoFriendlyUnits(concreteType, fBuildingPlacementX + 2, fBuildingPlacementY)) {
			if (!ConcreteAlready(fBuildingPlacementX + 2, fBuildingPlacementY) && !side->fBuildingBuildJob.specialOrderPending) {
				GenerateBuildPlaceBuildingOrder(fSide, concreteType, fBuildingPlacementX + 2, fBuildingPlacementY);
				side->fBuildingBuildJob.specialOrderPending = true;
			}
			wsprintfA(text, "AI Side %d &ing with TR\n", fSide);
			AIDebugPrint(text, 0);
			fConcretePlacementMask &= ~AICONCRETEFLAGS_TOPRIGHT;
			fBuildingPickPending = true;
		}
		else if ((fConcretePlacementMask & AICONCRETEFLAGS_BOTTOMLEFT) &&
			(CanAIPlaceConcrete(concreteType, fBuildingPlacementX, fBuildingPlacementY + 2) || ConcreteAlready(fBuildingPlacementX, fBuildingPlacementY + 2)) &&
			NoFriendlyUnits(concreteType, fBuildingPlacementX, fBuildingPlacementY + 2)) {
			if (!ConcreteAlready(fBuildingPlacementX, fBuildingPlacementY + 2) && !side->fBuildingBuildJob.specialOrderPending) {
				GenerateBuildPlaceBuildingOrder(fSide, concreteType, fBuildingPlacementX, fBuildingPlacementY + 2);
				side->fBuildingBuildJob.specialOrderPending = true;
			}
			wsprintfA(text, "AI Side %d &ing with BL\n", fSide);
			AIDebugPrint(text, 0);
			fConcretePlacementMask &= ~AICONCRETEFLAGS_BOTTOMLEFT;
			fBuildingPickPending = true;
		}
		else if ((fConcretePlacementMask & AICONCRETEFLAGS_BOTTOMRIGHT) &&
			(CanAIPlaceConcrete(concreteType, fBuildingPlacementX + 2, fBuildingPlacementY + 2) || ConcreteAlready(fBuildingPlacementX + 2, fBuildingPlacementY + 2)) &&
			NoFriendlyUnits(concreteType, fBuildingPlacementX + 2, fBuildingPlacementY + 2)) {
			if (!ConcreteAlready(fBuildingPlacementX + 2, fBuildingPlacementY + 2) && !side->fBuildingBuildJob.specialOrderPending) {
				GenerateBuildPlaceBuildingOrder(fSide, concreteType, fBuildingPlacementX + 2, fBuildingPlacementY + 2);
				side->fBuildingBuildJob.specialOrderPending = true;
			}
			wsprintfA(text, "AI Side %d &ing with BR\n", fSide);
			AIDebugPrint(text, 0);
			fConcretePlacementMask &= ~AICONCRETEFLAGS_BOTTOMRIGHT;
			fBuildingPickPending = true;
		}
		if (side->fBuildingBuildJob.specialOrderPending) return;
		if ((fConcretePlacementMask & AICONCRETEFLAGS_TOPLEFT) && !CanAIPlaceConcrete(concreteType, fBuildingPlacementX, fBuildingPlacementY)) {
			if (!(fConcretePlacementMask &= ~AICONCRETEFLAGS_TOPLEFT)) GenerateBuildBuildingCancelOrder(fSide, concreteType);
		}
		else if ((fConcretePlacementMask & AICONCRETEFLAGS_TOPRIGHT) && !CanAIPlaceConcrete(concreteType, fBuildingPlacementX + 2, fBuildingPlacementY)) {
			if (!(fConcretePlacementMask &= ~AICONCRETEFLAGS_TOPRIGHT)) GenerateBuildBuildingCancelOrder(fSide, concreteType);
		}
		else if ((fConcretePlacementMask & AICONCRETEFLAGS_BOTTOMLEFT) && !CanAIPlaceConcrete(concreteType, fBuildingPlacementX, fBuildingPlacementY + 2)) {
			if (!(fConcretePlacementMask &= ~AICONCRETEFLAGS_BOTTOMLEFT)) GenerateBuildBuildingCancelOrder(fSide, concreteType);
		}
		else if ((fConcretePlacementMask & AICONCRETEFLAGS_BOTTOMRIGHT) && !CanAIPlaceConcrete(concreteType, fBuildingPlacementX + 2, fBuildingPlacementY + 2)) {
			if (!(fConcretePlacementMask &= ~AICONCRETEFLAGS_BOTTOMRIGHT)) GenerateBuildBuildingCancelOrder(fSide, concreteType);
		}
	} else if (CanAIPlaceBuilding(fBuildingPlacementType, fBuildingPlacementX, fBuildingPlacementY)) {
		if (side->fBuildingBuildJob.itemType == fBuildingPlacementType) {
			if (!side->fBuildingBuildJob.specialOrderPending) {
				GenerateBuildPlaceBuildingOrder(fSide, fBuildingPlacementType, fBuildingPlacementX, fBuildingPlacementY);
				side->fBuildingBuildJob.specialOrderPending = true;
			}
		}
		fConcrete = false;
		GenerateBuildBuildingCancelOrder(fSide, side->fBuildingBuildJob.itemType);
		fConcretePlacementMask = 0;
		fBuildingPickPending = false;
		fPlacementExclusionEnabled = false;
	} else {
		if (++fBuildingPlacementAttempts > 50) {
			if (FindRandomBuildingPosition(x, y, fBuildingPlacementType, 8)) {
				fBuildingPlacementX = x;
				fBuildingPlacementY = y;
			}
		}
	}
}

// 0x0041F560
void CEnemyAI::PickBuilding(void)
{
	u1 concreteType = GetSide(fSide)->buildingIcons[0];
	if (fConcretePlacementMask) GenerateBuildBuildingPickOrder(fSide, concreteType);
	else GenerateBuildBuildingPickOrder(fSide, fBuildingPlacementType);
	fBuildingPickPending = false;
}

// 0x0041F5C0
bf CEnemyAI::ClearConcrete(void)
{
	TSide *side = GetSide(fSide);
	ch text[200];
	if (side->fBuildingBuildJob.itemType == -1) {
		u4 count = ++fBuildingPickWaitCount;
		u4 latency = gGameTicksLatency;
		if (latency <= 1) latency = 1;
		if (count > latency * 10) {
			fConcrete = false;
			wsprintfA(text, "AI Side %d setting fConcrete to 0\n", fSide);
			AIDebugPrint(text, 0);
			GenerateBuildBuildingCancelOrder(fSide, side->fBuildingBuildJob.itemType);
			fConcretePlacementMask = 0;
			fBuildingPickWaitCount = 0;
			return true;
		}
	} else {
		fBuildingPickWaitCount = 0;
	}
	return false;
}

#ifdef PSX
// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x8002543C
void CEnemyAI::GetPositionOfUnitInAction(u1 &x, u1 &y)
{
	AIDebugPrint("GetPositionOfUnitInAction(AI)\n", 0);
	for (TObject *unitObject = GetSide(fSide)->unitHead; unitObject; unitObject = unitObject->next) {
		if (UnitRecentlyInAction(&unitObject->unit)) {
			x = unitObject->unit.x >> kPositionTileShift;
			y = unitObject->unit.y >> kPositionTileShift;
		}
	}
}
#endif

static inline u4 IsUnitOffGround(TUnit *unit)
{
	return unit->flags & (UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED);
}

s4 GetSquaredTileDistanceBetweenUnits(TUnit *first, TUnit *second);
bf IsUnitExcludedFromAITargeting(u1 side, u2 index);
bf IsUnitSandworm(u1 side, u2 index);
bf CanSpecialUnitArrive(u1 type, u1 side);

// 0x0041F670
bf CEnemyAI::DoStopStartStuff(u1 group, u1 interval, bf findTarget)
{
	AIDebugPrint("DoStopStartStuff(AI)\n", 0);
	u2 index;
	u1 side;
	u1 x, y;
	bf retaliated = false;
	TObject *unitObject = GetSide(fSide)->unitHead;
	ClearUnits();
	s4 restartCount = 0;
	TUnit *unit;
	for (; unitObject; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (unit->aiGroup != group) continue;
		if (unit->flags & UFLAGS_ATTACKOBJECTMODE) {
			index = unit->enemyIndex;
			side = unit->enemySide;
			if (index != kNoPoolIndex) {
				TObject *targetObject = &GetSide(side)->objectArray[index];
				if (targetObject->recordKind == eObjectKindUnit) {
					TUnit *target = &targetObject->unit;
					u4 distance = GetSquaredTileDistanceBetweenUnits(unit, target);
					u4 range = gBulletTemplateAttributes[gUnitTemplateAttributes[unit->type].primaryWeapon].range / kMapTilePixels;
					if (gUnitTemplateAttributes[unit->type].secondaryWeapon != kNoWeapon) {
						u4 secondaryRange = gBulletTemplateAttributes[gUnitTemplateAttributes[unit->type].secondaryWeapon].range / kMapTilePixels;
						if (secondaryRange > range) range = secondaryRange;
					}
					if (distance > range * range) {
						/// #BUG Subtracting an unsquared range from squared distance can make the unit abandon its attacker too soon.
						distance -= range;
						if (distance > gMissionVariables.ignoreDistance) {
							unit->damageSourceIndex = kNoPoolIndex;
							unit->damageSourceSide = kNoSideIndex;
							unit->flags &= ~UFLAGS_ATTACKOBJECTMODE;
							if (unit->state != esDestroyed) {
								unit->selectedGroup = true;
								CommenceOperation(group);
								unit->selectedGroup = false;
							}
						}
					}
				}
			} else {
				unit->flags &= ~UFLAGS_ATTACKOBJECTMODE;
			}
		}
		if (!(unit->flags & UFLAGS_ATTACKOBJECTMODE) && UnitRecentlyHit(unit)) {
			if (gDiplomacy[fSide][unit->damageSourceSide] && unit->state != esGuarding && unit->damageSourceIndex != kNoPoolIndex &&
				!(unit->flags & UFLAGS_ATTACKOBJECTMODE)) {
				if (gUnitTemplateAttributes[unitObject->unit.type].primaryWeapon == kNoWeapon) {
					ClearUnits();
					SelectUnit(unitObject->index);
					if (unit->state == esWaiting) {
						x = unitObject->unit.x / kMapTilePixels / kPositionOnePixel;
						y = unitObject->unit.y / kMapTilePixels / kPositionOnePixel;
						GetBestDriveOnTile(fSide, &x, &y);
						GenerateUnitMoveOrder(fSide, x, y);
					}
				} else {
					bf unsuitable = false;
					if (GetSide(unit->damageSourceSide)->objectArray[unit->damageSourceIndex].recordKind == eObjectKindUnit) {
						unsuitable = (GetSide(unit->damageSourceSide)->objectArray[unit->damageSourceIndex].unit.flags & (UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) != 0;
					} else {
						unsuitable = false;
					}
					if (!unsuitable) {
						ClearUnits();
						SelectUnit(unitObject->index);
						AttackObject(unit, unit->damageSourceSide, unit->damageSourceIndex);
						unit->flags |= UFLAGS_ATTACKOBJECTMODE;
					}
				}
				retaliated = true;
			}
			continue;
		}
		if (unit->blockFromAge <= 10 || unit->firingAge <= 10) continue;
		bf acted = false;
		index = unit->enemyIndex;
		if ((unit->flags & UFLAGS_ATTACKOBJECTMODE) && !UnitRecentlyInAction(&unitObject->unit) && unitObject->unit.blockFromAge > 10) {
			restartCount++;
			unit->flags &= ~UFLAGS_ATTACKOBJECTMODE;
			ClearUnits();
			SelectUnit(unitObject->index);
			acted = true;
		/// #BUG With interval 8 the unit searches on seven possible remainders and skips only its own.
#line 4157 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
		} else if (findTarget && Random(__FILE__, __LINE__) % interval !=
#line 2044 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
			unitObject->index % interval) {
			index = kNoPoolIndex;
			side = kNoSideIndex;
			FindMostAppropriateTarget(unit, index, side);
			if (index != kNoPoolIndex) {
				bf unsuitable = false;
				if (GetSide(side)->objectArray[index].recordKind == eObjectKindUnit &&
					(GetSide(side)->objectArray[index].unit.flags & (UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) != 0) {
					unsuitable = true;
				}
				if (!unsuitable) {
					ClearUnits();
					SelectUnit(unitObject->index);
					AttackObject(unit, side, index);
					unit->flags |= UFLAGS_ATTACKOBJECTMODE;
					acted = true;
				}
			}
		}
		if (index == kNoPoolIndex && (((u4)gGameTicks >> 5) & 7) == (unitObject->index & 7)) {
			s4 minX = max(0, unit->blockFromX - 5);
			s4 maxX = min(unit->blockFromX + 6, gGameMap.width - 1);
			s4 minY = max(0, unit->blockFromY - 5);
			s4 maxY = min(unit->blockFromY + 6, gGameMap.height - 1);
			for (y = minY; y < maxY; y++) {
				for (x = minX; x < maxX; x++) {
					if (gGameMap.map[x + gCellRows[y]].flags & CFLAGS_HASCRATE) {
						u1 crate = GetCrateFromMap(x, y);
						switch (crate) {
						case eCrateRepeatingSpiceBloom:
						case eCrateSpiceRange4:
						case eCrateSpiceRange5:
						case eCrateSpiceRange6:
						case 11:
							break;
						default:
							ClearUnits();
							SelectUnit(unitObject->index);
							GenerateUnitMoveOrder(fSide, x, y);
							break;
						}
					}
				}
			}
		}
		if (!acted) {
			SelectUnit(unitObject->index);
			restartCount++;
		}
	}
	if (restartCount) CommenceOperation(group);
	return retaliated;
}

// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x80025C1C
inline void CEnemyAI::SetWaitingGroupsToGuard(u1 group)
{
	AIDebugPrint("SetWaitingGroupsToGuard(AI)\n", 0);
	u1 count = 0;
	TObject *unitObject = GetSide(fSide)->unitHead;
	ClearUnits();
	for (; unitObject; unitObject = unitObject->next) {
		if (unitObject->unit.aiGroup == group && unitObject->unit.state == esWaiting) {
			count++;
			unitObject->unit.selectedGroup = true;
			unitObject->unit.savedTargetX = unitObject->unit.x >> kPositionTileShift;
			unitObject->unit.savedTargetY = unitObject->unit.y >> kPositionTileShift;
		}
	}
	if (count) GenerateUnitGuardOrder(fSide);
}

// 0x0041FC30
bf CEnemyAI::GroupExists(u1 group)
{
	AIDebugPrint("GroupExists(AI)\n", 0);
	u4 count = 0;
	TSide *side = GetSide(fSide);
	for (TObject *unitObject = side->unitHead; unitObject; unitObject = unitObject->next)
		if (unitObject->unit.aiGroup == group) count++;
	if (count) return true;
	return false;
}

// 0x0041FC80
void CEnemyAI::CommenceOperation(u1 group)
{
	AIDebugPrint("CommenceOperation(AI)\n", 0);
	u1 x, y;
	switch (fGroups[group].task) {
	case eAIGroupTaskAttackBuilding:
	case eAIGroupTaskAttackBuildingAlternate:
	case eAIGroupTaskSaboteur:
		switch (fGroups[group].operationState) {
		case 7:
		case 8:
			GenerateUnitMoveOrder(fSide, fGroups[group].targetX, fGroups[group].targetY);
			break;
		default:
			if (fGroups[group].targetIndex != kNoPoolIndex) {
				GenerateUnitAttackBuildingOrder(fSide, fGroups[group].targetSide, fGroups[group].targetIndex);
			}
			break;
		}
		break;
	case eAIGroupTaskAttackUnit:
		ValidateGroupTarget(group);
		if (fGroups[group].targetIndex != kNoPoolIndex)
			GenerateUnitAttackUnitOrder(fSide, fGroups[group].targetSide, fGroups[group].targetIndex);
		break;
	case eAIGroupTaskRampaging:
		ValidateGroupTarget(group);
		if (fGroups[group].targetIndex == kNoPoolIndex) {
			GetAveragePositionOfGroup(group, fGroups[group].targetX, fGroups[group].targetY);
			GetNearestHostileThing(group, fGroups[group].targetX, fGroups[group].targetY, fGroups[group].targetIndex, fGroups[group].targetSide);
		}
		if (fGroups[group].targetIndex == kNoPoolIndex) break;
		switch (GetSide(fGroups[group].targetSide)->objectArray[fGroups[group].targetIndex].recordKind) {
		case eObjectKindUnit:
			GenerateUnitAttackUnitOrder(fSide, fGroups[group].targetSide, fGroups[group].targetIndex);
			break;
		case eObjectKindBuilding:
			GenerateUnitAttackBuildingOrder(fSide, fGroups[group].targetSide, fGroups[group].targetIndex);
			break;
		default:
			fGroups[group].targetIndex = kNoPoolIndex;
		}
		break;
	case eAIGroupTaskReturning:
		GetBestBasePosition(x, y);
		fGroups[group].targetX = x;
		fGroups[group].targetY = y;
		SendGroupToPoint(fGroups[group].targetX, fGroups[group].targetY, group);
		break;
	}
}

// 0x0041FEA0
void CEnemyAI::SetUnitToGuard(TUnit *unit)
{
	AIDebugPrint("SetUnitToGuard(AI)\n", 0);
	ClearUnits();
	if (unit->state != esDestroyed) {
		unit->selectedGroup = true;
		GenerateUnitGuardOrder(fSide);
	}
}

static inline void TargetBuilding(CEnemyAI *ai, u1 group, TObject *buildingObject, u1 side)
{
	TBuilding *building = &buildingObject->building;
	ai->fGroups[group].targetIndex = buildingObject->index;
	ai->fGroups[group].targetSide = side;
	ai->fGroups[group].targetX = POSITION_TO_TILE(building->x);
	ai->fGroups[group].targetY = POSITION_TO_TILE(building->y);
	ai->fGroups[group].operationState = 2;
	ai->fGroups[group].idleCount = 0;
}

static inline void SendGroup(CEnemyAI *ai, u1 group)
{
	ai->ClearUnits();
	ai->SelectedGroup(group, true);
	ai->CommenceOperation(group);
}

// 0x0041FEE0
bf CEnemyAI::AttackBestBuilding(u1 group, u1 side, u1 x, u1 y)
{
	AIDebugPrint("AttackBestBuilding(AI)\n", 0);
	if (side == kNoSideIndex) {
		ReturnToBase(group);
		return false;
	}
	TObject *buildingObject = GetBestBuilding(side, x, y, 1.0f);
	fGroups[group].targetSide = side;
	if (buildingObject) {
		TargetBuilding(this, group, buildingObject, side);
		fGroups[group].task = eAIGroupTaskAttackBuilding;
		SendGroup(this, group);
		return true;
	}
	StartRampaging(this, group);
	return true;
}

// 0x00420010
void CEnemyAI::AttackObject(TUnit *unit, u1 side, u2 index)
{
	AIDebugPrint("AttackObject(AI)\n", 0);
	unit->enemySide = side;
	unit->enemyIndex = index;
	if (side >= kMaxSides || index >= kMaxUnitsPerSide) return;
	TObject *target = &GetSide(side)->objectArray[index];
	switch (target->recordKind) {
	case eObjectKindUnit:
		if (target->unit.flags & UFLAGS_AIRBORNE) {
			unit->damageSourceIndex = kNoPoolIndex;
			return;
		}
		if (fSquishInfantry && GetSquaredTileDistanceBetweenUnits(unit, &target->unit) < fSquishRangeSquared
			&& gUnitTemplateAttributes[unit->type].canCrush) {
			GenerateUnitMoveOrder(fSide, target->unit.x / kMapTilePixels / kPositionOnePixel, target->unit.y / kMapTilePixels / kPositionOnePixel);
			return;
		}
		GenerateUnitAttackUnitOrder(fSide, side, index);
		return;
	case eObjectKindBuilding:
		GenerateUnitAttackBuildingOrder(fSide, side, index);
		unit->flags |= UFLAGS_ATTACKOBJECTMODE;
		return;
	}
}

#define kAITargetSharingDistanceSquaredLimit 0xFFF

/// #BUG Shared targets use the last attacker for diplomacy. A missing attacker can index column 255.
// 0x00420140
void CEnemyAI::FindMostAppropriateTarget(TUnit *unit, u2 &index, u1 &side)
{
	AIDebugPrint("FindMostAppropriateTarget(AI)\n", 0);
	u1 group = unit->aiGroup;
	index = kNoPoolIndex;
	side = kNoSideIndex;
	TUnit *candidate;
	u4 distance;
	bf valid;
	for (TObject *candidateObject = GetSide(fSide)->unitHead; candidateObject; candidateObject = candidateObject->next) {
		candidate = &candidateObject->unit;
		if (candidate == unit || candidate->aiGroup != group || !UnitRecentlyInAction(candidate)) continue;
		distance = GetSquaredTileDistanceBetweenUnits(unit, candidate);
		valid = true;
		if (candidate->enemyIndex != kNoPoolIndex
			&& GetSide(candidate->enemySide)->objectArray[candidate->enemyIndex].recordKind == eObjectKindUnit
			&& (GetSide(candidate->enemySide)->objectArray[candidate->enemyIndex].unit.flags & UFLAGS_STEALTH)) valid = false;
		if (!valid || distance >= kAITargetSharingDistanceSquaredLimit) continue;
		if (candidate->damageSourceIndex != kNoPoolIndex
			&& gDiplomacy[fSide][candidate->damageSourceSide]
			&& !IsUnitSandworm(candidate->damageSourceSide, candidate->damageSourceIndex)
			&& !IsUnitExcludedFromAITargeting(candidate->damageSourceSide, candidate->damageSourceIndex)) {
			index = candidate->damageSourceIndex;
			side = candidate->damageSourceSide;
		} else if (candidate->enemyIndex != kNoPoolIndex
			&& gDiplomacy[fSide][candidate->damageSourceSide]
			&& !IsUnitSandworm(candidate->enemySide, candidate->enemyIndex)
			&& !IsUnitExcludedFromAITargeting(candidate->enemySide, candidate->enemyIndex)) {
			index = candidate->enemyIndex;
			side = candidate->enemySide;
		}
	}
}

// 0x00420300
bf CEnemyAI::ShouldIBuildHarvester(void)
{
	AIDebugPrint("ShouldIBuildHarvester(AI)\n", 0);
	return true;
}

// 0x00420320
bf CEnemyAI::ShouldIBuildCarryall(void)
{
	AIDebugPrint("ShouldIBuildCarryall(AI)\n", 0);
	if (GetSide(fSide)->harvesterCount != 0) {
		return true;
	}
	return false;
}

// 0x00420350
bf CEnemyAI::ShouldIBuildUnit(u1 type)
{
	AIDebugPrint("ShouldIBuildUnit(AI)\n", 0);
	u4 available = GetSide(fSide)->spiceReal + GetSide(fSide)->cashReal;
	u4 cost = GetUnitCost(type, fSide);
	if (available > cost + fCashStash[eAICashReserveBuildUnits] || fDefenceOverride || fEmergency) return true;
	return false;
}

// 0x004203D0
bf CEnemyAI::DoBuildCarryalls(void)
{
	AIDebugPrint("DoBuildCarryalls(AI)\n", 0);
	TSide *side = GetSide(fSide);
	if (side->GetRealMoney() < (u4)fCashStash[eAICashReserveBuildCarryalls]) return false;
	if (side->fCarryallCount < side->buildingCounts[gTemplateGroupIDs.refinery] * fCarryallsPerRefinery) {
		if (CanBuildUnit(side->MyVersionOfUnit(gTemplateGroupIDs.carryallGroup, false))) {
			if (ShouldIBuildCarryall()) {
				GenerateBuildUnitPickOrder(fSide, side->MyVersionOfUnit(gTemplateGroupIDs.carryallGroup, false));
				return true;
			}
		}
	}
	return false;
}

// 0x00420480
s1 CEnemyAI::FindGroupForDelivery(u1 deliveryIndex)
{
	AIDebugPrint("FindGroupForDelivery(AI)\n", 0);
	s1 result = -1;
	for (u1 group = 1; group < kMaxAIGroups; group++) {
		if (!fGroups[group].occupied && result == -1) result = group;
		if (fGroups[group].occupied == true && fGroups[group].task == eAIGroupTaskDeploying && fGroups[group].operationState == deliveryIndex)
			result = group;
	}
	/// #BUG With no free or matching group, index -1 can overwrite data before fGroups.
	if (!fGroups[result].occupied) {
		fGroups[result].occupied = true;
		fGroups[result].operationState = deliveryIndex;
		fGroups[result].task = eAIGroupTaskDeploying;
		fGroups[result].currentStrength = 100;
		fGroups[result].targetIndex = kNoPoolIndex;
	}
	return result;
}

// 0x00420500
void CEnemyAI::DoAttackApproachers(void)
{
	AIDebugPrint("DoAttackApproachers(AI)\n", 0);
	if (NumberOfGroupsDoingTask(eAIGroupTaskGuardBuilding) >= fMaxGuardGroups) return;
	u1 side = (u4)gGameTicks % kMaxSides;
	TObject *unitObject;
	if (!GetUnitInBase(side, &unitObject)) return;
	u1 sourceGroup = fReserveGroup;
	s4 strength = GetPercentage(sourceGroup, fGuardStrength);
	u1 group = FindFirstFreeGroup();
	if (!group) return;
	CreateSplinterGroup(sourceGroup, group, strength);
	fGroups[group].task = eAIGroupTaskGuardBuilding;
	fGroups[group].operationState = 0;
	fGroups[group].targetIndex = unitObject->index;
	fGroups[group].targetSide = side;
	SelectedGroup(group, true);
	GenerateUnitAttackUnitOrder(fSide, side, unitObject->index);
}

// 0x004205F0
bf CEnemyAI::GetUnitInBase(u1 side, TObject **result)
{
	AIDebugPrint("GetUnitInBase(AI)\n", 0);
	if (gDiplomacy[fSide][side] == eSideDiplomacyHostile) {
		TSide *targetSide = GetSide(side);
		TUnit *unit;
		s4 x, y;
		s4 distanceSquared;
		for (TObject *unitObject = targetSide->unitHead; unitObject != NULL; unitObject = unitObject->next) {
			unit = &unitObject->unit;
			x = unit->x / kMapTilePixels / kPositionOnePixel;
			y = unit->y / kMapTilePixels / kPositionOnePixel;
			distanceSquared = (x - fBaseX) * (x - fBaseX) + (y - fBaseY) * (y - fBaseY);
			if ((u4)distanceSquared < fBaseDefenceRadiusSquared) {
                *result = unitObject;
				return true;
			}
		}
	}
	return false;
}

// 0x004206C0
u1 CEnemyAI::NumberOfGroupsDoingTask(u1 task)
{
	AIDebugPrint("NumberOfGroupsDoingTask(AI)\n", 0);
	u1 count = 0;
	for (u1 group = 0; group < kMaxAIGroups; group++)
		if (fGroups[group].occupied && fGroups[group].task == task) count++;
	return count;
}

// 0x00420700
bf CEnemyAI::GetNearestHostileThing(u1 group, u1 &x, u1 &y, u2 &index, u1 &side)
{
	AIDebugPrint("GetNearestHostileThing(AI)\n", 0);
	u4 best = 0xFFFFFF;
	bf unitFound = false;
	u1 bestX = 0, bestY = 0;
	s4 tileX, tileY;
	u4 distance;
	for (u1 candidateSide = 0; candidateSide < kMaxSides; candidateSide++) {
		if (gDiplomacy[fSide][candidateSide] == eSideDiplomacyHostile) {
			for (TObject *object = GetSide(candidateSide)->buildingHead; object; object = object->next) {
				if (object->building.state != eBuildingStateDestroyed && gBuildingTemplateAttributes[object->building.type].behavior != eBuildingBehaviorWall &&
					gBuildingTemplateAttributes[object->building.type].logicalGroup != gTemplateGroupIDs.scenery) {
					distance = (x - POSITION_TO_TILE(object->building.x)) * (x - POSITION_TO_TILE(object->building.x)) +
						(y - POSITION_TO_TILE(object->building.y)) * (y - POSITION_TO_TILE(object->building.y));
					if (distance < best) {
						index = object->index;
						side = candidateSide;
						best = distance;
						bestX = POSITION_TO_TILE(object->building.x);
						bestY = POSITION_TO_TILE(object->building.y);
					}
				}
			}
			for (object = GetSide(candidateSide)->unitHead; object; object = object->next) {
				tileX = object->unit.x / kMapTilePixels / kPositionOnePixel;
				tileY = object->unit.y / kMapTilePixels / kPositionOnePixel;
				if (object->unit.state != esDestroyed && gUnitTemplateAttributes[object->unit.type].behavior != eUnitBehaviorSandworm && !(object->unit.flags & (UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED | UFLAGS_STEALTH))) {
					distance = (x - tileX) * (x - tileX) + (y - tileY) * (y - tileY);
					if (distance < best) {
						index = object->index;
						side = candidateSide;
						best = distance;
						unitFound = true;
						bestX = tileX;
						bestY = tileY;
					}
				}
			}
		}
	}
	/// #BUG Only a unit sets unitFound: a nearer building alone returns false although index and side are already written.
	if (unitFound) {
		x = bestX;
		y = bestY;
		return true;
	}
	return false;
}

#ifdef PSX
// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x80026EA0
void CEnemyAI::DoAttackUnits(void)
{
	AIDebugPrint("DoAttackUnits(AI)\n", 0);
	u1 x, y;
	if (--fUnitAttackCountdown != -1) return;
	if (NumberOfGroupsDoingTask(eAIGroupTaskAttackUnit) < fMaxAttackUnitGroups) {
		u1 sourceGroup = fReserveGroup;
		fUnitAttackCountdown = fTimeBetweenUnitAttacks;
		u1 group = FindFirstFreeGroup();
		if (group) {
			CreateSplinterGroup(sourceGroup, group, GetPercentage(sourceGroup, fAttackUnitStrength));
			GetAveragePositionOfGroup(group, x, y);
			AttackBestUnit(group, GetBestSideToAttack(), x, y);
		}
	}
}
#endif

// 0x00420970
bf CEnemyAI::AttackBestUnit(u1 group, u1 side, u1 x, u1 y)
{
	AIDebugPrint("AttackBestUnit(AI)\n", 0);
	if (side == kNoSideIndex) {
		ReturnToBase(group);
		return false;
	}
	TObject *unitObject = GetBestUnit(side, x, y);
	if (unitObject) {
		TUnit *unit = &unitObject->unit;
		fGroups[group].targetIndex = unitObject->index;
		fGroups[group].targetSide = side;
		fGroups[group].targetX = POSITION_TO_TILE(unit->x);
		fGroups[group].targetY = POSITION_TO_TILE(unit->y);
		fGroups[group].operationState = 2;
		fGroups[group].idleCount = 0;
		fGroups[group].task = eAIGroupTaskAttackUnit;
		SendGroup(this, group);
		return true;
	}
	ReturnToBase(group);
	return false;
}

// 0x00420A70
void CEnemyAI::GetAveragePositionOfGroup(u1 group, u1 &x, u1 &y)
{
	AIDebugPrint("GetAveragePositionOfGroup(AI)\n", 0);
	TObject *unitObject = GetSide(fSide)->unitHead;
	u4 count = 0;
	u4 totalY = 0;
	u4 totalX = 0;
	while (unitObject) {
		if (unitObject->unit.aiGroup == group) {
			totalX += unitObject->unit.x / kMapTilePixels / kPositionOnePixel;
			totalY += unitObject->unit.y / kMapTilePixels / kPositionOnePixel;
			count++;
		}
		unitObject = unitObject->next;
	}
	if (count) {
		totalX /= count;
		totalY /= count;
	}
	x = totalX;
	y = totalY;
}

// 0x00420B20
void CEnemyAI::GetEnemyBaseWaypoint(u1 group, u1 *x, u1 *y, u1 targetX, u1 targetY)
{
	AIDebugPrint("GetEnemyBaseWaypoint(AI)\n", 0);
	u1 direction = (GetFacingXY(*x - targetX, targetY - *y) + kFineAnglePerFacing / 2) % kFineAngleCount / kFineAnglePerFacing;
#line 5012 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
	Random(__FILE__, __LINE__);
#line 2545 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
	u1 angle = (u4)(direction - 2) % kFacingCount;
    *x = targetX;
    *y = targetY;
	s4 radius = 11 * kMapTilePixels;
	s4 stepX = gSinValues[angle][radius] / kPositionOnePixel;
	s4 stepY = gCosValues[angle][radius] / kPositionOnePixel;
	do {
        *x -= stepX;
        *y -= stepY;
		if (*x > 192) *x = 0;
		else if (*x > gGameMap.width - 1) *x = gGameMap.width - 1;
		if (*y > 192) *y = 0;
		else if (*y > gGameMap.height - 1) *y = gGameMap.height - 1;
	} while (!NoHostileUnitsWithinRange(*x, *y, 4)); /// #BUG The test always succeeds, so a nearby enemy never forces a new waypoint.
}

// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x80027170
void CEnemyAI::GetMyBaseWaypoint(u1 group, u1 *x, u1 *y, u1 targetX, u1 targetY)
{
	// AIDebugPrint("GetMyBaseWaypoint(AI)\n", 0);
#ifdef DUNE_PSX
	u1 angle = (GetFacingXY(targetX - *x, *y - targetY) + kFineAnglePerFacing / 2) % kFineAngleCount / kFineAnglePerFacing;
	rand();
	angle = (angle - 2) % 32U;
	u1 distance = (u1)(SquareRoot0(fBaseDefenceRadiusSquared) + 4);
	distance = distance < 16 ? (u1)(SquareRoot0(fBaseDefenceRadiusSquared) + 4) : 16;
    *x = (u1)(*x + gSinValues[angle][distance * kMapTilePixels] / kPositionOnePixel);
    *y = (u1)(*y + gCosValues[angle][distance * kMapTilePixels] / kPositionOnePixel);
#else
	u1 initialY = *y;
	u1 initialX = *x;
	s4 direction = (GetFacingXY(targetX - initialX, initialY - targetY) + kFineAnglePerFacing / 2) % kFineAngleCount / kFineAnglePerFacing;
	Random(__FILE__, 0);
	u1 angle = (direction - 2) & kFacingMask;
	u1 distance = (u1)(sqrt((double)fBaseDefenceRadiusSquared) + 4);
	if (distance >= 16) distance = 16;
	s4 radius = distance * kMapTilePixels;
	s4 stepX = gSinValues[angle][radius] / kPositionOnePixel;
	s4 stepY = gCosValues[angle][radius] / kPositionOnePixel;
    *x += stepX;
    *y += stepY;
#endif
	if (*x > 192) *x = 0;
	else if (*x > gGameMap.width) *x = gGameMap.width;
	if (*y > 192) *y = 0;
	else if (*y > gGameMap.height) *y = gGameMap.height;
}

// 0x00420C60
bf CEnemyAI::NoHostileUnitsWithinRange(u1 x, u1 y, s4 range)
{
	AIDebugPrint("NoHostileUnitsWithinRange(AI)\n", 0);
	return true;
}

// 0x00420C80
void CEnemyAI::DoUnitFacings(u1 unused)
{
	AIDebugPrint("DoUnitFacings(AI)\n", 0);
	u1 x, y;
	GetSide(fSide)->FindBestBasePosition(&x, &y);
	s4 baseX = x << kPositionTileShift;
	s4 baseY = y << kPositionTileShift;
	if (GetSide(fSide)->primaryConyard != kNoPoolIndex) {
		TUnit *unit;
		u1 facing;
		for (TObject *unitObject = GetSide(fSide)->unitHead; unitObject; unitObject = unitObject->next) {
			unit = &unitObject->unit;
			facing = GetFacingXY((baseX - unit->x) / kPositionOnePixel, (unit->y - baseY) / kPositionOnePixel) / 128;
			unit->facing = facing;
			unit->barrelFacing = facing;
			unit->targetBarrelFacing = facing;
		}
	}
}

// 0x00420D50
u1 CEnemyAI::GetBestBuildingToBuild(void)
{
	AIDebugPrint("GetBestBuildingToBuild(AI)\n", 0);
	TSide *side = GetSide(fSide);
	u1 best = kNoBuildIconIndex;
	float bestScore = 100000.0f;
	u4 cash = side->GetRealMoney();
	u1 group;
	float score;
	for (u1 index = 0; index < side->buildingIconCount; index++) {
		group = gBuildingTemplateAttributes[side->buildingIcons[index]].logicalGroup;
		score = (side->buildingCounts[group] + 1) / fBuildingBuildRatio[group];
		if ((cash > fCashStash[eAICashReserveBuildBuildings] || fBuildingCashOverride) && score < bestScore &&
			side->buildingCounts[group] < fMaxBuildings[group] &&
			gBuildingTemplateAttributes[side->MyVersionOfBuilding(group, false)].behavior != eBuildingBehaviorConcrete) {
			if (fPractice || NeedBuilding(group)) {
				bestScore = score;
				best = group;
			}
		}
	}
	return best;
}

// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x80027820
inline void CEnemyAI::DoBuildingTest(void)
{
	AIDebugPrint("DoBuildingTest(AI)\n", 0);
	TSide *side = GetSide(fSide);
	u1 x, y;
	u4 attempt = 0;
	do {
		u1 group = GetBestBuildingToBuild();
		if (group != kNoBuildIconIndex) {
			u1 type = side->MyVersionOfBuilding(group, false);
			if (FindRandomBuildingPosition(x, y, type, 5)) ModelAddBuilding(fSide, type, x, y, true, false, false);
		}
	} while (++attempt < 1000);
}

// 0x00420E90
bf CEnemyAI::FindRandomBuildingPosition(u1 &x, u1 &y, u1 type, u1 tries)
{
	AIDebugPrint("FindRandomBuildingPosition(AI)\n", 0);
	TSide *side = GetSide(fSide);
	if (!side->buildingHead) return false;
	u4 best = 0;
	u1 minX = max(side->baseAreaMinX - 4, 0);
	u1 minY = max(side->baseAreaMinY - 4, 0);
	u1 maxX = min(side->baseAreaMaxX + 2, gGameMap.width - 1);
	u1 maxY = min(side->baseAreaMaxY + 2, gGameMap.height - 1);
	u1 candidateX;
	u1 candidateY;
	u4 score;
	for (u4 i = 0; i < tries; i++) {
#line 5259 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
		candidateX = Random(__FILE__, __LINE__) % (maxX - minX) + minX;
		candidateY = Random(__FILE__, __LINE__) % (maxY - minY);
#line 2683 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
		candidateY += minY;
		score = CanAIPlaceBuilding(type, candidateX, candidateY);
		if (score > best) {
			best = score;
			x = candidateX;
			y = candidateY;
		}
	}
	return best ? true : false;
}

// 0x00421000
s4 CEnemyAI::CanAIPlaceBuilding(u1 type, u1 x, u1 y)
{
	AIDebugPrint("CanAIPlaceBuilding(AI)\n", 0);
	bf valid = true;
	s4 score = 0;
	u1 ownership = 0;
	bf outside = false;
	u4 bit;
	u4 mask = gBuildingTemplateAttributes[type].skirtMask;
	bf hasOwnership = false;
	bit = 1;
	u1 row, column;
	s4 probeX, probeY;
	s4 minX, minY, maxX, maxY;
	u4 flags;
	bf owned;
	for (row = 0; row < kBuildingFootprintSide; row++) {
		for (column = 0; column < kBuildingFootprintSide; column++) {
			if (mask & bit) {
				if (column + x >= gGameMap.width || column + x <= 0 || row + y >= gGameMap.height || row + y <= 0) {
					outside = true;
				} else {
					minY = max(row + y - 2, 0);
					minX = max(column + x - 2, 0);
					maxY = min(row + y + 3, gGameMap.height);
					maxX = min(column + x + 3, gGameMap.width);
					for (probeY = minY; probeY < maxY; probeY++) {
						for (probeX = minX; probeX < maxX; probeX++) {
							GetCellOwnershipStatus(probeX, probeY, fSide, &ownership);
							if (!(gGameMap.map[probeX + gCellRows[probeY]].flags & CFLAGS_HASBUILDING)) score++;
						}
					}
				}
			}
			bit *= 2;
		}
	}
	if (ownership & CELLOWNERSHIPFLAGS_BUILDING) hasOwnership = true;
	if (!hasOwnership || outside) return 0;
	score++;
	bit = 1;
	for (row = 0; row < kBuildingFootprintSide; row++) {
		for (column = 0; column < kBuildingFootprintSide; column++) {
			if ((mask & bit) && x + column < gGameMap.width && y + row < gGameMap.height) {
				flags = gGameMap.map[gCellRows[y + row] + x + column].flags;
				owned = (ownership & CELLOWNERSHIPFLAGS_BUILDING) || (ownership & CELLOWNERSHIPFLAGS_CONCRETE);
				if ((flags & CFLAGS_PLACEMENTBLOCKEDMASK) || !(flags & CFLAGS_BUILDABLE) || !hasOwnership || y + row < 1 || !owned) valid = false;
			}
			bit *= 2;
		}
	}
	if (valid) return score;
	return 0;
}

// 0x004212A0
bf CEnemyAI::CanAIPlaceConcrete(u1 type, u1 x, u1 y)
{
	AIDebugPrint("CanAIPlaceConcrete(AI)\n", 0);
	bf valid = true, found = false;
	u4 bit = 1;
	bf adjacent = false, partial = true;
	u1 ownership = 0;
	u4 mask = gBuildingTemplateAttributes[type].occupancyMask;
	u1 row, column;
	s4 probeX, probeY;
	s4 minY, minX, maxY, maxX;
	u4 flags;
	for (row = 0; row < kBuildingFootprintSide; row++) {
		for (column = 0; column < kBuildingFootprintSide; column++) {
			if (mask & bit) {
				if (x + column < gGameMap.width && y + row < gGameMap.height) {
					minY = max(y + row - 2, 0);
					minX = max(x + column - 2, 0);
					probeY = y + row;
					maxY = min(probeY + 3, gGameMap.height);
					probeX = x + column;
					maxX = min(probeX + 3, gGameMap.width);
					for (probeY = minY; probeY < maxY; probeY++) {
						for (probeX = minX; probeX < maxX; probeX++) {
							GetCellOwnershipStatus(probeX, probeY, fSide, &ownership);
						}
					}
				}
			}
			bit *= 2;
		}
	}
	if (ownership) adjacent = true;
	bit = 1;
	for (row = 0; row < kBuildingFootprintSide; row++) {
		for (column = 0; column < kBuildingFootprintSide; column++) {
			if (mask & bit) {
				if (x + column < gGameMap.width && y + row < gGameMap.height) {
					flags = gGameMap.map[gCellRows[y + row] + x + column].flags;
					if ((!partial || !(flags & CFLAGS_CONCRETE)) && (flags & CFLAGS_BUILDABLE) && adjacent && y + row >= 1) found = true;
					else valid = false;
				} else {
					valid = false;
				}
			}
			bit *= 2;
		}
	}
	if (partial) return found;
	return valid;
}

// 0x004214A0
void CEnemyAI::DoDefendChecks(void)
{
	AIDebugPrint("DoDefendChecks(AI)\n", 0);
	if (fGoBerserk) return;
	s1 existing;
	s4 strength;
	u1 sourceGroup;
	u1 group;
	for (u1 area = 0; area < fDefenceAreaCount; area++) {
		if (gGameTicks % fDefenceAreas[area].reinforcementIntervalTicks) continue;
		existing = GetDefendGroupId(area);
		if (existing == -1) {
			strength = 20 * fDefenceAreas[area].strength / 100;
			sourceGroup = fReserveGroup;
			group = FindFirstFreeGroup();
			if (!group) continue;
			CreateSplinterGroup(sourceGroup, group, strength);
			if (!fGroups[group].currentStrength) {
				fGroups[group].occupied = false;
				continue;
			}
			ClearUnits();
			SelectedGroup(group, false);
			SendGroupToPoint(fDefenceAreas[area].minX + (fDefenceAreas[area].maxX - fDefenceAreas[area].minX) / 2,
				fDefenceAreas[area].minY + (fDefenceAreas[area].maxY - fDefenceAreas[area].minY) / 2, group);
			fGroups[group].task = eAIGroupTaskDefendArea;
			fGroups[group].defenceAreaIndex = area;
			fGroups[group].targetIndex = kNoPoolIndex;
		} else {
			if (fGroups[existing].currentStrength >= fDefenceAreas[area].strength) continue;
			strength = min(fDefenceAreas[area].strength - fGroups[existing].currentStrength, 20 * fDefenceAreas[area].strength / 100);
			sourceGroup = fReserveGroup;
			group = FindFirstFreeGroup();
			if (!group) continue;
			CreateSplinterGroup(sourceGroup, group, strength);
			if (fGroups[group].currentStrength) {
				SelectedGroup(group, false);
				SendGroupToPoint(fDefenceAreas[area].minX + (fDefenceAreas[area].maxX - fDefenceAreas[area].minX) / 2,
					fDefenceAreas[area].minY + (fDefenceAreas[area].maxY - fDefenceAreas[area].minY) / 2, group);
				MergeGroups(group, existing);
			}
			fGroups[group].occupied = false;
		}
	}
}

// 0x00421710
void CEnemyAI::MergeGroups(u1 sourceGroup, u1 destinationGroup)
{
	AIDebugPrint("MergeGroups(AI)\n", 0);
	for (TObject *unitObject = GetSide(fSide)->unitHead; unitObject; unitObject = unitObject->next)
		if (unitObject->unit.aiGroup == sourceGroup) unitObject->unit.aiGroup = destinationGroup;
	fGroups[sourceGroup].occupied = false;
}

// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x800284E0
s4 CEnemyAI::HowManyUnitsSelected(u1 group)
{
	AIDebugPrint("HowManyUnitsSelected(AI)\n", 0);
	s4 count = 0;
	for (TObject *unitObject = GetSide(fSide)->unitHead; unitObject; unitObject = unitObject->next)
		if (unitObject->unit.aiGroup == group && unitObject->unit.selectedGroup) count++;
	return count;
}

// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x80028568
bf CEnemyAI::GrabExistingUnits(void)
{
	AIDebugPrint("GrabExistingUnits(AI)\n", 0);
	s4 count = 0;
	u1 group = FindFirstFreeGroup();
	if (!group) return false;
	TObject *unitObject = GetSide(fSide)->unitHead;
	ClearUnits();
	for (; unitObject; unitObject = unitObject->next) {
		if (unitObject->unit.aiGroup == fBaseGroup &&
			(u4)(gUnitTemplateAttributes[unitObject->unit.type].behavior - eUnitBehaviorHarvester) > eUnitBehaviorCarryall - eUnitBehaviorHarvester) {
			unitObject->unit.aiGroup = group;
			unitObject->unit.oldState = esWaiting;
			UnitAdjustState(&unitObject->unit, esWaiting);
			SelectUnit(unitObject->index);
			count++;
		}
	}
	if (count) {
		StartRampaging(this, group);
		ClearUnits();
		return true;
	}
	ClearUnits();
	return false;
}

// 0x00421770
s4 GetSquaredTileDistanceBetweenUnits(TUnit *first, TUnit *second)
{
	s4 firstX = first->x / kMapTilePixels / kPositionOnePixel;
	s4 firstY = first->y / kMapTilePixels / kPositionOnePixel;
	s4 secondX = second->x / kMapTilePixels / kPositionOnePixel;
	s4 secondY = second->y / kMapTilePixels / kPositionOnePixel;
	return (firstX - secondX) * (firstX - secondX) + (firstY - secondY) * (firstY - secondY);
}

// 0x00421800
u4 GetSquaredTileDistanceFromUnit(TUnit *unit, u1 x, u1 y)
{
	s4 unitX = unit->x / kMapTilePixels / kPositionOnePixel;
	s4 unitY = unit->y / kMapTilePixels / kPositionOnePixel;
	return (unitX - x) * (unitX - x) + (unitY - y) * (unitY - y);
}

// 0x00421860
bf IsUnitSandworm(u1 side, u2 index)
{
	TSide *owner = GetSide(side);
	if (owner->objectArray[index].recordKind != eObjectKindUnit) return false;
	if (gUnitTemplateAttributes[owner->objectArray[index].unit.type].behavior == eUnitBehaviorSandworm) return true;
	return false;
}

// 0x004218A0
bf IsUnitExcludedFromAITargeting(u1 side, u2 index)
{
	TSide *owner = GetSide(side);
	if (owner->objectArray[index].recordKind != eObjectKindUnit) return false;
	if (IsUnitOffGround(&owner->objectArray[index].unit)) return true;
	return false;
}

// 0x004218E0
bf CEnemyAI::NeedBuilding(u1 group)
{
	AIDebugPrint("NeedBuilding(AI)\n", 0);
	for (u4 index = 0; index < fInitialBuildingCount; index++) {
		if (!fInitialBuildingPositions[index].present && gBuildingTemplateAttributes[fInitialBuildingPositions[index].type].logicalGroup == group) return true;
	}
	return false;
}

// 0x00421950
bf CEnemyAI::FindNewPositonForBuilding(u1 *x, u1 *y, u1 type, u1 unusedTries)
{
	AIDebugPrint("FindNewPositonForBuilding(AI)\n", 0);
	if (!GetSide(fSide)->buildingHead) return false;
	bf found = false;
	u1 candidateX, candidateY;
	u4 index;
	for (index = 0; index < fInitialBuildingCount; index++) {
		if (!fInitialBuildingPositions[index].present && fInitialBuildingPositions[index].type == type) {
			candidateX = fInitialBuildingPositions[index].x;
			candidateY = fInitialBuildingPositions[index].y;
			if (CanAIPlaceBuilding(type, candidateX, candidateY)) {
                *x = candidateX;
                *y = candidateY;
				found = true;
			}
		}
	}
	if (found) return true;
	for (index = 0; index < fInitialBuildingCount; index++) {
		if (!fInitialBuildingPositions[index].present && fInitialBuildingPositions[index].type == type) {
			/// #BUG The first retry starts from the last matching position. Later retries reuse the preceding search result.
			FindAlternativePlace(candidateX, candidateY);
			if (CanAIPlaceBuilding(type, candidateX, candidateY)) {
                *x = candidateX;
                *y = candidateY;
				found = true;
			}
		}
	}
	if (found) {
		return true;
	}
	return false;
}

// 0x00421A90
bf CEnemyAI::ConcreteAlready(u1 x, u1 y)
{
	AIDebugPrint("ConcreteAlready(AI)\n", 0);
	bf concrete = true;
	if (x >= gGameMap.width - 2 || y >= gGameMap.height - 2) return false;
	u1 column;
	for (u1 row = y; row < y + 2; row++) {
		for (column = x; column < x + 2; column++) {
			if (!(gGameMap.map[column + gCellRows[row]].flags & CFLAGS_CONCRETE)) concrete = false;
		}
	}
	return concrete;
}

// 0x00421B60
bf CEnemyAI::FindAlternativePlace(u1 &x, u1 &y)
{
	AIDebugPrint("FindAlternativePlace(AI)\n", 0);
	bf found = false;
	s4 minY = max(y - 1, 0);
	s4 maxY = min(y + 2, gGameMap.height - 1);
	s4 minX = max(x - 1, 0);
	s4 maxX = min(x + 2, gGameMap.width - 1);
	s4 column;
	for (s4 row = minY; row < maxY; row++) {
		for (column = minX; column < maxX; column++) {
			if (!(gGameMap.map[column + gCellRows[row]].flags & CFLAGS_DEPLOYOCCUPIEDMASK) && (gGameMap.map[column + gCellRows[row]].flags & CFLAGS_DRIVEABLE)) {
				x = column;
				y = row;
				found = true;
			}
		}
	}
	return found;
}

// 0x00421C40
void CEnemyAI::UpgradeBuildings(void)
{
	AIDebugPrint("UpgradeBuildings(AI)\n", 0);
	TSide *side = GetSide(fSide);
	if ((gGameTicks & 63) || side->fUpgradeBuildJob.itemType != -1) return;
	side = GetSide(fSide);
	u1 group;
	for (u4 index = 0; index < kUpgradeSlotCount; index++) {
		if (side->upgradeTypes[index] != -1) {
			group = gBuildingTemplateAttributes[(u1)side->upgradeTypes[index]].logicalGroup;
			if (CanBuildingBeUpgraded(fSide, group)) {
				GenerateUpgradePickOrder(fSide, group);
				return;
			}
		}
	}
}

// 0x00421CF0
void CEnemyAI::BuyUnitsFromStarport(void)
{
	AIDebugPrint("BuyUnitsFromStarport(AI)\n", 0);
	if (gGameTicks & 127) return;
	TSide *side = GetSide(fSide);
	if (side->primaryStarport == kNoPoolIndex || side->fStarportDeliveryPending) return;
	bf purchased = false;
	u1 chosen = 0;
	u1 type, stock;
	for (u4 index = 0; index < kStarportSlotCount; index++) {
		type = side->starportTypes[index]; /// #BUG An empty offer becomes type 255 and sends the price lookup past the unit templates.
		if (ShouldIBuyUnit(type) && chosen < 6) {
			chosen++;
			stock = side->stockCounts[type];
			/// #BUG Compares the behaviour with a template group; the other tests compare the type.
			if (gUnitTemplateAttributes[type].behavior == gTemplateGroupIDs.mcv) {
				stock = min(stock, 1);
			}
			while (side->cashReal + (u4)side->spiceReal - side->starportPrices[type] > fCashStash[eAICashReserveStarportPurchases] && stock) {
				GenerateStarportPickOrder(fSide, type);
				stock--;
				purchased = true;
			}
		}
	}
	if (purchased) {
		side->fStarportDeliveryPending = true;
		GenerateStarportPurchaseOrder(fSide);
	}
}

// 0x00421E50
bf CEnemyAI::ShouldIBuyUnit(u1 type)
{
	AIDebugPrint("ShouldIBuyUnit(AI)\n", 0);
	TSide *side = GetSide(fSide);
	u4 cost = GetUnitCost(type, fSide);
	float multiplier = fStarportPriceFactor;
	if (side->unitIconCount < 4) multiplier = kAIFewChoicesStarportPriceFactor;
	if (side->spiceReal >= side->spiceCapacity - 200) multiplier = 5.0f;
	if (side->starportPrices[type] <= cost * multiplier) {
		if (gUnitTemplateAttributes[type].primaryWeapon != kNoWeapon) return true;
		if (gUnitTemplateAttributes[type].behavior == eUnitBehaviorHarvester && fNeedsHarvesters) return true;
		if (type == gTemplateGroupIDs.mcv && side->primaryConyard == kNoPoolIndex && !side->currentUnits[gTemplateGroupIDs.mcv] && !side->pendingUnitCounts[gTemplateGroupIDs.mcv] &&
#line 6005 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
			fPractice && (Random(__FILE__, __LINE__) & 7) == 5) {
#line 3086 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
			return true;
		}
	}
	return false;
}

// 0x00421FA0
void CEnemyAI::MonitorHarvesters(void)
{
	AIDebugPrint("MonitorHarvesters(AI)\n", 0);
	if ((gGameTicks + fSide) & 31) return;
	TUnit *unit;
	TUnitTemplateAttributes *attributes;
	TUnit *target;
	u1 x;
	u1 y;
	for (TObject *unitObject = GetSide(fSide)->unitHead; unitObject; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		attributes = &gUnitTemplateAttributes[unitObject->unit.type];
		if (attributes->primaryWeapon == kNoWeapon && attributes->canCrush && unitObject->unit.activityAge < 10 && unitObject->unit.damageSourceIndex != kNoPoolIndex &&
			GetSide(unitObject->unit.damageSourceSide)->objectArray[unitObject->unit.damageSourceIndex].recordKind == eObjectKindUnit) {
			target = &GetSide(unitObject->unit.damageSourceSide)->objectArray[unitObject->unit.damageSourceIndex].unit;
			if (gUnitTemplateAttributes[target->type].isInfantry && UnitCanMove(&unitObject->unit, 0) && unitObject->unit.state != esDestroyed) {
				ClearUnits();
				unitObject->unit.selectedGroup = true;
				x = target->x / kMapTilePixels / kPositionOnePixel;
				y = target->y / kMapTilePixels / kPositionOnePixel;
				GenerateUnitMoveOrder(fSide, x, y);
			}
		}
		if (attributes->behavior == eUnitBehaviorHarvester && !(unit->flags & UFLAGS_TRANSPORTATTACHED)) {
			if (unit->state == esWaiting) UnitAdjustState(unit, esHarvestApproach);
			if (unit->activityAge < 10 && (s4)unit->health < (s4)(gUnitTemplateAttributes[unit->type].hitPoints / 4) &&
				unit->state != esRefineryApproach)
				UnitAdjustState(unit, esRefineryApproach);
		}
	}
}

// 0x00422140
void CEnemyAI::DoMCVs(void)
{
	AIDebugPrint("DoMCVs(AI)\n", 0);
	TSide *side = GetSide(fSide);
	bf hasIcons;
	if (side->buildingIconCount) {
		hasIcons = true;
		fDefendAreaEnabled = true;
	} else {
		hasIcons = false;
	}
	if (gGameTicks & 63) return;
	TUnit *unit;
	for (TObject *unitObject = side->unitHead; unitObject; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorMCV && unit->state == esWaiting && UnitCanMove(unit, 0)) {
			if (CanDeployHere(unit->x / kMapTilePixels / kPositionOnePixel, unit->y / kMapTilePixels / kPositionOnePixel)) {
				if (unit->deliveryOrDeviationData || !hasIcons) GenerateUnitDeployOrder(fSide, unitObject->index);
			} else {
				DealWithMCV(unit);
			}
		}
	}
}

// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x80029514
inline bf CEnemyAI::CheckForPower(void)
{
	AIDebugPrint("CheckForPower(AI)\n", 0);
	return false;
}

// 0x00422230
s1 CEnemyAI::GetDefendGroupId(u1 defenceAreaIndex)
{
	AIDebugPrint("GetDefendGroupId(AI)\n", 0);
	s1 result = -1;
	for (u1 group = 0; group < kMaxAIGroups; group++)
		if (fGroups[group].occupied && fGroups[group].task == eAIGroupTaskDefendArea && fGroups[group].defenceAreaIndex == defenceAreaIndex)
			result = group;
	return result;
}

// 0x00422270
void CEnemyAI::DoSpecialWeapons(void)
{
	AIDebugPrint("DoSpecialWeapons(AI)\n", 0);
	if (fGoBerserk) return;
	if (((gGameTicks + fSide) & 31) != 0) return;
	if (gGameTicks < fSpecialWeaponStartTick) return;
	TSide *side = GetSide(fSide);
	u1 targetSide = GetBestSideToAttack();
	ch jobSlot;
	s4 x, y;
	switch (((u4)gGameTicks + fSide) / 32 % 8) {
	case eAISpecialScheduleEngineer:
		{
			bf have = false;
			TUnit *engineer;
			TObject *unitObject = side->unitHead;
			while (unitObject) {
				engineer = &unitObject->unit;
				if (gUnitTemplateAttributes[engineer->type].behavior == eUnitBehaviorEngineer && engineer->aiGroup == fReserveGroup) {
					have = true;
					unitObject = 0;
				} else {
					unitObject = unitObject->next;
				}
			}
			if (!have) return;
			u1 group = FindFirstFreeGroup();
			if (!group) return;
			engineer->aiGroup = group;
#line 6237 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
			u1 remaining = Random(__FILE__, __LINE__) & 7;
#line 3203 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
			unitObject = side->unitHead;
			TUnit *escort;
			while (unitObject && remaining) {
				escort = &unitObject->unit;
				if (gUnitTemplateAttributes[escort->type].isInfantry && escort->aiGroup == fReserveGroup &&
					gUnitTemplateAttributes[escort->type].primaryWeapon != kNoWeapon) {
					remaining--;
					escort->aiGroup = group;
					if (!remaining) {
						unitObject = 0;
						continue;
					}
				}
				unitObject = unitObject->next;
			}
			s4 strength = GetGroupStrength(group, eAIGroupTaskAttackBuildingAlternate);
			fGroups[group].currentStrength = strength;
			fGroups[group].initialStrength = strength;
			fGroups[group].occupied = true;
			u1 x, y;
			GetAveragePositionOfGroup(group, x, y);
			if (targetSide == kNoSideIndex) return;
			TObject *buildingObject = GetBestBuilding(targetSide, x, y, 2.0f);
			if (!buildingObject) {
				MergeGroups(group, fReserveGroup);
				return;
			}
			TargetBuilding(this, group, buildingObject, targetSide);
			fGroups[group].task = eAIGroupTaskAttackBuildingAlternate;
			fGroups[group].currentStrength = GetGroupStrength(group, eAIGroupTaskAttackBuildingAlternate);
			SendGroup(this, group);
			return;
		}
	case eAISpecialScheduleSaboteur:
		if ((ItemReady(eUnitBehaviorSaboteur, &jobSlot) && CanSpecialUnitArrive(gTemplateGroupIDs.saboteur, fSide)) == 0) return;
		if (side->fUnitBuildJobs[jobSlot].specialOrderPending) return;
		GenerateSuperWeaponOrder(fSide, eUnitBehaviorSaboteur, 0, 0);
		side->fUnitBuildJobs[jobSlot].specialOrderPending = true;
		return;
	case eAISpecialScheduleFremen:
		if ((ItemReady(eUnitBehaviorFremen, &jobSlot) && CanSpecialUnitArrive(gTemplateGroupIDs.fremen, fSide)) == 0) return;
		if (side->fUnitBuildJobs[jobSlot].specialOrderPending) return;
		GenerateSuperWeaponOrder(fSide, eUnitBehaviorFremen, 0, 0);
		side->fUnitBuildJobs[jobSlot].specialOrderPending = true;
		return;
	case eAISpecialScheduleOrnithopter:
		{
			if (!ItemReady(eUnitBehaviorOrnithopter, &jobSlot)) return;
			if (side->fUnitBuildJobs[jobSlot].specialOrderPending) return;
			TObject *target = GetBestTarget(GetBestSideToAttack(), eUnitBehaviorOrnithopter);
			if (!target) return;
			switch (target->recordKind) {
			case eObjectKindUnit:
				x = target->unit.x / kPositionOnePixel;
				y = target->unit.y / kPositionOnePixel;
				break;
			case eObjectKindBuilding:
				x = target->building.x / kPositionOnePixel;
				y = target->building.y / kPositionOnePixel;
				break;
			default:
				y = 0;
				x = 0;
				break;
			}
			GenerateSuperWeaponOrder(fSide, eUnitBehaviorOrnithopter, x / kMapTilePixels, y / kMapTilePixels);
			side->fUnitBuildJobs[jobSlot].specialOrderPending = true;
			return;
		}
	case eAISpecialScheduleDeathHand:
		{
			if (!ItemReady(eUnitBehaviorDeathHand, &jobSlot)) return;
			if (side->fUnitBuildJobs[jobSlot].specialOrderPending) return;
			TObject *target = GetBestTarget(GetBestSideToAttack(), eUnitBehaviorDeathHand);
			if (!target) return;
			bf valid = false;
			switch (target->recordKind) {
			case eObjectKindUnit:
				x = target->unit.x / kPositionOnePixel;
				y = target->unit.y / kPositionOnePixel;
				valid = true;
				break;
			case eObjectKindBuilding:
				x = target->building.x / kPositionOnePixel;
				y = target->building.y / kPositionOnePixel;
				valid = true;
				break;
			}
			if (!valid) return;
			GenerateSuperWeaponOrder(fSide, eUnitBehaviorDeathHand, x / kMapTilePixels, y / kMapTilePixels);
			side->fUnitBuildJobs[jobSlot].specialOrderPending = true;
			return;
		}
	default:
		return;
	}
}

// 0x00422730
bf CEnemyAI::ItemReady(u1 behavior, ch *jobSlot)
{
	AIDebugPrint("ItemReady(AI)\n", 0);
	TSide *side = GetSide(fSide);
	u1 index = 0;
	s1 icon = -1;
	bf stop = false;
	do {
		u4 type = side->unitIcons[index];
		if (type != kUnusedBuildIcon && gUnitTemplateAttributes[type].behavior == behavior) {
			stop = true;
			icon = index;
		}
		index++;
		if (index >= side->unitIconCount) stop = true;
	} while (!stop);
	if (icon != -1) {
		icon = -1;
		s2 type;
		for (index = 0; index < MAX_BUILDABLE_UNITS; index++) {
			type = side->fUnitBuildJobs[index].itemType;
			if (type != -1 && gUnitTemplateAttributes[type].behavior == behavior) icon = index;
		}
		if (icon == -1) return false;
        *jobSlot = icon;
		if (side->fUnitBuildJobs[icon].progress >= kBuildProgressComplete) return true;
		return false;
	}
	return false;
}

// 0x00422800
TObject *CEnemyAI::GetBestTarget(u1 side, u1 behavior)
{
	AIDebugPrint("GetBestTarget(AI)\n", 0);
	if (side == kNoSideIndex) return 0;
	u1 unitChance = 5;
	u1 buildingChance = 5;
	switch (behavior) {
	case eUnitBehaviorDeathHand:
		buildingChance = 15;
		unitChance = 1;
		break;
	case eUnitBehaviorOrnithopter:
		buildingChance = 10;
		unitChance = 5;
		break;
	}
	for (TObject *buildingObject = GetSide(side)->buildingHead; buildingObject; buildingObject = buildingObject->next) {
		if (gBuildingTemplateAttributes[buildingObject->building.type].behavior != eBuildingBehaviorWall &&
#line 6577 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
			(u1)(Random(__FILE__, __LINE__) & 127) < buildingChance) return buildingObject;
#line 3355 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
	}
	for (TObject *unitObject = GetSide(side)->unitHead; unitObject; unitObject = unitObject->next) {
#line 6591 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
		if ((u1)(Random(__FILE__, __LINE__) & 127) < unitChance &&
#line 3360 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
			!(unitObject->unit.flags & (UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) &&
			gUnitTemplateAttributes[unitObject->unit.type].behavior != eUnitBehaviorSandworm) return unitObject;
	}
	return 0;
}

// 0x00422900
void CEnemyAI::DoSaboteur(bf force)
{
	AIDebugPrint("DoSaboteur(AI)\n", 0);
	if (force == true) return;
	TSide *side = GetSide(fSide);
	bf found = false;
	u1 group = FindFirstFreeGroup();
	if (!group) return;
	TObject *object = side->unitHead;
	TUnit *unit;
	while (object) {
		unit = &object->unit;
		if (unit->aiGroup == kNoAIGroup && gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorSaboteur && unit->behaviorData >= 160) {
			unit->aiGroup = group;
			object = 0;
			found = true;
		} else {
			object = object->next;
		}
	}
	if (!found) return;
	u1 targetSide = GetBestSideToAttack();
	u1 x, y;
	GetAveragePositionOfGroup(group, x, y);
	object = GetBestBuilding(targetSide, x, y, 0.25f);
	if (!object) {
		MergeGroups(group, fReserveGroup);
		return;
	}
	fGroups[group].task = eAIGroupTaskSaboteur;
	TargetBuilding(this, group, object, targetSide);
	fGroups[group].currentStrength = 100;
	fGroups[group].occupied = true;
	SendGroup(this, group);
	ClearUnits();
}

// 0x00422A80
void CEnemyAI::DoFremen(bf force)
{
	AIDebugPrint("DoFremen(AI)\n", 0);
	TSide *side = GetSide(fSide);
	if (force == true) return;
	u1 group = FindFirstFreeGroup();
	if (!group) return;
	for (TObject *object = side->unitHead; object; object = object->next)
		if (object->unit.aiGroup == kNoAIGroup && gUnitTemplateAttributes[object->unit.type].behavior == eUnitBehaviorFremen) object->unit.aiGroup = group;
	u1 targetSide = GetBestSideToAttack();
	u1 x, y;
	GetAveragePositionOfGroup(group, x, y);
	object = GetBestBuilding(targetSide, x, y, 0.25f);
	if (!object) {
		MergeGroups(group, fReserveGroup);
		return;
	}
	fGroups[group].task = eAIGroupTaskAttackBuilding;
	TargetBuilding(this, group, object, targetSide);
	fGroups[group].currentStrength = GetGroupStrength(group, fGroups[group].task);
	fGroups[group].occupied = true;
	SendGroup(this, group);
}

// 0x00422BF0
bf CanSpecialUnitArrive(u1 type, u1 side)
{
	u1 entryX, entryY;
	u1 buildingType, buildingSide;
	if (FindUnitArrivalBuilding(type, side, &entryX, &entryY, &buildingType, &buildingSide, true)) {
		return true;
	}
	return false;
}

// 0x00422C20
bf CEnemyAI::DoOverrides(void)
{
	AIDebugPrint("DoOverrides(AI)\n", 0);
	if (fSellingDisabled) return false;
	if ((gGameTicks & 7) != fSide) return false;
	fDefenceOverride = false;
	fBuildingCashOverride = false;
	TSide *side = GetSide(fSide);
	if (side->spiceReal == side->spiceCapacity) {
		fBuildingCashOverride = true;
		fDefenceOverride = true;
	}
	if (!side->buildingIconCount) return false;
	u1 refineries = GetSide(fSide)->buildingCounts[gTemplateGroupIDs.refinery];
	u1 harvesters = GetSide(fSide)->harvesterCount;
	if (!side->GetRealMoney()) {
		fNoFundsOverride = true;
		if (refineries) return false;
		if (!harvesters) return false;
	}
	fNoFundsOverride = false;
	bf repairing = false;
	if (side->powerProduced >= side->powerUsed) return false;
	TObject *buildingObject;
	for (buildingObject = side->buildingHead; buildingObject; buildingObject = buildingObject->next) {
		if (gBuildingTemplateAttributes[buildingObject->building.type].powerDrain < 0
			&& (s4)buildingObject->building.health < (s4)gBuildingTemplateAttributes[buildingObject->building.type].hitPoints) {
			repairing = true;
			buildingObject->building.flags |= BFLAGS_REPAIRENABLED;
		}
	}
	fBuildingCashOverride = true;
	if (!repairing && (u4)side->GetRealMoney() < 400) {
		TObject *selectedObject = 0;
		buildingObject = side->buildingHead;
		while (buildingObject) {
			if (gBuildingTemplateAttributes[buildingObject->building.type].requiresPower) {
				selectedObject = buildingObject;
				buildingObject = 0;
			} else {
				buildingObject = buildingObject->next;
			}
		}
		if (!selectedObject) {
			buildingObject = side->buildingHead;
			while (buildingObject) {
				if ((s4)buildingObject->building.health < gBuildingTemplateAttributes[buildingObject->building.type].hitPoints * kAIOverrideSellHealthRatio
					&& buildingObject->building.activityAge < 10) {
					selectedObject = buildingObject;
					buildingObject = 0;
				} else {
					buildingObject = buildingObject->next;
				}
			}
			if (!selectedObject) {
				u4 maximum = 0;
				for (buildingObject = side->buildingHead; buildingObject; buildingObject = buildingObject->next) {
					if (gBuildingTemplateAttributes[buildingObject->building.type].aiSellPriority > maximum) {
						selectedObject = buildingObject;
						maximum = gBuildingTemplateAttributes[buildingObject->building.type].aiSellPriority;
					}
				}
			}
		}
		if (selectedObject && !(selectedObject->building.flags & (BFLAGS_AISELLREQUESTED | BFLAGS_BUILDUPMASK | BFLAGS_SELLIMMEDIATE))) {
			ModelBuildingSell(fSide, selectedObject->index);
			selectedObject->building.flags |= BFLAGS_AISELLREQUESTED;
		}
	}
	fBuildingCashOverride = true;
	return false;
}

// 0x00422E60
bf CEnemyAI::InIconList(u1 type)
{
	AIDebugPrint("InIconList(AI)\n", 0);
	TSide *side = GetSide(fSide);
	for (u4 i = 0; i < side->unitIconCount; i++)
		if (side->unitIcons[i] == type)
			return true;
	return false;
}

// 0x00422EC0
void CEnemyAI::DealWithMCV(TUnit *unit)
{
	AIDebugPrint("DealWithMCV(AI)\n", 0);
	s4 x = unit->x / kMapTilePixels / kPositionOnePixel;
	s4 y = unit->y / kMapTilePixels / kPositionOnePixel;
	s4 searchX = x;
	s4 searchY = y;
	u1 direction = 0;
	u1 length = 1;
	u1 remaining = 1;
	if (CanIDeployMCVHere(x, y)) {
		KickUnitsOutofArea(x - 1, y - 1, x + 1, y + 1, unit);
		return;
	}
	while (length < 14) {
		searchX += gTileSearchOffsetsX[direction];
		searchY += gTileSearchOffsetsY[direction];
		if (CanIDeployMCVHere(searchX, searchY)) {
			ClearUnits();
			if (unit->state != esDestroyed) {
				unit->selectedGroup = true;
				fPlacementExclusionMinX = searchX - 1;
				fPlacementExclusionMaxX = searchX + 1;
				fPlacementExclusionMinY = searchY - 1;
				fPlacementExclusionMaxY = searchY + 1;
				GenerateUnitMoveOrder(fSide, searchX, searchY);
				/// #BUG Deployment enables concrete instead of the exclusion check, so defenders can enter the reserved area.
				fConcrete = true;
				KickUnitsOutofArea(searchX - 1, searchY - 1, searchX + 1, searchY + 1, unit);
			}
			return;
		}
		remaining--;
		if (remaining == 0) {
			length += gTileSearchLegGrowth[direction];
			remaining = length;
			direction = (direction + 1) & 3;
		}
	}
}

// 0x00423020
bf CEnemyAI::CanIDeployMCVHere(s4 x, s4 y)
{
	AIDebugPrint("CanIDeployMCVHere(AI)\n", 0);
	if (x < 2 || y < 2 || x > gGameMap.width - 2 || y > gGameMap.height - 2) return false;
	u4 flags;
	s4 column;
	for (s4 row = y - 1; row < y + 2; row++) {
		for (column = x - 1; column < x + 2; column++) {
			flags = gGameMap.map[column + gCellRows[row]].flags;
			if ((flags & (CFLAGS_BUILDABLE | CFLAGS_DRIVEABLE)) == (CFLAGS_BUILDABLE | CFLAGS_DRIVEABLE)) {
				if ((flags & CFLAGS_DEPLOYOCCUPIEDMASK) && (flags & kMapCellSideMask) != fSide) return false;
			} else {
				return false;
			}
		}
	}
	return true;
}

// 0x00423100
bf CEnemyAI::KickUnitsOutofArea(u1 minX, u1 minY, u1 maxX, u1 maxY, TUnit *excluded)
{
	AIDebugPrint("KickUnitsOutofArea(AI)\n", 0);
	u1 x, y;
	for (TObject *unitObject = GetSide(fSide)->unitHead; unitObject; unitObject = unitObject->next) {
		x = unitObject->unit.x / kMapTilePixels / kPositionOnePixel;
		y = unitObject->unit.y / kMapTilePixels / kPositionOnePixel;
		if (x >= minX && x <= maxX && y >= minY && y <= maxY && &unitObject->unit != excluded) {
			if (UnitCanMove(&unitObject->unit, 0) && (unitObject->unit.state == esWaiting || unitObject->unit.state == esGuarding)) {
				ClearUnits();
				unitObject->unit.selectedGroup = true;
				GetPlaceToMoveTo(minX - 1, minY - 1, maxX + 1, maxY + 1, 8, &x, &y);
				GenerateUnitMoveOrder(fSide, x, y);
				return true;
			}
		}
	}
	return false;
}

// 0x00423220
bf CEnemyAI::GetPlaceToMoveTo(u1 minX, u1 minY, u1 maxX, u1 maxY,
	u1 radius, u1 *x, u1 *y)
{
	AIDebugPrint("GetPlaceToMoveTo(AI)\n", 0);
	s4 searchX = *x;
	s4 searchY = *y;
	u1 direction = 0;
	u1 legLength = 1;
	u1 remaining = 1;
	while (legLength < 2 * radius + 2) {
		searchX += gTileSearchOffsetsX[direction];
		searchY += gTileSearchOffsetsY[direction];
		if (searchX >= 0 && searchY >= 0 && searchX < gGameMap.width && searchY < gGameMap.height &&
			(searchX < minX || searchY < minY || searchX > maxX || searchY > maxY) &&
			(gGameMap.map[searchX + gCellRows[searchY]].flags & (CFLAGS_DEPLOYOCCUPIEDMASK | CFLAGS_DRIVEABLE | CFLAGS_WALKABLE)) == (CFLAGS_DRIVEABLE | CFLAGS_WALKABLE)) {
            *x = searchX;
            *y = searchY;
			return true;
		}
		remaining--;
		if (remaining == 0) {
			legLength += gTileSearchLegGrowth[direction];
			remaining = legLength;
			direction = (direction + 1) & 3;
		}
	}
	/// #BUG At radius 127 or more the byte counter can wrap and keep the search running if no tile qualifies.
	return false;
}

// 0x00423360
bf CEnemyAI::SendNearestUnit(u1 group, u1 x, u1 y, s4 unused)
{
	AIDebugPrint("SendNearestUnit(AI)\n", 0);
	bf sent = false;
	u1 selectedInfantry = 0;
	TObject *unitObject = GetSide(fSide)->unitHead;
	u4 bestDistance = 0xFFFFF;
	TObject *selectedObject = 0;
	TUnit *unit;
	bf infantry;
	u4 distance;
	while (unitObject) {
		unit = &unitObject->unit;
		if (unit->aiGroup == group) {
			infantry = gUnitTemplateAttributes[unit->type].isInfantry;
			distance = GetSquaredTileDistanceFromUnit(unit, x, y);
			if ((distance < bestDistance && unit->state == esWaiting && infantry == selectedInfantry) || (infantry && !selectedInfantry)) {
				selectedObject = unitObject;
				selectedInfantry = infantry;
				bestDistance = distance;
			}
		}
		unitObject = unitObject->next;
	}
	if (selectedObject) {
		ClearUnits();
		SelectUnit(selectedObject->index);
		GenerateUnitMoveOrder(fSide, x, y);
		sent = true;
	}
	return sent;
}

// 0x00423440
bf CEnemyAI::SendSomeUnitsToAttackBuilding(u1 group, u1 unusedX, u1 unusedY, u2 index,
	u1 side, u1 selectionThreshold)
{
	AIDebugPrint("SendSomeUnitsToAttackBuilding(AI)\n", 0);
	bf orderIssued = false;
	s4 count = 0;
	ClearUnits();
	TUnit *unit;
	for (TObject *unitObject = GetSide(fSide)->unitHead; unitObject; unitObject = unitObject->next) {
		unit = &unitObject->unit;
#line 7182 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
		if (unit->aiGroup == group && Random(__FILE__, __LINE__) % 100 <= selectionThreshold) {
#line 3687 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
			count++;
			SelectUnit(unitObject->index);
		}
	}
	if (count) {
		GenerateUnitAttackBuildingOrder(fSide, side, index);
		orderIssued = true;
	}
	return orderIssued;
}

// 0x00423500
bf CEnemyAI::NoFriendlyUnits(u1 buildingType, u1 x, u1 y)
{
	AIDebugPrint("NoFriendlyUnits(AI)\n", 0);
	u4 bit = 1;
	u4 mask = gBuildingTemplateAttributes[buildingType].occupancyMask;
	bf clear = true;
	u1 column;
	u4 flags;
	for (u1 row = 0; row < kBuildingFootprintSide; row++) {
		for (column = 0; column < kBuildingFootprintSide; column++) {
			if ((mask & bit) && column + x < gGameMap.width && row + y < gGameMap.height) {
				flags = gGameMap.map[x + column + gCellRows[y + row]].flags;
				if ((flags & CFLAGS_BUILDABLE) && (flags & CFLAGS_DEPLOYOCCUPIEDMASK) && (flags & kMapCellSideMask) == fSide) clear = false;
			}
			bit *= 2;
		}
	}
	return clear;
}

// 0x004235E0
void CEnemyAI::TakeOver(void)
{
	AIDebugPrint("TakeOver(AI)\n", 0);
	TSide *side = GetSide(fSide);
	ActivateAI();
	u1 count = 0;
	u1 group = FindFirstFreeGroup();
	u1 x, y;
	TUnit *unit;
	for (TObject *unitObject = side->unitHead; unitObject; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (gUnitTemplateAttributes[unit->type].primaryWeapon == kNoWeapon || (unit->flags & (UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED))) {
			unit->aiGroup = kNoAIGroup;
		} else if (unit->blockFromX >= side->baseAreaMinX && unit->blockFromX <= side->baseAreaMaxX && unit->blockFromY >= side->baseAreaMinY && unit->blockFromY <= side->baseAreaMaxY) {
			unit->aiGroup = kNoAIGroup;
		} else {
			unit->aiGroup = group;
			count++;
			if (count >= 20) {
				fGroups[group].task = eAIGroupTaskRampaging;
				fGroups[group].currentStrength = GetGroupStrength(group, eAIGroupTaskRampaging);
				fGroups[group].operationState = 4;
				fGroups[group].operationAge = 0;
#line 7300 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
				fGroups[group].retargetAttemptsRemaining = (Random(__FILE__, __LINE__) & 63) + 1;
#line 3746 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
				fGroups[group].targetIndex = kNoPoolIndex;
				GetAveragePositionOfGroup(group, x, y);
				count = 0;
				fGroups[group].targetX = x;
				fGroups[group].targetY = y;
				fGroups[group].occupied = true;
				group = FindFirstFreeGroup();
			}
		}
	}
	fGroups[group].task = eAIGroupTaskRampaging;
	fGroups[group].currentStrength = GetGroupStrength(group, eAIGroupTaskRampaging);
	fGroups[group].operationState = 4;
	fGroups[group].operationAge = 0;
#line 7321 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
	fGroups[group].retargetAttemptsRemaining = (Random(__FILE__, __LINE__) & 63) + 1;
#line 3763 "C:\\MsDev\\Projects\\July2000\\code\\AI.cpp"
	fGroups[group].targetIndex = kNoPoolIndex;
	GetAveragePositionOfGroup(group, x, y);
	fGroups[group].targetX = x;
	fGroups[group].targetY = y;
}

// 0x004237A0
void CEnemyAI::ValidateGroupTarget(u1 group)
{
	if (fGroups[group].targetIndex != kNoPoolIndex) {
		TObject *unit = &GetSide(fGroups[group].targetSide)->objectArray[fGroups[group].targetIndex];
		if (unit->recordKind == eObjectKindUnit && (IsUnitOffGround(&unit->unit) ||
			gUnitTemplateAttributes[unit->unit.type].behavior == eUnitBehaviorSandworm || unit->unit.state == esDestroyed)) fGroups[group].targetIndex = kNoPoolIndex;
	}
}

// 0x00423820
s4 GetAIGroupRetargetBudget(void)
{
	return 10000;
}

// 0x00423830
void AIDebugPrint(const ch *text, s4 unused)
{
	if (gModelDebugChecksum) DebugLog(text, 0);
}

// 0x00423850
void CEnemyAI::CheckForBerserk(void)
{
	bf noBuildings = false;
	bf noCash, noHarvesters, noRefineries, noConyard;
	noCash = noHarvesters = noRefineries = noConyard = false;
	if ((gGameTicks & 7) != fSide) return;
	TSide *side = GetSide(fSide);
	if (fGoBerserk || !fPractice) return;
	if (side->buildingCounts[gTemplateGroupIDs.refinery] == 0) noRefineries = true;
	if (side->harvesterCount == 0) noHarvesters = true;
	if (side->primaryConyard == kNoPoolIndex && side->currentUnits[gTemplateGroupIDs.mcv] == 0) noConyard = true;
	if (side->primaryStarport == kNoPoolIndex && side->primaryLightFactory == kNoPoolIndex &&
		side->primaryHeavyFactory == kNoPoolIndex && side->primaryBarracks == kNoPoolIndex && side->fPrimaryHarkonnenPalace == kNoPoolIndex &&
		side->fPrimaryOrdosPalace == kNoPoolIndex && side->fPrimaryAtreidesPalace == kNoPoolIndex) noBuildings = true;
	u4 money = side->GetRealMoney();
	if (money < 400) noCash = true;
	if (noRefineries && noConyard && noCash) fGoBerserk = 1;
	if (noBuildings && noConyard) fGoBerserk = 1;
	if (noCash && (noHarvesters || noRefineries)) fGoBerserk = 1;
}

// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x8002B75C
s4 CEnemyAI::GetGroupUnitCount(u1 group)
{
	s4 count = 0;
	for (TObject *unitObject = GetSide(fSide)->unitHead; unitObject; unitObject = unitObject->next)
		if (unitObject->unit.aiGroup == group) count++;
	return count;
}
