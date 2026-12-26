/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_MISSION_H
#define DUNE_MISSION_H

#include "always.h"

#define kMissionConditionNameCount 64
#define kMissionConditionNameBytes 50
#define kMaxMissionEvents 64
#define kMaxMissionConditions 48
#define kMaxConditionsPerEvent 14
#define kMaxEventUnits 20

/// #BUG The text reader can write past the fourteen conditions. Byte 0x43 is padding and the parser does not assign it.
struct TMissionEvent
{
	s4 x;
	s4 y;
	u4 value;
	u1 conditionCount;
	u1 type;
	u1 unitCount;
	u1 side;
	u1 otherSide;
	u1 allegiance;
	u1 deployAction;
	s1 conditionIndices[kMaxConditionsPerEvent];
	bf conditionNegated[kMaxConditionsPerEvent];
	u1 unitTypes[kMaxEventUnits];
	u4 textId;
};

struct TMissionCondition
{
	u4 timer;
	u4 currentTimer;
	u4 value;
	s4 x;
	s4 y;
	float casualtyRatio;
	u1 side;
	u1 type;
	u1 buildingType;
	u1 unitTypeOrTimerOperator;
};

struct TMissionSettings
{
	u1 tech[8];
	u4 cash[8];
	u1 unknown0028[0x28]; // Only copied to and from the mission and save files.
};

struct TMissionVariables
{
	s4 harvestUnloadDelay;
	s4 harvestBlobValue;
	s4 harvestLoadSpiceDelay;
	u4 starportUpdateDelay;
	u4 starportStockIncreaseDelay;
	s4 starportStockIncreaseProb;
	s4 starportCostVariationPercent;
	u4 starportFrigateDelay;
	s4 refineryExplosionOffsetX;
	s4 refineryExplosionOffsetY;
	s4 harvesterDriveDistance;
	s4 repairDriveDistance;
	s4 buildingRepairValue;
	s4 unitRepairValue;
	s4 singlePlayerDelay;
	u1 numberOfFremen;
	u1 sandWormAppetite;
	u1 sandWormInitialSleep;
	u1 sandWormFedSleep;
	u1 sandWormShotSleep;
	u1 numberOfCrates;
	u1 cratesPerPlayer;
	u1 devastatorExplodeDelay;
	s4 ignoreDistance;
	s4 crateCash;
	bf showWarnings;
	u1 deathHandAccuracy;
};

/// #BUG Level 10 writes past the ten-row table: the parsed level is used without subtracting one.
struct TMissionTechPosition
{
	ch atreidesUnit;
	ch harkonnenUnit;
	ch ordosUnit;
	s1 spawnOffsetX;
	s1 spawnOffsetY;
};

#define kMissionTimerDisabled (-1)

extern TMissionVariables gMissionVariables;
extern TMissionCondition gMissionConditions[kMaxMissionConditions];
extern TMissionSettings gMissionSettings;
extern bf gUnitsExist[8];
extern bf gBuildingsExist[8];
extern u1 gMissionSidePresenceFlags[8];
extern bf gWin;
extern bf gLose;
extern ch gMissionEventNames[21][32];
extern ch gMissionDeployActionNames[5][32];
extern ch gMissionSideNames[8][32];
extern ch gMissionAllegianceNames[3][32];
extern ch gMissionConditionNames[kMissionConditionNameCount][kMissionConditionNameBytes];
extern u1 gMissionConditionCount;
extern u1 gMissionConditionEventCount;
extern TMissionEvent gMissionConditionEvents[kMaxMissionEvents];
extern ch gMissionConditionTypeNames[10][32];
extern bf gMissionGameOver;
extern bf gMissionHumanSidePresent;
extern ch gMissionAICommandNames[69][32];
extern ch gMissionAITaskNames[19][32];
extern ch gMissionAIJobNames[9][32];
extern ch gMissionVariableNames[27][32];
extern TMissionTechPosition gMissionTechPositions[][10];
extern ch gMissionSectionNames[4][20];
extern s4 gMissionTimerTicks;

void InitializeMissionSideState(void);
void ReadMission(void);
void LoadMission(const ch *filename);
bf ReadMissionSection(struct _iobuf *file);
bf ReadAISection(struct _iobuf *file);
u1 GetTypeIndex(const ch *lookupName, const ch *entries, u1 entryCount, s4 entryStride);
void ReadEventsSection(struct _iobuf *file);
void ReadEvent(TMissionEvent *event, ch *line, struct _iobuf *unusedFile);
void ParseName(const ch *source, ch *name);
void HandleCondition(void);
void HandleEvent(const TMissionEvent *event);
bf ReadVariables(void);
bf LoadTechPos(void);
bf RecountMissionSidePresence(u1 side, u1 selection);
bf HasOppositionWithoutRelation(u1 side, u1 otherSide);
void RevealConcealedSurvivor(void);
u1 CreateSide(s4 unusedIndex);

#endif
