/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#line 11 "C:\\MsDev\\Projects\\July2000\\code\\model.cpp"
#include "ai.h"
#include "display.h"
#include "error.h"
#include "model.h"

#include "coordinates.h"
#include "main.h"
#include "map.h"
#include "mission.h"
#include "networkcode/wchat.h"
#include "pathfind.h"
#include "setup.h"
#include "side.h"
#include "sound.h"
#include "uimanager.h"
#include "unit.h"
#include "world.h"
#include "winmain.h"

#include "network.h"
#include "uiobject.h"

#include "file.h"
#include "particle.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define kBulletLaunchHeightPixels 6

// 0x00455510
void ModelUnitPick(u1 side, u2 type)
{
	TSide *owner = GetSide(side);
	u4 position;
	for (position = 0; position < MAX_BUILDABLE_UNITS; position++) {
		if (owner->fUnitBuildJobs[position].itemType == type) {
			if (!owner->fUnitBuildJobs[position].onHold) return;
			if (!(owner->cashReal + owner->spiceReal) && gUnitTemplateAttributes[type].cost) return;
			owner->fUnitBuildJobs[position].onHold = false;
			if (side != gSideId) return;
			if (gUnitTemplateAttributes[type].isInfantry) {
				QueueHouseSound(HOUSE_SAMPLES("TRAINING"), eQueuedSoundRequireEmptyQueue, 0, 0);
			} else {
				QueueHouseSound(HOUSE_SAMPLES("BUILDING"), eQueuedSoundRequireEmptyQueue, 0, 0);
			}
			return;
		}
	}
	if (!CanUnitBeBuilt(side, type, true)) return;
	position = 0;
	while (owner->fUnitBuildJobs[position].itemType != -1) {
		position++;
		if (position >= MAX_BUILDABLE_UNITS) DebugFatal("HandleGameLoopEvents", "MAX_BUILDABLE_UNITS exceeded");
	}
	owner->fUnitBuildJobs[position].itemType = (u1)type;
	owner->fUnitBuildJobs[position].progress = 0;
	owner->fUnitBuildJobs[position].previousProgress = 0;
	owner->fUnitBuildJobs[position].accruedCost = 0.0f;
	owner->fUnitBuildJobs[position].paidCost = 0;
	owner->fUnitBuildJobs[position].onHold = false;
	if (!(owner->cashReal + owner->spiceReal)) {
		owner->fUnitBuildJobs[position].onHold = true;
		if (side != gSideId) return;
		if (gUnitTemplateAttributes[type].behavior == eUnitBehaviorOrnithopter) return;
		if (gUnitTemplateAttributes[type].behavior == eUnitBehaviorDeathHand) return;
		if (gUnitTemplateAttributes[type].behavior == eUnitBehaviorSaboteur) return;
		if (gUnitTemplateAttributes[type].behavior == eUnitBehaviorFremen) return;
		QueueHouseSound(HOUSE_SAMPLES("LOWMONEY"), eQueuedSoundAvoidDuplicates, 0, 0);
	} else {
		if (side != gSideId) return;
		if (gUnitTemplateAttributes[type].behavior == eUnitBehaviorOrnithopter) return;
		if (gUnitTemplateAttributes[type].behavior == eUnitBehaviorDeathHand) return;
		if (gUnitTemplateAttributes[type].behavior == eUnitBehaviorSaboteur) return;
		if (gUnitTemplateAttributes[type].behavior == eUnitBehaviorFremen) return;
		if (gUnitTemplateAttributes[type].isInfantry) {
			QueueHouseSound(HOUSE_SAMPLES("TRAINING"), eQueuedSoundRequireEmptyQueue, 0, 0);
		} else {
			QueueHouseSound(HOUSE_SAMPLES("BUILDING"), eQueuedSoundRequireEmptyQueue, 0, 0);
		}
	}
}

/// #BUG Production can fill ten slots, but a cancel order cannot reach the last two.
// 0x00455750
void ModelUnitCancel(u1 side, u2 type)
{
	TSide *owner = GetSide(side);
	u4 position = 0;
	while (owner->fUnitBuildJobs[position].itemType != type) {
		position++;
		if (position >= 8) return;
	}
	if (owner->fUnitBuildJobs[position].onHold || owner->fUnitBuildJobs[position].progress == kBuildProgressComplete) {
		u4 cost = GetUnitCost(type, side);
		owner->AddCashDrip(cost * owner->fUnitBuildJobs[position].progress / kBuildProgressComplete);
		owner->fUnitBuildJobs[position].itemType = -1;
		if (side == gSideId) {
			QueueHouseSound(HOUSE_SAMPLES("CANCELLED"), eQueuedSoundRequireEmptyQueue, 0, 0);
		}
	} else {
		owner->fUnitBuildJobs[position].onHold = true;
		if (side == gSideId) {
			QueueHouseSound(HOUSE_SAMPLES("ONHOLD"), eQueuedSoundRequireEmptyQueue, 0, 0);
		}
	}
}

// 0x004C93E8
static const TCellSpotLocation gModelCellspotLocations[kCellSpotCount] = {
	{16, 21}, {23, 14}, {23, 26}, {7, 26}, {7, 14}
};

// 0x00455870
u2 ModelAddUnit(u1 side, u1 unitType,
	u1 spawnX, u1 spawnY,
	u1 targetX, u1 targetY,
	s1 offsetX, s1 offsetY)
{
	u1 behavior = gUnitTemplateAttributes[unitType].behavior;
	if (IS_GROUND_BEHAVIOR(behavior)) {
		if (spawnX >= gGameMap.width || spawnY >= gGameMap.height) {
			DebugFatal("ModelAddUnit", "Unit added at %d %d, outside map area", spawnX, spawnY);
		}
		u4 flags = gGameMap.map[gCellRows[spawnY] + spawnX].flags;
		if ((flags & CFLAGS_HASBUILDING) && (flags & kMapCellSideMask) != side) return kNoPoolIndex;
	}
	TSide *owner = GetSide(side);
	s1 tileX = spawnX;
	s1 tileY = spawnY;
	if (!owner->active) return kNoPoolIndex;
	TObject *object = owner->TakePoolSlot();
	if (object) {
		TUnit *unit = &object->unit;
		TUnitTemplateAttributes *attributes = &gUnitTemplateAttributes[unitType];
		owner->fUnitsBuilt++;
		owner->fUnitsBuiltByType[unitType]++;
		unit->health = attributes->hitPoints;
		unit->flags = attributes->flags;
		unit->type = unitType;
		unit->state = esWaiting;
		unit->oldState = kUnitOldStateUnset;
		unit->selectedGroup = false;
		unit->turnCountdown = attributes->turningSpeed;
		unit->barrelTurnCountdown = attributes->barrelTurningSpeed;
		unit->firingCountdown = attributes->rateOfFire;
		unit->concealmentCountdown = 0;
		unit->animationFrame = 0;
		unit->stateDelay = 0;
		unit->infantryAnimation = 0;
		unit->infantryAnimationBank = 0;
		if (attributes->isInfantry) {
			unit->destructionCountdown = 50;
		} else {
			unit->destructionCountdown = 10;
		}
		unit->smokeCountdown = 0;
		unit->colourFlashCountdown = 0;
		unit->aiGroup = kNoAIGroup;
		unit->enemyIndex = kNoPoolIndex;
		unit->enemySide = side;
		unit->activityAge = 0xff;
		unit->firingAge = 0xff;
		unit->blockFromAge = 0xff;
		unit->behaviorData = 0;
		unit->speed = attributes->speed;
		unit->damageSourceIndex = kNoPoolIndex;
		unit->damageSourceSide = kNoSideIndex;
		unit->refineryIndex = kNoPoolIndex;
		unit->repairPadIndex = kNoPoolIndex;
		unit->routeCount = 0;
		unit->routeLength = 0;
		unit->routeMode = ePathRouteStrictOccupancy;
		unit->routeBlocked = 0;
		unit->routeDelay = 0;
		unit->x = (tileX * kMapTilePixels + kMapTileCenterPixels + offsetX) * kPositionOnePixel;
		unit->y = (tileY * kMapTilePixels + kMapTileCenterPixels + offsetY) * kPositionOnePixel;
		unit->height = 0;
		if (spawnX != targetX || spawnY != targetY) {
			unit->facing = GetGridFacing(spawnX, spawnY, targetX, targetY);
		} else {
			unit->facing = 0;
		}
		unit->barrelFacing = 0;
		unit->targetBarrelFacing = 0;
		unit->targetX = targetX;
		unit->targetY = targetY;
		unit->destinationPixelX = 0;
		unit->destinationPixelY = 0;
		unit->movementSteps = 0;
		unit->blockFromX = spawnX;
		unit->blockFromY = spawnY;
		unit->blockToX = spawnX;
		unit->blockToY = spawnY;
		unit->savedTargetX = spawnX;
		unit->savedTargetY = spawnY;
		unit->cellSlotTo = 0;
		unit->cellSlotFrom = 0;
		object->recordKind = eObjectKindUnit;
		object->headLink = &owner->unitHead;
		object->tailLink = &owner->unitTail;
		owner->fLastAddedUnit = &object->unit;
		owner->AddThingToLists(object, eObjectKindUnit);
		owner->currentUnits[unit->type]++;
		behavior = gUnitTemplateAttributes[unitType].behavior;
		if (behavior == eUnitBehaviorDeathHand) {
			unit->flags |= (UFLAGS_DEATHHANDMISSILE | UFLAGS_AIRBORNE);
			unit->height = kAircraftHeightPixels * kPositionOnePixel;
			unit->facing = 0;
			unit->behaviorData = 8;
			UnitAdjustState(unit, esMoving);
			unit->targetX = gGameMap.width / 2;
			unit->targetY = gGameMap.height / 2;
		} else if (behavior == eUnitBehaviorHarvester) {
			owner->harvesterCount++;
			unit->refineryIndex = GetRefineryIndex(side);
		} else if (behavior == eUnitBehaviorCarryall) {
			owner->fCarryallCount++;
			unit->height = kAircraftHeightPixels * kPositionOnePixel;
			unit->flags |= UFLAGS_AIRBORNE;
			owner->queueCount++;
			owner->queueMinimumCount++;
			if (owner->queueCount >= kPickupQueueSize) owner->queueCount = kPickupQueueSize;
			s2 x = targetX;
			s2 y = targetY;
			u1 facing = GetFacingRelativeToMap(&x, &y, 0);
			unit->barrelFacing = facing;
			unit->facing = facing;
			unit->x = x * kMapTilePixels * kPositionOnePixel;
			unit->y = y * kMapTilePixels * kPositionOnePixel;
			unit->blockFromX = (u1)x;
			unit->blockFromY = (u1)y;
			unit->blockToX = (u1)x;
			unit->blockToY = (u1)y;
			unit->savedTargetX = (u1)x;
			unit->savedTargetY = (u1)y;
			unit->targetX = spawnX;
			unit->targetY = spawnY;
			UnitAdjustState(unit, esMoving);
		} else if (behavior == eUnitBehaviorFrigate) {
			unit->height = kAircraftHeightPixels * kPositionOnePixel;
			unit->flags |= UFLAGS_AIRBORNE;
		} else if (behavior == eUnitBehaviorOrnithopter) {
			unit->height = kAircraftHeightPixels * kPositionOnePixel;
			unit->flags |= UFLAGS_AIRBORNE;
		} else if (behavior == eUnitBehaviorBird) {
			unit->height = kAircraftHeightPixels * kPositionOnePixel;
			unit->flags |= UFLAGS_AIRBORNE;
		}
		if ((spawnX != targetX || spawnY != targetY) && gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorDeathHand && gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorCarryall) {
			UnitAdjustState(unit, esMovingSimple);
		} else if (attributes->behavior == eUnitBehaviorHarvester) {
			UnitAdjustState(unit, esHarvestSearch);
		} else if (side != gSideId && !gIsNetworkGame) {
			u1 behavior = gUnitTemplateAttributes[unit->type].behavior;
			if (behavior != eUnitBehaviorCarryall && behavior != eUnitBehaviorFrigate && behavior != eUnitBehaviorDeathHand) UnitAdjustState(unit, esGuarding);
		}
		if (gUnitTemplateAttributes[unitType].behavior == eUnitBehaviorSandworm) {
			unit->stateDelay = gMissionVariables.sandWormInitialSleep;
			UnitAdjustState(unit, esSandwormSleeping);
			unit->flags |= UFLAGS_SKIPINFANTRYDRAW;
		}
		if (unit->state == esMovingSimple && (unit->targetX >= 128 || unit->targetY >= 128)) {
			DebugFatal("Model.cpp", "ModelAddUnit: targetX = %d, targetY = %d", unit->targetX, unit->targetY);
		}
		if (unit->state == esDestroyed) DebugFatal("ModelAddUnit", "Error - exploding");
		behavior = gUnitTemplateAttributes[unitType].behavior;
		if (IS_GROUND_BEHAVIOR(behavior)) {
			if (gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags & CFLAGS_HASUNIT) {
				DebugFatal("ModelAddUnit", "Tile already occupied by unit");
			}
			if (gUnitTemplateAttributes[unitType].isInfantry) {
				bf found = false;
				u4 mask = CFLAGS_LASTINFANTRYSLOT;
				u1 slot = kCellSpotCount - 1;
				u4 flags = gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags;
				while (!found) {
					if (!(flags & mask)) {
						found = true;
					} else {
						mask >>= 1;
						slot--;
					}
					if (mask < CFLAGS_FIRSTINFANTRYSLOTMASK) {
						found = true;
						mask = 0;
					}
				}
				if (!mask) {
					DebugFatal("Model.cpp", "Couldn't find free slot for bloke");
				} else {
					gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~kMapCellSideMask;
					gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags |= mask | side;
					gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~kMapCellInfantrySideMask;
					gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags |= side << kMapCellInfantrySideShift;
					unit->cellSlotTo = slot;
					unit->cellSlotFrom = slot;
					unit->x += (gModelCellspotLocations[slot].x - kMapTileCenterPixels) * kPositionOnePixel;
					unit->y += (gModelCellspotLocations[slot].y - kMapTileCenterPixels) * kPositionOnePixel;
				}
			} else {
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~kMapCellSideMask;
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags |= side | CFLAGS_HASUNIT;
			}
		}
		if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorFremen) unit->flags |= UFLAGS_CANCONCEAL;
#if DUNE_PATCH > 103
		if (!strcmpi(gUnitResourceNames[unit->type], "Stealth Raider")) unit->flags |= UFLAGS_CANCONCEAL;
#endif
		return object->index;
	}
	QueueMessage(GetTextString(GetTextID("ReachedUnitLimit"), true), -1);
	return kNoPoolIndex;
}

// 0x00455FC0
void ModelBuildBuildingPick(u1 side, u2 buildingType)
{
	TSide *owner = GetSide(side);
	if (buildingType >= kMaxAllowableBuildingTypes) DebugFatal("ModelBuildBuildingPick", "buildingType >= kMaxAllowableBuildingTypes, %d", buildingType);
	if (owner->fBuildingBuildJob.itemType < 0) {
		owner->fBuildingBuildJob.itemType = buildingType;
		owner->fBuildingBuildJob.progress = 0;
		owner->fBuildingBuildJob.previousProgress = 0;
		owner->fBuildingBuildJob.accruedCost = 0.0f;
		owner->fBuildingBuildJob.paidCost = 0;
		owner->fBuildingBuildJob.onHold = false;
		owner->fBuildingBuildJob.specialOrderPending = false;
		if (!(owner->cashReal + owner->spiceReal)) {
			owner->fBuildingBuildJob.onHold = true;
			if (side == gSideId) {
				QueueHouseSound(HOUSE_SAMPLES("LOWMONEY"), eQueuedSoundAvoidDuplicates, 0, 0);
			}
		} else if (side == gSideId) {
			QueueHouseSound(HOUSE_SAMPLES("BUILDING"), eQueuedSoundRequireEmptyQueue, 0, 0);
		}
	} else if (owner->fBuildingBuildJob.onHold && owner->cashReal + owner->spiceReal) {
		owner->fBuildingBuildJob.onHold = false;
		if (side == gSideId) {
			QueueHouseSound(HOUSE_SAMPLES("BUILDING"), eQueuedSoundRequireEmptyQueue, 0, 0);
		}
	}
}

// 0x004560F0
void ModelBuildBuildingCancel(u1 side, u2 buildingType)
{
	TSide *owner = GetSide(side);
	s4 index = owner->fBuildingBuildJob.itemType;
	if (buildingType != index) return;
	if (owner->fBuildingBuildJob.onHold || owner->fBuildingBuildJob.progress >= kBuildProgressComplete) {
		if (index < 0) DebugFatal("ModelBuildBuildingCancel", "Invalid index");
		u4 cost = GetBuildingCost(index, 0, side);
		owner->AddCashDrip(cost * owner->fBuildingBuildJob.progress / kBuildProgressComplete);
		owner->fBuildingBuildJob.itemType = -1;
		if (side == gSideId) {
			QueueHouseSound(HOUSE_SAMPLES("CANCELLED"), eQueuedSoundRequireEmptyQueue, 0, 0);
		}
	} else {
		owner->fBuildingBuildJob.onHold = true;
#if DUNE_PATCH > 102
		owner->fBuildingBuildJob.specialOrderPending = false;
#endif
		if (side == gSideId) {
			QueueHouseSound(HOUSE_SAMPLES("ONHOLD"), eQueuedSoundRequireEmptyQueue, 0, 0);
		}
	}
}

// 0x00456210
void AddConcrete(u1 side, u1 type, u1 x, u1 y, bf unused, u4 placementMask)
{
	GetSide(side);
	u4 bit = 1;
	for (u4 row = 0; row < kBuildingFootprintSide; row++) {
		for (u4 column = 0; column < kBuildingFootprintSide; column++) {
			if ((us4)(column + x) < gGameMap.width && (us4)(row + y) < gGameMap.height && (placementMask & bit)) {
				if (side == gSideId) RevealBuildingShroud(type, x + column, y + row);
				u4 flags = gGameMap.map[gCellRows[y + row] + x + column].flags;
				if (!(flags & CFLAGS_PLACEMENTBLOCKEDMASK) && (flags & CFLAGS_BUILDABLE) && !(flags & CFLAGS_CONCRETE) && y + row > 0) {
					gGameMap.map[gCellRows[y + row] + x + column].craterDamage = 0;
#line SOURCE_LINE(663, 663, 671) SOURCE_FILE(model.cpp)
					switch (Random(__FILE__, __LINE__) % 3) {
#line 397 SOURCE_FILE(model.cpp)
						case 0: gGameMap.map[gCellRows[y + row] + x + column].tileIndex = 651; break;
						case 1: gGameMap.map[gCellRows[y + row] + x + column].tileIndex = 671; break;
						case 2: gGameMap.map[gCellRows[y + row] + x + column].tileIndex = 691; break;
					}
					gGameMap.map[gCellRows[y + row] + x + column].flags &= ~kMapCellConcreteSideMask;
					gGameMap.map[gCellRows[y + row] + x + column].flags |= (side << kMapCellConcreteSideShift) | CFLAGS_CONCRETE;
				}
			}
			bit *= 2;
		}
	}
}

// 0x004563B0
u2 ModelAddBuilding(u1 side, u1 type, u1 x, u1 y,
	bf instant, bf suppressExtras, bf suppressConyardAnimation)
{
	u4 buildTileCount, concreteTileCount;
	TSide *owner = GetSide(side);
	if (owner->active) {
		TObject *object = owner->TakePoolSlot();
		if (object) {
			TBuilding *building = &object->building;
			owner->fBuildingsBuilt++;
			owner->fBuildingsBuiltByType[type]++;
			TBuildingTemplateAttributes *attributes = &gBuildingTemplateAttributes[type];
			building->type = type;
			building->state = eBuildingStateIdle;
			building->selected = false;
			building->health = attributes->hitPoints;
			building->barrelTurnCountdown = attributes->barrelTurningSpeed;
			building->firingCountdown = attributes->rateOfFire;
			building->enemySide = side;
			building->enemyIndex = kNoPoolIndex;
			building->ownerSide = side;
			building->objectIndex = object->index;
			building->damageSourceIndex = kNoPoolIndex;
			building->damageSourceSide = kNoSideIndex;
			if (attributes->behavior == eBuildingBehaviorConstruction) {
			}
			if (!(attributes->flags & BTFLAGS_FREMENBARRACKS) &&
				(instant || (attributes->behavior == eBuildingBehaviorConstruction && !suppressExtras))) {
				AddConcrete(side, type, x, y, instant, attributes->skirtMask);
			}
			GetBuildingOnConcreteCount(side, type, x, y, &buildTileCount, &concreteTileCount);
			building->artFrame = 0;
			building->unknown003A = 0;
			building->destructionCountdown = 0;
			building->smokeCountdown = 0;
			building->colourFlashCountdown = 0;
			building->flags = gBuildingTemplateAttributes[building->type].flags;
			building->animationFrame = 0;
			if (!(attributes->flags & BTFLAGS_FREMENBARRACKS)) {
				building->health = (s4)building->health / 2 + concreteTileCount * building->health / 2 / buildTileCount;
				if (concreteTileCount != buildTileCount) {
					building->flags |= BFLAGS_HEALTHDECAY;
				}
			}
			building->activityAge = 0xff;
			building->x = x * kMapTilePixels * kPositionOnePixel;
			building->y = (y * kMapTilePixels + gBuildingTemplateAttributes[type].artHeight) * kPositionOnePixel;
			building->wallImage = 0;
			building->barrelFacing = 0;
			building->minTileX = x;
			building->minTileY = y;
			building->maxTileX = x;
			building->maxTileY = y;
			u4 solidMask = gBuildingTemplateAttributes[type].occupancyMask;
			u4 bit = 1;
			for (u4 row = 0; row < kBuildingFootprintSide; row++) {
				for (u4 column = 0; column < kBuildingFootprintSide; column++) {
					if (solidMask & bit) {
						if (building->maxTileX < x + column) building->maxTileX = x + column;
						if (building->maxTileY < y + row) building->maxTileY = y + row;
					}
					bit *= 2;
				}
			}
			building->addedTick = gGameTicks;
			if (!instant && gBuildupArtFrames[building->type]) {
				building->buildupFrame = 0;
				building->buildupStartTick = gGameTicks;
				building->flags |= BFLAGS_BUILDUPACTIVE;
			}
			object->headLink = &owner->buildingHead;
			object->tailLink = &owner->buildingTail;
			owner->buildingCounts[gBuildingTemplateAttributes[type].logicalGroup]++;
			owner->AddThingToLists(object, eObjectKindBuilding);
			owner->RecalcBuildings();
			switch (gBuildingTemplateAttributes[type].behavior) {
				case eBuildingBehaviorConstruction:
					if (owner->primaryConyard == kNoPoolIndex) {
						owner->primaryConyard = object->index;
						building->flags |= BFLAGS_PRIMARY;
					}
					break;
				case eBuildingBehaviorLightFactory:
					if (owner->primaryLightFactory == kNoPoolIndex) {
						owner->primaryLightFactory = object->index;
						building->flags |= BFLAGS_PRIMARY;
					}
					break;
				case eBuildingBehaviorHeavyFactory:
					if (owner->primaryHeavyFactory == kNoPoolIndex) {
						owner->primaryHeavyFactory = object->index;
						building->flags |= BFLAGS_PRIMARY;
					}
					break;
				case eBuildingBehaviorHighTechFactory:
					if (owner->primaryHighTech == kNoPoolIndex) {
						owner->primaryHighTech = object->index;
						building->flags |= BFLAGS_PRIMARY;
					}
					break;
				case eBuildingBehaviorAtreidesHighTechFactory:
					if (owner->primaryAtHighTech == kNoPoolIndex) {
						owner->primaryAtHighTech = object->index;
						building->flags |= BFLAGS_PRIMARY;
					}
					break;
				case eBuildingBehaviorBarracks:
					if (owner->primaryBarracks == kNoPoolIndex) {
						owner->primaryBarracks = object->index;
						building->flags |= BFLAGS_PRIMARY;
					}
					break;
				case eBuildingBehaviorWOR:
					if (owner->primaryWor == kNoPoolIndex) {
						owner->primaryWor = object->index;
						building->flags |= BFLAGS_PRIMARY;
					}
					break;
				case eBuildingBehaviorStarPort:
					if (owner->primaryStarport == kNoPoolIndex) {
						owner->primaryStarport = object->index;
						building->flags |= BFLAGS_PRIMARY;
					}
					break;
				case eBuildingBehaviorAtreidesPalace:
					if (owner->fPrimaryAtreidesPalace == kNoPoolIndex) {
						owner->fPrimaryAtreidesPalace = object->index;
						building->flags |= BFLAGS_PRIMARY;
					}
					break;
				case eBuildingBehaviorHarkonnenPalace:
					if (owner->fPrimaryHarkonnenPalace == kNoPoolIndex) {
						owner->fPrimaryHarkonnenPalace = object->index;
						building->flags |= BFLAGS_PRIMARY;
					}
					break;
				case eBuildingBehaviorOrdosPalace:
					if (owner->fPrimaryOrdosPalace == kNoPoolIndex) {
						owner->fPrimaryOrdosPalace = object->index;
						building->flags |= BFLAGS_PRIMARY;
					}
					break;
			}
			if (!instant && owner->primaryConyard != kNoPoolIndex && !suppressConyardAnimation) {
				owner->objectArray[owner->primaryConyard].building.flags |= BFLAGS_ANIMATIONONCE;
			}
			if (side == gSideId) RevealBuildingShroud(type, x, y);
			MarkBuildingTileData(side, type, x, y);
			if (gBuildingTemplateAttributes[type].behavior == eBuildingBehaviorRefinery && !suppressExtras) {
				u1 delivery = 0;
				while (owner->deliveries[delivery].status == eSideDeliveryPending) {
					if (++delivery >= kMaxDeliveries) DebugFatal("Model.Cpp", "Too many deliveries (New harv.)");
				}
				owner->deliveries[delivery].status = eSideDeliveryPending;
				owner->deliveries[delivery].dispatched = false;
				owner->deliveries[delivery].x = x + 2;
				owner->deliveries[delivery].y = y + 1;
				owner->deliveries[delivery].tick = gGameTicks;
				owner->deliveries[delivery].deployAction = 4;
				owner->deliveries[delivery].type = eSideDeliveryCarryall;
				owner->deliveries[delivery].unitTypes[0] = gTemplateGroupIDs.harvester;
				owner->deliveries[delivery].unitTypes[1] = kDeliveryUnitTerminator;
			}
			if (gBuildingTemplateAttributes[type].behavior == eBuildingBehaviorWall || gBuildingTemplateAttributes[type].behavior == eBuildingBehaviorTurret) {
				building->wallImage = ResolveWall(x, y);
				CheckAdjacentWalls(x, y);
			}
			if (gBuildingTemplateAttributes[type].flags & BTFLAGS_HASSKIRT) AddSkirt(x, y, type);
			return object->index;
		} else {
			QueueMessage(GetTextString(GetTextID("ReachedUnitLimit"), true), -1);
		}
	}
	return kNoPoolIndex;
}

/// #BUG The zero-distance path without the fall flag leaks a pool slot.
// 0x00456A30
u2 ModelAddBullet(u1 side, u1 bulletType, u4 delay,
	u2 sourceIndex, u2 sourceX, u2 sourceY,
	u2 targetX, u2 targetY, u2 targetIndex, s1 targetSide)
{
	if (bulletType >= kMaxAllowableBulletTypes) {
		DebugFatal("Model.CPP", "bulletType >= kMaxAllowableBulletTypes (%d)", bulletType);
		return kNoPoolIndex;
	}
	TSide *owner = GetSide(side);
	TObject *object = owner->TakePoolSlot();
	if (object) {
		TBullet *bullet = &object->bullet;
		bullet->type = bulletType;
		bullet->sourceIndex = sourceIndex;
		bullet->launchDelay = delay;
		bullet->x = sourceX * kPositionOnePixel;
		bullet->y = sourceY * kPositionOnePixel;
		bullet->targetX = targetX;
		bullet->targetY = targetY;
		bullet->height = kBulletLaunchHeightPixels * kPositionOnePixel;
		bullet->flags = gBulletTemplateAttributes[bulletType].flags;
		bullet->unknown001B = gBulletTemplateAttributes[bulletType].unknown0013; /// #BUG The target check admits index 1000 and side 8.
		if ((targetIndex > kMaxUnitsPerSide && targetIndex != kNoPoolIndex) || targetSide > kMaxSides || targetSide < -1) {
			DebugFatal("MODEL.CPP", "ModelAddBullet - daft values for homing (S:%d, I:%d)", targetSide, targetIndex);
		}
		bullet->homingIndex = targetIndex;
		bullet->homingSide = targetSide;
		s4 dx = bullet->targetX - bullet->x / kPositionOnePixel;
		s4 dy = bullet->targetY - bullet->y / kPositionOnePixel;
		s4 squaredDistance = dx * dx + dy * dy;
		s4 distance = sqrt(squaredDistance);
		s4 speed = gBulletTemplateAttributes[bullet->type].projectileSpeed; /// #BUG A zero projectile speed divides by zero before the distance check.
		s4 travelTime = distance * kPositionOnePixel / speed;
		if (bullet->flags & BULLETFLAGS_CAPTURELENS) travelTime = gBulletTemplateAttributes[bullet->type].range * kPositionOnePixel / speed;
		bullet->remainingFlightTicks = travelTime;
		bullet->projectileSpeed = speed;
		bullet->ownerSide = side;
		if (!distance) {
			if (!(bullet->flags & BULLETFLAGS_FALLTOIMPACT)) return kNoPoolIndex;
			bullet->velocityY = 0;
			bullet->velocityX = 0;
		} else {
			bullet->velocityX = speed * dx / distance;
			bullet->velocityY = speed * dy / distance;
		}
		if (bullet->flags & BULLETFLAGS_APPLYGRAVITY) {
			bullet->fallSpeed = -kBulletGravity * travelTime / 2;
			bullet->flags |= BULLETFLAGS_DRAWSHADOW;
		}
		if (bullet->flags & BULLETFLAGS_FALLTOIMPACT) {
			bullet->flags |= BULLETFLAGS_DRAWSHADOW;
			if (sourceIndex == kNoPoolIndex) DebugFatal("Model.cpp", "Firer was illegal");
			bullet->height = GetSide(side)->objectArray[sourceIndex].unit.height;
			bullet->fallSpeed = 0;
		}
		if (bullet->flags & BULLETFLAGS_HOMING) bullet->remainingFlightTicks = travelTime * 2;
		if (gBulletArtDirectionCounts[bulletType] > 1 && !(bullet->flags & BULLETFLAGS_ANIMATE)) {
			u1 facing = GetFacing(sourceX, sourceY, targetX, targetY) / (kFacingCount / gBulletArtDirectionCounts[bulletType]);
			bullet->animationFrame = facing;
			bullet->facing = facing;
		} else {
			bullet->animationFrame = 0;
			bullet->facing = 0;
		}
		bullet->previousFacing = bullet->facing;
		object->headLink = &owner->bulletHead;
		object->tailLink = &owner->bulletTail;
		owner->AddThingToLists(object, eObjectKindBullet);
		return object->index;
	}
	return kNoPoolIndex;
}

/// #BUG With all ten slots busy, the timer reset misses the chosen explosion and clears gColorDarkRed16.
// 0x00456D50
void AddOverlayExplosion(s4 x, s4 y)
{
	u4 index;
	u4 frames = gExplosionArtFrameCounts[gTemplateGroupIDs.overlayExplosionBank];
	for (index = 0; index < kMaxOverlayExplosions; index++) {
		if (gOverlayExplosions[index].frame >= frames) {
			gOverlayExplosions[index].x = x;
			gOverlayExplosions[index].y = y;
			gOverlayExplosions[index].frame = 0;
			gOverlayExplosions[index].frameTicks = 0;
			return;
		}
	}
	u4 oldestFrame = 0;
	s4 selected = 0;
	for (index = 0; index < kMaxOverlayExplosions; index++) {
		if (gOverlayExplosions[index].frame > oldestFrame) {
			oldestFrame = gOverlayExplosions[index].frame;
			selected = index;
		}
	}
	gOverlayExplosions[selected].x = x;
	gOverlayExplosions[selected].y = y;
	gOverlayExplosions[selected].frame = 0;
	gOverlayExplosions[index].frameTicks = 0;
}

// 0x00456DF0
u2 ModelAddExplosion(u1 side, u1 explosionType, u2 x, u2 y,
	s4 height, u4 flags, u1 drawDelay, s4 velocityX, s4 velocityY)
{
	if (explosionType >= kMaxAllowableExplosionTypes) {
		DebugFatal("Model.CPP", "explosionType >= kMaxAllowableExplosionTypes (%d)", explosionType);
		return kNoPoolIndex;
	}
	TSide *owner = GetSide(side);
	TObject *object = owner->TakePoolSlot();
	if (object) {
		TExplosion *explosion = &object->explosion;
		explosion->type = explosionType;
		explosion->x = x * kPositionOnePixel;
		explosion->y = y * kPositionOnePixel;
		explosion->height = height;
		explosion->animationFrame = 0;
		explosion->attachedIndex = kNoPoolIndex;
		explosion->flags = gExplosionArtFlags[explosionType];
		if (flags & EXPLOSIONFLAGS_DELAYDRAWING) explosion->delay = drawDelay;
		else explosion->delay = 0;
		explosion->flags ^= flags;
		if (explosion->flags & EXPLOSIONFLAGS_APPLYVELOCITY) {
			explosion->velocityX = velocityX;
			explosion->velocityY = velocityY;
		}
		object->headLink = &owner->explosionHead;
		object->tailLink = &owner->explosionTail;
		owner->AddThingToLists(object, eObjectKindExplosion);
		return object->index;
	}
	return kNoPoolIndex;
}

// 0x00456EE0
void ModelBuildingSell(u1 side, u2 index)
{
	TBuilding *building = GetBuilding(side, index);
	if (!building) return;
	if ((building->flags & BFLAGS_SELLBLOCKED) || building->state == eBuildingStateDestroyed) return;
	building->buildupFrame = 3 * gBuildupArtFrames[building->type];
	if (building->buildupFrame) {
		building->flags |= BFLAGS_SELLANIMATED;
		building->buildupFrame--;
		building->buildupStartTick = gGameTicks;
		building->ownerSide = side;
		building->objectIndex = index;
		building->selected = false;
	} else {
		building->flags |= BFLAGS_SELLIMMEDIATE;
	}
	if (side == gSideId && gBuildingTemplateAttributes[building->type].behavior != eBuildingBehaviorWall) {
		QueueHouseSound(HOUSE_SAMPLES("SELL"), eQueuedSoundRequireEmptyQueue, 0, 0);
	}
}

// 0x00456FB0
void ModelBuildingRepair(u1 side, u2 index)
{
	TBuilding *building = GetBuilding(side, index);
	if (building) building->flags ^= BFLAGS_REPAIRENABLED;
}

/// #BUG An empty starport slot reads before pendingUnitCounts and can distort the order limit.
// 0x00456FD0
void ModelStarportPick(u1 side, u2 type)
{
	TSide *owner = GetSide(side);
	u4 count = 0;
	for (u4 i = 0; i < kStarportSlotCount; i++) count += owner->pendingUnitCounts[owner->starportTypes[i]];
	if (count < 6 && owner->stockCounts[type] && owner->pendingUnitCounts[type] < 5) {
		if (owner->SpendMoney(owner->starportPrices[type], "ModelStarportPick()")) {
			owner->refund += owner->starportPrices[type];
			owner->pendingUnitCounts[type]++;
			owner->stockCounts[type]--;
		} else if (side == gSideId) {
			QueueHouseSound(HOUSE_SAMPLES("LOWMONEY"), eQueuedSoundAvoidDuplicates, 0, 0);
		}
	}
}

// 0x004570D0
void ModelStarportUnpick(u1 side, u2 type)
{
	TSide *owner = GetSide(side);
	if (owner->pendingUnitCounts[type]) {
		owner->pendingUnitCounts[type]--;
		owner->stockCounts[type]++;
		owner->AddCashDrip(owner->starportPrices[type]);
		owner->refund -= owner->starportPrices[type];
	}
}

/// #BUG A full queue can use delivery slot 10. Forty units put the terminator past the payload.
// 0x00457140
void ModelStarportPurchase(u1 side)
{
	s4 total = 0;
	TSide *owner = GetSide(side);
	owner->fStarportPurchasePending = false;
	if (owner->primaryStarport == kNoPoolIndex) {
		owner->ApplyRefund();
		return;
	}
	u1 slot = 0;
	while (owner->deliveries[slot].status == eSideDeliveryPending) {
		slot++;
		if (slot > kMaxDeliveries) DebugFatal("MISSION.CPP", "Too many deliveries");
	}
	owner->deliveries[slot].status = eSideDeliveryPending;
	owner->deliveries[slot].dispatched = false;
	owner->deliveries[slot].x = 0;
	owner->deliveries[slot].y = 0;
	owner->deliveries[slot].tick = gGameTicks + gMissionVariables.starportFrigateDelay;
	owner->deliveries[slot].type = eSideDeliveryFrigate;
	u1 count = 0;
	u1 i;
	for (u1 type = 0; type < kMaxAllowableUnitTypes; type++) {
		for (i = 0; i < owner->pendingUnitCounts[type]; i++) {
			total++;
			owner->deliveries[slot].unitTypes[count++] = type;
			if (count > kMaxDeliverySize) DebugFatal("ModelStarportPurchase", "kMaxDeliverySize exceeded");
		}
	}
	owner->deliveries[slot].unitTypes[count] = kDeliveryUnitTerminator;
	for (u2 j = 0; j < kMaxAllowableUnitTypes; j++) owner->pendingUnitCounts[j] = 0;
	if (!total)
		owner->deliveries[slot].status = eSideDeliveryInactive;
	else
		owner->fStarportDeliveryPending = true;
}

// 0x004572F0
void ModelStarportCancel(u1 side)
{
	TSide *owner = GetSide(side);
	for (u2 i = 0; i < kMaxAllowableUnitTypes; i++) {
		owner->stockCounts[i] += owner->pendingUnitCounts[i];
		owner->AddCashDrip(owner->starportPrices[i] * owner->pendingUnitCounts[i]);
		owner->pendingUnitCounts[i] = 0;
	}
	owner->refund = 0;
}

// 0x00457350
void ModelUpgradePick(u1 side, s4 buildingGroupType)
{
	TSide *owner = GetSide(side);
	if (buildingGroupType >= kMaxAllowableBuildingTypes) DebugFatal("ModelUpgradePick", "buildingGroupType >= kMaxAllowableBuildingTypes, %d", buildingGroupType);
	if (!CanBuildingBeUpgraded(side, buildingGroupType)) return;
	if (owner->fUpgradeBuildJob.itemType < 0) {
		owner->fUpgradeBuildJob.itemType = owner->MyVersionOfBuilding(buildingGroupType, false);
		owner->fUpgradeBuildJob.progress = 0;
		owner->fUpgradeBuildJob.previousProgress = 0;
		owner->fUpgradeBuildJob.accruedCost = 0.0f;
		owner->fUpgradeBuildJob.paidCost = 0;
		owner->fUpgradeBuildJob.onHold = false;
		if (!(owner->cashReal + owner->spiceReal)) {
			owner->fUpgradeBuildJob.onHold = true;
			if (side == gSideId) {
				QueueHouseSound(HOUSE_SAMPLES("LOWMONEY"), eQueuedSoundAvoidDuplicates, 0, 0);
			}
			return;
		}
		if (side == gSideId) {
			QueueHouseSound(HOUSE_SAMPLES("BUILDUPGRADE"), eQueuedSoundRequireEmptyQueue, 0, 0);
		}
	} else {
		if (!owner->fUpgradeBuildJob.onHold) return;
		if (!(owner->cashReal + owner->spiceReal)) return;
		owner->fUpgradeBuildJob.onHold = false;
		if (side == gSideId) {
			QueueHouseSound(HOUSE_SAMPLES("BUILDUPGRADE"), eQueuedSoundRequireEmptyQueue, 0, 0);
		}
	}
}

// 0x00457490
void ModelUpgradeCancel(u1 side, s4 buildingType)
{
	TSide *owner = GetSide(side);
	if (buildingType != owner->fUpgradeBuildJob.itemType) return;
	if (owner->fUpgradeBuildJob.onHold) {
		u4 cost = GetBuildingCost(owner->fUpgradeBuildJob.itemType, owner->buildingUpgradeLevels[buildingType] + 1, side);
		owner->AddCashDrip(cost * owner->fUpgradeBuildJob.progress / kBuildProgressComplete);
		owner->fUpgradeBuildJob.itemType = -1;
		if (side == gSideId) {
			QueueHouseSound(HOUSE_SAMPLES("CANCELLED"), eQueuedSoundRequireEmptyQueue, 0, 0);
		}
	} else {
		owner->fUpgradeBuildJob.onHold = true;
		if (side == gSideId) {
			QueueHouseSound(HOUSE_SAMPLES("ONHOLD"), eQueuedSoundRequireEmptyQueue, 0, 0);
		}
	}
}

// 0x00457580
void ModelScatter(u1 side, u2 index)
{
	TUnit *unit = GetUnit(side, index);
	if (unit == NULL) return;
	if (unit->state == esRepairing || unit->state == esLeavingBuilding || unit->state == esMovingSimple || unit->state == esClearingTile || unit->state == esUnknownState20 || unit->state == esBeingCarried || unit->state == esInfiltrating) return;
	POINT from;
	from.x = unit->blockFromX;
	from.y = unit->blockFromY;
	POINT next;
	s4 facing;
	for (u4 attempt = 0; attempt < 8; attempt++) {
#line SOURCE_LINE(1758, 1758, 1766) SOURCE_FILE(model.cpp)
		facing = (Random(__FILE__, __LINE__) % 8U) * kFacingGridStep;
#line 903 SOURCE_FILE(model.cpp)
		next = GetNextSquareInDirection(from, facing);
		if (CanUnitUseSquare(next, unit, side, ePathRouteStrictOccupancy)) {
			if (UnitAdjustState(unit, esMoving)) {
				unit->targetX = next.x;
				unit->targetY = next.y;
			}
			return;
		}
	}
	if (TryFindFreeAdjacentSquare(from, unit, side, &next, ePathRouteStrictOccupancy)) {
		if (UnitAdjustState(unit, esMoving)) {
			unit->targetX = next.x;
			unit->targetY = next.y;
		}
	} else if (TryFindFreeAdjacentSquare(from, unit, side, &next, ePathRouteFriendlyOccupancy)) {
		if (UnitAdjustState(unit, esClearingTile)) {
			unit->oldState = esMoving;
			unit->targetX = next.x;
			unit->targetY = next.y;
		}
	}
}

// 0x004576B0
void ModelStopUnit(u1 side, u2 index)
{
	TUnit *unit = GetUnit(side, index);
	if (!unit) return;
	if (unit->state != esRepairing && unit->state != esLeavingBuilding && unit->state != esMovingSimple && unit->state != esClearingTile && unit->state != esUnknownState20 && unit->state != esBeingCarried && unit->state != esInfiltrating) {
		UnitAdjustState(unit, esMoving);
		unit->oldState = kUnitOldStateUnset;
		unit->targetX = unit->blockToX;
		unit->targetY = unit->blockToY;
	}
}

// 0x00457710
void ModelStopBuilding(u1 side, u2 index)
{
	TBuilding *building = GetBuilding(side, index);
	if (building) SetBuildingState(building, eBuildingStateIdle);
}

// 0x00457740
bf CanPlace(u1 type, u1 x, u1 y)
{
	u4 skirt = gBuildingTemplateAttributes[type].skirtMask;
	u4 bit = 1;
	u1 column;
	for (u1 row = 0; row < kBuildingFootprintSide; row++) {
		for (column = 0; column < kBuildingFootprintSide; column++) {
			if (skirt & bit) {
				if (x + column >= gGameMap.width || y + row >= gGameMap.height || (gGameMap.map[gCellRows[y + row] + x + column].flags & CFLAGS_DEPLOYOCCUPIEDMASK)) return false;
			}
			bit *= 2;
		}
	}
	return true;
}

// 0x006B8A60
ch gProcessOrderBuffer[112] = {0};

#define GET_OWNER() \
	owner = GetSide(order->side); \
	if (!owner) DebugFatal("ProcessOrder", "Invalid side %d", order->side)

#define CHECK_INDEX(index) \
	if ((index) >= kMaxUnitsPerSide) DebugFatal("ProcessOrder", "fUnitArray index check failed")

// 0x00457810
void ProcessOrder(TModelOrderData *order)
{
	TObject *object;
	TUnit *unit;
	TBuilding *building;
	TObject *targetObject; /// #BUG All four attack orders can read past the pool with an unchecked targetIndex.
	TUnit *target;
	s4 i;
	s4 x, y;
	TSide *owner;
	switch (order->type) {
		case eModelGameplayOrderMove: {
			GET_OWNER();
			for (i = 0; i < order->indexCount; i++) {
				CHECK_INDEX(order->indices[i]);
				object = &owner->objectArray[order->indices[i]];
				unit = &object->unit;
				if (object->recordKind == eObjectKindUnit && UnitCanMove(unit, 1)) {
					if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorHarvester &&
						(gGameMap.map[gCellRows[order->parameter1E] + order->parameter1C].flags & kMapCellSpiceMask)) {
						if (UnitAdjustState(unit, esHarvestApproach)) {
							unit->oldState = kUnitOldStateUnset;
							unit->targetX = order->parameter1C;
							unit->targetY = order->parameter1E;
							unit->savedTargetX = order->parameter1C;
							unit->savedTargetY = order->parameter1E;
						}
					} else if (UnitAdjustState(unit, esMoving)) {
						unit->oldState = kUnitOldStateUnset;
						unit->targetX = order->parameter1C;
						unit->targetY = order->parameter1E;
					}
				}
			}
			break;
		}
		case eModelGameplayOrderDock: {
			GET_OWNER();
			for (i = 0; i < order->indexCount; i++) {
				CHECK_INDEX(order->indices[i]);
				object = &owner->objectArray[order->indices[i]];
				unit = &object->unit;
				if (object->recordKind == eObjectKindUnit && UnitCanMove(unit, 1)) {
					if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorHarvester && UnitAdjustState(unit, esRefineryApproach)) {
						unit->oldState = kUnitOldStateUnset;
						unit->refineryIndex = order->targetIndex;
					}
				}
			}
			break;
		}
		case eModelGameplayOrderUnitRepair: {
			GET_OWNER();
			for (i = 0; i < order->indexCount; i++) {
				CHECK_INDEX(order->indices[i]);
				object = &owner->objectArray[order->indices[i]];
				unit = &object->unit;
				if (object->recordKind == eObjectKindUnit && UnitCanMove(unit, 0)) {
					if (!gUnitTemplateAttributes[unit->type].isInfantry && UnitAdjustState(unit, esRepairApproach)) {
						unit->oldState = kUnitOldStateUnset;
						unit->repairPadIndex = order->targetIndex;
					}
				}
			}
			break;
		}
		case eModelGameplayOrderAttackUnit: {
			GET_OWNER();
			targetObject = &GetSide(order->targetSide)->objectArray[order->targetIndex];
			target = &targetObject->unit;
			if (targetObject->recordKind == eObjectKindUnit && !(target->flags & (UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED))) {
				for (i = 0; i < order->indexCount; i++) {
					CHECK_INDEX(order->indices[i]);
					object = &owner->objectArray[order->indices[i]];
					unit = &object->unit;
					if (object->recordKind == eObjectKindUnit && UnitCanMove(unit, 1)) {
						if (gUnitTemplateAttributes[unit->type].primaryWeapon != kNoWeapon && (order->side != order->targetSide || order->indices[i] != order->targetIndex) && UnitAdjustState(unit, esAttackingUnit)) {
							unit->oldState = kUnitOldStateUnset;
							unit->enemySide = order->targetSide;
							if (order->targetSide > kMaxSides) DebugFatal("Model.cpp", "EnemySide > kMaxSides");
							unit->enemyIndex = order->targetIndex;
						}
					}
				}
			}
			break;
		}
		case eModelGameplayOrderAttackBuilding: {
			GET_OWNER();
			TSide *targetSide = GetSide(order->targetSide);
			targetObject = &targetSide->objectArray[order->targetIndex];
			if (targetObject->recordKind == eObjectKindBuilding) {
				for (i = 0; i < order->indexCount; i++) {
					CHECK_INDEX(order->indices[i]);
					object = &owner->objectArray[order->indices[i]];
					unit = &object->unit;
					if (object->recordKind == eObjectKindUnit && UnitCanMove(unit, 1)) {
						/// #BUG The two behaviour exclusions cannot both be false, so even unarmed units can try to attack buildings.
						if ((gUnitTemplateAttributes[unit->type].primaryWeapon != kNoWeapon || gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorEngineer || gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorSaboteur) && UnitAdjustState(unit, esAttackingBuilding)) {
							unit->oldState = kUnitOldStateUnset;
							unit->enemySide = order->targetSide;
							if (order->targetSide > kMaxSides) DebugFatal("Model.cpp", "EnemySide > kMaxSides");
							unit->enemyIndex = order->targetIndex;
						}
					}
				}
			}
			break;
		}
		case eModelGameplayOrderAttackTile: {
			GET_OWNER();
			for (i = 0; i < order->indexCount; i++) {
				CHECK_INDEX(order->indices[i]);
				object = &owner->objectArray[order->indices[i]];
				unit = &object->unit;
				if (object->recordKind == eObjectKindUnit && UnitCanMove(unit, 1)) {
					if (gUnitTemplateAttributes[unit->type].primaryWeapon != kNoWeapon && UnitAdjustState(unit, esAttackingTile)) {
						unit->oldState = kUnitOldStateUnset;
						unit->targetX = order->parameter1C;
						unit->targetY = order->parameter1E;
					}
				}
			}
			break;
		}
		case eModelGameplayOrderGuard: {
			GET_OWNER();
			for (i = 0; i < order->indexCount; i++) {
				CHECK_INDEX(order->indices[i]);
				object = &owner->objectArray[order->indices[i]];
				unit = &object->unit;
				if (object->recordKind == eObjectKindUnit && UnitCanMove(unit, 1)) {
					if (gUnitTemplateAttributes[unit->type].primaryWeapon != kNoWeapon && UnitAdjustState(unit, esGuarding)) {
						unit->oldState = kUnitOldStateUnset;
						unit->savedTargetX = unit->blockToX;
						unit->savedTargetY = unit->blockToY;
						unit->enemyIndex = kNoPoolIndex;
					}
				}
			}
			break;
		}
		case eModelGameplayOrderScatter: {
			GET_OWNER();
			for (i = 0; i < order->indexCount; i++) {
				CHECK_INDEX(order->indices[i]);
				object = &owner->objectArray[order->indices[i]];
				unit = &object->unit;
				if (object->recordKind == eObjectKindUnit && UnitCanMove(unit, 1)) ModelScatter(order->side, order->indices[i]);
			}
			break;
		}
		case eModelGameplayOrderRetreat: {
			GET_OWNER();
			bf move;
			for (i = 0; i < order->indexCount; i++) {
				CHECK_INDEX(order->indices[i]);
				object = &owner->objectArray[order->indices[i]];
				unit = &object->unit;
				if (object->recordKind == eObjectKindUnit && UnitCanMove(unit, 1)) {
					if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorHarvester) {
						if (owner->buildingCounts[gTemplateGroupIDs.refinery] > 0) {
							UnitAdjustState(unit, esRefineryApproach);
							move = false;
						} else {
							move = true;
						}
					} else {
						move = true;
					}
					if (move && UnitAdjustState(unit, esMoving)) {
						unit->targetX = order->parameter1C;
						unit->targetY = order->parameter1E;
					}
				}
			}
			break;
		}
		case esUnitAlly: {
			if (order->indexCount != 1) DebugFatal("ProcessOrder", "Invalid esUnitAlly command");
			if (gDiplomacy[order->side][order->indices[0]] == eSideDiplomacyHostile) {
				if (HasOppositionWithoutRelation(order->side, order->indices[0]) && !gAIArray[order->indices[0]].fIsAI) {
					QueueSound(GetSampleID("S_CHATMSG"), eQueuedSoundRequireEmptyQueue, 0, 0);
					if (gIsNetworkGame) {
						sprintf(gProcessOrderBuffer, "%s %s %s", gScorePlayerNames[order->side],
							GetTextString(GetTextID("Ally"), true), gScorePlayerNames[order->indices[0]]);
					} else {
						sprintf(gProcessOrderBuffer, "%s %s %s", gNetPlayerName,
							GetTextString(GetTextID("Ally"), true), GetTextString(GetTextID("UI_Computer"), true));
					}
					QueueMessage(gProcessOrderBuffer, -1);
					gDiplomacy[order->side][order->indices[0]] = eSideDiplomacyFriendly;
					GetSide(order->side)->ResetEnemy(order->indices[0]);
				} else {
					QueueMessage(GetTextString(GetTextID("UnableToAlly"), true), -1);
				}
			} else {
				if (gIsNetworkGame) {
					sprintf(gProcessOrderBuffer, "%s %s %s", gScorePlayerNames[order->side],
						GetTextString(GetTextID("BreakAlly"), true), gScorePlayerNames[order->indices[0]]);
				} else {
					sprintf(gProcessOrderBuffer, "%s %s %s", gNetPlayerName,
						GetTextString(GetTextID("BreakAlly"), true), GetTextString(GetTextID("UI_Computer"), true));
				}
				QueueMessage(gProcessOrderBuffer, -1);
				if (!gDiplomacy[order->indices[0]][order->side]) {
					if (gIsNetworkGame) {
						sprintf(gProcessOrderBuffer, "%s %s %s", gScorePlayerNames[order->indices[0]],
							GetTextString(GetTextID("BreakAlly"), true), gScorePlayerNames[order->side]);
					} else {
						sprintf(gProcessOrderBuffer, "%s %s %s", GetTextString(GetTextID("UI_Computer"), true),
							GetTextString(GetTextID("BreakAlly"), true), gNetPlayerName);
					}
					QueueMessage(gProcessOrderBuffer, -1);
				}
				QueueSound(GetSampleID("S_CHATMSG"), eQueuedSoundRequireEmptyQueue, 0, 0);
				gDiplomacy[order->side][order->indices[0]] = eSideDiplomacyHostile;
				gDiplomacy[order->indices[0]][order->side] = eSideDiplomacyHostile;
			}
			break;
		}
		case eModelGameplayOrderStopUnit: {
			GET_OWNER();
			for (i = 0; i < order->indexCount; i++) {
				CHECK_INDEX(order->indices[i]);
				object = &owner->objectArray[order->indices[i]];
				unit = &object->unit;
				if (object->recordKind == eObjectKindUnit && UnitCanMove(unit, 1)) ModelStopUnit(order->side, order->indices[i]);
			}
			break;
		}
		case eModelGameplayOrderStopBuilding: {
			GET_OWNER();
			for (i = 0; i < order->indexCount; i++) {
				CHECK_INDEX(order->indices[i]);
				object = &owner->objectArray[order->indices[i]];
				if (object->recordKind == eObjectKindBuilding) ModelStopBuilding(order->side, order->indices[i]);
			}
			break;
		}
		case eModelGameplayOrderBuildingAttackUnit: {
			GET_OWNER();
			targetObject = &GetSide(order->targetSide)->objectArray[order->targetIndex];
			target = &targetObject->unit;
			if (targetObject->recordKind == eObjectKindUnit && !(target->flags & (UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED))) {
				for (i = 0; i < order->indexCount; i++) {
					CHECK_INDEX(order->indices[i]);
					object = &owner->objectArray[order->indices[i]];
					building = &object->building;
					if (object->recordKind == eObjectKindBuilding && gBuildingTemplateAttributes[building->type].barrelArtIndex != -1 &&
						(order->side != order->targetSide || order->indices[i] != order->targetIndex) && SetBuildingState(building, eBuildingStateAttackUnit)) {
						building->enemySide = order->targetSide;
						building->enemyIndex = order->targetIndex;
					}
				}
			}
			break;
		}
		case eModelGameplayOrderBuildingAttackBuilding: {
			GET_OWNER();
			TSide *targetSide = GetSide(order->targetSide);
			targetObject = &targetSide->objectArray[order->targetIndex];
			if (targetObject->recordKind == eObjectKindBuilding) {
				for (i = 0; i < order->indexCount; i++) {
					CHECK_INDEX(order->indices[i]);
					object = &owner->objectArray[order->indices[i]];
					building = &object->building;
					if (object->recordKind == eObjectKindBuilding && gBuildingTemplateAttributes[building->type].barrelArtIndex != -1 &&
						(order->side != order->targetSide || order->indices[i] != order->targetIndex) && SetBuildingState(building, eBuildingStateAttackBuilding)) {
						building->enemySide = order->targetSide;
						building->enemyIndex = order->targetIndex;
					}
				}
			}
			break;
		}
		case eModelGameplayOrderPrimary: {
			if (GetSide(order->side)->objectArray[order->indices[0]].recordKind == eObjectKindBuilding) BuildingSetPrimary(order->side, order->indices[0]);
			break;
		}
		case eModelGameplayOrderBuildingPick:
			ModelBuildBuildingPick(order->side, order->indices[0]);
			break;
		case eModelGameplayOrderBuildingCancel:
			ModelBuildBuildingCancel(order->side, order->indices[0]);
			break;
		case eModelGameplayOrderBuildingPlace: {
			owner = GetSide(order->side);
			owner->fBuildingBuildJob.specialOrderPending = false;
			if (gBuildingTemplateAttributes[order->indices[0]].behavior == eBuildingBehaviorConcrete) {
				owner->fBuildingBuildJob.itemType = -1;
				AddConcrete(order->side, order->indices[0], order->state,
					order->parameter1A, false, gBuildingTemplateAttributes[order->indices[0]].occupancyMask);
				if (order->side == gSideId) {
					PlaySoundAt(GetSampleID("S_BUILDCONC"), order->state, order->parameter1A);
				}
			} else if (CanPlace(order->indices[0], order->state, order->parameter1A)) {
				owner->fBuildingBuildJob.itemType = -1;
				ModelAddBuilding(order->side, order->indices[0], order->state,
					order->parameter1A, false, false, false);
				if (order->side == gSideId) {
					PlaySoundAt(GetSampleID("S_BUILDUP"), order->state, order->parameter1A);
				}
			}
			break;
		}
		case eModelGameplayOrderUnitPick:
			ModelUnitPick(order->side, order->indices[0]);
			break;
		case eModelGameplayOrderUnitCancel:
			ModelUnitCancel(order->side, order->indices[0]);
			break;
		case eModelGameplayOrderBuildingRepair:
			ModelBuildingRepair(order->side, order->indices[0]);
			break;
		case eModelGameplayOrderBuildingSell:
			ModelBuildingSell(order->side, order->indices[0]);
			break;
		case eModelGameplayOrderStarportPick:
			ModelStarportPick(order->side, order->indices[0]);
			break;
		case eModelGameplayOrderStarportUnpick:
			ModelStarportUnpick(order->side, order->indices[0]);
			break;
		case eModelGameplayOrderStarportPurchase:
			ModelStarportPurchase(order->side);
			break;
		case eModelGameplayOrderStarportCancel:
			ModelStarportCancel(order->side);
			break;
		case eModelGameplayOrderUpgradePick:
			ModelUpgradePick(order->side, order->indices[0]);
			break;
		case eModelGameplayOrderUpgradeCancel:
			ModelUpgradeCancel(order->side, order->indices[0]);
			break;
		case eModelGameplayOrderDeploy: {
			GET_OWNER();
			CHECK_INDEX(order->indices[0]);
			object = &owner->objectArray[order->indices[0]];
			unit = &object->unit;
			if (object->recordKind == eObjectKindUnit && UnitCanMove(unit, 1)) {
				u1 behavior = gUnitTemplateAttributes[unit->type].behavior;
				if (behavior == eUnitBehaviorMCV) {
					if (UnitAdjustState(unit, esDeploying)) unit->oldState = kUnitOldStateUnset;
				} else if (behavior == eUnitBehaviorDevastator) {
					if (UnitAdjustState(unit, esDevastatorCountdown)) {
						unit->behaviorData = gMissionVariables.devastatorExplodeDelay;
						unit->oldState = kUnitOldStateUnset;
					}
				} else if (behavior == eUnitBehaviorThumper) {
					if (UnitAdjustState(unit, esThumping)) unit->oldState = kUnitOldStateUnset;
				} else if (behavior == eUnitBehaviorSaboteur && !(unit->flags & UFLAGS_CANCONCEAL)) {
					unit->flags |= UFLAGS_CANCONCEAL;
					PlaySoundAt(GetSampleID("S_STEALTHUP"), unit->blockToX, unit->blockToY);
				}
			}
			break;
		}
		case eModelGameplayOrderSuper: {
			GET_OWNER();
#if DUNE_PATCH > 102
			bf ready = false;
#endif
			u1 i;
			for (i = 0; i < MAX_BUILDABLE_UNITS; i++) {
#if DUNE_PATCH <= 102
				if (owner->fUnitBuildJobs[i].itemType >= 0 && gUnitTemplateAttributes[owner->fUnitBuildJobs[i].itemType].behavior == order->indices[0]) {
#else
				if (owner->fUnitBuildJobs[i].itemType >= 0 && gUnitTemplateAttributes[owner->fUnitBuildJobs[i].itemType].behavior == order->indices[0] && owner->fUnitBuildJobs[i].progress == kBuildProgressComplete) {
#endif
					owner->fUnitBuildJobs[i].itemType = -1;
					owner->fUnitBuildJobs[i].specialOrderPending = false;
#if DUNE_PATCH > 102
					ready = true;
#endif
				}
			}
#if DUNE_PATCH > 102
			if (!ready) break;
#endif
			if (order->indices[0] == eUnitBehaviorDeathHand) {
#line SOURCE_LINE(2669, 2677, 2685) SOURCE_FILE(model.cpp)
				s4 x = order->parameter1C + gMissionVariables.deathHandAccuracy - Random(__FILE__, __LINE__) % (2 * gMissionVariables.deathHandAccuracy);
				s4 y = order->parameter1E + gMissionVariables.deathHandAccuracy - Random(__FILE__, __LINE__) % (2 * gMissionVariables.deathHandAccuracy);
#line 1360 SOURCE_FILE(model.cpp)
				if (x < 0) x = 0;
				if (x > gGameMap.width - 1) x = gGameMap.width - 1;
				if (y < 0) y = 0;
				if (y > gGameMap.height - 1) y = gGameMap.height - 1;
				LaunchDeathHand(order->side, x, y);
			} else if (order->indices[0] == eUnitBehaviorOrnithopter) {
				owner->GetBattleFieldPos(&x, &y, false);
				MakeOrnithopter(order->side, (u2)(x / kMapTilePixels), (u2)(y / kMapTilePixels),
					order->parameter1C, order->parameter1E);
			} else if (order->indices[0] == eUnitBehaviorSaboteur) {
				u1 entryX, entryY, exitX, exitY;
				if (FindUnitArrivalBuilding(gTemplateGroupIDs.saboteur, order->side, &entryX, &entryY, &exitX, &exitY, true)) {
					ModelAddUnit(order->side, gTemplateGroupIDs.saboteur, entryX, entryY, exitX, exitY, 0, 0);
				}
			} else if (order->indices[0] == eUnitBehaviorFremen) {
				u1 entryX, entryY, exitX, exitY;
				if (FindUnitArrivalBuilding(gTemplateGroupIDs.fremen, order->side, &entryX, &entryY, &exitX, &exitY, true)) {
					for (i = 0; i < gMissionVariables.numberOfFremen; i++) {
						ModelAddUnit(order->side, gTemplateGroupIDs.fremen, entryX, entryY, exitX, exitY, 0, 0);
					}
				}
			}
			break;
		}
		case eModelGameplayOrderSurrender: {
			TSide *owner = GetSide(order->side);
#if DUNE_PATCH <= 102
			if (owner) {
				owner->BlowupAllSurrender();
				gOrderQueue[order->side].playerActive = false;
			}
#else
			if (owner) owner->BlowupAllSurrender();
#endif
			RecordPlayerDefeat(order->side);
#if DUNE_PATCH <= 102
			if (gGameType == GameTypeInternet && gTournamentGame && gGameEndState == eMainGameEndUnset) {
#else
			if (gGameType == GameTypeInternet && gGameEndState == eMainGameEndUnset) {
#endif
				gGameEndState = eMainGameEndOpponentSurrender;
				gGameEndTime = GetTickCount();
			}
			break;
		}
		case eModelGameplayOrderTakeover: {
			TSide *owner = GetSide(order->side);
#if DUNE_PATCH <= 102
			if (owner) {
				owner->LetAITakeOver();
				gOrderQueue[order->side].playerActive = false;
			}
			if (gGameType == GameTypeInternet && gTournamentGame) {
#else
			if (owner) owner->LetAITakeOver();
			if (gGameType == GameTypeInternet) {
#endif
				gGameEndState = eMainGameEndOpponentSurrender;
				gGameEndTime = GetTickCount();
			}
			break;
		}
#if DUNE_PATCH > 102
		case eModelGameplayOrderDrawOffer:
			if (order->state) {
				if (order->side == gSideId) {
					gLocalDrawOffered = true;
					gRemoteDrawOffered = false;
				} else {
					gLocalDrawOffered = false;
					gRemoteDrawOffered = true;
				}
			} else {
				gLocalDrawOffered = false;
				gRemoteDrawOffered = false;
			}
			break;
		case eModelGameplayOrderDrawAccept:
			if (order->side == gSideId) gLocalDrawOffered = true;
			else if (gLocalDrawOffered) gRemoteDrawOffered = true;
			break;
#endif
		default:
			DebugFatal("ProcessOrder", "Invalid Order Type");
			break;
	}
}

// 0x00458E90
void ModelUpdates(void)
{
	u1 side;
	TObject *object;
	TObject *next;
	for (side = 0; side < gSidesToProcess; side++) {
		TSide *owner = GetSide(side);
		TUnit *unit;
		object = owner->unitHead;
		while (object) {
			next = object->next;
			unit = &object->unit;
			if (object->recordKind != eObjectKindUnit) DebugFatal("Model.cpp", "Unit doesn't know it's a unit!");
			if (object->index == kNoPoolIndex) DebugFatal("Model.cpp", "Index is illegal!");
			if (!UpdateUnit(unit, side, object->index)) {
				if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorHarvester) owner->harvesterCount--;
				else if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorCarryall && !(unit->flags & UFLAGS_TEMPORARYAIRCRAFT)) owner->fCarryallCount--;
				if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorCarryall) owner->queueMinimumCount--;
				unit->state = esInactive;
				owner->currentUnits[unit->type]--;
				owner->RemoveThingFromLists(object);
			}
			object = next;
		}
		TBuilding *building;
		object = owner->buildingHead;
		while (object) {
			next = object->next;
			building = &object->building;
			if (object->recordKind != eObjectKindBuilding) {
				DebugFatal("Model.cpp", "Building doesn't think it's a building!");
				if (object->recordKind != eObjectKindBuilding) DebugFatal("MODEL.CPP", "Building is not a building");
			}
			if (!UpdateBuilding(building, side, object->index)) {
				if (building->flags & BFLAGS_REFUNDONREMOVAL) {
					if (gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorRefinery) {
						u4 cost = GetBuildingCost(building->type, 0, owner->sideId);
						u4 harvesterCost = GetUnitCost(gTemplateGroupIDs.harvester, owner->sideId);
						owner->AddCashDrip((cost - harvesterCost) / 2);
					} else {
						u4 cost = GetBuildingCost(building->type, 0, owner->sideId);
						owner->AddCashDrip(cost / 2);
					}
				}
				owner->RemoveThingFromLists(object);
				owner->RecalcBuildings();
			}
			object = next;
		}
		TBullet *bullet;
		object = owner->bulletHead;
		while (object) {
			next = object->next;
			bullet = &object->bullet;
			if (object->recordKind != eObjectKindBullet) DebugFatal("Model.cpp", "Bullet doesn't think it's a bullet!");
			if (!UpdateBullet(bullet, side)) owner->RemoveThingFromLists(object);
			object = next;
		}
		TExplosion *explosion;
		object = owner->explosionHead;
		while (object) {
			next = object->next;
			explosion = &object->explosion;
			if (object->recordKind != eObjectKindExplosion) DebugFatal("Model.cpp", "Explosion doesn't think it's an explosion!");
			if (!UpdateExplosion(explosion, side)) owner->RemoveThingFromLists(object);
			object = next;
		}
	}
	if (!gModelDebugChecksum) return;
	for (side = 0; side < gSidesToProcess; side++) {
		ch buffer[200];
		bf selected;
		u1 colourFlashCountdown;
		u1 *bytes;
		s4 units = 0;
		for (object = GetSide(side)->unitHead; object; object = object->next) {
			TUnit *unit = &object->unit;
			selected = unit->selectedGroup;
			u1 group = unit->aiGroup;
			colourFlashCountdown = unit->colourFlashCountdown;
			unit->selectedGroup = false;
			unit->colourFlashCountdown = 0;
			unit->aiGroup = 0;
			bytes = (u1 *)unit;
			for (s4 i = 0; i < sizeof(TUnit); i++) units += *bytes++;
			unit->selectedGroup = selected;
			unit->aiGroup = group;
			unit->colourFlashCountdown = colourFlashCountdown;
		}
		s4 buildings = 0;
		for (object = GetSide(side)->buildingHead; object; object = object->next) {
			selected = object->building.selected;
			colourFlashCountdown = object->building.colourFlashCountdown;
			object->building.selected = false;
			object->building.colourFlashCountdown = 0;
			bytes = (u1 *)&object->building;
			for (s4 i = 0; i < sizeof(TBuilding); i++) buildings += *bytes++;
			object->building.selected = selected;
			object->building.colourFlashCountdown = colourFlashCountdown;
		}
		s4 bullets = 0;
		s4 i;
		for (object = GetSide(side)->bulletHead; object; object = object->next) {
			bytes = (u1 *)&object->bullet;
			for (i = 0; i < sizeof(TBullet); i++) bullets += *bytes++;
		}
		s4 explosions = 0;
		for (object = GetSide(side)->explosionHead; object; object = object->next) {
			bytes = (u1 *)&object->explosion;
			for (i = 0; i < sizeof(TExplosion); i++) bullets += *bytes++;
		}
		sprintf(buffer, "%06d: S:%01d U:%06d B:%06d E:%06d BUL:%06d OVERALL:%07d\n",
			gGameTicks, side, units, buildings, explosions, bullets, units + buildings + explosions + bullets);
		DebugLog(buffer, 0);
	}
	for (side = 0; side < gSidesToProcess; side++) {
		ch buffer[400];
		for (object = GetSide(side)->unitHead; object; object = object->next) {
			TUnit *unit = &object->unit;
			sprintf(buffer, "Unit %d: S:%d h:%d f:%08x EI:%d S:%d OS:%d T:%d\n",
				object->index, unit->speed, unit->health, unit->flags, unit->enemyIndex, unit->state, unit->oldState, unit->type);
			DebugLog(buffer, 0);
			sprintf(buffer, "TS:%d TTS:%d RR:%d CAF:%d CAT:%d L:%d CAD:%d\n", unit->turnCountdown, unit->barrelTurnCountdown,
				unit->firingCountdown, unit->animationFrame, (u1)unit->infantryAnimation, unit->infantryAnimationBank, unit->stateDelay);
			DebugLog(buffer, 0);
			sprintf(buffer, "ES:%d S:%d S:%d LA:%d LF:%d LM:%d OS:%d DT:%d\n", unit->enemySide, unit->smokeCountdown,
				unit->behaviorData, unit->activityAge, unit->firingAge, unit->blockFromAge, unit->oldSide, unit->deliveryOrDeviationData);
			DebugLog(buffer, 0);
			sprintf(buffer, "ED:%d AS:%d AI:%d S:%d  RI:%d RPI:%d\n", unit->destructionCountdown, unit->damageSourceSide,
				unit->damageSourceIndex, unit->concealmentCountdown, unit->refineryIndex, unit->repairPadIndex);
			DebugLog(buffer, 0);
			sprintf(buffer, "RM:%d RTS:%d RRD:%d RB:%d\n", unit->routeMode, unit->routeLength, unit->routeDelay, unit->routeBlocked);
			DebugLog(buffer, 0);
		}
	}
}

// 0x00459450
void GenerateUnitMoveOrder(u1 side, u1 x, u1 y)
{
	TModelOrderData order;
	if (x >= gGameMap.width) DebugFatal("GenerateUnitMoveOrder", "Invalid targetX");
	if (y >= gGameMap.height) DebugFatal("GenerateUnitMoveOrder", "Invalid targetY");
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderMove;
	order.side = side;
	order.parameter1C = x;
	order.parameter1E = y;
	TObject *unitObject = GetSide(side)->unitHead;
	s2 count = 0;
	TUnit *unit;
	while (unitObject) {
		unit = &unitObject->unit;
		if (count >= kMaxOrderIndices) break;
		if (unit->selectedGroup && unit->state != esDestroyed) order.indices[count++] = unitObject->index;
		unitObject = unitObject->next;
	}
	if (count) {
		order.indexCount = count;
		SubmitModelOrder(&order);
	}
}

// 0x00459540
void GenerateUnitDockOrder(u1 side, u2 buildingIndex)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderDock;
	order.side = side;
	order.targetSide = side;
	order.targetIndex = buildingIndex;
	TObject *unitObject = GetSide(side)->unitHead;
	s2 count = 0;
	TUnit *unit;
	while (unitObject) {
		unit = &unitObject->unit;
		if (count >= kMaxOrderIndices) break;
		if (unit->selectedGroup && unit->state != esDestroyed) order.indices[count++] = unitObject->index;
		unitObject = unitObject->next;
	}
	order.indexCount = count;
	if (count) SubmitModelOrder(&order);
}

// 0x004595E0
void GenerateUnitRepairOrder(u1 side, u2 buildingIndex)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderUnitRepair;
	order.side = side;
	order.targetSide = side;
	order.targetIndex = buildingIndex;
	TObject *unitObject = GetSide(side)->unitHead;
	s2 count = 0;
	TUnit *unit;
	while (unitObject) {
		unit = &unitObject->unit;
		if (count >= kMaxOrderIndices) break;
		if (unit->selectedGroup && unit->state != esDestroyed && !gUnitTemplateAttributes[unit->type].isInfantry) {
			order.indices[count++] = unitObject->index;
		}
		unitObject = unitObject->next;
	}
	order.indexCount = count;
	if (count) SubmitModelOrder(&order);
}

/// #BUG Unassigned packet bytes are sent uninitialized.
// 0x00459690
void GenerateUnitRepairDefaultOrder(u1 side, u2 unitIndex)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderUnitRepair;
	order.side = side;
	order.targetSide = side;
	order.targetIndex = kNoPoolIndex;
	order.indices[0] = unitIndex;
	order.indexCount = 1;
	SubmitModelOrder(&order);
}

// 0x004596F0
void GenerateUnitAttackUnitOrder(u1 side, u1 targetSide, u2 targetIndex)
{
	TSide *targetOwner = GetSide(targetSide);
	/// #BUG The target kind is read without checking that the index is inside the pool.
	TObject *targetObject = &targetOwner->objectArray[targetIndex];
	if (targetObject->recordKind != eObjectKindUnit) DebugFatal("GenerateUnitAttackUnitOrder", "Enemy is not a valid unit");
	if (targetObject->unit.flags & (UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) DebugFatal("GenerateUnitAttackUnitOrder", "Enemy is not a valid target unit");
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderAttackUnit;
	order.side = side;
	order.targetSide = targetSide;
	order.targetIndex = targetIndex;
	TObject *unitObject = GetSide(side)->unitHead;
	s2 count = 0;
	TUnit *unit;
	while (unitObject) {
		unit = &unitObject->unit;
		if (count >= kMaxOrderIndices) break;
		if (unit->selectedGroup && unit->state != esDestroyed && gUnitTemplateAttributes[unit->type].primaryWeapon != kNoWeapon) {
			order.indices[count++] = unitObject->index;
		}
		unitObject = unitObject->next;
	}
	order.indexCount = count;
	if (count) SubmitModelOrder(&order);
}

// 0x00459800
void GenerateUnitAttackBuildingOrder(u1 side, u1 targetSide, u2 targetIndex)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderAttackBuilding;
	order.side = side;
	order.targetSide = targetSide;
	order.targetIndex = targetIndex;
	TSide *owner = GetSide(side);
	s2 count = 0;
	TUnit *unit;
	u1 behavior;
	for (TObject *unitObject = owner->unitHead; unitObject; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (count >= kMaxOrderIndices) break;
		if (unit->selectedGroup && unit->state != esDestroyed) {
			behavior = gUnitTemplateAttributes[unit->type].behavior;
			if (behavior != eUnitBehaviorHarvester && behavior != eUnitBehaviorMCV && behavior != eUnitBehaviorThumper && (side != targetSide || (behavior != eUnitBehaviorEngineer && behavior != eUnitBehaviorSaboteur))) {
				order.indices[count++] = unitObject->index;
			}
		}
	}
	order.indexCount = count;
	if (count) SubmitModelOrder(&order);
}

// 0x004598D0
void GenerateUnitAttackTileOrder(u1 side, u2 x, u2 y)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderAttackTile;
	order.side = side;
	order.parameter1C = x;
	order.parameter1E = y;
	TObject *unitObject = GetSide(side)->unitHead;
	s2 count = 0;
	TUnit *unit;
	while (unitObject) {
		unit = &unitObject->unit;
		if (count >= kMaxOrderIndices) break;
		if (unit->selectedGroup && unit->state != esDestroyed && gUnitTemplateAttributes[unit->type].primaryWeapon != kNoWeapon) {
			order.indices[count++] = unitObject->index;
		}
		unitObject = unitObject->next;
	}
	order.indexCount = count;
	if (count) SubmitModelOrder(&order);
}

// 0x00459980
void GenerateUnitGuardOrder(u1 side)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderGuard;
	order.side = side;
	TObject *unitObject = GetSide(side)->unitHead;
	s2 count = 0;
	TUnit *unit;
	while (unitObject) {
		unit = &unitObject->unit;
		if (count >= kMaxOrderIndices) break;
		if (unit->selectedGroup && unit->state != esDestroyed && gUnitTemplateAttributes[unit->type].primaryWeapon != kNoWeapon) {
			order.indices[count++] = unitObject->index;
		}
		unitObject = unitObject->next;
	}
	order.indexCount = count;
	if (count) SubmitModelOrder(&order);
}

// 0x00459A20
void GenerateUnitScatterOrder(u1 side)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderScatter;
	order.side = side;
	TObject *unitObject = GetSide(side)->unitHead;
	s2 count = 0;
	TUnit *unit;
	while (unitObject) {
		unit = &unitObject->unit;
		if (count >= kMaxOrderIndices) break;
		if (unit->selectedGroup && unit->state != esDestroyed) {
			order.indices[count++] = unitObject->index;
		}
		unitObject = unitObject->next;
	}
	order.indexCount = count;
	if (count) SubmitModelOrder(&order);
}

/// #BUG Unassigned packet bytes are sent uninitialized.
// 0x00459AB0
void GenerateUnitRetreatOrder(u1 side, u1 x, u1 y)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderRetreat;
	order.side = side;
	order.parameter1C = x;
	order.parameter1E = y;
	TObject *unitObject = GetSide(side)->unitHead;
	s2 count = 0;
	TUnit *unit;
	while (unitObject) {
		unit = &unitObject->unit;
		if (count >= kMaxOrderIndices) break;
		if (unit->selectedGroup && unit->state != esDestroyed) order.indices[count++] = unitObject->index;
		unitObject = unitObject->next;
	}
	if (count) {
		order.indexCount = count;
		SubmitModelOrder(&order);
	}
}

// 0x00459B50
void GenerateAllianceOrder(u1 side)
{
	if (gLose) return;
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = esUnitAlly;
	order.side = side;
	for (u4 other = 0; other < gSidesToProcess; other++) {
		if (other == side) continue;
		TSide *owner = GetSide(other);
		TUnit *unit;
		TObject *object;
		for (object = owner->unitHead; object; object = object->next) {
			unit = &object->unit;
			if (unit->selectedGroup && unit->state != esDestroyed) {
				order.indices[0] = other;
				order.indexCount = 1;
				SubmitModelOrder(&order);
				return;
			}
		}
		TBuilding *building;
		for (object = owner->buildingHead; object; object = object->next) {
			building = &object->building;
			if (building->selected && building->state != eBuildingStateDestroyed) {
				order.indices[0] = other;
				order.indexCount = 1;
				SubmitModelOrder(&order);
				return;
			}
		}
	}
}

// 0x00459C40
void GenerateStopOrders(u1 side)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderStopUnit;
	order.side = side;
	TSide *owner = GetSide(side);
	s2 count = 0;
	for (TObject *unitObject = owner->unitHead; unitObject; unitObject = unitObject->next) {
		if (count >= kMaxOrderIndices) break;
		if (unitObject->unit.selectedGroup && unitObject->unit.state != esDestroyed) order.indices[count++] = unitObject->index;
	}
	order.indexCount = count;
	if (count) SubmitModelOrder(&order);
	order.type = eModelGameplayOrderStopBuilding;
	for (TObject *buildingObject = owner->buildingHead; buildingObject; buildingObject = buildingObject->next) {
		if (count >= kMaxOrderIndices) break;
		if (buildingObject->building.selected && buildingObject->building.state != eBuildingStateDestroyed) order.indices[count++] = buildingObject->index;
	}
	order.indexCount = count;
	if (count) SubmitModelOrder(&order);
}

// 0x00459D20
void GenerateBuildingAttackUnitOrder(u1 side, u1 targetSide, u2 targetIndex)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderBuildingAttackUnit;
	order.side = side;
	order.targetSide = targetSide;
	order.targetIndex = targetIndex;
	TObject *buildingObject = GetSide(side)->buildingHead;
	s2 count = 0;
	TBuilding *building;
	while (buildingObject) {
		building = &buildingObject->building;
		if (count >= kMaxOrderIndices) break;
		if (building->selected && building->state != eBuildingStateDestroyed && gBuildingTemplateAttributes[building->type].barrelArtIndex != -1) {
			order.indices[count++] = buildingObject->index;
		}
		buildingObject = buildingObject->next;
	}
	order.indexCount = count;
	if (count) SubmitModelOrder(&order);
}

// 0x00459DE0
void GenerateBuildingAttackBuildingOrder(u1 side, u1 targetSide, u2 targetIndex)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderBuildingAttackBuilding;
	order.side = side;
	order.targetSide = targetSide;
	order.targetIndex = targetIndex;
	TObject *buildingObject = GetSide(side)->buildingHead;
	s2 count = 0;
	TBuilding *building;
	while (buildingObject) {
		building = &buildingObject->building;
		if (count >= kMaxOrderIndices) break;
		if (building->selected && building->state != eBuildingStateDestroyed && gBuildingTemplateAttributes[building->type].barrelArtIndex != -1) {
			order.indices[count++] = buildingObject->index;
		}
		buildingObject = buildingObject->next;
	}
	order.indexCount = count;
	if (count) SubmitModelOrder(&order);
}

// 0x00459EA0
void GenerateSetPrimaryOrder(u1 side)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderPrimary;
	order.side = side;
	TObject *buildingObject = GetSide(side)->buildingHead;
	s2 count = 0;
	TBuilding *building;
	while (buildingObject) {
		building = &buildingObject->building;
		if (count >= kMaxOrderIndices) break;
		if (building->selected && building->state != eBuildingStateDestroyed) order.indices[count++] = buildingObject->index;
		buildingObject = buildingObject->next;
	}
	order.indexCount = count;
	if (count) SubmitModelOrder(&order);
}

// 0x00459F30
void GenerateBuildBuildingPickOrder(u1 side, u1 type)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderBuildingPick;
	order.indexCount = 1;
	order.indices[0] = type;
	order.side = side;
	SubmitModelOrder(&order);
}

// 0x00459F80
void GenerateBuildBuildingCancelOrder(u1 side, u1 type)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderBuildingCancel;
	order.indexCount = 1;
	order.indices[0] = type;
	order.side = side;
	SubmitModelOrder(&order);
}

/// #BUG Unassigned packet bytes are sent uninitialized.
// 0x00459FD0
void GenerateBuildPlaceBuildingOrder(u1 side, u1 buildingType, u1 x, u1 y)
{
	TModelOrderData order;
	if ((u2)GetSide(side)->fBuildingBuildJob.itemType != buildingType) {
		DebugFatal("GenerateBuildPlaceBuildingOrder", "Invalid buildingType %s, since fBuildingBeingBuilt is %s",
			gBuildingResourceNames[buildingType], gBuildingResourceNames[GetSide(side)->fBuildingBuildJob.itemType]);
	}
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderBuildingPlace;
	order.state = x;
	order.parameter1A = y;
	order.indexCount = 1;
	order.indices[0] = buildingType;
	order.side = side;
	SubmitModelOrder(&order);
}

// 0x0045A0B0
void GenerateBuildUnitPickOrder(u1 side, u1 type)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderUnitPick;
	order.indexCount = 1;
	order.indices[0] = type;
	order.side = side;
	SubmitModelOrder(&order);
}

// 0x0045A100
void GenerateBuildUnitCancelOrder(u1 side, u1 type)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderUnitCancel;
	order.indexCount = 1;
	order.indices[0] = type;
	order.side = side;
	SubmitModelOrder(&order);
}

// 0x0045A150
void GenerateBuildingRepairOrder(u1 side, u2 index)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderBuildingRepair;
	order.indexCount = 1;
	order.indices[0] = index;
	order.side = side;
	SubmitModelOrder(&order);
}

// 0x0045A1A0
void GenerateBuildingSellOrder(u1 side, u2 index)
{
	TModelOrderData order;
	if (gLose && side == gSideId) return;
	order.timing = gGameTicks;
	order.side = side;
	order.type = eModelGameplayOrderBuildingSell;
	order.indexCount = 1;
	order.indices[0] = index;
	SubmitModelOrder(&order);
}

// 0x0045A200
void GenerateStarportPickOrder(u1 side, u1 unitType)
{
	TModelOrderData order;
#if DUNE_PATCH > 102
	TSide *owner = GetSide(side);
	if (owner->fStarportPurchasePending) return;
#endif
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderStarportPick;
	order.side = side;
	order.indexCount = 1;
	order.indices[0] = unitType;
	SubmitModelOrder(&order);
}

// 0x0045A260
void GenerateStarportUnpickOrder(u1 side, u1 unitType)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderStarportUnpick;
	order.side = side;
	order.indexCount = 1;
	order.indices[0] = unitType;
	SubmitModelOrder(&order);
}

// 0x0045A2B0
void GenerateStarportPurchaseOrder(u1 side)
{
	TModelOrderData order;
	TSide *owner = GetSide(side);
	if (owner->fStarportPurchasePending) return;
	owner->fStarportPurchasePending = true;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderStarportPurchase;
	order.side = side;
	order.indexCount = 0;
	SubmitModelOrder(&order);
}

// 0x0045A310
void GenerateStarportCancelOrder(u1 side)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderStarportCancel;
	order.side = side;
	order.indexCount = 0;
	SubmitModelOrder(&order);
}

// 0x0045A350
void GenerateUpgradePickOrder(u1 side, u1 type)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderUpgradePick;
	order.side = side;
	order.indexCount = 1;
	order.indices[0] = type;
	SubmitModelOrder(&order);
}

// 0x0045A3A0
void GenerateUpgradeCancelOrder(u1 side, u1 buildingType)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderUpgradeCancel;
	order.side = side;
	order.indexCount = 1;
	order.indices[0] = buildingType;
	SubmitModelOrder(&order);
}

// 0x0045A3F0
void GenerateUnitDeployOrder(u1 side, u2 unitIndex)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderDeploy;
	order.indexCount = 1;
	order.indices[0] = unitIndex;
	order.side = side;
	SubmitModelOrder(&order);
}

// 0x0045A440
void GenerateSuperWeaponOrder(u1 side, u1 behavior, u1 targetTileX, u1 targetTileY)
{
	TModelOrderData order;
	order.timing = gGameTicks;
	order.type = eModelGameplayOrderSuper;
	order.parameter1C = targetTileX;
	order.parameter1E = targetTileY;
	order.indexCount = 1;
	order.indices[0] = behavior;
	order.side = side;
	SubmitModelOrder(&order);
}
