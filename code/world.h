/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_WORLD_H
#define DUNE_WORLD_H

#include "always.h"
#include "side.h"

struct TBuilding;
struct TObject;
struct TUnit;

extern TSide gSideArray[kMaxSides];
extern u1 gSideHouseIDs[kMaxSides];
extern u1 gSidesToProcess;
extern u1 gDiplomacy[kMaxSides][kMaxSides];
extern ch gScorePlayerNames[][60];
extern s4 gScorePlayerTotals[];
extern s1 gTileSearchOffsetsX[4];
extern s1 gTileSearchOffsetsY[4];
extern s1 gTileSearchLegGrowth[4];

LAYOUT_CHECK(SideIntWidthCheck, sizeof(s4) == 4);
LAYOUT_CHECK(SidePointerWidthCheck, sizeof(void *) == 4);

u1 CreateSide();
TSide *GetSide(u1 side);
#ifdef PSX
void ClearSideActiveFlags(void);
#endif
/// #BUG GetUnit and GetBuilding can read the object kind outside the pool before checking the index.
TUnit *GetUnit(u1 side, u2 objIndex);
TBuilding *GetBuilding(u1 side, u2 objIndex);
bf IsNearBuildingTile(u4 pixelX, u4 pixelY, TBuilding *building, s4 *tileX, s4 *tileY);
bf FindEnemyUnitInRange(s4 pixelX, s4 pixelY, u4 side, u4 rangeOverride, s4 *targetX, s4 *targetY, u1 *targetSide, u2 *targetIndex, s1 primaryWeapon, s1 secondaryWeapon, bf includeStealth, bf searchAirborne, bf searchMovingSandworms);
bf FindEnemyBuildingInRange(s4 pixelX, s4 pixelY, u4 side, s4 *targetX, s4 *targetY, u1 *targetSide, u2 *targetIndex, s1 primaryWeapon, s1 secondaryWeapon, bf turretOnly);
bf IsUnitOnTile(TUnit *unit, u1 tileX, u1 tileY);
TUnit *GetUnitOnTile(u4 pixelX, u4 pixelY, u1 *sideOut, u2 *indexOut, bf excludeStealth);
TUnit *GetNextUnitOnTile(u1 tileX, u1 tileY, u1 side, u2 *objIndex);
bf IsBuildingTile(TBuilding *building, u1 tileX, u1 tileY);
bf GetBuildingOnTile(u1 tileX, u1 tileY, TBuilding **buildingOut, u1 *sideOut, u2 *indexOut);
bf GetBuildingOnTile(u1 tileX, u1 tileY, u1 *sideOut, u2 *indexOut);
TBuilding *GetBuildingOnTile(u1 tileX, u1 tileY);
void ClearSideSelection(u1 side);
void ClearAllSelections();
bf AreAnyUnitsSelected();
bf IsUnitWithBehaviorSelected(u1 behavior);
bf AreAnyBuildingsSelected();
TBuilding *GetSelectedBuildingWithBarrelArt();
bf AreAnySelectedUnitsArmed();
bf AreOtherSelectedUnitsArmed(TUnit *excludedUnit);
bf AreAnySelectedUnitsNonInfantry();
bf AreAnySelectedUnitsInfantry();
bf AreAllSelectedUnitsOfBehavior(u1 behavior);
bf CanAnySelectedUnitCrush();
void SelectUnit(u1 side, u2 index, bf toggle);
void SelectBuilding(u1 side, u2 index);
bf DragSelect(s4 x1, s4 y1, s4 x2, s4 y2);
bf CenterViewportOnCurrentUnit(u1 side, s4 *viewportX, s4 *viewportY);
bf CenterViewportOnCurrentBuilding(u1 side, s4 *viewportX, s4 *viewportY);
void SelectNextUnit();
u2 GetRefineryIndex(u1 side);
TObject *FindNearestBuildingOfBehavior(u1 tileX, u1 tileY, u1 side, u1 behavior, u1 *exitX, u1 *exitY);
u1 GetBuildingGroupOfBehavior(u1 behavior, u1 house);
bf FindWalkableAndDriveableTile(u1 *tileX, u1 *tileY, u1 radius);

#endif
