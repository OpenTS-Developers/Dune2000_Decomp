/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "coordinates.h"
#include "error.h"
#include "map.h"
#include "unit.h"
#include "setup.h"
#include "pathfind.h"
#include "world.h"

#include <stdlib.h>
#include <string.h>

enum ePathTraceStatus {
	ePathTraceReached = 2,
	ePathTraceBlocked = 3,
	ePathTraceStopped = 4
};

s4 RotateFacing45(s4 angle, s4 clockwise);
u1 GetBestAngle(POINT start, POINT target);
POINT *RemovePathLoop(POINT unused, POINT *points, u4 *count);
POINT *RemoveAdjacentPathDetours(POINT square, POINT *points, u4 *count);
void TracePathAroundObstacle(POINT start, POINT target,
	u1 angle, POINT *points1, u4 *count1,
	u4 *waypoint1, POINT *points2, u4 *count2,
	u4 *waypoint2, POINT pathStart, TUnit *unit,
	u1 side, s4 routeMode, s4 *status1, s4 *status2);
bf FindCloserPathPoint(POINT *points, u4 count,
	POINT start, POINT target, u4 *distance,
	u4 *waypointIndex, u4 *closestIndex);
s4 TracePathAlongObstacle(POINT start, POINT target,
	u1 angle, POINT *points, u4 *count, u4 *waypoint,
	POINT pathStart, bf clockwise, TUnit *unit, u1 side, s4 routeMode);
void InitializePathLine(POINT start, POINT target,
	s4 *minorIncrement, s4 *diagonalIncrement, s4 *diagonalX, s4 *diagonalY,
	s4 *majorX, s4 *majorY, s4 *error);
POINT AdvancePathLine(POINT square, s4 minorIncrement, s4 diagonalIncrement,
	s4 diagonalX, s4 diagonalY, s4 majorX, s4 majorY, s4 *error);
void BuildPathObstacleWaypoints(POINT start, POINT target, TUnit *unit, u1 side, s4 routeMode);

#define kPathSimplificationScanLimit 12

LAYOUT_CHECK(PathPointCoordinatesCheck, offsetof(POINT, x) == 0 && offsetof(POINT, y) == 4
	&& sizeof(((POINT *)0)->x) == 4 && sizeof(((POINT *)0)->y) == 4
	&& sizeof(POINT) == 8 && (s4)-1 < 0);
LAYOUT_CHECK(PathUnitRouteStorageCheck, offsetof(TUnit, routeX) == 0x5C && offsetof(TUnit, routeY) == 0x68
	&& sizeof(((TUnit *)0)->routeX) == 12 && sizeof(((TUnit *)0)->routeY) == 12
	&& offsetof(TUnit, routeMode) == 0x75 && sizeof(((TUnit *)0)->routeMode) == 1
	&& offsetof(TUnit, routeLength) == 0x76 && sizeof(((TUnit *)0)->routeLength) == 2);

// 0x006D1928
POINT gRightProbePathPoints[kMaxPathPoints + 1] = {0};
// 0x006D3870
POINT gLeftProbePathPoints[kMaxPathPoints + 1] = {0};
// 0x006D57B8
POINT gPathObstacleStarts[kPathObstacleCapacity] = {0};
// 0x006D5BB8
POINT gPathObstacleEnds[kPathObstacleCapacity] = {0};

// 0x006D5FB8
u4 gRightProbePathStartIndex = 0;
// 0x006D5FBC
u4 gRightProbePathCount = 0;
// 0x006D5FC0
u4 gLeftProbePathStartIndex = 0;
// 0x006D5FC4
u4 gLeftProbePathCount = 0;
// 0x006D5FC8
u4 gPathObstacleStartCount = 0;
// 0x006D5FCC
u4 gPathObstacleEndCount = 0;

// 0x0045D990
s4 CanUnitUseSquare(POINT square, TUnit *unit, u1 side, s4 routeMode)
{
	bf canCrush = gUnitTemplateAttributes[unit->type].canCrush;
	bf isInfantry = gUnitTemplateAttributes[unit->type].isInfantry;
	if (square.x < 0 || square.y < 0 || square.x >= gGameMap.width || square.y >= gGameMap.height) {
		return 0;
	}
	u4 flags = gGameMap.map[gCellRows[square.y] + square.x].flags;
	u4 occupancy = flags & CFLAGS_DEPLOYOCCUPIEDMASK;
	u4 occupantSide = flags & kMapCellSideMask;
	if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorSandworm) {
		if (flags & CFLAGS_SAND) {
			if (!(flags & CFLAGS_SANDWORMOCCUPANCY)) {
				return 1;
			}
		}
		return 0;
	}
	if (!isInfantry && !(flags & CFLAGS_ARRIVALBLOCKEDMASK) && (flags & CFLAGS_HASBUILDING)
		&& (flags & CFLAGS_BUILDINGBLOCKED) && side == occupantSide) {
		return 1;
	}
	if (unit->state == esRepairApproach) {
		if (!(flags & CFLAGS_ARRIVALBLOCKEDMASK) && (flags & CFLAGS_HASBUILDING) && side == occupantSide) {
			TBuilding *building = GetBuilding(side, unit->repairPadIndex);
			if (building != NULL && IsBuildingTile(building, square.x, square.y)) {
				return 1;
			}
		}
	} else if (unit->state == esAttackingBuilding) {
		if (flags & CFLAGS_HASBUILDING) {
			TBuilding *building = GetBuilding(unit->enemySide, unit->enemyIndex);
			if (building != NULL && IsBuildingTile(building, square.x, square.y)) {
				return 1;
			}
		}
	} else if (unit->state == esAttackingUnit) {
		if (!(abs(unit->blockFromX - square.x) <= 1 && abs(unit->blockFromY - square.y) <= 1) && (flags & CFLAGS_ARRIVALBLOCKEDMASK)) {
			TUnit *target = GetUnit(unit->enemySide, unit->enemyIndex);
			if (target != NULL && IsUnitOnTile(target, square.x, square.y)) {
				return 1;
			}
		}
	}
	if (routeMode == ePathRouteStrictOccupancy) {
		if (isInfantry) {
			if (!(flags & CFLAGS_WALKABLE)) {
				return 0;
			}
			if (flags & (CFLAGS_HASUNIT | CFLAGS_HASBUILDING)) {
				return 0;
			}
			if (flags & CFLAGS_INFANTRYSLOTS) {
				if (occupantSide != side) {
					return 0;
				}
				u4 freeSlots = GetFreeInfantrySlotMask(flags);
				return freeSlots != 0;
			}
			return 1;
		} else {
			if (!(flags & CFLAGS_DRIVEABLE)) {
				return 0;
			}
			if (flags & (CFLAGS_HASUNIT | CFLAGS_HASBUILDING)) {
				return 0;
			}
			if (flags & CFLAGS_INFANTRYSLOTS) {
				if (!canCrush) {
					return 0;
				}
				return gDiplomacy[side][occupantSide] != 0;
			}
			return 1;
		}
	} else if (routeMode == ePathRouteMovingFriendlyOccupancy) {
		if (isInfantry) {
			if (!(flags & CFLAGS_WALKABLE)) {
				return 0;
			}
			if (flags & CFLAGS_HASBUILDING) {
				return 0;
			}
			if (occupancy == 0) {
				return 1;
			}
			if ((flags & CFLAGS_INFANTRYSLOTS) && occupantSide == side && GetFreeInfantrySlotMask(flags)) {
				return 1;
			}
			if (gDiplomacy[side][occupantSide]) {
				return 0;
			}
			u1 sideOut;
			u2 indexOut;
			TUnit *occupant = GetUnitOnTile(square.x * kMapTilePixels, square.y * kMapTilePixels, &sideOut, &indexOut, false);
			if (occupant != NULL) {
				return UnitHasMovement(occupant) != 0;
			}
			return 0;
		}
		if (!(flags & CFLAGS_DRIVEABLE)) {
			return 0;
		}
		if (flags & CFLAGS_HASBUILDING) {
			return 0;
		}
		if (occupancy != 0 && gDiplomacy[side][occupantSide]) {
			if (flags & CFLAGS_HASUNIT) {
				return 0;
			}
			if (flags & CFLAGS_INFANTRYSLOTS) {
				if (canCrush) {
					return 1;
				}
			}
			return 0;
		} else if (occupancy != 0) {
			u1 sideOut;
			u2 indexOut;
			TUnit *occupant = GetUnitOnTile(square.x * kMapTilePixels, square.y * kMapTilePixels, &sideOut, &indexOut, false);
			if (occupant == NULL) {
				return 0;
			}
			return UnitHasMovement(occupant) != 0;
		} else {
			return 1;
		}
	} else if (routeMode == ePathRouteFriendlyOccupancy) {
		if (isInfantry) {
			if (!(flags & CFLAGS_WALKABLE)) {
				return 0;
			}
			if (flags & CFLAGS_HASBUILDING) {
				return 0;
			}
			if (occupancy != 0 && gDiplomacy[side][occupantSide]) {
				return 0;
			}
			return 1;
		} else {
			if (!(flags & CFLAGS_DRIVEABLE)) {
				return 0;
			}
			if (flags & CFLAGS_HASBUILDING) {
				return 0;
			}
			if (occupancy != 0 && gDiplomacy[side][occupantSide]) {
				if (flags & CFLAGS_HASUNIT) {
					return 0;
				}
				if (flags & CFLAGS_INFANTRYSLOTS) {
					if (canCrush) {
						return 1;
					}
				}
				return 0;
			} else {
				return 1;
			}
		}
	} else if (routeMode == ePathRouteTerrainAndBuildings) {
		if (isInfantry) {
			if (!(flags & CFLAGS_WALKABLE)) {
				return 0;
			}
			if (flags & CFLAGS_WALLORTURRET) {
				if (!gDiplomacy[side][occupantSide]) {
					return 0;
				}
			} else {
				if (flags & CFLAGS_HASBUILDING) {
					return 0;
				}
			}
			return 1;
		} else {
			if (!(flags & CFLAGS_DRIVEABLE)) {
				return 0;
			}
			if (flags & CFLAGS_WALLORTURRET) {
				if (!gDiplomacy[side][occupantSide]) {
					return 0;
				}
			} else {
				if (flags & CFLAGS_HASBUILDING) {
					return 0;
				}
			}
			return 1;
		}
	} else {
		DebugFatal("CanUnitUseSquare", "Invalid routeMode %d", routeMode);
	}
	return 0;
}

// 0x0045DE30
POINT GetNextSquareInDirection(POINT square, s4 facing)
{
	if (facing < 0 || facing >= kFacingCount) {
		DebugFatal("GetNextSquareInDirection", "Invalid facing %d", facing);
	}
	if (facing == ePathGridFacingNorth || facing == ePathGridFacingNorthEast || facing == ePathGridFacingNorthWest) {
		square.y--;
	}
	if (facing == ePathGridFacingNorthEast || facing == ePathGridFacingEast || facing == ePathGridFacingSouthEast) {
		square.x++;
	}
	if (facing == ePathGridFacingSouthEast || facing == ePathGridFacingSouth || facing == ePathGridFacingSouthWest) {
		square.y++;
	}
	if (facing == ePathGridFacingSouthWest || facing == ePathGridFacingWest || facing == ePathGridFacingNorthWest) {
		square.x--;
	}
	return square;
}

// 0x0045DEB0
s4 RotateFacing45(s4 angle, s4 clockwise)
{
	if (clockwise) {
		angle = (angle + (kFacingCount + kFacingGridStep)) % kFacingCount;
	} else {
		angle = (angle + (kFacingCount - kFacingGridStep)) % kFacingCount;
	}
	return angle;
}

// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x8002B810
bf IsFirstPointCloser(POINT first, POINT second, POINT target)
{
	float firstDistance = ((float)first.x - (float)target.x) * ((float)first.x - (float)target.x)
		+ ((float)first.y - (float)target.y) * ((float)first.y - (float)target.y);
	float secondDistance = ((float)second.x - (float)target.x) * ((float)second.x - (float)target.x)
		+ ((float)second.y - (float)target.y) * ((float)second.y - (float)target.y);
	return firstDistance <= secondDistance;
}

// 0x0045DEE0
bf TryFindFreeAdjacentSquare(POINT from, TUnit *unit, u1 side, POINT *next, s4 routeMode)
{
	s4 clockwiseFacing = unit->facing & ~(kFacingGridStep - 1);
	*next = GetNextSquareInDirection(from, clockwiseFacing);
	if (CanUnitUseSquare(*next, unit, side, routeMode)) {
		return true;
	}
	s4 counterclockwiseFacing = unit->facing & ~(kFacingGridStep - 1);
	for (u4 attempts = 0; attempts < kFacingCount / kFacingGridStep / 2; attempts++) {
		clockwiseFacing += kFacingGridStep;
		if (clockwiseFacing >= kFacingCount) {
			clockwiseFacing = ePathGridFacingNorth;
		}
		*next = GetNextSquareInDirection(from, clockwiseFacing);
		if (CanUnitUseSquare(*next, unit, side, routeMode)) {
			return true;
		}
		counterclockwiseFacing -= kFacingGridStep;
		if (counterclockwiseFacing < 0) {
			counterclockwiseFacing = ePathGridFacingNorthWest;
		}
		*next = GetNextSquareInDirection(from, counterclockwiseFacing);
		if (CanUnitUseSquare(*next, unit, side, routeMode)) {
			return true;
		}
	}
	return false;
}

// 0x0045DFE0
u1 GetFacing(s4 sourceX, s4 sourceY, s4 targetX, s4 targetY)
{
	u1 facing = (GetFacingXY(sourceX - targetX, targetY - sourceY) + (kFineAnglePerFacing / 2)) % kFineAngleCount / kFineAnglePerFacing;
	return facing;
}

// 0x0045E020
u1 GetGridFacing(s4 sourceX, s4 sourceY, s4 targetX, s4 targetY)
{
	u1 facing = (GetFacingXY(sourceX - targetX, targetY - sourceY) + (kFineAnglePerFacing / 2)) % kFineAngleCount / kFineAnglePerFacing;
	return facing & ~(kFacingGridStep - 1);
}

// 0x0045E060
POINT GetNextSquareOnLineToTarget(POINT start, POINT target)
{
	if (start.x == target.x && start.y == target.y) {
		return start;
	}
	u1 facing = GetGridFacing(start.x, start.y, target.x, target.y);
	target = GetNextSquareInDirection(start, facing);
	if (target.x < 0 || target.x >= gGameMap.width || target.y < 0 || target.y >= gGameMap.height) {
		DebugFatal("GetNextSquareOnLineToTarget", "Invalid next %d,%d", target.x, target.y);
	}
	return target;
}

// 0x0045E0E0
u1 GetBestAngle(POINT start, POINT target)
{
	s4 deltaX = target.x - start.x;
	s4 deltaY = start.y - target.y;
	if (deltaX == 0 && deltaY == 0) {
		DebugFatal("GetBestAngle", "Invalid parameters");
	}
	if (deltaX >= 0 && deltaY >= 0) {
		if (deltaX < deltaY) {
			return ePathGridFacingNorth;
		}
		if (deltaX == deltaY) {
			return ePathGridFacingNorthEast;
		}
		return ePathGridFacingEast;
	}
	if (deltaX >= 0 && deltaY <= 0) {
		if (deltaX < abs(deltaY)) {
			return ePathGridFacingSouth;
		}
		if (deltaX == abs(deltaY)) {
			return ePathGridFacingSouthEast;
		}
		return ePathGridFacingEast;
	}
	if (deltaX <= 0 && deltaY <= 0) {
		if (abs(deltaX) < abs(deltaY)) {
			return ePathGridFacingSouth;
		}
		if (abs(deltaX) == abs(deltaY)) {
			return ePathGridFacingSouthWest;
		}
		return ePathGridFacingWest;
	}
	if (abs(deltaX) < deltaY) {
		return ePathGridFacingNorth;
	}
	if (abs(deltaX) == deltaY) {
		return ePathGridFacingNorthWest;
	}
	return ePathGridFacingWest;
}

// The same square or one of its eight neighbours.
#define IS_ADJACENT(a, b) (abs((a).x - (b).x) <= 1 && abs((a).y - (b).y) <= 1)

// 0x0045E1A0
s4 TracePathAlongObstacle(POINT start, POINT target,
	u1 angle, POINT *points, u4 *count, u4 *waypoint,
	POINT pathStart, bf clockwise, TUnit *unit, u1 side, s4 routeMode)
{
	POINT current = start;
	POINT *write = points + *count;
	u4 steps = *count;
	u4 nearStart = 0;
	for (;;) {
		POINT next;
		u4 attempts = 0;
		do {
			angle = RotateFacing45(angle, !clockwise);
			next = GetNextSquareInDirection(current, angle);
			if (++attempts > kFacingCount / kFacingGridStep) {
				return ePathTraceBlocked;
			}
		} while (!CanUnitUseSquare(next, unit, side, routeMode) && (next.x != pathStart.x || next.y != pathStart.y));
		*write++ = next;
		(*count)++;
		if (++steps >= kMaxPathPoints) {
			return ePathTraceStopped;
		}
		if (next.x == pathStart.x && next.y == pathStart.y) {
			*waypoint = *count;
		}
		current = next;
		if (IS_ADJACENT(current, target)) {
			if (CanUnitUseSquare(target, unit, side, routeMode)) {
				*write = target;
				(*count)++;
				return ePathTraceReached;
			}
			return ePathTraceStopped;
		}
		if (IS_ADJACENT(current, start)) {
			if (++nearStart > kFacingCount / kFacingGridStep) {
				return ePathTraceStopped;
			}
		}
		angle = RotateFacing45(angle, clockwise);
		angle = RotateFacing45(angle, clockwise);
		angle = RotateFacing45(angle, clockwise);
	}
}

// 0x0045E3B0
void TracePathAroundObstacle(POINT start, POINT target,
	u1 angle, POINT *rightProbePoints, u4 *rightProbeCount,
	u4 *rightProbeStartIndex, POINT *leftProbePoints, u4 *leftProbeCount,
	u4 *leftProbeStartIndex, POINT pathStart, TUnit *unit,
	u1 side, s4 routeMode, s4 *rightProbeStatus, s4 *leftProbeStatus)
{
	POINT rightProbeCurrent = start;
	POINT leftProbeCurrent = start;
	POINT *rightProbeWrite = rightProbePoints + *rightProbeCount;
	POINT *leftProbeWrite = leftProbePoints + *leftProbeCount;
	u1 rightProbeFacing = angle;
	u1 leftProbeFacing = angle;
	u4 rightProbeSteps = *rightProbeCount;
	u4 leftProbeSteps = *leftProbeCount;
	u4 rightProbeStartVisits = 0;
	u4 leftProbeStartVisits = 0;
	POINT rightProbeNext;
	POINT leftProbeNext;
	u4 attempts;
	for (;;) {
		attempts = 0;
		do {
			rightProbeFacing = RotateFacing45(rightProbeFacing, true);
			rightProbeNext = GetNextSquareInDirection(rightProbeCurrent, rightProbeFacing);
			if (++attempts > kFacingCount / kFacingGridStep) {
				*rightProbeStatus = ePathTraceBlocked;
				*leftProbeStatus = ePathTraceBlocked;
				return;
			}
		} while (!CanUnitUseSquare(rightProbeNext, unit, side, routeMode) && (rightProbeNext.x != pathStart.x || rightProbeNext.y != pathStart.y));
		attempts = 0;
		do {
			leftProbeFacing = RotateFacing45(leftProbeFacing, false);
			leftProbeNext = GetNextSquareInDirection(leftProbeCurrent, leftProbeFacing);
			if (++attempts > kFacingCount / kFacingGridStep) {
				*rightProbeStatus = ePathTraceBlocked;
				*leftProbeStatus = ePathTraceBlocked;
				return;
			}
		} while (!CanUnitUseSquare(leftProbeNext, unit, side, routeMode) && (leftProbeNext.x != pathStart.x || leftProbeNext.y != pathStart.y));

		*rightProbeWrite++ = rightProbeNext;
		(*rightProbeCount)++;
		if (++rightProbeSteps >= kMaxPathPoints) {
			*rightProbeStatus = ePathTraceStopped;
			*leftProbeStatus = ePathTraceStopped;
			return;
		}
		*leftProbeWrite++ = leftProbeNext;
		(*leftProbeCount)++;
		if (++leftProbeSteps >= kMaxPathPoints) {
			*rightProbeStatus = ePathTraceStopped;
			*leftProbeStatus = ePathTraceStopped;
			return;
		}
		if (rightProbeNext.x == pathStart.x && rightProbeNext.y == pathStart.y) {
			*rightProbeStartIndex = *rightProbeCount;
		}
		rightProbeCurrent = rightProbeNext;
		if (leftProbeNext.x == pathStart.x && leftProbeNext.y == pathStart.y) {
			*leftProbeStartIndex = *leftProbeCount;
		}
		leftProbeCurrent = leftProbeNext;
		if (IS_ADJACENT(rightProbeCurrent, target)) {
			if (CanUnitUseSquare(target, unit, side, routeMode)) {
				*rightProbeWrite = target;
				(*rightProbeCount)++;
				*rightProbeStatus = ePathTraceReached;
				*leftProbeStatus = ePathTraceStopped;
				return;
			}
			*leftProbeStatus = ePathTraceStopped;
			*rightProbeStatus = ePathTraceStopped;
			return;
		}
		if (IS_ADJACENT(leftProbeCurrent, target)) {
			if (CanUnitUseSquare(target, unit, side, routeMode)) {
				*leftProbeWrite = target;
				(*leftProbeCount)++;
				*leftProbeStatus = ePathTraceReached;
				*rightProbeStatus = ePathTraceStopped;
				return;
			}
			*leftProbeStatus = ePathTraceStopped;
			*rightProbeStatus = ePathTraceStopped;
			return;
		}
		if (IS_ADJACENT(rightProbeCurrent, start)) {
			if (++rightProbeStartVisits > kFacingCount / kFacingGridStep) {
				*leftProbeStatus = ePathTraceStopped;
				*rightProbeStatus = ePathTraceStopped;
				return;
			}
		}
		if (IS_ADJACENT(leftProbeCurrent, start)) {
			if (++leftProbeStartVisits > kFacingCount / kFacingGridStep) {
				*leftProbeStatus = ePathTraceStopped;
				*rightProbeStatus = ePathTraceStopped;
				return;
			}
		}
		rightProbeFacing = RotateFacing45(rightProbeFacing, false);
		rightProbeFacing = RotateFacing45(rightProbeFacing, false);
		rightProbeFacing = RotateFacing45(rightProbeFacing, false);
		leftProbeFacing = RotateFacing45(leftProbeFacing, true);
		leftProbeFacing = RotateFacing45(leftProbeFacing, true);
		leftProbeFacing = RotateFacing45(leftProbeFacing, true);
	}
}

// 0x0045E890
bf FindCloserPathPoint(POINT *points, u4 count,
	POINT start, POINT target, u4 *distance,
	u4 *waypointIndex, u4 *closestIndex)
{
	s4 initialDistance = max(abs(start.x - target.x), abs(start.y - target.y));
	POINT *point = points;
	*closestIndex = 0;
	*distance = initialDistance;
	for (u4 i = 0, lastWaypoint = 0; i < count; i++, point++) {
		if (point->x == start.x && point->y == start.y) {
			lastWaypoint = i + 1;
		}
		POINT current = *point;
		s4 pointDistance = max(abs(current.x - target.x), abs(current.y - target.y));
		if (pointDistance < *distance) {
			*waypointIndex = lastWaypoint;
			*distance = pointDistance;
			*closestIndex = i;
		}
	}
	if (*distance != initialDistance) {
		return true;
	}
	return false;
}

// 0x0045E960
void BuildPathObstacleWaypoints(POINT start, POINT target, TUnit *unit, u1 side, s4 routeMode)
{
	gPathObstacleStartCount = 0;
	gPathObstacleEndCount = 0;
	s4 minorIncrement, diagonalIncrement, diagonalX, diagonalY, majorX, majorY, error;
	POINT current = start;
	POINT previous;
	InitializePathLine(start, target, &minorIncrement, &diagonalIncrement,
		&diagonalX, &diagonalY, &majorX, &majorY, &error);
	for (;;) {
		for (;;) {
			previous = current;
			current = AdvancePathLine(current, minorIncrement, diagonalIncrement, diagonalX, diagonalY, majorX, majorY, &error);
			if (current.x == target.x && current.y == target.y) {
				return;
			}
			if (!CanUnitUseSquare(current, unit, side, routeMode)) {
				break;
			}
		}
		gPathObstacleStarts[gPathObstacleStartCount] = previous;
		gPathObstacleStartCount++;
		for (;;) {
			current = AdvancePathLine(current, minorIncrement, diagonalIncrement, diagonalX, diagonalY, majorX, majorY, &error);
			if (current.x == target.x && current.y == target.y) {
				if (CanUnitUseSquare(current, unit, side, routeMode)) {
					gPathObstacleEnds[gPathObstacleEndCount] = current;
					gPathObstacleEndCount++;
				}
				return;
			}
			if (CanUnitUseSquare(current, unit, side, routeMode)) {
				break;
			}
		}
		gPathObstacleEnds[gPathObstacleEndCount] = current;
		gPathObstacleEndCount++;
	}
}

// 0x0045EAF0
POINT *FindPath(POINT start, POINT target, TUnit *unit, u1 side,
	u1 *status, u4 *distance, u4 *count, s4 routeMode)
{
	u4 obstacleIndex = 0;
	POINT current = start;
	POINT waypoint;
	POINT previous = start;
	POINT lastReached = start;
	gRightProbePathStartIndex = 0;
	gRightProbePathCount = 0;
	gLeftProbePathStartIndex = 0;
	gLeftProbePathCount = 0;
	*status = ePathResultPartial;
	BuildPathObstacleWaypoints(start, target, unit, side, routeMode);
	s4 minorIncrement, diagonalIncrement, diagonalX, diagonalY, majorX, majorY, error;
	InitializePathLine(start, target, &minorIncrement, &diagonalIncrement,
		&diagonalX, &diagonalY, &majorX, &majorY, &error);
	u4 rightProbeDistance, leftProbeDistance, rightProbeClosestIndex, leftProbeClosestIndex;
	bf rightProbeFoundCloser, leftProbeFoundCloser;
	for (;;) {
		previous = current;
		current = AdvancePathLine(current, minorIncrement, diagonalIncrement,
			diagonalX, diagonalY, majorX, majorY, &error);
		if (CanUnitUseSquare(current, unit, side, routeMode)) {
			previous = current;
			lastReached = current;
			gRightProbePathPoints[gRightProbePathCount++] = current;
			gLeftProbePathPoints[gLeftProbePathCount++] = current;
			if (gRightProbePathCount >= kMaxPathPoints && gLeftProbePathCount >= kMaxPathPoints) {
				rightProbeFoundCloser = FindCloserPathPoint(gRightProbePathPoints, gRightProbePathCount, start, target,
					&rightProbeDistance, &gRightProbePathStartIndex, &rightProbeClosestIndex);
				leftProbeFoundCloser = FindCloserPathPoint(gLeftProbePathPoints, gLeftProbePathCount, start, target,
					&leftProbeDistance, &gLeftProbePathStartIndex, &leftProbeClosestIndex);
				if (rightProbeFoundCloser || leftProbeFoundCloser) {
					if (!rightProbeFoundCloser) {
						*distance = leftProbeDistance;
						*count = gLeftProbePathCount - gLeftProbePathStartIndex;
						return gLeftProbePathPoints + gLeftProbePathStartIndex;
					} else if (!leftProbeFoundCloser) {
						*distance = rightProbeDistance;
						*count = gRightProbePathCount - gRightProbePathStartIndex;
						return gRightProbePathPoints + gRightProbePathStartIndex;
					} else if (rightProbeDistance == leftProbeDistance) {
						if (rightProbeClosestIndex - gRightProbePathStartIndex < leftProbeClosestIndex - gLeftProbePathStartIndex) {
							*distance = rightProbeDistance;
							*count = gRightProbePathCount - gRightProbePathStartIndex;
							return gRightProbePathPoints + gRightProbePathStartIndex;
						}
						*distance = leftProbeDistance;
						*count = gLeftProbePathCount - gLeftProbePathStartIndex;
						return gLeftProbePathPoints + gLeftProbePathStartIndex;
					} else if (rightProbeDistance < leftProbeDistance) {
						*distance = rightProbeDistance;
						*count = gRightProbePathCount - gRightProbePathStartIndex;
						return gRightProbePathPoints + gRightProbePathStartIndex;
					}
					*distance = leftProbeDistance;
					*count = gLeftProbePathCount - gLeftProbePathStartIndex;
					return gLeftProbePathPoints + gLeftProbePathStartIndex;
				} else {
					*status = ePathResultPartial;
					*distance = leftProbeDistance;
					*count = 0;
					gLeftProbePathPoints[0] = start;
					return gLeftProbePathPoints;
				}
			} else if (gRightProbePathCount >= kMaxPathPoints) {
				/// #BUG An improved second route gets partial status. The other branch assigns it on failure.
				if (FindCloserPathPoint(gLeftProbePathPoints, gLeftProbePathCount, start, target,
					&leftProbeDistance, &gLeftProbePathStartIndex, &leftProbeClosestIndex)) {
					*status = ePathResultPartial;
				}
				*distance = leftProbeDistance;
				*count = gLeftProbePathCount - gLeftProbePathStartIndex;
				return gLeftProbePathPoints + gLeftProbePathStartIndex;
			} else if (gLeftProbePathCount >= kMaxPathPoints) {
				if (!FindCloserPathPoint(gRightProbePathPoints, gRightProbePathCount, start, target,
					&rightProbeDistance, &gRightProbePathStartIndex, &rightProbeClosestIndex)) {
					*status = ePathResultPartial;
				}
				*distance = rightProbeDistance;
				*count = gRightProbePathCount - gRightProbePathStartIndex;
				return gRightProbePathPoints + gRightProbePathStartIndex;
			} else if (current.x == target.x && current.y == target.y) {
				*status = ePathResultReached;
				*distance = 0;
				if (gLeftProbePathCount - gLeftProbePathStartIndex < gRightProbePathCount - gRightProbePathStartIndex) {
					*count = gLeftProbePathCount - gLeftProbePathStartIndex;
					return gLeftProbePathPoints + gLeftProbePathStartIndex;
				}
				*count = gRightProbePathCount - gRightProbePathStartIndex;
				return gRightProbePathPoints + gRightProbePathStartIndex;
			}
			continue;
		}
		if (current.x == target.x && current.y == target.y) {
			rightProbeFoundCloser = FindCloserPathPoint(gRightProbePathPoints, gRightProbePathCount, start, target,
				&rightProbeDistance, &gRightProbePathStartIndex, &rightProbeClosestIndex);
			leftProbeFoundCloser = FindCloserPathPoint(gLeftProbePathPoints, gLeftProbePathCount, start, target,
				&leftProbeDistance, &gLeftProbePathStartIndex, &leftProbeClosestIndex);
			if (rightProbeFoundCloser || leftProbeFoundCloser) {
				if (!rightProbeFoundCloser) {
					*distance = leftProbeDistance;
					*count = leftProbeClosestIndex + 1 - gLeftProbePathStartIndex;
					return gLeftProbePathPoints + gLeftProbePathStartIndex;
				} else if (!leftProbeFoundCloser) {
					*distance = rightProbeDistance;
					*count = rightProbeClosestIndex + 1 - gRightProbePathStartIndex;
					return gRightProbePathPoints + gRightProbePathStartIndex;
				} else if (rightProbeDistance == leftProbeDistance) {
					if (rightProbeClosestIndex - gRightProbePathStartIndex < leftProbeClosestIndex - gLeftProbePathStartIndex) {
						*distance = rightProbeDistance;
						*count = rightProbeClosestIndex + 1 - gRightProbePathStartIndex;
						return gRightProbePathPoints + gRightProbePathStartIndex;
					}
					*distance = leftProbeDistance;
					*count = leftProbeClosestIndex + 1 - gLeftProbePathStartIndex;
					return gLeftProbePathPoints + gLeftProbePathStartIndex;
				} else if (rightProbeDistance < leftProbeDistance) {
					*distance = rightProbeDistance;
					*count = rightProbeClosestIndex + 1 - gRightProbePathStartIndex;
					return gRightProbePathPoints + gRightProbePathStartIndex;
				}
				*distance = leftProbeDistance;
				*count = leftProbeClosestIndex + 1 - gLeftProbePathStartIndex;
				return gLeftProbePathPoints + gLeftProbePathStartIndex;
			} else {
				*status = ePathResultPartial;
				*count = 0;
				/// #BUG distance is not written on this failure path.
				gRightProbePathPoints[0] = start;
				return gRightProbePathPoints;
			}
		}
		if (gPathObstacleEndCount < obstacleIndex + 1) {
			waypoint = target;
		} else {
			waypoint = gPathObstacleEnds[obstacleIndex];
		}
		obstacleIndex++;
		u1 angle = GetBestAngle(previous, current);
		current = previous;
		u4 rightProbeSavedCount = gRightProbePathCount;
		u4 rightProbeSavedStartIndex = gRightProbePathStartIndex;
		u4 leftProbeSavedCount = gLeftProbePathCount;
		u4 leftProbeSavedStartIndex = gLeftProbePathStartIndex;
		s4 rightProbeStatus, leftProbeStatus;
		TracePathAroundObstacle(current, waypoint, angle,
			gRightProbePathPoints, &gRightProbePathCount, &gRightProbePathStartIndex, gLeftProbePathPoints, &gLeftProbePathCount, &gLeftProbePathStartIndex,
			start, unit, side, routeMode, &rightProbeStatus, &leftProbeStatus);
		if (rightProbeStatus == ePathTraceReached || leftProbeStatus == ePathTraceReached) {
			lastReached = waypoint;
		}
		if (rightProbeStatus == ePathTraceStopped && leftProbeStatus == ePathTraceStopped) {
			bf found = false;
			u4 future = obstacleIndex;
			while (future < gPathObstacleEndCount && !found) {
				u4 i;
				for (i = rightProbeSavedCount; i < gRightProbePathCount; i++) {
					if (gRightProbePathPoints[i].x == gPathObstacleEnds[future].x && gRightProbePathPoints[i].y == gPathObstacleEnds[future].y) {
						gRightProbePathCount = rightProbeSavedCount;
						gRightProbePathStartIndex = rightProbeSavedStartIndex;
						waypoint = gPathObstacleEnds[future];
						rightProbeStatus = TracePathAlongObstacle(current, waypoint, angle,
							gRightProbePathPoints, &gRightProbePathCount, &gRightProbePathStartIndex, start, false, unit, side, routeMode);
						lastReached = waypoint;
						found = true;
					}
				}
				/// #DECOMP No short-circuit of the second path or either inner scan after a match.
				for (i = leftProbeSavedCount; i < gLeftProbePathCount; i++) {
					if (gLeftProbePathPoints[i].x == gPathObstacleEnds[future].x && gLeftProbePathPoints[i].y == gPathObstacleEnds[future].y) {
						gLeftProbePathCount = leftProbeSavedCount;
						gLeftProbePathStartIndex = leftProbeSavedStartIndex;
						waypoint = gPathObstacleEnds[future];
						leftProbeStatus = TracePathAlongObstacle(current, waypoint, angle,
							gLeftProbePathPoints, &gLeftProbePathCount, &gLeftProbePathStartIndex, start, true, unit, side, routeMode);
						lastReached = waypoint;
						found = true;
					}
				}
				if (found) {
					obstacleIndex = future + 1;
				} else {
					future++;
				}
			}
			if (!found) {
				u4 rightProbeUnusedStartIndex, leftProbeUnusedStartIndex;
				rightProbeFoundCloser = FindCloserPathPoint(gRightProbePathPoints, gRightProbePathCount, current, target,
					&rightProbeDistance, &rightProbeUnusedStartIndex, &rightProbeClosestIndex);
				leftProbeFoundCloser = FindCloserPathPoint(gLeftProbePathPoints, gLeftProbePathCount, current, target,
					&leftProbeDistance, &leftProbeUnusedStartIndex, &leftProbeClosestIndex);
				gRightProbePathStartIndex = rightProbeSavedStartIndex;
				gLeftProbePathStartIndex = leftProbeSavedStartIndex;
				if (rightProbeFoundCloser || leftProbeFoundCloser) {
					obstacleIndex--;
					if (!rightProbeFoundCloser) {
						leftProbeStatus = ePathTraceReached;
						gLeftProbePathCount = leftProbeClosestIndex + 1;
						waypoint = gLeftProbePathPoints[leftProbeClosestIndex];
					} else if (!leftProbeFoundCloser) {
						rightProbeStatus = ePathTraceReached;
						gRightProbePathCount = rightProbeClosestIndex + 1;
						waypoint = gRightProbePathPoints[rightProbeClosestIndex];
					} else if (rightProbeDistance == leftProbeDistance) {
						if (rightProbeClosestIndex > leftProbeClosestIndex) {
							leftProbeStatus = ePathTraceReached;
							gLeftProbePathCount = leftProbeClosestIndex + 1;
							waypoint = gLeftProbePathPoints[leftProbeClosestIndex];
						} else {
							rightProbeStatus = ePathTraceReached;
							gRightProbePathCount = rightProbeClosestIndex + 1;
							waypoint = gRightProbePathPoints[rightProbeClosestIndex];
						}
					} else if (rightProbeDistance > leftProbeDistance) {
						leftProbeStatus = ePathTraceReached;
						gLeftProbePathCount = leftProbeClosestIndex + 1;
						waypoint = gLeftProbePathPoints[leftProbeClosestIndex];
					} else {
						rightProbeStatus = ePathTraceReached;
						gRightProbePathCount = rightProbeClosestIndex + 1;
						waypoint = gRightProbePathPoints[rightProbeClosestIndex];
					}
				} else {
					rightProbeFoundCloser = FindCloserPathPoint(gRightProbePathPoints, gRightProbePathCount, start, lastReached,
						&rightProbeDistance, &gRightProbePathStartIndex, &rightProbeClosestIndex);
					leftProbeFoundCloser = FindCloserPathPoint(gLeftProbePathPoints, gLeftProbePathCount, start, lastReached,
						&leftProbeDistance, &gLeftProbePathStartIndex, &leftProbeClosestIndex);
					if (rightProbeFoundCloser || leftProbeFoundCloser) {
						if (!rightProbeFoundCloser) {
							*distance = leftProbeDistance;
							*count = leftProbeClosestIndex + 1 - gLeftProbePathStartIndex;
							return gLeftProbePathPoints + gLeftProbePathStartIndex;
						} else if (!leftProbeFoundCloser) {
							*distance = rightProbeDistance;
							*count = rightProbeClosestIndex + 1 - gRightProbePathStartIndex;
							return gRightProbePathPoints + gRightProbePathStartIndex;
						} else if (rightProbeDistance == leftProbeDistance) {
							if (rightProbeClosestIndex - gRightProbePathStartIndex < leftProbeClosestIndex - gLeftProbePathStartIndex) {
								*distance = rightProbeDistance;
								*count = rightProbeClosestIndex + 1 - gRightProbePathStartIndex;
								return gRightProbePathPoints + gRightProbePathStartIndex;
							}
							*distance = leftProbeDistance;
							*count = leftProbeClosestIndex + 1 - gLeftProbePathStartIndex;
							return gLeftProbePathPoints + gLeftProbePathStartIndex;
						} else if (rightProbeDistance < leftProbeDistance) {
							*distance = rightProbeDistance;
							*count = rightProbeClosestIndex + 1 - gRightProbePathStartIndex;
							return gRightProbePathPoints + gRightProbePathStartIndex;
						}
						*distance = leftProbeDistance;
						*count = leftProbeClosestIndex + 1 - gLeftProbePathStartIndex;
						return gLeftProbePathPoints + gLeftProbePathStartIndex;
					} else {
						*status = ePathResultPartial;
						*count = 0;
						/// #BUG distance is not written on this failure path either.
						gRightProbePathPoints[0] = start;
						return gRightProbePathPoints;
					}
				}
			}
		}
		if (rightProbeStatus == ePathTraceReached || leftProbeStatus == ePathTraceReached) {
			if (rightProbeStatus != ePathTraceReached) {
				memcpy(gRightProbePathPoints, gLeftProbePathPoints + gLeftProbePathStartIndex, (gLeftProbePathCount - gLeftProbePathStartIndex) * sizeof(POINT));
				gRightProbePathCount = gLeftProbePathCount - gLeftProbePathStartIndex;
				gLeftProbePathCount = gRightProbePathCount;
				gRightProbePathStartIndex = 0;
				gLeftProbePathStartIndex = 0;
				memcpy(gLeftProbePathPoints, gRightProbePathPoints, gRightProbePathCount * sizeof(POINT));
			} else if (leftProbeStatus != ePathTraceReached) {
				memcpy(gLeftProbePathPoints, gRightProbePathPoints + gRightProbePathStartIndex, (gRightProbePathCount - gRightProbePathStartIndex) * sizeof(POINT));
				gLeftProbePathCount = gRightProbePathCount - gRightProbePathStartIndex;
				gRightProbePathCount = gLeftProbePathCount;
				gRightProbePathStartIndex = 0;
				gLeftProbePathStartIndex = 0;
				memcpy(gRightProbePathPoints, gLeftProbePathPoints, gLeftProbePathCount * sizeof(POINT));
			} else if (gLeftProbePathCount - gLeftProbePathStartIndex < gRightProbePathCount - gRightProbePathStartIndex) {
				memcpy(gRightProbePathPoints, gLeftProbePathPoints + gLeftProbePathStartIndex, (gLeftProbePathCount - gLeftProbePathStartIndex) * sizeof(POINT));
				gRightProbePathCount = gLeftProbePathCount - gLeftProbePathStartIndex;
				gLeftProbePathCount = gRightProbePathCount;
				gRightProbePathStartIndex = 0;
				gLeftProbePathStartIndex = 0;
				memcpy(gLeftProbePathPoints, gRightProbePathPoints, gRightProbePathCount * sizeof(POINT));
			} else {
				memcpy(gLeftProbePathPoints, gRightProbePathPoints + gRightProbePathStartIndex, (gRightProbePathCount - gRightProbePathStartIndex) * sizeof(POINT));
				gLeftProbePathCount = gRightProbePathCount - gRightProbePathStartIndex;
				gRightProbePathCount = gLeftProbePathCount;
				gRightProbePathStartIndex = 0;
				gLeftProbePathStartIndex = 0;
				memcpy(gRightProbePathPoints, gLeftProbePathPoints, gLeftProbePathCount * sizeof(POINT));
			}
		} else if (rightProbeStatus == ePathTraceBlocked && leftProbeStatus == ePathTraceBlocked) {
			*status = ePathResultBlocked;
			FindCloserPathPoint(gRightProbePathPoints, gRightProbePathCount, start, target, &rightProbeDistance, &gRightProbePathStartIndex, &rightProbeClosestIndex);
			*distance = rightProbeDistance;
			*count = 0;
			gLeftProbePathPoints[0] = start;
			return gLeftProbePathPoints;
		} else if (rightProbeStatus == ePathTraceStopped && leftProbeStatus == ePathTraceStopped) {
			DebugFatal("FindPath", "Error with route - full");
		} else {
			DebugFatal("FindPath", "Problem with routefind");
		}
		current = waypoint;
		previous = current;
		if (current.x == target.x && current.y == target.y) {
			*status = ePathResultReached;
			*distance = 0;
			if (gLeftProbePathCount - gLeftProbePathStartIndex < gRightProbePathCount - gRightProbePathStartIndex) {
				*count = gLeftProbePathCount - gLeftProbePathStartIndex;
				return gLeftProbePathPoints + gLeftProbePathStartIndex;
			}
			*count = gRightProbePathCount - gRightProbePathStartIndex;
			return gRightProbePathPoints + gRightProbePathStartIndex;
		}
		InitializePathLine(current, target, &minorIncrement, &diagonalIncrement,
			&diagonalX, &diagonalY, &majorX, &majorY, &error);
	}
}

// 0x0045F970
POINT *RemovePathLoop(POINT unused, POINT *points, u4 *count)
{
	if (*count < 2) {
		return points;
	}
	POINT *first = points;
	for (u4 i = 0; i < kPathSimplificationScanLimit; i++) {
		if (i >= *count) {
			return points;
		}
		POINT *later = first + 1;
		for (u4 j = i + 1; j < *count; j++) {
			if (first->x == later->x && first->y == later->y) {
				points = later - i;
				*count -= j - i;
				for (u4 k = 0; k < i; k++) {
					later--;
					first--;
					*later = *first;
				}
				return points;
			}
			later++;
		}
		first++;
	}
	return points;
}

// 0x0045FA10
POINT *RemoveAdjacentPathDetours(POINT square, POINT *points, u4 *count)
{
	if (*count <= 2) {
		return points;
	}
	POINT *first;
	POINT *middle = points + 1;
	POINT *last;
	if (IS_ADJACENT(square, *middle)) {
		points++;
		if (--*count < 3) {
			return points;
		}
	}
	first = points;
	middle = first + 1;
	last = middle;
	last++;
	for (u4 attempts = 0; attempts < kPathSimplificationScanLimit; attempts++) {
		if (IS_ADJACENT(*first, *last)) {
			for (POINT *source = first, *dest = middle; source >= points; source--, dest--) {
				*dest = *source;
			}
			points++;
			if (--*count < 3) {
				return points;
			}
		}
		first++;
		middle++;
		last++;
		if (last - points >= (us4)*count) {
			return points;
		}
	}
	return points;
}

// 0x0045FB00
POINT *StraightenPathCorners(POINT square, TUnit *unit, u1 side,
	POINT *points, u4 count, bf *changed, s4 unusedRouteMode)
{
	*changed = false;
	if (count < 2) {
		return points;
	}
	POINT next;
	POINT *first = &square;
	POINT *middle = points;
	POINT *last = points + 1;
	if (abs(first->x - last->x) == 2 && first->y - last->y == 0 && first->y - middle->y != 0) {
		next.y = first->y;
		if (first->x < middle->x) {
			next.x = first->x + 1;
		} else {
			next.x = first->x - 1;
		}
		/// #DECOMP Corner straightening uses strict occupancy even if the route allowed other moves.
		if (CanUnitUseSquare(next, unit, side, ePathRouteStrictOccupancy)) {
			middle->y = next.y;
			*changed = true;
		}
	} else if (first->x - last->x == 0 && abs(first->y - last->y) == 2 && first->x - middle->x != 0) {
		next.x = first->x;
		if (first->y < middle->y) {
			next.y = first->y + 1;
		} else {
			next.y = first->y - 1;
		}
		if (CanUnitUseSquare(next, unit, side, ePathRouteStrictOccupancy)) {
			middle->x = next.x;
			*changed = true;
		}
	}
	if (count < 3) {
		return points;
	}
	first = points;
	middle = first + 1;
	last = middle + 1;
	for (u4 attempts = 0; attempts < kPathSimplificationScanLimit; attempts++) {
		if (abs(first->x - last->x) == 2 && first->y - last->y == 0 && first->y - middle->y != 0) {
			next.y = first->y;
			if (first->x < middle->x) {
				next.x = first->x + 1;
			} else {
				next.x = first->x - 1;
			}
			if (CanUnitUseSquare(next, unit, side, ePathRouteStrictOccupancy)) {
				middle->y = next.y;
				*changed = true;
			}
		} else if (first->x - last->x == 0 && abs(first->y - last->y) == 2 && first->x - middle->x != 0) {
			next.x = first->x;
			if (first->y < middle->y) {
				next.y = first->y + 1;
			} else {
				next.y = first->y - 1;
			}
			if (CanUnitUseSquare(next, unit, side, ePathRouteStrictOccupancy)) {
				middle->x = next.x;
				*changed = true;
			}
		}
		first++;
		middle++;
		last++;
		if (last - points >= (us4)count) {
			break;
		}
	}
	return points;
}

// 0x0045FCC0
POINT *SimplifyPath(POINT square, TUnit *unit, u1 side,
	POINT *points, u4 *count, s4 routeMode)
{
	bf changed = false;
	u4 previousCount;
	do {
		previousCount = *count;
		points = RemovePathLoop(square, points, count);
	} while (previousCount != *count);
	do {
		previousCount = *count;
		points = RemoveAdjacentPathDetours(square, points, count);
		points = StraightenPathCorners(square, unit, side, points, *count, &changed, routeMode);
	} while (previousCount != *count || changed);
	return points;
}

// 0x0045FD40
void InitializePathLine(POINT start, POINT target,
	s4 *minorIncrement, s4 *diagonalIncrement, s4 *diagonalX, s4 *diagonalY,
	s4 *majorX, s4 *majorY, s4 *error)
{
	s4 deltaX = target.x - start.x;
	s4 deltaY = target.y - start.y;
	*diagonalX = 0;
	*diagonalY = 0;
	*majorX = 0;
	*majorY = 0;
	if (abs(deltaX) >= abs(deltaY)) {
		*minorIncrement = 2 * abs(deltaY);
		*diagonalIncrement = *minorIncrement - 2 * abs(deltaX);
		*error = *minorIncrement - abs(deltaX);
		*diagonalY = deltaY >= 0 ? 1 : -1;
		*majorX = deltaX >= 0 ? 1 : -1;
	} else {
		*minorIncrement = 2 * abs(deltaX);
		*diagonalIncrement = *minorIncrement - 2 * abs(deltaY);
		*error = *minorIncrement - abs(deltaY);
		*diagonalX = deltaX >= 0 ? 1 : -1;
		*majorY = deltaY >= 0 ? 1 : -1;
	}
}

// 0x0045FE20
POINT AdvancePathLine(POINT square, s4 minorIncrement, s4 diagonalIncrement,
	s4 diagonalX, s4 diagonalY, s4 majorX, s4 majorY, s4 *error)
{
	POINT next = square;
	if (*error >= 0) {
		next.x += diagonalX;
		next.y += diagonalY;
		*error += diagonalIncrement;
	} else {
		*error += minorIncrement;
	}
	next.x += majorX;
	next.y += majorY;
	return next;
}
