/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_MAP_H
#define DUNE_MAP_H

#include "always.h"

struct TUnit;

struct TGameMapCell {
	u2 tileIndex;
	union {
		u4 flags;
		u1 flagBytes[4];
	};
	u1 shroudIndex;
	u1 craterDamage;
};

struct TGameMap {
	s4 width;
	s4 height;
	TGameMapCell map[16384];
};

#define kCraterDamageThreshold 16
#define kSpiceBloomImageIndex 4
#define kSparseSpiceTile 793
#define kDenseSpiceTile 749
#define kMaxCrates 30
#define CFLAGS_FIRSTINFANTRYSLOTMASK 0x20UL
#define kMapCellInfantrySideShift 25
#define kMapCellConcreteSideShift 17
#define kMapCellTerrainShift 29
#define kMapShroudShapeMask 0x0F
#define kMapShroudVariantStride (kMapShroudShapeMask + 1)
#define kMapHiddenShroudShape 1
#define kMapInitialHiddenShroudIndex 0x11
#define kMapCellSideMask 0x0007
#define kMapCellConcreteSideMask 0x000E0000
#define kMapCellInfantrySideMask 0x0E000000

enum eMapCellFlag {
	CFLAGS_HASUNIT = 0x0008,
	CFLAGS_HASBUILDING = 0x0010,
	CFLAGS_LASTINFANTRYSLOT = 0x0200,
	CFLAGS_INFANTRYSLOTS = 0x03E0,
	CFLAGS_ARRIVALBLOCKEDMASK = 0x000003E8,
	CFLAGS_DEPLOYOCCUPIEDMASK = 0x000003F8,
	CFLAGS_WALLORTURRET = 0x0400,
	CFLAGS_CONCRETE = 0x0800,
	CFLAGS_HASCRATE = 0x1000,
	CFLAGS_PLACEMENTBLOCKEDMASK = 0x000013F8,
	CFLAGS_DRIVEABLE = 0x2000,
	CFLAGS_WALKABLE = 0x4000,
	CFLAGS_BUILDABLE = 0x8000,
	CFLAGS_SAND = 0x00010000,
	CFLAGS_AIRBORNEOCCUPANCY = 0x00800000,
	CFLAGS_SANDWORMOCCUPANCY = 0x01000000,
	CFLAGS_BUILDINGBLOCKED = 0x10000000
};

enum eCrateType
{
	eCrateCash = 0,
	eCrateExplode = 1,
	eCrateReveal = 2,
	eCrateNoMap = 3,
	eCrateUnit = 4,
	eCrateStealth = 5,
	eCrateRepeatingSpiceBloom = 7,
	eCrateSpiceRange4 = 8,
	eCrateSpiceRange5 = 9,
	eCrateSpiceRange6 = 10,
	eCrateNone = 0xFF
};

#define kMapCrateLifetimeTicks 5000
#define kSpiceBloomDelayRangeTicks 1000
#define kSpiceBloomMinDelayTicks 2000
#define kSpiceMoundBulletDelayMask 0x0F
#define kNoCrateIndex 0xFF
#define kCrateNotFound 11

enum eMapSpiceLevel {
	eMapSpiceLevel1 = 0x00100000,
	eMapSpiceLevel2 = 0x00200000,
	eMapSpiceLevel3 = 0x00300000,
	eMapSpiceLevel4 = 0x00400000,
	eMapSpiceLevel5 = 0x00500000,
	eMapSpiceLevel6 = 0x00600000,
	eMapSpiceLevel7 = 0x00700000,
};

#define kMapCellSpiceMask 0x00700000

struct TMapCrate {
	u1 x;
	u1 y;
	u1 type;
	bf active;
	u1 imageIndex;
	u1 respawnCount;
	s4 countdown;
};

extern TGameMap gGameMap;
extern s4 gCellRows[128];
extern s4 gLastMapShroudChecksum;
extern s4 gMapShroudCycle;
extern u1 *gMapCircleGrids[8];
extern u1 gMapCircleMask0[1];
extern u1 gMapCircleMask1[9];
extern u1 gMapCircleMask2[25];
extern u1 gMapCircleMask3[49];
extern u1 gMapCircleMask4[81];
extern u1 gMapCircleMask5[121];
extern u1 gMapCircleMask6[169];
extern u1 gMapCircleMask7[225];
extern u2 gMapGroundRestorationTiles[8];
extern u2 gMapDenseSpiceTiles[4];
extern u1 gMapShroudIndices[256];
extern u2 gMapSparseSpiceTiles[256];
extern u1 gMapCrateTypeThresholds[6];
extern TMapCrate gCrates[kMaxCrates];
extern u1 gMaxNumberOfCrates;

void LoadMapData(const ch *filename, bf loadCells);
void MapRevealArea(tagRECT *rect, u1 width, u1 height);
void HandleUnitShroudCircles(void);
void CheckAllMarkedTilesHaveUnitOnThem(void);
void CheckAllMarkedTilesHaveBuildingOnThem(void);
void CheckAllUnitsAreMarkingTiles(void);
bf FindSandwormThumperTarget(u1 x, u1 y, u1 *foundX, u1 *foundY);
bf FindSandwormOccupiedTileTarget(u1 x, u1 y, u1 *foundX, u1 *foundY);
bf FindHarvesterSpiceTarget(TUnit *unit, u1 side, u1 *foundX, u1 *foundY);
bf FindDenseSpiceNeighbor(u1 *x, u1 *y);
s4 GetFreeInfantrySlotMask(u4 flags);
void GetBuildingOnConcreteCount(u1 unusedSide, u1 type, u1 x, u1 y, u4 *buildTileCount, u4 *concreteTileCount);
void MarkBuildingTileData(u1 side, u1 type, u1 x, u1 y);
void RemoveBuildingAndSkirt(u1 type, u1 x, u1 y, u1 side);
void RemoveBuildingTileData(u1 type, u1 x, u1 y);
void RemoveUnitTileData(TUnit *unit);
void RevealBuildingShroud(u1 type, u1 x, u1 y);
void MapRevealCircle(s4 x, s4 y, u1 radius);
bf TileHasAnySpice(s4 x, s4 y);
bf IsInsidePlayArea(s4 x, s4 y);
bf IsWallBlockValid(s4 x, s4 y);
u1 ResolveWall(s4 x, s4 y);
void CheckAdjacentWalls(s4 x, s4 y);
void InitCrates(void);
u1 GetFreeCrateIndex(void);
void CreateCrate(void);
/// #BUG No attempt bound or zero-dimension guard.
void FindCrateLocation(u1 *x, u1 *y, u1 *type);
void PlaceCrate(u1 x, u1 y, s4 countdown, u1 type, u1 imageIndex, u1 respawnCount);
u1 CheckCrateAt(s4 x, s4 y, u1 *crateIndex);
u1 GetCrateFromMap(s4 x, s4 y);
void UpdateCrates(void);
void UpdateSpiceInRegion(tagRECT *rect);
void SpiceMound(u1 x, u1 y, u1 radius);
void PickUpCrate(u1 index);
void AddSkirt(u1 x, u1 y, u1 type);
void RemoveSkirt(u1 x, u1 y, u1 type);
s4 GetMapShroudChecksum(void);

#endif
