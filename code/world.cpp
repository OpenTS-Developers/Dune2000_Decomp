/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "world.h"
#include "coordinates.h"
#include "error.h"
#include "map.h"
#include "setup.h"
#include "side.h"
#include "unit.h"
#include "winmain.h"
#include "mission.h"
#include "main.h"
#include "display.h"
#include "uimanager.h"

#include <stdlib.h>
#include <string.h>

LAYOUT_CHECK(WorldSelectionOffsetsCheck, offsetof(TUnit, selectedGroup) == 0x19 && offsetof(TUnit, movementSteps) == 0x4F
	&& offsetof(TBuilding, selected) == 0x35 && sizeof(((TBuilding *)0)->selected) == 1);
LAYOUT_CHECK(WorldExcludedAirTypeOffsetCheck, offsetof(TTemplateGroupIDs, frigate) == 0x0E);
LAYOUT_CHECK(WorldBuildingExitOffsetsCheck, offsetof(TBuildingTemplateAttributes, entryOrBarrelOffsetX) == 0x60
	&& offsetof(TBuildingTemplateAttributes, entryOrBarrelOffsetY) == 0x61
	&& sizeof(((TBuildingTemplateAttributes *)0)->entryOrBarrelOffsetX) == 1
	&& sizeof(((TBuildingTemplateAttributes *)0)->entryOrBarrelOffsetY) == 1);

LAYOUT_CHECK(WorldBuildingSelectionOffsetsCheck, offsetof(TBuilding, selected) == 0x35 && offsetof(TBuilding, assignedHarvesterCount) == 0x37
	&& sizeof(((TBuilding *)0)->assignedHarvesterCount) == 1 && offsetof(TBuilding, state) == 0x30 && offsetof(TBuilding, flags) == 0x28);
LAYOUT_CHECK(WorldBarrelArtIndexCheck, offsetof(TBuildingTemplateAttributes, barrelArtIndex) == 0x18 && sizeof(s4) == 4);
LAYOUT_CHECK(WorldRefineryIndexCheck, offsetof(TUnit, refineryIndex) == 0x58 && sizeof(((TUnit *)0)->refineryIndex) == 2);

LAYOUT_CHECK(WorldPoolLookupLayoutCheck, sizeof(TUnit) == 0x7C && sizeof(TBuilding) == 0x54 && sizeof(TObject) == 0x94 &&
	sizeof(TSide) == 0x26990 && offsetof(TSide, objectArray) == 0x30 && offsetof(TObject, recordKind) == 0x90 &&
	sizeof(((TObject *)0)->recordKind) == 4 && offsetof(TSide, active) == 0x24250 &&
	sizeof(((TSide *)0)->active) == 1 && sizeof(u2) == 2 && sizeof(u1) == 1);
#define kMapTileCoordinateClampMax 127
#define kTileSearchDirectionMask ((int)ARRAY_SIZE(gTileSearchOffsetsX) - 1)

// 0x00798628
u1 gSidesToProcess = 0;

// 0x00798630
ch gScorePlayerNames[kMaxSides][60] = {0};

// 0x00798810
s4 gScorePlayerTotals[kMaxSides] = {0};

// 0x00798830
u1 gDiplomacy[kMaxSides][kMaxSides] = {0};
LAYOUT_CHECK(SideDiplomacyExtentCheck, sizeof(gDiplomacy) == 8 * 8);

// 0x00798870
TSide gSideArray[kMaxSides] = {0};
// 0x008CD4F0
u1 gSideHouseIDs[kMaxSides] = {0};

LAYOUT_CHECK(SideBackingExtentCheck, sizeof(gSideArray) == 0x134C80 && sizeof(gSideHouseIDs) == 8);

// 0x004EB2D8
s1 gTileSearchOffsetsX[4] = { -1, 0, 1, 0 };
s1 gTileSearchOffsetsY[4] = { 0, 1, 0, -1 };
s1 gTileSearchLegGrowth[4] = { 0, 1, 0, 1 };

// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x80048588
void ResetSides(void)
{
	gSidesToProcess = 0;
	for (s4 side = kMaxSides - 1; side >= 0; side--) gSideArray[side].active = false;
}

// 0x004A45D0
u1 CreateSide()
{
	if (gSidesToProcess == kMaxSides)
		DebugFatal("Error", "Can't create more sides");
	gSideArray[gSidesToProcess].Init(gSidesToProcess, gSideHouseIDs[gSidesToProcess]);
	gSideArray[gSidesToProcess].active = true;
	gSidesToProcess++;
	return gSidesToProcess;
}

// 0x004A4660
TSide *GetSide(u1 side)
{
	if (side >= kMaxSides)
		DebugFatal("Error", "Trying to access side out of range (%d)", side);
	return &gSideArray[side];
}

#ifdef PSX
// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x80048694
void ClearSideActiveFlags(void)
{
	for (s4 side = kMaxSides - 1; side >= 0; side--) gSideArray[side].active = false;
}
#endif

// 0x004A46B0
TUnit *GetUnit(u1 side, u2 objIndex)
{
	if (side >= kMaxSides)
		DebugFatal("Error", "Trying to access side out of range (%d)", side);

	/// #BUG An invalid index can read beyond the pool and return NULL before the range check.
	TObject *object = &gSideArray[side].objectArray[objIndex];
	TUnit *unit = &object->unit;
	if (object->recordKind != eObjectKindUnit)
		return NULL;
	if (objIndex >= kMaxUnitsPerSide)
		DebugFatal("GetUnit", "objIndex >= kMaxUnitsPerSide");
	return unit;
}

// 0x004A4740
TBuilding *GetBuilding(u1 side, u2 objIndex)
{
	if (objIndex == kNoPoolIndex)
		return NULL;
	if (side >= kMaxSides)
		DebugFatal("Error", "Trying to access side out of range (%d)", side);

	if (!gSideArray[side].active)
		return NULL;
	TObject *object = &gSideArray[side].objectArray[objIndex];
	TBuilding *building = &object->building;
	if (object->recordKind != eObjectKindBuilding)
		return NULL;
	if (objIndex >= kMaxUnitsPerSide)
		DebugFatal("AttackUnit", "objIndex >= kMaxUnitsPerSide");
	return building;
}

// 0x004A47F0
bf IsNearBuildingTile(u4 pixelX, u4 pixelY, TBuilding *building, s4 *tileX, s4 *tileY)
{
	s2 fromX = POSITION_TO_TILE(building->x);
	s2 fromY = (building->y / kPositionOnePixel - gBuildingTemplateAttributes[building->type].artHeight) / kMapTilePixels;
	u4 mask = gBuildingTemplateAttributes[building->type].occupancyMask;
	s2 queryX = pixelX / kMapTilePixels;
	s2 queryY = pixelY / kMapTilePixels;
	u4 bit = 1;
	for (s4 y = 0; y < kBuildingFootprintSide; y++) {
		for (s4 x = 0; x < kBuildingFootprintSide; x++) {
			if ((mask & bit) != 0) {
				if (abs(queryX - (fromX + x)) <= 1 && abs(queryY - (fromY + y)) <= 1) {
					*tileX = fromX + x;
					*tileY = fromY + y;
					return true;
				}
			}
			bit <<= 1;
		}
	}
	return false;
}

// 0x004A4900
bf FindEnemyUnitInRange(s4 pixelX, s4 pixelY, u4 side, u4 rangeOverride,
		s4 *targetX, s4 *targetY, u1 *targetSide, u2 *targetIndex,
		s1 primaryWeapon, s1 secondaryWeapon, bf includeStealth, bf searchAirborne, bf searchMovingSandworms)
{
	*targetIndex = kNoPoolIndex;
	if (primaryWeapon == kNoWeapon)
		DebugFatal("EnemyUnitInRange", "Primary bullet invalid");

	u4 range;
	u2 centerX;
	u2 centerY;
	if (rangeOverride == 0) {
		if (secondaryWeapon == kNoWeapon) {
			range = gBulletTemplateAttributes[primaryWeapon].range;
		} else {
			u4 primaryRange = gBulletTemplateAttributes[primaryWeapon].range;
			u4 secondaryRange = gBulletTemplateAttributes[secondaryWeapon].range;
			range = max(primaryRange, secondaryRange);
		}
	} else {
		range = rangeOverride;
	}
	u1 legLength = 1;
	u1 remaining = 1;
	u1 direction = 0;
	u1 x = pixelX / kMapTilePixels;
	u1 y = pixelY / kMapTilePixels;
	while (legLength < (s4)(range * 2) / kMapTilePixels + 2) {
		x += gTileSearchOffsetsX[direction];
		y += gTileSearchOffsetsY[direction];
		remaining--;
		if (remaining == 0) {
			legLength += gTileSearchLegGrowth[direction];
			remaining = legLength;
			direction = (direction + 1) & kTileSearchDirectionMask;
		}
		if (x < gGameMap.width && y < gGameMap.height) {
			u4 flags = gGameMap.map[x + gCellRows[y]].flags;
			if ((flags & CFLAGS_ARRIVALBLOCKEDMASK) != 0 && gDiplomacy[side][(flags & kMapCellSideMask)] == eSideDiplomacyHostile) {
				centerX = TILE_TO_CENTER_PIXEL(x);
				centerY = TILE_TO_CENTER_PIXEL(y);
				u1 foundSide;
				u2 foundIndex;
				TUnit *unit = GetUnitOnTile(centerX, centerY, &foundSide, &foundIndex, !includeStealth);
				if (unit != NULL && unit->state != esDestroyed && IsInRange(pixelX, pixelY, centerX, centerY, range)) {
					*targetX = unit->x / kPositionOnePixel;
					*targetY = unit->y / kPositionOnePixel;
					*targetIndex = foundIndex;
					*targetSide = foundSide;
					return true;
				}
			}
		}
	}
	if (rangeOverride != 0)
		return false;

	if (searchAirborne && (gBulletTemplateAttributes[primaryWeapon].antiAircraft
			|| (secondaryWeapon != kNoWeapon && gBulletTemplateAttributes[secondaryWeapon].antiAircraft))) {
		if (secondaryWeapon != kNoWeapon && gBulletTemplateAttributes[primaryWeapon].antiAircraft
				&& gBulletTemplateAttributes[secondaryWeapon].antiAircraft) {
			u4 primaryRange = gBulletTemplateAttributes[primaryWeapon].range;
			u4 secondaryRange = gBulletTemplateAttributes[secondaryWeapon].range;
			range = max(primaryRange, secondaryRange);
		} else if (gBulletTemplateAttributes[primaryWeapon].antiAircraft) {
			range = gBulletTemplateAttributes[primaryWeapon].range;
		}
		/// #BUG When only the secondary weapon hits aircraft, a longer primary range can admit unreachable targets.
		legLength = 1;
		remaining = 1;
		direction = 0;
		x = pixelX / kMapTilePixels;
		y = pixelY / kMapTilePixels;
		while (legLength < (s4)(range * 2) / kMapTilePixels + 2) {
			x += gTileSearchOffsetsX[direction];
			y += gTileSearchOffsetsY[direction];
			remaining--;
			if (remaining == 0) {
				legLength += gTileSearchLegGrowth[direction];
				remaining = legLength;
				direction = (direction + 1) & kTileSearchDirectionMask;
			}
			if (x < gGameMap.width && y < gGameMap.height && (gGameMap.map[x + gCellRows[y]].flags & CFLAGS_AIRBORNEOCCUPANCY) != 0) {
				TUnit *unit;
				for (u4 enemySide = 0; enemySide < kMaxSides; enemySide++) {
					if (gDiplomacy[side][enemySide] != eSideDiplomacyHostile)
						continue;
					for (TObject *unitObject = GetSide(enemySide)->unitHead; unitObject != NULL; unitObject = unitObject->next) {
						unit = &unitObject->unit;
						if ((unit->flags & (u4)UFLAGS_AIRBORNE) != 0 && unit->type != gTemplateGroupIDs.frigate
								&& (unit->blockToX == x || unit->blockFromX == x) && (unit->blockFromY == y || unit->blockToY == y)) {
							centerX = TILE_TO_CENTER_PIXEL(x);
							centerY = TILE_TO_CENTER_PIXEL(y);
							if (IsInRange(pixelX, pixelY, centerX, centerY, range)) {
								*targetX = unit->x / kPositionOnePixel;
								*targetY = unit->y / kPositionOnePixel;
								*targetIndex = unitObject->index;
								*targetSide = enemySide;
								return true;
							}
						}
					}
				}
			}
		}
	}
	if (searchMovingSandworms) {
		if (secondaryWeapon == kNoWeapon) {
			range = gBulletTemplateAttributes[primaryWeapon].range;
		} else {
			u4 primaryRange = gBulletTemplateAttributes[primaryWeapon].range;
			u4 secondaryRange = gBulletTemplateAttributes[secondaryWeapon].range;
			range = max(primaryRange, secondaryRange);
		}
		legLength = 1;
		remaining = 1;
		direction = 0;
		x = pixelX / kMapTilePixels;
		y = pixelY / kMapTilePixels;
		while (legLength < (s4)(range * 2) / kMapTilePixels + 2) {
			x += gTileSearchOffsetsX[direction];
			y += gTileSearchOffsetsY[direction];
			remaining--;
			if (remaining == 0) {
				legLength += gTileSearchLegGrowth[direction];
				remaining = legLength;
				direction = (direction + 1) & kTileSearchDirectionMask;
			}
			if (x < gGameMap.width && y < gGameMap.height && (gGameMap.map[x + gCellRows[y]].flags & CFLAGS_SANDWORMOCCUPANCY) != 0) {
				TUnit *unit;
				/// #DECOMP The worm search skips cloaked worms even when includeStealth is set.
				for (u4 enemySide = 0; enemySide < kMaxSides; enemySide++) {
					for (TObject *unitObject = GetSide(enemySide)->unitHead; unitObject != NULL; unitObject = unitObject->next) {
						unit = &unitObject->unit;
						if (unit->state == esSandwormMoving && (unit->flags & UFLAGS_STEALTH) == 0 && unit->blockFromX == x && unit->blockFromY == y
								&& IsInRange(pixelX, pixelY,
									TILE_TO_CENTER_PIXEL(x), TILE_TO_CENTER_PIXEL(y), range))
						{
							*targetX = unit->x / kPositionOnePixel;
							*targetY = unit->y / kPositionOnePixel;
							*targetIndex = unitObject->index;
							*targetSide = enemySide;
							return true;
						}
					}
				}
			}
		}
	}
	return false;
}

// 0x004A4FD0
bf FindEnemyBuildingInRange(s4 pixelX, s4 pixelY, u4 side, s4 *targetX, s4 *targetY,
		u1 *targetSide, u2 *targetIndex, s1 primaryWeapon, s1 secondaryWeapon, bf turretOnly)
{
	TBuilding *building = NULL;
	*targetIndex = kNoPoolIndex;
	*targetSide = 0;
	u4 primaryRange = gBulletTemplateAttributes[primaryWeapon].range;
	u4 secondaryRange = secondaryWeapon != kNoWeapon ? gBulletTemplateAttributes[secondaryWeapon].range : 0;
	u4 range = max(secondaryRange, primaryRange);
	u1 legLength = 1;
	u1 remaining = 1;
	u1 direction = 0;
	u1 x = pixelX / kMapTilePixels;
	u1 y = pixelY / kMapTilePixels;
	u1 buildingSide;
	u2 index;
	while (legLength < (s4)(range * 2) / kMapTilePixels + 2) {
		if (x < gGameMap.width && y < gGameMap.height && (gGameMap.map[x + gCellRows[y]].flags & CFLAGS_HASBUILDING) != 0 &&
				gDiplomacy[side][(gGameMap.map[x + gCellRows[y]].flags & kMapCellSideMask)] == eSideDiplomacyHostile &&
				GetBuildingOnTile(x, y, &building, &buildingSide, &index)) {
			u1 behavior = gBuildingTemplateAttributes[building->type].behavior;
			if (behavior != eBuildingBehaviorWall && (!turretOnly || behavior == eBuildingBehaviorTurret)) {
				u2 centerX = TILE_TO_CENTER_PIXEL(x);
				u2 centerY = TILE_TO_CENTER_PIXEL(y);
				if (IsInRange(pixelX, pixelY, centerX, centerY, range)) {
					*targetX = centerX;
					*targetY = centerY;
					*targetIndex = index;
					*targetSide = buildingSide;
					return true;
				}
			}
		}
		x += gTileSearchOffsetsX[direction];
		y += gTileSearchOffsetsY[direction];
		remaining--;
		if (remaining == 0) {
			legLength += gTileSearchLegGrowth[direction];
			remaining = legLength;
			direction = (direction + 1) & kTileSearchDirectionMask;
		}
	}
	return false;
}

#define OCCUPIES_TILE(unit, x, y) \
	(((x) == (unit)->blockFromX && (y) == (unit)->blockFromY) \
		|| (((unit)->flags & UFLAGS_BLOCKTOMARKED) != 0 && (x) == (unit)->blockToX && (y) == (unit)->blockToY))

// 0x004A5200
bf IsUnitOnTile(TUnit *unit, u1 tileX, u1 tileY)
{
	if (OCCUPIES_TILE(unit, tileX, tileY)) {
		u1 behavior = gUnitTemplateAttributes[unit->type].behavior;
		if (IS_GROUND_BEHAVIOR(behavior) && (unit->flags & (UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) == 0)
			return true;
	}
	return false;
}

// 0x004A5270
TUnit *GetUnitOnTile(u4 pixelX, u4 pixelY, u1 *sideOut, u2 *indexOut, bf excludeStealth)
{
	u1 tileX = pixelX / kMapTilePixels;
	u1 tileY = pixelY / kMapTilePixels;
	tileX = min(tileX, kMapTileCoordinateClampMax);
	tileY = min(tileY, kMapTileCoordinateClampMax);

	u4 flags = gGameMap.map[gCellRows[tileY] + tileX].flags;
	u4 side = flags & kMapCellSideMask;
	TObject *unitObject = GetSide(side)->unitHead;
	*sideOut = side;
	*indexOut = kNoPoolIndex;

	if ((flags & CFLAGS_DEPLOYOCCUPIEDMASK) != 0) {
		if ((flags & CFLAGS_HASUNIT) != 0) {
			while (unitObject != NULL) {
				TUnit *unit = &unitObject->unit;
				if (OCCUPIES_TILE(unit, tileX, tileY)
						&& !gUnitTemplateAttributes[unit->type].isInfantry) {
					u1 behavior = gUnitTemplateAttributes[unit->type].behavior;
					if (IS_GROUND_BEHAVIOR(behavior) && (unit->flags & (UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) == 0) {
						/// #BUG The first eligible non-infantry record ends the search even when stealth exclusion rejects it.
						if (excludeStealth && (unit->flags & UFLAGS_STEALTH) != 0)
							return NULL;
						*indexOut = unitObject->index;
						return unit;
					}
				}
				unitObject = unitObject->next;
			}
		} else if ((flags & CFLAGS_INFANTRYSLOTS) != 0) {
			u4 bestDistance = 2048;
			while (unitObject != NULL) {
				TUnit *unit = &unitObject->unit;
				if (gUnitTemplateAttributes[unit->type].isInfantry
						&& (!excludeStealth || (unit->flags & UFLAGS_STEALTH) == 0)
						&& OCCUPIES_TILE(unit, tileX, tileY)
						&& (unit->flags & (UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) == 0) {
					u4 distance = abs(unit->x / kPositionOnePixel - pixelX)
							+ abs(unit->y / kPositionOnePixel - pixelY);
					if (distance < bestDistance) {
						bestDistance = distance;
						*indexOut = unitObject->index;
					}
				}
				unitObject = unitObject->next;
			}
			if (*indexOut == kNoPoolIndex)
				return NULL;
			return GetUnit(side, *indexOut);
		}
	}
	*sideOut = kNoSideIndex;
	return NULL;
}

// 0x004A54A0
TUnit *GetNextUnitOnTile(u1 tileX, u1 tileY, u1 side, u2 *objIndex)
{
	TSide *owner;
	TObject *unitObject;

	owner = GetSide(side);
	if (*objIndex == kNoPoolIndex) {
		unitObject = owner->unitHead;
	} else {
		unitObject = &owner->objectArray[*objIndex];
		unitObject = unitObject->next;
	}
	for (; unitObject != NULL; unitObject = unitObject->next) {
		TUnit *unit = &unitObject->unit;
		if (((tileX == unit->blockToX && tileY == unit->blockToY) ||
				(tileX == unit->blockFromX && tileY == unit->blockFromY)) &&
				gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorSandworm && (unit->flags & (UFLAGS_REMOVEDFROMOCCUPANCY | UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) == 0) {
			*objIndex = unitObject->index;
			if (*objIndex == kNoPoolIndex) {
				DebugFatal("GetNextUnitOnTile", "Invalid objIndex for unit on %d,%d", tileX, tileY);
			}
			return unit;
		}
	}
	return NULL;
}

// 0x004A5570
bf IsBuildingTile(TBuilding *building, u1 tileX, u1 tileY)
{
	s4 fromX = building->minTileX;
	s4 fromY = building->minTileY;
	if (tileX < fromX || tileY < fromY || tileX > building->maxTileX || tileY > building->maxTileY)
		return false;

	u4 mask = gBuildingTemplateAttributes[building->type].occupancyMask;
	u4 bit = 1;

	for (s4 y = 0; y < kBuildingFootprintSide; y++) {
		for (s4 x = 0; x < kBuildingFootprintSide; x++) {
			if ((mask & bit) != 0) {
				u1 candidateY = fromY + y;
				u1 candidateX = fromX + x;
				if (tileX == candidateX && tileY == candidateY)
					return true;
			}
			bit <<= 1;
		}
	}
	return false;
}

// 0x004A5640
bf GetBuildingOnTile(u1 tileX, u1 tileY, TBuilding **buildingOut, u1 *sideOut, u2 *indexOut)
{
	u4 flags = gGameMap.map[gCellRows[tileY] + tileX].flags;
	if ((flags & CFLAGS_HASBUILDING) != 0) {
		u4 side = flags & kMapCellSideMask;
		for (TObject *buildingObject = GetSide(side)->buildingHead; buildingObject != NULL; buildingObject = buildingObject->next) {
			TBuilding *building = &buildingObject->building;
			if (gBuildingTemplateAttributes[building->type].behavior != eBuildingBehaviorConcrete && IsBuildingTile(building, tileX, tileY)) {
				*sideOut = side;
				*indexOut = buildingObject->index;
				*buildingOut = building;
				return true;
			}
		}
	}
	return false;
}

// 0x004A56F0
bf GetBuildingOnTile(u1 tileX, u1 tileY, u1 *sideOut, u2 *indexOut)
{
	TBuilding *building;
	return GetBuildingOnTile(tileX, tileY, &building, sideOut, indexOut);
}

// 0x004A5720
TBuilding *GetBuildingOnTile(u1 tileX, u1 tileY)
{
	TBuilding *building;
	u1 side;
	u2 index;
	if (GetBuildingOnTile(tileX, tileY, &building, &side, &index))
		return building;
	return NULL;
}

// 0x004A5750
void ClearSideSelection(u1 side)
{
	TSide *owner = GetSide(side);
	TObject *object;
	TUnit *unit;
	for (object = owner->unitHead; object != NULL; object = object->next) {
		unit = &object->unit;
		unit->selectedGroup = false;
	}
	TBuilding *building;
	for (object = owner->buildingHead; object != NULL; object = object->next) {
		building = &object->building;
		building->selected = false;
	}
}

// 0x004A5790
void ClearAllSelections()
{
	for (u1 side = 0; side < gSidesToProcess; side++)
		ClearSideSelection(side);
}

// 0x004A57C0
bf AreAnyUnitsSelected()
{
	TUnit *unit;
	for (TObject *unitObject = GetSide(gSideId)->unitHead; unitObject != NULL; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (unit->selectedGroup)
			return true;
	}
	return false;
}

// 0x004A57F0
bf IsUnitWithBehaviorSelected(u1 behavior)
{
	TUnit *unit;
	for (TObject *unitObject = GetSide(gSideId)->unitHead; unitObject != NULL; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (unit->selectedGroup && gUnitTemplateAttributes[unit->type].behavior == behavior)
			return true;
	}
	return false;
}

// 0x004A5830
bf AreAnyBuildingsSelected()
{
	TBuilding *building;
	for (TObject *buildingObject = GetSide(gSideId)->buildingHead; buildingObject != NULL; buildingObject = buildingObject->next) {
		building = &buildingObject->building;
		if (building->selected)
			return true;
	}
	return false;
}

// 0x004A5860
TBuilding *GetSelectedBuildingWithBarrelArt()
{
	for (TObject *buildingObject = GetSide(gSideId)->buildingHead; buildingObject != NULL; buildingObject = buildingObject->next) {
		if (buildingObject->building.selected) {
			if (gBuildingTemplateAttributes[buildingObject->building.type].barrelArtIndex != -1)
				return &buildingObject->building;
		}
	}
	return NULL;
}

// 0x004A58B0
bf AreAnySelectedUnitsArmed()
{
	TUnit *unit;
	for (TObject *unitObject = GetSide(gSideId)->unitHead; unitObject != NULL; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (unit->selectedGroup && gUnitTemplateAttributes[unit->type].primaryWeapon != kNoWeapon)
			return true;
	}
	return false;
}

// 0x004A58F0
bf AreOtherSelectedUnitsArmed(TUnit *excludedUnit)
{
	TUnit *unit;
	for (TObject *unitObject = GetSide(gSideId)->unitHead; unitObject != NULL; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (unit->selectedGroup && unit != excludedUnit && gUnitTemplateAttributes[unit->type].primaryWeapon != kNoWeapon) {
			return true;
		}
	}
	return false;
}

// 0x004A5940
bf AreAnySelectedUnitsNonInfantry()
{
	TUnit *unit;
	for (TObject *unitObject = GetSide(gSideId)->unitHead; unitObject != NULL; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (unit->selectedGroup && !gUnitTemplateAttributes[unit->type].isInfantry)
			return true;
	}
	return false;
}

// 0x004A5980
bf AreAnySelectedUnitsInfantry()
{
	TUnit *unit;
	for (TObject *unitObject = GetSide(gSideId)->unitHead; unitObject != NULL; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (unit->selectedGroup && gUnitTemplateAttributes[unit->type].isInfantry)
			return true;
	}
	return false;
}

// 0x004A59C0
bf AreAllSelectedUnitsOfBehavior(u1 behavior)
{
	bf anySelected = false;
	TUnit *unit;
	for (TObject *unitObject = GetSide(gSideId)->unitHead; unitObject != NULL; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (unit->selectedGroup) {
			if (gUnitTemplateAttributes[unit->type].behavior != behavior)
				return false;
			anySelected = true;
		}
	}
	return anySelected;
}

// 0x004A5A10
bf CanAnySelectedUnitCrush()
{
	TUnit *unit;
	for (TObject *unitObject = GetSide(gSideId)->unitHead; unitObject != NULL; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (unit->selectedGroup && gUnitTemplateAttributes[unit->type].canCrush)
			return true;
	}
	return false;
}

#define CAN_BE_SELECTED(unit) (((unit)->state != esMovingSimple || (unit)->movementSteps) && (unit)->state != esDestroyed)

// 0x004A5A50
void SelectUnit(u1 side, u2 index, bf toggle)
{
	TUnit *unit = GetUnit(side, index);
	if (unit != NULL && (unit->flags & (UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) == 0 && CAN_BE_SELECTED(unit)) {
		if (!toggle) {
			ClearAllSelections();
			unit->selectedGroup = true;
		} else {
			unit->selectedGroup = !unit->selectedGroup;
		}
	}
}

// 0x004A5AB0
void SelectBuilding(u1 side, u2 index)
{
	ClearAllSelections();
	TBuilding *building = GetBuilding(side, index);
	if (building != NULL && building->state != eBuildingStateDestroyed && (building->flags & BFLAGS_BUILDUPMASK) == 0)
		building->selected = true;
}

// 0x004A5AE0
bf DragSelect(s4 x1, s4 y1, s4 x2, s4 y2)
{
	if (x1 > x2) {
		s4 swap = x1;
		x1 = x2;
		x2 = swap;
	}
	if (y1 > y2) {
		s4 swap = y1;
		y1 = y2;
		y2 = swap;
	}
	TSide *owner = GetSide(gSideId);
	bf found = false;
	TObject *unitObject;
	for (unitObject = owner->unitHead; unitObject != NULL && !found; unitObject = unitObject->next) {
		TUnit *unit = &unitObject->unit;
		if (CAN_BE_SELECTED(unit)) {
			s4 x = unit->x / kPositionOnePixel;
			s4 y = unit->y / kPositionOnePixel;
			if (x > x1 && x < x2 && y > y1 && y < y2)
				found = true;
		}
	}
	if (found) {
		/// #BUG The probe omits the flag mask: a flags-only hit clears all sides and returns true, possibly with no units selected.
		ClearAllSelections();
		for (unitObject = owner->unitHead; unitObject != NULL; unitObject = unitObject->next) {
			TUnit *unit = &unitObject->unit;
			if (CAN_BE_SELECTED(unit)) {
				s4 x = unit->x / kPositionOnePixel;
				s4 y = unit->y / kPositionOnePixel;
				if (x > x1 && x < x2 && y > y1 && y < y2 && (unit->flags & (UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) == 0)
					unit->selectedGroup = true;
			}
		}
	}
	return found;
}

// 0x004A5C00
bf CenterViewportOnCurrentUnit(u1 side, s4 *viewportX, s4 *viewportY)
{
	s4 x = 0;
	s4 y = 0;
	u4 count = 0;
	for (TObject *unitObject = GetSide(side)->unitHead; unitObject != NULL; unitObject = unitObject->next) {
		if (unitObject->unit.selectedGroup) {
			x += unitObject->unit.x / kPositionOnePixel;
			y += unitObject->unit.y / kPositionOnePixel;
			count++;
		}
	}
	if (count != 0) {
		x = x / count - gViewportWidth / 2;
		y = y / count - gViewportHeight / 2;
		x = max(x, 0);
		y = max(y, 0);
		*viewportX = min(x, gGameMap.width * kMapTilePixels - gViewportWidth);
		*viewportY = min(y, gGameMap.height * kMapTilePixels - gViewportHeight);
		return true;
	}
	return false;
}

// 0x004A5CD0
bf CenterViewportOnCurrentBuilding(u1 side, s4 *viewportX, s4 *viewportY)
{
	s4 x = 0;
	s4 y = 0;
	u4 count = 0;
	for (TObject *buildingObject = GetSide(side)->buildingHead; buildingObject != NULL; buildingObject = buildingObject->next) {
		if (buildingObject->building.selected) {
			x += buildingObject->building.x / kPositionOnePixel + gBuildingTemplateAttributes[buildingObject->building.type].artWidth / 2;
			y += buildingObject->building.y / kPositionOnePixel - gBuildingTemplateAttributes[buildingObject->building.type].artHeight / 2;
			count++;
		}
	}
	if (count != 0) {
		x = x / count - gViewportWidth / 2;
		y = y / count - gViewportHeight / 2;
		x = max(x, 0);
		y = max(y, 0);
		*viewportX = min(x, gGameMap.width * kMapTilePixels - gViewportWidth);
		*viewportY = min(y, gGameMap.height * kMapTilePixels - gViewportHeight);
		return true;
	}
	return false;
}

// 0x004A5DE0
void SelectNextUnit()
{
	TSide *owner = GetSide(gSideId);
	TObject *unitObject = owner->unitHead;
	TUnit *unit;
	if (unitObject == NULL)
		return;
	while (unitObject != NULL) {
		unit = &unitObject->unit;
		if (unit->selectedGroup && unit->state != esMovingSimple && unit->state != esDestroyed && (unit->flags & (UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) == 0)
			break;
		unitObject = unitObject->next;
	}
	ClearAllSelections();
	if (unitObject != NULL) {
		for (unitObject = unitObject->next; unitObject != NULL; unitObject = unitObject->next) {
			unit = &unitObject->unit;
			if (unit->state != esMovingSimple && unit->state != esDestroyed && (unit->flags & (UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) == 0) {
				unit->selectedGroup = true;
				return;
			}
		}
	}
	for (unitObject = owner->unitHead; unitObject != NULL; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (unit->state != esMovingSimple && unit->state != esDestroyed && (unit->flags & (UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) == 0) {
			unit->selectedGroup = true;
			return;
		}
	}
}

// 0x004A5E80
u2 GetRefineryIndex(u1 side)
{
	u2 bestIndex = kNoPoolIndex;
	bf found = false;
	u1 bestCount = 0xFF;
	TSide *owner = GetSide(side);
	TObject *object;
	TBuilding *refinery;
	for (object = owner->buildingHead; object != NULL; object = object->next) {
		if (gBuildingTemplateAttributes[object->building.type].behavior == eBuildingBehaviorRefinery) {
			object->building.assignedHarvesterCount = 0;
			found = true;
		}
	}
	if (!found) {
		return bestIndex;
	}
	for (object = owner->unitHead; object != NULL; object = object->next) {
		if (gUnitTemplateAttributes[object->unit.type].behavior == eUnitBehaviorHarvester) {
			refinery = GetBuilding(side, object->unit.refineryIndex);
			if (refinery != NULL && gBuildingTemplateAttributes[refinery->type].behavior == eBuildingBehaviorRefinery) {
				refinery->assignedHarvesterCount++;
			}
		}
	}
	for (object = owner->buildingHead; object != NULL; object = object->next) {
		if (gBuildingTemplateAttributes[object->building.type].behavior == eBuildingBehaviorRefinery &&
				object->building.assignedHarvesterCount < bestCount) {
			bestCount = object->building.assignedHarvesterCount;
			bestIndex = object->index;
		}
	}
	return bestIndex;
}

// 0x004A5F80
TObject *FindNearestBuildingOfBehavior(u1 tileX, u1 tileY, u1 side, u1 behavior,
		u1 *exitX, u1 *exitY)
{
	TObject *best = NULL;
	u2 bestDistance = 0x4000;
	TBuilding *building;
	u2 distance;
	for (TObject *buildingObject = GetSide(side)->buildingHead; buildingObject != NULL; buildingObject = buildingObject->next) {
		building = &buildingObject->building;
		if (gBuildingTemplateAttributes[building->type].behavior == behavior) {
			distance = abs(building->maxTileX - tileX) + abs(building->maxTileY - tileY);
			if (distance < bestDistance) {
				best = buildingObject;
				*exitX = building->minTileX;
				*exitY = building->minTileY;
				bestDistance = distance;
				*exitX += gBuildingTemplateAttributes[building->type].entryOrBarrelOffsetX;
				*exitY += gBuildingTemplateAttributes[building->type].entryOrBarrelOffsetY;
			}
		}
	}
	return best;
}

// 0x004A6070
u1 GetBuildingGroupOfBehavior(u1 behavior, u1 house)
{
	for (u1 type = 0; type < kMaxAllowableBuildingTypes; type++) {
		if (gBuildingTemplateAttributes[type].behavior == behavior && (gBuildingTemplateAttributes[type].houseMask & (1 << house)) != 0) {
			return gBuildingTemplateAttributes[type].logicalGroup;
		}
	}
	return kNoBuildingTemplateGroup;
}

// 0x004A60E0
bf FindWalkableAndDriveableTile(u1 *tileX, u1 *tileY, u1 radius)
{
	s4 x = *tileX;
	s4 y = *tileY;
	u1 direction = 0;
	u1 legLength = 1;
	u1 remaining = 1;
	/// #BUG The BYTE leg overflows: a radius >= 127 may never exhaust.
	while (legLength < radius * 2 + 2) {
		x += gTileSearchOffsetsX[direction];
		y += gTileSearchOffsetsY[direction];
		if (x >= 0 && y >= 0 && x < gGameMap.width - 1 && y < gGameMap.height - 1
				&& (gGameMap.map[x + gCellRows[y]].flags & (CFLAGS_DRIVEABLE | CFLAGS_WALKABLE | CFLAGS_DEPLOYOCCUPIEDMASK))
						== (CFLAGS_DRIVEABLE | CFLAGS_WALKABLE)) {
			*tileX = x;
			*tileY = y;
			return true;
		}
		remaining--;
		if (remaining == 0) {
			legLength += gTileSearchLegGrowth[direction];
			remaining = legLength;
			direction = (direction + 1) & kTileSearchDirectionMask;
		}
	}
	return false;
}
