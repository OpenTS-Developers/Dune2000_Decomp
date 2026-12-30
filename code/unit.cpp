/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#line 11 "C:\\MsDev\\Projects\\July2000\\code\\unit.cpp"
#include "unit.h"

#include "world.h"
#include "coordinates.h"
#include "ai.h"
#include "display.h"
#include "error.h"
#include "image.h"
#include "main.h"
#include "map.h"
#include "mission.h"
#include "model.h"
#include "particle.h"
#include "pathfind.h"
#include "moviecode/ddstuff.h"
#include "setup.h"
#include "side.h"
#include "sound.h"
#include "winmain.h"
#include "uimanager.h"
#include "uiobject.h"
#include "graphlib.h"

#include <malloc.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define kTargetScanPeriod 8
#define kScatterPixelsPerTile 4
#define kSaboteurConcealmentDrain 4
#define kSaboteurConcealmentLimit 160
#define kCarrierLandingSearchRadius 8
#define kThumperCycleLimit 60
#define kDebrisPerOccupiedCell 2
#define kDebrisVelocityStep 8192
#define kDamagePerCraterStep 40
#define kConcreteSpeedFactor 1.1
#define kColourFlashInitialCountdown 7

enum eMapEntryFacing {
	eMapEntryFacingFromBottom = 0,
	eMapEntryFacingFromLeft = 8,
	eMapEntryFacingFromTop = 16,
	eMapEntryFacingFromRight = 24
};

enum eDeathHandFlag { UFLAGS_DEATHHANDIMPACTTRIGGERED = 0x00008000 };

// 0x004D7020
extern const float kUnitThirdHealthSpeedFactor = 0.85f;
// 0x004D7024
extern const float kUnitHalfHealthSpeedFactor = 0.66f;
// 0x004D7028
const TCellSpotLocation gCellSpotLocations[kCellSpotCount] = {
	{16, 21}, {23, 14}, {23, 26}, {7, 26}, {7, 14}
};

// 0x004E9520
u2 gHarvestedSandTiles[8] = { 48, 49, 50, 51, 68, 69, 70, 71 };

// 0x004E9530
TInfantryAnimationFrames gInfantryAnimationFrames[16] = {
	{0, 0}, {1, 6}, {7, 11}, {12, 12}, {13, 13}, {14, 16}, {17, 21}, {12, 12},
	{7, 11}, {22, 33}, {22, 29}, {22, 29}, {22, 29}, {22, 29}, {22, 29}, {22, 29}
};

// 0x00493590
void DebugPathQueue(TUnit *unit, POINT *pathPoints, ch pathStatus)
{
	if (unit->selectedGroup) {
		gDebugPathPointCount = unit->routeLength;
		memcpy(gDebugPathPoints, pathPoints, gDebugPathPointCount * sizeof(POINT));
		gDebugPathObstacleStartCount = gPathObstacleStartCount;
		memcpy(gDebugPathObstacleStarts, gPathObstacleStarts, gDebugPathObstacleStartCount * sizeof(POINT));
		gDebugPathObstacleEndCount = gPathObstacleEndCount;
		memcpy(gDebugPathObstacleEnds, gPathObstacleEnds, gDebugPathObstacleEndCount * sizeof(POINT));
		if (pathStatus == 1) {
			switch (unit->routeMode) {
			case ePathRouteStrictOccupancy:
				gDebugPathLineColor = gColorDarkBlue16;
				return;
			case ePathRouteMovingFriendlyOccupancy:
				gDebugPathLineColor = gColorLightBlue16;
				return;
			case ePathRouteFriendlyOccupancy:
				gDebugPathLineColor = gColorMutedGreen16;
				return;
			case ePathRouteTerrainAndBuildings:
				gDebugPathLineColor = gColorDarkRed16;
				return;
			}
		} else {
			gDebugPathLineColor = gColorBlack16;
		}
	}
}

// NO_OUT_OF_LINE_COUNTERPART
void FORCE_STRING_POS_UNIT(ch *a)
{
	strcpy(a, "Unit %s moved to tile outside play area %d,%d");
}

// 0x004936A0
void GetNextSquare(TUnit *unit, u1 side, u2 unitIndex)
{
	s4 blockFromX = unit->blockFromX;
	s4 blockFromY;
	POINT from, next;
	POINT target;
	from.x = blockFromX;
	blockFromY = unit->blockFromY;
	from.y = blockFromY;
	target.x = unit->targetX;
	target.y = unit->targetY;
	u1 status;
	u4 distance, count;
	POINT *points;

	if (blockFromX >= gGameMap.width || blockFromY >= gGameMap.height) {
		DebugFatal("GetNextSquare", "Unit %s has blockFrom %d,%d", gUnitResourceNames[unit->type], blockFromX, blockFromY);
	}
	if (unit->routeDelay != 0) {
		unit->routeDelay--;
	}
	if (from.x == target.x && from.y == target.y) {
		unit->routeCount = 0;
		unit->routeMode = ePathRouteStrictOccupancy;
		return;
	}
	if (unit->routeMode != ePathRouteStrictOccupancy && unit->routeMode != ePathRouteMovingFriendlyOccupancy && unit->state == esMoving) {
		if (abs(target.x - from.x) <= 2 && abs(target.y - from.y) <= 2) {
			unit->routeCount = 0;
			unit->routeMode = ePathRouteStrictOccupancy;
			unit->targetX = from.x;
			unit->targetY = from.y;
			return;
		}
	}
	if (unit->routeCount != 0) {
		next.x = unit->routeX[unit->routeCount - 1];
		next.y = unit->routeY[unit->routeCount - 1];
		if (abs(next.x - from.x) > 1 || abs(next.y - from.y) > 1) {
			DebugFatal("GetNextSquare", "next = %d,%d, current = %d,%d", next.x, next.y, from.x, from.y);
		}
		if (!CanUnitUseSquare(next, unit, side, ePathRouteStrictOccupancy)) {
			if (CanUnitUseSquare(next, unit, side, unit->routeMode)) {
				if (unit->routeDelay == 0 && unit->state != esAttackTileOnRoute) {
					points = FindPath(from, target, unit, side, &status, &distance, &count, ePathRouteStrictOccupancy);
					if (status == ePathResultReached) {
						points = SimplifyPath(from, unit, side, points, &count, ePathRouteStrictOccupancy);
					}
					if (status == ePathResultReached) {
						if ((us4)count < unit->routeLength + 10) {
							unit->routeMode = ePathRouteStrictOccupancy;
							unit->routeLength = count;
							unit->routeCount = min(count - 1, ARRAY_SIZE(unit->routeX));
							for (us4 i = 0; i < unit->routeCount; i++) {
								unit->routeX[unit->routeCount - i - 1] = points[i].x;
								unit->routeY[unit->routeCount - i - 1] = points[i].y;
							}
						} else if (unit->routeBlocked) {
							if (unit->routeLength >= 10) {
								unit->routeLength -= 10;
							} else {
								unit->routeCount = 0;
							}
						}
					} else if (unit->routeBlocked) {
						if (unit->routeMode >= ePathRouteFriendlyOccupancy) {
							if (unit->state != esRefineryApproach) {
								unit->routeCount = 0;
								unit->routeMode = ePathRouteStrictOccupancy;
								unit->targetX = from.x;
								unit->targetY = from.y;
							} else {
								unit->routeMode = ePathRouteStrictOccupancy;
							}
						} else {
							unit->routeMode++;
						}
					} else {
						unit->routeDelay = (unitIndex & 0x3F) + 800;
					}
				}
				if (unit->routeMode != ePathRouteStrictOccupancy && unit->routeMode != ePathRouteMovingFriendlyOccupancy) {
					u4 tileFlags = gGameMap.map[gCellRows[next.y] + next.x].flags;
					if (tileFlags & CFLAGS_DEPLOYOCCUPIEDMASK) {
						if (gDiplomacy[side][tileFlags & kMapCellSideMask] == eSideDiplomacyHostile) {
							unit->savedTargetX = unit->targetX;
							unit->savedTargetY = unit->targetY;
							unit->targetX = next.x;
							unit->targetY = next.y;
							unit->oldState = unit->state;
							if (gUnitTemplateAttributes[unit->type].primaryWeapon == kNoWeapon) {
								DebugFatal("GetNextSquare", "Unit\trouteMode %d, type %s, changing state to esAttackTileOnRoute",
									unit->routeMode, gUnitResourceNames[unit->type]);
							}
							UnitAdjustState(unit, esAttackTileOnRoute);
						} else {
							RequestUnitsClearTile(unit, side, next.x, next.y);
						}
					}
				}
				if (unit->routeDelay == 0) {
					unit->routeDelay = (unitIndex & 0x0F) + 80;
				}
				unit->routeBlocked = true;
			} else if (unit->routeMode == ePathRouteStrictOccupancy) {
				points = FindPath(from, target, unit, side, &status, &distance, &count, ePathRouteStrictOccupancy);
				if (status == ePathResultReached) {
					points = SimplifyPath(from, unit, side, points, &count, ePathRouteStrictOccupancy);
				}
				if (status == ePathResultReached) {
					if ((us4)count < unit->routeLength + 10) {
						unit->routeMode = ePathRouteStrictOccupancy;
						unit->routeLength = count;
						unit->routeCount = min(count - 1, ARRAY_SIZE(unit->routeX));
						for (us4 i = 0; i < unit->routeCount; i++) {
							unit->routeX[unit->routeCount - i - 1] = points[i].x;
							unit->routeY[unit->routeCount - i - 1] = points[i].y;
						}
						if (gDebugOn || !gFullscreen) {
							DebugPathQueue(unit, points, status);
						}
					} else {
						unit->routeMode = ePathRouteMovingFriendlyOccupancy;
					}
				} else {
					unit->routeCount = 0;
				}
			} else {
				unit->routeCount = 0;
			}
			next = from;
		} else {
			unit->routeCount--;
			unit->routeDelay = 0;
			if (unit->routeLength > 0) {
				unit->routeLength--;
			}
			if (unit->routeBlocked) {
				unit->routeBlocked = false;
				if (unit->routeMode != ePathRouteMovingFriendlyOccupancy) {
					unit->routeMode = ePathRouteStrictOccupancy;
				}
			}
		}
	} else if (unit->routeDelay == 0) {
		POINT *path = FindPath(from, target, unit, side, &status, &distance, &count, unit->routeMode);
		points = SimplifyPath(from, unit, side, path, &count, unit->routeMode);
		next = points[0];
		if (status != ePathResultReached && !count) {
			next = from;
			count = 0;
			unit->routeMode++;
			unit->routeDelay = (unitIndex & 7) + 8;
			if (unit->routeMode > ePathRouteTerrainAndBuildings || (unit->routeMode == ePathRouteTerrainAndBuildings && gUnitTemplateAttributes[unit->type].primaryWeapon == kNoWeapon)) {
				unit->routeCount = 0;
				unit->routeMode = ePathRouteStrictOccupancy;
				unit->targetX = from.x;
				unit->targetY = from.y;
				unit->routeDelay = (unitIndex & 0x0F) + 80;
			}
		} else if (count && !CanUnitUseSquare(next, unit, side, ePathRouteStrictOccupancy)) {
			points--;
			next = from;
			count++;
		}
		unit->routeLength = count;
		if (count != 0) {
			if (!gFullscreen) {
				for (us4 i = 0; i < 12; i++) {
					unit->routeX[i] = 0;
					unit->routeY[i] = 0;
				}
			}
			unit->routeCount = min(count - 1, ARRAY_SIZE(unit->routeX));
			for (us4 i = 0; i < unit->routeCount; i++) {
				unit->routeX[unit->routeCount - i - 1] = points[i + 1].x;
				unit->routeY[unit->routeCount - i - 1] = points[i + 1].y;
			}
			if (!gFullscreen && unit->routeCount > 0) {
				for (us4 i = 0; i < unit->routeCount - 1; i++) {
					if (abs(unit->routeX[i] - unit->routeX[i + 1]) > 1) {
						DebugFatal("GetNextSquare", "Invalid unit->route");
					}
					if (abs(unit->routeY[i] - unit->routeY[i + 1]) > 1) {
						DebugFatal("GetNextSquare", "Invalid unit->route");
					}
				}
			}
			if (gDebugOn || !gFullscreen) {
				DebugPathQueue(unit, points, status);
			}
		}
		if (abs(next.x - from.x) > 1 || abs(next.y - from.y) > 1) {
			DebugFatal("GetNextSquare (2)", "next = %d,%d, current = %d,%d", next.x, next.y, from.x, from.y);
		}
	} else {
		next = from;
	}
	unit->blockToX = next.x;
	unit->blockToY = next.y;
	if ((u1)next.x >= gGameMap.width || (u1)next.y >= gGameMap.height) {
		DebugFatal("GetNextSquare", "Unit %s moved to tile outside play area %d,%d",
			gUnitResourceNames[unit->type], (u1)next.x, (u1)next.y);
	}
}

static inline bf IsUnitAcquireTurn(TUnit *unit, u2 index)
{
	if (index % kTargetScanPeriod == (gGameTicks & (kTargetScanPeriod - 1)) || unit->enemyIndex != kNoPoolIndex) {
		return true;
	}
	return false;
}

static inline bf IsUnitAtBlockTo(TUnit *unit)
{
	if (unit->blockFromX == unit->blockToX && unit->blockFromY == unit->blockToY) {
		return true;
	}
	return false;
}

#if DUNE_PATCH > 102
static inline void CheckMapShroud(void)
{
	if (gLastMapShroudChecksum != GetMapShroudChecksum()) {
		gPlayerCheatReportFlags[gSideId] |= CHEATREPORTFLAGS_SHROUDOFF;
	}
}
#endif

// 0x00493EB0
bf UnitTurnTowards(TUnit *unit, u1 facing)
{
	if (unit->facing == facing) {
		return false;
	}
	UnitSetInfantryAnimation(unit, 0);
	if (unit->turnCountdown == 0) {
		if (abs(unit->facing - facing) < kFacingHalfTurn) {
			if (unit->facing > facing) {
				unit->facing = (unit->facing + (kFacingCount - 1)) % kFacingCount;
			} else {
				unit->facing = (unit->facing + 1) % kFacingCount;
			}
		} else {
			if (unit->facing > facing) {
				unit->facing = (unit->facing + 1) % kFacingCount;
			} else {
				unit->facing = (unit->facing + (kFacingCount - 1)) % kFacingCount;
			}
		}
		unit->turnCountdown = gUnitTemplateAttributes[unit->type].turningSpeed;
	} else {
		unit->turnCountdown--;
	}
	return true;
}

// 0x00493F40
void UnitTurnBarrelTowards(TUnit *unit, u1 facing)
{
	if (unit->flags & UFLAGS_FIXEDBARREL) {
		unit->barrelFacing = unit->facing;
		return;
	}
	unit->targetBarrelFacing = facing;
	if (unit->barrelFacing == facing) {
		return;
	}
	if (unit->barrelTurnCountdown == 0) {
		if (abs(unit->barrelFacing - facing) < kFacingHalfTurn) {
			if (unit->barrelFacing > facing) {
				unit->barrelFacing = (unit->barrelFacing + (kFacingCount - 1)) % kFacingCount;
			} else {
				unit->barrelFacing = (unit->barrelFacing + (kFacingCount + 1)) % kFacingCount;
			}
		} else {
			if (unit->barrelFacing > facing) {
				unit->barrelFacing = (unit->barrelFacing + (kFacingCount + 1)) % kFacingCount;
			} else {
				unit->barrelFacing = (unit->barrelFacing + (kFacingCount - 1)) % kFacingCount;
			}
		}
		unit->barrelTurnCountdown = gUnitTemplateAttributes[unit->type].barrelTurningSpeed;
	} else {
		unit->barrelTurnCountdown--;
	}
}

// 0x00493FD0
void BuildingTurnBarrelTowards(TBuilding *building, u1 facing)
{
	if (building->barrelFacing == facing) {
		return;
	}
	if (building->barrelTurnCountdown == 0) {
		if (abs(building->barrelFacing - facing) < kFacingHalfTurn) {
			if (building->barrelFacing > facing) {
				building->barrelFacing = (building->barrelFacing + (kFacingCount - 1)) % kFacingCount;
			} else {
				building->barrelFacing = (building->barrelFacing + (kFacingCount + 1)) % kFacingCount;
			}
		} else {
			if (building->barrelFacing > facing) {
				building->barrelFacing = (building->barrelFacing + (kFacingCount + 1)) % kFacingCount;
			} else {
				building->barrelFacing = (building->barrelFacing + (kFacingCount - 1)) % kFacingCount;
			}
		}
		building->barrelTurnCountdown = gBuildingTemplateAttributes[building->type].barrelTurningSpeed;
	} else {
		building->barrelTurnCountdown--;
	}
}

// 0x00494050
void UnitSetInfantryAnimation(TUnit *unit, s4 animation)
{
	if (!gUnitTemplateAttributes[unit->type].isInfantry) {
		return;
	}
	if (!animation) {
		if (unit->infantryAnimation >= 14) {
			return;
		}
	}
	if (!animation) {
		if ((unit->infantryAnimation == 2 || unit->infantryAnimation == 6) && unit->enemyIndex != kNoPoolIndex) {
			return;
		}
	}
	unit->infantryAnimation = animation;
	if (unit->infantryAnimationBank && animation <= 2) {
		unit->infantryAnimation = (u1)unit->infantryAnimation + 4;
	}
	if (unit->animationFrame < gInfantryAnimationFrames[unit->infantryAnimation].firstFrame || unit->animationFrame > gInfantryAnimationFrames[unit->infantryAnimation].lastFrame) {
		unit->animationFrame = gInfantryAnimationFrames[unit->infantryAnimation].firstFrame;
	}
}

// 0x004940D0
void UnitAdvanceInfantryAnimation(TUnit *unit)
{
	if (!gUnitTemplateAttributes[unit->type].isInfantry) {
		return;
	}
	unit->stateDelay++;
	if (unit->stateDelay < 3) {
		return;
	}
	unit->stateDelay = 0;
	unit->animationFrame++;
	u4 frame = unit->animationFrame;
	if (frame >= gInfantryAnimationFrames[unit->infantryAnimation].firstFrame && frame <= gInfantryAnimationFrames[unit->infantryAnimation].lastFrame) {
		return;
	}
	if (unit->infantryAnimation >= 9 && unit->infantryAnimation < 14) {
		unit->animationFrame = gInfantryAnimationFrames[unit->infantryAnimation].lastFrame;
		return;
	}
	if (!unit->activityAge) {
#line 852 SOURCE_FILE(unit.cpp)
		if (Random(__FILE__, __LINE__) % 5 == 0) {
#line 482 SOURCE_FILE(unit.cpp)
			unit->infantryAnimationBank = 1;
			unit->infantryAnimation = 4;
		}
#if DUNE_PATCH <= 103
	} else if (unit->infantryAnimationBank != 1 || unit->activityAge >= 40) {
#else
	} else if (unit->infantryAnimationBank == 1 && unit->activityAge < 40) {
		unit->infantryAnimation = 4;
	} else {
#endif
		unit->infantryAnimationBank = 0;
		unit->infantryAnimation = 0;
	}

	if (unit->activityAge == 0xFF) {
#line SOURCE_LINE(889, 889, 891) SOURCE_FILE(unit.cpp)
		u4 choice = Random(__FILE__, __LINE__) % 400;
#line 500 SOURCE_FILE(unit.cpp)
		if (choice <= 1) {
			if (unit->facing < ePathGridFacingEast) {
				UnitStepFacing(ePathGridFacingEast, unit);
			} else if (unit->facing > ePathGridFacingWest) {
				UnitStepFacing(ePathGridFacingWest, unit);
			} else {
				unit->infantryAnimation = choice + 14;
			}
		}
	}
	unit->animationFrame = gInfantryAnimationFrames[unit->infantryAnimation].firstFrame;
}

// 0x00494210
void UnitUpdateIdleBarrel(TUnit *unit)
{
	if (!gUnitTemplateAttributes[unit->type].hasBarrel) {
		return;
	}
	if (unit->barrelFacing == unit->targetBarrelFacing) {
		/// #BUG The idle barrel never picks the last facing. The same test applies to buildings.
#line SOURCE_LINE(924, 924, 926) SOURCE_FILE(unit.cpp)
		u4 facing = Random(__FILE__, __LINE__);
#line 524 SOURCE_FILE(unit.cpp)
		if (facing < kFacingCount - 1) {
			unit->targetBarrelFacing = facing & kFacingMask;
		}
	}
	UnitTurnBarrelTowards(unit, unit->targetBarrelFacing);
}

// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x8002ECAC
void BuildingUpdateIdleBarrel(TBuilding *building)
{
	if (!gBuildingTemplateAttributes[building->type].weaponEnabled) {
		return;
	}
	if (building->barrelFacing == building->targetBarrelFacing) {
		u4 facing = Random(__FILE__, 0);
		if (facing < kFacingCount - 1) {
			building->targetBarrelFacing = facing & kFacingMask;
		}
	}
	BuildingTurnBarrelTowards(building, building->targetBarrelFacing);
}

// 0x00494260
bf MoveUnit(TUnit *unit, u1 side, u2 index)
{
	if (!unit->movementSteps && unit->blockFromX == unit->targetX && unit->blockFromY == unit->targetY) {
		return false;
	}
	s4 tileX = POSITION_TO_TILE(unit->x);

	if (abs(tileX - unit->blockFromX) > 1) {
		if (abs(tileX - unit->blockToX) > 1) {
			DebugFatal("MoveUnit", "Invalid pos.x");
		}
	}
	s4 tileY = POSITION_TO_TILE(unit->y);
	if (abs(tileY - unit->blockFromY) > 1) {
		if (abs(tileY - unit->blockToY) > 1) {
			DebugFatal("MoveUnit", "Invalid pos.y");
		}
	}
	if (side >= kMaxSides) {
		DebugFatal("MoveUnit", "Invalid Side");
	}
	/// #BUG A target on the first row or column beyond the map passes this check.
	if (unit->targetX > gGameMap.width || unit->targetY > gGameMap.height) {
		DebugFatal("MoveUnit", "targetX = %d, targetY = %d (unit %s)", unit->targetX, unit->targetY, gUnitResourceNames[unit->type]);
	}
	if (unit->type >= gUnitTypeNum) {
		DebugFatal("MoveUnit", "Invalid unit type %d", unit->type);
	}
	bf isInfantry = gUnitTemplateAttributes[unit->type].isInfantry;
	bf isSandworm = gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorSandworm;

	u1 facing;
	if (!unit->movementSteps) {
		if (unit->routeDelay && (index % kTargetScanPeriod == (gGameTicks & (kTargetScanPeriod - 1)) || unit->enemyIndex != kNoPoolIndex) && !UnitIsConcealed(unit) &&
			unit->state != esAttackTileOnRoute && !isSandworm) {
			UnitAcquireAndShoot(unit, side, index, &unit->enemySide, &unit->enemyIndex);
		}
		if (unit->blockFromX == unit->blockToX && unit->blockFromY == unit->blockToY) {
			GetNextSquare(unit, side, index);
			if (PickupCrate(unit, side, index)) {
				unit->routeCount = 0;
				GetNextSquare(unit, side, index);
			} else if (unit->state == esDestroyed) {
				return true;
			}
			if (unit->blockFromX == unit->blockToX && unit->blockFromY == unit->blockToY) {
				return true;
			}
			unit->flags &= ~UFLAGS_BLOCKTOMARKED;
		}
		facing = GetGridFacing(unit->blockFromX, unit->blockFromY, unit->blockToX, unit->blockToY);
		u1 facingDelta = (unit->facing - facing + kFacingCount) % kFacingCount;
		if (!facingDelta) {
			unit->flags &= ~UFLAGS_TURNINGFORMOVEMENT;
		}
		if (!(unit->flags & UFLAGS_TURNINGFORMOVEMENT) && (facingDelta < 7 || facingDelta > 24)) {
			u1 slot;
			POINT to;
			to.x = unit->blockToX;
			to.y = unit->blockToY;
			if (!CanUnitUseSquare(to, unit, side, ePathRouteStrictOccupancy) || (unit->flags & UFLAGS_ROUTEREVALIDATIONPENDING)) {
				if (unit->flags & UFLAGS_ROUTEREVALIDATIONPENDING) {
					unit->flags &= ~UFLAGS_ROUTEREVALIDATIONPENDING;
					bf unusable = false;
					POINT square;
					for (u4 i = 0; i < unit->routeCount && !unusable; i++) {
						square.x = unit->routeX[i];
						square.y = unit->routeY[i];
						if (!CanUnitUseSquare(square, unit, side, ePathRouteStrictOccupancy)) {
							unusable = true;
						}
					}
					if (unusable) {
						unit->routeMode = ePathRouteMovingFriendlyOccupancy;
					} else {
						unit->routeMode = ePathRouteStrictOccupancy;
					}
					unit->routeCount = unit->movementSteps = 0;
				} else {
					unit->movementSteps = 0;
					unit->routeMode = ePathRouteMovingFriendlyOccupancy;
					unit->routeCount = 0;
				}
				if (unit->flags & UFLAGS_BLOCKTOMARKED) {
					DebugFatal("MoveUnit", "Error with routefind logic");
				}
				unit->blockToX = unit->blockFromX;
				unit->blockToY = unit->blockFromY;
				return true;
			}
			unit->flags |= UFLAGS_BLOCKTOMARKED;
			if (isInfantry) {
				u4 bit = CFLAGS_LASTINFANTRYSLOT;
				u4 occupied = gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags &
					CFLAGS_DEPLOYOCCUPIEDMASK;
				bf found = false;
				slot = kCellSpotCount - 1;
				if (!(occupied & (CFLAGS_FIRSTINFANTRYSLOTMASK << unit->cellSlotFrom))) {
					slot = unit->cellSlotFrom;
				} else {
					while (!found) {
						if (!(occupied & bit)) {
							found = true;
						} else {
							bit >>= 1;
							slot--;
						}
						if (bit < CFLAGS_FIRSTINFANTRYSLOTMASK) {
							DebugFatal("unit.cpp", "Can't find a free slot for a soldier");
						}
					}
				}
				unit->destinationPixelX = (unit->blockToX * kMapTilePixels + gCellSpotLocations[slot].x) * kPositionOnePixel;
				unit->destinationPixelY = (unit->blockToY * kMapTilePixels + gCellSpotLocations[slot].y) * kPositionOnePixel;
				unit->cellSlotTo = slot;
			} else {
				unit->destinationPixelX = TILE_TO_CENTER_PIXEL(unit->blockToX) * kPositionOnePixel;
				unit->destinationPixelY = TILE_TO_CENTER_PIXEL(unit->blockToY) * kPositionOnePixel;
			}
			if (unit->blockFromX == unit->blockToX && unit->blockFromY == unit->blockToY) {
				DebugFatal("MoveUnit", "blockFrom == blockTo");
			}
			if (gUnitTemplateAttributes[unit->type].isInfantry) {
				if (unit->infantryAnimation == 5) {
					unit->speed = GetSpeed(unit, side) / 2;
				} else {
					unit->speed = GetSpeed(unit, side);
				}
			} else {
				if (3 * (us4)unit->health < (us4)gUnitTemplateAttributes[unit->type].hitPoints) {
					unit->speed = GetSpeed(unit, side) * kUnitThirdHealthSpeedFactor;
				} else if (2 * (us4)unit->health < (us4)gUnitTemplateAttributes[unit->type].hitPoints) {
					unit->speed = GetSpeed(unit, side) * kUnitHalfHealthSpeedFactor;
				} else {
					unit->speed = GetSpeed(unit, side);
				}
			}
			u4 steps = max(abs(unit->x - unit->destinationPixelX), abs(unit->y - unit->destinationPixelY)) / unit->speed;
			if (steps > 0xFF) {
				DebugFatal("MoveUnit", "unit->pos.steps > 255");
			}
			unit->movementSteps = steps;
			unit->stepsMin = unit->movementSteps / 2;
			if (isInfantry) {
				gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags &= ~kMapCellSideMask;
				gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags |= (CFLAGS_FIRSTINFANTRYSLOTMASK << slot) | side;
				gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags &= ~kMapCellInfantrySideMask;
				gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags |= side << kMapCellInfantrySideShift;
			} else if (isSandworm) {
				gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags |= CFLAGS_SANDWORMOCCUPANCY;
			} else {
				u4 occupiedFlags = gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags;
				if (occupiedFlags & CFLAGS_INFANTRYSLOTS) {

					if ((occupiedFlags & kMapCellSideMask) == side) {
						DebugFatal("MoveUnit", "Invalid blockTo, since already occupied by infantry of same side");
					}
				} else if (occupiedFlags & CFLAGS_HASUNIT) {
					DebugFatal("MoveUnit", "Invalid blockTo by %s, since tile already marked (%X) ",
						GetTextString(gUnitTooltipTextIDs[gUnitTemplateAttributes[unit->type].logicalGroup], false), occupiedFlags);
				}
				gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags &= ~kMapCellSideMask;
				gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags |= side | CFLAGS_HASUNIT;
			}
		}
	}
	if (unit->blockFromX != unit->blockToX || unit->blockFromY != unit->blockToY) {
		facing = GetGridFacing(unit->blockFromX, unit->blockFromY, unit->blockToX, unit->blockToY);
	} else {
		facing = unit->facing;
	}
	bf advance = false;
	u1 moveDelta = (unit->facing - facing + kFacingCount) % kFacingCount;
	if (!moveDelta) {
		unit->flags &= ~UFLAGS_TURNINGFORMOVEMENT;
	}
	if (!(unit->flags & UFLAGS_TURNINGFORMOVEMENT) && (moveDelta < 7 || moveDelta > 24)) {
		advance = true;
	} else {
		if (unit->flags & UFLAGS_ROUTEREVALIDATIONONTURN) {
			unit->flags &= ~UFLAGS_ROUTEREVALIDATIONONTURN;
			unit->flags |= UFLAGS_ROUTEREVALIDATIONPENDING;
		}
		unit->flags |= UFLAGS_TURNINGFORMOVEMENT;
	}
	UnitTurnTowards(unit, facing);
	if (gUnitTemplateAttributes[unit->type].hasBarrel) {
		if (unit->blockFromX != unit->targetX || unit->blockFromY != unit->targetY) {
			u1 barrelFacing = GetGridFacing(unit->blockFromX, unit->blockFromY, unit->targetX, unit->targetY);
			UnitTurnBarrelTowards(unit, barrelFacing);
		}
	}
	if (advance) {
		unit->flags &= ~UFLAGS_ROUTEREVALIDATIONONTURN;
		unit->flags &= ~UFLAGS_ROUTEREVALIDATIONPENDING;
		if (!(unit->flags & UFLAGS_BLOCKTOMARKED)) {
			if (unit->stepsMin) {
				DebugFatal("MoveUnit", "Move unit but UFLAGS_BLOCKTOMARKED not set");
			}
		}
		if (gUnitTemplateAttributes[unit->type].isInfantry) {
			UnitSetInfantryAnimation(unit, 1);
		}
		if (unit->x / kPositionOnePixel < (s4)((unit->destinationPixelX - unit->speed / 2) >> kPositionFractionBits)) {
			unit->x += unit->speed;
		} else if (unit->x / kPositionOnePixel > (s4)((unit->destinationPixelX + unit->speed / 2) >> kPositionFractionBits)) {
			unit->x -= unit->speed;
		}
		if (unit->y / kPositionOnePixel < (s4)((unit->destinationPixelY - unit->speed / 2) >> kPositionFractionBits)) {
			unit->y += unit->speed;
		} else if (unit->y / kPositionOnePixel > (s4)((unit->destinationPixelY + unit->speed / 2) >> kPositionFractionBits)) {
			unit->y -= unit->speed;
		}
		if (--unit->movementSteps < unit->stepsMin) {
			unit->stepsMin = 0;
			if (isInfantry) {
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~(CFLAGS_FIRSTINFANTRYSLOTMASK << unit->cellSlotFrom);
				unit->cellSlotFrom = unit->cellSlotTo;
			} else if (isSandworm) {
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~CFLAGS_SANDWORMOCCUPANCY;
			} else {
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~CFLAGS_HASUNIT;
				u4 tileFlags = gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags;
				if (tileFlags & CFLAGS_INFANTRYSLOTS) {
					gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~kMapCellSideMask;
					gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags |=
						(gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags >> kMapCellInfantrySideShift) & kMapCellSideMask;
				}
			}
			unit->blockFromX = unit->blockToX;
			unit->blockFromY = unit->blockToY;
			unit->flags &= ~UFLAGS_BLOCKTOMARKED;
		}
	}
	return true;
}

// 0x00494CD0
bf UnitUpdateDeathHand(TUnit *unit, u1 side, u2 unitIndex)
{
	if (unit->flags & UFLAGS_SKIPINFANTRYDRAW) {
		if (!unit->behaviorData) {
			unit->flags &= ~UFLAGS_SKIPINFANTRYDRAW;
			return true;
		}
		unit->behaviorData--;
		return true;
	}
	if (gTemplateGroupIDs.deathHandMissileExplosion != kNoExplosion) {
		ModelAddExplosion(side, gTemplateGroupIDs.deathHandMissileExplosion, unit->x / kPositionOnePixel,
			unit->y / kPositionOnePixel, unit->height, 0, 0, 0, 0);
	}
	unit->x += gSinValues[unit->facing][unit->speed * kDirectionStepsPerPixel / kPositionOnePixel];
	unit->y -= gCosValues[unit->facing][unit->speed * kDirectionStepsPerPixel / kPositionOnePixel];
	if (!unit->facing) {
		if (unit->y / kMapTilePixels / kPositionOnePixel < -2) {
			unit->facing = ePathGridFacingSouth;
			unit->x = unit->targetX * kMapTilePixels * kPositionOnePixel;
		}
	} else if (unit->y >= unit->targetY * kMapTilePixels * kPositionOnePixel && !(unit->flags & UFLAGS_DEATHHANDIMPACTTRIGGERED)) {
		unit->flags |= UFLAGS_DEATHHANDIMPACTTRIGGERED;
		ModelAddExplosion(side, gUnitTemplateAttributes[unit->type].impactExplosion, unit->x / kPositionOnePixel,
			unit->y / kPositionOnePixel, unit->height, EXPLOSIONFLAGS_APPLYVELOCITY, 0,
			gSinValues[unit->facing][unit->speed * kDirectionStepsPerPixel / kPositionOnePixel], -gCosValues[unit->facing][unit->speed * kDirectionStepsPerPixel / kPositionOnePixel]);
		if (gTemplateGroupIDs.deathHandExplosion != kNoExplosion) {
			ModelAddExplosion(side, gTemplateGroupIDs.deathHandExplosion, unit->x / kPositionOnePixel,
				unit->y / kPositionOnePixel, unit->height, EXPLOSIONFLAGS_APPLYVELOCITY, 0,
				gSinValues[unit->facing][unit->speed * kDirectionStepsPerPixel / kPositionOnePixel], -gCosValues[unit->facing][unit->speed * kDirectionStepsPerPixel / kPositionOnePixel]);
		}
		for (u4 i = 0; i < 40; i++) {
#line SOURCE_LINE(1453, 1454, 1456) SOURCE_FILE(unit.cpp)
			u1 angle = Random(__FILE__, __LINE__) % kFacingCount;
			u1 spread = Random(__FILE__, __LINE__) % 8;
			u1 scatter = Random(__FILE__, __LINE__);
#line 823 SOURCE_FILE(unit.cpp)
			/// #BUG Adds the fixed-point table value directly to pixel coordinates, with a positive Y sign.
			s4 targetX = unit->x / kPositionOnePixel + gSinValues[angle][scatter];
			s4 targetY = unit->y / kPositionOnePixel + gCosValues[angle][scatter];
			u2 bullet = ModelAddBullet(side, gUnitTemplateAttributes[unit->type].primaryWeapon, spread,
				unitIndex, unit->x / kPositionOnePixel, unit->y / kPositionOnePixel,
				targetX, targetY, kNoPoolIndex, -1);
			if (bullet != kNoPoolIndex) {
				TBullet *slot = &GetSide(side)->objectArray[bullet].bullet;
#line SOURCE_LINE(1467, 1468, 1470) SOURCE_FILE(unit.cpp)
				slot->fallSpeed = (u2)Random(__FILE__, __LINE__);
#line 834 SOURCE_FILE(unit.cpp)
			}
		}
		return false;
	}
	return true;
}

// 0x00494FD0
bf UnitUpdateAircraft(TUnit *unit, u1 side, u2 unitIndex, bf skipTargeting)
{
	bf skipFacing;
	u4 speed = unit->speed;
	if (unit->state == esDestroyed) {
		skipFacing = true;
	} else if (!skipTargeting) {
		if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorOrnithopter || gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorBird) {
			if (!unit->stateDelay) {
				unit->stateDelay = 4;
				if (!unit->infantryAnimationBank) {
					if (unit->animationFrame >= 2) {
						unit->infantryAnimationBank = 1;
						unit->stateDelay = 20;
					} else {
						unit->animationFrame++;
					}
				} else if (!unit->animationFrame) {
					unit->infantryAnimationBank = 0;
				} else {
					unit->animationFrame--;
				}
			} else {
				unit->stateDelay--;
			}
		}
		s4 blockToX = unit->blockToX;
		s4 blockToY = unit->blockToY;
		if (blockToX >= gGameMap.width + 4 || blockToY >= gGameMap.height + 4 || blockToX < -4 || blockToY < -4) {
			if (unit->flags & UFLAGS_TEMPORARYAIRCRAFT) {
				if (unit->flags & UFLAGS_LEAVINGMAP) {
					UnitAdjustState(unit, esDestroyed);
					return true;
				}
			}
		}
		s4 targetX = TILE_TO_CENTER_PIXEL(unit->targetX) * kPositionOnePixel;
		s4 targetY = TILE_TO_CENTER_PIXEL(unit->targetY) * kPositionOnePixel;
		if (gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorOrnithopter && POSITION_TO_TILE(targetX) == POSITION_TO_TILE(unit->x) &&
			POSITION_TO_TILE(targetY) == POSITION_TO_TILE(unit->y)) {
			bf moved = false;
			if (unit->x / kPositionOnePixel / 2 < targetX / kPositionOnePixel / 2) {
				unit->x += kPositionOnePixel;
				moved = true;
			} else if (unit->x / kPositionOnePixel / 2 > targetX / kPositionOnePixel / 2) {
				unit->x -= kPositionOnePixel;
				moved = true;
			}
			if (unit->y / kPositionOnePixel / 2 < targetY / kPositionOnePixel / 2) {
				unit->y += kPositionOnePixel;
				moved = true;
			} else if (unit->y / kPositionOnePixel / 2 > targetY / kPositionOnePixel / 2) {
				unit->y -= kPositionOnePixel;
				moved = true;
			}
			return moved;
		}
		s4 distance = (POSITION_TO_TILE(targetX) - POSITION_TO_TILE(unit->x)) * (POSITION_TO_TILE(targetX) - POSITION_TO_TILE(unit->x));
		distance += (POSITION_TO_TILE(targetY) - POSITION_TO_TILE(unit->y)) * (POSITION_TO_TILE(targetY) - POSITION_TO_TILE(unit->y));
		if ((unit->flags & UFLAGS_NOAPPROACHSLOWDOWN) || !(unit->flags & (UFLAGS_TEMPORARYAIRCRAFT | UFLAGS_PICKUPASSIGNED | UFLAGS_TRANSPORTATTACHED)) ||
			distance > 16) {
			speed = gUnitTemplateAttributes[unit->type].speed;
		} else {
			speed = unit->speed > kPositionOnePixel ? (u4)(unit->speed * 0.95) : kPositionOnePixel;
		}
		skipFacing = false;
		if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorOrnithopter) {
			if (distance < 32) {
				if (distance < 16 && !(gGameTicks & 7) && unit->behaviorData) {
					ModelAddBullet(side, gUnitTemplateAttributes[unit->type].primaryWeapon, 0, unitIndex,
						unit->x / kPositionOnePixel, unit->y / kPositionOnePixel, unit->x / kPositionOnePixel, unit->y / kPositionOnePixel, kNoPoolIndex, -1);
					unit->behaviorData--;
				}
				skipFacing = true;
			}
			if (!unit->behaviorData) {
				skipFacing = true;
				unit->flags |= UFLAGS_LEAVINGMAP;
			}
		}
		if (POSITION_TO_TILE(targetX) == POSITION_TO_TILE(unit->x) || POSITION_TO_TILE(targetY) == POSITION_TO_TILE(unit->y)) {
			unit->flags &= ~UFLAGS_AIRBORNEHEADINGACTIVE;
		}
		unit->barrelFacing = GetFacingXY((unit->x - targetX) / kPositionOnePixel, (targetY - unit->y) / kPositionOnePixel) / kFineAnglePerFacing;
		unit->flags |= UFLAGS_AIRBORNEHEADINGACTIVE;
	} else {
		skipFacing = false;
		speed = gUnitTemplateAttributes[unit->type].speed;
	}
	UnitSetSpeed(unit, speed);
	if (!skipFacing) {
		UnitStepFacing(unit->barrelFacing, unit);
	}
	unit->x += gSinValues[unit->facing][unit->speed * kDirectionStepsPerPixel / kPositionOnePixel];
	unit->y -= gCosValues[unit->facing][unit->speed * kDirectionStepsPerPixel / kPositionOnePixel];
	ClearTileAirborneOccupancy(unit->blockToX, unit->blockToY);
	unit->blockToX = POSITION_TO_TILE(unit->x);
	unit->blockToY = POSITION_TO_TILE(unit->y);
	unit->blockFromX = POSITION_TO_TILE(unit->x);
	unit->blockFromY = POSITION_TO_TILE(unit->y);
	SetTileAirborneOccupancy(unit->blockToX, unit->blockToY);
	unit->movementSteps = 0;
	return true;
}

// 0x004954A0
bf UnitSetSpeed(TUnit *unit, u4 speed)
{
	unit->speed = speed;
	return false;
}

// 0x004954B0
bf UnitStepFacing(u1 facing, TUnit *unit)
{
	u1 currentFacing = unit->facing;
	if (facing == currentFacing) {
		return true;
	}
	if (!unit->turnCountdown) {
		unit->turnCountdown = gUnitTemplateAttributes[unit->type].turningSpeed;
		if (currentFacing != facing) {
			u1 clockwise = (facing - currentFacing + kFacingCount) % kFacingCount;
			u1 counterclockwise = (currentFacing - facing + kFacingCount) % kFacingCount;
			if (clockwise < counterclockwise) {
				currentFacing = (currentFacing + 1) & kFacingMask;
			} else {
				currentFacing = (currentFacing - 1) & kFacingMask;
			}
		}
	} else {
		unit->turnCountdown--;
	}
	unit->facing = currentFacing;
	return false;
}

// 0x00495560
bf MoveUnitSimple(TUnit *unit, u1 side, bf clearFrom, bf markTo)
{
	bf soldier;
	u1 moveFacing;
	s4 templateSpeed;
	soldier = gUnitTemplateAttributes[unit->type].isInfantry;
	if (unit->targetX >= gGameMap.width || unit->targetY >= gGameMap.height) {
		DebugFatal("MoveUnitSimple", "targetX = %d, targetY = %d", unit->targetX, unit->targetY);
	}
	if (unit->movementSteps || unit->blockFromX != unit->targetX || unit->blockFromY != unit->targetY) {
		if (!unit->movementSteps) {
			POINT from;
			from.x = unit->blockFromX;
			from.y = unit->blockFromY;

			POINT target;
			target.x = unit->targetX;
			target.y = unit->targetY;
			if (unit->state != esInfiltrating && !CanUnitUseSquare(target, unit, side, ePathRouteStrictOccupancy)) {
				return true;
			}
			POINT next = GetNextSquareOnLineToTarget(from, target);
			unit->blockToX = next.x;
			unit->blockToY = next.y;
			if (soldier) {
				u1 slot;
				u4 bit = CFLAGS_LASTINFANTRYSLOT;
				u4 occupied = gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags &
					CFLAGS_DEPLOYOCCUPIEDMASK;
				bf found = false;
				slot = kCellSpotCount - 1;
				if (!(occupied & (CFLAGS_FIRSTINFANTRYSLOTMASK << unit->cellSlotFrom))) {
					slot = unit->cellSlotFrom;
				} else {
					while (!found) {
						if (!(occupied & bit)) {
							found = true;
						} else {
							bit >>= 1;
							slot--;
						}
						if (bit < CFLAGS_FIRSTINFANTRYSLOTMASK) {
							DebugFatal("unit.cpp", "Can't find a free slot for a soldier");
						}
					}
				}
				unit->destinationPixelX = (unit->blockToX * kMapTilePixels + gCellSpotLocations[slot].x) * kPositionOnePixel;
				unit->destinationPixelY = (unit->blockToY * kMapTilePixels + gCellSpotLocations[slot].y) * kPositionOnePixel;
				unit->cellSlotTo = slot;
				u1 steps = max(abs(unit->x - unit->destinationPixelX), abs(unit->y - unit->destinationPixelY)) / unit->speed;
				unit->movementSteps = steps;
				unit->stepsMin = steps / 2;
				if (markTo) {
					gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags &= ~kMapCellSideMask;
					gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags |= (CFLAGS_FIRSTINFANTRYSLOTMASK << slot) | side;
					gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags &= ~kMapCellInfantrySideMask;
					gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags |= side << kMapCellInfantrySideShift;
					unit->flags |= UFLAGS_BLOCKTOMARKED;
				}
			} else {
				unit->destinationPixelX = TILE_TO_CENTER_PIXEL(unit->blockToX) * kPositionOnePixel;
				unit->destinationPixelY = TILE_TO_CENTER_PIXEL(unit->blockToY) * kPositionOnePixel;
				unit->movementSteps = (u1)(max(abs(unit->x - unit->destinationPixelX), abs(unit->y - unit->destinationPixelY)) / gUnitTemplateAttributes[unit->type].speed);
				unit->stepsMin = unit->movementSteps / 2;
				if (unit->movementSteps > 100) {
					DebugFatal("MoveUnitSimple", "unit->pos.steps > 100");
				}
				if (markTo) {
					if (gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags & CFLAGS_HASUNIT) {
						DebugFatal("MoveUnit", "Invalid blockTo, since already occupied (Unit %s (%d, %d), Side %d",
							gUnitResourceNames[unit->type], unit->blockToX, unit->blockToY, side);
					}
					gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags &= ~kMapCellSideMask;
					gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags |= side | CFLAGS_HASUNIT;
					unit->flags |= UFLAGS_BLOCKTOMARKED;
				}
			}
		}
		moveFacing = (unit->blockFromX != unit->blockToX || unit->blockFromY != unit->blockToY) ? GetGridFacing(unit->blockFromX, unit->blockFromY, unit->blockToX, unit->blockToY) : unit->facing;
		if (unit->facing == moveFacing) {
			if (gUnitTemplateAttributes[unit->type].isInfantry) {
				UnitSetInfantryAnimation(unit, 1);
			}
			templateSpeed = gUnitTemplateAttributes[unit->type].speed;
			if (unit->x / kPositionOnePixel < (unit->destinationPixelX - templateSpeed / 2) / kPositionOnePixel) {
				unit->x += templateSpeed;
			} else if (unit->x / kPositionOnePixel > (unit->destinationPixelX + templateSpeed / 2) / kPositionOnePixel) {
				unit->x -= templateSpeed;
			}
			if (unit->y / kPositionOnePixel < (unit->destinationPixelY - templateSpeed / 2) / kPositionOnePixel) {
				unit->y += templateSpeed;
			} else if (unit->y / kPositionOnePixel > (unit->destinationPixelY + templateSpeed / 2) / kPositionOnePixel) {
				unit->y -= templateSpeed;
			}
			if (gUnitTemplateAttributes[unit->type].hasBarrel) {
				UnitTurnBarrelTowards(unit, moveFacing);
			}
			if (--unit->movementSteps < unit->stepsMin) {
				unit->stepsMin = 0;
				if (clearFrom) {
					if (soldier) {
						gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~(CFLAGS_FIRSTINFANTRYSLOTMASK << unit->cellSlotFrom);
						unit->cellSlotFrom = unit->cellSlotTo;
					} else {
						gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~CFLAGS_HASUNIT;
						u4 tileFlags = gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags;
						if (tileFlags & CFLAGS_INFANTRYSLOTS) {
							gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~kMapCellSideMask;
							gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags |=
								(gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags >> kMapCellInfantrySideShift) & kMapCellSideMask;
						}
					}
				}
				unit->blockFromX = unit->blockToX;
				unit->blockFromY = unit->blockToY;
				unit->flags &= ~UFLAGS_BLOCKTOMARKED;
			}
		} else {
			UnitTurnTowards(unit, moveFacing);
			if (gUnitTemplateAttributes[unit->type].hasBarrel) {
				UnitTurnBarrelTowards(unit, moveFacing);
			}
		}
		return true;
	} else {
		return false;
	}
}

// 0x00495B90
void UnitShootTarget(TUnit *unit, u1 side, u2 unitIndex, s4 targetX, s4 targetY,
	u1 targetSide, s2 targetIndex, u4 targetKind)
{
	u2 sourceX = unit->x / kPositionOnePixel;
	u2 sourceY = unit->y / kPositionOnePixel;
	bf aligned = false;
	if (gUnitTemplateAttributes[unit->type].primaryWeapon == kNoWeapon) {
		DebugFatal("ShootTarget", "Unit %s told to shoot", gUnitResourceNames[unit->type]);
	}
	/// #BUG Index 1000 passes the signed test and can reach a homing missile as a target outside the pool.
	if (targetIndex > kMaxUnitsPerSide) {
		DebugFatal("UNIT.CPP", "enemyIndex > kMaxUnitsPerSide");
	}
	if (sourceX == targetX && sourceY == targetY) {
		return;
	}
	u1 facing = GetFacing(sourceX, sourceY, targetX, targetY);
	if (gUnitTemplateAttributes[unit->type].hasBarrel) {
		if (unit->barrelFacing == facing) {
			aligned = true;
		}
	} else if (unit->facing == facing) {
		aligned = true;
	}
	if (aligned) {
		if (UnitIsConcealed(unit)) {
			UnitEndConcealment(unit);
			return;
		}
		u1 radius = gUnitTemplateAttributes[unit->type].muzzleRadius;
		s1 explosionType = gUnitTemplateAttributes[unit->type].firingExplosion;
		if (gUnitTemplateAttributes[unit->type].barrelArtIndex == -1) {
			if (explosionType != -1) {
				u2 explosion = ModelAddExplosion(side, explosionType, sourceX, sourceY, 0, 0, 0, 0, 0);
				if (explosion != kNoPoolIndex) {
					GetSide(side)->objectArray[explosion].explosion.animationFrame = unit->facing;
				}
			}
			sourceX += gSinValues[unit->facing][radius * kDirectionStepsPerPixel] / kPositionOnePixel;
			sourceY -= gCosValues[unit->facing][radius * kDirectionStepsPerPixel] / kPositionOnePixel;
		} else {
			if (explosionType != -1) {
				u2 explosion = ModelAddExplosion(side, explosionType, sourceX, sourceY, 0, 0, 0, 0, 0);
				if (explosion != kNoPoolIndex) {
					GetSide(side)->objectArray[explosion].explosion.animationFrame = unit->barrelFacing;
				}
			}
			sourceX += gSinValues[unit->barrelFacing][radius * kDirectionStepsPerPixel] / kPositionOnePixel;
			sourceY -= gCosValues[unit->barrelFacing][radius * kDirectionStepsPerPixel] / kPositionOnePixel;
		}
		s4 dx = sourceX - targetX;
		s4 dy = sourceY - targetY;
		u2 distance = sqrt((u4)(dx * dx + dy * dy));
		s1 bullet = NewBestBullet(gUnitTemplateAttributes[unit->type].primaryWeapon,
			gUnitTemplateAttributes[unit->type].secondaryWeapon, distance * distance, targetSide, targetIndex, targetKind);
		if (bullet < 0) {
			DebugFatal("ShootTarget", "NewBestBullet failed to find weapon");
		}
		u2 scatter = distance / kMapTilePixels * kScatterPixelsPerTile;
		unit->firingAge = 0;
		if (scatter) {
#line SOURCE_LINE(2205, 2206, 2208) SOURCE_FILE(unit.cpp)
			targetX += Random(__FILE__, __LINE__) % (scatter * 2) - scatter;
			targetY += Random(__FILE__, __LINE__) % (scatter * 2) - scatter;
#line 1175 SOURCE_FILE(unit.cpp)
		}
		PlaySoundAt(gBulletTemplateAttributes[bullet].firingSound,
			sourceX / kMapTilePixels, sourceY / kMapTilePixels);
		if (targetSide == gSideId) {
#if DUNE_PATCH > 102
			CheckMapShroud();
#endif
			gGameMap.map[unit->blockToX + gCellRows[unit->blockToY]].shroudIndex = 0;
			RECT rect = {unit->blockToX - 2, unit->blockToY - 2, unit->blockToX + 2, unit->blockToY + 2};
			MapRevealArea(&rect, gGameMap.width, gGameMap.height);
#if DUNE_PATCH > 102
			gLastMapShroudChecksum = GetMapShroudChecksum();
#endif
		}
		if (targetKind == eObjectKindUnit) {
			ModelAddBullet(side, bullet, 0, unitIndex, sourceX, sourceY,
				targetX, targetY, targetIndex, targetSide);
		} else {
			ModelAddBullet(side, bullet, 0, unitIndex, sourceX, sourceY,
				targetX, targetY, kNoPoolIndex, -1);
		}
		unit->flags |= UFLAGS_HASFIRED;
		unit->firingCountdown = gUnitTemplateAttributes[unit->type].rateOfFire;
		if (gUnitTemplateAttributes[unit->type].isInfantry) {
			UnitSetInfantryAnimation(unit, 2);
		}
	} else if (gUnitTemplateAttributes[unit->type].hasBarrel) {
		UnitTurnBarrelTowards(unit, facing);
		if (unit->flags & UFLAGS_FIXEDBARREL) {
			unit->turnCountdown = 0;
			UnitTurnTowards(unit, facing);
		}
	} else {
		UnitTurnTowards(unit, facing);
	}
}

// 0x00496030
void BuildingShootTarget(TBuilding *building, u1 side, u2 buildingIndex, s4 targetX, s4 targetY,
	u1 targetSide, s2 targetIndex, u4 targetKind)
{
	if (gBuildingTemplateAttributes[building->type].primaryWeapon == kNoWeapon) {
		DebugFatal("ShootTarget", "Building %s told to shoot", gBuildingResourceNames[building->type]);
	}
	u2 sourceX = building->x / kPositionOnePixel + kMapTileCenterPixels;
	u2 sourceY = building->y / kPositionOnePixel - gBuildingTemplateAttributes[building->type].artHeight + kMapTileCenterPixels;
	u1 facing = GetFacing(sourceX, sourceY, targetX, targetY);
	if (!gBuildingTemplateAttributes[building->type].weaponEnabled) {
		return;
	}
	if (GetSide(side)->powerPercent < 100 && gBuildingTemplateAttributes[building->type].requiresPower) {
		return;
	}
	if (building->barrelFacing == facing) {
		u4 distanceSquared = (sourceX - targetX) * (sourceX - targetX)
			+ (sourceY - targetY) * (sourceY - targetY);
		u2 distance = sqrt(distanceSquared);
		/// #BUG Weapon selection treats even a unit target as a building.
		s1 bullet = NewBestBullet(gBuildingTemplateAttributes[building->type].primaryWeapon,
			gBuildingTemplateAttributes[building->type].secondaryWeapon, distance * distance,
			building->enemySide, building->enemyIndex, eObjectKindBuilding);
		if (bullet < 0) {
			DebugFatal("ShootTarget", "NewBestBullet failed to find weapon");
		}
		u2 scatter = distance / kMapTilePixels * kScatterPixelsPerTile;
		if (scatter) {
#line SOURCE_LINE(2327, 2335, 2337) SOURCE_FILE(unit.cpp)
			targetX += Random(__FILE__, __LINE__) % (scatter * 2) - scatter;
			targetY += Random(__FILE__, __LINE__) % (scatter * 2) - scatter;
#line 1245 SOURCE_FILE(unit.cpp)
		}
		u1 explosionType = gBuildingTemplateAttributes[building->type].firingExplosion;
		if (explosionType != kNoExplosion) {
			s4 x = building->x / kPositionOnePixel;
			s4 y = building->y / kPositionOnePixel;
			TImage *image = gBuildingElements[gBuildingTemplateAttributes[building->type].barrelArtIndex]
				[gBuildingTemplateAttributes[building->type].directionFrames[building->barrelFacing]];
			/// #BUG Using half the width for the vertical centre shifts the muzzle flash on a non-square image.
			u2 explosion = ModelAddExplosion(side, explosionType,
				x + gBuildingTemplateAttributes[building->type].entryOrBarrelOffsetX + image->originalWidth / 2,
				y + gBuildingTemplateAttributes[building->type].entryOrBarrelOffsetY - image->originalWidth / 2, 0, 0, 0, 0, 0);
			if (explosion != kNoPoolIndex) {
				GetSide(side)->objectArray[explosion].explosion.animationFrame = building->barrelFacing;
			}
		}
		PlaySoundAt(gBulletTemplateAttributes[bullet].firingSound,
			sourceX / kMapTilePixels, sourceY / kMapTilePixels);
		if (targetSide == gSideId) {
			u1 x = sourceX / kMapTilePixels;
			u1 y = sourceY / kMapTilePixels;
#if DUNE_PATCH > 102
			CheckMapShroud();
#endif
			gGameMap.map[x + gCellRows[y]].shroudIndex = 0;
			RECT rect = {x - 2, y - 2, x + 2, y + 2};
			MapRevealArea(&rect, gGameMap.width, gGameMap.height);
#if DUNE_PATCH > 102
			gLastMapShroudChecksum = GetMapShroudChecksum();
#endif
		}
		if (targetKind == eObjectKindUnit) {
			ModelAddBullet(side, bullet, 0, buildingIndex, sourceX, sourceY,
				targetX, targetY, targetIndex, targetSide);
		} else {
			ModelAddBullet(side, bullet, 0, buildingIndex, sourceX, sourceY,
				targetX, targetY, kNoPoolIndex, -1);
		}
		building->firingCountdown = gBuildingTemplateAttributes[building->type].rateOfFire;
	} else {
		BuildingTurnBarrelTowards(building, facing);
	}
}

// 0x00496480
bf UnitAcquireAndShoot(TUnit *unit, u1 side, u2 unitIndex, u1 *targetSide, u2 *targetIndex)
{
	TUnit *otherUnit;
	s4 x;
	s4 y;
	u1 enemySide;
	u2 enemyIndex;
	if (unit->firingCountdown != 0) {
		return true;
	}
	s1 primary = gUnitTemplateAttributes[unit->type].primaryWeapon;
	s1 secondary = gUnitTemplateAttributes[unit->type].secondaryWeapon;
	if (primary == kNoWeapon && secondary == kNoWeapon) {
		return false;
	}
	if (*targetIndex != kNoPoolIndex && *targetSide != side) {
		enemySide = *targetSide;
		enemyIndex = *targetIndex;
		TObject *target = &GetSide(*targetSide)->objectArray[*targetIndex];
		if (target == NULL) {
			return false;
		}
		if (target->recordKind == eObjectKindUnit) {
			otherUnit = &target->unit;
			x = otherUnit->x / kPositionOnePixel;
			y = otherUnit->y / kPositionOnePixel;
			if (CanUnitAttackTile(unit, x / kMapTilePixels, y / kMapTilePixels, false)) {
				UnitShootTarget(unit, side, unitIndex, x, y, enemySide, enemyIndex, eObjectKindUnit);
				return true;
			}
		} else if (target->recordKind == eObjectKindBuilding && gBuildingTemplateAttributes[target->building.type].behavior == eBuildingBehaviorTurret) {
			s4 tileX;
			s4 tileY;
			GetBuildingInRange(unit->blockFromX, unit->blockFromY, &target->building, &tileX, &tileY);
			if (CanUnitAttackTile(unit, tileX, tileY, false)) {
				UnitShootTarget(unit, side, unitIndex, TILE_TO_CENTER_PIXEL(tileX), TILE_TO_CENTER_PIXEL(tileY), enemySide, enemyIndex, eObjectKindBuilding);
				return true;
			}
		}
	}
	u4 centreX = TILE_TO_CENTER_PIXEL(unit->blockFromX);
	u4 centreY = TILE_TO_CENTER_PIXEL(unit->blockFromY);
	if (FindEnemyUnitInRange(centreX, centreY, side, 0, &x, &y, &enemySide, &enemyIndex,
		primary, secondary, false, true, true)) {
		*targetSide = enemySide;
		*targetIndex = enemyIndex;
		TUnit *enemy = GetUnit(enemySide, enemyIndex);
		if (enemy != NULL) {
			u1 occupantSide;
			u2 occupantIndex;
			if (gUnitTemplateAttributes[enemy->type].behavior == eUnitBehaviorSandworm && (otherUnit = GetUnitOnTile(x, y, &occupantSide, &occupantIndex, false)) != NULL) {
				return true;
			}
			UnitShootTarget(unit, side, unitIndex, x, y, enemySide, enemyIndex, eObjectKindUnit);
		}
		return true;
	}
	if (FindEnemyBuildingInRange(centreX, centreY, side, &x, &y, &enemySide, &enemyIndex,
		primary, secondary, true)) {
		*targetSide = enemySide;
		*targetIndex = enemyIndex;
		UnitShootTarget(unit, side, unitIndex, x, y, enemySide, enemyIndex, eObjectKindBuilding);
		return true;
	}
	return false;
}

// 0x00496790
bf BuildingAcquireAndShoot(TBuilding *building, u1 side, u2 buildingIndex,
	u1 *targetSide, u2 *targetIndex)
{
	s4 x;
	s4 y;
	u1 enemySide;
	u2 enemyIndex;
	s1 primary;
	s1 secondary;
	bf turretOnly = gAIArray[side].fIsAI == false;
	if (building->firingCountdown) {
		return false;
	}
	primary = gBuildingTemplateAttributes[building->type].primaryWeapon;
	secondary = gBuildingTemplateAttributes[building->type].secondaryWeapon;
	if (primary == kNoWeapon && secondary == kNoWeapon) {
		return false;
	}
	s4 sourceX = building->x / kPositionOnePixel + kMapTileCenterPixels;
	s4 sourceY = building->y / kPositionOnePixel + kMapTileCenterPixels - gBuildingTemplateAttributes[building->type].artHeight;
	if (*targetIndex != kNoPoolIndex && *targetSide != side) {
		enemySide = *targetSide;
		enemyIndex = *targetIndex;
		TObject *target = &GetSide(*targetSide)->objectArray[*targetIndex];
		if (target == NULL) {
			return false;
		}
		if (target->recordKind == eObjectKindUnit) {
			x = target->unit.x / kPositionOnePixel;
			y = target->unit.y / kPositionOnePixel;
			if (CanBuildingAttackTile(building, x / kMapTilePixels, y / kMapTilePixels, false)) {
				BuildingShootTarget(building, side, buildingIndex, x, y, enemySide, enemyIndex, eObjectKindUnit);
				return true;
			}
		} else if (target->recordKind == eObjectKindBuilding && gBuildingTemplateAttributes[target->building.type].behavior == eBuildingBehaviorTurret) {
			s4 tileX;
			s4 tileY;
			GetBuildingInRange(sourceX / kMapTilePixels, sourceY / kMapTilePixels, &target->building, &tileX, &tileY);
			if (CanBuildingAttackTile(building, tileX, tileY, false)) {
				BuildingShootTarget(building, side, buildingIndex, TILE_TO_CENTER_PIXEL(tileX), TILE_TO_CENTER_PIXEL(tileY),
					enemySide, enemyIndex, eObjectKindBuilding);
				return true;
			}
		}
	}
	if (FindEnemyUnitInRange(sourceX, sourceY, side, 0, &x, &y, &enemySide, &enemyIndex,
		primary, secondary, false, true, true)) {
		TUnit *target = GetUnit(enemySide, enemyIndex);
		if (target) {
			u1 occupantSide;
			u2 occupantIndex;
			if (gUnitTemplateAttributes[target->type].behavior == eUnitBehaviorSandworm && GetUnitOnTile(x, y, &occupantSide, &occupantIndex, false)) {
				return true;
			}
			BuildingShootTarget(building, side, buildingIndex, x, y, enemySide, enemyIndex, eObjectKindUnit);
		}
	} else if (FindEnemyBuildingInRange(sourceX, sourceY, side, &x, &y, &enemySide, &enemyIndex,
		primary, secondary, turretOnly)) {
		BuildingShootTarget(building, side, buildingIndex, x, y, enemySide, enemyIndex, eObjectKindBuilding);
	} else {
		return false;
	}
	*targetSide = enemySide;
	*targetIndex = enemyIndex;
	return true;
}

// 0x00496B00
bf AttackUnit(TUnit *unit, u1 side, u2 unitIndex)
{
	if (unit->enemyIndex == kNoPoolIndex) {
		if (unit->movementSteps) {
			MoveUnit(unit, side, unitIndex);
			return true;
		}
		if ((unit->flags & UFLAGS_BLOCKTOMARKED) &&
			(unit->blockFromX != unit->blockToX || unit->blockFromY != unit->blockToY)) {
			DebugFatal("Unit.CPP: AttackUnit", "Unit %d Side %d is waiting with 'To' and 'From' blocks different",
				unitIndex, side);
		}
		return false;
	}
	TSide *enemySide = GetSide(unit->enemySide);
	if (unit->enemyIndex >= kMaxUnitsPerSide) {
		DebugFatal("AttackUnit", "unit->enemyIndex >= kMaxUnitsPerSide");
	}
	TObject *targetObject = &enemySide->objectArray[unit->enemyIndex];
	if (!targetObject) {
		DebugFatal("AttackUnit", "Invalid obj");
	}
	TUnit *targetUnit = &targetObject->unit;
	if (targetUnit == NULL) {
		DebugFatal("AttackUnit", "Invalid targetUnit");
	}

	if (targetObject->recordKind != eObjectKindUnit || targetUnit->state == esDestroyed ||
		targetUnit->blockToX >= gGameMap.width || targetUnit->blockToY >= gGameMap.height) {
		if (unit->movementSteps) {
			MoveUnit(unit, side, unitIndex);
			return true;
		}
		if ((unit->flags & UFLAGS_BLOCKTOMARKED) &&
			(unit->blockFromX != unit->blockToX || unit->blockFromY != unit->blockToY)) {
			DebugFatal("Unit.CPP: AttackUnit (2)", "Unit %d Side %d is waiting with 'To' and 'From' blocks different",
				unitIndex, side);
		}
		return false;
	}
	if (CanUnitAttackTile(unit, targetUnit->blockFromX, targetUnit->blockFromY, false) && !unit->movementSteps) {
		if (unit->firingCountdown) {
			return true;
		}
		unit->targetX = unit->blockFromX;
		unit->targetY = unit->blockFromY;
		UnitShootTarget(unit, side, unitIndex, targetUnit->x / kPositionOnePixel, targetUnit->y / kPositionOnePixel,
			unit->enemySide, unit->enemyIndex, eObjectKindUnit);
		return true;
	}
	unit->targetX = targetUnit->blockToX;
	unit->targetY = targetUnit->blockToY;
	MoveUnit(unit, side, unitIndex);
	return true;
}

// 0x00496D10
bf AttackBuilding(TUnit *unit, u1 side, u2 unitIndex)
{
	if (unit->enemyIndex == kNoPoolIndex) {
		if (unit->movementSteps) {
			MoveUnit(unit, side, unitIndex);
			return true;
		}
		return false;
	}
	TSide *enemySide = GetSide(unit->enemySide);
	if (unit->enemyIndex >= kMaxUnitsPerSide) {
		DebugFatal("AttackUnit", "unit->enemyIndex >= kMaxUnitsPerSide");
	}
	TObject *targetObject = &enemySide->objectArray[unit->enemyIndex];
	if (!targetObject) {
		DebugFatal("AttackBuilding", "Invalid obj");
	}
	TBuilding *targetBuilding = &targetObject->building;
	if (targetBuilding == NULL) {
		DebugFatal("AttackBuilding", "Invalid targetBuilding");
	}
	if (targetObject->recordKind != eObjectKindBuilding || targetBuilding->state == eBuildingStateDestroyed) {
		if (unit->movementSteps) {
			MoveUnit(unit, side, unitIndex);
			return true;
		}
		return false;
	}
	u4 pixelX = unit->x / kPositionOnePixel;
	u4 pixelY = unit->y / kPositionOnePixel;
	s4 tileX;
	s4 tileY;
	if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorEngineer || gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorSaboteur) {
		if (IsNearBuildingTile(pixelX, pixelY, targetBuilding, &tileX, &tileY) && !unit->movementSteps) {
			if (targetBuilding->flags & (BFLAGS_SELLBLOCKED | BFLAGS_SELLANIMATED | BFLAGS_SELLIMMEDIATE)) {
				UnitAdjustState(unit, esWaiting);
			} else if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorEngineer && !(targetBuilding->flags & BFLAGS_CAPTURABLE)) {
				UnitAdjustState(unit, esWaiting);
			} else if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorSaboteur && !(targetBuilding->flags & BFLAGS_SELECTABLE)) {
				UnitAdjustState(unit, esWaiting);
			} else {
				RemoveUnitTileData(unit);
				unit->targetX = tileX;
				unit->targetY = tileY;
				UnitAdjustState(unit, esInfiltrating);
				unit->flags |= UFLAGS_REMOVEDFROMOCCUPANCY;
				targetBuilding->flags |= BFLAGS_SELLBLOCKED;
				UnitEndConcealment(unit);
			}
			return true;
		}
		GetBuildingInRange(pixelX / kMapTilePixels, pixelY / kMapTilePixels, targetBuilding, &tileX, &tileY);
		unit->targetX = tileX;
		unit->targetY = tileY;
		MoveUnit(unit, side, unitIndex);
		return true;
	} else {
		u4 canAttack = CanUnitAttackBuilding(unit, targetBuilding, &tileX, &tileY);
		if (canAttack && !unit->movementSteps) {
			if (unit->firingCountdown) {
				return true;
			}
			unit->targetX = unit->blockToX;
			unit->targetY = unit->blockToY;
			tileX = TILE_TO_CENTER_PIXEL(tileX);
			tileY = TILE_TO_CENTER_PIXEL(tileY);
			UnitShootTarget(unit, side, unitIndex, tileX, tileY, unit->enemySide, unit->enemyIndex, eObjectKindBuilding);
			return true;
		}
		GetBuildingInRange(pixelX / kMapTilePixels, pixelY / kMapTilePixels, targetBuilding, &tileX, &tileY);
		unit->targetX = tileX;
		unit->targetY = tileY;
		MoveUnit(unit, side, unitIndex);
		return true;
	}
}

// 0x00496FF0
bf AttackUnitTile(TUnit *unit, u1 side, u2 unitIndex)
{
	if (!unit->movementSteps && CanUnitAttackTile(unit, unit->targetX, unit->targetY, false)) {
		if (unit->firingCountdown) {
			return true;
		}
		s4 targetX = TILE_TO_CENTER_PIXEL(unit->targetX);
		s4 targetY = TILE_TO_CENTER_PIXEL(unit->targetY);
		if (unit->blockFromX == unit->targetX && unit->blockFromY == unit->targetY) {
			return false;
		}
		UnitShootTarget(unit, side, unitIndex, targetX, targetY, kNoSideIndex, -1, 0);
		return true;
	}
	MoveUnit(unit, side, unitIndex);
	return true;
}

// 0x00497090
bf BuildingAttackTile(TBuilding *building, u1 side, u2 buildingIndex)
{
	if (!CanBuildingAttackTile(building, building->targetX, building->targetY, false) || building->firingCountdown) return true;
	BuildingShootTarget(building, side, buildingIndex, TILE_TO_CENTER_PIXEL(building->targetX), TILE_TO_CENTER_PIXEL(building->targetY), kNoSideIndex, -1, 0);
	return true;
}

// 0x004970F0
bf IsInRange(u2 x1, u2 y1, u2 x2, u2 y2, u2 range)
{
	if (range * range >= (x1 - x2) * (x1 - x2) + (y1 - y2) * (y1 - y2)) {
		return true;
	}
	return false;
}

// 0x00497140
bf CanBuildingAttackTile(TBuilding *building, u1 x, u1 y, bf airborne)
{
	s1 primary = gBuildingTemplateAttributes[building->type].primaryWeapon;
	s1 secondary = gBuildingTemplateAttributes[building->type].secondaryWeapon;
	if (primary == kNoWeapon) {
		return false;
	}
	u2 sourceX = building->x / kPositionOnePixel + kMapTileCenterPixels;
	u2 sourceY = building->y / kPositionOnePixel - gBuildingTemplateAttributes[building->type].artHeight + kMapTileCenterPixels;
	u2 targetX = TILE_TO_CENTER_PIXEL(x);
	u2 targetY = TILE_TO_CENTER_PIXEL(y);
	bf primaryAirborne = gBulletTemplateAttributes[primary].antiAircraft;
	u4 primaryRange = gBulletTemplateAttributes[primary].range;
	bf secondaryAirborne;
	u4 secondaryRange;
	if (secondary != kNoWeapon) {
		secondaryAirborne = gBulletTemplateAttributes[secondary].antiAircraft;
		secondaryRange = gBulletTemplateAttributes[secondary].range;
	} else {
		secondaryAirborne = false;
		secondaryRange = 0;
	}
	u4 range;
	if (airborne) {
		if (!primaryAirborne && !secondaryAirborne) {
			return false;
		}
		if (!primaryAirborne) {
			range = secondaryRange;
		} else if (!secondaryAirborne) {
			range = primaryRange;
		} else {
			range = max(secondaryRange, primaryRange);
		}
	} else {
		range = max(primaryRange, secondaryRange);
	}
	return IsInRange(sourceX, sourceY, targetX, targetY, range);
}

// 0x00497270
bf CanUnitAttackTile(TUnit *unit, u1 x, u1 y, bf airborne)
{
	if (unit->movementSteps) {
		DebugFatal("CanUnitAttackTile", "unit->pos.steps not zero");
	}
	s1 primary = gUnitTemplateAttributes[unit->type].primaryWeapon;
	s1 secondary = gUnitTemplateAttributes[unit->type].secondaryWeapon;
	if (primary == kNoWeapon) {
		return false;
	}
	s4 sourceX = TILE_TO_CENTER_PIXEL(unit->blockFromX);
	s4 sourceY = TILE_TO_CENTER_PIXEL(unit->blockFromY);
	u2 targetX = TILE_TO_CENTER_PIXEL(x);
	u2 targetY = TILE_TO_CENTER_PIXEL(y);
	bf primaryAirborne = gBulletTemplateAttributes[primary].antiAircraft;
	u4 primaryRange = gBulletTemplateAttributes[primary].range;
	bf secondaryAirborne;
	u4 secondaryRange;
	if (secondary != kNoWeapon) {
		secondaryAirborne = gBulletTemplateAttributes[secondary].antiAircraft;
		secondaryRange = gBulletTemplateAttributes[secondary].range;
	} else {
		secondaryAirborne = false;
		secondaryRange = 0;
	}
	u4 range;
	if (airborne) {
		if (!primaryAirborne && !secondaryAirborne) {
			return false;
		}
		if (!primaryAirborne) {
			range = secondaryRange;
		} else if (!secondaryAirborne) {
			range = primaryRange;
		} else {
			range = max(secondaryRange, primaryRange);
		}
	} else {
		range = max(primaryRange, secondaryRange);
	}
	return IsInRange(sourceX, sourceY, targetX, targetY, range);
}

// 0x00497390
void GetBuildingInRange(s4 x, s4 y, TBuilding *building, s4 *tileX, s4 *tileY)
{
	u4 occupancy = gBuildingTemplateAttributes[building->type].occupancyMask;
	u4 bestDistance = 0;
	s4 firstX = building->x / kPositionOnePixel + kMapTileCenterPixels;
	s4 firstY = building->y / kPositionOnePixel + kMapTileCenterPixels - gBuildingTemplateAttributes[building->type].artHeight;
	firstX /= kMapTilePixels;
	firstY /= kMapTilePixels;
	u4 bit = 1;
	s4 currentX;
	s4 currentY;
	u4 distance;
	for (s4 row = 0; row < kBuildingFootprintSide; row++) {
		for (s4 column = 0; column < kBuildingFootprintSide; column++) {
			if (occupancy & bit) {
				currentX = firstX + column;
				currentY = firstY + row;
				distance = (currentX - x) * (currentX - x) + (currentY - y) * (currentY - y);
				/// #BUG Zero distance doubles as "no candidate", so a later, farther tile can replace a perfect match.
				if (distance < bestDistance || !bestDistance) {
					*tileX = currentX;
					*tileY = currentY;
					bestDistance = distance;
				}
			}
			bit <<= 1;
		}
	}
}

// 0x00497490
bf IsBuildingInRange(TBuilding *building, TBuilding *target, s4 *tileX, s4 *tileY)
{
	/// #BUG closestX and closestY stay uninitialized when GetBuildingInRange finds no tile.
	s4 closestX;
	s4 closestY;
	s4 x = building->x / kPositionOnePixel + kMapTileCenterPixels;
	s4 y = building->y / kPositionOnePixel - gBuildingTemplateAttributes[building->type].artHeight + kMapTileCenterPixels;
	GetBuildingInRange(x / kMapTilePixels, y / kMapTilePixels,
		target, &closestX, &closestY);
	*tileX = closestX;
	*tileY = closestY;
	return CanBuildingAttackTile(building, closestX, closestY, false);
}

// 0x00497530
bf IsBuildingInRange(TBuilding *building, TBuilding *target)
{
	s4 tileX;
	s4 tileY;
	return IsBuildingInRange(building, target, &tileX, &tileY);
}

// 0x00497550
bf CanUnitAttackBuilding(TUnit *unit, TBuilding *building, s4 *tileX, s4 *tileY)
{
	if (unit->movementSteps) {
		DebugFatal("CanUnitAttackBuilding", "unit->pos.steps not zero");
	}
	s4 closestX;
	s4 closestY;
	u4 x = unit->x / kPositionOnePixel;
	u4 y = unit->y / kPositionOnePixel;
	GetBuildingInRange(x / kMapTilePixels, y / kMapTilePixels, building, &closestX, &closestY);
	*tileX = closestX;
	*tileY = closestY;
	return CanUnitAttackTile(unit, closestX, closestY, false);
}

// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x80032E48
bf CanUnitAttackBuilding(TUnit *unit, TBuilding *building)
{
	s4 tileX;
	s4 tileY;
	return CanUnitAttackBuilding(unit, building, &tileX, &tileY);
}

// 0x004975D0
bf BuildingAttackUnit(TBuilding *building, u1 side, u2 buildingIndex)
{
	TSide *enemySide = GetSide(building->enemySide);
	if (building->enemyIndex == kNoPoolIndex) {
		return false;
	}
	if (building->enemyIndex >= kMaxUnitsPerSide) {
		DebugFatal("AttackUnit", "unit->enemyIndex >= kMaxUnitsPerSide");
	}
	TObject *targetObject = &enemySide->objectArray[building->enemyIndex];
	if (!targetObject || targetObject->recordKind != eObjectKindUnit || targetObject->unit.state == esDestroyed) {
		return false;
	}
	TUnit *targetUnit = &targetObject->unit;
#if DUNE_PATCH <= 102
	if (CanBuildingAttackTile(building, targetUnit->blockFromX, targetUnit->blockFromY, targetUnit->flags & UFLAGS_AIRBORNE)) {
#else
	if (CanBuildingAttackTile(building, targetUnit->blockFromX, targetUnit->blockFromY, (targetUnit->flags & UFLAGS_AIRBORNE) > 0)) {
#endif
		if (building->firingCountdown) {
			return true;
		}
		BuildingShootTarget(building, side, buildingIndex, targetUnit->x / kPositionOnePixel, targetUnit->y / kPositionOnePixel,
			building->enemySide, building->enemyIndex, eObjectKindUnit);
		return true;
	}
	return false;
}

// 0x004976B0
bf BuildingAttackBuilding(TBuilding *building, u1 side, u2 buildingIndex)
{
	TSide *enemySide = GetSide(building->enemySide);
	if (building->enemyIndex == kNoPoolIndex) {
		return false;
	}
	if (building->enemyIndex >= kMaxUnitsPerSide) {
		DebugFatal("AttackUnit", "unit->enemyIndex >= kMaxUnitsPerSide");
	}
	TObject *targetObject = &enemySide->objectArray[building->enemyIndex];
	if (!targetObject) {
		return false;
	}
	if (targetObject->recordKind != eObjectKindBuilding) {
		return false;
	}
	if (targetObject->building.state == eBuildingStateDestroyed) {
		return false;
	}
	s4 x;
	s4 y;
	if (IsBuildingInRange(building, &targetObject->building, &x, &y)) {
		if (!building->firingCountdown) {
			x = TILE_TO_CENTER_PIXEL(x);
			y = TILE_TO_CENTER_PIXEL(y);
			BuildingShootTarget(building, side, buildingIndex, x, y, building->enemySide, building->enemyIndex, eObjectKindBuilding);
		}
	} else {
		DebugFatal("AttackUnit", "Building out of range - should never happen");
	}
	return true;
}

// 0x004977A0
void BuildingEvacuateCrew(TBuilding *building, u1 side)
{
	if (!(gBuildingTemplateAttributes[building->type].flags & BTFLAGS_SELECTABLE) || (building->flags & BFLAGS_SOLD)) {
		return;
	}
	building->flags |= BFLAGS_CREWEVACUATIONATTEMPTED;
	s4 tile[2];
	tile[0] = (s2)(POSITION_TO_TILE(building->x));
	tile[1] = (s2)((building->y / kPositionOnePixel - gBuildingTemplateAttributes[building->type].artHeight) / kMapTilePixels);
	u4 infantryType = 0;
	while (!gUnitTemplateAttributes[infantryType].isInfantry) {
		infantryType++;
		if (infantryType >= kMaxAllowableUnitTypes) {
			return;
		}
	}
	u4 occupied = gBuildingTemplateAttributes[building->type].occupancyMask;
	u4 cost = GetBuildingCost(building->type, 0, side);
	u4 count = cost / 3 / GetUnitCost(infantryType, side);
	u4 survivors = min(count, 4);
	u4 attempts = 0;
	u1 cell;
	u1 x;
	u1 y;
	u1 targetX;
	u1 targetY;
	bf found;
	for (u1 i = 0; i < survivors; i++) {
		do {
#line SOURCE_LINE(3441, 3459, 3461) SOURCE_FILE(unit.cpp)
			cell = Random(__FILE__, __LINE__) & 15;
#line 1856 SOURCE_FILE(unit.cpp)
			targetX = x = (cell & 3) + tile[0];
			targetY = y = (cell >> 2) + tile[1];
			found = FindBestPositionForCrew(&targetX, &targetY, side);
			attempts++;
		} while ((!(occupied & (1 << cell)) || !found || (gGameMap.map[x + gCellRows[y]].flags & CFLAGS_ARRIVALBLOCKEDMASK)) && attempts < 20);
		if (attempts < 20) {
			ModelAddUnit(side, infantryType, x, y, targetX, targetY, 0, 0);
		}
	}
}

// 0x004979A0
bf FindBestPositionForCrew(u1 *x, u1 *y, u1 side)
{
	u1 oldX = *x;
	u1 oldY = *y;

	s4 startY = max(*y - 1, 0);
	s4 endY = min(*y + 2, gGameMap.height - 1);
	s4 startX = max(*x - 1, 0);
	s4 endX = min(*x + 2, gGameMap.width - 1);

	u1 column;
	u4 flags;
	for (u1 row = startY; row < endY; row++) {
		for (column = startX; column < endX; column++) {
			flags = gGameMap.map[column + gCellRows[row]].flags;
			if (!(flags & CFLAGS_DEPLOYOCCUPIEDMASK)) {
				if (flags & CFLAGS_DRIVEABLE) {
					*x = column;
					*y = row;
#line SOURCE_LINE(3501, 3519, 3521) SOURCE_FILE(unit.cpp)
					if (Random(__FILE__, __LINE__) & 1) {
#line 1890 SOURCE_FILE(unit.cpp)
						return true;
					}
				}
			}
		}
	}
	if (*x != oldX || *y != oldY) {
		return true;
	}
	return false;
}

// 0x00497AF0
bf RequestUnitsClearTile(TUnit *excludedUnit, u1 unusedSide, u1 tileX, u1 tileY)
{
	u1 occupantSide;
	u2 index;
	if (!GetUnitOnTile(tileX * kMapTilePixels, tileY * kMapTilePixels, &occupantSide, &index, false)) {
		return false;
	}
	index = kNoPoolIndex;
	TUnit *unit;
	do {
		unit = GetNextUnitOnTile(tileX, tileY, occupantSide, &index);

		if (UnitCanMove(unit, 0) && unit->state != esMoving && unit != excludedUnit) {
			UnitAdjustState(unit, esClearingTile);
		}
	} while (unit);
	return true;
}

static inline TSideQueueEntry *GetQueueEntry(TSideQueueEntry *queue, s1 index)
{
	return &queue[index];
}

#if DUNE_PATCH <= 102
static inline u4 GetTargetDistanceSquared(TUnit *unit)
#else
static inline s4 GetTargetDistanceSquared(TUnit *unit)
#endif
{
	return (unit->blockFromX - unit->targetX) * (unit->blockFromX - unit->targetX) + (unit->blockFromY - unit->targetY) * (unit->blockFromY - unit->targetY);
}

static inline void ReturnToSavedTarget(TUnit *unit)
{
	unit->targetX = unit->savedTargetX;
	unit->targetY = unit->savedTargetY;
}

// 0x00497B90
bf UpdateUnit(TUnit *unit, u1 side, u2 index)
{
	if (unit == NULL) {
		DebugFatal("Unit.cpp", "Invalid unit, NULL");
	}
	if (unit->state == esDummyState) {
		DebugFatal("Unit.cpp", "Invalid unit state, esDummyState");
	}
	bf infantry = gUnitTemplateAttributes[unit->type].isInfantry;
	if (infantry && (gGameMap.map[unit->blockFromX + gCellRows[unit->blockFromY]].flags & (u4)CFLAGS_HASUNIT)) {
		unit->flags |= (u4)UFLAGS_INFANTRYONVEHICLETILE;
		CheckUnitCrushContacts(unit, side, index);
	} else {
		unit->flags &= ~UFLAGS_INFANTRYONVEHICLETILE;
	}
	if (infantry) {
		UnitAdvanceInfantryAnimation(unit);
	}
	if ((unit->flags & (u4)UFLAGS_REGENERATESHEALTH) && 2 * (us4)unit->health < (us4)gUnitTemplateAttributes[unit->type].hitPoints && !(gGameTicks & 3)) {
		unit->health++;
	}
	TSide *owner = GetSide(side);
	if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorSaboteur && !(gGameTicks & 15)) {
		if (unit->flags & UFLAGS_CANCONCEAL) {
			if (unit->behaviorData) {
				if (unit->behaviorData > kSaboteurConcealmentDrain) {
					unit->behaviorData -= kSaboteurConcealmentDrain;
				} else {
					unit->behaviorData = 0;
				}
			} else if (unit->flags & (u4)UFLAGS_STEALTH) {
				unit->flags &= ~UFLAGS_CANCONCEAL;
				UnitEndConcealment(unit);
			}
		} else if (unit->behaviorData < kSaboteurConcealmentLimit) {
			unit->behaviorData++;
		}
	}
	if (unit->firingCountdown) {
		unit->firingCountdown--;
	}
	UnitUpdateConcealment(unit, side);
	if (unit->damageSourceIndex != kNoPoolIndex) {
		switch (GetSide(unit->damageSourceSide)->objectArray[unit->damageSourceIndex].recordKind) {
		case eObjectKindUnit:
			if (GetSide(unit->damageSourceSide)->objectArray[unit->damageSourceIndex].unit.state == esDestroyed) {
				unit->damageSourceIndex = kNoPoolIndex;
			}
			break;
		case eObjectKindBuilding:
			if (GetSide(unit->damageSourceSide)->objectArray[unit->damageSourceIndex].building.state == eBuildingStateDestroyed) {
				unit->damageSourceIndex = kNoPoolIndex;
			}
			break;
		default:
			DebugFatal("Unit.cpp", "Attacked by strange type (%d)", GetSide(unit->damageSourceSide)->objectArray[unit->damageSourceIndex].recordKind);
			break;
		}
	}

	TObject *targetObject;
	if (gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorCarryall && unit->enemyIndex != kNoPoolIndex) {
		switch (GetSide(unit->enemySide)->objectArray[unit->enemyIndex].recordKind) {
		case eObjectKindUnit: {
			targetObject = &GetSide(unit->enemySide)->objectArray[unit->enemyIndex];
			TUnit *enemy = &targetObject->unit;
			if (enemy->state == esDestroyed || ((enemy->flags & (u4)(UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_TRANSPORTATTACHED | UFLAGS_STEALTH)) && gDiplomacy[side][unit->enemySide]) ||
				((enemy->flags & (u4)UFLAGS_TRANSPORTATTACHED) && !(enemy->flags & (u4)UFLAGS_AIRBORNE))) {
				unit->enemyIndex = kNoPoolIndex;
			}
			break;
		}
		case eObjectKindBuilding:
			if (GetSide(unit->enemySide)->objectArray[unit->enemyIndex].building.state == eBuildingStateDestroyed) {
				unit->enemyIndex = kNoPoolIndex;
			}
			break;
		default:
			unit->enemyIndex = kNoPoolIndex;
			break;
		}
	}

	if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorFrigate) {
		owner = GetSide(side);
	}
	if (index >= kMaxUnitsPerSide) {
		DebugFatal("UpdateUnit", "myIndex >= kMaxUnitsPerSide");
	}
	if (unit->smokeCountdown && !gUnitTemplateAttributes[unit->type].isInfantry) {
		if ((us4)unit->health > (us4)(gUnitTemplateAttributes[unit->type].hitPoints / 2)) {
			unit->smokeCountdown = 0;
		} else {
#line SOURCE_LINE(3751, 3769, 3771) SOURCE_FILE(unit.cpp)
			if (!((gGameTicks + (Random(__FILE__, __LINE__) & 1)) & 3)) {
				ModelAddExplosion(side, gTemplateGroupIDs.smoke3Explosion, unit->x / kPositionOnePixel + (u2)((Random(__FILE__, __LINE__) & 7) - 4), unit->y / kPositionOnePixel + (u2)((Random(__FILE__, __LINE__) & 3) - 2), unit->height, 0, 0, 0, 0);
#line 2040 SOURCE_FILE(unit.cpp)
			}
			if (!(gGameTicks & 3)) {
				unit->smokeCountdown--;
			}
		}
	}
	if ((index & 7) == (gGameTicks & 7) && !(unit->flags & (u4)UFLAGS_AIRBORNE)) {
		if (unit->blockFromX == POSITION_TO_TILE(unit->x) && unit->blockFromY == POSITION_TO_TILE(unit->y)) {
			unit->blockFromAge = min(unit->blockFromAge + 1, 255);
		} else {
			unit->blockFromAge = 0;
		}
	}
	if (unit->flags & (u4)UFLAGS_DAMAGEDTHISTICK) {
		unit->activityAge = 0;
		unit->flags &= ~UFLAGS_DAMAGEDTHISTICK;
		if (IsDeviatedUnitOldSidePresent(unit)) {
			if (unit->deliveryOrDeviationData < 30) {
				unit->deliveryOrDeviationData = 0;
			} else {
				unit->deliveryOrDeviationData -= 30;
			}
		}
	} else if ((index & 7) == (gGameTicks & 7) && !(unit->flags & (u4)UFLAGS_TRANSPORTATTACHED)) {
		unit->activityAge = min(255, unit->activityAge + 1);
		if (unit->activityAge > 100) {
			unit->flags &= ~UFLAGS_PROTECTIONREQUESTED;
		}
		if ((unit->flags & (u4)UFLAGS_DEVIATED) && IsDeviatedUnitOldSidePresent(unit)) {
			if (!unit->deliveryOrDeviationData) {
				if (!UnitTouchesBuildingCell(unit) && !(unit->flags & (u4)UFLAGS_REMOVEDFROMOCCUPANCY)) {
					unit->flags &= ~UFLAGS_DEVIATED;
					unit->flags |= UFLAGS_DEVIATIONREGROUPPENDING;
					if (side != unit->oldSide) {
						TransferUnitToSide(side, unit->oldSide, index, false);
					}
				}
			} else {
				unit->deliveryOrDeviationData--;
			}
		}
	}
	if (unit->flags & UFLAGS_HASFIRED) {
		unit->firingAge = 0;
		unit->flags &= ~UFLAGS_HASFIRED;
	} else if ((index & 7) == (gGameTicks & 7)) {
		unit->firingAge = min(255, unit->firingAge + 1);
	}
	u1 exitX, exitY;
	u1 foundSide, otherSide;
	u2 foundIndex, otherIndex;
	POINT from, next;
	u1 validX, validY;
	s4 pixelX, pixelY;
	TBuilding *building;
	u4 tileFlags;
	TUnit *otherUnit;
	s1 freeQueueIndex, queueIndex;
	s4 explosion;
	u4 i;

	switch (unit->state) {
	case esWaiting: {
		if ((unit->flags & UFLAGS_BLOCKTOMARKED) && (unit->blockFromX != unit->blockToX || unit->blockFromY != unit->blockToY)) {
			DebugFatal("Unit.CPP", "Unit %d Side %d is waiting with 'To' and 'From' blocks different", index, side);
		}
		if (gUnitTemplateAttributes[unit->type].isInfantry) {
			UnitSetInfantryAnimation(unit, 0);
		}
		if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorDeathHand) {
			UnitAdjustState(unit, esMoving);
		}
		u1 behavior = gUnitTemplateAttributes[unit->type].behavior;
		if (behavior == eUnitBehaviorBird) {
#line SOURCE_LINE(3872, 3890, 3892) SOURCE_FILE(unit.cpp)
			unit->targetX = Random(__FILE__, __LINE__) % gGameMap.width;
			unit->targetY = Random(__FILE__, __LINE__) % gGameMap.height;
#line 2118 SOURCE_FILE(unit.cpp)
			UnitAdjustState(unit, esMoving);
		} else if (behavior == eUnitBehaviorCarryall || behavior == eUnitBehaviorFrigate) {
			if (unit->flags & (u4)UFLAGS_TEMPORARYAIRCRAFT) {
				if ((unit->flags & (u4)UFLAGS_TRANSPORTATTACHED) && !(unit->flags & UFLAGS_LEAVINGMAP)) {
					if (unit->blockToX == unit->targetX && unit->blockToY == unit->targetY) {
						UnitAdjustState(unit, esCarrierLanding);
					} else {
						UnitAdjustState(unit, esMoving);
					}
					break;
				} else if (!(unit->flags & (u4)UFLAGS_PICKUPASSIGNED)) {
					unit->targetX = unit->blockToX;
					unit->targetY = unit->blockToY;
					s2 mapX = unit->targetX;
					s2 mapY = unit->targetY;
					GetFacingRelativeToMap(&mapX, &mapY, 0);
					unit->targetX = mapX;
					unit->targetY = mapY;
					UnitAdjustState(unit, esMoving);
				}
			} else if (unit->flags & (u4)UFLAGS_TRANSPORTATTACHED) {
				queueIndex = unit->behaviorData;
				if (unit->blockToX == owner->queue[queueIndex].toX && unit->blockToY == owner->queue[queueIndex].toY) {
					UnitAdjustState(unit, esCarrierLanding);
				} else {
					unit->flags &= ~UFLAGS_PICKUPASSIGNED;
					unit->targetX = owner->queue[queueIndex].toX;
					unit->targetY = owner->queue[queueIndex].toY;
					UnitAdjustState(unit, esMoving);
				}
			} else if (unit->flags & (u4)UFLAGS_PICKUPASSIGNED) {
				UnitAdjustState(unit, esCarrierLanding);
			} else {
				queueIndex = owner->FindPickupQueuePos(unit);
				if (queueIndex == kNoQueuePosition) {
					if ((gGameTicks & 7) == (index & 7)) {
						unit->barrelFacing = (unit->barrelFacing + 1) % kFacingCount;
					}
					UnitUpdateAircraft(unit, side, index, true);
				} else {
					unit->targetX = owner->queue[queueIndex].fromX;
					unit->targetY = owner->queue[queueIndex].fromY;
					unit->enemyIndex = owner->queue[queueIndex].unitIndex;
					unit->carriedUnitResumeState = owner->queue[queueIndex].resumeState;
					unit->behaviorData = queueIndex;
					owner->queue[queueIndex].status = eSidePickupQueueCarrierAssigned;
					owner->queue[queueIndex].carrierIndex = index;
					UnitAdjustState(unit, esMoving);
					unit->flags |= (u4)UFLAGS_PICKUPASSIGNED;
				}
			}
		}
		if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorHarvester) {
			if (gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags & (u4)kMapCellSpiceMask) {
				UnitAdjustState(unit, esHarvestSearch);
			}
		} else if ((index % kTargetScanPeriod == (gGameTicks & (kTargetScanPeriod - 1)) || unit->enemyIndex != kNoPoolIndex) && !UnitIsConcealed(unit)) {
			if (!UnitAcquireAndShoot(unit, side, index, &unit->enemySide, &unit->enemyIndex)) {
				UnitUpdateIdleBarrel(unit);
			}
		}
		break;
	}
	case esCarrierRising:
		if (unit->height < kAircraftHeightPixels * kPositionOnePixel) {
			unit->height += kPositionOnePixel;
		} else {
			UnitAdjustState(unit, esWaiting);
		}
		break;
	case esCarrierLanding: {
		if (unit->flags & (u4)UFLAGS_TEMPORARYAIRCRAFT) {
			if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorFrigate) {
				if (GetSide(side)->primaryStarport == kNoPoolIndex && !(unit->flags & UFLAGS_LEAVINGMAP)) {
					unit->flags |= UFLAGS_LEAVINGMAP;
					unit->flags &= ~UFLAGS_PICKUPASSIGNED;
					unit->speed = gUnitTemplateAttributes[unit->type].speed;
					UnitAdjustState(unit, esCarrierRising);
					break;
				}
				if (GetSide(side)->primaryStarport != kNoPoolIndex && !(unit->flags & UFLAGS_LEAVINGMAP)) {
					u1 starportX = POSITION_TO_TILE(GetSide(side)->objectArray[GetSide(side)->primaryStarport].building.x) + 1;
					u1 starportY = POSITION_TO_TILE(GetSide(side)->objectArray[GetSide(side)->primaryStarport].building.y) - 2;
					if (starportX != unit->blockToX || starportY != unit->blockToY) {
						UnitAdjustState(unit, esCarrierRising);
						unit->speed = gUnitTemplateAttributes[unit->type].speed;
						unit->targetX = starportX;
						unit->targetY = starportY;
						break;
					}
				}
			}
			POINT target;
			target.x = unit->targetX;
			target.y = unit->targetY;
			if (unit->height != 10 * kPositionOnePixel && gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorCarryall &&
				!CanUnitUseSquare(target, unit, side, ePathRouteStrictOccupancy)) {
				FindWalkableAndDriveableTile(&unit->targetX, &unit->targetY, kCarrierLandingSearchRadius);
				UnitAdjustState(unit, esCarrierRising);
			} else {
				if (unit->height > 10 * kPositionOnePixel) {
					unit->height -= kPositionOnePixel;
				} else if (!UnitDeliverPayload(unit, side)) {
					if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorFrigate) {
						GetSide(side)->fStarportDeliveryPending = false;
						GetSide(side)->ClearRefund();
					}
					UnitAdjustState(unit, esCarrierRising);
					unit->flags &= ~(UFLAGS_PICKUPASSIGNED | UFLAGS_TRANSPORTATTACHED);
					unit->flags |= UFLAGS_LEAVINGMAP;
					if (gAIArray[side].fIsAI == true) { /// #BUG A failed delivery lookup becomes index 255 in the 32-group array.
						gAIArray[side].fGroups[(u1)gAIArray[side].FindGroupForDelivery(unit->blockFromAge)].flags |= (u4)AIGROUPFLAGS_RESTARTPENDING;
						gAIArray[side].fGroups[(u1)gAIArray[side].FindGroupForDelivery(unit->blockFromAge)].operationMode = GetSide(side)->deliveries[unit->blockFromAge].deployAction;
					}
				}
			}
		} else {
			u1 &targetY = unit->targetY; // FORCED: unit->targetY
			queueIndex = unit->behaviorData;
			if (GetQueueEntry(GetSide(side)->queue, queueIndex)->status == eSidePickupQueueReleasePending && !(unit->flags & (u4)UFLAGS_TRANSPORTATTACHED)) {
				unit->flags &= ~UFLAGS_PICKUPASSIGNED;
				UnitAdjustState(unit, esCarrierRising);
				break;
			}
			if (unit->enemyIndex == kNoPoolIndex) {
				DebugFatal("Unit.cpp", "EnemyIndex out of range (1)");
			}
			if (unit->flags & (u4)UFLAGS_TRANSPORTATTACHED) {
				POINT target;
				target.x = unit->targetX;
				target.y = targetY;
				if (!CanUnitUseSquare(target, unit, side, ePathRouteStrictOccupancy) && !(unit->flags & (u4)UFLAGS_TEMPORARYAIRCRAFT)) {
					FindWalkableAndDriveableTile(&unit->targetX, &targetY, kCarrierLandingSearchRadius);
					owner->queue[queueIndex].toX = unit->targetX;
					owner->queue[queueIndex].toY = targetY;
					UnitAdjustState(unit, esCarrierRising);
					break;
				}
			}
			if (unit->height != kAircraftHeightPixels * kPositionOnePixel || (unit->flags & (u4)UFLAGS_TRANSPORTATTACHED) || UnitStepFacing(owner->objectArray[unit->enemyIndex].unit.facing, unit)) {
				if (unit->height > 10 * kPositionOnePixel) {
					unit->height -= kPositionOnePixel;
				} else if (!(unit->flags & (u4)UFLAGS_TEMPORARYAIRCRAFT)) {
					if (unit->flags & (u4)UFLAGS_TRANSPORTATTACHED) {
						if (unit->enemyIndex == kNoPoolIndex) {
							DebugFatal("Unit.CPP", "EnemyIndex out of range (2)");
						}
						otherUnit = &owner->objectArray[unit->enemyIndex].unit;
						otherUnit->flags &= ~UFLAGS_TRANSPORTATTACHED;
						otherUnit->height = 0;
						UnitAdjustState(&owner->objectArray[unit->enemyIndex].unit, unit->carriedUnitResumeState);
						gGameMap.map[gCellRows[otherUnit->blockFromY] + otherUnit->blockFromX].flags &= ~kMapCellSideMask;
						gGameMap.map[gCellRows[otherUnit->blockFromY] + otherUnit->blockFromX].flags |= side | (u4)CFLAGS_HASUNIT;
						if (gUnitTemplateAttributes[otherUnit->type].isInfantry) {
							gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~kMapCellInfantrySideMask;
							gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags |= side << kMapCellInfantrySideShift;
						}
						owner->queue[unit->behaviorData].status = eSidePickupQueueFree;
						unit->flags &= ~UFLAGS_TRANSPORTATTACHED;
						UnitAdjustState(unit, esCarrierRising);
					} else {
						if (unit->enemyIndex == kNoPoolIndex) {
							DebugFatal("Unit.CPP", "EnemyIndex out of range (3)");
						}
						otherUnit = &owner->objectArray[unit->enemyIndex].unit;
						if (!(otherUnit->flags & (u4)UFLAGS_TRANSPORTATTACHED) && otherUnit->state == esAwaitingPickup) {
							if ((otherUnit->blockFromX != otherUnit->blockToX || otherUnit->blockFromY != otherUnit->blockToY) && (otherUnit->flags & UFLAGS_BLOCKTOMARKED)) {
								DebugFatal("UpdateUnit", "unit has blockTo (%d,%d) and blockFrom (%d,%d) different", otherUnit->blockFromX, otherUnit->blockFromY, otherUnit->blockToX, otherUnit->blockToY);
							}
							gGameMap.map[gCellRows[otherUnit->blockFromY] + otherUnit->blockFromX].flags &= ~CFLAGS_HASUNIT;
							if (gGameMap.map[gCellRows[otherUnit->blockFromY] + otherUnit->blockFromX].flags & (u4)CFLAGS_INFANTRYSLOTS) {
								gGameMap.map[gCellRows[otherUnit->blockFromY] + otherUnit->blockFromX].flags &= ~kMapCellSideMask;
								gGameMap.map[gCellRows[otherUnit->blockFromY] + otherUnit->blockFromX].flags |= (gGameMap.map[gCellRows[otherUnit->blockFromY] + otherUnit->blockFromX].flags >> kMapCellInfantrySideShift) & (u4)kMapCellSideMask;
							}
							if (otherUnit->flags & UFLAGS_BLOCKTOMARKED) {
								DebugFatal("UpdateUnit", "Unit has UFLAGS_BLOCKTOMARKED when being picked up");
							}
							unit->flags |= UFLAGS_TRANSPORTATTACHED;
							unit->flags &= ~UFLAGS_UNKNOWN04000000;
							otherUnit->selectedGroup = false;
							otherUnit->flags |= (u4)UFLAGS_TRANSPORTATTACHED;
							UnitAdjustState(otherUnit, esBeingCarried);
							owner->queue[unit->behaviorData].status = eSidePickupQueueTransporting;
						} else {
							unit->flags |= UFLAGS_LEAVINGMAP;
							unit->flags &= ~UFLAGS_PICKUPASSIGNED;
						}
						UnitAdjustState(unit, esCarrierRising);
					}
				}
			}
		}
		break;
	}
	case esGuarding: {
		if (unit->enemyIndex != kNoPoolIndex && !unit->movementSteps) {
			TObject *enemyObject = &GetSide(unit->enemySide)->objectArray[unit->enemyIndex];
			u4 kind = enemyObject->recordKind;
			if (kind == eObjectKindUnit) {
				if ((u4)((unit->x - enemyObject->unit.x) / kMapTilePixels / kPositionOnePixel * ((unit->x - enemyObject->unit.x) / kMapTilePixels / kPositionOnePixel) +
					(unit->y - enemyObject->unit.y) / kMapTilePixels / kPositionOnePixel * ((unit->y - enemyObject->unit.y) / kMapTilePixels / kPositionOnePixel)) < 36 && gUnitTemplateAttributes[enemyObject->unit.type].behavior != eUnitBehaviorSandworm) {
					if (!(enemyObject->unit.flags & (u4)(UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED))) {
						AttackUnit(unit, side, index);
					} else if (!unit->firingCountdown) {
						UnitShootTarget(unit, side, index, enemyObject->unit.x / kPositionOnePixel, enemyObject->unit.y / kPositionOnePixel, unit->enemySide, unit->enemyIndex, kind);
					}
				} else {
					unit->enemyIndex = kNoPoolIndex;
					unit->enemySide = kNoSideIndex;
				}
			} else if (kind == eObjectKindBuilding) {
				AttackBuilding(unit, side, index);
			}
			break;
		}
		u2 targetX = TILE_TO_CENTER_PIXEL(unit->savedTargetX);
		u2 targetY = TILE_TO_CENTER_PIXEL(unit->savedTargetY);
		if (unit->movementSteps) {
			ReturnToSavedTarget(unit);
			MoveUnit(unit, side, index);
			break;
		}
		if (index % kTargetScanPeriod == (gGameTicks & (kTargetScanPeriod - 1)) || unit->enemyIndex != kNoPoolIndex) {
			if (!UnitAcquireAndShoot(unit, side, index, &unit->enemySide, &unit->enemyIndex)) {
				if (FindEnemyUnitInRange(targetX, targetY, side, 192, &pixelX, &pixelY, &otherSide, &otherIndex,
					gUnitTemplateAttributes[unit->type].primaryWeapon, gUnitTemplateAttributes[unit->type].secondaryWeapon, false, false, true)) {
					unit->enemySide = otherSide;
					if (otherSide > kMaxSides) {
						DebugFatal("Model.cpp", "EnemySide > kMaxSides");
					}
					unit->enemyIndex = otherIndex;
					AttackUnit(unit, side, index);
				} else {
					ReturnToSavedTarget(unit);
					unit->routeCount = 0;
					if (!MoveUnit(unit, side, index)) {
						if (gUnitTemplateAttributes[unit->type].isInfantry) {
							UnitSetInfantryAnimation(unit, 0);
						}
						if (!(unit->flags & UFLAGS_CANCONCEAL) && !UnitAcquireAndShoot(unit, side, index, &unit->enemySide, &unit->enemyIndex)) {
							UnitUpdateIdleBarrel(unit);
						}
					}
				}
			} else {
				MoveUnit(unit, side, index);
			}
		} else {
			MoveUnit(unit, side, index);
		}
		break;
	}
	case esAttackingUnit:
		if (unit->movementSteps) {
			MoveUnit(unit, side, index);
			break;
		}
		if (!AttackUnit(unit, side, index)) {
			UnitAdjustState(unit, esMoving);
			unit->oldState = kUnitOldStateUnset;
			unit->enemyIndex = kNoPoolIndex;
		}
		break;
	case esAttackingBuilding:
		if (unit->movementSteps) {
			MoveUnit(unit, side, index);
			break;
		}
		if (!AttackBuilding(unit, side, index)) {
			UnitAdjustState(unit, esMoving);
			unit->oldState = kUnitOldStateUnset;
			unit->enemyIndex = kNoPoolIndex;
		}
		break;
	case esAttackingTile:
		if (!AttackUnitTile(unit, side, index)) {
			UnitAdjustState(unit, esWaiting);
		}
		break;
	case esStateDelay:
		if (unit->behaviorData) {
			unit->behaviorData--;
		} else {
			UnitAdjustState(unit, esWaiting);
		}
		break;
	case esMoving:
		if (unit->flags & (u4)UFLAGS_DEATHHANDMISSILE) {
			if (!UnitUpdateDeathHand(unit, side, index)) {
				UnitAdjustState(unit, esDestroyed);
			}
		} else if (unit->flags & (u4)UFLAGS_AIRBORNE) {
			if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorFrigate && (unit->flags & (u4)UFLAGS_TRANSPORTATTACHED) && owner->primaryStarport != kNoPoolIndex) {
				owner->objectArray[owner->primaryStarport].building.flags |= (u4)BFLAGS_ANIMATIONONCE;
			}
			if ((unit->flags & (u4)UFLAGS_PICKUPASSIGNED) != 0) {
				queueIndex = unit->behaviorData;
				if (GetSide(side)->queue[queueIndex].status == eSidePickupQueueReleasePending && !(unit->flags & (u4)UFLAGS_TRANSPORTATTACHED)) {
					unit->flags &= ~UFLAGS_PICKUPASSIGNED;
					UnitAdjustState(unit, esWaiting);
					break;
				}
			}
			if (!UnitUpdateAircraft(unit, side, index, false)) UnitAdjustState(unit, esWaiting);
		} else if (!MoveUnit(unit, side, index)) {
			if (unit->oldState == kUnitOldStateUnset || unit->oldState == esMoving || unit->oldState == esAwaitingPickup) {
				UnitAdjustState(unit, esWaiting);
			} else {
				UnitAdjustState(unit, unit->oldState);
			}
		}
		break;
	case esMovingSimple: {
		if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorCarryall) {
			UnitAdjustState(unit, esWaiting);
			break;
		}
		u1 *tile = &unit->targetX;
		next.x = tile[0];
		next.y = tile[1];
		TUnit *obstacle = GetUnitOnTile(unit->targetX * kMapTilePixels, unit->targetY * kMapTilePixels, &foundSide, &foundIndex, false);
		if (obstacle != NULL) {
			if (side == foundSide) {
				if (gUnitTemplateAttributes[obstacle->type].isInfantry && gUnitTemplateAttributes[unit->type].isInfantry) {
					if (GetFreeInfantrySlotMask(gGameMap.map[gCellRows[unit->targetY] + unit->targetX].flags)) {
						obstacle = NULL;
					} else if (unit->blockToX == unit->targetX && unit->blockToY == unit->targetY) {
						obstacle = NULL;
					}
				}
			} else if (gDiplomacy[side][foundSide] && CanUnitUseSquare(next, unit, side, ePathRouteStrictOccupancy)) {
				obstacle = NULL;
			}
		}
		if (obstacle != NULL && obstacle != unit) {
			if (!gDiplomacy[side][foundSide]) {
				RequestUnitsClearTile(unit, side, unit->targetX, unit->targetY);
			}
		} else if (!MoveUnitSimple(unit, side, true, true)) {
			if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorHarvester) {
				UnitAdjustState(unit, esHarvestSearch);
			} else {
				UnitAdjustState(unit, esWaiting);
			}
		}
		if (!unit->movementSteps && !UnitTouchesBuildingCell(unit)) {
			if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorHarvester) {
				UnitAdjustState(unit, esHarvestSearch);
			} else {
				UnitAdjustState(unit, esWaiting);
			}
		}
		break;
	}
	case esClearingTile: {
		if (unit->movementSteps) {
			MoveUnit(unit, side, index);
			break;
		}
		from.x = unit->blockFromX;
		from.y = unit->blockFromY;
		if (TryFindFreeAdjacentSquare(from, unit, side, &next, ePathRouteStrictOccupancy)) {
			s4 oldState = unit->oldState;
			unit->targetX = next.x;
			unit->targetY = next.y;
			if (oldState == esGuarding) {
				unit->savedTargetX = unit->targetX;
				unit->savedTargetY = unit->targetY;
			}
			if (MoveUnit(unit, side, index)) {
				if (unit->flags & UFLAGS_BLOCKTOMARKED) {
					UnitAdjustState(unit, esMoving);
				}
				break;
			}
		} else {
			bf displaced = false;
			u4 direction = 0;
			do {
				next = GetNextSquareInDirection(from, direction);
				s4 x = next.x * kMapTilePixels, y = next.y * kMapTilePixels;
				TUnit *neighbor = GetUnitOnTile(x, y, &foundSide, &foundIndex, false);
				if (neighbor != NULL && !gDiplomacy[side][foundSide] && UnitCanMove(neighbor, 0)) {
					s4 state = neighbor->state;
					if (state != esMoving && state != esLeavingBuilding && state != esHarvestApproach && state != esClearingTile) {
						UnitAdjustState(neighbor, esClearingTile);
						displaced = true;
					}
				}
				direction += kFacingGridStep;
			} while (direction < kFacingCount);
			if (displaced) {
				break;
			}
		}
		if (unit->oldState == kUnitOldStateUnset || unit->oldState == esAwaitingPickup) {
			UnitAdjustState(unit, esWaiting);
		} else {
			UnitAdjustState(unit, unit->oldState);
		}
		break;
	}
	case esAttackTileOnRoute: {
		if (unit->movementSteps) {
			MoveUnit(unit, side, index);
			break;
		}
		tileFlags = gGameMap.map[gCellRows[unit->targetY] + unit->targetX].flags;
		if ((tileFlags & (u4)CFLAGS_DEPLOYOCCUPIEDMASK) && (tileFlags & (u4)kMapCellSideMask) != side) {
			AttackUnitTile(unit, side, index);
		} else {
			ReturnToSavedTarget(unit);
			unit->routeMode = ePathRouteStrictOccupancy;
			UnitAdjustState(unit, unit->oldState);
		}
		break;
	}
	case esHarvestApproach:
		if (!MoveUnit(unit, side, index)) {
			UnitAdjustState(unit, esHarvestSearch);
		} else {
			if (GetTargetDistanceSquared(unit) > gMissionVariables.harvesterDriveDistance &&
				!unit->movementSteps && !(unit->flags & UFLAGS_BLOCKTOMARKED)) {
				freeQueueIndex = GetSide(side)->GetFreeQueuePos(unit);
				if (freeQueueIndex != kNoQueuePosition && GetSide(side)->AddToQueue(unit, index, freeQueueIndex, 100, unit->state)) {
					UnitAdjustState(unit, esAwaitingPickup);
				}
			}
		}
		break;
	case esHarvestSearch: {
		if (unit->stateDelay) {
			unit->stateDelay--;
			break;
		}
		if (unit->behaviorData >= 7) {
			UnitAdjustState(unit, esRefineryApproach);
			break;
		}
		exitX = unit->blockFromX;
		exitY = unit->blockFromY;
		if (FindDenseSpiceNeighbor(&exitX, &exitY)) {
			next.x = exitX;
			next.y = exitY;
			if (CanUnitUseSquare(next, unit, side, ePathRouteStrictOccupancy)) {
				unit->targetX = exitX;
				unit->targetY = exitY;
				unit->savedTargetX = exitX;
				unit->savedTargetY = exitY;
				UnitAdjustState(unit, esHarvestApproach);
				break;
			}
			otherUnit = GetUnitOnTile(exitX * kMapTilePixels, exitY * kMapTilePixels, &foundSide, &foundIndex, false);
			if (otherUnit != NULL && gUnitTemplateAttributes[otherUnit->type].behavior != eUnitBehaviorHarvester) {
				unit->targetX = exitX;
				unit->targetY = exitY;
				unit->savedTargetX = exitX;
				unit->savedTargetY = exitY;
				UnitAdjustState(unit, esHarvestApproach);
				break;
			}
			UnitAdjustState(unit, esHarvestApproach);
			break;
		}
		unit->savedTargetX = exitX;
		unit->savedTargetY = exitY;
		u4 flags = gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags;
		if ((flags & (u4)kMapCellSpiceMask) != 0) {
			tileFlags = flags & (u4)kMapCellSpiceMask;
			switch (tileFlags) {
			case eMapSpiceLevel1:
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~kMapCellSpiceMask;
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].tileIndex =
#line SOURCE_LINE(4933, 4953, 4955) SOURCE_FILE(unit.cpp)
					gHarvestedSandTiles[Random(__FILE__, __LINE__) &
#line 2594 SOURCE_FILE(unit.cpp)
						(ARRAY_SIZE(gHarvestedSandTiles) - 1)];
				if (gBitsPerPixel == eImageBitDepthRGB16) {
					SetPixelOnRadar16(unit->blockFromX, unit->blockFromY, gRadarSandColor16);
				} else {
					SetPixelOnRadar8(unit->blockFromX, unit->blockFromY, gRadarSandColor8);
				}
				break;
			case eMapSpiceLevel2:
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~kMapCellSpiceMask;
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags |= eMapSpiceLevel1;
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].tileIndex = kSparseSpiceTile;
				break;
			case eMapSpiceLevel3:
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~kMapCellSpiceMask;
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags |= eMapSpiceLevel2;
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].tileIndex = kSparseSpiceTile;
				break;
			case eMapSpiceLevel4:
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~kMapCellSpiceMask;
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags |= eMapSpiceLevel3;
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].tileIndex = kDenseSpiceTile;
				break;
			case eMapSpiceLevel5:
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~kMapCellSpiceMask;
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags |= eMapSpiceLevel4;
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].tileIndex = kDenseSpiceTile;
				break;
			case eMapSpiceLevel6:
			case eMapSpiceLevel7:
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~kMapCellSpiceMask;
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags |= eMapSpiceLevel2;
				gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].tileIndex = kDenseSpiceTile;
				break;
			}
			RECT region = {unit->blockFromX - 1, unit->blockFromY - 1, unit->blockFromX + 2, unit->blockFromY + 2};
			UpdateSpiceInRegion(&region);
			unit->stateDelay = gMissionVariables.harvestLoadSpiceDelay;
			unit->behaviorData++;
			u1 facing = unit->facing / kFacingGridStep;
			s4 x = unit->x / kPositionOnePixel;
			s4 y = unit->y / kPositionOnePixel;
			if (gTemplateGroupIDs.harvesterDust[facing] < kMaxAllowableExplosionTypes) {
				ModelAddExplosion(side, gTemplateGroupIDs.harvesterDust[facing], x, y, 0, 0, 0, 0, 0);
			}
		} else if (FindHarvesterSpiceTarget(unit, side, &exitX, &exitY)) {
			unit->targetX = exitX;
			unit->targetY = exitY;
			unit->savedTargetX = exitX;
			unit->savedTargetY = exitY;
			UnitAdjustState(unit, esHarvestApproach);
		} else if (unit->behaviorData) {
			UnitAdjustState(unit, esRefineryApproach);
		} else {
			UnitAdjustState(unit, esWaiting);
		}
		break;
	}
	case esRefineryApproach: {
		building = GetBuilding(side, unit->refineryIndex);
		if (building != NULL && gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorRefinery) {
			exitX = POSITION_TO_TILE(building->x);
			exitY = (building->y / kPositionOnePixel - gBuildingTemplateAttributes[building->type].artHeight) / kMapTilePixels;
			exitX += gBuildingTemplateAttributes[building->type].entryOrBarrelOffsetX;
			exitY += gBuildingTemplateAttributes[building->type].entryOrBarrelOffsetY;
			unit->targetX = exitX;
			unit->targetY = exitY;
			MoveUnit(unit, side, index);
			if ((unit->blockFromX == exitX && unit->blockFromY == exitY) ||
				((unit->flags & UFLAGS_BLOCKTOMARKED) && unit->blockToX == exitX && unit->blockToY == exitY)) {
				unit->animationFrame = 0;
				UnitAdjustState(unit, esHarvesterOpening);
			}
			TUnit *obstacle = GetUnitOnTile(exitX * kMapTilePixels, exitY * kMapTilePixels, &foundSide, &foundIndex, false);
			if (obstacle != NULL && UnitCanMove(obstacle, 0) && (obstacle->state == esWaiting || obstacle->state == esGuarding) && !gDiplomacy[side][foundSide]) {
				UnitAdjustState(obstacle, esClearingTile);
			}
		} else {
			building = (TBuilding *)FindNearestBuildingOfBehavior(unit->blockFromX, unit->blockFromY, side, eBuildingBehaviorRefinery, &exitX, &exitY);
			if (building != NULL) {
				unit->targetX = exitX;
				unit->targetY = exitY;
				unit->refineryIndex = building->objectIndex;
				if (!MoveUnit(unit, side, index)) {
					unit->animationFrame = 0;
					UnitAdjustState(unit, esHarvesterOpening);
				}
			} else if (unit->movementSteps) {
				MoveUnit(unit, side, index);
			} else {
				UnitAdjustState(unit, esWaiting);
			}
		}
		if (GetTargetDistanceSquared(unit) > gMissionVariables.harvesterDriveDistance &&
			!unit->movementSteps && !(unit->flags & UFLAGS_BLOCKTOMARKED)) {
			freeQueueIndex = GetSide(side)->GetFreeQueuePos(unit);
			if (freeQueueIndex != kNoQueuePosition && GetSide(side)->AddToQueue(unit, index, freeQueueIndex, 100, unit->state)) {
				UnitAdjustState(unit, esAwaitingPickup);
			}
		}
		break;
	}
	case esHarvesterOpening:
		if (unit->movementSteps) {
			MoveUnit(unit, side, index);
			break;
		}
		if (!unit->behaviorData) {
			UnitAdjustState(unit, esHarvesterClosing);
			break;
		}
		building = GetBuilding(side, unit->refineryIndex);
		if (building != NULL && gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorRefinery) {
			exitX = POSITION_TO_TILE(building->x);
			exitY = (building->y / kPositionOnePixel - gBuildingTemplateAttributes[building->type].artHeight) / kMapTilePixels;
			exitX += gBuildingTemplateAttributes[building->type].entryOrBarrelOffsetX;
			exitY += gBuildingTemplateAttributes[building->type].entryOrBarrelOffsetY;
			if (unit->blockFromX == exitX && unit->blockFromY == exitY) {
				if (!UnitTurnTowards(unit, ePathGridFacingSouthEast)) {
					if (unit->stateDelay) {
						unit->stateDelay--;
					} else {
						unit->stateDelay = 5;
						unit->animationFrame++;
						if (unit->animationFrame >= gExplosionArtFrameCounts[gTemplateGroupIDs.harvesterExplosion] - 1) {
							UnitAdjustState(unit, esHarvesterUnloading);
							unit->stateDelay = gMissionVariables.harvestUnloadDelay;
						}
					}
				}
				break;
			}
		}
		UnitAdjustState(unit, esHarvesterClosing);
		break;
	case esHarvesterUnloading:
		if (unit->stateDelay) {
			unit->stateDelay--;
			break;
		}
		building = GetBuilding(side, unit->refineryIndex);
		if (building != NULL && gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorRefinery) {
			exitX = POSITION_TO_TILE(building->x);
			exitY = (building->y / kPositionOnePixel - gBuildingTemplateAttributes[building->type].artHeight) / kMapTilePixels;
			exitX += gBuildingTemplateAttributes[building->type].entryOrBarrelOffsetX;
			exitY += gBuildingTemplateAttributes[building->type].entryOrBarrelOffsetY;
			if (unit->blockFromX == exitX && unit->blockFromY == exitY) {
				unit->stateDelay = gMissionVariables.harvestUnloadDelay;
				if (unit->behaviorData) {
					GetSide(side)->AddSpiceDrip(gMissionVariables.harvestBlobValue);
					GetSide(side)->harvested += gMissionVariables.harvestBlobValue;
					unit->behaviorData--;
					if (gTemplateGroupIDs.refineryExplosion != kNoExplosion) {
						if (unit->refineryIndex == kNoPoolIndex) {
							DebugFatal("Unit.cpp", "refineryIndex out of range (1)");
						}
						TSide *refineryOwner = GetSide(side);
						targetObject = &refineryOwner->objectArray[unit->refineryIndex];
						TBuilding *refinery = &targetObject->building;
						ModelAddExplosion(side, gTemplateGroupIDs.refineryExplosion, gMissionVariables.refineryExplosionOffsetX + refinery->x / kPositionOnePixel,
							gMissionVariables.refineryExplosionOffsetY + refinery->y / kPositionOnePixel, 0, 0, 0, 0, 0);
					}
					break;
				}
			}
		}
		UnitAdjustState(unit, esHarvesterClosing);
		break;
	case esHarvesterClosing:
		if (unit->stateDelay) {
			unit->stateDelay--;
		} else {
			unit->stateDelay = 5;
			if (unit->animationFrame) {
				unit->animationFrame--;
			} else {
				if (FindHarvesterSpiceTarget(unit, side, &exitX, &exitY)) {
					unit->targetX = exitX;
					unit->targetY = exitY;
				} else {
					GetBestDriveOnTile(side, &unit->targetX, &unit->targetY);
				}
				UnitAdjustState(unit, esHarvestApproach);
			}
		}
		break;
	case esDestroyed:
#if DUNE_PATCH > 103
		if (unit->destructionCountdown == 46 && !strcmpi(gUnitResourceNames[unit->type], "Grenadier")) {
			DamageTiles(unit->blockFromX * kMapTilePixels, unit->blockFromY * kMapTilePixels, 0, 0x21, side, kNoPoolIndex, false);
		}
#endif
		if (unit->destructionCountdown <= 0) {
			if (unit->type >= kMaxAllowableUnitTypes) {
				DebugFatal("UpdateUnit", "Invalid unitType %d", unit->type);
			}
			if (unit->flags & (u4)UFLAGS_AIRBORNE) {
				ClearTileAirborneOccupancy(unit->blockFromX, unit->blockFromY);
			}
			if (!(unit->flags & (u4)(UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE))) {
				if (infantry) {
					gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~(CFLAGS_FIRSTINFANTRYSLOTMASK << unit->cellSlotFrom);
					if (unit->flags & UFLAGS_BLOCKTOMARKED) {
						gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags &= ~(CFLAGS_FIRSTINFANTRYSLOTMASK << unit->cellSlotTo);
					}
					return false;
				} else {
					u4 fromFlags = gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags;
					if (!(fromFlags & (u4)CFLAGS_HASUNIT)) {
						DebugFatal("UpdateUnit", "Error with unit code. BlockFrom (%d,%d) %x", unit->blockFromX, unit->blockFromY, fromFlags);
					}
					gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~CFLAGS_HASUNIT;
					if (gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags & (u4)CFLAGS_INFANTRYSLOTS) {
						gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~kMapCellSideMask;
						gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags |=
							(gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags >> kMapCellInfantrySideShift) & (u4)kMapCellSideMask;
					}
					if (unit->flags & UFLAGS_BLOCKTOMARKED) {
						u4 toFlags = gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags;
						if (!(toFlags & (u4)CFLAGS_HASUNIT)) {
							DebugFatal("UpdateUnit", "Error with unit code. BlockTo (%d,%d) %x", unit->blockToX, unit->blockToY, toFlags);
						}
						gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags &= ~CFLAGS_HASUNIT;
						if (gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags & (u4)CFLAGS_INFANTRYSLOTS) {
							gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags &= ~kMapCellSideMask;
							gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags |=
								(gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags >> kMapCellInfantrySideShift) & (u4)kMapCellSideMask;
						}
						return false;
					}
				}
			}
			return false;
		} else {
			unit->destructionCountdown--;
			if (unit->flags & (u4)UFLAGS_AIRBORNE) {
				if (unit->flags & (u4)UFLAGS_DEATHHANDMISSILE) {
					UnitUpdateDeathHand(unit, side, index);
				} else {
					UnitUpdateAircraft(unit, side, index, false);
				}
			}
		}
		break;
	case esAwaitingPickup: {
		TSide *queueOwner = GetSide(side);
		bf queued = false;
		for (i = 0; i < queueOwner->queueCount; i++) {
			if (queueOwner->queue[i].unitIndex == index && queueOwner->queue[i].status != eSidePickupQueueFree && queueOwner->queue[i].fromX == unit->blockFromX && queueOwner->queue[i].fromY == unit->blockFromY && !queued) {
				queued = true;
			}
		}
		if (!queued) {
			UnitAdjustState(unit, esWaiting);
		}
		unit->blockFromAge = 0;
		if (UnitIsConcealed(unit)) {
			UnitEndConcealment(unit);
		}
		if ((index % kTargetScanPeriod == (gGameTicks & (kTargetScanPeriod - 1)) || unit->enemyIndex != kNoPoolIndex) && !UnitIsConcealed(unit)) {
			UnitAcquireAndShoot(unit, side, index, &unit->enemySide, &unit->enemyIndex);
		}
		break;
	}
	case esBeingCarried:
		break;
	case esInfiltrating:
		if (MoveUnitSimple(unit, side, false, false)) {
			break;
		}
		if (unit->enemyIndex != kNoPoolIndex && (building = GetBuilding(unit->enemySide, unit->enemyIndex)) != 0 &&
			!(building->flags & (u4)(BFLAGS_SELLANIMATED | BFLAGS_SELLIMMEDIATE))) {
			if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorEngineer) {
				if (TransferBuildingToSide(unit->enemySide, side, unit->enemyIndex)) {
					GetSide(unit->enemySide)->buildingsLost++;
					GetSide(unit->enemySide);
					GetSide(side)->fBuildingsDestroyedByTypeAndSide[building->type][unit->enemySide]++;
					GetSide(side)->buildingsDestroyed++;
					GetSide(side)->fBuildingsBuilt++;
					if (gDiplomacy[unit->enemySide][side] == eSideDiplomacyNeutral) {
						MakeSidesHostile(unit->enemySide, side);
					}
					if (side == gSideId) {
						QueueHouseSound(HOUSE_SAMPLES("CAPTURE"), eQueuedSoundAvoidDuplicates, 0, 0);
					} else if (unit->enemySide == gSideId) {
						QueueHouseSound(HOUSE_SAMPLES("BUILDINGLOST"), eQueuedSoundAvoidDuplicates, 0, 0);
						QueueMessage(GetTextString(GetTextID("BuildingEngineered"), true), -1);
					}
				}
			} else {
				GetSide(unit->enemySide)->buildingsLost++;
				GetSide(unit->enemySide);
				GetSide(side)->fBuildingsDestroyedByTypeAndSide[building->type][unit->enemySide]++;
				GetSide(side)->buildingsDestroyed++;
				if (gDiplomacy[unit->enemySide][side] == eSideDiplomacyNeutral) {
					MakeSidesHostile(unit->enemySide, side);
				}
				DestroyBuilding(unit->enemySide, unit->enemyIndex, false);
				if (unit->enemySide == gSideId) {
					QueueHouseSound(HOUSE_SAMPLES("BUILDINGLOST"), eQueuedSoundAvoidDuplicates, 0, 0);
				}
			}
		}
		unit->flags |= (u4)UFLAGS_SKIPINFANTRYDRAW;
		UnitSetInfantryAnimation(unit, 0);
		GetSide(side)->unitsLost++;
		GetSide(side)->fUnitsLostByType[unit->type]++;
		DestroyUnit(side, index);
		break;
	case esRepairApproach: {
		building = GetBuilding(side, unit->repairPadIndex);
		if (building != NULL && gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorRepair) {
			exitX = POSITION_TO_TILE(building->x);
			exitY = (building->y / kPositionOnePixel - gBuildingTemplateAttributes[building->type].artHeight) / kMapTilePixels;
			exitX += gBuildingTemplateAttributes[building->type].entryOrBarrelOffsetX;
			exitY += gBuildingTemplateAttributes[building->type].entryOrBarrelOffsetY;
			unit->targetX = exitX;
			unit->targetY = exitY;
			if (!MoveUnit(unit, side, index)) {
				if (side == gSideId) {
					QueueHouseSound(HOUSE_SAMPLES("REPAIRUNIT"), eQueuedSoundRequireEmptyQueue, 0, 0);
				}
				if (side == gSideId && owner->GetRealMoney() == 0) {
					QueueHouseSound(HOUSE_SAMPLES("LOWMONEY"), eQueuedSoundAvoidDuplicates, 0, 0);
				}
				UnitAdjustState(unit, esRepairing);
				break;
			}
			if ((unit->blockFromX == exitX && unit->blockFromY == exitY) ||
				((unit->flags & UFLAGS_BLOCKTOMARKED) && unit->blockToX == exitX && unit->blockToY == exitY)) {
				if (side == gSideId) {
					QueueHouseSound(HOUSE_SAMPLES("REPAIRUNIT"), eQueuedSoundRequireEmptyQueue, 0, 0);
				}
				if (side == gSideId && owner->GetRealMoney() == 0) {
					QueueHouseSound(HOUSE_SAMPLES("LOWMONEY"), eQueuedSoundAvoidDuplicates, 0, 0);
				}
				UnitAdjustState(unit, esRepairing);
				break;
			}
		} else {
			building = (TBuilding *)FindNearestBuildingOfBehavior(unit->blockFromX, unit->blockFromY, side, eBuildingBehaviorRepair, &exitX, &exitY);
			if (building != NULL) {
				unit->targetX = exitX;
				unit->targetY = exitY;
				unit->repairPadIndex = building->objectIndex;
				if (!MoveUnit(unit, side, index)) {
					if (side == gSideId) {
						QueueHouseSound(HOUSE_SAMPLES("REPAIRUNIT"), eQueuedSoundRequireEmptyQueue, 0, 0);
					}
					if (side == gSideId && owner->GetRealMoney() == 0) {
						QueueHouseSound(HOUSE_SAMPLES("LOWMONEY"), eQueuedSoundAvoidDuplicates, 0, 0);
					}
					UnitAdjustState(unit, esRepairing);
					break;
				}
			} else if (unit->movementSteps) {
				MoveUnit(unit, side, index);
			} else {
				UnitAdjustState(unit, esWaiting);
			}
		}
		if (!unit->movementSteps && !(unit->flags & UFLAGS_BLOCKTOMARKED)) {
			if (GetTargetDistanceSquared(unit) > gMissionVariables.repairDriveDistance) {
				freeQueueIndex = GetSide(side)->GetFreeQueuePos(unit);
				if (freeQueueIndex != kNoQueuePosition && GetSide(side)->AddToQueue(unit, index, freeQueueIndex, 100, unit->state)) {
					UnitAdjustState(unit, esAwaitingPickup);
				}
			}
		}
		break;
	}
	case esRepairing: {
		if (unit->movementSteps) {
			MoveUnit(unit, side, index);
			break;
		}
		if (gUnitTemplateAttributes[unit->type].hitPoints == unit->health) {
			unit->oldState = esWaiting;
			if (side == gSideId) {
				QueueHouseSound(HOUSE_SAMPLES("UNITREPAIRED"), eQueuedSoundRequireEmptyQueue, 0, 0);
			}
			UnitAdjustState(unit, esLeavingBuilding);
			break;
		}
		if (!GetBuildingOnTile(unit->blockFromX, unit->blockFromY, &building, &otherSide, &otherIndex)) {
			UnitAdjustState(unit, esLeavingBuilding);
			break;
		}
		if (otherSide != side) {
			UnitAdjustState(unit, esLeavingBuilding);
			break;
		}
		u4 cost = GetUnitCost(unit->type, side) * gMissionVariables.unitRepairValue / gUnitTemplateAttributes[unit->type].hitPoints;
		u4 amount = max(1, cost / 2);
		if (owner->SpendMoney(amount, 0)) {
			building->flags |= (u4)BFLAGS_ANIMATIONONCE;
			unit->health += gMissionVariables.unitRepairValue;
			if ((us4)unit->health > (us4)gUnitTemplateAttributes[unit->type].hitPoints) {
				unit->health = gUnitTemplateAttributes[unit->type].hitPoints;
			} else if (side == gSideId) {
				if (owner->GetRealMoney() == 0) {
					if (!gTacticalData.lowMoneyWarningLatched) {
						gTacticalData.lowMoneyWarningLatched = true;
						QueueHouseSound(HOUSE_SAMPLES("LOWMONEY"), eQueuedSoundAvoidDuplicates, 0, 0);
					}
				} else if (owner->GetRealMoney() >= 100UL) {
					gTacticalData.lowMoneyWarningLatched = false;
				}
			}
		}
		break;
	}
	case esLeavingBuilding:
		if (unit->stateDelay) {
			unit->stateDelay--;
		}
		from.x = unit->blockFromX;
		from.y = unit->blockFromY;
		if (TryFindFreeAdjacentSquare(from, unit, side, &next, ePathRouteStrictOccupancy)) {
			unit->targetX = next.x;
			unit->targetY = next.y;
			UnitAdjustState(unit, esMovingSimple);
		} else if (!unit->stateDelay) {
#line SOURCE_LINE(5803, 5824, 5836) SOURCE_FILE(unit.cpp)
			exitX = unit->blockFromX + (u1)(Random(__FILE__, __LINE__) % 3 - 1);
			exitY = unit->blockFromY + (u1)(Random(__FILE__, __LINE__) % 3 - 1);
#line 3020 SOURCE_FILE(unit.cpp)
			TUnit *obstacle = GetUnitOnTile(exitX * kMapTilePixels, exitY * kMapTilePixels, &foundSide, &foundIndex, false);
			if (obstacle != NULL && obstacle != unit && !gDiplomacy[side][foundSide] && UnitCanMove(obstacle, 0)) {
				UnitAdjustState(obstacle, esClearingTile);
				unit->stateDelay = 50;
			}
		}
		break;
	case esSandwormMoving:
		if ((us4)unit->health < (us4)(gUnitTemplateAttributes[unit->type].hitPoints / 2)) {
			UnitAdjustState(unit, esSandwormSleeping);
			unit->stateDelay = gMissionVariables.sandWormShotSleep;
		} else if (!MoveUnit(unit, side, index)) {
			otherUnit = GetUnitOnTile(unit->blockFromX * kMapTilePixels, unit->blockFromY * kMapTilePixels, &foundSide, &foundIndex, false);
			if (otherUnit != NULL && !gUnitTemplateAttributes[otherUnit->type].isInfantry) {
				UnitAdjustState(otherUnit, esDestroyed);
				GetSide(foundSide)->unitsLost++;
				GetSide(foundSide)->fUnitsLostByType[otherUnit->type]++;
				unit->flags &= ~UFLAGS_STEALTH;
				unit->stateDelay = 50;
				UnitAdjustState(unit, esSandwormSearching);
				explosion = gUnitTemplateAttributes[unit->type].impactExplosion;
				PlaySoundAt(gExplosionAttributes[explosion].sound, POSITION_TO_TILE(unit->x), POSITION_TO_TILE(unit->y));
				if (foundSide == gSideId) {
					QueueHouseSound(HOUSE_SAMPLES("WORMATTACK"), eQueuedSoundAvoidDuplicates, 0, 0);
				}
				ModelAddExplosion(side, gUnitTemplateAttributes[unit->type].impactExplosion, unit->x / kPositionOnePixel, unit->y / kPositionOnePixel, 0, 0, 0, 0, 0);
				ModelAddExplosion(side, gUnitTemplateAttributes[unit->type].impactExplosion + 1, unit->x / kPositionOnePixel, unit->y / kPositionOnePixel, 0, 0, 0, 0, 0);
				unit->behaviorData++;
			} else {
				unit->flags &= ~UFLAGS_STEALTH;
				unit->stateDelay = 0;
				UnitAdjustState(unit, esSandwormSearching);
			}
		} else if (unit->routeMode != ePathRouteStrictOccupancy) {
			unit->flags &= ~UFLAGS_STEALTH;
			unit->routeMode = ePathRouteStrictOccupancy;
			unit->stateDelay = 0;
			from.x = unit->blockFromX;
			from.y = unit->blockFromY;
			if (TryFindFreeAdjacentSquare(from, unit, side, &next, ePathRouteStrictOccupancy)) {
				unit->targetX = next.x;
				unit->targetY = next.y;
			} else {
				UnitAdjustState(unit, esSandwormSleeping);
				unit->stateDelay = gMissionVariables.sandWormShotSleep;
			}
		} else if (!(unit->flags & (u4)UFLAGS_STEALTH) && (!unit->stepsMin || unit->movementSteps < 2 * unit->stepsMin)) {
			CreateParticles(unit->x / kPositionOnePixel, unit->y / kPositionOnePixel);
#line SOURCE_LINE(5926, 5947, 5959) SOURCE_FILE(unit.cpp)
			if (!(Random(__FILE__, __LINE__) % 80)) {
#line 3071 SOURCE_FILE(unit.cpp)
#line SOURCE_LINE(5928, 5949, 5961) SOURCE_FILE(unit.cpp)
				explosion = gTemplateGroupIDs.wormSwallow[Random(__FILE__, __LINE__) % 6];
#line 3074 SOURCE_FILE(unit.cpp)
				ModelAddExplosion(side, explosion, unit->x / kPositionOnePixel, unit->y / kPositionOnePixel, 0, 0, 0, 0, 0);
				if (unit->x / kPositionOnePixel >= gViewportX && unit->x / kPositionOnePixel <= gViewportX + gViewportWidth && unit->y / kPositionOnePixel >= gViewportY &&
					unit->y / kPositionOnePixel <= gViewportY + gViewportHeight &&
					(!gShroudEnabled || !gGameMap.map[unit->blockFromX + gCellRows[unit->blockFromY]].shroudIndex)) {
					QueueHouseSound(HOUSE_SAMPLES("WORMSIGN"), eQueuedSoundAvoidDuplicates, 2000, 0);
					if (!IsSoundPlaying(gExplosionAttributes[explosion].sound)) {
						PlaySoundAt(gExplosionAttributes[explosion].sound, POSITION_TO_TILE(unit->x), POSITION_TO_TILE(unit->y));
					}
				}
			}
		}
		break;
	case esSandwormSearching:
		if (unit->stateDelay) {
			unit->stateDelay--;
			break;
		}
		if (FindSandwormThumperTarget(unit->blockFromX, unit->blockFromY, &exitX, &exitY)) {

			if (FindSandwormOccupiedTileTarget(exitX, exitY, &validX, &validY)) {
				if (abs(exitX - validX) < 5 && abs(exitY - validY) < 5) {
					unit->targetX = validX;
					unit->targetY = validY;
				} else {
					unit->targetX = exitX;
					unit->targetY = exitY;
				}
			} else {
				unit->targetX = exitX;
				unit->targetY = exitY;
			}
		} else if (FindSandwormOccupiedTileTarget(unit->blockFromX, unit->blockFromY, &exitX, &exitY)) {
			if (unit->behaviorData >= gMissionVariables.sandWormAppetite) {
				UnitAdjustState(unit, esSandwormSleeping);
				unit->stateDelay = gMissionVariables.sandWormFedSleep;
				break;
			} else {
				unit->targetX = exitX;
				unit->targetY = exitY;
			}
		} else {
#line SOURCE_LINE(6018, 6039, 6051) SOURCE_FILE(unit.cpp)
			unit->targetX = Random(__FILE__, __LINE__) % gGameMap.width;
			unit->targetY = Random(__FILE__, __LINE__) % gGameMap.height;
#line 3119 SOURCE_FILE(unit.cpp)
		}
		UnitAdjustState(unit, esSandwormMoving);
		break;
	case esSandwormSleeping:
		unit->flags |= (u4)UFLAGS_STEALTH;
		if (unit->stateDelay > 0) {
			unit->barrelTurnCountdown++;
			if (unit->barrelTurnCountdown > 100) {
				unit->barrelTurnCountdown = 0;
				unit->stateDelay--;
			}
		} else {
			unit->health = gUnitTemplateAttributes[unit->type].hitPoints;
#line SOURCE_LINE(6047, 6068, 6080) SOURCE_FILE(unit.cpp)
			unit->targetX = Random(__FILE__, __LINE__) % gGameMap.width;
			unit->targetY = Random(__FILE__, __LINE__) % gGameMap.height;
#line 3136 SOURCE_FILE(unit.cpp)
			UnitAdjustState(unit, esSandwormMoving);
		}
		break;
	case esDeploying:
		if (unit->movementSteps) {
			ReturnToSavedTarget(unit);
			MoveUnit(unit, side, index);
		} else if (!UnitTurnTowards(unit, 29)) {
			i = 0;
			while (!(gBuildingTemplateAttributes[i].houseMask & (1 << gSideHouseIDs[side])) || gBuildingTemplateAttributes[i].behavior != eBuildingBehaviorConstruction) {
				i++;
				if (i > gBuildingTypeNum) {
					DebugFatal("UpdateUnit", "Cannot find correct construction yard");
				}
			}
			if (!CanDeployHere(unit->blockFromX, unit->blockFromY)) {
				unit->state = esWaiting;
				break;
			}
			gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~CFLAGS_HASUNIT;
			float healthRatio = (float)(s4)unit->health / gUnitTemplateAttributes[unit->type].hitPoints;
			u2 buildingIndex = ModelAddBuilding(side, i, unit->blockFromX - 1, unit->blockFromY - 1, false, false, false);
			if (side == gSideId) {
				PlaySoundAt(GetSampleID("S_BUILDUP"), unit->blockFromX, unit->blockFromY);
			}
			if (buildingIndex != kNoPoolIndex) {
				GetSide(side)->objectArray[buildingIndex].building.health = (s4)(gBuildingTemplateAttributes[i].hitPoints * healthRatio);
			}
			unit->flags |= (u4)(UFLAGS_SKIPINFANTRYDRAW | UFLAGS_REMOVEDFROMOCCUPANCY);
			UnitAdjustState(unit, esDestroyed);
		}
		break;
	case esDevastatorCountdown:
		if (unit->movementSteps) {
			ReturnToSavedTarget(unit);
			MoveUnit(unit, side, index);
		} else {
#line SOURCE_LINE(6153, 6174, 6186) SOURCE_FILE(unit.cpp)
			if (!(Random(__FILE__, __LINE__) % 3)) {
				ModelAddExplosion(side, gTemplateGroupIDs.devastatorSpark[Random(__FILE__, __LINE__) % 3], unit->x / kPositionOnePixel, unit->y / kPositionOnePixel, 0, 0, 0, 0, 0);
#line 3177 SOURCE_FILE(unit.cpp)
			}
			if (unit->behaviorData) {
				unit->behaviorData--;
			} else {
				UnitAdjustState(unit, esDestroyed);
				ModelAddExplosion(side, gTemplateGroupIDs.devastatorDeathExplosion, unit->x / kPositionOnePixel, unit->y / kPositionOnePixel, 0, 0, 0, 0, 0);
				GetSide(side)->unitsLost++;
				GetSide(side)->fUnitsLostByType[unit->type]++;
				DamageTiles(unit->x / kPositionOnePixel, unit->y / kPositionOnePixel, 6, gTemplateGroupIDs.devastatorBullet, side, index, false);
			}
		}
		break;
	case esThumping:
		if (unit->movementSteps) {
			ReturnToSavedTarget(unit);
			MoveUnit(unit, side, index);
		} else if (!UnitTurnTowards(unit, ePathGridFacingEast)) {
			if (!gUnitTemplateAttributes[unit->type].isInfantry) {
				DebugFatal("UNIT", "Invalid type for thumper");
			}
			UnitSetInfantryAnimation(unit, 8);
			if (unit->animationFrame == gInfantryAnimationFrames[unit->infantryAnimation].firstFrame + 1) {
				unit->behaviorData++;
				if (unit->behaviorData < kThumperCycleLimit) {
					unit->stateDelay = 0;
				} else {
					unit->behaviorData = 0;
					unit->stateDelay = 3;
				}
			}
			if (unit->animationFrame == gInfantryAnimationFrames[unit->infantryAnimation].firstFrame) {
				ModelAddExplosion(side, gTemplateGroupIDs.thumperPuffExplosion, unit->x / kPositionOnePixel, unit->y / kPositionOnePixel, 0, 0, 0, 0, 0);
				if ((unit->x / kPositionOnePixel >= gViewportX && unit->x / kPositionOnePixel <= gViewportX + gViewportWidth && unit->y / kPositionOnePixel >= gViewportY &&
					unit->y / kPositionOnePixel <= gViewportY + gViewportHeight &&
					(!gShroudEnabled || !gGameMap.map[unit->blockFromX + gCellRows[unit->blockFromY]].shroudIndex)) &&
					!IsSoundPlaying(gExplosionAttributes[gTemplateGroupIDs.thumperPuffExplosion].sound)) {
					PlaySoundAt(gExplosionAttributes[gTemplateGroupIDs.thumperPuffExplosion].sound, POSITION_TO_TILE(unit->x), POSITION_TO_TILE(unit->y));
				}
			}
		}
		break;
	default:
		DebugFatal("UpdateUnit", "Invalid unit state %d", unit->state);
		break;
	}
	if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorCarryall && !(unit->flags & (u4)UFLAGS_TEMPORARYAIRCRAFT) && (unit->flags & (u4)UFLAGS_TRANSPORTATTACHED)) {
		if (unit->enemyIndex == kNoPoolIndex) {
			DebugFatal("Unit.cpp", "enemyIndex out of raneg (5)");
		}
		if (owner->objectArray[unit->enemyIndex].unit.flags & (u4)UFLAGS_TRANSPORTATTACHED) {
			owner->objectArray[unit->enemyIndex].unit.blockToX = unit->blockToX;
			owner->objectArray[unit->enemyIndex].unit.blockToY = unit->blockToY;
			owner->objectArray[unit->enemyIndex].unit.blockFromX = unit->blockFromX;
			owner->objectArray[unit->enemyIndex].unit.blockFromY = unit->blockFromY;
			owner->objectArray[unit->enemyIndex].unit.x = unit->x;
			owner->objectArray[unit->enemyIndex].unit.movementSteps = 0;
			owner->objectArray[unit->enemyIndex].unit.y = unit->y;
			owner->objectArray[unit->enemyIndex].unit.height = unit->height;
			owner->objectArray[unit->enemyIndex].unit.facing = unit->facing;
			owner->objectArray[unit->enemyIndex].unit.barrelFacing = unit->barrelFacing;
			owner->objectArray[unit->enemyIndex].unit.height -= 10 * kPositionOnePixel;
		}
	}
	return true;
}

// 0x0049B7F0
bf UpdateBuilding(TBuilding *building, u1 side, u2 index)
{
	if (building->flags & BFLAGS_BUILDUPMASK) {
		if (building->flags & BFLAGS_BUILDUPACTIVE) {
			building->buildupFrame++;
			if (building->buildupFrame / 3 >= gBuildupArtFrames[gBuildingTemplateAttributes[building->type].buildupArt]) {
				building->flags &= ~BFLAGS_BUILDUPMASK;
			}
		} else {
			if (building->buildupFrame == 1 || (gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorConstruction && building->buildupFrame == 60)) {
				SetBuildingState(building, eBuildingStateDestroyed);
				building->flags |= BFLAGS_SELLIMMEDIATE;
			} else {
				building->buildupFrame--;
			}
		}
	} else if ((building->flags & BFLAGS_ANIMATIONSTATEMASK) && (building->flags & BFLAGS_HASANIMATION)) {
		if ((us4)building->health >= (us4)(gBuildingTemplateAttributes[building->type].hitPoints / 2)) {
			building->animationFrame++;
			if (building->animationFrame / gBuildingTemplateAttributes[building->type].animationSpeed >=
				gBuildingAnimationFrames[gBuildingTemplateAttributes[building->type].buildingAnimation]) {
				building->animationFrame = 0;
				if (building->flags & BFLAGS_ANIMATIONONCE) {
					building->flags &= ~BFLAGS_ANIMATIONONCE;
				}
			}
		}
	}
	if (building->firingCountdown) {
		building->firingCountdown--;
	}
	if (building->enemyIndex != kNoPoolIndex) {
		switch (GetSide(building->enemySide)->objectArray[building->enemyIndex].recordKind) {
		case eObjectKindUnit: {
			TUnit *target = GetUnit(building->enemySide, building->enemyIndex);
			if (target != NULL && (target->state == esDestroyed || (target->flags & (UFLAGS_SKIPINFANTRYDRAW | UFLAGS_STEALTH)) ||
				((target->flags & UFLAGS_TRANSPORTATTACHED) && !(target->flags & (u4)UFLAGS_AIRBORNE)))) {
				building->enemyIndex = kNoPoolIndex;
			}
			break;
		}
		case eObjectKindBuilding: {
			TBuilding *target = GetBuilding(building->enemySide, building->enemyIndex);
			if (target != NULL && target->state == eBuildingStateDestroyed) {
				building->enemyIndex = kNoPoolIndex;
			}
			break;
		}
		default:
			building->enemyIndex = kNoPoolIndex;
			break;
		}
	}
	if (!(building->flags & (u4)BFLAGS_CREWEVACUATIONATTEMPTED) && (building->flags & (u4)BFLAGS_SELLANIMATED) &&
		building->buildupFrame / 3 == gBuildingTemplateAttributes[building->type].buildupFramesToShow) {
		building->flags |= (u4)BFLAGS_CREWEVACUATIONPENDING;
	}
	if ((building->flags & (u4)BFLAGS_CREWEVACUATIONPENDING) && !(building->flags & (u4)BFLAGS_CREWEVACUATIONATTEMPTED)) {
		BuildingEvacuateCrew(building, side);
		building->flags &= ~(u4)BFLAGS_CREWEVACUATIONPENDING;
	}
	if ((us4)building->health > (us4)(gBuildingTemplateAttributes[building->type].hitPoints / 2) &&
		(building->flags & (u4)BFLAGS_HEALTHDECAY) && !(gGameTicks & 15)) {
		building->health--;
	}
	if ((building->flags & (u4)BFLAGS_SELLIMMEDIATE) && !(building->flags & (u4)BFLAGS_REFUNDONREMOVAL)) {
		SellBuildingImmediately(building, index, GetSide(side));
		return true;
	}
	if ((index & 7) == (gGameTicks & 7)) {
		building->activityAge = min(255, building->activityAge + 1);
	}
	if (building->flags & (u4)BFLAGS_DAMAGEDTHISTICK) {
		building->activityAge = 0;
		building->flags &= ~(u4)BFLAGS_DAMAGEDTHISTICK;
		if (building->activityAge > 100) {
			building->flags &= ~BFLAGS_PROTECTIONREQUESTED;
		}
	}
	if (building->smokeCountdown && (gBuildingTemplateAttributes[building->type].flags & (u4)BTFLAGS_SELECTABLE) &&
		building->state != eBuildingStateDestroyed && !(building->flags & (u4)BFLAGS_BUILDUPMASK)) {
		s4 art;
		TImage *image;
		for (u4 i = 0; i < gBuildingSmokeData[building->type].count; i++) {
			art = gBuildingTemplateAttributes[building->type].buildingArtIndex;
			image = gBuildingElements[art][0];
			if (image == NULL) {
				image = gBuildingDataImages[art];
			}
#line SOURCE_LINE(6450, 6471, 6483) SOURCE_FILE(unit.cpp)
			if (!((gGameTicks + (Random(__FILE__, __LINE__) & 1)) % gBuildingSmokeData[building->type].emissionInterval[i]) && (building->smokeMask & (1 << i))) {
#line 3336 SOURCE_FILE(unit.cpp)
				ModelAddExplosion(side, gBuildingSmokeData[building->type].explosion[i], building->x / kPositionOnePixel + gBuildingSmokeData[building->type].offsetX[i], building->y / kPositionOnePixel + gBuildingSmokeData[building->type].offsetY[i] - image->originalHeight, 0, 0, 0, 0, 0);
			}
#line SOURCE_LINE(6454, 6475, 6487) SOURCE_FILE(unit.cpp)
			if ((!(Random(__FILE__, __LINE__) & 0x7F) && building->smokeCountdown < 50) || (s4)building->health > (s4)(gBuildingTemplateAttributes[building->type].hitPoints / 2)) {
#line 3341 SOURCE_FILE(unit.cpp)
				building->smokeMask &= ~(1 << i);
			}
		}
		if (!(gGameTicks & 3)) {
			building->smokeCountdown--;
		}
	}
	switch (building->state) {
	case eBuildingStateIdle:
		if (gBuildingTemplateAttributes[building->type].primaryWeapon != kNoWeapon) {
			if (index % kTargetScanPeriod == (gGameTicks & (kTargetScanPeriod - 1)) || building->enemyIndex != kNoPoolIndex) {
				BuildingAcquireAndShoot(building, side, index, &building->enemySide, &building->enemyIndex);
				return true;
			}
		}
		break;
	case eBuildingStateAttackUnit:
		if (!BuildingAttackUnit(building, side, index)) {
			SetBuildingState(building, eBuildingStateIdle);
		}
		break;
	case eBuildingStateAttackBuilding:
		if (!BuildingAttackBuilding(building, side, index)) {
			SetBuildingState(building, eBuildingStateIdle);
		}
		break;
	case eBuildingStateAttackTile:
		BuildingAttackTile(building, side, index);
		return true;
	case eBuildingStateDestroyed:
		if (!(building->flags & BFLAGS_SUPPRESSDESTRUCTIONEFFECTS) && building->destructionCountdown == 25) {
			BuildingEvacuateCrew(building, side);
		}
		if (building->destructionCountdown <= 0) {
			if (gBuildingTemplateAttributes[building->type].logicalGroup == gTemplateGroupIDs.barrelGroup &&
				gTemplateGroupIDs.barrelBullet != kNoBullet) {
				DamageTiles(building->x / kPositionOnePixel, building->y / kPositionOnePixel, 0, gTemplateGroupIDs.barrelBullet, side, kNoPoolIndex, false);
			}
			GetSide(side)->RemovePrimaryBuilding(building->type, index);
			if (!(building->flags & BFLAGS_SUPPRESSDESTRUCTIONEFFECTS)) {
				RemoveBuildingAndSkirt(building->type, POSITION_TO_TILE(building->x),
					(building->y / kPositionOnePixel - gBuildingTemplateAttributes[building->type].artHeight) / kMapTilePixels, side);
			}
			return false;
		}
		building->destructionCountdown--;
		return true;
	default:
		DebugFatal("UpdateUnit", "Invalid building state %d", building->state);
		break;
	}
	return true;
}

// 0x0049BE60
bf UpdateBullet(TBullet *bullet, u1 side)
{
	bf impact = false;
	s4 targetX;
	s4 targetY;
	s4 targetHeight = 0;
	if (bullet->sourceIndex != kNoPoolIndex) {
		switch (GetSide(side)->objectArray[bullet->sourceIndex].recordKind) {
		case eObjectKindUnit:
			if (GetSide(side)->objectArray[bullet->sourceIndex].unit.state == esDestroyed) {
				bullet->sourceIndex = kNoPoolIndex;
			}
			break;
		case eObjectKindBuilding:
			if (GetSide(side)->objectArray[bullet->sourceIndex].building.state == eBuildingStateDestroyed) {
				bullet->sourceIndex = kNoPoolIndex;
			}
			break;
		default:
			bullet->sourceIndex = kNoPoolIndex;
			break;
		}
	}
	if (bullet->launchDelay) {
		bullet->launchDelay--;
		return true;
	}
	if (bullet->x < 0 || POSITION_TO_TILE(bullet->x) >= gGameMap.width ||
		bullet->y < 0 || POSITION_TO_TILE(bullet->y) >= gGameMap.height) {
		return false;
	}
	if ((bullet->flags & BULLETFLAGS_COLLIDEWITHWALLSANDTURRETS) &&
		(gGameMap.map[POSITION_TO_TILE(bullet->x) + gCellRows[POSITION_TO_TILE(bullet->y)]].flags & CFLAGS_WALLORTURRET)) {
#if DUNE_PATCH <= 102
		DamageTiles(bullet->x / kPositionOnePixel, bullet->y / kPositionOnePixel, bullet->height, bullet->type, side, bullet->sourceIndex, bullet->flags & BULLETFLAGS_DAMAGEAIRBORNE);
#else
		DamageTiles(bullet->x / kPositionOnePixel, bullet->y / kPositionOnePixel, bullet->height, bullet->type, side, bullet->sourceIndex, (bullet->flags & BULLETFLAGS_DAMAGEAIRBORNE) > 0);
#endif
		s4 hitExplosion = gBulletTemplateAttributes[bullet->type].hitExplosion;
		if (hitExplosion >= 0) {
			PlaySoundAt(gExplosionAttributes[hitExplosion].sound, POSITION_TO_TILE(bullet->x),
				POSITION_TO_TILE(bullet->y));
			ModelAddExplosion(side, hitExplosion, bullet->x / kPositionOnePixel,
				bullet->y / kPositionOnePixel, bullet->height, 0, 0, 0, 0);
		}
		return false;
	}
	if (bullet->flags & (u4)BULLETFLAGS_CAPTURELENS) {
		if (bullet->remainingFlightTicks * 2 <
			gBulletTemplateAttributes[bullet->type].range * kPositionOnePixel / gBulletTemplateAttributes[bullet->type].projectileSpeed) {
			DamageTiles(bullet->x / kPositionOnePixel, bullet->y / kPositionOnePixel, bullet->height, bullet->type, side, bullet->sourceIndex, false);
		}
	}
	if (bullet->flags & (u4)BULLETFLAGS_EMITTRAIL) {
		ModelAddExplosion(side, gBulletTemplateAttributes[bullet->type].trailExplosion, bullet->x / kPositionOnePixel,
			bullet->y / kPositionOnePixel, bullet->height, 0, 0, 0, 0);
	}
	if (bullet->flags & (u4)BULLETFLAGS_HOMING) {
		if (bullet->homingIndex != kNoPoolIndex && bullet->homingSide != kNoSideIndex) {
			if (bullet->homingIndex > kMaxUnitsPerSide) { /// #BUG Index 1000 lets a missile track data past the end of the pool.
				DebugFatal("UNIT.CPP", "Homing missile is seeking an invalid unit (%d)", bullet->homingIndex);
			}
			bullet->targetX = GetSide(bullet->homingSide)->objectArray[bullet->homingIndex].unit.x / kPositionOnePixel;
			bullet->targetY = GetSide(bullet->homingSide)->objectArray[bullet->homingIndex].unit.y / kPositionOnePixel;
			targetHeight = GetSide(bullet->homingSide)->objectArray[bullet->homingIndex].unit.height;
			if (GetSide(bullet->homingSide)->objectArray[bullet->homingIndex].unit.state == esDestroyed) {
				bullet->homingIndex = kNoPoolIndex;
				bullet->homingSide = kNoSideIndex;
			}
		}
		targetX = bullet->targetX * kPositionOnePixel;
		targetY = bullet->targetY * kPositionOnePixel;
		s4 distance = (POSITION_TO_TILE(targetX) - POSITION_TO_TILE(bullet->x)) * (POSITION_TO_TILE(targetX) - POSITION_TO_TILE(bullet->x));
		distance += (POSITION_TO_TILE(targetY) - POSITION_TO_TILE(bullet->y)) * (POSITION_TO_TILE(targetY) - POSITION_TO_TILE(bullet->y));
		u1 turns;
		if (distance > 16) {
			turns = 1;
		} else if (distance > 14) {
			turns = 2;
		} else if (distance > 12) {
			turns = 3;
		} else if (distance > 10) {
			turns = 4;
		} else if (distance > 8) {
			turns = 6;
		} else if (distance > 6) {
			turns = 8;
		} else {
			turns = 32;
		}
		bullet->projectileSpeed = gBulletTemplateAttributes[bullet->type].projectileSpeed;
		u1 directions = gBulletArtDirectionCounts[bullet->type];
		u1 scale = kFacingCount / directions;
		s4 speed = bullet->projectileSpeed;
		s4 modulus;
		s4 targetFacing = GetFacingXY((bullet->x - targetX) / kPositionOnePixel, (targetY - bullet->y) / kPositionOnePixel) / (kFineAngleCount / directions);
		u1 facing = bullet->facing;
		u1 clockwise, counterclockwise;
		for (u1 i = 0; i < turns; i++) {
			modulus = directions;
			if (facing != targetFacing) {
				clockwise = (targetFacing - facing + modulus) % modulus;
				counterclockwise = (facing - targetFacing + directions) % modulus;
				if (clockwise < counterclockwise) {
					facing = (facing + 1 + directions) % modulus;
				} else {
					facing = (facing - 1 + directions) % modulus;
				}
			}
		}
		if (abs(bullet->previousFacing - facing) == 16 && bullet->remainingFlightTicks) {
			bullet->remainingFlightTicks = 1;
		}
		bullet->facing = facing;
		bullet->previousFacing = facing;
		if (bullet->flags & BULLETFLAGS_ANIMATE) {
			bullet->animationFrame = (bullet->animationFrame + 1) % gBulletArtDirectionCounts[bullet->type];
		} else {
			bullet->animationFrame = facing;
		}
		bullet->x += gSinValues[bullet->facing * scale][speed * kDirectionStepsPerPixel / kPositionOnePixel];
		bullet->y -= gCosValues[bullet->facing * scale][speed * kDirectionStepsPerPixel / kPositionOnePixel];
		if (bullet->x < 0 || POSITION_TO_TILE(bullet->x) >= gGameMap.width ||
			bullet->y < 0 || POSITION_TO_TILE(bullet->y) >= gGameMap.height) {
			return false;
		}
		if (targetHeight) {
			s4 change = (targetHeight - bullet->height) / 2;
			if (change > 0) {
				change = min(2 * kPositionOnePixel, change);
			} else if (change) {
				change = max(-2 * kPositionOnePixel, change);
			}
			bullet->height += change;
		}
		if (bullet->remainingFlightTicks-- && ((targetX + 4) / 8 / kPositionOnePixel != (bullet->x + 4) / 8 / kPositionOnePixel ||
			(targetY + 4) / 8 / kPositionOnePixel != (bullet->y + 4) / 8 / kPositionOnePixel)) {
			return true;
		}
		DamageTiles(bullet->x / kPositionOnePixel, bullet->y / kPositionOnePixel, bullet->height, bullet->type, side,
#if DUNE_PATCH <= 102
			bullet->sourceIndex, bullet->flags & BULLETFLAGS_DAMAGEAIRBORNE);
#else
			bullet->sourceIndex, (bullet->flags & BULLETFLAGS_DAMAGEAIRBORNE) > 0);
#endif
		s4 hitExplosion = gBulletTemplateAttributes[bullet->type].hitExplosion;
		if (hitExplosion >= 0) {
			PlaySoundAt(gExplosionAttributes[hitExplosion].sound, POSITION_TO_TILE(bullet->x),
				POSITION_TO_TILE(bullet->y));
			ModelAddExplosion(side, hitExplosion, bullet->x / kPositionOnePixel,
				bullet->y / kPositionOnePixel, bullet->height, 0, 0, 0, 0);
		}
		return false;
	}
	if (bullet->flags & BULLETFLAGS_ANIMATE) {
		bullet->animationFrame = (bullet->animationFrame + 1) % gBulletArtDirectionCounts[bullet->type];
	}
	if (bullet->flags & BULLETFLAGS_FALLTOIMPACT) {
		bullet->fallSpeed += kBulletGravity;
		bullet->targetX = bullet->x / kPositionOnePixel;
		bullet->targetY = bullet->y / kPositionOnePixel;
		bullet->height -= bullet->fallSpeed;
		if (bullet->height <= 0) {
#line SOURCE_LINE(6836, 6858, 6870) SOURCE_FILE(unit.cpp)
			if ((bullet->flags & BULLETFLAGS_BOUNCEONIMPACT) && (Random(__FILE__, __LINE__) & 3) != 1 && bullet->fallSpeed > 6553.6) {
#line 3562 SOURCE_FILE(unit.cpp)
				bullet->fallSpeed /= -2;
			} else {
				bullet->height = 0;
				impact = true;
			}
		}
	} else if (bullet->remainingFlightTicks) {
		bullet->remainingFlightTicks--;
	} else {
		impact = true;
	}
	if (impact) {
		if (bullet->x < 0 || POSITION_TO_TILE(bullet->x) >= gGameMap.width ||
			bullet->y < 0 || POSITION_TO_TILE(bullet->y) >= gGameMap.height) {
			return false;
		}
		if (bullet->type == gTemplateGroupIDs.spiceExplosionBullet) {
			targetX = bullet->targetX / kMapTilePixels;
			targetY = bullet->targetY / kMapTilePixels;
			TGameMapCell *tile = &gGameMap.map[targetX + gCellRows[targetY]];
			if (!(tile->flags & CFLAGS_SAND)) {
				DebugFatal("Unit.cpp", "Spice falling onto non-sandy surface");
			}
			if ((tile->flags & kMapCellSpiceMask) && TileHasAnySpice(targetX - 1, targetY - 1) && TileHasAnySpice(targetX, targetY - 1) &&
				TileHasAnySpice(targetX + 1, targetY - 1) && TileHasAnySpice(targetX - 1, targetY) && TileHasAnySpice(targetX, targetY) &&
				TileHasAnySpice(targetX + 1, targetY) && TileHasAnySpice(targetX - 1, targetY + 1) && TileHasAnySpice(targetX, targetY + 1) &&
				TileHasAnySpice(targetX + 1, targetY + 1)) {
				tile->tileIndex = 794;
				tile->craterDamage = 0;
				tile->flags = (tile->flags & ~kMapCellSpiceMask) | eMapSpiceLevel4;
			} else {
				tile->tileIndex = 794;
				tile->craterDamage = 0;
				tile->flags = (tile->flags & ~kMapCellSpiceMask) | eMapSpiceLevel2;
				if (gBitsPerPixel == eImageBitDepthRGB16) {
					SetPixelOnRadar16(targetX, targetY, gRadarSpiceColor16);
				} else {
					SetPixelOnRadar8(targetX, targetY, gRadarSpiceColor8);
				}
			}
			RECT region = {targetX - 1, targetY - 1, targetX + 2, targetY + 2};
			UpdateSpiceInRegion(&region);
		}
		if (bullet->targetX >= 0 && bullet->targetX / kMapTilePixels < gGameMap.width &&
			bullet->targetY >= 0 && bullet->targetY / kMapTilePixels < gGameMap.height) {
			DamageTiles(bullet->targetX, bullet->targetY, bullet->height, bullet->type, side,
#if DUNE_PATCH <= 102
				bullet->sourceIndex, bullet->flags & BULLETFLAGS_DAMAGEAIRBORNE);
#else
				bullet->sourceIndex, (bullet->flags & BULLETFLAGS_DAMAGEAIRBORNE) > 0);
#endif
		}
		s4 hitExplosion = gBulletTemplateAttributes[bullet->type].hitExplosion;
		if (hitExplosion >= 0) {
			PlaySoundAt(gExplosionAttributes[hitExplosion].sound, bullet->targetX / kMapTilePixels, bullet->targetY / kMapTilePixels);
			ModelAddExplosion(side, hitExplosion, bullet->targetX, bullet->targetY, bullet->height / kPositionOnePixel, 0, 0, 0, 0);
		}
		return false;
	}
	if (bullet->flags & BULLETFLAGS_APPLYGRAVITY) {
		bullet->fallSpeed += kBulletGravity;
		bullet->height -= bullet->fallSpeed;
	}
	bullet->x += bullet->velocityX;
	bullet->y += bullet->velocityY;
	return true;
}

// 0x0049CA10
void DestroyBuilding(u1 side, u2 index, bf sold)
{
	TBuilding *building = GetBuilding(side, index);
	if (building == NULL) {
		return;
	}
	building->selected = false;
	s4 explosionType = gBuildingTemplateAttributes[building->type].deathExplosion;
	if (explosionType >= 0) {
		u2 pixelX = building->x / kPositionOnePixel;
		u2 pixelY = building->y / kPositionOnePixel - gBuildingTemplateAttributes[building->type].artHeight;
		u4 occupied = gBuildingTemplateAttributes[building->type].occupancyMask;
		u4 mask = 1;
		u4 count = 0;
		for (u4 i = 0; i < kBuildingFootprintSide * kBuildingFootprintSide; i++) {
			if (occupied & mask) {
				count++;
			}
			mask <<= 1;
		}
		PlaySoundAt(gExplosionAttributes[explosionType].sound, pixelX / kMapTilePixels, pixelY / kMapTilePixels);
		if (gBuildingTemplateAttributes[building->type].shakeOnDeath) {
			gScreenShakes = 10;
		}
		s4 x;
		s4 y;
		TImage *image;
		u1 debris;
		u2 bulletIndex;
		for (i = 0; i < count * kDebrisPerOccupiedCell; i++) {
			do {
#line SOURCE_LINE(7014, 7036, 7048) SOURCE_FILE(unit.cpp)
				x = Random(__FILE__, __LINE__) % kBuildingFootprintSide;
				y = Random(__FILE__, __LINE__) % kBuildingFootprintSide;
#line 3666 SOURCE_FILE(unit.cpp)
			} while (!(occupied & (1 << (x + y * kBuildingFootprintSide))));
			x *= kMapTilePixels;
			y *= kMapTilePixels;
#if DUNE_PATCH <= 102
#line 7020 SOURCE_FILE(unit.cpp)
			x += pixelX + Random(__FILE__, __LINE__) % kMapTilePixels;
			y += pixelY + Random(__FILE__, __LINE__) % kMapTilePixels;
			ModelAddExplosion(side, explosionType, x, y, 0, EXPLOSIONFLAGS_DELAYDRAWING, Random(__FILE__, __LINE__) & 31, 0, 0);
#line 3675 SOURCE_FILE(unit.cpp)
#else
#line SOURCE_LINE(7020, 7042, 7054) SOURCE_FILE(unit.cpp)
			x += pixelX + Random(__FILE__, __LINE__) % kMapTilePixels;
			y += pixelY + Random(__FILE__, __LINE__) % kMapTilePixels;
			ModelAddExplosion(side, explosionType, x, y, 0, EXPLOSIONFLAGS_DELAYDRAWING, (u1)(Random(__FILE__, __LINE__) & 31) > 0, 0, 0);
#line 3681 SOURCE_FILE(unit.cpp)
#endif
			if (gTemplateGroupIDs.debrisCount) {
				image = gBuildingElements[gBuildingTemplateAttributes[building->type].buildingArtIndex][0];
				if (image == NULL) {
					image = gBuildingDataImages[gBuildingTemplateAttributes[building->type].buildingArtIndex];
				}
				x = pixelX + image->originalWidth / 2;
				y = pixelY + image->originalHeight / 2;
#line SOURCE_LINE(7034, 7056, 7068) SOURCE_FILE(unit.cpp)
				debris = Random(__FILE__, __LINE__) % gTemplateGroupIDs.debrisCount;

				bulletIndex = ModelAddBullet(side, gTemplateGroupIDs.debris[debris], (Random(__FILE__, __LINE__) & 15) + 8, index, x, y, x, y, kNoPoolIndex, kNoSideIndex);
#line 3694 SOURCE_FILE(unit.cpp)
				if (bulletIndex != kNoPoolIndex) {
					if (side >= kMaxSides || bulletIndex > kMaxUnitsPerSide) {
						DebugFatal("Unit.cpp", "Oh dear. Stuff out of range");
					}
#line SOURCE_LINE(7043, 7065, 7077) SOURCE_FILE(unit.cpp)
					GetSide(side)->objectArray[bulletIndex].bullet.velocityX = ((Random(__FILE__, __LINE__) & 31) - 16) * kDebrisVelocityStep;
					GetSide(side)->objectArray[bulletIndex].bullet.velocityY = ((Random(__FILE__, __LINE__) & 31) - 16) * kDebrisVelocityStep;
					GetSide(side)->objectArray[bulletIndex].bullet.height = (Random(__FILE__, __LINE__) & 3) << kPositionFractionBits;
					GetSide(side)->objectArray[bulletIndex].bullet.fallSpeed = -(((Random(__FILE__, __LINE__) & 1) + 2) << kPositionFractionBits);
#line 3704 SOURCE_FILE(unit.cpp)
					GetSide(side)->objectArray[bulletIndex].bullet.flags |= BULLETFLAGS_BOUNCEONIMPACT;
				}
			}
		}
	}
	building->destructionCountdown = 30;
	if (sold) {
		building->flags |= BFLAGS_SOLD;
	}
	SetBuildingState(building, eBuildingStateDestroyed);
}

// 0x0049CDE0
void DestroyUnit(u1 side, u2 index)
{
	TSide *owner = GetSide(side);
	u4 explosionFlags = 0;
	TUnit *unit = GetUnit(side, index);
	if (unit == NULL) {
		return;
	}
	if (unit->flags & UFLAGS_AIRBORNE) {
		explosionFlags = (u4)EXPLOSIONFLAGS_APPLYVELOCITY;
	} else if (unit->flags & UFLAGS_TRANSPORTATTACHED) {
		unit->flags |= UFLAGS_REMOVEDFROMOCCUPANCY;
	}
	if ((unit->flags & (UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) == (UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED) && gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorCarryall && unit->enemyIndex != kNoPoolIndex) {
		DestroyUnit(side, unit->enemyIndex);
	}
	if (gUnitTemplateAttributes[unit->type].isInfantry && (unit->infantryAnimation < 9 || unit->infantryAnimation > 13)) {
#line SOURCE_LINE(7088, 7110, 7122) SOURCE_FILE(unit.cpp)
		UnitSetInfantryAnimation(unit, (Random(__FILE__, __LINE__) & 3) + 9);
#line 3737 SOURCE_FILE(unit.cpp)
	}
	if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorCarryall) {
		for (u1 i = 0; i < owner->queueCount; i++) {
			if (owner->queue[i].status == eSidePickupQueueCarrierAssigned && owner->queue[i].carrierIndex == index) {
				if (owner->queue[i].unitIndex == kNoPoolIndex) {
					DebugFatal("Unit.cpp", "unitIndex out of range (1)");
				}
				UnitAdjustState(&owner->objectArray[owner->queue[i].unitIndex].unit, owner->queue[i].resumeState);
				owner->queue[i].status = eSidePickupQueueReleasePending;
			}
		}
	}
	s4 deathExplosion = gUnitTemplateAttributes[unit->type].impactExplosion;
	if (deathExplosion >= 0 && unit->state != esDestroyed) {
		ModelAddExplosion(side, gTemplateGroupIDs.whiteDeathExplosion, unit->x / kPositionOnePixel,
			unit->y / kPositionOnePixel, 0, explosionFlags, 0, gSinValues[unit->facing][unit->speed * kDirectionStepsPerPixel / kPositionOnePixel],
			-gCosValues[unit->facing][unit->speed * kDirectionStepsPerPixel / kPositionOnePixel]);
		PlaySoundAt(gExplosionAttributes[deathExplosion].sound, POSITION_TO_TILE(unit->x),
			POSITION_TO_TILE(unit->y));
		ModelAddExplosion(side, deathExplosion, unit->x / kPositionOnePixel,
			unit->y / kPositionOnePixel, unit->height, explosionFlags, 0, gSinValues[unit->facing][unit->speed * kDirectionStepsPerPixel / kPositionOnePixel],
			-gCosValues[unit->facing][unit->speed * kDirectionStepsPerPixel / kPositionOnePixel]);
	}
	if (gUnitTemplateAttributes[unit->type].isInfantry && unit->state != esInfiltrating) {
		ch soundName[20];
#line SOURCE_LINE(7129, 7151, 7163) SOURCE_FILE(unit.cpp)
		sprintf(soundName, "S_MANDYING%d", Random(__FILE__, __LINE__) % 9 + 1);
#line 3765 SOURCE_FILE(unit.cpp)
		PlaySoundAt(GetSampleID(soundName), POSITION_TO_TILE(unit->x), POSITION_TO_TILE(unit->y));
	}
	unit->health = 0;
	UnitAdjustState(unit, esDestroyed);
	if ((gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorSardaukar || gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorSaboteur)
		&& gTemplateGroupIDs.sardaukarDeathBullet != kNoBullet) {
		DamageTiles(unit->blockFromX * kMapTilePixels, unit->blockFromY * kMapTilePixels, 0, gTemplateGroupIDs.sardaukarDeathBullet, side, kNoPoolIndex, false);
	}
}

// 0x0049D170
void ClosestBuildingTile(TBuilding *building, s4 x, s4 y, s4 *tileX, s4 *tileY)
{
	s4 firstX = building->x / kPositionOnePixel;
	s4 firstY = building->y / kPositionOnePixel - gBuildingTemplateAttributes[building->type].artHeight;
	firstX /= kMapTilePixels;
	firstY /= kMapTilePixels;
	u4 occupancy = gBuildingTemplateAttributes[building->type].occupancyMask;
	u4 bit = 1;
	us4 bestDistance = 0x800;
	bf found = false;
	for (s4 row = 0; row < kBuildingFootprintSide; row++) {
		for (s4 column = 0; column < kBuildingFootprintSide; column++) {
			if (occupancy & bit) {
				s4 currentX = firstX + column;
				s4 currentY = firstY + row;
				s4 distance = abs(currentX - x) + abs(currentY - y);
				if (distance < bestDistance) {
					bestDistance = distance;
					*tileX = currentX;
					*tileY = currentY;
					found = true;
				}
			}
			bit <<= 1;
		}
	}
	if (!found) {
		DebugFatal("Unit.cpp", "ClosestBuildingTile didn't find a tile");
	}
}

// 0x0049D280
bf UnitTouchesBuildingCell(TUnit *unit)
{
	if (gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags & CFLAGS_HASBUILDING) {
		return true;
	}
	if (unit->flags & UFLAGS_BLOCKTOMARKED) {
		if (gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags & CFLAGS_HASBUILDING) {
			return true;
		}
	}
	return false;
}

// 0x0049D2E0
void DamageTiles(u4 x, u4 y, u4 height, u1 bulletType,
	u1 attackingSide, u2 attackingIndex, bf deviate)
{
	TSide *owner;
	bf airborne = height > 6 * kPositionOnePixel;
	u1 crateIndex;
	if (!airborne) {
		switch (CheckCrateAt(x / kMapTilePixels, y / kMapTilePixels, &crateIndex)) {
		case eCrateSpiceRange4:
			SpiceMound(x / kMapTilePixels, y / kMapTilePixels, 4);
			PickUpCrate(crateIndex);
			return;
		case eCrateSpiceRange5:
			SpiceMound(x / kMapTilePixels, y / kMapTilePixels, 5);
			PickUpCrate(crateIndex);
			return;
		case eCrateSpiceRange6:
			SpiceMound(x / kMapTilePixels, y / kMapTilePixels, 6);
			PickUpCrate(crateIndex);
			return;
		}
	}
	if (bulletType >= gBulletTypeNum) {
		DebugFatal("DamageTiles", "Invalid bulletType %d", bulletType);
	}
	u1 warhead = gBulletTemplateAttributes[bulletType].warhead;
	u4 radius = gWarheadData[warhead].radius;
	s4 tileX = x / kMapTilePixels, tileY = y / kMapTilePixels;
	if (tileX < 0 || tileX >= gGameMap.width || tileY < 0 || tileY >= gGameMap.height) {
		DebugFatal("Unit.cpp", "DamageTiles - out of range (%d, %d)", tileX, tileY);
	}
	u4 damage;
	for (s4 side = 0; side < gSidesToProcess; side++) {
		owner = GetSide(side);
		if (!airborne) {
			for (TObject *buildingObject = owner->buildingHead; buildingObject; buildingObject = buildingObject->next) {
				TBuilding *building = &buildingObject->building;
				if (building->state == eBuildingStateDestroyed || (building->flags & BFLAGS_BUILDUPMASK)) {
					continue;
				}
				s4 nearestX, nearestY;
				ClosestBuildingTile(building, tileX, tileY, &nearestX, &nearestY);
				s4 centerX = TILE_TO_CENTER_PIXEL(nearestX);
				s4 centerY = TILE_TO_CENTER_PIXEL(nearestY);
				s4 dx = x - centerX;
				s4 dy = y - centerY;
				if (abs(dx) < (us4)radius && abs(dy) < (us4)radius) {
					float distance = sqrt((float)(dx * dx) + dy * dy);
					if (distance < radius) {
						damage = gBulletTemplateAttributes[bulletType].damage;
						damage = damage * gWarheadData[gBulletTemplateAttributes[bulletType].warhead].armourValues[gBuildingTemplateAttributes[building->type].armour] / 100;
						damage = damage * ((radius - distance) / radius);
						if (building->ownerSide != attackingSide && !(building->flags & BFLAGS_BUILDUPMASK)) {
							building->flags |= BFLAGS_DAMAGEDTHISTICK;
							if (side == gSideId) {
								QueueHouseSound(HOUSE_SAMPLES("UNDERATTACK"), eQueuedSoundAvoidDuplicates, 300, 0);
							}
						}
						if (damage >= building->health && !building->destructionCountdown) {
							if (side == gSideId && gBuildingTemplateAttributes[building->type].behavior != eBuildingBehaviorWall) {
								QueueHouseSound(HOUSE_SAMPLES("BUILDINGLOST"), eQueuedSoundAvoidDuplicates, 0, 0);
							}
							if (bulletType != gTemplateGroupIDs.spiceExplosionBullet) {
								if (attackingSide != kNoSideIndex && gDiplomacy[side][attackingSide] == eSideDiplomacyNeutral) {
									MakeSidesHostile(side, attackingSide);
								}
								building->damageSourceIndex = attackingIndex;
								building->damageSourceSide = attackingSide;
								GetSide(attackingSide)->fBuildingsDestroyedByTypeAndSide[building->type][side]++;
								GetSide(attackingSide)->buildingsDestroyed++;
							}
							owner->buildingsLost++;
							DestroyBuilding(side, buildingObject->index, false);
						} else {
							if (attackingSide != kNoSideIndex && bulletType != gTemplateGroupIDs.spiceExplosionBullet &&
								gDiplomacy[side][attackingSide] == eSideDiplomacyNeutral) {
								MakeSidesHostile(side, attackingSide);
							}
							if (building->damageSourceIndex == kNoPoolIndex && bulletType != gTemplateGroupIDs.spiceExplosionBullet && attackingSide != side) {
								building->damageSourceIndex = attackingIndex;
								building->damageSourceSide = attackingSide;
							}
							s4 health = max((s4)(building->health - damage), 0);
							building->health = health;
							if ((s4)building->health < (s4)(gBuildingTemplateAttributes[building->type].hitPoints / 2) &&
								(gBuildingTemplateAttributes[building->type].flags & BTFLAGS_SELECTABLE)) {
#line SOURCE_LINE(7415, 7437, 7450) SOURCE_FILE(unit.cpp)
								building->smokeCountdown = (Random(__FILE__, __LINE__) % 128) + 64;
								building->smokeMask |= Random(__FILE__, __LINE__) % 0xFFFFFFFF;
#line 3912 SOURCE_FILE(unit.cpp)
							}
						}
					}
				}
			}
		}
		for (TObject *unitObject = owner->unitHead; unitObject; unitObject = unitObject->next) {
			TUnit *unit = &unitObject->unit;
			bf hit = true;
			bf worm = gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorSandworm;
			if (unit->flags & UFLAGS_AIRBORNE) {
				hit = airborne ? true : false;
			} else if (airborne) {
				hit = false;
			}
			if (unit->flags & UFLAGS_INVULNERABLE) {
				hit = false;
			} else if (unit->flags & UFLAGS_TRANSPORTATTACHED) {
				hit = false;
			}
			if (unit->state == esMovingSimple) {
				hit = false;
			}
			if (unit->state == esDestroyed) {
				hit = false;
			}
			if (unit->state == esInfiltrating) {
				hit = false;
			}
			if (!hit) {
				continue;
			}
			s4 unitX = unit->x / kPositionOnePixel;
			s4 unitY = unit->y / kPositionOnePixel;
			s4 dx = x - unitX;
			s4 dy = y - unitY;
			if (abs(dx) < (us4)radius && abs(dy) < (us4)radius) {
				float distance = sqrt((float)(dx * dx) + dy * dy);
				if (distance < radius) {
					damage = gBulletTemplateAttributes[bulletType].damage;
					damage = damage * gWarheadData[gBulletTemplateAttributes[bulletType].warhead].armourValues[gUnitTemplateAttributes[unit->type].armour] / 100;
					damage = damage * ((radius - distance) / radius);
					unit->flags |= UFLAGS_DAMAGEDTHISTICK;
					if ((us4)damage >= (us4)unit->health) {
						if (bulletType != gTemplateGroupIDs.spiceExplosionBullet) {
							if (attackingSide != kNoSideIndex && gDiplomacy[side][attackingSide] == eSideDiplomacyNeutral) {
								MakeSidesHostile(side, attackingSide);
							}
							unit->damageSourceIndex = attackingIndex;
							unit->damageSourceSide = attackingSide;
							GetSide(attackingSide)->fUnitsKilledByTypeAndSide[unit->type][side]++;
							GetSide(attackingSide)->unitsKilled++;
						}
						if (gUnitTemplateAttributes[unit->type].isInfantry) {
							UnitSetInfantryAnimation(unit, (u1)(gWarheadData[gBulletTemplateAttributes[bulletType].warhead].infantryDeath + 9));
						}
						if (worm) {
							unit->health = 1;
						} else {
							if (side == gSideId) {
								QueueHouseSound(HOUSE_SAMPLES("UNITLOST"), eQueuedSoundAvoidDuplicates, 0, 0);
							}
							if (unit->flags & UFLAGS_DEVIATED) {
								GetSide(unit->oldSide)->unitsLost++;
								GetSide(unit->oldSide)->fUnitsLostByType[unit->type]++;
							} else {
								owner->unitsLost++;
								owner->fUnitsLostByType[unit->type]++;
							}
							DestroyUnit(side, unitObject->index);
						}
					} else {
						unit->health -= damage;
						if (attackingSide != kNoSideIndex && bulletType != gTemplateGroupIDs.spiceExplosionBullet && gDiplomacy[side][attackingSide] == eSideDiplomacyNeutral) {
							MakeSidesHostile(side, attackingSide);
						}
						if (!(unit->flags & UFLAGS_SUPPRESSATTACKWARNINGONCE)) {
							if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorHarvester && side == gSideId && attackingIndex != kNoPoolIndex) {
								QueueHouseSound(HOUSE_SAMPLES("HARVATTACK"), eQueuedSoundAvoidDuplicates, 300, 0);
							}
						} else {
							unit->flags &= ~UFLAGS_SUPPRESSATTACKWARNINGONCE;
						}
						if (!worm && (us4)unit->health < (us4)(gUnitTemplateAttributes[unit->type].hitPoints / 2)) {
#line SOURCE_LINE(7575, 7597, 7610) SOURCE_FILE(unit.cpp)
							unit->smokeCountdown = (Random(__FILE__, __LINE__) % 128) + 64;
#line 3999 SOURCE_FILE(unit.cpp)
						}
						if (unit->damageSourceIndex == kNoPoolIndex && bulletType != gTemplateGroupIDs.spiceExplosionBullet && attackingSide != side) {
							unit->damageSourceIndex = attackingIndex;
							unit->damageSourceSide = attackingSide;
						}
						if (deviate && !worm) {
							unit->flags &= ~UFLAGS_DAMAGEDTHISTICK;
							if (attackingSide != side && !gUnitTemplateAttributes[unit->type].isInfantry) {
								if (UnitTouchesBuildingCell(unit)) {
									unit->activityAge = 1;
								} else {
									if (!(unit->flags & UFLAGS_DEVIATED)) unit->oldSide = (u1)side;
									TUnit *transferred = TransferUnitToSide(side, attackingSide, unitObject->index, false);
									if (transferred != NULL) {
										transferred->deliveryOrDeviationData = 0xF0;
										transferred->flags |= UFLAGS_DEVIATED;
									}
								}
							} else {
								unit->activityAge = 1;
							}
						}
					}
				}
			}
		}
	}
	TGameMapCell *cell = &gGameMap.map[tileX + gCellRows[tileY]];
	if (!airborne) {
		if ((cell->flags & CFLAGS_WALKABLE) && !(cell->flags & kMapCellSpiceMask) && !(cell->flags & CFLAGS_HASBUILDING)) {
			damage = gBulletTemplateAttributes[bulletType].damage *
				gWarheadData[gBulletTemplateAttributes[bulletType].warhead].armourValues[0] / 100;
			if (cell->craterDamage + damage / kDamagePerCraterStep < 255) {
				cell->craterDamage += (u1)(damage / kDamagePerCraterStep);
				if (cell->craterDamage > kCraterDamageThreshold && (cell->flags & CFLAGS_CONCRETE) && (cell->flags & CFLAGS_BUILDABLE)) {
					cell->flags &= ~CFLAGS_CONCRETE;
#line SOURCE_LINE(7653, 7675, 7688) SOURCE_FILE(unit.cpp)
					cell->tileIndex = gMapGroundRestorationTiles[Random(__FILE__, __LINE__) % 8];
#line 4038 SOURCE_FILE(unit.cpp)
				}
			} else {
				gGameMap.map[tileX + gCellRows[tileY]].craterDamage = 255;
			}
		}
	}
}

// 0x0049DD80
bf UpdateExplosion(TExplosion *explosion, u1 side)
{
	if (explosion->attachedIndex != kNoPoolIndex) {
		switch (GetSide(side)->objectArray[explosion->attachedIndex].recordKind) {
		case eObjectKindUnit:
			if (GetSide(side)->objectArray[explosion->attachedIndex].unit.state == esDestroyed) {
				return false;
			}
			break;
		case eObjectKindBuilding:
			explosion->attachedIndex = kNoPoolIndex;
			break;
		default:
			explosion->attachedIndex = kNoPoolIndex;
			break;
		}
	}
	if (explosion->flags & EXPLOSIONFLAGS_APPLYVELOCITY) {
		explosion->x += explosion->velocityX;
		explosion->y += explosion->velocityY;
#if DUNE_PATCH <= 102
		explosion->velocityX *= 0.92;
		explosion->velocityY *= 0.92;
#else
		explosion->velocityX = 0;
		explosion->velocityY = 0;
#endif
	}
	if (explosion->flags & EXPLOSIONFLAGS_FIRINGPATTERN) {
		u4 mask = 1 << explosion->delay;
		if (gExplosionAttributes[explosion->type].firingPattern & mask) {
			explosion->flags &= ~EXPLOSIONFLAGS_PATTERNHIDDEN;
		} else {
			explosion->flags |= EXPLOSIONFLAGS_PATTERNHIDDEN;
		}
		explosion->delay++;
		if (explosion->delay == 8) {
			return false;
		}
		return true;
	}

	if (explosion->delay) {
		explosion->delay--;
	} else {
		explosion->flags &= ~EXPLOSIONFLAGS_DELAYDRAWING;
		explosion->animationFrame++;
		explosion->delay = 2;
		if (explosion->animationFrame >= gExplosionArtFrameCounts[explosion->type]) {
			explosion->animationFrame = 0;
			return false;
		}
	}
	if (explosion->flags & EXPLOSIONFLAGS_RISE) {
		explosion->height += 2 * kPositionOnePixel;
	}
	return true;
}

// 0x0049DEB0
bf UnitAdjustState(TUnit *unit, s4 state)
{
	switch (gUnitTemplateAttributes[unit->type].behavior) {
	case eUnitBehaviorCarryall:
	case eUnitBehaviorFrigate:
	case eUnitBehaviorOrnithopter:
	case eUnitBehaviorDeathHand:
		switch (state) {
		case esGuarding: case esAttackingUnit: case esAttackingBuilding: case esAttackingTile:
		case esMovingSimple: case esClearingTile: case esAttackTileOnRoute: case esHarvestApproach: case esHarvestSearch: case esRefineryApproach:
		case esHarvesterOpening: case esHarvesterUnloading: case esHarvesterClosing: case esAwaitingPickup: case esBeingCarried:
		case esInfiltrating: case esRepairApproach: case esRepairing: case esLeavingBuilding: case esSandwormMoving:
		case esSandwormSearching: case esSandwormSleeping: case esDeploying: case esDevastatorCountdown: case esThumping:
			return false;
		}
		break;
	case eUnitBehaviorHarvester:
		break;
	case eUnitBehaviorEngineer: case eUnitBehaviorSaboteur: case eUnitBehaviorSandworm: case eUnitBehaviorMCV: case eUnitBehaviorDevastator:
		break;
	case eUnitBehaviorSardaukar: case eUnitBehaviorFremen: case eUnitBehaviorFremenNonStealth: case eUnitBehaviorThumper:
		break;
	case eUnitBehaviorDeviator:
		break;
	default:
		switch (state) {
		case esHarvestApproach: case esHarvestSearch: case esRefineryApproach: case esHarvesterOpening: case esHarvesterUnloading: case esHarvesterClosing:
		case esCarrierLanding: case esCarrierRising: case esInfiltrating: case esSandwormMoving: case esSandwormSearching:
		case esSandwormSleeping: case esDeploying: case esDevastatorCountdown: case esThumping:
			return false;
		}
		break;
	}

	if (gUnitTemplateAttributes[unit->type].primaryWeapon == kNoWeapon) {
		if (state == esGuarding || state == esAttackingUnit || state == esAttackingTile || state == esAttackTileOnRoute) {
			return false;
		}
		if (state == esAttackingBuilding && (gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorSaboteur && gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorEngineer)) {
			return false;
		}
	}

	/// #DECOMP This clears the route even if the state is unchanged or a later check rejects the change.
	unit->routeCount = 0;
	unit->flags |= UFLAGS_ROUTEREVALIDATIONONTURN;
	unit->flags &= ~UFLAGS_ROUTEREVALIDATIONPENDING;
	unit->routeLength = 0;
	unit->routeBlocked = false;
	if (state != esAttackTileOnRoute) {
		unit->routeMode = ePathRouteStrictOccupancy;
	}
	unit->routeDelay = 0;
	if (unit->state == state) {
		return true;
	}
	if (unit->state == esDestroyed) {
		return false;
	}
	if (unit->state == esDevastatorCountdown && state != esDestroyed) {
		return false;
	}
	if (unit->state == esInfiltrating && state != esDestroyed) {
		return false;
	}
	if (unit->state == esDeploying && state != esDestroyed) {
		return false;
	}
	if (state == esClearingTile) {
		if (unit->state == esRepairing || unit->state == esLeavingBuilding || unit->state == esHarvestApproach) {
			return false;
		}
	}
	if (unit->state == esHarvesterOpening) {
		if (state != esDestroyed && state != esHarvesterUnloading && state != esHarvesterClosing) {
			return false;
		}
	} else if (unit->state == esHarvesterUnloading) {
		if (state != esDestroyed && state != esHarvesterClosing) {
			return false;
		}
	} else if (unit->state == esHarvesterClosing) {
		if (state != esDestroyed && state != esHarvestApproach) {
			return false;
		}
		if (unit->animationFrame && state == esHarvestApproach) {
			return false;
		}
	}

	if (state == esDestroyed) {
		unit->selectedGroup = false;
	}
	if (state == esClearingTile) {
		if (unit->state == esAwaitingPickup) {
			unit->oldState = esWaiting;
		} else {
			unit->oldState = unit->state;
		}
	}
	if (state == esWaiting && unit->oldState != kUnitOldStateUnset) {
		if (unit->oldState != esAwaitingPickup) {
			unit->state = unit->oldState;
		} else {
			unit->state = esWaiting;
		}
		unit->oldState = kUnitOldStateUnset;
	} else {
		unit->state = state;
	}
	return true;
}

// 0x0049E120
bf SetBuildingState(TBuilding *building, s4 state)
{
	if (building->state == eBuildingStateDestroyed) {
		return false;
	}
	building->state = state;
	return true;
}

// 0x0049E140
bf UnitHasMovement(TUnit *unit)
{
	if (unit->movementSteps) {
		return true;
	}
	if (unit->routeCount != 0) {
		return true;
	}
	if (unit->state == esMoving) {
		return true;
	}
	return false;
}

// 0x0049E160
s4 GetFacingXY(s4 deltaX, s4 deltaY)
{
	u1 quadrant = 0;
	if (!deltaX && !deltaY) {
		return 0;
	}
	if (deltaX < 0) {
		quadrant++;
		deltaX = -deltaX;
	}
	if (deltaY < 0) {
		quadrant += 2;
		deltaY = -deltaY;
	}
	s4 ratio = deltaX > deltaY ? (deltaY << kFacingPolynomialFractionBits) / deltaX : (deltaX << kFacingPolynomialFractionBits) / deltaY;
	s4 power = ratio;
	static s4 coefficient1 = 10429;
	static s4 coefficient2 = 109;
	static s4 coefficient3 = 4290;
	static s4 coefficient4 = 2246;
	static s4 coefficient5 = 300;
	s4 angle = (power * coefficient1) >> kFacingPolynomialFractionBits;
	power *= ratio;
	power >>= kFacingPolynomialFractionBits;
	angle += (power * coefficient2) >> kFacingPolynomialFractionBits;
	power *= ratio;
	power >>= kFacingPolynomialFractionBits;
	angle -= (power * coefficient3) >> kFacingPolynomialFractionBits;
	power *= ratio;
	power >>= kFacingPolynomialFractionBits;
	angle += (power * coefficient4) >> kFacingPolynomialFractionBits;
	power *= ratio;
	power >>= kFacingPolynomialFractionBits;
	angle -= (power * coefficient5) >> kFacingPolynomialFractionBits;
	if (deltaX > deltaY) {
		angle = ((kFineAngleCount << kFacingPolynomialOutputShift) / 4) - angle;
	}
	angle >>= kFacingPolynomialOutputShift;
	angle += kFineAngleHalfTurn;
	angle &= kFineAngleMask;
	switch (quadrant) {
	case 0:
		return angle;
	case 1:
		return kFineAngleMask - angle;
	case 2:
		return ((kFineAngleHalfTurn - 1) - angle) & kFineAngleMask;
	case 3:
		return (angle - kFineAngleHalfTurn) & kFineAngleMask;
	}
	return 0;
}

// 0x0049E290
bf GetBestDriveOnTile(u1 side, u1 *x, u1 *y)
{
	bf found = false;
	s4 firstY = max(*y - 1, 0);
	s4 endY = min(*y + 2, gGameMap.height);
	s4 firstX = max(*x - 1, 0);
	s4 endX = min(*x + 2, gGameMap.width);
	s4 row;
	s4 column;
	for (row = firstY; row < endY; row++) {
		for (column = firstX; column < endX; column++) {
			if (!(gGameMap.map[column + gCellRows[row]].flags & CFLAGS_DEPLOYOCCUPIEDMASK) && (gGameMap.map[column + gCellRows[row]].flags & CFLAGS_DRIVEABLE)) {
				*x = column;
				found = true;
				*y = row;
			}
		}
	}
	if (found) {
		return true;
	}
	for (row = firstY; row < endY; row++) {
		for (column = firstX; column < endX; column++) {
			/// #DECOMP Another masked occupancy bit lets a building pass the occupancy check.
			if ((gGameMap.map[column + gCellRows[row]].flags & kMapCellSideMask) == side && (gGameMap.map[column + gCellRows[row]].flags & CFLAGS_DEPLOYOCCUPIEDMASK) != CFLAGS_HASBUILDING
				&& (gGameMap.map[column + gCellRows[row]].flags & CFLAGS_DRIVEABLE)) {
				*x = column;
				*y = row;
			}
		}
	}
	/// #BUG The second pass writes the last matching tile but reports failure to the caller.
	return false;
}

// 0x0049E3E0
bf UnitDeliverPayload(TUnit *carrier, u1 side)
{
	u1 x = carrier->blockToX;
	u1 y = carrier->blockToY;
	u1 deliveryIndex = carrier->blockFromAge;
	bf result = true;
	TSideDelivery *delivery = &GetSide(side)->deliveries[deliveryIndex];
	u1 period;
	if (delivery->type == eSideDeliveryFrigate) {
		period = 8;
	} else {
		period = 4;
	}
	if ((u4)gGameTicks % period == 0) {
		u4 flags = gGameMap.map[carrier->blockToX + gCellRows[carrier->blockToY]].flags;
		if (((flags & CFLAGS_DEPLOYOCCUPIEDMASK) && delivery->type == eSideDeliveryCarryall) || ((flags & CFLAGS_ARRIVALBLOCKEDMASK) && delivery->type == eSideDeliveryFrigate)) {
			carrier->firingAge++;
			if (carrier->firingAge > 40 && delivery->type == eSideDeliveryCarryall) {
				UnitAdjustState(carrier, esCarrierRising);
				return true;
			}
			if (carrier->firingAge > 80) {
				delivery->status = eSideDeliveryInactive;
				return false;
			}
		} else {
			carrier->firingAge = 0;
			u1 position = 0;
			while (delivery->unitTypes[position] == kDeliveryUnitDelivered) {
				position++;
			}
			if (delivery->unitTypes[position] != kDeliveryUnitTerminator) {
				if (gDifficultyLevel || !(position & 1) || !gDiplomacy[side][gSideId]) {
					x = carrier->blockToX;
					y = carrier->blockToY;
					u2 index = ModelAddUnit(side, delivery->unitTypes[position], carrier->blockToX, carrier->blockToY, x, y, 0, 0);
					if (index != kNoPoolIndex) {
						TUnit *unit = &GetSide(side)->objectArray[index].unit;
						unit->facing = carrier->facing;
						if (gUnitTemplateAttributes[delivery->unitTypes[position]].behavior == eUnitBehaviorHarvester) {
							unit->state = esHarvestApproach;
							unit->oldState = esHarvestApproach;
							if (delivery->type == eSideDeliveryFrigate) {
								unit->refineryIndex = GetRefineryIndex(side);
							} else {
								TObject *refineryObject = FindNearestBuildingOfBehavior(x, y, side, eBuildingBehaviorRefinery, &x, &y);
								if (refineryObject != NULL) {
									unit->refineryIndex = refineryObject->building.objectIndex;
								}
							}
						} else {
							unit->oldState = esWaiting;
						}
						if (delivery->type != eSideDeliveryFrigate) {
							GetBestDriveOnTile(side, &x, &y);
							unit->targetX = x;
							unit->targetY = y;
							UnitAdjustState(unit, esMoving);
						} else if (gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorCarryall) {
							UnitAdjustState(unit, esLeavingBuilding);
						}
						unit->flags |= UFLAGS_DELIVERED;
						if (delivery->unitTypes[position + 1] == kDeliveryUnitTerminator) {
							unit->flags |= UFLAGS_LASTINDELIVERY;
						}
						unit->deliveryOrDeviationData = deliveryIndex;
						x = carrier->blockToX;
					}
				}
				delivery->unitTypes[position] = kDeliveryUnitDelivered;
			} else {
				result = false;
				delivery->status = eSideDeliveryInactive;
			}
		}
	}
	return result;
}

// 0x0049E6B0
u1 GetFacingRelativeToMap(s2 *x, s2 *y, u1 offset)
{
	u1 distance = offset + 4;
	u1 facing;
	u4 distanceX;
	u4 distanceY;
	if (*x > gGameMap.width / 2) {
		distanceX = gGameMap.width - *x;
	} else {
		distanceX = *x;
	}
	if (*y > gGameMap.height / 2) {
		distanceY = gGameMap.height - *y;
	} else {
		distanceY = *y;
	}
	if (distanceX < distanceY) {
		if (*x > gGameMap.width / 2) {
			*x = gGameMap.width + distance;
			facing = eMapEntryFacingFromRight;
		} else {
			*x = -distance;
			facing = eMapEntryFacingFromLeft;
		}
	} else {
		if (*y > gGameMap.height / 2) {
			*y = gGameMap.height + distance;
			facing = eMapEntryFacingFromBottom;
		} else {
			*y = -distance;
			facing = eMapEntryFacingFromTop;
		}
	}
	return facing;
}

// 0x0049E770
void MakeOrnithopter(u1 side, s4 entryX, s4 entryY, u1 targetX, u1 targetY)
{
	s4 type = gTemplateGroupIDs.ornithopter;
	u2 index;
	TUnit *unit;
	s2 x;
	s2 y;
	u1 facing;
	for (u4 attempt = 0; attempt < 3; attempt++) {
		index = ModelAddUnit(side, type, 5, 5, 5, 5, 0, 0);
		if (index != kNoPoolIndex) {
			unit = &GetSide(side)->objectArray[index].unit;
			x = entryX;
			y = entryY;
			facing = GetFacingRelativeToMap(&x, &y, attempt * 3);
			unit->x = x * kMapTilePixels * kPositionOnePixel;
			unit->y = y * kMapTilePixels * kPositionOnePixel;
			unit->targetX = targetX;
			unit->height = kAircraftHeightPixels * kPositionOnePixel;
			unit->targetY = targetY;
			unit->behaviorData = 12;
			unit->flags |= UFLAGS_NOAPPROACHSLOWDOWN | UFLAGS_TEMPORARYAIRCRAFT;
			UnitAdjustState(unit, esMoving);
			unit->facing = facing;
			unit->barrelFacing = facing;
		}
	}
}

// 0x0049E860
void LaunchDeathHand(u1 side, u1 targetX, u1 targetY)
{
	s4 type = gTemplateGroupIDs.deathHand;
	TSide *owner = GetSide(side);
	if (owner->fPrimaryHarkonnenPalace == kNoPoolIndex) {
		return;
	}
	TObject *object = &owner->objectArray[owner->fPrimaryHarkonnenPalace];
	TBuilding *palace = &object->building;
	s4 spawnX = POSITION_TO_TILE(palace->x);
	s4 spawnY = POSITION_TO_TILE(palace->y);
	s4 offsetX = gBuildingTemplateAttributes[palace->type].exitOffsetX;
	s4 offsetY = gBuildingTemplateAttributes[palace->type].exitOffsetY;
	owner = GetSide(side);
	object = &owner->objectArray[owner->fPrimaryHarkonnenPalace];
	palace = &object->building;
	u2 index = ModelAddUnit(side, type, spawnX, spawnY, spawnX, spawnY, offsetX, offsetY);
	if (index == kNoPoolIndex) {
		return;
	}
	TUnit *unit = &GetSide(side)->objectArray[index].unit;
	unit->targetX = targetX;
	unit->targetY = targetY;
	unit->behaviorData = 20;
	unit->flags |= UFLAGS_SKIPINFANTRYDRAW;
	UnitAdjustState(unit, esMoving);
	if (palace != NULL) {
		palace->flags |= BFLAGS_ANIMATIONONCE;
	}
	QueueHouseSound(HOUSE_SAMPLES("DEATHLAUNCHED"), eQueuedSoundAvoidDuplicates, 0, 1);
}

static inline u4 GetWeaponDamage(s1 weapon, u1 armour)
{
	return gWarheadData[gBulletTemplateAttributes[weapon].warhead].armourValues[armour] * gBulletTemplateAttributes[weapon].damage;
}

// 0x0049E9D0
s1 NewBestBullet(s1 primary, s1 secondary, u4 distanceSquared, u1 targetSide, u2 targetIndex, u1 targetKind)
{
	u1 armour = 0;
	bf airborne = false;
	if (primary == kNoWeapon) {
		DebugFatal("NewBestBullet", "no primary weapon");
	}
	if (targetIndex != kNoPoolIndex) {
		if (targetKind == eObjectKindUnit) {
			TUnit *target = &GetSide(targetSide)->objectArray[targetIndex].unit;
			armour = gUnitTemplateAttributes[target->type].armour;
			if (target->flags & UFLAGS_AIRBORNE) {
				airborne = true;
			}
		} else if (targetKind == eObjectKindBuilding) {
			s4 type = GetSide(targetSide)->objectArray[targetIndex].building.type;
			armour = gBuildingTemplateAttributes[type].armour;
		}
	}
	if (airborne) {
		if (gBulletTemplateAttributes[primary].antiAircraft) {
			return primary;
		}
		if (secondary >= 0 && gBulletTemplateAttributes[secondary].antiAircraft) {
			return secondary;
		}
		DebugFatal("NewBestBullet", "Trying to shoot air unit with no AA weapon");
	} else {
		if (secondary != kNoWeapon) {
			u4 primaryRange = gBulletTemplateAttributes[primary].range;
			u4 secondaryRange = gBulletTemplateAttributes[secondary].range;
			if (primaryRange < secondaryRange) {
				if (primaryRange * primaryRange >= distanceSquared) {
					if (GetWeaponDamage(primary, armour) > GetWeaponDamage(secondary, armour)) {
						return primary;
					}
					return secondary;
				}
				return secondary;
			}
			if (secondaryRange * secondaryRange >= distanceSquared) {
				if (GetWeaponDamage(primary, armour) > GetWeaponDamage(secondary, armour)) {
					return primary;
				}
				return secondary;
			}
			return primary;
		}
		return primary;
	}
	return primary;
}

// 0x0049EBF0
bf PickupCrate(TUnit *unit, u1 side, u2 index)
{
	bf result = false;
	if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorSandworm) {
		return false;
	}
	if (gGameMap.map[unit->blockToX + gCellRows[unit->blockToY]].flags & CFLAGS_HASCRATE) {
		u1 type = GetCrateFromMap(unit->blockToX, unit->blockToY);
		if (type != kCrateNotFound) {
			switch (type) {
			case eCrateCash:
				GetSide(side)->AddCashDrip(gMissionVariables.crateCash);
				if (gTemplateGroupIDs.cashExplosion != kNoExplosion) {
					ModelAddExplosion(side, gTemplateGroupIDs.cashExplosion, TILE_TO_CENTER_PIXEL(unit->blockToX), TILE_TO_CENTER_PIXEL(unit->blockToY),
						0, 0, 0, 0, 0);
					if (side == gSideId) {
						PlaySoundAt(gExplosionAttributes[gTemplateGroupIDs.cashExplosion].sound, unit->blockToX, unit->blockToY);
					}
				}
				break;
			case eCrateReveal:
				if (gTemplateGroupIDs.crateRevealExplosion != kNoExplosion) {
					ModelAddExplosion(side, gTemplateGroupIDs.crateRevealExplosion, TILE_TO_CENTER_PIXEL(unit->blockToX), TILE_TO_CENTER_PIXEL(unit->blockToY),
						0, 0, 0, 0, 0);
					if (side != gSideId) {
						break;
					}
					PlaySoundAt(gExplosionAttributes[gTemplateGroupIDs.crateRevealExplosion].sound, unit->blockToX, unit->blockToY);
				}
				if (side == gSideId) {
					RevealMap();
					BlitClipTImage(gRadarRevealedMap, 0, 0, gRadarUnshroudedMap, 0, false, 0);
				}
				break;
			case eCrateNoMap:
				if (gTemplateGroupIDs.crateNoMapExplosion != kNoExplosion) {
					ModelAddExplosion(side, gTemplateGroupIDs.crateNoMapExplosion, TILE_TO_CENTER_PIXEL(unit->blockToX), TILE_TO_CENTER_PIXEL(unit->blockToY),
						0, 0, 0, 0, 0);
					if (side != gSideId) {
						break;
					}
					PlaySoundAt(gExplosionAttributes[gTemplateGroupIDs.crateNoMapExplosion].sound, unit->blockToX, unit->blockToY);
				}
				if (side == gSideId) {
					ClearTImage(gRadarRevealedMap, 0, 0);
#if DUNE_PATCH > 102
					if (GetMapShroudChecksum() != gLastMapShroudChecksum) {
						gPlayerCheatReportFlags[gSideId] |= CHEATREPORTFLAGS_SHROUDOFF;
					}
#endif
					us4 x;
					for (us4 y = 0; y < gGameMap.height; y++) {
						for (x = 0; x < gGameMap.width; x++) {
							gGameMap.map[x + gCellRows[y]].shroudIndex = 1;
						}
					}
#if DUNE_PATCH > 102
					gLastMapShroudChecksum = GetMapShroudChecksum();
#endif
					UpdateSideVisibility(side);
				}
				break;
			case eCrateUnit: {
				u1 group;
				u1 behavior;
				do {
#line SOURCE_LINE(8885, 8915, 8928) SOURCE_FILE(unit.cpp)
					group = Random(__FILE__, __LINE__) % gSetupUnitTemplateCount;
#line 4644 SOURCE_FILE(unit.cpp)
					behavior = gUnitTemplateAttributes[GetSide(side)->MyVersionOfUnit(group, false)].behavior;
				} while (behavior == eUnitBehaviorSandworm || behavior == eUnitBehaviorFrigate || behavior == eUnitBehaviorOrnithopter || behavior == eUnitBehaviorCarryall || behavior == eUnitBehaviorDeathHand);
				if (gUnitTemplateAttributes[GetSide(side)->MyVersionOfUnit(group, false)].isInfantry) {
					for (u4 i = 0; i < 5; i++) {
						do {
#line SOURCE_LINE(8896, 8926, 8939) SOURCE_FILE(unit.cpp)
							group = Random(__FILE__, __LINE__) % gSetupUnitTemplateCount;
#line 4652 SOURCE_FILE(unit.cpp)
						} while (!gUnitTemplateAttributes[GetSide(side)->MyVersionOfUnit(group, false)].isInfantry);
						ModelAddUnit(side, GetSide(side)->MyVersionOfUnit(group, false), unit->blockToX, unit->blockToY, unit->blockToX, unit->blockToY, 0, 0);
					}
				} else {
					ModelAddUnit(side, GetSide(side)->MyVersionOfUnit(group, false), unit->blockToX, unit->blockToY, unit->blockToX, unit->blockToY, 0, 0);
				}
				result = true;
				break;
			}
			case eCrateExplode:
				ModelAddExplosion(side, gTemplateGroupIDs.whiteDeathExplosion, TILE_TO_CENTER_PIXEL(unit->blockToX), TILE_TO_CENTER_PIXEL(unit->blockToY),
					0, 0, 0, 0, 0);
				if (side == gSideId) {
					PlaySoundAt(gExplosionAttributes[gTemplateGroupIDs.whiteDeathExplosion].sound, unit->blockToX, unit->blockToY);
				}
				if (gTemplateGroupIDs.crateBullet != kNoBullet) {
					DamageTiles(TILE_TO_CENTER_PIXEL(unit->blockToX), TILE_TO_CENTER_PIXEL(unit->blockToY),
						0, gTemplateGroupIDs.crateBullet, side, kNoPoolIndex, false);
				}
				break;
			case eCrateStealth:
				ApplyStealthCrate(unit->blockToX, unit->blockToY, side);
				if (gTemplateGroupIDs.crateStealthExplosion != kNoExplosion) {
					ModelAddExplosion(side, gTemplateGroupIDs.crateStealthExplosion, TILE_TO_CENTER_PIXEL(unit->blockToX), TILE_TO_CENTER_PIXEL(unit->blockToY),
						0, 0, 0, 0, 0);
					if (side == gSideId) {
						PlaySoundAt(gExplosionAttributes[gTemplateGroupIDs.crateStealthExplosion].sound, unit->blockToX, unit->blockToY);
					}
				}
				break;
			case eCrateSpiceRange4:
				SpiceMound(unit->blockToX, unit->blockToY, 4);
				break;
			case eCrateSpiceRange5:
				SpiceMound(unit->blockToX, unit->blockToY, 5);
				break;
			case eCrateSpiceRange6:
				SpiceMound(unit->blockToX, unit->blockToY, 6);
				break;
			case eCrateRepeatingSpiceBloom:
				break;
			default:
				DebugFatal("UNIT.CPP", "Someone picked up an unsupported crate type (%d)", type);
			}
		}
	}
	return result;
}

// 0x0049F1B0
void ApplyStealthCrate(u1 tileX, u1 tileY, u1 side)
{
	TUnit *unit;
	s4 dx;
	s4 dy;
	for (TObject *unitObject = GetSide(side)->unitHead; unitObject; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		dx = unit->blockFromX - tileX;
		dy = unit->blockFromY - tileY;
		if ((u4)(dx * dx + dy * dy) < 9) {
			if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorSaboteur) {
				unit->behaviorData = kSaboteurConcealmentLimit;
			} else if (!UnitIsConcealed(unit)) {
				unit->concealmentCountdown = 0;
				unit->flags |= UFLAGS_CANCONCEAL;
			}
		}
	}
}

// 0x0049F240
void PlayUnitResponse(bf confirmation)
{
	u4 house = gSideHouseIDs[gSideId];
	s4 type = -1;
	u4 priority = 0;
	if (house >= 3) {
		DebugFatal("PlayUnitResponse", "house >= 3");
	}
	TUnit *unit;
	for (TObject *unitObject = GetSide(gSideId)->unitHead; unitObject; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (unit->selectedGroup && gUnitTemplateAttributes[unit->type].responsePriority >= priority) {
			type = unit->type;
			priority = gUnitTemplateAttributes[unit->type].responsePriority;
		}
	}
	if (type >= 0) {
		u4 variant = gGameTicks % 3U;
		if (!confirmation) {
			QueueSound(gUnitTemplateAttributes[type].reportingSounds[house][variant], eQueuedSoundRequireEmptyQueue, 0, 0);
		} else {
			QueueSound(gUnitTemplateAttributes[type].confirmationSounds[house][variant], eQueuedSoundRequireEmptyQueue, 0, 0);
		}
	}
}

// 0x0049F310
void UnitStartColourFlash(TUnit *unit)
{
	unit->colourFlashCountdown = kColourFlashInitialCountdown;
}

// 0x0049F320
void BuildingStartColourFlash(TBuilding *building)
{
	building->colourFlashCountdown = kColourFlashInitialCountdown;
}

// 0x0049F330
bf ClearTileAirborneOccupancy(u1 tileX, u1 tileY)
{
	if (tileX < gGameMap.width && tileY < gGameMap.height) {
		gGameMap.map[tileX + gCellRows[tileY]].flags &= ~CFLAGS_AIRBORNEOCCUPANCY;
		return false;
	}
	return false;
}

// 0x0049F370
bf SetTileAirborneOccupancy(u1 tileX, u1 tileY)
{
	if (tileX < gGameMap.width && tileY < gGameMap.height) {
		gGameMap.map[tileX + gCellRows[tileY]].flags |= CFLAGS_AIRBORNEOCCUPANCY;
		return false;
	}
	return false;
}

// 0x0049F3B0
u4 GetSpeed(TUnit *unit, u1 unusedSide)
{
	u4 flags = gGameMap.map[unit->blockFromX + gCellRows[unit->blockFromY]].flags;
	u4 theSpeed = gUnitTemplateAttributes[unit->type].speed;
	if (flags & CFLAGS_CONCRETE) {
		theSpeed = theSpeed * kConcreteSpeedFactor;
	} else {
		u4 terrain = flags >> kMapCellTerrainShift;
		if (terrain >= kSpeedTerrainCount) {
			DebugFatal("Unit.cpp", "GetSpeed: Terrain type is %d", terrain);
		}
		u1 vehicle = gUnitTemplateAttributes[unit->type].vehicleType;
		if (vehicle >= kVehicleTypeCount) {
			DebugFatal("Unit.cpp", "GetSpeed: Vehicle type is %d", vehicle);
		}

		theSpeed = theSpeed * gSpeedFactors[terrain][vehicle];
	}
	if (!theSpeed) {
		DebugFatal("GetSpeed", "theSpeed == 0");
	}
	return theSpeed;
}

// 0x0049F4A0
bf UnitCanMove(TUnit *unit, s4 allowAwaitingPickup)
{
	/// #TODO Which action puts a unit in esUnknownState20 and prevents movement orders?
	if (unit != NULL) {
		s4 state = unit->state;
		if ((state != esAwaitingPickup || allowAwaitingPickup == 1) &&
			state != esMovingSimple &&
			state != esUnknownState20 &&
			(unit->flags & (UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) == 0) {
			return true;
		}
	}
	return false;
}

// 0x0049F4D0
void UpdateSideVisibility(u1 side)
{
#if DUNE_PATCH > 102
	CheckMapShroud();
#endif
	for (u1 i = 0; i < 8; i++) {
		HandleUnitShroudCircles();
	}
	TBuilding *building;
	for (TObject *buildingObject = GetSide(side)->buildingHead; buildingObject; buildingObject = buildingObject->next) {
		building = &buildingObject->building;
		RevealBuildingShroud(building->type, building->x / kMapTilePixels / kPositionOnePixel, (building->y / kPositionOnePixel - gBuildingTemplateAttributes[building->type].artHeight) / kMapTilePixels);
	}
#if DUNE_PATCH > 102
	gLastMapShroudChecksum = GetMapShroudChecksum();
#endif
}

// 0x0049F580
bf UnitBeginConcealment(TUnit *unit)
{
	if (!(unit->flags & UFLAGS_CANCONCEAL)) {
		return false;
	}
	if (!unit->concealmentCountdown) {
		unit->concealmentCountdown = 22;
	} else {

		unit->concealmentCountdown = 22 - unit->concealmentCountdown;
	}
	unit->flags |= UFLAGS_STEALTH;
	return true;
}

// 0x0049F5C0
bf UnitEndConcealment(TUnit * volatile unit)	// FORCED: TUnit *unit
{
	TUnit *concealed = unit;
	u1 countdown = concealed->concealmentCountdown;

	if (!(concealed->flags & UFLAGS_STEALTH) || countdown != 0) {
		return false;
	}
	concealed->concealmentCountdown = 22;
	concealed->flags &= ~UFLAGS_STEALTH;
	return true;
}

// 0x0049F5F0
bf UnitIsConcealed(TUnit *unit)
{
	if (!(unit->flags & UFLAGS_CANCONCEAL)) {
		return false;
	}
	if (unit->flags & UFLAGS_STEALTH) {
		return true;
	}
	if (unit->concealmentCountdown > 1) {
		return true;
	}
	return false;
}

// 0x0049F610
void UnitUpdateConcealment(TUnit *unit, u1 side)
{
	bf inhibited = false;
	if (!(unit->flags & UFLAGS_CANCONCEAL) && !unit->concealmentCountdown) {
		unit->flags &= ~UFLAGS_STEALTH;
		return;
	}
	if ((unit->flags & UFLAGS_STEALTH) && side != gSideId) {
		unit->selectedGroup = false;
	}
	if (unit->concealmentCountdown) {
		unit->concealmentCountdown--;
	}
	if (unit->concealmentCountdown) {
		return;
	}
	if (unit->flags & UFLAGS_STEALTH) {
		if (unit->activityAge < 5 || unit->state == esThumping || unit->state == esDevastatorCountdown) {
			UnitEndConcealment(unit);
			inhibited = true;
		} else if (HasOtherSideConcealmentDetectorNearTile(unit->blockFromX, unit->blockFromY, side, 1)) {
			UnitEndConcealment(unit);
			inhibited = true;
		}
	} else if (HasOtherSideConcealmentDetectorNearTile(unit->blockFromX, unit->blockFromY, side, 1)) {
		inhibited = true;
	}
	if ((us4)unit->health < (us4)(gUnitTemplateAttributes[unit->type].hitPoints / 3) && UnitIsConcealed(unit)) {
		UnitEndConcealment(unit);
		return;
	}
	if (!inhibited && !(unit->flags & UFLAGS_STEALTH)) {
		if (unit->activityAge < 5 || unit->state == esThumping || unit->state == esDevastatorCountdown) {
			inhibited = true;
		}
		if (!inhibited && unit->firingAge > gUnitTemplateAttributes[unit->type].rateOfFire / 8 + 1) {
			if (unit->state != esAwaitingPickup && unit->state != esBeingCarried) {
				UnitBeginConcealment(unit);
			}
		}
	}
}

// 0x0049F750
bf HasOtherSideConcealmentDetectorNearTile(u1 x, u1 y, u1 side, u1 radius)
{
	bf found = false;
	s4 left = max(0, x - radius);
	s4 top = max(0, y - radius);
	s4 right = min(gGameMap.width - 1, x + radius + 1);
	s4 bottom = min(gGameMap.height - 1, y + radius + 1);
	for (s4 row = top; row < bottom; row++) {
		for (s4 column = left; column < right; column++) {
			u4 flags = gGameMap.map[column + gCellRows[row]].flags;
			if ((flags & kMapCellSideMask) != side) {
				if (flags & CFLAGS_INFANTRYSLOTS) {
					found = true;
				} else if (flags & CFLAGS_WALLORTURRET) {
					TBuilding *building = GetBuildingOnTile(column, row);
					if (building != NULL && gBuildingTemplateAttributes[building->type].primaryWeapon != kNoWeapon) {
						found = true;
					}
				}
			}
		}
	}
	return found;
}

// 0x0049F870
void MakeSidesHostile(u1 firstSide, u1 secondSide)
{
	gDiplomacy[firstSide][secondSide] = eSideDiplomacyHostile;
	gDiplomacy[secondSide][firstSide] = eSideDiplomacyHostile;
	if (secondSide == gSideId) {
		ch textKey[100];
		wsprintfA(textKey, "NeutralBecomeHostile%d", gSideHouseIDs[firstSide]);
		QueueMessage(GetTextString(GetTextID(textKey), true), -1);
	}
}

// 0x0049F8F0
void CrushUnit(TUnit *unit, u1 side, u2 index, u1 attackingSide, u2 attackingIndex)
{
	if (unit->state == esDestroyed || (unit->flags & (UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED))) {
		return;
	}
	unit->damageSourceSide = attackingSide;
	unit->damageSourceIndex = attackingIndex;
	GetSide(side)->unitsLost++;
	GetSide(side)->fUnitsLostByType[unit->type]++;
	/// #BUG The kill total rises, but the per-side tally credits a kill against the attacker's own side.
	GetSide(unit->damageSourceSide)->fUnitsKilledByTypeAndSide[unit->type][attackingSide]++;
	GetSide(unit->damageSourceSide)->unitsKilled++;
	UnitSetInfantryAnimation(unit, 13);
	DestroyUnit(side, index);
	PlaySoundAt(GetSampleID("S_CRUSHMAN"), unit->blockFromX, unit->blockFromY);
	unit->flags |= UFLAGS_REMOVEDFROMOCCUPANCY;
	u4 mask = CFLAGS_FIRSTINFANTRYSLOTMASK << unit->cellSlotFrom;
	gGameMap.map[unit->blockFromX + gCellRows[unit->blockFromY]].flags &= ~mask;
	if (unit->flags & UFLAGS_BLOCKTOMARKED) {
		mask = CFLAGS_FIRSTINFANTRYSLOTMASK << unit->cellSlotTo;
		gGameMap.map[unit->blockToX + gCellRows[unit->blockToY]].flags &= ~mask;
	}
}

// 0x0049FA50
bf CheckUnitCrushContacts(TUnit *unit, u1 side, u2 index)
{
	bf contacted = false;
	u4 flags = gGameMap.map[unit->blockFromX + gCellRows[unit->blockFromY]].flags;
	u1 occupyingSide = flags & kMapCellSideMask;
	for (TObject *otherObject = GetSide(occupyingSide)->unitHead; otherObject; otherObject = otherObject->next) {
		TUnit *other = &otherObject->unit;
		if (other->blockFromX == unit->blockFromX && other->blockFromY == unit->blockFromY) {
			u4 distance = max(abs(unit->x / kPositionOnePixel - other->x / kPositionOnePixel), abs(unit->y / kPositionOnePixel - other->y / kPositionOnePixel));
			if (distance < kMapTileCenterPixels) {
				/// #BUG Sets contacted even when CrushUnit refuses.
				CrushUnit(unit, side, index, occupyingSide, otherObject->index);
				contacted = true;
			}
		}
	}
	return contacted;
}

// 0x0049FB40
bf IsDeviatedUnitOldSidePresent(TUnit *unit)
{
	if (!(unit->flags & UFLAGS_DEVIATED)) {
		return false;
	}
	if (unit->oldSide >= kMaxSides) {
		DebugFatal("Unit.CPP", "oldSide illegal for deviated unit");
	}
	u1 oldSide = unit->oldSide;
	if (gBuildingsExist[oldSide] == true || gUnitsExist[oldSide] == true) {
		return true;
	}
	return false;
}
