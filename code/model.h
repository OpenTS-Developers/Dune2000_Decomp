/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_MODEL_H
#define DUNE_MODEL_H

#include "always.h"

struct TModelOrderData;

extern ch gProcessOrderBuffer[112];

void ModelUnitPick(u1 side, u2 type);
void ModelUnitCancel(u1 side, u2 type);
u2 ModelAddUnit(u1 side, u1 unitType, u1 spawnX, u1 spawnY, u1 targetX, u1 targetY, s1 offsetX, s1 offsetY);
void ModelBuildBuildingPick(u1 side, u2 buildingType);
void ModelBuildBuildingCancel(u1 side, u2 buildingType);
void AddConcrete(u1 side, u1 type, u1 x, u1 y, bf unused, u4 placementMask);
u2 ModelAddBuilding(u1 side, u1 type, u1 x, u1 y, bf instant, bf suppressExtras, bf suppressConyardAnimation);
u2 ModelAddBullet(u1 side, u1 type, u4 delay, u2 sourceIndex, u2 sourceX, u2 sourceY, u2 targetX, u2 targetY, u2 targetIndex, s1 targetSide);
/// #BUG With all ten slots busy the timer write lands beyond the array and clears gColorDarkRed16.
void AddOverlayExplosion(s4 x, s4 y);
u2 ModelAddExplosion(u1 side, u1 explosionType, u2 x, u2 y, s4 height, u4 flags, u1 drawDelay, s4 velocityX, s4 velocityY);
void ModelBuildingSell(u1 side, u2 index);
void ModelBuildingRepair(u1 side, u2 index);
void ModelStarportPick(u1 side, u2 type);
void ModelStarportUnpick(u1 side, u2 type);
void ModelStarportPurchase(u1 side);
void ModelStarportCancel(u1 side);
void ModelUpgradePick(u1 side, s4 buildingGroupType);
void ModelUpgradeCancel(u1 side, s4 buildingType);
void ModelScatter(u1 side, u2 index);
void ModelStopUnit(u1 side, u2 index);
void ModelStopBuilding(u1 side, u2 index);
bf CanPlace(u1 type, u1 x, u1 y);
void ProcessOrder(TModelOrderData *order);
void ModelUpdates(void);
void GenerateUnitMoveOrder(u1 side, u1 x, u1 y);
void GenerateUnitDockOrder(u1 side, u2 buildingIndex);
void GenerateUnitRepairOrder(u1 side, u2 buildingIndex);
void GenerateUnitRepairDefaultOrder(u1 side, u2 unitIndex);
void GenerateUnitAttackUnitOrder(u1 side, u1 targetSide, u2 targetIndex);
void GenerateUnitAttackBuildingOrder(u1 side, u1 targetSide, u2 targetIndex);
void GenerateUnitAttackTileOrder(u1 side, u2 x, u2 y);
void GenerateUnitGuardOrder(u1 side);
void GenerateUnitScatterOrder(u1 side);
void GenerateUnitRetreatOrder(u1 side, u1 x, u1 y);
void GenerateAllianceOrder(u1 side);
void GenerateStopOrders(u1 side);
void GenerateBuildingAttackUnitOrder(u1 side, u1 targetSide, u2 targetIndex);
void GenerateBuildingAttackBuildingOrder(u1 side, u1 targetSide, u2 targetIndex);
void GenerateSetPrimaryOrder(u1 side);
void GenerateBuildBuildingPickOrder(u1 side, u1 type);
void GenerateBuildBuildingCancelOrder(u1 side, u1 type);
void GenerateBuildPlaceBuildingOrder(u1 side, u1 buildingType, u1 x, u1 y);
void GenerateBuildUnitPickOrder(u1 side, u1 type);
void GenerateBuildUnitCancelOrder(u1 side, u1 type);
void GenerateBuildingRepairOrder(u1 side, u2 index);
void GenerateBuildingSellOrder(u1 side, u2 index);
void GenerateStarportPickOrder(u1 side, u1 unitType);
void GenerateStarportUnpickOrder(u1 side, u1 unitType);
void GenerateStarportPurchaseOrder(u1 side);
void GenerateStarportCancelOrder(u1 side);
void GenerateUpgradePickOrder(u1 side, u1 type);
void GenerateUpgradeCancelOrder(u1 side, u1 buildingType);
void GenerateUnitDeployOrder(u1 side, u2 unitIndex);
void GenerateSuperWeaponOrder(u1 side, u1 behavior, u1 targetTileX, u1 targetTileY);

#endif
