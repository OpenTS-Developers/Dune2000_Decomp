/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "mission.h"
#include "ai.h"
#include "display.h"
#include "error.h"
#include "file.h"
#include "main.h"
#include "map.h"
#include "model.h"
#include "setup.h"
#include "side.h"
#include "uimanager.h"
#include "unit.h"
#include "world.h"
#include "winmain.h"
#include "network.h"
#include "sound.h"
#include "uiobject.h"
#include "memory.h"
#include "graphlib.h"

#include <memory.h>
#include <stdlib.h>
#include <string.h>

enum eMissionEventType
{
	eMissionEventDeploy = 0,
	eMissionEventReinforce = 1,
	eMissionEventAllegiance = 2,
	eMissionEventLeave = 3,
	eMissionEventBeserk = 4,
	eMissionEventPlaySound = 5,
	eMissionEventSetBuildRate = 6,
	eMissionEventSetAttackBuildingRate = 7,
	eMissionEventSetCash = 8,
	eMissionEventSetTech = 9,
	eMissionEventWin = 10,
	eMissionEventLose = 11,
	eMissionEventBloxFile = 12,
	eMissionEventAttribFile = 13,
	eMissionEventReveal = 14,
	eMissionEventShowTimer = 15,
	eMissionEventHideTimer = 16,
	eMissionEventShowMessage = 17,
	eMissionEventAddUnits = 18,
	eMissionEventSetFlag = 19,
	eMissionEventFileSetting = 20
};

enum eMissionPresenceSelection
{
	eMissionPresenceBuildings = 0,
	eMissionPresenceUnits = 1
};

enum eMissionDeployAction
{
	eMissionDeployGuard = 0,
	eMissionDeployAttack = 1,
	eMissionDeployRetreat = 2,
	eMissionDeployStay = 3,
	eMissionDeployEmpty = 4
};

enum eMissionPresenceMask
{
	MISSIONPRESENCEFLAGS_UNARMEDVEHICLESONLY = 0x01,
	MISSIONPRESENCEFLAGS_UNARMEDINFANTRYONLY = 0x02,
	MISSIONPRESENCEFLAGS_BOTH = 0x03
};

enum eMissionConditionType
{
	eMissionConditionBuildingExists = 0,
	eMissionConditionUnitExists = 1,
	eMissionConditionInterval = 2,
	eMissionConditionTimer = 3,
	eMissionConditionCasualties = 4,
	eMissionConditionBaseDestroyed = 5,
	eMissionConditionUnitsDestroyed = 6,
	eMissionConditionRevealed = 7,
	eMissionConditionHarvested = 8,
	eMissionConditionFlag = 9
};

enum eMissionTimerOperator
{
	eMissionTimerGreater = 0,
	eMissionTimerLess = 1,
	eMissionTimerEqual = 2,
	eMissionTimerMultiple = 3
};

enum eMissionAICommand
{
	eMissionAIFirstAttackBuildingDelay = 0,
	eMissionAITimeBetweenBuildingAttacks = 1,
	eMissionAIFirstAttackUnitDelay = 2,
	eMissionAITimeBetweenUnitAttacks = 3,
	eMissionAIAttackUnitStrength = 4,
	eMissionAIAttackBuildingStrength = 5,
	eMissionAIProtectStrength = 6,
	eMissionAIDefendStrength = 7,
	eMissionAISpeedWeight = 8,
	eMissionAIHPWeight = 9,
	eMissionAIFirePowerWeight = 10,
	eMissionAICashStash = 11,
	eMissionAIMorale = 12,
	eMissionAIAttackSidePriority = 13,
	eMissionAIUnitBuildPriority = 14,
	eMissionAIUnitRepairValue = 15,
	eMissionAIProtectUnit = 16,
	eMissionAIBuildingRepairValue = 17,
	eMissionAIDefendBuildingPriority = 18,
	eMissionAIAttackBuildingPriority = 19,
	eMissionAIMinBaseStrength = 20,
	eMissionAIMaxBaseStrength = 21,
	eMissionAIBaseDefenceRadius = 22,
	eMissionAIHarvestersPerRefinery = 23,
	eMissionAICarryallsPerRefinery = 24,
	eMissionAIRecogniseThreat = 25,
	eMissionAIMoraleModifier = 26,
	eMissionAIMaxMorale = 27,
	eMissionAIMinMorale = 28,
	eMissionAIAirliftPercentage = 29,
	eMissionAIUseIdealStrength = 30,
	eMissionAIUnitBuildRate = 31,
	eMissionAIRepairUnits = 32,
	eMissionAIRepairGuardingUnits = 33,
	eMissionAIBuildingRepairTicks = 34,
	eMissionAIUnitRepairTicks = 35,
	eMissionAIProtectTicks = 36,
	eMissionAIDefendTicks = 37,
	eMissionAIAirliftAndAttack = 38,
	eMissionAIBuildBuildingRate = 39,
	eMissionAIRebuildBuildings = 40,
	eMissionAITimeBeforeRebuilding = 41,
	eMissionAIAttackBuildingRandomPercentage = 42,
	eMissionAIBuildUnitRandomPercentage = 43,
	eMissionAITimingRandomPercentage = 44,
	eMissionAIGroupSizeRandomPercentage = 45,
	eMissionAIGuardBuildings = 46,
	eMissionAISquishInfantry = 47,
	eMissionAISquishRange = 48,
	eMissionAIMaxAttackUnitGroups = 49,
	eMissionAIMaxAttackBuildingGroups = 50,
	eMissionAIMaxProtectGroups = 51,
	eMissionAIMaxDefendGroups = 52,
	eMissionAIMaxGuardGroups = 53,
	eMissionAIBuildRatio = 54,
	eMissionAIMaxBuildings = 55,
	eMissionAIDefendArea = 56,
	eMissionAIDefendAreaTimeout = 57,
	eMissionAIEnablePractice = 58,
	eMissionAIBuyUnits = 59,
	eMissionAIUpgradeBuildings = 60,
	eMissionAIDefaultBuildingRepairValue = 61,
	eMissionAIDefaultUnitRepairValue = 62,
	eMissionAIIR = 63,
	eMissionAIGuardGroupSize = 64,
	eMissionAIDontSell = 65,
	eMissionAIFreePercentage = 66,
	eMissionAIEmergencyBuildRate = 67,
	eMissionAISpecialWeaponDelay = 68,
	eMissionAICommandNotFound = 69
};

enum eMissionVariableKey
{
	eMissionVariableHarvestUnloadDelay = 0,
	eMissionVariableHarvestBlobValue = 1,
	eMissionVariableHarvestLoadSpiceDelay = 2,
	eMissionVariableStarportUpdateDelay = 3,
	eMissionVariableStarportStockIncreaseDelay = 4,
	eMissionVariableStarportStockIncreaseProb = 5,
	eMissionVariableStarportCostVariationPercent = 6,
	eMissionVariableStarportFrigateDelay = 7,
	eMissionVariableRefineryExplosionOffsetX = 8,
	eMissionVariableRefineryExplosionOffsetY = 9,
	eMissionVariableHarvesterDriveDistance = 10,
	eMissionVariableRepairDriveDistance = 11,
	eMissionVariableBuildingRepairValue = 12,
	eMissionVariableUnitRepairValue = 13,
	eMissionVariableSinglePlayerDelay = 14,
	eMissionVariableNumberOfFremen = 15,
	eMissionVariableSandWormAppetite = 16,
	eMissionVariableSandWormInitialSleep = 17,
	eMissionVariableSandWormFedSleep = 18,
	eMissionVariableSandWormShotSleep = 19,
	eMissionVariableNumberOfCrates = 20,
	eMissionVariableCratesPerPlayer = 21,
	eMissionVariableDevastatorExplodeDelay = 22,
	eMissionVariableIgnoreDistance = 23,
	eMissionVariableCrateCash = 24,
	eMissionVariableShowWarnings = 25,
	eMissionVariableDeathHandAccuracy = 26
};

enum eMissionSectionType
{
	eMissionSectionMission = 0,
	eMissionSectionAI = 1,
	eMissionSectionEvents = 2,
	eMissionSectionEnd = 3
};

// 0x006B63C8
bf gMissionGameOver = false;

// 0x006B63CC
u1 gMissionConditionEventCount = 0;

// 0x006B63D0
ch gMissionConditionNames[kMissionConditionNameCount][kMissionConditionNameBytes] = {0};

// 0x006B7050
bf gMissionHumanSidePresent = false;

// 0x006B7058
TMissionEvent gMissionConditionEvents[kMaxMissionEvents] = {0};

// 0x006B8258
u1 gMissionSidePresenceFlags[kMaxSides] = {0};

// 0x006B8260
u1 gMissionConditionCount = 0;

// 0x006B8268
bf gUnitsExist[kMaxSides] = {0};

// 0x006B8270
s4 gMissionTimerTicks = 0;

// 0x006B8274
bf gWin = false;

// 0x006B8278
bf gLose = false;

// 0x006B8280
TMissionCondition gMissionConditions[kMaxMissionConditions] = {0};

// 0x006B87C0
bf gBuildingsExist[kMaxSides] = {0};

// 0x006B87C8
TMissionSettings gMissionSettings = {0};

// 0x006B8818
TMissionVariables gMissionVariables = {0};

// 0x006B8868
TMissionTechPosition gMissionTechPositions[10][10] = {0};

LAYOUT_CHECK(MissionEventSizeCheck, sizeof(TMissionEvent) == 0x48);
LAYOUT_CHECK(MissionEventTypeCheck, offsetof(TMissionEvent, type) == 0x0D);
LAYOUT_CHECK(MissionEventConditionsCheck, offsetof(TMissionEvent, conditionIndices) == 0x13);
LAYOUT_CHECK(MissionEventNegationCheck, offsetof(TMissionEvent, conditionNegated) == 0x21);
LAYOUT_CHECK(MissionEventUnitsCheck, offsetof(TMissionEvent, unitTypes) == 0x2F);
LAYOUT_CHECK(MissionEventTextCheck, offsetof(TMissionEvent, textId) == 0x44);
LAYOUT_CHECK(MissionConditionLayoutCheck, sizeof(TMissionCondition) == 0x1C && offsetof(TMissionCondition, value) == 8);
LAYOUT_CHECK(MissionConditionFieldsCheck, offsetof(TMissionCondition, currentTimer) == 4 && offsetof(TMissionCondition, x) == 0x0C &&
	offsetof(TMissionCondition, y) == 0x10 && offsetof(TMissionCondition, casualtyRatio) == 0x14 && offsetof(TMissionCondition, side) == 0x18 &&
	offsetof(TMissionCondition, type) == 0x19 && offsetof(TMissionCondition, buildingType) == 0x1A &&
	offsetof(TMissionCondition, unitTypeOrTimerOperator) == 0x1B);
LAYOUT_CHECK(MissionSettingsLayoutCheck, sizeof(TMissionSettings) == 0x50 && offsetof(TMissionSettings, cash) == 8);
LAYOUT_CHECK(MissionTechPositionLayoutCheck, sizeof(TMissionTechPosition) == 5 && offsetof(TMissionTechPosition, spawnOffsetX) == 3 &&
	offsetof(TMissionTechPosition, spawnOffsetY) == 4 && sizeof(gMissionTechPositions[0]) == 50);
LAYOUT_CHECK(MissionSerializedOwnerViewsCheck, sizeof(CEnemyAI) * 8 == 0xEDC0 && sizeof(TDisplayMessageData) == 0x2B4 &&
	offsetof(TSide, fHouseID) == 0x24253 && sizeof(((TSide *)0)->fHouseID) == 1);
LAYOUT_CHECK(MissionAIRawViewsCheck, offsetof(CEnemyAI, fMinBaseStrength) == 0xF48 && sizeof(((CEnemyAI *)0)->fMinBaseStrength) == 4 &&
	offsetof(CEnemyAI, fMaxBaseStrength) == 0xF4C && sizeof(((CEnemyAI *)0)->fMaxBaseStrength) == 4 &&
	offsetof(CEnemyAI, fAttackSidePriority) == 0x19ED && sizeof(((CEnemyAI *)0)->fAttackSidePriority) == 8 &&
	offsetof(CEnemyAI, fRecogniseThreatEnabled) == 0x1D06 && offsetof(CEnemyAI, fBaseDefenceAreaIndex) == 0x1D52 &&
	sizeof(((CEnemyAI *)0)->fBaseDefenceAreaIndex) == 1 && offsetof(CEnemyAI, fDefenceAreas) == 0x1D54 &&
	sizeof(((CEnemyAI *)0)->fDefenceAreas) == 0x64 && sizeof(s4) == 4);
LAYOUT_CHECK(MissionVariablesLayoutCheck, sizeof(TMissionVariables) == 0x50 && offsetof(TMissionVariables, numberOfFremen) == 0x3C &&
	offsetof(TMissionVariables, ignoreDistance) == 0x44 && offsetof(TMissionVariables, crateCash) == 0x48 &&
	offsetof(TMissionVariables, showWarnings) == 0x4C && offsetof(TMissionVariables, deathHandAccuracy) == 0x4D);
LAYOUT_CHECK(MissionPrimitiveWidthsCheck, sizeof(s4) == 4 && sizeof(u4) == 4 && sizeof(float) == 4 &&
	sizeof(((TMissionEvent *)0)->conditionIndices[0]) == 1 && sizeof(((TMissionEvent *)0)->conditionNegated[0]) == 1 &&
	sizeof(((TMissionCondition *)0)->unitTypeOrTimerOperator) == 1);
LAYOUT_CHECK(MissionEventPayloadGeometryCheck, offsetof(TMissionEvent, x) == 0 && offsetof(TMissionEvent, y) == 4 &&
	offsetof(TMissionEvent, value) == 8 && offsetof(TMissionEvent, conditionCount) == 0x0C && offsetof(TMissionEvent, unitCount) == 0x0E &&
	offsetof(TMissionEvent, side) == 0x0F && offsetof(TMissionEvent, otherSide) == 0x10 && offsetof(TMissionEvent, allegiance) == 0x11 &&
	offsetof(TMissionEvent, deployAction) == 0x12 && sizeof(((TMissionEvent *)0)->conditionIndices) == 14 &&
	sizeof(((TMissionEvent *)0)->conditionNegated) == 14 && sizeof(((TMissionEvent *)0)->unitTypes) == 20 &&
	offsetof(TMissionEvent, unitTypes) + sizeof(((TMissionEvent *)0)->unitTypes) == 0x43 && offsetof(TMissionEvent, textId) == 0x44);
LAYOUT_CHECK(MissionSettingsOpaqueGeometryCheck, sizeof(((TMissionSettings *)0)->tech) == 8 &&
	sizeof(((TMissionSettings *)0)->cash) == 32 && offsetof(TMissionSettings, unknown0028) == 0x28 &&
	sizeof(((TMissionSettings *)0)->unknown0028) == 0x28);
LAYOUT_CHECK(MissionVariablesDwordGeometryCheck, offsetof(TMissionVariables, harvestUnloadDelay) == 0 &&
	offsetof(TMissionVariables, harvestBlobValue) == 4 && offsetof(TMissionVariables, harvestLoadSpiceDelay) == 8 &&
	offsetof(TMissionVariables, starportUpdateDelay) == 0x0C && offsetof(TMissionVariables, starportStockIncreaseDelay) == 0x10 &&
	offsetof(TMissionVariables, starportStockIncreaseProb) == 0x14 && offsetof(TMissionVariables, starportCostVariationPercent) == 0x18 &&
	offsetof(TMissionVariables, starportFrigateDelay) == 0x1C && offsetof(TMissionVariables, refineryExplosionOffsetX) == 0x20 &&
	offsetof(TMissionVariables, refineryExplosionOffsetY) == 0x24 && offsetof(TMissionVariables, harvesterDriveDistance) == 0x28 &&
	offsetof(TMissionVariables, repairDriveDistance) == 0x2C && offsetof(TMissionVariables, buildingRepairValue) == 0x30 &&
	offsetof(TMissionVariables, unitRepairValue) == 0x34 && offsetof(TMissionVariables, singlePlayerDelay) == 0x38);
LAYOUT_CHECK(MissionVariablesByteGeometryCheck, offsetof(TMissionVariables, sandWormAppetite) == 0x3D &&
	offsetof(TMissionVariables, sandWormInitialSleep) == 0x3E && offsetof(TMissionVariables, sandWormFedSleep) == 0x3F &&
	offsetof(TMissionVariables, sandWormShotSleep) == 0x40 && offsetof(TMissionVariables, numberOfCrates) == 0x41 &&
	offsetof(TMissionVariables, cratesPerPlayer) == 0x42 && offsetof(TMissionVariables, devastatorExplodeDelay) == 0x43 &&
	offsetof(TMissionVariables, deathHandAccuracy) + sizeof(((TMissionVariables *)0)->deathHandAccuracy) == 0x4E);
LAYOUT_CHECK(MissionSerialisedGeometryCheck, sizeof(TMissionCondition) * 48 == 0x540 && sizeof(TMissionEvent) * 64 == 0x1200 &&
	sizeof(TMissionTechPosition) * 10 * 10 == 500 && offsetof(TMissionTechPosition, atreidesUnit) == 0 &&
	offsetof(TMissionTechPosition, harkonnenUnit) == 1 && offsetof(TMissionTechPosition, ordosUnit) == 2);

// 0x004E14E0
ch gMissionDeployActionNames[5][32] =
{
	"GUARD",
	"ATTACK",
	"RETREAT",
	"STAY",
	""
};

// 0x004E1580
ch gMissionAllegianceNames[3][32] =
{
	"FRIENDLY",
	"HOSTILE",
	"NEUTRAL"
};

// 0x004E15E0
ch gMissionSectionNames[4][20] =
{
	"[MISSION]",
	"[AI]",
	"[EVENTS]",
	"[END]"
};

// 0x004E1630
ch gMissionSideNames[kMaxSides][32] =
{
	"ATREIDES",
	"HARKONNEN",
	"ORDOS",
	"EMPEROR",
	"FREMEN",
	"SMUGGLER",
	"MERCENARY",
	"OTHER"
};

// 0x004E1730
ch gMissionConditionTypeNames[10][32] =
{
	"BUILDINGEXISTS",
	"UNITEXISTS",
	"INTERVAL",
	"TIMER",
	"CASUALTIES",
	"BASEDESTROYED",
	"UNITSDESTROYED",
	"REVEALED",
	"HARVESTED",
	"FLAG"
};

// 0x004E1870
ch gMissionEventNames[21][32] =
{
	"DEPLOY",
	"REINFORCE",
	"ALLEGIANCE",
	"LEAVE",
	"BESERK",
	"PLAYSOUND",
	"SETBUILDRATE",
	"SETATTACKBUILDINGRATE",
	"SETCASH",
	"SETTECH",
	"WIN",
	"LOSE",
	"BLOXFILE",
	"ATTRIBFILE",
	"REVEAL",
	"SHOWTIMER",
	"HIDETIMER",
	"SHOWMESSAGE",
	"ADDUNITS",
	"SETFLAG",
	""
};

// 0x004E1B10
ch gMissionAITaskNames[kAIGroupTaskCount][32] =
{
	"NoPurpose",
	"Base",
	"Guarding",
	"Protect",
	"Defend",
	"AttackBuilding",
	"AttackUnit",
	"GuardBuilding",
	"Harvesters",
	"Carryalls",
	"Returning",
	"Repair",
	"TempGuard",
	"Deploying",
	"Rampaging",
	"DefendArea",
	"",
	"",
	""
};

// 0x004E1D70
ch gMissionAIJobNames[9][32] =
{
	"NoJob",
	"RepairBuildings",
	"RepairUnits",
	"BuildHarvesters",
	"BuildCarryalls",
	"BuildBuildings",
	"BuildUnits",
	"",
	""
};

// 0x004E1E90
ch gMissionAICommandNames[69][32] =
{
	"FirstAttackBuildingDelay",
	"TimeBetweenBuildingAttacks",
	"FirstAttackUnitDelay",
	"TimeBetweenUnitAttacks",
	"AttackUnitStrength",
	"AttackBuildingStrength",
	"ProtectStrength",
	"DefendStrength",
	"SpeedWeight",
	"HPWeight",
	"FirePowerWeight",
	"CashStash",
	"Morale",
	"AttackSidePriority",
	"UnitBuildPriority",
	"UnitRepairValue",
	"ProtectUnit",
	"BuildingRepairValue",
	"DefendBuildingPriority",
	"AttackBuildingPriority",
	"MinBaseStrength",
	"MaxBaseStrength",
	"BaseDefenceRadius",
	"HarvestersPerRefinery",
	"CarryallsPerRefinery",
	"RecogniseThreat",
	"MoraleModifier",
	"MaxMorale",
	"MinMorale",
	"AirliftPercentage",
	"UseIdealStrength",
	"UnitBuildRate",
	"RepairUnits",
	"RepairGuardingUnits",
	"BuildingRepairTicks",
	"UnitRepairTicks",
	"ProtectTicks",
	"DefendTicks",
	"AirliftAndAttack",
	"BuildBuildingRate",
	"RebuildBuildings",
	"TimeBeforeRebuilding",
	"AttackBuildingRandomPercentage",
	"BuildUnitRandomPercentage",
	"TimingRandomPercentage",
	"GroupSizeRandomPercentage",
	"GuardBuildings",
	"SquishInfantry",
	"SquishRange",
	"MaxAttackUnitGroups",
	"MaxAttackBuildingGroups",
	"MaxProtectGroups",
	"MaxDefendGroups",
	"MaxGuardGroups",
	"BuildRatio",
	"MaxBuildings",
	"DefendArea",
	"DefendAreaTimeout",
	"EnablePractice",
	"BuyUnits",
	"UpgradeBuildings",
	"DefaultBuildingRepairValue",
	"DefaultUnitRepairValue",
	"IR",
	"GuardGroupSize",
	"DontSell",
	"FreePercentage",
	"EmergencyBuildRate",
	"SpecialWeaponDelay"
};

// 0x004E2730
ch gMissionVariableNames[27][32] =
{
	"harvestUnloadDelay",
	"harvestBlobValue",
	"harvestLoadSpiceDelay",
	"starportUpdateDelay",
	"starportStockIncreaseDelay",
	"starportStockIncreaseProb",
	"starportCostVariationPercent",
	"starportFrigateDelay",
	"refineryExplosionOffsetX",
	"refineryExplosionOffsetY",
	"HarvesterDriveDistance",
	"RepairDriveDistance",
	"BuildingRepairValue",
	"UnitRepairValue",
	"SinglePlayerDelay",
	"NumberOfFremen",
	"SandWormAppetite",
	"SandWormInitialSleep",
	"SandWormFedSleep",
	"SandWormShotSleep",
	"NumberOfCrates",
	"CratesPerPlayer",
	"DevastatorExplodeDelay",
	"IgnoreDistance",
	"CrateCash",
	"ShowWarnings",
	"DeathHandAccuracy"
};

// 0x0044F770
void InitializeMissionSideState(void)
{
	for (u1 index = 0; index < kMaxSides * 2; index++) {
		RecountMissionSidePresence(index / 2, index & eMissionPresenceUnits);
	}
}

// 0x0044F790
void ReadMission(void)
{
	FILE *file;
	u1 side;
	ch filename[200];
	ch houses[3] = {'A', 'H', 'O'};
	for (u1 house = 0; house < 3; house++) {
		for (u1 mission = 1; mission < 10; mission++) {
			for (u1 variant = 1; variant < 3; variant++) {
				for (side = 0; side < kMaxSides; side++) {
					gAIArray[side].InitAI(side);
				}
				for (side = 0; side < kMaxSides; side++) {
					gSideHouseIDs[side] = side;
				}
				sprintf(filename, "%c%dV%d.mis", houses[house], mission, variant);
				if (gGameType == GameTypeCampaign) {
					file = FileOpen(filename, "rt", gMISSIONS_FOR_ONE_PLAYER_RES_PATH);
				} else {
					file = FileOpen(filename, "rt", gMAPS_RES_PATH);
				}
				if (file) {
					FileClose(file);
					LoadMission(filename);
				}
			}
		}
	}
	for (side = 0; side < kMaxSides; side++) {
		gAIArray[side].InitAI(side);
	}
}

// 0x0044F8E0
void LoadMission(const ch *filename)
{
	ch path[200];
	ch line[450];
	ch value[450];
	FILE *file;
	u1 section;
	u4 offset;
	gLose = false;
	gWin = false;
	if (!gUseBinaryMapFiles) {
		sprintf(path, "%s", filename);
		gMissionConditionEventCount = 0;
		gMissionConditionCount = 0;
		gMissionTimerTicks = kMissionTimerDisabled;
		wsprintfA(gMissionBloxFileName, "%s", "Bloxbgbs");
		wsprintfA(gMissionAttribFileName, "%s", "tileatr3");
		memset(gMissionConditionEvents, 0, sizeof(gMissionConditionEvents));
		memset(gMissionConditions, 0, sizeof(gMissionConditions));
		for (u1 first = 0; first < kMaxSides; first++) {
			for (u1 second = 0; second < kMaxSides; second++) {
				if (first == second)
					gDiplomacy[first][second] = eSideDiplomacyFriendly;
				else
					gDiplomacy[first][second] = eSideDiplomacyHostile;
			}
		}
		/// #DECOMP Only the low byte of the last cash amount is cleared here.
        *(u1 *)&gMissionSettings.cash[7] = 0;
		if (!gIsNetworkGame && gGameType != GameTypeSkirmish) {
			for (u1 side = 0; side < kMaxSides; side++) {
				gMissionSettings.tech[side] = 0;
				gMissionSettings.cash[side] = 0;
			}
		}
		if (gGameType == GameTypeCampaign)
			file = FileOpen(path, "rt", gMISSIONS_FOR_ONE_PLAYER_RES_PATH);
		else
			file = FileOpen(path, "rt", gMAPS_RES_PATH);
		if (file) {
			while (FileGetNextLine(file, line, sizeof(line))) {
				offset = 0;
				ReadValueInLine(line, value, sizeof(value), &offset);
				section = GetTypeIndex(value, gMissionSectionNames[0], ARRAY_SIZE(gMissionSectionNames), sizeof(gMissionSectionNames[0]));
				switch (section) {
					case eMissionSectionMission:
						ReadMissionSection(file);
						break;
					case eMissionSectionAI:
						ReadAISection(file);
						break;
					case eMissionSectionEvents:
						if (gIsNetworkGame || gGameType == GameTypeSkirmish) {
							DebugFatal("Mission.cpp", "Shouldn't have events in MP map");
						}
						ReadEventsSection(file);
						break;
					default:
						DebugFatal("Mission.CPP", "LoadObjectives():  Unknown header (%s)", line);
						break;
				}
			}
			FileClose(file);
		}
		/// #BUG A failed text open can still replace the binary mission with the current settings.
		sprintf(path, "_%s", filename);
		if (gGameType == GameTypeCampaign)
			file = FileOpen(path, "wb", gMISSIONS_FOR_ONE_PLAYER_RES_PATH);
		else
			file = FileOpen(path, "wb", gMAPS_RES_PATH);
		if (file) {
			FileWrite(&gMissionSettings, 1, sizeof(TMissionSettings), file);
			FileWrite(gSideHouseIDs, 1, sizeof(gSideHouseIDs), file);
			FileWrite(gAIArray, 1, sizeof(gAIArray), file);
			FileWrite(gDiplomacy, 1, sizeof(gDiplomacy), file);
			FileWrite(gMissionConditionEvents, 1, sizeof(gMissionConditionEvents), file);
			FileWrite(gMissionConditions, 1, sizeof(gMissionConditions), file);
			FileWrite(gMissionBloxFileName, 1, sizeof(gMissionBloxFileName), file);
			FileWrite(gMissionAttribFileName, 1, sizeof(gMissionAttribFileName), file);
			FileWrite(&gMissionConditionEventCount, 1, 1, file);
			FileWrite(&gMissionConditionCount, 1, 1, file);
			FileWrite(&gMissionTimerTicks, 1, sizeof(gMissionTimerTicks), file);
			FileWrite(&gMessageData, sizeof(gMessageData), 1, file);
			FileClose(file);
		}
	} else {
		sprintf(path, "_%s", filename);
		if (gGameType == GameTypeCampaign)
			file = FileOpen(path, "rb", gMISSIONS_FOR_ONE_PLAYER_RES_PATH);
		else
			file = FileOpen(path, "rb", gMAPS_RES_PATH);
		if (!file) {
			FileFatal(path, false);
		} else {
			u1 savedRemap[kMaxSides];
			u4 savedCash;
			if (gGameType == GameTypeSkirmish || gIsNetworkGame) {
				for (u4 i = 0; i < kMaxSides; i++) {
					savedRemap[i] = gSideHouseIDs[i];
				}
				savedCash = gMissionSettings.cash[gSideId];
			}
			FileRead(&gMissionSettings, 1, sizeof(TMissionSettings), file);
			FileRead(gSideHouseIDs, 1, sizeof(gSideHouseIDs), file);
			FileRead(gAIArray, 1, sizeof(gAIArray), file);
			FileRead(gDiplomacy, 1, sizeof(gDiplomacy), file);
			FileRead(gMissionConditionEvents, 1, sizeof(gMissionConditionEvents), file);
			FileRead(gMissionConditions, 1, sizeof(gMissionConditions), file);
			FileRead(gMissionBloxFileName, 1, sizeof(gMissionBloxFileName), file);
			FileRead(gMissionAttribFileName, 1, sizeof(gMissionAttribFileName), file);
			FileRead(&gMissionConditionEventCount, 1, 1, file);
			FileRead(&gMissionConditionCount, 1, 1, file);
			FileRead(&gMissionTimerTicks, 1, sizeof(gMissionTimerTicks), file);
			FileRead(&gMessageData, sizeof(gMessageData), 1, file);
			FileClose(file);
#if DUNE_PATCH > 103
			if (gGameType != GameTypeCampaign) {
				if (!strcmpi(gNetMap, "2Play11")) {
					strcpy(gMissionBloxFileName, "Bloxtree");
					strcpy(gMissionAttribFileName, "tileatr1");
				} else if (!strcmpi(gNetMap, "2Play13")) {
					strcpy(gMissionBloxFileName, "Bloxxmas");
					strcpy(gMissionAttribFileName, "tileatr7");
				} else if (!strcmpi(gNetMap, "2Play12")) {
					strcpy(gMissionBloxFileName, "Bloxbase");
					strcpy(gMissionAttribFileName, "tileatr2");
				} else if (!strcmpi(gNetMap, "4Play9")) {
					strcpy(gMissionBloxFileName, "Bloxxmas");
					strcpy(gMissionAttribFileName, "tileatr7");
				} else if (!strcmpi(gNetMap, "6Play3")) {
					strcpy(gMissionBloxFileName, "Bloxwast");
					strcpy(gMissionAttribFileName, "tileatr4");
				} else if (!strcmpi(gNetMap, "4Play10")) {
					strcpy(gMissionBloxFileName, "Bloxxmas");
					strcpy(gMissionAttribFileName, "tileatr7");
				} else if (!strcmpi(gNetMap, "6Play4")) {
					strcpy(gMissionBloxFileName, "Bloxxmas");
					strcpy(gMissionAttribFileName, "tileatr7");
				} else if (!strcmpi(gNetMap, "6Play5")) {
					strcpy(gMissionBloxFileName, "Bloxxmas");
					strcpy(gMissionAttribFileName, "tileatr7");
				} else if (!strcmpi(gNetMap, "2Play14")) {
					strcpy(gMissionBloxFileName, "Bloxxmas");
					strcpy(gMissionAttribFileName, "tileatr7");
				} else if (!strcmpi(gNetMap, "4Play8")) {
					strcpy(gMissionBloxFileName, "Bloxxmas");
					strcpy(gMissionAttribFileName, "tileatr7");
				}
			}
#endif
			if (gGameType == GameTypeSkirmish || gIsNetworkGame) {
				for (u4 i = 0; i < kMaxSides; i++) {
					gSideHouseIDs[i] = savedRemap[i];
				}
			}
			if (gIsNetworkGame) {
				for (u1 side = 0; side < gTotalPlayers; side++) {
					gMissionSettings.cash[side] = gNetStartingCredits;
				}
			} else if (gGameType == GameTypeSkirmish) {
				/// #BUG The skirmish player receives gNetStartingCredits even after restoring the saved cash here.
				gMissionSettings.cash[gSideId] = savedCash;
			}
		}
	}
	if (gIsNetworkGame || gGameType == GameTypeSkirmish) {
		for (u1 side = 0; side < kMaxSides; side++) {
			gMissionSettings.tech[side] = gNetTechLevel;
			gMissionSettings.cash[side] = gNetStartingCredits;
			if (gSideId != side && gGameType == GameTypeSkirmish) {
				gMissionSettings.cash[side] = 7000;
				if (gDifficultyLevel == 1) {
					gMissionSettings.cash[side] = 10500;
				} else if (gDifficultyLevel == 2) {
					gMissionSettings.cash[side] = 14000;
				}
			}
		}
	}
	for (u1 side = 0; side < kMaxSides; side++) {
		GetSide(side)->fHouseID = gSideHouseIDs[side];
	}
	if (!gIsNetworkGame && gGameType != GameTypeSkirmish) {
		for (u4 i = 0; i < kMaxSides; i++) {
			gSideColourIDs[i] = gSideHouseIDs[i];
		}
	}
}

// 0x004500D0
bf ReadMissionSection(FILE *file)
{
	bf reachedEnd = false;
	u4 offset = 0;
	TMissionEvent event;
	ch line[450];
	ch value[450];
	while (!reachedEnd) {
		bf done = false;
		while (!done) {
			if (!FileGetNextLine(file, line, sizeof(line))) {
				DebugFatal("Mission.CPP", "Unexpected End-of-file");
			}
			offset = 0;
			ReadValueInLine(line, value, sizeof(value), &offset);
			/// #DECOMP Only the low byte of the comparison result is tested.
			if (!(u1)strcmpi(gMissionSectionNames[eMissionSectionEnd], value)) {
				done = true;
				reachedEnd = true;
			}
			else {
				ReadEvent(&event, line, file);
				HandleEvent(&event);
			}
		}
	}
	return reachedEnd;
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void ReadTaskIndex(ch *line, ch *token, u4 *offset, u1 *index)
{
	ReadValueInLine(line, token, 450, offset);
    *index = GetTypeIndex(token, gMissionAITaskNames[0], ARRAY_SIZE(gMissionAITaskNames), sizeof(gMissionAITaskNames[0]));
	if (*index == kAIGroupTaskCount) {
		DebugFatal("MISSION.CPP", "Unknown group type [%s]", token);
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void ReadUnitIndex(ch *line, ch *token, u4 *offset, u1 *index)
{
	ReadValueInLine(line, token, 450, offset);
    *index = GetTypeIndex(token, gUnitResourceNames[0], kMaxAllowableUnitTypes, sizeof(gUnitResourceNames[0]));
	if (*index == kMaxAllowableUnitTypes) {
		DebugFatal("MISSION.CPP", "Unknown unit [%s]", token);
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void ReadBuildingIndex(ch *line, ch *token, u4 *offset, u1 *index)
{
	ReadValueInLine(line, token, 450, offset);
    *index = GetTypeIndex(token, gBuildingResourceNames[0], kMaxAllowableBuildingTypes, sizeof(gBuildingResourceNames[0]));
	if (*index == kMaxAllowableBuildingTypes) {
		DebugFatal("MISSION.CPP", "Unknown building [%s]", token);
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline u1 ReadSide(ch *line, ch *token, u4 *offset)
{
	ReadValueInLine(line, token, 450, offset);
	return GetTypeIndex(token, gMissionSideNames[0], ARRAY_SIZE(gMissionSideNames), sizeof(gMissionSideNames[0]));
}

// NO_OUT_OF_LINE_COUNTERPART
static inline s4 ReadNumber(ch *line, ch *token, u4 *offset)
{
	ReadValueInLine(line, token, 450, offset);
	return ReadValue(token);
}

// NO_OUT_OF_LINE_COUNTERPART
static inline s4 ReadAssignedNumber(ch *line, ch *token, u4 *offset)
{
	ReadValueInLine(line, token, 450, offset);
	if (strcmpi(token, "=")) {
		DebugFatal("MISSION.CPP", "= expected");
	}
	return ReadNumber(line, token, offset);
}

// 0x004501A0
bf ReadAISection(FILE *file)
{
	bf atEnd = false;
	CEnemyAI *ai = &gAIArray[0];
	u4 offset;
	u1 command;
	u1 index;
	ch value[450];
	ch line[450];
	ch name[450];
	while (!atEnd) {
		offset = 0;
		if (!FileGetNextLine(file, line, sizeof(line))) {
			atEnd = true;
		}
		else {
			ReadValueInLine(line, value, sizeof(value), &offset);
			if (!strcmpi(value, "[end]")) {
				atEnd = true;
			} else if (value[0] == '{') {
				ParseName(value, name);
				command = GetTypeIndex(name, gMissionSideNames[0], ARRAY_SIZE(gMissionSideNames), sizeof(gMissionSideNames[0]));
				if (command == kMaxSides) {
					DebugFatal("MISSION.CPP", "READAI: side doesn't exist (%s)", value);
				}
				else {
					ai = &gAIArray[command];
					ai->fIsAI = true;
				}
			}
			else {
				command = GetTypeIndex(value, gMissionAICommandNames[0], ARRAY_SIZE(gMissionAICommandNames), sizeof(gMissionAICommandNames[0]));
				switch (command) {
					case eMissionAIFirstAttackBuildingDelay:
					{
						ai->fFirstAttackBuildingDelay = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAITimeBetweenBuildingAttacks:
					{
						ai->fTimeBetweenBuildingAttacks = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIAttackBuildingStrength:
					{
						ai->fAttackBuildingStrength = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIProtectStrength:
					{
						ai->fProtectStrength = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIDefendStrength:
					{
						ai->fDefendStrength = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAISpeedWeight:
					{
						ReadTaskIndex(line, value, &offset, &index);
						ReadValueInLine(line, value, sizeof(value), &offset);
						if (strcmpi(value, "=")) {
							DebugFatal("MISSION.CPP", "= expected");
						}
						ReadValueInLine(line, value, sizeof(value), &offset);
						ai->fSpeedWeight[index] = ReadFloat(value);
						break;
					}
					case eMissionAIHPWeight:
					{
						ReadTaskIndex(line, value, &offset, &index);
						ReadValueInLine(line, value, sizeof(value), &offset);
						if (strcmpi(value, "=")) {
							DebugFatal("MISSION.CPP", "= expected");
						}
						ReadValueInLine(line, value, sizeof(value), &offset);
						ai->fHPWeight[index] = ReadFloat(value);
						break;
					}
					case eMissionAIFirePowerWeight:
					{
						ReadTaskIndex(line, value, &offset, &index);
						ReadValueInLine(line, value, sizeof(value), &offset);
						if (strcmpi(value, "=")) {
							DebugFatal("MISSION.CPP", "= expected");
						}
						ReadValueInLine(line, value, sizeof(value), &offset);
						ai->fFirePowerWeight[index] = ReadFloat(value);
						break;
					}
					case eMissionAICashStash:
					{
						ReadValueInLine(line, value, sizeof(value), &offset);
						index = GetTypeIndex(value, gMissionAIJobNames[0], ARRAY_SIZE(gMissionAIJobNames), sizeof(gMissionAIJobNames[0]));
						if (index == ARRAY_SIZE(gMissionAIJobNames)) {
							DebugFatal("MISSION.CPP", "Unknown group type [%s]", value);
						}
						ai->fCashStash[index] = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIMorale:
					{
						ReadTaskIndex(line, value, &offset, &index);
						ai->fMorale[index] = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIAttackSidePriority:
					{
						index = ReadSide(line, value, &offset);
						/// #BUG An unknown side returns 8, passes this test and writes past fAttackSidePriority.
						if (index == 19) {
							DebugFatal("MISSION.CPP", "Unknown side [%s]", value);
						}
						ai->fAttackSidePriority[index] = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIUnitBuildPriority:
					{
						ReadUnitIndex(line, value, &offset, &index);
						ReadValueInLine(line, value, sizeof(value), &offset);
						if (strcmpi(value, "=")) {
							DebugFatal("MISSION.CPP", "= expected");
						}
						ReadValueInLine(line, value, sizeof(value), &offset);
						ai->fUnitBuildPriority[index] = ReadFloat(value);
						break;
					}
					case eMissionAIUnitRepairValue:
					{
						ReadUnitIndex(line, value, &offset, &index);
						ReadValueInLine(line, value, sizeof(value), &offset);
						if (strcmpi(value, "=")) {
							DebugFatal("MISSION.CPP", "= expected");
						}
						ReadValueInLine(line, value, sizeof(value), &offset);
						/// #BUG Reading the repair threshold as an integer discards its fractional part.
						ai->fUnitRepairThreshold[index] = (u1)ReadValue(value);
						break;
					}
					case eMissionAIProtectUnit:
					{
						ReadUnitIndex(line, value, &offset, &index);
						ai->fProtectUnit[index] = true;
						break;
					}
					case eMissionAIBuildingRepairValue:
					{
						ReadBuildingIndex(line, value, &offset, &index);
						ReadValueInLine(line, value, sizeof(value), &offset);
						if (strcmpi(value, "=")) {
							DebugFatal("MISSION.CPP", "= expected");
						}
						ReadValueInLine(line, value, sizeof(value), &offset);
						ai->fBuildingRepairThreshold[index] = ReadFloat(value);
						break;
					}
					case eMissionAIDefendBuildingPriority:
					{
						ReadBuildingIndex(line, value, &offset, &index);
						ReadValueInLine(line, value, sizeof(value), &offset);
						if (strcmpi(value, "=")) {
							DebugFatal("MISSION.CPP", "= expected");
						}
						ReadValueInLine(line, value, sizeof(value), &offset);
						ai->fDefendBuildingPriority[index] = ReadFloat(value);
						break;
					}
					case eMissionAIAttackBuildingPriority:
					{
						ReadBuildingIndex(line, value, &offset, &index);
						ReadValueInLine(line, value, sizeof(value), &offset);
						if (strcmpi(value, "=")) {
							DebugFatal("MISSION.CPP", "= expected");
						}
						ReadValueInLine(line, value, sizeof(value), &offset);
						ai->fAttackBuildingPriority[index] = ReadFloat(value);
						break;
					}
					case eMissionAIMinBaseStrength:
					{
						ai->fMinBaseStrength = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIMaxBaseStrength:
					{
						ai->fMaxBaseStrength = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIBaseDefenceRadius:
					{
						ReadValueInLine(line, value, sizeof(value), &offset);
						if (strcmpi(value, "=")) {
							DebugFatal("MISSION.CPP", "= expected");
						}
						ReadValueInLine(line, value, sizeof(value), &offset);
						/// #BUG The raw radius is used as a squared distance, shrinking the defended area for values above one.
						ai->fBaseDefenceRadiusSquared = ReadValue(value);
						break;
					}
					case eMissionAIHarvestersPerRefinery:
					{
						ai->fHarvestersPerRefinery = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAICarryallsPerRefinery:
					{
						ai->fCarryallsPerRefinery = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIMoraleModifier:
					{
						ai->fMoraleModifier = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIMinMorale:
					{
						ai->fMinMorale = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIAirliftPercentage:
					{
						ai->fAirliftPercentage = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIUnitBuildRate:
					{
						ai->fUnitBuildRate = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIBuildingRepairTicks:
					{
						ai->fBuildingRepairTicks = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIUnitRepairTicks:
					{
						ai->fUnitRepairTicks = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIProtectTicks:
					{
						ai->fProtectTicks = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIDefendTicks:
					{
						ai->fDefendTicks = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIRecogniseThreat:
					{
						ai->fRecogniseThreatEnabled = true;
						break;
					}
					case eMissionAIRepairUnits:
					{
						ai->fRepairUnitsEnabled = true;
						break;
					}
					case eMissionAIRepairGuardingUnits:
					{
						ai->fRepairGuardingUnits = true;
						break;
					}
					case eMissionAIAirliftAndAttack:
					{
						ai->fAirliftAndAttack = true;
						break;
					}
					case eMissionAITimeBeforeRebuilding:
					{
						ReadBuildingIndex(line, value, &offset, &index);
						ai->fBuildingRebuildDelay[index] = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIAttackBuildingRandomPercentage:
					{
						ai->fAttackBuildingRandomPercentage = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIBuildUnitRandomPercentage:
					{
						ai->fBuildUnitRandomPercentage = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAITimingRandomPercentage:
					{
						ai->fTimingRandomPercentage = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIGroupSizeRandomPercentage:
					{
						ai->fGroupSizeRandomPercentage = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIGuardBuildings:
					{
						ai->fGuardBuildingsEnabled = true;
						break;
					}
					case eMissionAISquishInfantry:
					{
						ai->fSquishInfantry = true;
						break;
					}
					case eMissionAISquishRange:
					{
						ReadValueInLine(line, value, sizeof(value), &offset);
						if (strcmpi(value, "=")) {
							DebugFatal("MISSION.CPP", "= expected");
						}
						ReadValueInLine(line, value, sizeof(value), &offset);
						ai->fSquishRangeSquared = ReadValue(value) * ReadValue(value);
						break;
					}
					case eMissionAICommandNotFound:
					{
						DebugFatal("MISSION.CPP", "Unknown command in [AI] section [%s]", value);
						break;
					}
					case eMissionAIMaxAttackUnitGroups:
					{
						ai->fMaxAttackUnitGroups = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIMaxAttackBuildingGroups:
					{
						ai->fMaxAttackBuildingGroups = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIMaxProtectGroups:
					{
						ai->fMaxProtectGroups = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIMaxDefendGroups:
					{
						ai->fMaxDefendGroups = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIMaxGuardGroups:
					{
						ai->fMaxGuardGroups = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIBuildRatio:
					{
						ReadValueInLine(line, value, 450, &offset);
						index = GetTypeIndex(value, gBuildingTemplateNames[0], gSetupBuildingTemplateCount, sizeof(gBuildingTemplateNames[0]));
						if (index == gSetupBuildingTemplateCount) {
							DebugFatal("MISSION.CPP", "Unknown building type [%s]", value);
						}
						ReadValueInLine(line, value, sizeof(value), &offset);
						if (strcmpi(value, "=")) {
							DebugFatal("MISSION.CPP", "= expected");
						}
						ReadValueInLine(line, value, sizeof(value), &offset);
						ai->fBuildingBuildRatio[index] = ReadFloat(value);
						break;
					}
					case eMissionAIMaxBuildings:
					{
						ReadValueInLine(line, value, 450, &offset);
						index = GetTypeIndex(value, gBuildingTemplateNames[0], gSetupBuildingTemplateCount, sizeof(gBuildingTemplateNames[0]));
						if (index == gSetupBuildingTemplateCount) {
							DebugFatal("MISSION.CPP", "Unknown building type [%s]", value);
						}
						ai->fMaxBuildings[index] = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIDefendArea:
					{
						ai->fDefenceAreas[ai->fDefenceAreaCount].minX = ReadNumber(line, value, &offset);
						ai->fDefenceAreas[ai->fDefenceAreaCount].minY = ReadNumber(line, value, &offset);
						ai->fDefenceAreas[ai->fDefenceAreaCount].maxX = ReadNumber(line, value, &offset);
						ai->fDefenceAreas[ai->fDefenceAreaCount].maxY = ReadNumber(line, value, &offset);
						ai->fDefenceAreas[ai->fDefenceAreaCount].strength = ReadNumber(line, value, &offset);
						ai->fDefenceAreas[ai->fDefenceAreaCount].group = kNoAIGroup;
						ai->fDefenceAreas[ai->fDefenceAreaCount].reinforcementIntervalTicks = 1000;
						ai->fDefenceAreas[ai->fDefenceAreaCount].timeout = 25000;
						ai->fDefenceAreaCount++;
						if (ai->fDefenceAreaCount > 5) {
							DebugFatal("MISSION.CPP", "Maximum of %d defence areas exceeded", 5);
						}
						break;
					}
					case eMissionAIEnablePractice:
					{
						ai->fPractice = true;
					}
					case eMissionAIRebuildBuildings:
					{
						ai->fRebuildBuildingsEnabled = true;
						break;
					}
					case eMissionAIBuyUnits:
					{
						ai->fBuyUnitsFromStarportEnabled = true;
						break;
					}
					case eMissionAIUpgradeBuildings:
					{
						ai->fUpgradeBuildingsEnabled = true;
						break;
					}
					case eMissionAIDefaultBuildingRepairValue:
					{
						ReadValueInLine(line, value, sizeof(value), &offset);
						if (strcmpi(value, "=")) {
							DebugFatal("MISSION.CPP", "= expected");
						}
						ReadValueInLine(line, value, sizeof(value), &offset);
						for (s4 index = 0; index < kMaxAllowableBuildingTypes; index++) {
							ai->fBuildingRepairThreshold[index] = ReadFloat(value);
						}
						break;
					}
					case eMissionAIDefaultUnitRepairValue:
					{
						ReadValueInLine(line, value, sizeof(value), &offset);
						if (strcmpi(value, "=")) {
							DebugFatal("MISSION.CPP", "= expected");
						}
						ReadValueInLine(line, value, sizeof(value), &offset);
						for (s4 index = 0; index < kMaxAllowableUnitTypes; index++) {
							ai->fUnitRepairThreshold[index] = ReadFloat(value);
						}
						break;
					}
					case eMissionAIIR:
					{
						index = ReadSide(line, value, &offset);
						/// #BUG An unknown side returns 8 and passes this test, leaving an invalid house ID.
						if (index == 19) {
							DebugFatal("MISSION.CPP", "Unknown side [%s]", value);
						}
						gSideHouseIDs[ai->fSide] = index;
						break;
					}
					case eMissionAIGuardGroupSize:
					{
						ai->fGuardGroupStrengthScale = ReadAssignedNumber(line, value, &offset);
						if (!ai->fGuardGroupStrengthScale) {
							ai->fBaseDefenceEnabled = false;
						}
						break;
					}
					case eMissionAIDontSell:
					{
						ai->fSellingDisabled = true;
						break;
					}
					case eMissionAIFreePercentage:
					{
						ai->fFreePercentage = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIEmergencyBuildRate:
					{
						ai->fEmergencyBuildRate = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAISpecialWeaponDelay:
					{
						ai->fSpecialWeaponStartTick = ReadAssignedNumber(line, value, &offset);
						break;
					}
					case eMissionAIFirstAttackUnitDelay:
					case eMissionAITimeBetweenUnitAttacks:
					case eMissionAIAttackUnitStrength:
					case eMissionAIMaxMorale:
					case eMissionAIUseIdealStrength:
					case eMissionAIBuildBuildingRate:
					case eMissionAIDefendAreaTimeout:
					default:
						DebugFatal("MISSION.CPP", "Command not implemented yet [%s]", value);
						break;
				}
			}
		}
	}
	return atEnd;
}

// 0x00452440
u1 GetTypeIndex(const ch *lookupName, const ch *entries, u1 entryCount, s4 entryStride)
{
	u1 result = entryCount;
	const ch *entry = entries;
	for (u1 index = 0; index < entryCount; index++) {
		if (!strcmpi(lookupName, entry)) {
			result = index;
		}
		entry += entryStride;
	}
	return result;
}

// 0x00452490
void ReadEventsSection(FILE *file)
{
	bf atEnd = false;
	gMissionConditionCount = 0;
	gMissionConditionEventCount = 0;
	u4 offset;
	ch value[450];
	ch line[450];
	ch name[450];
	while (!atEnd) {
		/// #BUG Without an END marker the event reader can process the last line again at EOF.
		FileGetNextLine(file, line, sizeof(line));
		offset = 0;
		ReadValueInLine(line, value, sizeof(value), &offset);
		if (!strcmpi(gMissionSectionNames[eMissionSectionEnd], value)) {
			atEnd = true;
		}
		else {
			offset = 0;
			ReadValueInLine(line, value, sizeof(value), &offset);
			if (value[0] == '{') {
				if (strlen(value) > sizeof(gMissionConditionNames[0])) {
					DebugFatal("Mission.cpp", "Variable name too long %s", value);
				}
				ParseName(value, gMissionConditionNames[gMissionConditionCount]);
				ReadValueInLine(line, value, sizeof(value), &offset);
				if (value[0] != '=' || strlen(value) != 1) {
					DebugFatal("Mission.CPP", "Missing '='");
				}
				ReadValueInLine(line, value, sizeof(value), &offset);
				u1 type = GetTypeIndex(value, gMissionConditionTypeNames[0], ARRAY_SIZE(gMissionConditionTypeNames), sizeof(gMissionConditionTypeNames[0]));
				if (type >= ARRAY_SIZE(gMissionConditionTypeNames)) {
					DebugFatal("Mission.CPP", "Unknown event assignment (%s)", value);
				}
				switch (type) {
					case eMissionConditionBuildingExists:
					{
						gMissionConditions[gMissionConditionCount].type = type;
						u1 side = ReadSide(line, value, &offset);
						if (side == kMaxSides) {
							DebugFatal("MISSION.CPP", "BUILDINGEXISTS: side doesn't exist (%s)", value);
						}
						gMissionConditions[gMissionConditionCount].side = side;
						ReadValueInLine(line, value, sizeof(value), &offset);
						u1 building = GetTypeIndex(value, gBuildingResourceNames[0], kMaxAllowableBuildingTypes, sizeof(gBuildingResourceNames[0]));
						if (building == kMaxAllowableBuildingTypes) {
							DebugFatal("MISSION.CPP", "BUILDINGEXISTS: building doesn't exist (%s)", value);
						}
						gMissionConditions[gMissionConditionCount].buildingType = building;
						break;
					}
					case eMissionConditionUnitExists:
					{
						gMissionConditions[gMissionConditionCount].type = type;
						u1 side = ReadSide(line, value, &offset);
						if (side == kMaxSides) {
							DebugFatal("MISSION.CPP", "UNITEXISTS: side doesn't exist (%s)", value);
						}
						gMissionConditions[gMissionConditionCount].side = side;
						ReadValueInLine(line, value, sizeof(value), &offset);
						u1 unit = GetTypeIndex(value, gUnitResourceNames[0], kMaxAllowableUnitTypes, sizeof(gUnitResourceNames[0]));
						if (unit == kMaxAllowableUnitTypes) {
							DebugFatal("MISSION.CPP", "UNITEXISTS: unit doesn't exist (%s)", value);
						}
						gMissionConditions[gMissionConditionCount].unitTypeOrTimerOperator = unit;
						break;
					}
					case eMissionConditionInterval:
						gMissionConditions[gMissionConditionCount].type = type;
						ReadValueInLine(line, value, sizeof(value), &offset);
						if (!ReadValue(value)) {
							DebugFatal("MISSION.CPP", "INTERVAL: condition timer is zero");
						}
						gMissionConditions[gMissionConditionCount].timer = ReadValue(value);
						gMissionConditions[gMissionConditionCount].currentTimer = ReadValue(value);
						gMissionConditions[gMissionConditionCount].value = (u1)ReadNumber(line, value, &offset);
						if (!ReadValue(value)) {
							DebugFatal("MISSION.CPP", "INTERVAL: condition occurrences is zero");
						}
						break;
					case eMissionConditionTimer:
					{
						gMissionConditions[gMissionConditionCount].type = type;
						ReadValueInLine(line, value, sizeof(value), &offset);
						switch (value[0]) {
							case '>':
								gMissionConditions[gMissionConditionCount].unitTypeOrTimerOperator = eMissionTimerGreater;
								break;
							case '<':
								gMissionConditions[gMissionConditionCount].unitTypeOrTimerOperator = eMissionTimerLess;
								break;
							case '=':
								gMissionConditions[gMissionConditionCount].unitTypeOrTimerOperator = eMissionTimerEqual;
								break;
							case '%':
								gMissionConditions[gMissionConditionCount].unitTypeOrTimerOperator = eMissionTimerMultiple;
								break;
							default:
								DebugFatal("MISSION.CPP", "TIMER: Unknown operator ('%s')", value);
								break;
						}
						ReadValueInLine(line, value, sizeof(value), &offset);
						if (!ReadValue(value)) {
							DebugFatal("Mission.CPP", "TIMER: time is zero");
						}
						gMissionConditions[gMissionConditionCount].timer = ReadValue(value);
						gMissionConditions[gMissionConditionCount].currentTimer = 0;
						break;
					}
					case eMissionConditionCasualties:
					{
						gMissionConditions[gMissionConditionCount].type = type;
						u1 side = ReadSide(line, value, &offset);
						/// #BUG An unknown side can pass the numeric test and leave the casualties condition with side 8.
						if (ReadValue(value) == kMaxSides) {
							DebugFatal("MISSION.CPP", "CASUALTIES: Unknown side (%s)", value);
						}
						gMissionConditions[gMissionConditionCount].side = side;
						ReadValueInLine(line, value, sizeof(value), &offset);
						gMissionConditions[gMissionConditionCount].casualtyRatio = ReadFloat(value);
						if (gMissionConditions[gMissionConditionCount].casualtyRatio == 0.0f) {
							DebugFatal("MISSION.CPP", "CASUALTIES: argument is zero");
						}
						gMissionConditions[gMissionConditionCount].value = (u1)ReadNumber(line, value, &offset);
						break;
					}
					case eMissionConditionBaseDestroyed:
					{
						gMissionConditions[gMissionConditionCount].type = type;
						u1 side = ReadSide(line, value, &offset);
						/// #BUG Testing the token as a number can leave the base destruction condition with invalid side 8.
						if (ReadValue(value) == kMaxSides) {
							DebugFatal("MISSION.CPP", "BASEDESTROYED: Unknown side (%s)", value);
						}
						gMissionConditions[gMissionConditionCount].side = side;
						gMissionConditions[gMissionConditionCount].value = 1;
						break;
					}
					case eMissionConditionUnitsDestroyed:
					{
						gMissionConditions[gMissionConditionCount].type = type;
						u1 side = ReadSide(line, value, &offset);
						/// #BUG Testing the token as a number can leave the unit destruction condition with invalid side 8.
						if (ReadValue(value) == kMaxSides) {
							DebugFatal("MISSION.CPP", "UNITSDESTROYED: Unknown side (%s)", value);
						}
						gMissionConditions[gMissionConditionCount].side = side;
						gMissionConditions[gMissionConditionCount].value = 1;
						break;
					}
					case eMissionConditionRevealed:
					{
						gMissionConditions[gMissionConditionCount].type = type;
						gMissionConditions[gMissionConditionCount].x = ReadNumber(line, value, &offset);
						gMissionConditions[gMissionConditionCount].y = ReadNumber(line, value, &offset);
						gMissionConditions[gMissionConditionCount].value = 1;
						break;
					}
					case eMissionConditionHarvested:
					case eMissionConditionFlag:
						gMissionConditions[gMissionConditionCount].type = type;
						gMissionConditions[gMissionConditionCount].value = ReadNumber(line, value, &offset);
						break;
					default:
						DebugFatal("Mission.CPP", "Unknown condition type in CheckEvents() (%s)", value);
						break;
				}
				/// #BUG The last condition fits, but the reader rejects it as one too many.
				if (++gMissionConditionCount >= ARRAY_SIZE(gMissionConditions)) {
					DebugFatal("Mission.cpp", "Too many conditions (max %d)", ARRAY_SIZE(gMissionConditions));
				}
			} else if (!strcmpi(gMissionSectionNames[eMissionSectionEnd], value)) {
				atEnd = true;
			}
			else {
				if (strcmpi(value, "IF")) {
					DebugFatal("MISSION.CPP", "IF expected");
				}
				bf done = false;
				u1 count = 0;
				while (ReadValueInLine(line, value, sizeof(value), &offset)) {
					if (done) {
						break;
					}
					const ch *conditionToken = value;
					bf found = false;
					u4 index = 0;
					if (value[0] == '!') {
						conditionToken = value + 1;
						gMissionConditionEvents[gMissionConditionEventCount].conditionNegated[count] = true;
					}
					/// #BUG A second events section can inherit negated conditions from the first and reverse a trigger.
					if (*conditionToken == '{') {
						ParseName(conditionToken, name);
					}
					else {
						DebugFatal("MISSION.CPP", "{ expected ('%s' found)", conditionToken);
					}
					while (!found) {
						if (index < gMissionConditionCount && strcmpi(gMissionConditionNames[index], name)) {
							index++;
						}
						else {
							found = true;
						}
					}
					if (index >= gMissionConditionCount) {
						DebugFatal("MISSION.CPP", "IF: Unknown condition (%s)", conditionToken);
					}
					/// #BUG A fifteenth condition index overwrites the first negation flag.
					gMissionConditionEvents[gMissionConditionEventCount].conditionIndices[count++] = index;
					if (ReadValueInLine(line, value, sizeof(value), &offset)) {
						if (strcmpi(value, "AND")) {
							DebugFatal("MISSION.CPP", "AND expected (%s)", value);
						}
					}
					else {
						done = true;
					}
				}
				gMissionConditionEvents[gMissionConditionEventCount].conditionCount = count;
				FileGetNextLine(file, line, sizeof(line));
				ReadEvent(&gMissionConditionEvents[gMissionConditionEventCount], line, file);
				/// #BUG The last event fits, but the reader rejects it as one too many.
				if (++gMissionConditionEventCount >= ARRAY_SIZE(gMissionConditionEvents)) {
					DebugFatal("Mission.cpp", "Too many events (max %d)", ARRAY_SIZE(gMissionConditionEvents));
				}
			}
		}
	}
}

// 0x00453120
void ReadEvent(TMissionEvent *event, ch *line, FILE *unusedFile)
{
	ch value[450];
	u4 offset = 0;
	ReadValueInLine(line, value, sizeof(value), &offset);
	u1 type = GetTypeIndex(value, gMissionEventNames[0], ARRAY_SIZE(gMissionEventNames), sizeof(gMissionEventNames[0]));
	/// #BUG This and several side/action guards test the token as a number, not GetTypeIndex's result.
	if (ReadValue(value) == ARRAY_SIZE(gMissionEventNames)) {
		DebugFatal("MISSION.CPP", "IF: Unknown command (%s)", value);
	}
	switch (type) {
		case eMissionEventDeploy:
		case eMissionEventReinforce:
		case eMissionEventAddUnits:
		{
			event->type = type;
			event->x = ReadNumber(line, value, &offset);
			event->y = ReadNumber(line, value, &offset);
			ReadValueInLine(line, value, sizeof(value), &offset);
			u1 action = GetTypeIndex(value, gMissionDeployActionNames[0], eMissionDeployEmpty + 1, sizeof(gMissionDeployActionNames[0]));
			if (ReadValue(value) == eMissionDeployEmpty + 1) {
				DebugFatal("MISSION.CPP", "DEPLOY / REIN: Unknown deploy action (%s)", value);
			}
			event->deployAction = action;
			u1 side = ReadSide(line, value, &offset);
			if (side == kMaxSides) {
				DebugFatal("MISSION.CPP", "DEPLOY / REIN: Unknown side (%s)", value);
			}
			event->side = side;
			u1 count = 0;
			while (ReadValueInLine(line, value, sizeof(value), &offset)) {
				type = GetTypeIndex(value, gUnitResourceNames[0], kMaxAllowableUnitTypes, sizeof(gUnitResourceNames[0]));
				if (type == kMaxAllowableUnitTypes) {
					DebugFatal("MISSION.CPP", "DEPLOY / REIN: unit doesn't exist (%s)", value);
				}
				ReadValueInLine(line, value, sizeof(value), &offset);
				if (!ReadValue(value)) {
					DebugFatal("MISSION.CPP", "DEPLOY / REIN: zero units specified");
				}
				for (u4 unitIndex = 0; unitIndex < ReadValue(value); unitIndex++) {
					/// #BUG The twentieth unit already stops loading, although the message allows twenty.
					event->unitTypes[count++] = type;
					if (count >= ARRAY_SIZE(event->unitTypes)) {
						DebugFatal("Mission.cpp", "Can only deploy a maximum of %d units in one command", ARRAY_SIZE(event->unitTypes));
					}
				}
			}
			event->unitCount = count;
			break;
		}
		case eMissionEventAllegiance:
		{
			event->type = type;
			u1 side = ReadSide(line, value, &offset);
			if (side == kMaxSides) {
				DebugFatal("MISSION.CPP", "ALLEGIANCE: Unknown side (%s)", value);
			}
			event->side = side;
			u1 otherSide = ReadSide(line, value, &offset);
			if (otherSide == kMaxSides) {
				DebugFatal("MISSION.CPP", "ALLEGIANCE: Unknown side (%s)", value);
			}
			event->otherSide = otherSide;
			ReadValueInLine(line, value, sizeof(value), &offset);
			u1 allegiance = GetTypeIndex(value, gMissionAllegianceNames[0], ARRAY_SIZE(gMissionAllegianceNames), sizeof(gMissionAllegianceNames[0]));
			if (allegiance == ARRAY_SIZE(gMissionAllegianceNames)) {
				DebugFatal("MISSION.CPP", "ALLEGIANCE: Unknown allegiance (%s)", value);
			}
			event->allegiance = allegiance;
			break;
		}
		case eMissionEventLeave:
		{
			event->type = type;
			u1 side = ReadSide(line, value, &offset);
			/// #BUG Testing the token as a number can leave the leave event with invalid side 8.
			if (ReadValue(value) == kMaxSides) {
				DebugFatal("MISSION.CPP", "LEAVE: Unknown side (%s)", value);
			}
			event->side = side;
			break;
		}
		case eMissionEventBeserk:
		{
			event->type = type;
			u1 side = ReadSide(line, value, &offset);
			/// #BUG Testing the token as a number can leave the berserk event with invalid side 8.
			if (ReadValue(value) == kMaxSides) {
				DebugFatal("MISSION.CPP", "BESERK: Unknown side (%s)", value);
			}
			event->side = side;
			break;
		}
		case eMissionEventSetBuildRate:
		case eMissionEventSetAttackBuildingRate:
		{
			event->type = type;
			type = ReadSide(line, value, &offset);
			if (type == kMaxSides) {
				DebugFatal("MISSION.CPP", "SETBUILDRATE / SETATTACKBUILDINGRATE:  Unknown side (%s)", value);
			}
			event->side = type;
			ReadValueInLine(line, value, sizeof(value), &offset);
			/// #BUG Build and attack rates take the side number instead of the rate from the mission.
			event->value = type;
			break;
		}
		case eMissionEventSetCash:
		{
			event->type = type;
			u1 side = ReadSide(line, value, &offset);
			if (side == kMaxSides) {
				DebugFatal("MISSION.CPP", "SETCASH:  Unknown side (%s)", value);
			}
			event->side = side;
			event->value = ReadNumber(line, value, &offset);
			break;
		}
		case eMissionEventSetTech:
		{
			event->type = type;
			u1 side = ReadSide(line, value, &offset);
			if (side == kMaxSides) {
				/// #BUG An invalid side in SETTECH is reported as a SETCASH error.
				DebugFatal("MISSION.CPP", "SETCASH:  Unknown side (%s)", value);
			}
			event->side = side;
			event->value = ReadNumber(line, value, &offset);
			break;
		}
		case eMissionEventWin:
		case eMissionEventLose:
			event->type = type;
			break;
		case eMissionEventAttribFile:
			ReadValueInLine(line, value, 450, &offset);
			if (strcmpi(value, "=")) {
				DebugFatal("Mission.CPP", "Syntax error: '=' expected");
			}
			ReadValueInLine(line, value, 450, &offset);
			wsprintfA(gMissionAttribFileName, "%s", value);
			event->type = eMissionEventFileSetting;
			break;
		case eMissionEventBloxFile:
			ReadValueInLine(line, value, 450, &offset);
			if (strcmpi(value, "=")) {
				DebugFatal("Mission.CPP", "Syntax error: '=' expected");
			}
			ReadValueInLine(line, value, 450, &offset);
			wsprintfA(gMissionBloxFileName, "%s", value);
			event->type = eMissionEventFileSetting;
			break;
		case eMissionEventReveal:
			event->type = type;
			event->x = ReadNumber(line, value, &offset);
			event->y = ReadNumber(line, value, &offset);
			event->unitCount = ReadNumber(line, value, &offset);
			break;
		case eMissionEventShowTimer:
			event->type = type;
			event->value = ReadNumber(line, value, &offset);
			break;
		case eMissionEventHideTimer:
			event->type = type;
			break;
		case eMissionEventShowMessage:
		{
			event->type = type;
			WriteMessageToBuffer(line, value, sizeof(value), &offset);
			u4 textId = GetTextID(value);
			if (strlen(GetTextString(textId, false)) > 100) {
				DebugFatal("MISSION.CPP", "Message string too long");
			}
			event->textId = textId;
			/// #DECOMP The message handler ignores this value and passes -1 to QueueMessage.
			event->value = ReadNumber(line, value, &offset);
			break;
		}
		case eMissionEventSetFlag:
		{
			ch name[450];
			event->type = type;
			ReadValueInLine(line, value, sizeof(value), &offset);
			if (value[0] == '{') {
				ParseName(value, name);
			}
			else {
				DebugFatal("MISSION.CPP", "{ expected ('%s' found)", value);
			}
			u4 index = 0;
			bf done = false;
			while (!done) {
				if (index < gMissionConditionCount && strcmpi(gMissionConditionNames[index], name)) {
					index++;
				}
				else {
					done = true;
				}
			}
			if (index >= gMissionConditionCount) {
				DebugFatal("MISSION.CPP", "IF: Unknown condition (%s)", value);
			}
			else {
				event->side = index;
			}
			event->value = ReadNumber(line, value, &offset);
			break;
		}
		default:
			DebugFatal("Mission.CPP", "Unknown event type in LoadEvents() (%s)", value);
			break;
	}
}

// 0x00453B30
void ParseName(const ch *source, ch *name)
{
	u4 index = 1;
	/// #BUG Without a closing brace the scan runs past the terminator and can overrun a condition name.
	while (source[index] != '}') {
		name[index - 1] = source[index];
		index++;
		if (index >= 450) {
			DebugFatal("MISSION.CPP", "Name too long, or unterminated");
		}
	}
	name[index - 1] = 0;
}

// 0x00453B90
void HandleCondition(void)
{
	u1 index;
	u1 other;
	bf result;
	TObject *object;
	bf conditionSatisfied[ARRAY_SIZE(gMissionConditions)];
	u1 slot = (u4)gGameTicks % (kMaxSides * 2);
	u1 side = slot / 2;
	bf substantialSide = false;
	u1 combinedPresence = 0xFF;
	TSide *sideState = GetSide(side);
	RecountMissionSidePresence(side, slot & eMissionPresenceUnits);
	if (gIsNetworkGame || gGameType == GameTypeSkirmish) {
		result = false;
		gMissionHumanSidePresent = false;
		for (index = 0; index < kMaxSides; index++) {
			if (!gMissionSidePresenceFlags[index] || gBuildingsExist[index]) {
				substantialSide = true;
			} else if (gUnitsExist[index]) {
				combinedPresence &= ~gMissionSidePresenceFlags[index];
			}
			if (gUnitsExist[index] || gBuildingsExist[index]) {
				for (other = 0; other < kMaxSides; other++) {
					if ((gUnitsExist[other] || gBuildingsExist[other]) &&
						(gDiplomacy[index][other] || gDiplomacy[other][index]))
					{
						result = true;
					}
				}
				if (!gAIArray[index].fIsAI) {
					gMissionHumanSidePresent = true;
				}
			}
		}
		if (!result) {
			gMissionGameOver = true;
		}
		if (gUnitsExist[gSideId] || gBuildingsExist[gSideId]) {
			if (gMissionGameOver && !gLose) {
				gWin = true;
			}
		} else if (!gWin) {
			gLose = true;
		}
		if (!substantialSide && !gMaxNumberOfCrates && !gMissionGameOver) {
			if (combinedPresence == (0xFF ^ MISSIONPRESENCEFLAGS_UNARMEDINFANTRYONLY)) {
				gMissionGameOver = true;
				if (gSideId == side) {
					gWin = true;
				}
				else {
					gLose = true;
				}
			}
			if (combinedPresence == (0xFF ^ MISSIONPRESENCEFLAGS_UNARMEDVEHICLESONLY)) {
				gMissionGameOver = true;
				if (gSideId == side) {
					gWin = true;
				}
				else {
					gLose = true;
				}
			}
		}
	} else {
		for (index = 0; index < gMissionConditionCount; index++) {
			conditionSatisfied[index] = false;
			switch (gMissionConditions[index].type) {
				case eMissionConditionBuildingExists:
				{
					sideState = GetSide(gMissionConditions[index].side);
					object = sideState->buildingHead;
					result = false;
					while (object) {
						if (object->building.type == gMissionConditions[index].buildingType) {
							result = true;
							object = 0;
						}
						else {
							object = object->next;
						}
					}
					if (result) {
						conditionSatisfied[index] = true;
					}
					break;
				}
				case eMissionConditionUnitExists:
				{
					sideState = GetSide(gMissionConditions[index].side);
					object = sideState->unitHead;
					result = false;
					while (object) {
						if (object->unit.type == gMissionConditions[index].unitTypeOrTimerOperator) {
							result = true;
						}
						object = object->next;
					}
					if (result) {
						conditionSatisfied[index] = true;
					}
					break;
				}
				case eMissionConditionInterval:
					if (!gMissionConditions[index].currentTimer) {
						if (gMissionConditions[index].value) {
							conditionSatisfied[index] = true;
							gMissionConditions[index].value--;
							gMissionConditions[index].currentTimer = gMissionConditions[index].timer;
						}
					} else {
						gMissionConditions[index].currentTimer--;
					}
					break;
				case eMissionConditionBaseDestroyed:
					result = !gBuildingsExist[gMissionConditions[index].side];
					if (result) {
						conditionSatisfied[index] = true;
					}
					break;
				case eMissionConditionUnitsDestroyed:
					result = !gUnitsExist[gMissionConditions[index].side];
					if (result) {
						conditionSatisfied[index] = true;
					}
					break;
				case eMissionConditionCasualties:
				{
					sideState = GetSide(gMissionConditions[index].side);
					if (sideState->unitsLost > gMissionConditions[index].value) {
						/// #DECOMP With at least one kill, the loss ratio is truncated to hundredths before comparison.
						float ratio = sideState->unitsKilled ? 100u * sideState->unitsLost / sideState->unitsKilled * 0.01f : sideState->unitsLost;
						if (ratio > gMissionConditions[index].casualtyRatio) {
							conditionSatisfied[index] = true;
						}
					}
					break;
				}
				case eMissionConditionTimer:
				{
					gMissionConditions[index].currentTimer++;
					switch (gMissionConditions[index].unitTypeOrTimerOperator) {
						case eMissionTimerGreater:
							if (gMissionConditions[index].currentTimer > gMissionConditions[index].timer) {
								conditionSatisfied[index] = true;
							}
							break;
						case eMissionTimerLess:
							if (gMissionConditions[index].currentTimer < gMissionConditions[index].timer) {
								conditionSatisfied[index] = true;
							}
							break;
						case eMissionTimerEqual:
							if (gMissionConditions[index].currentTimer == gMissionConditions[index].timer) {
								conditionSatisfied[index] = true;
							}
							break;
						case eMissionTimerMultiple:
							/// #BUG A zero timer loaded from binary data divides by zero here. The text reader rejects zero.
							if (!(gMissionConditions[index].currentTimer % gMissionConditions[index].timer)) {
								conditionSatisfied[index] = true;
							}
							break;
					}
					break;
				}
				case eMissionConditionRevealed:
					if (gMissionConditions[index].value && !gGameMap.map[gMissionConditions[index].x + gCellRows[gMissionConditions[index].y]].shroudIndex) {
						conditionSatisfied[index] = true;
						gMissionConditions[index].value--;
					}
					break;
				case eMissionConditionHarvested:
				{
					TSide *spiceSide = GetSide(gSideId);
					TSide *cashSide = GetSide(gSideId);
					/// #DECOMP A negative total counts as a large positive amount against the unsigned threshold.
					if (spiceSide->spiceReal + cashSide->cashReal >= gMissionConditions[index].value) {
						conditionSatisfied[index] = true;
					}
					break;
				}
				case eMissionConditionFlag:
					if (gMissionConditions[index].value) {
						conditionSatisfied[index] = true;
					} else {
						conditionSatisfied[index] = false;
					}
					break;
				default:
					DebugFatal("Mission.CPP", "Unknown event type in CheckEvents()");
					break;
			}
		}
		for (index = 0; index < gMissionConditionEventCount; index++) {
			result = true;
			for (other = 0; other < gMissionConditionEvents[index].conditionCount; other++) {
				if (conditionSatisfied[gMissionConditionEvents[index].conditionIndices[other]] ==
					gMissionConditionEvents[index].conditionNegated[other])
				{
					result = false;
				}
			}
			if (result) {
				HandleEvent(&gMissionConditionEvents[index]);
			}
		}
	}
}

// 0x00454120
void HandleEvent(const TMissionEvent *event)
{
	u1 index;
	u1 x;
	u1 y;
	switch (event->type) {
		case eMissionEventReinforce:
			if (GetSide(event->side)->primaryStarport == kNoPoolIndex) {
				break;
			}
		case eMissionEventDeploy:
		{
			TSide *side = GetSide(event->side);
			u1 slot = 0;
			while (side->deliveries[slot].status == eSideDeliveryPending) {
				slot++;
				if (slot >= kMaxDeliveries) {
					DebugFatal("MISSION.CPP", "Too many deliveries");
				}
			}
			side->deliveries[slot].status = eSideDeliveryPending;
			side->deliveries[slot].dispatched = false;
			side->deliveries[slot].x = event->x;
			side->deliveries[slot].y = event->y;
			side->deliveries[slot].tick = gGameTicks;
			side->deliveries[slot].deployAction = event->deployAction;
			if (event->type == eMissionEventDeploy) {
				side->deliveries[slot].type = eSideDeliveryCarryall;
			} else {
				side->deliveries[slot].type = eSideDeliveryFrigate;
			}
			for (index = 0; index < event->unitCount; index++) {
				side->deliveries[slot].unitTypes[index] = event->unitTypes[index];
			}
			side->deliveries[slot].unitTypes[index] = kDeliveryUnitTerminator;
			break;
		}
		case eMissionEventAddUnits:
		{
			GetSide(event->side);
			for (index = 0; index < event->unitCount; index++) {
				x = event->x;
				y = event->y;
				FindWalkableAndDriveableTile(&x, &y, 12);
				ModelAddUnit(event->side, event->unitTypes[index], x, y, x, y, 0, 0);
			}
			break;
		}
		case eMissionEventAllegiance:
			gDiplomacy[event->side][event->otherSide] = event->allegiance;
			if (event->allegiance == eSideDiplomacyFriendly || event->allegiance == eSideDiplomacyNeutral) {
				GetSide(event->side)->ResetEnemy(event->otherSide);
			}
			break;
		case eMissionEventBeserk:
			gAIArray[event->side].fGoBerserk = 1;
			break;
		case eMissionEventSetBuildRate:
			gAIArray[event->side].fUnitBuildRate = event->value;
			break;
		case eMissionEventSetAttackBuildingRate:
			gAIArray[event->side].fTimeBetweenBuildingAttacks = event->value;
			break;
		case eMissionEventSetCash:
			gMissionSettings.cash[event->side] = event->value;
			break;
		case eMissionEventSetTech:
			gMissionSettings.tech[event->side] = event->value;
			break;
		case eMissionEventWin:
			if (!gLose) {
				gWin = true;
			}
			break;
		case eMissionEventReveal:
			MapRevealCircle(event->x, event->y, event->unitCount);
			break;
		case eMissionEventShowTimer:
			gMissionTimerTicks = event->value;
			break;
		case eMissionEventHideTimer:
			gMissionTimerTicks = kMissionTimerDisabled;
			break;
		case eMissionEventShowMessage:
			QueueSound(GetSampleID("S_CHATMSG"), eQueuedSoundRequireEmptyQueue, 0, 0);
			QueueMessage(GetTextString(event->textId, true), -1);
			break;
		case eMissionEventLose:
			if (!gWin) {
				gLose = true;
			}
			break;
		case eMissionEventSetFlag:
			gMissionConditions[event->side].value = event->value;
			break;
		case eMissionEventFileSetting:
			return;
		default:
			DebugFatal("Mission.cpp", "Unknown event type %d", event->type);
			break;
	}
}

// 0x004544E0
bf ReadVariables(void)
{
	ch value[450];
	ch filename[100];
	ch line[450];
	if (!gReadBinaries) {
		sprintf(filename, "%s.dat", "vars");
		gMissionVariables.harvestUnloadDelay = 30;
		gMissionVariables.harvestBlobValue = 100;
		gMissionVariables.harvestLoadSpiceDelay = 50;
		gMissionVariables.starportUpdateDelay = 500;
		gMissionVariables.starportStockIncreaseDelay = 500;
		gMissionVariables.starportStockIncreaseProb = 100;
		gMissionVariables.starportCostVariationPercent = 50;
		gMissionVariables.starportFrigateDelay = 500;
		gMissionVariables.refineryExplosionOffsetX = 80;
		gMissionVariables.refineryExplosionOffsetY = -80;
		gMissionVariables.harvesterDriveDistance = 36;
		gMissionVariables.repairDriveDistance = 36;
		gMissionVariables.buildingRepairValue = 12;
		gMissionVariables.unitRepairValue = 10;
		gMissionVariables.singlePlayerDelay = 100;
		gMissionVariables.numberOfFremen = 4;
		gMissionVariables.sandWormAppetite = 1;
		gMissionVariables.sandWormInitialSleep = 10;
		gMissionVariables.sandWormFedSleep = 15;
		gMissionVariables.sandWormShotSleep = 35;
		gMissionVariables.numberOfCrates = 1;
		gMissionVariables.cratesPerPlayer = 0;
		gMissionVariables.devastatorExplodeDelay = 100;
		gMissionVariables.ignoreDistance = 16;
		gMissionVariables.crateCash = 1000;
		gMissionVariables.showWarnings = true;
		gMissionVariables.deathHandAccuracy = 3;
		FILE *file = FileOpen(filename, "rt", 0);
		if (!file) {
			return false;
		}
		bf atEnd = false;
		while (!atEnd) {
			if (FileGetNextLine(file, line, sizeof(line))) {
				u4 offset = 0;
				ReadValueInLine(line, value, sizeof(value), &offset);
				u1 key = GetTypeIndex(value, gMissionVariableNames[0], ARRAY_SIZE(gMissionVariableNames), sizeof(gMissionVariableNames[0]));
				if (key == ARRAY_SIZE(gMissionVariableNames)) {
					DebugFatal("Mission.cpp", "Unknown variable: %s", line);
				}
				ReadValueInLine(line, value, sizeof(value), &offset);
				if (value[0] != '=' || strlen(value) != 1) {
					DebugFatal("Mission.CPP", "Missing '='");
				}
				switch (key) {
					case eMissionVariableHarvestUnloadDelay:
						gMissionVariables.harvestUnloadDelay = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableHarvestBlobValue:
						gMissionVariables.harvestBlobValue = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableHarvestLoadSpiceDelay:
						gMissionVariables.harvestLoadSpiceDelay = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableStarportUpdateDelay:
						gMissionVariables.starportUpdateDelay = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableStarportStockIncreaseDelay:
						gMissionVariables.starportStockIncreaseDelay = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableStarportStockIncreaseProb:
						gMissionVariables.starportStockIncreaseProb = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableStarportCostVariationPercent:
						gMissionVariables.starportCostVariationPercent = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableStarportFrigateDelay:
						gMissionVariables.starportFrigateDelay = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableRefineryExplosionOffsetX:
						gMissionVariables.refineryExplosionOffsetX = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableRefineryExplosionOffsetY:
						gMissionVariables.refineryExplosionOffsetY = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableHarvesterDriveDistance:
						gMissionVariables.harvesterDriveDistance = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableRepairDriveDistance:
						gMissionVariables.repairDriveDistance = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableBuildingRepairValue:
						gMissionVariables.buildingRepairValue = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableUnitRepairValue:
						gMissionVariables.unitRepairValue = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableSinglePlayerDelay:
						gMissionVariables.singlePlayerDelay = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableNumberOfFremen:
						gMissionVariables.numberOfFremen = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableSandWormAppetite:
						gMissionVariables.sandWormAppetite = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableSandWormInitialSleep:
						gMissionVariables.sandWormInitialSleep = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableSandWormFedSleep:
						gMissionVariables.sandWormFedSleep = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableSandWormShotSleep:
						gMissionVariables.sandWormShotSleep = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableNumberOfCrates:
						gMissionVariables.numberOfCrates = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableCratesPerPlayer:
						gMissionVariables.cratesPerPlayer = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableDevastatorExplodeDelay:
						gMissionVariables.devastatorExplodeDelay = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableIgnoreDistance:
						gMissionVariables.ignoreDistance = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableCrateCash:
						gMissionVariables.crateCash = ReadNumber(line, value, &offset);
						DebugWarning("Mission.cpp", "Crate cash set to %d", gMissionVariables.crateCash);
						break;
					case eMissionVariableShowWarnings:
						gMissionVariables.showWarnings = ReadNumber(line, value, &offset);
						break;
					case eMissionVariableDeathHandAccuracy:
						/// #BUG Zero accuracy makes the Death Hand scatter calculation divide by zero.
						gMissionVariables.deathHandAccuracy = ReadNumber(line, value, &offset);
						break;
				}
			}
			else {
				atEnd = true;
			}
		}
		FileClose(file);
		if (gWriteBinaries) {
			sprintf(filename, "bin\\%s.bin", "vars");
			file = FileOpen(filename, "wb", 0);
			if (file) {
				FileWrite(&gMissionVariables, 1, sizeof(TMissionVariables), file);
				FileClose(file);
			}
		}
	}
	else {
		sprintf(filename, "bin\\%s.bin", "vars");
		FILE *file = FileOpen(filename, "rb", 0);
		if (!file) {
			FileFatal(filename, false);
			return false;
		}
		FileRead(&gMissionVariables, 1, sizeof(TMissionVariables), file);
		FileClose(file);
	}
	return true;
}

// 0x00454E00
bf LoadTechPos(void)
{
	ch filename[200];
	ch line[450];
	ch value[450];
	u4 offset;
	if (!gReadBinaries) {
		sprintf(filename, "%s.dat", "Techpos");
		for (u4 entry = 0; entry < ARRAY_SIZE(gMissionTechPositions[0]); entry++) {
			for (u4 tier = 0; tier < ARRAY_SIZE(gMissionTechPositions); tier++) {
				gMissionTechPositions[tier][entry].atreidesUnit = 0xFF;
				gMissionTechPositions[tier][entry].harkonnenUnit = 0xFF;
				gMissionTechPositions[tier][entry].ordosUnit = 0xFF;
			}
		}
		FILE *file = FileOpen(filename, "rt", 0);
		if (!file) {
			return false;
		}
		if (!FileGetNextLine(file, line, sizeof(line))) {
			DebugFatal("Mission.cpp", "Can't read number of tech levels (Should be first line!)");
		}
		offset = 0;
		u1 levelCount = ReadNumber(line, value, &offset);
		if (levelCount < 1 || levelCount > ARRAY_SIZE(gMissionTechPositions)) {
			DebugFatal("Mission.cpp", "Stupid number of tech levels");
		}
		/// #BUG The level-count header is validated but never limits the records.
		bf atEnd = false;
		while (!atEnd) {
			if (FileGetNextLine(file, line, sizeof(line))) {
				offset = 0;
				u1 level = ReadNumber(line, value, &offset);
				u1 count = ReadNumber(line, value, &offset);
				if (level < 1 || level > ARRAY_SIZE(gMissionTechPositions)) {
					/// #BUG The diagnostic prints the count token, not the level token.
					DebugFatal("Mission.cpp", "Silly tech level (%s)", value);
				}
				if (count < 1 || count > ARRAY_SIZE(gMissionTechPositions[0])) {
					DebugFatal("Mission.cpp", "Silly unit count (%s)", value);
				}
				for (u1 slot = 0; slot != count; slot++) {
					/// #BUG At EOF the next unit can reuse the previous line.
					FileGetNextLine(file, line, sizeof(line));
					offset = 0;
					ReadValueInLine(line, value, sizeof(value), &offset);
					u1 unit = GetTypeIndex(value, gUnitTemplateNames[0], gSetupUnitTemplateCount, sizeof(gUnitTemplateNames[0]));
					if (unit == gSetupUnitTemplateCount) {
						DebugFatal("Mission.cpp", "Atreides unit not found (%s)", value);
					}
					gMissionTechPositions[level][slot].atreidesUnit = unit;
					ReadValueInLine(line, value, sizeof(value), &offset);
					unit = GetTypeIndex(value, gUnitTemplateNames[0], gSetupUnitTemplateCount, sizeof(gUnitTemplateNames[0]));
					if (unit == gSetupUnitTemplateCount) {
						DebugFatal("Mission.cpp", "Harkonnen unit not found (%s)", value);
					}
					gMissionTechPositions[level][slot].harkonnenUnit = unit;
					ReadValueInLine(line, value, sizeof(value), &offset);
					unit = GetTypeIndex(value, gUnitTemplateNames[0], gSetupUnitTemplateCount, sizeof(gUnitTemplateNames[0]));
					if (unit == gSetupUnitTemplateCount) {
						DebugFatal("Mission.cpp", "Ordos unit not found (%s)", value);
					}
					gMissionTechPositions[level][slot].ordosUnit = unit;
					ReadValueInLine(line, value, sizeof(value), &offset);
					gMissionTechPositions[level][slot].spawnOffsetX = atoi(value);
					ReadValueInLine(line, value, sizeof(value), &offset);
					gMissionTechPositions[level][slot].spawnOffsetY = atoi(value);
				}
			} else {
				atEnd = true;
			}
		}
		FileClose(file);
		if (gWriteBinaries) {
			sprintf(filename, "bin\\%s.bin", "Techpos");
			file = FileOpen(filename, "wb", 0);
			if (file) {
				FileWrite(gMissionTechPositions, 1, sizeof(gMissionTechPositions), file);
				FileClose(file);
			}
		}
	} else {
		sprintf(filename, "bin\\%s.bin", "Techpos");
		FILE *file = FileOpen(filename, "rb", 0);
		if (!file) {
			FileFatal(filename, false);
			return false;
		}
		FileRead(gMissionTechPositions, 1, sizeof(gMissionTechPositions), file);
		FileClose(file);
	}
	return true;
}

// 0x00455290
bf RecountMissionSidePresence(u1 side, u1 selection)
{
	TSide *sideState = GetSide(side);
	TObject *object;
	bf empty;
	TUnit *unit;
	if (selection & eMissionPresenceUnits) {
		empty = true;
		object = sideState->unitHead;
		gMissionSidePresenceFlags[side] = MISSIONPRESENCEFLAGS_BOTH;
		for (; object; object = object->next) {
			unit = &object->unit;
			if (!(unit->flags & UFLAGS_AIRBORNE) && gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorSandworm) {
				empty = false;
				if (gBuildingsExist[side]) {
					gMissionSidePresenceFlags[side] = 0;
				} else if (gUnitTemplateAttributes[unit->type].isInfantry) {
					gMissionSidePresenceFlags[side] &= ~MISSIONPRESENCEFLAGS_UNARMEDVEHICLESONLY;
					if (gUnitTemplateAttributes[unit->type].primaryWeapon != kNoWeapon) {
						gMissionSidePresenceFlags[side] &= ~MISSIONPRESENCEFLAGS_UNARMEDINFANTRYONLY;
					}
				}
				else {
					gMissionSidePresenceFlags[side] &= ~MISSIONPRESENCEFLAGS_UNARMEDINFANTRYONLY;
					if (gUnitTemplateAttributes[unit->type].primaryWeapon != kNoWeapon || unit->type == gTemplateGroupIDs.mcv) {
						gMissionSidePresenceFlags[side] &= ~MISSIONPRESENCEFLAGS_UNARMEDVEHICLESONLY;
					}
				}
			}
		}
		gUnitsExist[side] = !empty;
		return empty;
	}
	else {
		empty = true;
		object = sideState->buildingHead;
		while (object) {
			if (gBuildingTemplateAttributes[object->building.type].behavior != eBuildingBehaviorWall) {
				empty = false;
				object = 0;
			}
			else {
				object = object->next;
			}
		}
		gBuildingsExist[side] = !empty;
		return empty;
	}
}

// 0x004553E0
bf HasOppositionWithoutRelation(u1 side, u1 otherSide)
{
	u1 previous;
	bf result;
	u1 first;
	u1 second;
	previous = gDiplomacy[side][otherSide];
	gDiplomacy[side][otherSide] = eSideDiplomacyFriendly;
	result = false;
	for (first = 0; first < kMaxSides; first++) {
		if (gUnitsExist[first] || gBuildingsExist[first]) {
			for (second = 0; second < kMaxSides; second++) {
				if ((gUnitsExist[second] || gBuildingsExist[second]) &&
					(gDiplomacy[first][second] || gDiplomacy[second][first]))
				{
					result = true;
				}
			}
		}
	}
	gDiplomacy[side][otherSide] = previous;
	return result;
}

// 0x00455480
void RevealConcealedSurvivor(void)
{
	u4 side = (u4)gGameTicks % kMaxSides;
	bf concealedExists = false;
	bf visibleExists = false;
	TUnit *firstConcealed = 0;
	TUnit *unit;
	if (!gBuildingsExist[side]) {
		for (TObject *unitObject = GetSide(side)->unitHead; unitObject; unitObject = unitObject->next) {
			unit = &unitObject->unit;
			if (!(unit->flags & UFLAGS_AIRBORNE) && gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorSandworm) {
				if (unit->flags & UFLAGS_STEALTH) {
					concealedExists = true;
					if (!firstConcealed) {
						firstConcealed = unit;
					}
				}
				else {
					visibleExists = true;
				}
			}
		}
		if (concealedExists && !visibleExists) {
			UnitEndConcealment(firstConcealed);
		}
	}
}

// 0x00455500
u1 CreateSide(s4 unusedIndex)
{
	return CreateSide();
}
