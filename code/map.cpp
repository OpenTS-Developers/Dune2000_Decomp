/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#line 11 "C:\\MsDev\\Projects\\July2000\\code\\map.cpp"
#include "map.h"
#include "coordinates.h"
#include "error.h"
#include "file.h"
#include "image.h"
#include "main.h"
#include "model.h"
#include "moviecode/ddstuff.h"
#include "setup.h"
#include "side.h"
#include "sound.h"
#include "uimanager.h"
#include "unit.h"
#include "world.h"
#include "winmain.h"
#include "uiobject.h"
#include "mission.h"
#include "network.h"
#include "graphlib.h"

#include <malloc.h>
#include <stdlib.h>
#include <string.h>

enum eMapNeighborFlag {
	NEIGHBORFLAGS_NORTHWEST = 0x01,
	NEIGHBORFLAGS_NORTH = 0x02,
	NEIGHBORFLAGS_NORTHEAST = 0x04,
	NEIGHBORFLAGS_WEST = 0x08,
	NEIGHBORFLAGS_EAST = 0x10,
	NEIGHBORFLAGS_SOUTHWEST = 0x20,
	NEIGHBORFLAGS_SOUTH = 0x40,
	NEIGHBORFLAGS_SOUTHEAST = 0x80
};

enum eMapTileFlag {
	TILEFLAGS_DRIVEABLE = 0x2000,
	TILEFLAGS_WALKABLE = 0x4000,
	TILEFLAGS_BUILDABLE = 0x8000,
	TILEFLAGS_SAND = 0x10000
};

enum eMapWallConnectionFlag {
	WALLCONNECTIONFLAGS_NONE = 0x00,
	WALLCONNECTIONFLAGS_NORTH = 0x01,
	WALLCONNECTIONFLAGS_SOUTH = 0x02,
	WALLCONNECTIONFLAGS_WEST = 0x04,
	WALLCONNECTIONFLAGS_EAST = 0x08
};

LAYOUT_CHECK(MapCellSizeCheck, sizeof(TGameMapCell) == 12);
LAYOUT_CHECK(MapCellWidthsCheck, sizeof(((TGameMapCell *)0)->tileIndex) == 2 && sizeof(((TGameMapCell *)0)->flags) == 4 &&
	sizeof(((TGameMapCell *)0)->shroudIndex) == 1 && sizeof(((TGameMapCell *)0)->flagBytes[2]) == 1);
LAYOUT_CHECK(MapCellOverlapCheck, offsetof(TGameMapCell, flagBytes) == 4);
LAYOUT_CHECK(MapCellTileOffsetCheck, offsetof(TGameMapCell, tileIndex) == 0);
LAYOUT_CHECK(MapCellFlagsOffsetCheck, offsetof(TGameMapCell, flags) == 4);
LAYOUT_CHECK(MapCellShroudOffsetCheck, offsetof(TGameMapCell, shroudIndex) == 8);
LAYOUT_CHECK(MapCellCraterOffsetCheck, offsetof(TGameMapCell, craterDamage) == 9 && sizeof(((TGameMapCell *)0)->craterDamage) == 1 &&
	sizeof(((TGameMapCell *)0)->flagBytes) == 4);
LAYOUT_CHECK(MapShroudUnitInputsCheck, offsetof(TSide, unitHead) == 8 && offsetof(TUnitTemplateAttributes, shroudRadius) == 0x10 &&
	offsetof(TUnit, blockToX) == 0x4C && offsetof(TUnit, blockToY) == 0x4D && offsetof(TObject, index) == 0x8C);
LAYOUT_CHECK(MapBuildingMasksViewCheck, offsetof(TBuildingTemplateAttributes, skirtMask) == 0x50 &&
	offsetof(TBuildingTemplateAttributes, occupancyMask) == 0x54);
LAYOUT_CHECK(MapBuildingInputsCheck, offsetof(TBuildingTemplateAttributes, shroudRadius) == 0x0E &&
	offsetof(TBuildingTemplateAttributes, flags) == 0x58 && offsetof(TBuildingTemplateAttributes, behavior) == 0x5C &&
	offsetof(TBuildingTemplateAttributes, artHeight) == 0x86 && offsetof(TBuildingTemplateAttributes, artWidth) == 0x87 &&
	offsetof(TBuildingTemplateAttributes, logicalGroup) == 0x88 && offsetof(TBuilding, wallImage) == 0x20 &&
	sizeof(((TBuilding *)0)->wallImage) == 1 && offsetof(TSide, buildingCounts) == 0x245C1 &&
	offsetof(TSide, unitsLost) == 0x24A08 && offsetof(TSide, fUnitsLostByType) == 0x24A10);
LAYOUT_CHECK(MapCellsOffsetCheck, offsetof(TGameMap, map) == 8);
LAYOUT_CHECK(MapGeometryCheck, sizeof(TGameMap) == 0x30008 && sizeof(((TGameMap *)0)->map) == 0x30000 &&
	offsetof(TGameMap, width) == 0 && offsetof(TGameMap, height) == 4 && sizeof(gCellRows) == 0x200);
LAYOUT_CHECK(MapCrateSizeCheck, sizeof(TMapCrate) == 12 && sizeof(gCrates) == 0x168);
LAYOUT_CHECK(MapCrateCoordinatesCheck, offsetof(TMapCrate, x) == 0 && offsetof(TMapCrate, y) == 1);
LAYOUT_CHECK(MapCrateTypeActiveCheck, offsetof(TMapCrate, type) == 2 && offsetof(TMapCrate, active) == 3);
LAYOUT_CHECK(MapCrateDisplayRespawnCheck, offsetof(TMapCrate, imageIndex) == 4 && offsetof(TMapCrate, respawnCount) == 5);
LAYOUT_CHECK(MapCrateCountdownCheck, offsetof(TMapCrate, countdown) == 8);
LAYOUT_CHECK(MapCrateWidthsCheck, sizeof(((TMapCrate *)0)->x) == 1 && sizeof(((TMapCrate *)0)->y) == 1 &&
	sizeof(((TMapCrate *)0)->type) == 1 && sizeof(((TMapCrate *)0)->active) == 1 && sizeof(((TMapCrate *)0)->imageIndex) == 1 &&
	sizeof(((TMapCrate *)0)->respawnCount) == 1 && sizeof(((TMapCrate *)0)->countdown) == 4);

// 0x004E0AF0
u2 gMapGroundRestorationTiles[8] = { 0x0228, 0x0229, 0x022A, 0x022B, 0x022C, 0x023C, 0x023D, 0x023E };
// 0x004E0B00 Never referenced.
s4 gMapUnknown004E0B00[4] = { 10, 5000, 2000, 0 };

// 0x005179D8
u1 gMapCircleMask6[169] = {0};
// 0x00517A88
u1 gMapCircleMask5[121] = {0};
// 0x00517B08
u1 gMapCircleMask4[81] = {0};
// 0x00517B60
u1 gMapCircleMask3[49] = {0};

// 0x00517B98
TMapCrate gCrates[kMaxCrates] = {0};

// 0x00517D00
u1 gMapCircleMask7[225] = {0};

// 0x00517DE8
TGameMap gGameMap = {0};

// 0x00547DF0
s4 gCellRows[128] = {0};

// 0x00547FF0
u1 *gMapCircleGrids[8] = {0};
#if DUNE_PATCH > 102
// 0x00548010
s4 gLastMapShroudChecksum = 0;
#endif
// 0x00548018
u1 gMapCircleMask2[25] = {0};
// 0x00548038
u1 gMapCircleMask1[9] = {0};
// 0x00548044
u1 gMapCircleMask0[1] = {0};
// 0x00548048
u1 gMaxNumberOfCrates = 0;
// 0x0054804C
s4 gMapShroudCycle = 0;

// 0x004E0B10
u2 gMapDenseSpiceTiles[4] = { 300, 301, 320, 321 };

// 0x004E0B18
u1 gMapShroudIndices[256] = {
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 13, 0, 0, 0, 13,
	0, 0, 0, 0, 0, 0, 12, 12, 0, 0, 0, 13, 0, 0, 12, 3,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 13, 0, 0, 0, 13,
	0, 0, 0, 0, 0, 0, 12, 12, 0, 0, 0, 13, 0, 0, 12, 3,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 13, 0, 0, 0, 13,
	0, 0, 0, 0, 0, 0, 12, 12, 0, 0, 0, 13, 0, 0, 12, 3,
	0, 0, 0, 0, 0, 0, 0, 0, 11, 11, 11, 5, 11, 11, 11, 5,
	0, 0, 0, 0, 0, 0, 12, 12, 11, 11, 11, 5, 11, 11, 15, 2,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 13, 0, 0, 0, 13,
	0, 0, 0, 0, 0, 0, 12, 12, 0, 0, 0, 13, 0, 0, 12, 3,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 13, 0, 0, 0, 13,
	0, 0, 0, 0, 0, 0, 12, 12, 0, 0, 0, 13, 0, 0, 12, 3,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 13, 0, 0, 0, 13,
	10, 10, 10, 10, 10, 10, 6, 6, 10, 10, 10, 14, 10, 10, 6, 4,
	0, 0, 0, 0, 0, 0, 0, 0, 11, 11, 11, 5, 11, 11, 11, 5,
	10, 10, 10, 10, 10, 10, 6, 6, 8, 8, 8, 7, 8, 8, 9, 1,
};

// 0x004E0C18
u2 gMapSparseSpiceTiles[256] = {
	794, 794, 765, 765, 794, 794, 765, 765, 767, 767, 753, 763, 767, 767, 753, 763,
	766, 766, 752, 752, 766, 766, 762, 762, 792, 792, 757, 798, 792, 792, 799, 771,
	794, 794, 765, 765, 794, 794, 765, 765, 767, 767, 753, 763, 767, 767, 753, 763,
	766, 766, 752, 762, 766, 766, 762, 762, 792, 792, 757, 798, 792, 792, 799, 771,
	764, 764, 791, 791, 764, 764, 791, 791, 751, 751, 755, 777, 751, 751, 755, 777,
	750, 750, 754, 754, 750, 750, 776, 776, 756, 756, 790, 780, 756, 756, 781, 788,
	764, 764, 791, 791, 764, 764, 791, 791, 761, 761, 797, 769, 761, 761, 797, 769,
	750, 750, 754, 754, 750, 750, 776, 776, 778, 778, 782, 784, 778, 778, 789, 775,
	794, 794, 765, 765, 794, 794, 765, 765, 767, 767, 753, 763, 767, 767, 753, 763,
	766, 766, 752, 752, 766, 766, 762, 762, 792, 792, 757, 798, 792, 792, 799, 771,
	794, 794, 765, 765, 794, 794, 765, 765, 767, 767, 753, 763, 767, 767, 753, 763,
	766, 766, 752, 752, 766, 766, 762, 762, 792, 792, 757, 798, 792, 792, 799, 771,
	764, 764, 791, 791, 764, 764, 791, 791, 751, 751, 755, 777, 751, 751, 755, 777,
	760, 760, 796, 796, 760, 760, 770, 770, 779, 779, 783, 786, 779, 779, 787, 774,
	764, 764, 791, 791, 764, 764, 791, 791, 761, 761, 797, 769, 761, 761, 797, 769,
	760, 760, 796, 796, 760, 760, 770, 770, 768, 768, 785, 773, 768, 768, 772, 793,
};

/// #BUG An invalid tile number can write outside the terrain flag table.
// 0x0044C6D0
void LoadMapData(const ch *filename, bf loadCells)
{
	ch line[450];
	ch value[450];
	u2 width;
	u2 height;
	s4 tile;
	u4 offset;
	memset(gMapTileTooltips, 0xFF, sizeof(gMapTileTooltips));
	if (!gRestartGame) {
		LoadTilesetResource(gMissionBloxFileName);
	}
	FILE *file;
	if (gGameType == GameTypeCampaign) {
		file = FileOpen(filename, "rb", gMISSIONS_FOR_ONE_PLAYER_RES_PATH);
	} else {
		file = FileOpen(filename, "rb", gMAPS_RES_PATH);
	}
	if (file == NULL) {
		DebugFatal("LoadMapData", "Cannot open file");
	}
	FileRead(&width, sizeof(width), 1, file);
	gGameMap.width = width;
	FileRead(&height, sizeof(height), 1, file);
	gGameMap.height = height;

	for (s4 i = 0; i < ARRAY_SIZE(gCellRows); i++) {
		gCellRows[i] = i * gGameMap.width;
	}
	if (width > 128) {
		DebugFatal("LoadMapData", "Error in file %s", filename);
	}
	if (height > 128) {
		DebugFatal("LoadMapData", "Error in file %s", filename);
	}
	if (loadCells) {
		u2 cellData;
		for (s4 y = 0; y < height; y++) {
			for (s4 x = 0; x < width; x++) {
				FileRead(&cellData, sizeof(cellData), 1, file);
				gGameMap.map[x + gCellRows[y]].tileIndex = cellData;
				FileRead(&cellData, sizeof(cellData), 1, file);
				gGameMap.map[x + gCellRows[y]].flags = cellData;
				gGameMap.map[x + gCellRows[y]].shroudIndex = kMapInitialHiddenShroudIndex;
				gGameMap.map[x + gCellRows[y]].craterDamage = 0;
			}
		}
	}
	FileClose(file);
#if DUNE_PATCH > 102
	gLastMapShroudChecksum = GetMapShroudChecksum();
#endif
	gMapCircleGrids[0] = gMapCircleMask0;
	gMapCircleGrids[1] = gMapCircleMask1;
	gMapCircleGrids[2] = gMapCircleMask2;
	gMapCircleGrids[3] = gMapCircleMask3;
	gMapCircleGrids[4] = gMapCircleMask4;
	gMapCircleGrids[5] = gMapCircleMask5;
	gMapCircleGrids[6] = gMapCircleMask6;
	gMapCircleGrids[7] = gMapCircleMask7;
	if (!gReadBinaries) {
		wsprintfA(line, "%s.dat", gMissionAttribFileName);
		memset(gMapTileFlags, 0, sizeof(gMapTileFlags));
		file = FileOpen(line, "rt", 0);
		if (file == NULL) {
			DebugFatal("GetMissionSetup", "Unable to open file %s", line);
		}

		while (FileGetNextLine(file, line, sizeof(line))) {
			offset = 0;
			if (!ReadValueInLine(line, value, sizeof(value), &offset)) {
				DebugFatal("GetMissionSetup", "Can't find tile number");
			} else {
				tile = ReadValue(value);
			}
			if (!ReadValueInLine(line, value, sizeof(value), &offset)) {
				DebugFatal("GetMissionSetup", "Can't find build-on datum");
			} else if (ReadValue(value)) {
				gMapTileFlags[tile] |= TILEFLAGS_BUILDABLE;
			}
			if (!ReadValueInLine(line, value, sizeof(value), &offset)) {
				DebugFatal("GetMissionSetup", "Can't find walk-on datum");
			} else if (ReadValue(value)) {
				gMapTileFlags[tile] |= TILEFLAGS_WALKABLE;
			}
			if (!ReadValueInLine(line, value, sizeof(value), &offset)) {
				DebugFatal("GetMissionSetup", "Can't find drive-on datum");
			} else if (ReadValue(value)) {
				gMapTileFlags[tile] |= TILEFLAGS_DRIVEABLE;
			}
			if (!ReadValueInLine(line, value, sizeof(value), &offset)) {
				DebugFatal("GetMissionSetup", "Can't find sand-on datum");
			} else if (ReadValue(value)) {
				gMapTileFlags[tile] |= TILEFLAGS_SAND;
			}
			if (!ReadValueInLine(line, value, sizeof(value), &offset)) {
				/// #BUG A missing terrain value reports a missing sand setting.
				DebugFatal("GetMissionSetup", "Can't find sand-on datum");
			} else {
				gMapTileFlags[tile] |= ReadValue(value) << kMapCellTerrainShift;
			}
			if (!ReadValueInLine(line, value, sizeof(value), &offset)) {
				gMapTileTooltips[tile] = -1;
			} else {
				gMapTileTooltips[tile] = GetTextID(value);
			}
			if (gMapTileTooltips[tile] == 0) {
				gMapTileTooltips[tile] = -1;
			}
		}
		FileClose(file);
		if (gWriteBinaries) {
			wsprintfA(line, "bin\\%s.bin", gMissionAttribFileName);
			file = FileOpen(line, "wb", 0);
			if (file) {
				FileWrite(gMapTileFlags, 1, sizeof(gMapTileFlags), file);
				FileWrite(gMapTileTooltips, 1, sizeof(gMapTileTooltips), file);
				FileClose(file);
			}
		}
	} else {
		wsprintfA(line, "bin\\%s.bin", gMissionAttribFileName);
		file = FileOpen(line, "rb", 0);
		if (file == NULL) {
			FileFatal(line, false);
			return;
		}
		FileRead(gMapTileFlags, 1, sizeof(gMapTileFlags), file);
		FileRead(gMapTileTooltips, 1, sizeof(gMapTileTooltips), file);
		FileClose(file);
	}
}

// 0x0044CD10
void MapRevealArea(tagRECT *rect, u1 width, u1 height)
{
	u1 row;
	u1 column;
	u1 mask;
	if (rect->left < 0) rect->left = 0;
	if (rect->right > width) rect->right = width;
	if (rect->top < 0) rect->top = 0;
	if (rect->bottom > height) rect->bottom = height;
	u1 spanX = rect->right - rect->left;
	u1 spanY = rect->bottom - rect->top;
	TGameMapCell *cell = &gGameMap.map[gCellRows[rect->top] + rect->left];
	for (row = 0; row < spanY; row++) {
		for (column = 0; column < spanX; column++) {
			if (cell->shroudIndex & kMapShroudShapeMask) {
				mask = 0;
				if (column + rect->left > 0) {
					if (cell[-1].shroudIndex & kMapShroudShapeMask) mask = NEIGHBORFLAGS_WEST;
					if (row + rect->top < height - 1 && (cell[gGameMap.width - 1].shroudIndex & kMapShroudShapeMask)) mask |= NEIGHBORFLAGS_SOUTHWEST;
					if (row + rect->top > 0 && (cell[-gGameMap.width - 1].shroudIndex & kMapShroudShapeMask)) mask |= NEIGHBORFLAGS_NORTHWEST;
				} else {
					mask = (NEIGHBORFLAGS_NORTHWEST | NEIGHBORFLAGS_WEST | NEIGHBORFLAGS_SOUTHWEST);
				}
				if (column + rect->left < width - 1) {
					if (cell[1].shroudIndex & kMapShroudShapeMask) mask |= NEIGHBORFLAGS_EAST;
					if (row + rect->top > 0 && (cell[-gGameMap.width + 1].shroudIndex & kMapShroudShapeMask)) mask |= NEIGHBORFLAGS_NORTHEAST;
					if (row + rect->top < height - 1 && (cell[gGameMap.width + 1].shroudIndex & kMapShroudShapeMask)) mask |= NEIGHBORFLAGS_SOUTHEAST;
				} else {
					mask |= (NEIGHBORFLAGS_NORTHEAST | NEIGHBORFLAGS_EAST | NEIGHBORFLAGS_SOUTHEAST);
				}
				if (row + rect->top < height - 1) {
					if (cell[gGameMap.width].shroudIndex & kMapShroudShapeMask) mask |= NEIGHBORFLAGS_SOUTH;
				} else {
					mask |= (NEIGHBORFLAGS_SOUTHWEST | NEIGHBORFLAGS_SOUTH | NEIGHBORFLAGS_SOUTHEAST);
				}
				if (row + rect->top > 0) {
					if (cell[-gGameMap.width].shroudIndex & kMapShroudShapeMask) mask |= NEIGHBORFLAGS_NORTH;
				} else {
					mask |= (NEIGHBORFLAGS_NORTHWEST | NEIGHBORFLAGS_NORTH | NEIGHBORFLAGS_NORTHEAST);
				}
				cell->shroudIndex = gMapShroudIndices[mask] + kMapShroudVariantStride * (((column + rect->left) & 1) + (((row + rect->top) & 1) << 1));
			}
			if (cell->shroudIndex % kMapShroudVariantStride != kMapHiddenShroudShape) {
				if (gRadarRevealedMap->bitDepth == 16) {
					((u2 *)gRadarRevealedMap->buffer)[(row + rect->top) * gRadarUnshroudedMap->width + column + rect->left] =
						((u2 *)gRadarUnshroudedMap->buffer)[(row + rect->top) * gRadarUnshroudedMap->width + column + rect->left];
				} else {
					gRadarRevealedMap->buffer[(row + rect->top) * gRadarUnshroudedMap->width + column + rect->left] =
						gRadarUnshroudedMap->buffer[(row + rect->top) * gRadarUnshroudedMap->width + column + rect->left];
				}
			}
			cell++;
		}
		cell += width - spanX;
	}
}

// 0x0044CFF0
void HandleUnitShroudCircles(void)
{
#if DUNE_PATCH > 102
	if (gLastMapShroudChecksum != GetMapShroudChecksum()) {
		gPlayerCheatReportFlags[gSideId] |= CHEATREPORTFLAGS_SHROUDOFF;
	}
#endif
	gMapShroudCycle++;
	u1 *relations;
	TUnit *unit;
	for (u1 side = 0; side < kMaxSides; side++) {
		relations = gDiplomacy[side];
		if (!relations[gSideId]) {
			s4 cycle;
			u1 radius;
			for (TObject *unitObject = GetSide(side)->unitHead; unitObject != NULL; unitObject = unitObject->next) {
				unit = &unitObject->unit;
				cycle = gMapShroudCycle;
				radius = gUnitTemplateAttributes[unit->type].shroudRadius;
				if (unitObject->index % 8 != cycle % 8) continue;
				if (radius != 0 && !(unit->flags & UFLAGS_TRANSPORTATTACHED)) {
					MapRevealCircle(unit->blockToX, unit->blockToY, radius);
				}
			}
		}
	}
#if DUNE_PATCH > 102
	gLastMapShroudChecksum = GetMapShroudChecksum();
#endif
}

// 0x0044D0E0
void CheckAllMarkedTilesHaveUnitOnThem(void)
{
	u1 side;
	u2 index;
	for (u4 y = 0; y < gGameMap.height; y++) {
		for (u4 x = 0; x < gGameMap.width; x++) {
			if (gGameMap.map[x + gCellRows[y]].flags & CFLAGS_HASUNIT) {
				if (!GetUnitOnTile(x * kMapTilePixels, y * kMapTilePixels, &side, &index, false)) {
					DebugFatal("CheckAllMarkedTilesHaveUnitOnThem", "Tile (%d,%d) marked, unit not on it", x, y);
				}
			} else if (gGameMap.map[x + gCellRows[y]].flags & CFLAGS_INFANTRYSLOTS) {
				if (!GetUnitOnTile(x * kMapTilePixels, y * kMapTilePixels, &side, &index, false)) {
					DebugFatal("CheckAllMarkedTilesHaveUnitOnThem", "Tile (%d,%d) marked, infantry not on it", x, y);
				}
			}
		}
	}
	CheckAllUnitsAreMarkingTiles();
	CheckAllMarkedTilesHaveBuildingOnThem();
}

// 0x0044D1D0
void CheckAllMarkedTilesHaveBuildingOnThem(void)
{
	for (u4 y = 0; y < gGameMap.height; y++) {
		u4 x = 0;
		while (x < gGameMap.width) {
			if ((gGameMap.map[x + gCellRows[y]].flags & CFLAGS_HASBUILDING) && GetBuildingOnTile(x, y) == NULL) DebugFatal("CheckAllMarkedTilesHaveBuildingOnThem", "Tile (%d,%d) marked, building not on it", x, y);
			x++;
		}
	}
}

static inline u4 GetCellSide(u4 flags)
{
	return flags & kMapCellSideMask;
}

static inline u4 GetCellInfantrySide(u4 flags)
{
	return (flags >> kMapCellInfantrySideShift) & kMapCellSideMask;
}

// 0x0044D250
void CheckAllUnitsAreMarkingTiles(void)
{
	for (u4 side = 0; side < kMaxSides; side++) {
		for (TObject *unitObject = GetSide(side)->unitHead; unitObject != NULL; unitObject = unitObject->next) {
			if (unitObject->unit.flags & (UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) continue;
			if (unitObject->unit.state == esDestroyed || unitObject->unit.state == esInfiltrating) continue;
			u4 type = unitObject->unit.type;
			u1 behavior = gUnitTemplateAttributes[type].behavior;
			if (behavior == eUnitBehaviorCarryall || behavior == eUnitBehaviorFrigate || behavior == eUnitBehaviorOrnithopter || behavior == eUnitBehaviorDeathHand || behavior == eUnitBehaviorSandworm) continue;
			us4 cellX = unitObject->unit.blockFromX;
			us4 cellY = unitObject->unit.blockFromY;
			if (cellX >= gGameMap.width || cellY >= gGameMap.height) {
				DebugFatal("CheckAllUnitsAreMarkingTiles", "Unit blockFrom %d,%d is off map", cellX, cellY);
			}
			u4 flags = gGameMap.map[cellX + gCellRows[cellY]].flags;
			if (gUnitTemplateAttributes[type].isInfantry) {
				if (!(flags & (CFLAGS_FIRSTINFANTRYSLOTMASK << unitObject->unit.cellSlotFrom))) {
					DebugFatal("CheckAllUnitsAreMarkingTiles", "Tile (%d,%d) not marked correct infantry bit (oldWhich), yet infantry on it", cellX, cellY);
				}
				if (!(flags & CFLAGS_INFANTRYSLOTS)) {
					DebugFatal("CheckAllUnitsAreMarkingTiles", "Tile (%d,%d) not marked, yet infantry on it", cellX, cellY);
				}
				u4 infantrySide = GetCellInfantrySide(flags);
				if (infantrySide != side) {
					DebugFatal("CheckAllUnitsAreMarkingTiles", "Tile (%d,%d) infside %d, yet infantry side %d", cellX, cellY, infantrySide, side);
				}
				if (!(flags & CFLAGS_HASUNIT) && GetCellSide(flags) != side) {
					DebugFatal("CheckAllUnitsAreMarkingTiles", "Tile (%d,%d) side %d, yet infantry side %d", cellX, cellY, GetCellSide(flags), side);
				}
			} else {
				if (!(flags & CFLAGS_HASUNIT)) {
					DebugFatal("CheckAllUnitsAreMarkingTiles", "Tile (%d,%d) not marked, yet unit on it", cellX, cellY);
				}
				if (GetCellSide(flags) != side) {
					DebugFatal("CheckAllUnitsAreMarkingTiles", "Tile (%d,%d) side %d, yet unit side %d", cellX, cellY, GetCellSide(flags), side);
				}
			}
			if (unitObject->unit.flags & UFLAGS_BLOCKTOMARKED) {
				cellX = unitObject->unit.blockToX;
				cellY = unitObject->unit.blockToY;
				if (cellX >= gGameMap.width || cellY >= gGameMap.height) {
					DebugFatal("CheckAllUnitsAreMarkingTiles", "Unit blockTo %d,%d is off map", cellX, cellY);
				}
				flags = gGameMap.map[cellX + gCellRows[cellY]].flags;
				if (gUnitTemplateAttributes[type].isInfantry) {
					if (!(flags & CFLAGS_HASUNIT)) {
						if (!(flags & CFLAGS_INFANTRYSLOTS)) {
							DebugFatal("CheckAllUnitsAreMarkingTiles", "BlockTo Tile (%d,%d) not marked, yet infantry on it", cellX, cellY);
						}
						if (!(flags & (CFLAGS_FIRSTINFANTRYSLOTMASK << unitObject->unit.cellSlotTo))) {
							DebugFatal("CheckAllUnitsAreMarkingTiles", "BlockTo Tile (%d,%d) not marked correct infantry bit (which), yet infantry on it", cellX, cellY);
						}
						if (GetCellSide(flags) != side) {
							DebugFatal("CheckAllUnitsAreMarkingTiles", "BlockTo Tile (%d,%d) side %d, yet infantry side %d", cellX, cellY, GetCellSide(flags), side);
						}
					}
				} else {
					if (!(flags & CFLAGS_HASUNIT)) {
						DebugFatal("CheckAllUnitsAreMarkingTiles", "BlockTo Tile (%d,%d) not marked, yet unit on it", cellX, cellY);
					}
					if (GetCellSide(flags) != side) {
						DebugFatal("CheckAllUnitsAreMarkingTiles", "BlockTo Tile (%d,%d) side %d, yet unit side %d", cellX, cellY, GetCellSide(flags), side);
					}
				}
			}
		}
	}
}

static inline s4 GetTileDistance(s4 dx, s4 dy)
{
	return abs(dx) + abs(dy);
}

// 0x0044D500
bf FindSandwormThumperTarget(u1 x, u1 y, u1 *foundX, u1 *foundY)
{
	u1 owner;
	u2 index;
	u2 best = gGameMap.height + gGameMap.width;
	for (u4 row = 0; row < gGameMap.height; row++) {
		for (u4 column = 0; column < gGameMap.width; column++) {
			if ((gGameMap.map[gCellRows[row] + column].flags & CFLAGS_SAND) && (gGameMap.map[gCellRows[row] + column].flags & CFLAGS_INFANTRYSLOTS)) {
				TUnit *unit = GetUnitOnTile(column * kMapTilePixels, row * kMapTilePixels, &owner, &index, false);
				if (unit != NULL && gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorThumper && unit->state == esThumping) {
					u2 distance = abs(x - column) + abs(y - row);
					if (distance < best) {
						*foundX = column;
						*foundY = row;
						best = distance;
					}
				}
			}
		}
	}
	if (best < gGameMap.height + gGameMap.width) {
		return true;
	}
	return false;
}

// 0x0044D630
bf FindSandwormOccupiedTileTarget(u1 x, u1 y, u1 *foundX, u1 *foundY)
{
	u2 best = gGameMap.height + gGameMap.width;
	if (gGameMap.map[gCellRows[y] + x].flags & CFLAGS_HASUNIT) {
		*foundX = x;
		*foundY = y;
		return true;
	}
	for (u4 row = 0; row < gGameMap.height; row++) {
		for (u4 column = 0; column < gGameMap.width; column++) {
			if ((gGameMap.map[gCellRows[row] + column].flags & CFLAGS_SAND) && (gGameMap.map[gCellRows[row] + column].flags & CFLAGS_HASUNIT)) {
				u2 distance = GetTileDistance(x - column, y - row);
				if (distance < best) {
					best = distance;
					*foundX = column;
					*foundY = row;
				}
			}
		}
	}
	if (best < gGameMap.height + gGameMap.width) {
		return true;
	}
	return false;
}

// 0x0044D760
bf FindHarvesterSpiceTarget(TUnit *unit, u1 side, u1 *foundX, u1 *foundY)
{
	u4 tieBreakX;
	u4 tieBreakY;
	bf found;
	s4 bestDistance = gGameMap.height + gGameMap.width;
	u4 searchY = unit->savedTargetY;
	u4 searchX = unit->savedTargetX;
	if (gGameMap.map[searchX + gCellRows[searchY]].flags & kMapCellSpiceMask) {
		*foundX = searchX;
		*foundY = searchY;
		return true;
	}
	TBuilding *building = GetBuilding(side, unit->refineryIndex);
	if (building && gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorRefinery) {
		tieBreakX = POSITION_TO_TILE(building->x);
		tieBreakY = POSITION_TO_TILE(building->y);
	} else {
		tieBreakX = searchX;
		tieBreakY = searchY;
	}
	s4 bestTieBreakDistance = bestDistance;
	for (u4 row = 0; row < gGameMap.height; row++) {
		for (u4 column = 0; column < gGameMap.width; column++) {
			if ((gGameMap.map[gCellRows[row] + column].flags & kMapCellSpiceMask) &&
					!(gGameMap.map[gCellRows[row] + column].flags & CFLAGS_DEPLOYOCCUPIEDMASK)) {
				s4 distance = GetTileDistance(searchX - column, searchY - row);
				if (distance < bestDistance) {
					bestDistance = distance;
					bestTieBreakDistance = GetTileDistance(tieBreakX - column, tieBreakY - row);
				} else {
					if (distance != bestDistance) continue;
					s4 tieBreakDistance = GetTileDistance(tieBreakX - column, tieBreakY - row);
					if (tieBreakDistance >= bestTieBreakDistance) continue;
					bestTieBreakDistance = tieBreakDistance;
				}
				*foundX = column;
				*foundY = row;
			}
		}
	}
	if (bestDistance < gGameMap.height + gGameMap.width) {
		found = true;
		FindDenseSpiceNeighbor(foundX, foundY);
	} else {
		found = false;
	}
	return found;
}

// 0x0044D970
bf FindDenseSpiceNeighbor(u1 *x, u1 *y)
{
	bf found = false;
	s4 column;
	if ((gGameMap.map[*x + gCellRows[*y]].flags & kMapCellSpiceMask) == eMapSpiceLevel3 ||
			(gGameMap.map[*x + gCellRows[*y]].flags & kMapCellSpiceMask) == eMapSpiceLevel4) {
		return false;
	}
	s4 left = *x - 1;
	if (left < 0) {
		left = 0;
	}
	s4 right = *x + 2;
	if (right > gGameMap.width) {
		right = gGameMap.width;
	}
	s4 top = *y - 1;
	if (top < 0) {
		top = 0;
	}
	s4 bottom = *y + 2;
	if (bottom > gGameMap.height) {
		bottom = gGameMap.height;
	}
	for (s4 row = top; row < bottom; row++) {
		for (column = left; column < right; column++) {
			if ((gGameMap.map[column + gCellRows[row]].flags & kMapCellSpiceMask) >= eMapSpiceLevel3 && (column != *x || row != *y)) {
				*x = column;
				*y = row;
				found = true;
			}
		}
	}
	return found;
}

// 0x0044DA90
s4 GetFreeInfantrySlotMask(u4 flags)
{
	u4 mask = CFLAGS_LASTINFANTRYSLOT;
	bf done = false;
	while (!done) {
		if (!(flags & mask)) {
			done = true;
		} else {
			mask >>= 1;
		}
		if (mask < CFLAGS_FIRSTINFANTRYSLOTMASK) {
			done = true;
			mask = 0;
		}
	}
	return mask;
}

// 0x0044DAC0
void GetBuildingOnConcreteCount(u1 unusedSide, u1 type, u1 x, u1 y,
		u4 *buildTileCount, u4 *concreteTileCount)
{
	u4 skirt;
	u4 occupied;
	u4 bit;
	u4 total;
	u4 concrete;
	u4 originX;
	u4 originY;
	u4 row;
	u4 column;

	bit = 1;
	occupied = gBuildingTemplateAttributes[type].occupancyMask;
	skirt = gBuildingTemplateAttributes[type].skirtMask;
	originX = x;
	originY = y;
	total = 0;
	concrete = 0;
	for (row = 0; row < kBuildingFootprintSide; row++) {
		for (column = 0; column < kBuildingFootprintSide; column++) {
			if (skirt & bit) {
				/// #DECOMP Counting concrete also clears crater damage under the building skirt.
				gGameMap.map[gCellRows[originY + row] + originX + column].craterDamage = 0;
			}
			if (occupied & bit) {
				total++;
				if (gGameMap.map[gCellRows[originY + row] + originX + column].flags & CFLAGS_CONCRETE) {
					concrete++;
				}
			}
			bit *= 2;
		}
	}
	if (total == 0) {
		DebugFatal("GetBuildingOnConcreteCount", "buildTileCount==0 (Building %s)", gBuildingResourceNames[type]);
	}
	if (concrete > total) {
		DebugFatal("GetBuildingOnConcreteCount", "concreteTileCount > buildTileCount");
	}
	*buildTileCount = total;
	*concreteTileCount = concrete;
}

// 0x0044DBD0
void MarkBuildingTileData(u1 side, u1 type, u1 x, u1 y)
{
	u4 mask;
	u4 originX;
	u4 originY;
	u4 bit;
	u4 row;
	u4 column;

	mask = gBuildingTemplateAttributes[type].skirtMask;
	bit = 1;
	originX = x;
	originY = y;
	for (row = 0; row < kBuildingFootprintSide; row++) {
		for (column = 0; column < kBuildingFootprintSide; column++) {
			if (mask & bit) {
				gGameMap.map[gCellRows[originY + row] + originX + column].flags &= ~CFLAGS_BUILDABLE;
			}
			bit *= 2;
		}
	}
	mask = gBuildingTemplateAttributes[type].occupancyMask;
	bit = 1;
	for (row = 0; row < kBuildingFootprintSide; row++) {
		for (column = 0; column < kBuildingFootprintSide; column++) {
			if (mask & bit) {
				u1 foundSide;
				u2 index;
				if (GetUnitOnTile((originX + column) * kMapTilePixels, (originY + row) * kMapTilePixels, &foundSide, &index, false)) {
					index = kNoPoolIndex;
					TUnit *unit;
					do {
						unit = GetNextUnitOnTile(originX + column, originY + row, foundSide, &index);
						if (unit != NULL && foundSide != side) {
							GetSide(foundSide)->unitsLost++;
							GetSide(foundSide)->fUnitsLostByType[unit->type]++;
							TransferUnitToSide(foundSide, side, index, false);
						}
					} while (unit);
				}
				gGameMap.map[gCellRows[originY + row] + originX + column].flags &= ~kMapCellSideMask;
				gGameMap.map[gCellRows[originY + row] + originX + column].flags &= ~CFLAGS_BUILDABLE;
				gGameMap.map[gCellRows[originY + row] + originX + column].flags |= side | CFLAGS_HASBUILDING;
				if (gBuildingTemplateAttributes[type].behavior == eBuildingBehaviorRepair && (column != 1 || row != 1)) {
					gGameMap.map[gCellRows[originY + row] + originX + column].flags |= CFLAGS_BUILDINGBLOCKED;
				}
				if (gBuildingTemplateAttributes[type].behavior == eBuildingBehaviorHeavyFactory && column == 0 && row == 2) {
					gGameMap.map[gCellRows[originY + 2] + originX].flags |= CFLAGS_BUILDINGBLOCKED;
				}
				if (gBuildingTemplateAttributes[type].behavior == eBuildingBehaviorLightFactory && column == 2 && row == 1) {
					gGameMap.map[gCellRows[originY + 1] + originX + 2].flags |= CFLAGS_BUILDINGBLOCKED;
				}
				if (gBitsPerPixel == eImageBitDepthRGB16) {
					SetPixelOnRadar16(originX + column, originY + row, gRadarSideColors16[side]);
				} else {
					SetPixelOnRadar8(originX + column, originY + row, gRadarSideColors8[side]);
				}
			}
			bit *= 2;
		}
	}
	if (gBuildingTemplateAttributes[type].behavior == eBuildingBehaviorWall || gBuildingTemplateAttributes[type].behavior == eBuildingBehaviorTurret) {
		gGameMap.map[originX + gCellRows[originY]].flags |= CFLAGS_WALLORTURRET;
	}
}

// 0x0044DEE0
void RemoveBuildingAndSkirt(u1 type, u1 x, u1 y, u1 side)
{
	GetSide(side)->buildingCounts[gBuildingTemplateAttributes[type].logicalGroup]--;
	RemoveBuildingTileData(type, x, y);
	if (gBuildingTemplateAttributes[type].flags & BTFLAGS_HASSKIRT) {
		RemoveSkirt(x, y, type);
	}
}

// 0x0044DF60
void RemoveBuildingTileData(u1 type, u1 x, u1 y)
{
	s2 originY;
	s2 originX;
	bf restoreTerrain;
	u4 mask;
	u4 bit;
	s4 row;
	s4 column;

	bit = 1;
	originX = x;
	mask = gBuildingTemplateAttributes[type].skirtMask;
	originY = y;
	if (gBuildingTemplateAttributes[type].flags & BTFLAGS_FREMENBARRACKS) {
		restoreTerrain = false;
	} else {
		restoreTerrain = true;
	}
	for (row = 0; row < kBuildingFootprintSide; row++) {
		for (column = 0; column < kBuildingFootprintSide; column++) {
			if (mask & bit) {
				if (restoreTerrain) {
					gGameMap.map[gCellRows[originY + row] + originX + column].flags |= CFLAGS_BUILDABLE;
				}
				gGameMap.map[gCellRows[originY + row] + originX + column].flags &= ~CFLAGS_WALLORTURRET;
			}
			bit *= 2;
		}
	}
	mask = gBuildingTemplateAttributes[type].occupancyMask;
	bit = 1;
	for (row = 0; row < kBuildingFootprintSide; row++) {
		for (column = 0; column < kBuildingFootprintSide; column++) {
			if (mask & bit) {
				gGameMap.map[gCellRows[originY + row] + originX + column].flags &= ~CFLAGS_HASBUILDING;
				gGameMap.map[gCellRows[originY + row] + originX + column].flags &= ~CFLAGS_BUILDINGBLOCKED;
				if (restoreTerrain) {
					gGameMap.map[gCellRows[originY + row] + originX + column].flags |= CFLAGS_BUILDABLE | CFLAGS_WALKABLE | CFLAGS_DRIVEABLE;
				}
				if (gBitsPerPixel == eImageBitDepthRGB16) {
					SetPixelOnRadar16(originX + column, originY + row, gRadarDriveOnColor16);
				} else {
					SetPixelOnRadar8(originX + column, originY + row, gRadarDriveOnColor8);
				}
			}
			bit *= 2;
		}
	}
	CheckAdjacentWalls(x, y);
}

// 0x0044E120
void RemoveUnitTileData(TUnit *unit)
{
	if (gUnitTemplateAttributes[unit->type].isInfantry) {
		gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~(CFLAGS_FIRSTINFANTRYSLOTMASK << unit->cellSlotFrom);
		if (unit->flags & UFLAGS_BLOCKTOMARKED) {
			gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags &= ~(CFLAGS_FIRSTINFANTRYSLOTMASK << unit->cellSlotTo);
		}
	} else {
		if (!(gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags & CFLAGS_HASUNIT)) {
			DebugFatal("RemoveUnitTileData", "Error with unit code, blockFrom empty");
		}
		gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~CFLAGS_HASUNIT;
		if (gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags & CFLAGS_INFANTRYSLOTS) {
			gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~kMapCellSideMask;
			gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags |=
				GetCellInfantrySide(gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags);
		}
		if (unit->flags & UFLAGS_BLOCKTOMARKED) {
			if (!(gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags & CFLAGS_HASUNIT)) {
				DebugFatal("RemoveUnitTileData", "Error with unit code, blockTo empty");
			}
			gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags &= ~CFLAGS_HASUNIT;
			if (gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags & CFLAGS_INFANTRYSLOTS) {
				gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags &= ~kMapCellSideMask;
				gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags |= GetCellInfantrySide(gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags);
			}
		}
	}
}

// 0x0044E330
void RevealBuildingShroud(u1 type, u1 x, u1 y)
{
#if DUNE_PATCH > 102
	if (gLastMapShroudChecksum != GetMapShroudChecksum()) {
		gPlayerCheatReportFlags[gSideId] |= CHEATREPORTFLAGS_SHROUDOFF;
	}
#endif
	s4 offsetX = gBuildingTemplateAttributes[type].artWidth / (kMapTilePixels * 2);
	s4 offsetY = gBuildingTemplateAttributes[type].artHeight / (kMapTilePixels * 2);
	MapRevealCircle(x + offsetX, y + offsetY, gBuildingTemplateAttributes[type].shroudRadius);
#if DUNE_PATCH > 102
	gLastMapShroudChecksum = GetMapShroudChecksum();
#endif
}

// 0x0044E3B0
void MapRevealCircle(s4 x, s4 y, u1 radius)
{
	s4 row;
	s4 column;
	s4 cellX;
	s4 cellY;
	u1 mask;
	if (radius >= 8) {
		DebugFatal("Map.cpp", "Shroud circles only defined up to size %d", 7);
	}
	u1 *grid = gMapCircleGrids[radius];
	for (row = -radius; row < radius + 1; row++) {
		for (column = -radius; column < radius + 1; column++) {
			cellX = x + column;
			cellY = row + y;
			mask = *grid++;
			if (cellX < (u4)gGameMap.width && cellY < (u4)gGameMap.height) {
				gGameMap.map[gCellRows[cellY] + cellX].shroudIndex &= mask;
			}
		}
	}
	column = x - radius - 1;
	column = max(0, column);
	row = y - radius - 1;
	row = max(0, row);
	RECT rect = {column, row, x + radius + 2, y + radius + 2};
	MapRevealArea(&rect, gGameMap.width, gGameMap.height);
}

// 0x0044E4D0
bf TileHasAnySpice(s4 x, s4 y)
{
	if (IsInsidePlayArea(x, y) && (gGameMap.map[x + gCellRows[y]].flags & kMapCellSpiceMask) != 0) {
		return true;
	}
	return false;
}

// 0x0044E510
bf IsInsidePlayArea(s4 x, s4 y)
{
	if (x < 0 || y < 0 || x >= gGameMap.width || y >= gGameMap.height) {
		return false;
	}
	return true;
}

// 0x0044E540
bf IsWallBlockValid(s4 x, s4 y)
{
	if (!IsInsidePlayArea(x, y)) {
		return false;
	}
	if (gGameMap.map[x + gCellRows[y]].flags & CFLAGS_WALLORTURRET) {
		return true;
	}
	return false;
}

// 0x0044E580
u1 ResolveWall(s4 x, s4 y)
{
	if (!IsWallBlockValid(x, y)) {
		DebugFatal("MAP.CPP", "Wall block not valid");
	}
	s1 north = IsWallBlockValid(x, y - 1) * WALLCONNECTIONFLAGS_NORTH;
	s1 south = IsWallBlockValid(x, y + 1) * WALLCONNECTIONFLAGS_SOUTH;
	s1 west = IsWallBlockValid(x - 1, y) * WALLCONNECTIONFLAGS_WEST;
	s1 east = IsWallBlockValid(x + 1, y) * WALLCONNECTIONFLAGS_EAST;
	s1 mask = north | south | west | east;
	switch (mask) {
	case WALLCONNECTIONFLAGS_NONE: return 0;
	case WALLCONNECTIONFLAGS_NORTH: return 3;
	case WALLCONNECTIONFLAGS_SOUTH: return 4;
	case (WALLCONNECTIONFLAGS_NORTH | WALLCONNECTIONFLAGS_SOUTH): return 5;
	case WALLCONNECTIONFLAGS_WEST: return 2;
	case (WALLCONNECTIONFLAGS_NORTH | WALLCONNECTIONFLAGS_WEST): return 12;
	case (WALLCONNECTIONFLAGS_SOUTH | WALLCONNECTIONFLAGS_WEST): return 13;
	case (WALLCONNECTIONFLAGS_NORTH | WALLCONNECTIONFLAGS_SOUTH | WALLCONNECTIONFLAGS_WEST): return 9;
	case WALLCONNECTIONFLAGS_EAST: return 1;
	case (WALLCONNECTIONFLAGS_NORTH | WALLCONNECTIONFLAGS_EAST): return 11;
	case (WALLCONNECTIONFLAGS_SOUTH | WALLCONNECTIONFLAGS_EAST): return 15;
	case (WALLCONNECTIONFLAGS_NORTH | WALLCONNECTIONFLAGS_SOUTH | WALLCONNECTIONFLAGS_EAST): return 8;
	case (WALLCONNECTIONFLAGS_WEST | WALLCONNECTIONFLAGS_EAST): return 6;
	case (WALLCONNECTIONFLAGS_NORTH | WALLCONNECTIONFLAGS_WEST | WALLCONNECTIONFLAGS_EAST): return 7;
	case (WALLCONNECTIONFLAGS_SOUTH | WALLCONNECTIONFLAGS_WEST | WALLCONNECTIONFLAGS_EAST): return 10;
	case (WALLCONNECTIONFLAGS_NORTH | WALLCONNECTIONFLAGS_SOUTH | WALLCONNECTIONFLAGS_WEST | WALLCONNECTIONFLAGS_EAST): return 14;
	default:
		DebugFatal("Map.cpp", "TidyMap has found unknown situation");
		break;
	}
	return 0;
}

// 0x0044E6D0
void CheckAdjacentWalls(s4 x, s4 y)
{
	for (s4 row = y - 1; row < y + 2; row++) {
		for (s4 column = x - 1; column < x + 2; column++) {
			if ((column != x || row != y) && IsWallBlockValid(column, row)) {
				TBuilding *building = GetBuildingOnTile(column, row);
				if (building != NULL) {
					u1 behavior = gBuildingTemplateAttributes[building->type].behavior;
					if (behavior == eBuildingBehaviorWall || behavior == eBuildingBehaviorTurret) {
						building->wallImage = ResolveWall(column, row);
					}
				}
			}
		}
	}
}

// 0x0044E770
void InitCrates(void)
{
	for (u4 index = 0; index < kMaxCrates; index++) {
		gCrates[index].active = false;
	}
}

// 0x0044E790
u1 GetFreeCrateIndex(void)
{
	for (u1 index = 0; index < kMaxCrates; index++) {
		if (!gCrates[index].active) {
			return index;
		}
	}
	return kNoCrateIndex;
}

// 0x0044E7C0
void CreateCrate(void)
{
	u1 x;
	u1 y;
	u1 type;
	FindCrateLocation(&x, &y, &type);
	PlaceCrate(x, y, kMapCrateLifetimeTicks, type, 0, 0);
}

// 0x004E0E18
u1 gMapCrateTypeThresholds[6] = { 50, 65, 70, 75, 95, 100 };

// 0x0044E800
void FindCrateLocation(u1 *x, u1 *y, u1 *type)
{
	do {
#line SOURCE_LINE(1842, 1873, 1873) SOURCE_FILE(map.cpp)
		*x = Random(__FILE__, __LINE__) % gGameMap.width;
		*y = Random(__FILE__, __LINE__) % gGameMap.height;
	} while ((gGameMap.map[*x + gCellRows[*y]].flags & (CFLAGS_PLACEMENTBLOCKEDMASK | CFLAGS_DRIVEABLE | CFLAGS_WALKABLE)) !=
			(CFLAGS_DRIVEABLE | CFLAGS_WALKABLE));
	u1 chance = Random(__FILE__, __LINE__) % 100U;
#line 1062 SOURCE_FILE(map.cpp)
	u1 index = 0;
	*type = eCrateNone;
	while (index < 100 && *type == eCrateNone) {
		if (gMapCrateTypeThresholds[index] > chance) {
			*type = index;
		}
		index++;
	}
	if (*type == eCrateNone) {
		DebugFatal("Map.cpp", "Creating illegal crate");
	}
}

// 0x0044E8E0
void PlaceCrate(u1 x, u1 y, s4 countdown, u1 type, u1 imageIndex, u1 respawnCount)
{
	u1 index = GetFreeCrateIndex();
	if (index != kNoCrateIndex) {
		gCrates[index].active = true;
		gCrates[index].x = x;
		gCrates[index].y = y;
		gCrates[index].countdown = countdown;
		gCrates[index].type = type;
		gCrates[index].imageIndex = imageIndex;
		gCrates[index].respawnCount = respawnCount;
		gGameMap.map[x + gCellRows[y]].flags |= CFLAGS_HASCRATE;
	}
}

// 0x0044E970
u1 CheckCrateAt(s4 x, s4 y, u1 *crateIndex)
{
	*crateIndex = kNoCrateIndex;

	u1 type;
	for (u4 index = 0; index < kMaxCrates; index++) {
		if (x == gCrates[index].x && y == gCrates[index].y && gCrates[index].active == true) {
			type = gCrates[index].type;
			*crateIndex = index;
			return type;
		}
	}
	return eCrateNone;
}

// 0x0044E9D0
u1 GetCrateFromMap(s4 x, s4 y)
{
	u1 type;
	for (u4 i = 0; i < kMaxCrates; i++) {
		if (x == gCrates[i].x && y == gCrates[i].y && gCrates[i].active == true) {
			type = gCrates[i].type;
			switch (type) {
			case eCrateRepeatingSpiceBloom:
				break;
			case eCrateSpiceRange4:
			case eCrateSpiceRange5:
			case eCrateSpiceRange6:
				PickUpCrate(i);
				break;
			default:
				gGameMap.map[gCrates[i].x + gCellRows[gCrates[i].y]].flags &= ~CFLAGS_HASCRATE;
				gCrates[i].active = false;
				break;
			}
			return type;
		}
	}
	return kCrateNotFound;
}

// 0x0044EA70
void UpdateCrates(void)
{
	u1 regularCrateCount = 0;
	for (u4 i = 0; i < kMaxCrates; i++) {
		if (gCrates[i].active == true) {
			if (gCrates[i].type < ARRAY_SIZE(gMapCrateTypeThresholds)) {
				regularCrateCount++;
			}
			if (--gCrates[i].countdown == 0) {
				switch (gCrates[i].type) {
				case eCrateRepeatingSpiceBloom:
				case eCrateSpiceRange4:
				case eCrateSpiceRange5:
					if ((gGameMap.map[gCrates[i].x + gCellRows[gCrates[i].y]].flags &
							(kMapCellSpiceMask | CFLAGS_DEPLOYOCCUPIEDMASK)) == 0) {
						gCrates[i].imageIndex++;
						gCrates[i].type++;
						/// #BUG The active side found here is not used: the explosion takes gGameTicks & 7.
						u1 side = gGameTicks;
						do {
							side = (side + 1) % kMaxSides;
						} while (!GetSide(side)->active);
						/// #BUG The y coordinate omits the cell-centre offset used for x.
						if (gTemplateGroupIDs.spiceBloomExplosion != kNoExplosion) {
							ModelAddExplosion((u4)gGameTicks % kMaxSides, gTemplateGroupIDs.spiceBloomExplosion, TILE_TO_CENTER_PIXEL(gCrates[i].x),
									gCrates[i].y * kMapTilePixels, 0, 0, 0, 0, 0);
						}
					}
#line SOURCE_LINE(1995, 2026, 2026) SOURCE_FILE(map.cpp)
					gCrates[i].countdown = Random(__FILE__, __LINE__) % kSpiceBloomDelayRangeTicks + kSpiceBloomMinDelayTicks;
#line 1165 SOURCE_FILE(map.cpp)
					break;
				case eCrateSpiceRange6:
					if ((gGameMap.map[gCrates[i].x + gCellRows[gCrates[i].y]].flags &
							(kMapCellSpiceMask | CFLAGS_DEPLOYOCCUPIEDMASK)) == 0) {
						SpiceMound(gCrates[i].x, gCrates[i].y, 6);
						PickUpCrate(i);
					} else {
#line SOURCE_LINE(2010, 2041, 2041) SOURCE_FILE(map.cpp)
						gCrates[i].countdown = Random(__FILE__, __LINE__) % kSpiceBloomDelayRangeTicks + kSpiceBloomMinDelayTicks;
#line 1175 SOURCE_FILE(map.cpp)
					}
					break;
				default:
					gCrates[i].active = false;
					gGameMap.map[gCrates[i].x + gCellRows[gCrates[i].y]].flags &= ~CFLAGS_HASCRATE;
					break;
				}
			}
		}
	}
	if (regularCrateCount < gMaxNumberOfCrates) {
		CreateCrate();
	}
}

// 0x0044EC50
void UpdateSpiceInRegion(tagRECT *rect)
{
	u1 width = gGameMap.width;
	u1 height = gGameMap.height;
	u1 row;
	u1 column;
	u1 mask;
	u4 spice;
	if (rect->left < 0) rect->left = 0;
	if (rect->right > width) rect->right = width;
	if (rect->top < 0) rect->top = 0;
	if (rect->bottom > height) rect->bottom = height;
	u1 spanX = rect->right - rect->left;
	u1 spanY = rect->bottom - rect->top;
	TGameMapCell *cell = &gGameMap.map[gCellRows[rect->top] + rect->left];
	for (row = 0; row < spanY; row++) {
		for (column = 0; column < spanX; column++) {
			spice = cell->flags & kMapCellSpiceMask;
			if (spice > eMapSpiceLevel2) {
				cell->tileIndex = gMapDenseSpiceTiles[gMapSpiceSeeds[(column + rect->left) % 8 + 8 * ((row + rect->top) % 8)]];
			} else if (spice == eMapSpiceLevel1 || spice == eMapSpiceLevel2) {
				mask = 0;
				if (column + rect->left > 0) {
					if (cell[-1].flags & kMapCellSpiceMask) mask = NEIGHBORFLAGS_WEST;
					if (row + rect->top < height - 1 && (cell[gGameMap.width - 1].flags & kMapCellSpiceMask)) mask |= NEIGHBORFLAGS_SOUTHWEST;
					if (row + rect->top > 0 && (cell[-gGameMap.width - 1].flags & kMapCellSpiceMask)) mask |= NEIGHBORFLAGS_NORTHWEST;
				} else {
					mask = (NEIGHBORFLAGS_NORTHWEST | NEIGHBORFLAGS_WEST | NEIGHBORFLAGS_SOUTHWEST);
				}
				if (column + rect->left < width - 1) {
					if (cell[1].flags & kMapCellSpiceMask) mask |= NEIGHBORFLAGS_EAST;
					if (row + rect->top > 0 && (cell[-gGameMap.width + 1].flags & kMapCellSpiceMask)) mask |= NEIGHBORFLAGS_NORTHEAST;
					if (row + rect->top < height - 1 && (cell[gGameMap.width + 1].flags & kMapCellSpiceMask)) mask |= NEIGHBORFLAGS_SOUTHEAST;
				} else {
					mask |= (NEIGHBORFLAGS_NORTHEAST | NEIGHBORFLAGS_EAST | NEIGHBORFLAGS_SOUTHEAST);
				}
				if (row + rect->top < height - 1) {
					if (cell[gGameMap.width].flags & kMapCellSpiceMask) mask |= NEIGHBORFLAGS_SOUTH;
				} else {
					mask |= (NEIGHBORFLAGS_SOUTHWEST | NEIGHBORFLAGS_SOUTH | NEIGHBORFLAGS_SOUTHEAST);
				}
				if (row + rect->top > 0) {
					if (cell[-gGameMap.width].flags & kMapCellSpiceMask) mask |= NEIGHBORFLAGS_NORTH;
				} else {
					mask |= (NEIGHBORFLAGS_NORTHWEST | NEIGHBORFLAGS_NORTH | NEIGHBORFLAGS_NORTHEAST);
				}
				cell->tileIndex = gMapSparseSpiceTiles[mask];
			}
			cell++;
		}
		cell += width - spanX;
	}
}

// 0x0044EF10
void SpiceMound(u1 x, u1 y, u1 radius)
{
	u4 count = radius * radius * 2;
	u1 side = 0;
	for (u4 i = 0; i < count; i++) {
#line SOURCE_LINE(2204, 2235, 2235) SOURCE_FILE(map.cpp)
		s4 direction = Random(__FILE__, __LINE__) & kFacingMask;
		s4 bulletDelay = Random(__FILE__, __LINE__) & kSpiceMoundBulletDelayMask;
		u1 step = Random(__FILE__, __LINE__) % radius;
#line 1256 SOURCE_FILE(map.cpp)
		s4 cellX = x + gSinValues[direction][step] / 2048;
		s4 cellY = y + gCosValues[direction][step] / 2048;
		if (cellX > 0 && cellX < gGameMap.width && cellY > 0 && cellY < gGameMap.height &&
				(gGameMap.map[cellX + gCellRows[cellY]].flags & (kMapCellSpiceMask | CFLAGS_SAND))) {
			do {
				side = (side + 1) % kMaxSides;
			} while (!GetSide(side)->active);
			ModelAddBullet(side, gTemplateGroupIDs.spiceExplosionBullet, bulletDelay, kNoPoolIndex, TILE_TO_CENTER_PIXEL(x), TILE_TO_CENTER_PIXEL(y),
#if DUNE_PATCH <= 102
#line 2222 SOURCE_FILE(map.cpp)
					cellX * kMapTilePixels + (Random(__FILE__, __LINE__) & kMapTilePixelMask), cellY * kMapTilePixels + (Random(__FILE__, __LINE__) & kMapTilePixelMask), kNoPoolIndex, -1);
#line 1268 SOURCE_FILE(map.cpp)
#else
#line 2260 SOURCE_FILE(map.cpp)
					cellX * kMapTilePixels + (Random(__FILE__, __LINE__) & kMapTilePixelMask),
					cellY * kMapTilePixels + (Random(__FILE__, __LINE__) & kMapTilePixelMask), kNoPoolIndex, -1);
#line 1273 SOURCE_FILE(map.cpp)
#endif
		}
	}
	PlaySoundAt(GetSampleID("S_SPICEMOUND"), x, y);
}

// 0x0044F110
void PickUpCrate(u1 index)
{
	if (gCrates[index].respawnCount) {
		gCrates[index].respawnCount--;
		gCrates[index].imageIndex = kSpiceBloomImageIndex;
#line SOURCE_LINE(2246, 2285, 2285) SOURCE_FILE(map.cpp)
		gCrates[index].countdown = Random(__FILE__, __LINE__) % kSpiceBloomDelayRangeTicks + kSpiceBloomMinDelayTicks;
#line 1288 SOURCE_FILE(map.cpp)
		gCrates[index].type = eCrateRepeatingSpiceBloom;
	} else {
		gCrates[index].active = false;
		gGameMap.map[gCrates[index].x + gCellRows[gCrates[index].y]].flags &= ~CFLAGS_HASCRATE;
	}
}

// 0x0044F1B0
void AddSkirt(u1 x, u1 y, u1 type)
{
	u1 width;
	u1 depth;
	u1 height = gBuildingTemplateAttributes[type].artHeight / kMapTilePixels;
	u2 bareTile;
	u2 concreteTile;
	switch (gBuildingTemplateAttributes[type].artWidth / kMapTilePixels) {
	case 2:
		width = 2;
		depth = 2;
		bareTile = 617;
		concreteTile = 649;
		break;
	case 3:
		width = 3;
		depth = 2;
		bareTile = 611;
		concreteTile = 643;
		break;
	default:
		/// #BUG Prints the unit name with this number, not the building name.
		DebugFatal("MAP.CPP", "Building %s can't have a skirt to add", gUnitResourceNames[type]);
		return;
	}
	y += height - depth;
	u1 column;
	for (u1 row = 0; row < depth; row++) {
		for (column = 0; column < width; column++) {
			if (gGameMap.map[x + column + gCellRows[y + row]].flags & CFLAGS_CONCRETE)
				gGameMap.map[x + column + gCellRows[y + row]].tileIndex = column + concreteTile + 20 * row;
			else
				gGameMap.map[x + column + gCellRows[y + row]].tileIndex = column + bareTile + 20 * row;
		}
	}
}

// 0x0044F2F0
void RemoveSkirt(u1 x, u1 y, u1 type)
{
	u1 width;
	u1 depth;
	u1 height = gBuildingTemplateAttributes[type].artHeight / kMapTilePixels;
	switch (gBuildingTemplateAttributes[type].artWidth / kMapTilePixels) {
	case 2:
		width = 2;
		depth = 2;
		break;
	case 3:
		width = 3;
		depth = 2;
		break;
	default:
		/// #BUG Prints the unit name with this number, not the building name.
		DebugFatal("MAP.CPP", "Building %s can't have a skirt to remove", gUnitResourceNames[type]);
		return;
	}
	y += height - depth;
	u1 column;
	for (u1 row = 0; row < depth; row++) {
		for (column = 0; column < width; column++) {
			if (gGameMap.map[x + column + gCellRows[y + row]].flags & CFLAGS_CONCRETE) {
				gGameMap.map[x + column + gCellRows[y + row]].tileIndex = 651;
			} else {
#line SOURCE_LINE(2378, 2417, 2417) SOURCE_FILE(map.cpp)
				gGameMap.map[x + column + gCellRows[y + row]].tileIndex = gMapGroundRestorationTiles[Random(__FILE__, __LINE__) & 7];
#line 1363 SOURCE_FILE(map.cpp)
			}
		}
	}
}

#if DUNE_PATCH > 102
// 0x0044F440
s4 GetMapShroudChecksum(void)
{
	s4 x;
	s4 state = 0;
	for (s4 y = 0; y < gGameMap.height; y += 4) {
		for (x = 0; x < gGameMap.width; x += 4) {
			state += gGameMap.map[x + gCellRows[y]].shroudIndex;
		}
	}
	return state;
}
#endif
