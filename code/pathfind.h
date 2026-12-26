/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_PATHFIND_H
#define DUNE_PATHFIND_H

#include "always.h"

struct TUnit;

enum ePathRouteMode {
	ePathRouteStrictOccupancy = 0,
	ePathRouteMovingFriendlyOccupancy = 1,
	ePathRouteFriendlyOccupancy = 2,
	ePathRouteTerrainAndBuildings = 3
};

enum ePathGridFacing {
	ePathGridFacingNorth = 0,
	ePathGridFacingNorthEast = 4,
	ePathGridFacingEast = 8,
	ePathGridFacingSouthEast = 12,
	ePathGridFacingSouth = 16,
	ePathGridFacingSouthWest = 20,
	ePathGridFacingWest = 24,
	ePathGridFacingNorthWest = 28,
};
LAYOUT_CHECK(PathPointWidthCheck, sizeof(POINT) == 8 && sizeof(s4) == 4);
LAYOUT_CHECK(PathCounterWidthCheck, sizeof(u4) == 4);

enum ePathResultStatus {
	ePathResultReached = 1,
	ePathResultBlocked = 3,
	ePathResultPartial = 4
};

#define kPathObstacleCapacity 128
#define kMaxPathPoints 1000

extern POINT gRightProbePathPoints[kMaxPathPoints + 1];
extern POINT gLeftProbePathPoints[kMaxPathPoints + 1];
extern POINT gPathObstacleStarts[kPathObstacleCapacity];
extern POINT gPathObstacleEnds[kPathObstacleCapacity];
extern u4 gRightProbePathStartIndex;
extern u4 gRightProbePathCount;
extern u4 gLeftProbePathStartIndex;
extern u4 gLeftProbePathCount;
extern u4 gPathObstacleStartCount;
extern u4 gPathObstacleEndCount;

s4 CanUnitUseSquare(POINT square, TUnit *unit, u1 side, s4 routeMode);
POINT GetNextSquareInDirection(POINT square, s4 facing);
bf TryFindFreeAdjacentSquare(POINT from, TUnit *unit, u1 side, POINT *next, s4 routeMode);
u1 GetFacing(s4 sourceX, s4 sourceY, s4 targetX, s4 targetY);
u1 GetGridFacing(s4 sourceX, s4 sourceY, s4 targetX, s4 targetY);
POINT GetNextSquareOnLineToTarget(POINT start, POINT target);
POINT *FindPath(POINT start, POINT target, TUnit *unit, u1 side, u1 *status, u4 *distance, u4 *count, s4 routeMode);
/// #BUG routeMode is ignored; corner candidates are always checked with mode zero.
POINT *StraightenPathCorners(POINT square, TUnit *unit, u1 side, POINT *points, u4 count, bf *changed, s4 unusedRouteMode);
POINT *SimplifyPath(POINT square, TUnit *unit, u1 side, POINT *points, u4 *count, s4 routeMode);

#endif
