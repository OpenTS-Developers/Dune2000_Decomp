/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#line 11 "C:\\MsDev\\Projects\\July2000\\code\\side.cpp"
#include "side.h"
#include "coordinates.h"
#include "error.h"
#include "sound.h"
#include "uimanager.h"
#include "map.h"
#include "mission.h"
#include "setup.h"
#include "main.h"
#include "model.h"
#include "world.h"
#include "winmain.h"
#include "ai.h"
#include "unit.h"
#include "image.h"
#include "order.h"
#include "uiobject.h"
#include "display.h"
#include "memory.h"

#include <stdlib.h>
#include <string.h>

#define kPowerRatioBias 200
#define kNoDemandPowerPercent 200

LAYOUT_CHECK(SideUnitAvailabilityFlagOffsetCheck, offsetof(TUnitTemplateAttributes, skirmishOrNetworkOnly) == 0xAA &&
	sizeof(((TUnitTemplateAttributes *)0)->skirmishOrNetworkOnly) == 1);

LAYOUT_CHECK(SideTransferWordViewCheck, offsetof(TUnit, damageSourceIndex) == 0x32 && sizeof(((TUnit *)0)->damageSourceIndex) == 2 &&
	offsetof(TUnit, blockFromAge) == 0x2C && sizeof(((TUnit *)0)->blockFromAge) == 1);
LAYOUT_CHECK(SideBuildingTransferTailCheck, offsetof(TBuilding, ownerSide) == 0x40 && offsetof(TBuilding, objectIndex) == 0x42 && sizeof(((TBuilding *)0)->objectIndex) == 2 &&
	offsetof(TBuilding, damageSourceSide) == 0x50 && offsetof(TBuilding, destructionCountdown) == 0x3B &&
	sizeof(((TBuilding *)0)->destructionCountdown) == 1 && offsetof(TBuildingTemplateAttributes, buildingArtIndex) == 0x14 &&
	sizeof(((TBuildingTemplateAttributes *)0)->buildingArtIndex) == 4);
LAYOUT_CHECK(SideDeliveryGateViewCheck, offsetof(TSideDelivery, dispatched) == 2 && sizeof(((TSideDelivery *)0)->dispatched) == 1 &&
	offsetof(TSideDelivery, x) == 0 && offsetof(TSideDelivery, y) == 1);

LAYOUT_CHECK(SideInitialCashLayoutCheck, offsetof(TSide, sideId) == 0x24252 && offsetof(TSide, cashReal) == 0x2425C &&
	offsetof(TMissionSettings, cash) == 8 && sizeof(((TMissionSettings *)0)->cash[0]) == 4);

// 0x0046B990
void TSide::Init(u1 side, u1 houseId)
{
	s4 i;
	s4 j;
	memset(&gSideArray[side], 0, sizeof(TSide));
	memset(&fBuildingBuildJob, 0, sizeof(fBuildingBuildJob));
	memset(&fUpgradeBuildJob, 0, sizeof(fUpgradeBuildJob));
	for (i = 0; i < MAX_BUILDABLE_UNITS; i++) {
		memset(&fUnitBuildJobs[i], 0, sizeof(fUnitBuildJobs[i]));
	}
	memset(fUnknown26890, 0, sizeof(fUnknown26890));
	active = true;
	fUnknown24251 = 0;
	sideId = side;
	fHouseID = houseId;

	TObject *previous = NULL;
	freeObjectHead = objectArray;
	TObject *slot = freeObjectHead;
	ClearBuildIcons();
	for (i = 0; i < kMaxUnitsPerSide - 1; i++) {
		slot->prev = previous;
		slot->next = slot + 1;
		previous = slot;
		slot++;
	}
	slot->next = NULL;
	slot->prev = previous;
	freeObjectTail = slot;
	for (i = 0; i < kMaxUnitsPerSide; i++) {
		objectArray[i].headLink = &freeObjectHead;
		objectArray[i].tailLink = &freeObjectTail;
		objectArray[i].index = i;
		memset(&objectArray[i], 0, offsetof(TObject, next));
	}
	unitTail = NULL;
	unitHead = NULL;
	buildingTail = NULL;
	buildingHead = NULL;
	bulletTail = NULL;
	bulletHead = NULL;
	explosionTail = NULL;
	explosionHead = NULL;
	auxiliaryObjectTail = NULL;
	auxiliaryObjectHead = NULL;
	fLastAddedUnit = NULL;
	fUnknown245BC = -1;
	primaryConyard = kNoPoolIndex;
	primaryHeavyFactory = kNoPoolIndex;
	primaryLightFactory = kNoPoolIndex;
	primaryHighTech = kNoPoolIndex;
	primaryAtHighTech = kNoPoolIndex;
	primaryBarracks = kNoPoolIndex;
	primaryWor = kNoPoolIndex;
	primaryStarport = kNoPoolIndex;
	fPrimaryAtreidesPalace = kNoPoolIndex;
	fPrimaryHarkonnenPalace = kNoPoolIndex;
	fPrimaryOrdosPalace = kNoPoolIndex;
	spiceCapacity = 0;
	spiceReal = 0;
	cashReal = 0;
	cashDrip = 0;
	spiceDrip = 0;
	fStarportPurchasePending = false;
	fStarportDeliveryPending = false;
	ClearRefund();
	for (i = 0; i < kMaxDeliveries; i++) {
		deliveries[i].status = eSideDeliveryInactive;
		for (j = 0; j < kMaxDeliverySize; j++) {
			deliveries[i].unitTypes[j] = kDeliveryUnitTerminator;
		}
	}
	if (deliveries[0].status != eSideDeliveryInactive) {
		DebugFatal("Side.CPP", "Delivery list improperly initialised");
	}
	fStarportPriceUpdateCountdown = 0;
	fStarportStockUpdateCountdown = 0;
	refund = 0;
	harvesterCount = 0;
	fCarryallCount = 0;
	powerProduced = 0;
	powerUsed = 0;
	powerPercent = 0;
	drawnPowerPercent = kDrawnPowerPercentUnset;
	harvested = 0;
	fUnitsBuilt = 0;
	fBuildingsBuilt = 0;
	for (i = 0; i < kMaxAllowableUnitTypes; i++) {
		fUnitsBuiltByType[i] = 0;
	}
	for (i = 0; i < kMaxAllowableBuildingTypes; i++) {
		fBuildingsBuiltByType[i] = 0;
	}
	unitsLost = 0;
	buildingsLost = 0;
	for (i = 0; i < kMaxAllowableUnitTypes; i++) {
		fUnitsLostByType[i] = 0;
	}
	for (i = 0; i < kMaxAllowableBuildingTypes; i++) {
		fBuildingsLostByType[i] = 0;
		buildableBuildings[i] = false;
	}
	unitsKilled = 0;
	buildingsDestroyed = 0;
	for (s4 lane = 0; lane < kMaxSides; lane++) {
		for (i = 0; i < kMaxAllowableUnitTypes; i++) {
			fUnitsKilledByTypeAndSide[i][lane] = 0;
		}
		for (i = 0; i < kMaxAllowableBuildingTypes; i++) {
			fBuildingsDestroyedByTypeAndSide[i][lane] = 0;
		}
	}
	buildingIconCount = 0;
	fPreviousBuildingIconCount = 0;
	unitIconCount = 0;
	fPreviousUnitIconCount = 0;
	fUpgradeBuildJob.itemType = -1;
	fBuildingBuildJob.itemType = -1;
	for (i = 0; i < MAX_BUILDABLE_UNITS; i++) {
		fUnitBuildJobs[i].itemType = -1;
	}
	for (i = 0; i < kPickupQueueSize; i++) {
		queue[i].status = eSidePickupQueueFree;
	}
	for (i = 0; i < kMaxAllowableBuildingTypes; i++) {
		buildingUpgradeLevels[i] = 0;
		buildingCounts[i] = 0;
	}
	for (i = 0; i < kMaxAllowableUnitTypes; i++) {
		currentUnits[i] = 0;
	}
	queueCount = 0;
	queueMinimumCount = 0;
	if (deliveries[0].status != eSideDeliveryInactive) {
		DebugFatal("Side.CPP", "Delivery list improperly initialised");
	}
	baseAreaMinY = 0;
	baseAreaMaxY = 0;
	baseAreaMinX = 0;
	baseAreaMaxX = 0;
}

// 0x0046BD20
void TSide::SetInitialCash()
{
	/// #BUG An invalid sideId reads starting cash outside the eight entries in the mission.
	cashReal = gMissionSettings.cash[sideId];
}

// 0x0046BD40
TObject *TSide::TakePoolSlot()
{
	TObject *slot = freeObjectTail;
	if (slot != NULL) {
		freeObjectTail = slot->prev;
		if (freeObjectTail != NULL) {
			freeObjectTail->next = NULL;
		}
	}
	return slot;
}

// 0x0046BD60
void TSide::AddThingToLists(TObject *slot, u4 kind)
{
	TObject **tail = slot->tailLink;
	TObject *previous = *tail;
	slot->next = NULL;
	slot->prev = previous;
	slot->recordKind = kind;
	if (*slot->tailLink == NULL) {
		*slot->tailLink = slot;
	} else {
		(*slot->tailLink)->next = slot;
	}
	*slot->tailLink = slot;
	if (*slot->headLink == NULL) {
		*slot->headLink = slot;
	}
}

// 0x0046BDB0
void TSide::RemoveThingFromLists(TObject *slot)
{
	slot->recordKind = eObjectKindFree;
	if (slot->prev != NULL) {
		slot->prev->next = slot->next;
	} else {
		*slot->headLink = slot->next;
	}
	if (slot->next != NULL) {
		slot->next->prev = slot->prev;
	} else {
		*slot->tailLink = slot->prev;
	}
	slot->recordKind = eObjectKindFree;
	if (freeObjectHead == NULL) {
		freeObjectHead = slot;
	}
	slot->next = NULL;
	slot->prev = freeObjectTail;
	if (freeObjectTail != NULL) {
		freeObjectTail->next = slot;
		freeObjectTail = slot;
	} else {
		freeObjectTail = slot;
		slot->next = NULL;
		freeObjectTail->prev = NULL;
	}
	memset(slot, 0, offsetof(TObject, next));
}

#ifdef PSX
// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x80044B80
s4 TSide::CountObjects(TObject *object)
{
	s4 count = 0;
	for (; object; object = object->next) count++;
	return count;
}
#endif

// 0x0046BE50
void TSide::RecalcBuildings()
{
	s4 j;
	u1 type;
	s4 left;
	s4 top;
	s4 right;
	s4 bottom;
	bf allowed;
	bf found;
	bf hasTechLevel9Building = false;
	u1 oldBuildingCount = buildingIconCount;
	u1 oldUnitCount = unitIconCount;
	u1 presentHouseMasks[kMaxAllowableBuildingTypes];
	u1 oldBuildingIcons[kMaxBuildIcons];
	u1 oldUnitIcons[kMaxBuildIcons];
	for (s4 i = 0; i < oldBuildingCount; i++) {
		oldBuildingIcons[i] = buildingIcons[i];
	}
	for (i = 0; i < oldUnitCount; i++) {
		oldUnitIcons[i] = unitIcons[i];
	}

	ClearBuildIcons();
	for (i = 0; i < ARRAY_SIZE(presentHouseMasks); i++) {
		presentHouseMasks[i] = 0;
	}
	s4 minX = gGameMap.width;
	s4 minY = gGameMap.height;
	s4 maxX = 0;
	s4 maxY = 0;
	TObject *buildingObject = buildingHead;
	if (buildingObject == NULL) {
		minY = 0;
		minX = 0;
	} else {
		TBuilding *building;
		for (; buildingObject != NULL; buildingObject = buildingObject->next) {
			building = &buildingObject->building;
			type = building->type;
			if (gBuildingTemplateAttributes[type].techLevels[0] == 9) {
				hasTechLevel9Building = true;
			}
			presentHouseMasks[gBuildingTemplateAttributes[type].logicalGroup] |= gBuildingTemplateAttributes[type].houseMask;
			left = POSITION_TO_TILE(building->x);
			top = POSITION_TO_TILE(building->y);
			right = left + gBuildingTemplateAttributes[type].artWidth / kMapTilePixels;
			bottom = top;
			top -= gBuildingTemplateAttributes[type].artHeight / kMapTilePixels;
			left -= 2;
			right += 2;
			top -= 2;
			bottom += 2;
			if (left < minX) minX = left;
			if (right > maxX) maxX = right;
			if (top < minY) minY = top;
			if (bottom > maxY) maxY = bottom;
		}
	}
	if (!hasTechLevel9Building) {
		for (i = 0; i < ARRAY_SIZE(buildableBuildings); i++) {
			buildableBuildings[i] = false;
		}
	}
	if (minX == 0 && minY == 0) {
		minX = gGameMap.width;
		minY = gGameMap.height;
		TUnit *unit;
		for (TObject *unitObject = unitHead; unitObject != NULL; unitObject = unitObject->next) {
			unit = &unitObject->unit;
			left = POSITION_TO_TILE(unit->x);
			top = POSITION_TO_TILE(unit->y);
			right = left + 1;
			bottom = top + 1;
			if (left < minX) minX = left;
			if (right > maxX) maxX = right;
			if (top < minY) minY = top;
			if (bottom > maxY) maxY = bottom;
		}
	}
	baseAreaMinY = max(minY, 0);
	baseAreaMaxY = min(maxY, gGameMap.height - 1);
	baseAreaMinX = max(minX, 0);
	baseAreaMaxX = min(maxX, gGameMap.width - 1);
	if (hasTechLevel9Building) {
		for (i = 0; i < gBuildingTypeNum; i++) {
			allowed = false;
			if (gBuildingTemplateAttributes[i].firstPrerequisite != -1 && (presentHouseMasks[gBuildingTemplateAttributes[i].firstPrerequisite] & gBuildingTemplateAttributes[i].firstHouseMask) != 0) allowed = true;
			if (gBuildingTemplateAttributes[i].techLevels[0] > gMissionSettings.tech[sideId]) allowed = false;
			/// #BUG With no first prerequisite the upgrade test reads before buildingUpgradeLevels.
			if (buildingUpgradeLevels[gBuildingTemplateAttributes[i].firstPrerequisite] < gBuildingTemplateAttributes[i].firstUpgradeLevel) allowed = false;
			if (gBuildingTemplateAttributes[i].secondPrerequisite != -1) {
				if ((presentHouseMasks[gBuildingTemplateAttributes[i].secondPrerequisite] & gBuildingTemplateAttributes[i].secondHouseMask) == 0) allowed = false;
				if (buildingUpgradeLevels[gBuildingTemplateAttributes[i].secondPrerequisite] < gBuildingTemplateAttributes[i].secondUpgradeLevel) allowed = false;
			}
			/// #BUG Flags already set are not cleared when a prerequisite later disappears.
			if (allowed) buildableBuildings[i] = true;
		}
	}
	for (i = 0; i < kMaxAllowableBuildingTypes; i++) {
		if (buildableBuildings[i]) {
			AddBuildingIcon(MyVersionOfBuilding(gBuildingTemplateAttributes[i].logicalGroup, true));
		}
	}
	for (i = 0; i < gUnitTypeNum; i++) {
		allowed = false;
		if (gUnitTemplateAttributes[i].firstPrerequisite != -1) {
			if ((presentHouseMasks[gUnitTemplateAttributes[i].firstPrerequisite] & gUnitTemplateAttributes[i].firstHouseMask) != 0) allowed = true;
			if (buildingUpgradeLevels[gUnitTemplateAttributes[i].firstPrerequisite] < gUnitTemplateAttributes[i].firstUpgradeLevel) allowed = false;
		}
		if (gUnitTemplateAttributes[i].secondPrerequisite != -1 && presentHouseMasks[gUnitTemplateAttributes[i].secondPrerequisite] == 0) allowed = false;
		if (gUnitTemplateAttributes[i].techLevel > gMissionSettings.tech[sideId]) allowed = false;
		if (gUnitTemplateAttributes[i].skirmishOrNetworkOnly != 0) {
			if (gIsNetworkGame == false && gGameType != GameTypeSkirmish) allowed = false;
			if (gUnitTemplateAttributes[i].behavior == eUnitBehaviorThumper && gNetWorms == eNetWormOff) allowed = false;
		}
		if (allowed) AddUnitIcon(MyVersionOfUnit(gUnitTemplateAttributes[i].logicalGroup, true));
	}
	for (i = 0; i < oldBuildingCount; i++) {
		found = false;
		for (j = 0; j < (s4)buildingIconCount; j++) {
			if (buildingIcons[j] == oldBuildingIcons[i]) found = true;
		}
		if (!found && fBuildingBuildJob.itemType >= 0 && oldBuildingIcons[i] == fBuildingBuildJob.itemType) {
			u4 cost = GetBuildingCost(fBuildingBuildJob.itemType, 0, sideId);
			AddCashDrip(cost * fBuildingBuildJob.progress / kBuildProgressComplete);
			fBuildingBuildJob.itemType = -1;
		}
	}
	for (i = 0; i < oldUnitCount; i++) {
		found = false;
		for (j = 0; j < (s4)unitIconCount; j++) {
			if (unitIcons[j] == oldUnitIcons[i]) found = true;
		}
		if (!found) {
			for (u4 k = 0; k < MAX_BUILDABLE_UNITS; k++) {
				if (fUnitBuildJobs[k].itemType >= 0 && oldUnitIcons[i] == fUnitBuildJobs[k].itemType) {
					u4 cost = GetUnitCost(fUnitBuildJobs[k].itemType, sideId);
					AddCashDrip(cost * fUnitBuildJobs[k].progress / kBuildProgressComplete);
					fUnitBuildJobs[k].itemType = -1;
				}
			}
		}
	}
	if (sideId == gSideId) {
		for (i = 0; i < oldUnitCount; i++) {
			if (oldUnitIcons[i] == gTemplateGroupIDs.deathHand) return;
		}
		for (i = 0; i < (s4)unitIconCount; i++) {
			if (unitIcons[i] == gTemplateGroupIDs.deathHand) {
				QueueHouseSound(HOUSE_SAMPLES("DEATHPREPPING"), eQueuedSoundAvoidDuplicates, 0, 0);
				return;
			}
		}
	}
}

// 0x0046C450
u1 TSide::MyVersionOfBuilding(u1 group, bf skipPresent)
{
	s4 candidate = -1;
	u4 i;
	if (group == kNoBuildingTemplateGroup) {
		return 0;
	}
	if (fHouseID == kInvalidHouseID) {
		DebugFatal("SIDE.CPP", "MyVersionOfBuilding: fHouseID has illegal value (%d)", kInvalidHouseID);
	}
	if (skipPresent != false) {
		for (i = 0; i < buildingIconCount; i++) {
			if (gBuildingTemplateAttributes[buildingIcons[i]].logicalGroup == group) {
				return kNoTemplateVariant;
			}
		}
	}
	for (i = 0; i < gBuildingTypeNum; i++) {
		if (gBuildingTemplateAttributes[i].logicalGroup == group) {
			if ((gBuildingTemplateAttributes[i].houseMask & (1 << fHouseID)) != 0) candidate = i;
			else if (candidate == -1) candidate = i;
		}
	}
	if (candidate == -1) {
		DebugFatal("SIDE.CPP", "MyVersionOfBuilding didn't find a building (side %d, %s)", sideId, gBuildingTemplateNames[group]);
	}
	return (u1)candidate;
}

// 0x0046C570
u1 TSide::MyVersionOfUnit(u1 group, bf skipPresent)
{
	s4 candidate = -1;
	u4 i;
	if (fHouseID == kInvalidHouseID) {
		/// #BUG The diagnostic is copied from MyVersionOfBuilding, including the constant argument.
		DebugFatal("SIDE.CPP", "MyVersionOfBuilding: fHouseID has illegal value (%d)", kInvalidHouseID);
	}
	if (skipPresent != false) {
		for (i = 0; i < unitIconCount; i++) {
			if (gUnitTemplateAttributes[unitIcons[i]].logicalGroup == group) {
				return kNoTemplateVariant;
			}
		}
	}
	for (i = 0; i < gUnitTypeNum; i++) {
		if (gUnitTemplateAttributes[i].logicalGroup == group) {
			if ((gUnitTemplateAttributes[i].houseMask & (1 << fHouseID)) != 0) candidate = i;
			else if (candidate == -1) candidate = i;
		}
	}
	if (candidate == -1) {
		DebugFatal("SIDE.CPP", "MyVersionOfUnit didn't find a unit");
	}
	return (u1)candidate;
}

// 0x0046C640
void TSide::ClearBuildIcons()
{
	unitIconCount = 0;
	buildingIconCount = 0;
	for (u4 i = 0; i < kMaxBuildIcons; i++) {
		buildingIcons[i] = kUnusedBuildIcon;
	}
	for (i = 0; i < kMaxBuildIcons; i++) {
		unitIcons[i] = kUnusedBuildIcon;
	}
}

// 0x0046C680
void TSide::AddBuildingIcon(u1 icon)
{
	if (icon != kNoTemplateVariant) {
		if (buildingIconCount >= kMaxBuildIcons) {
			DebugFatal("AddBuildingIcon", "Too many building icons");
		}
		buildingIcons[buildingIconCount] = icon;
		buildingIconCount++;
	}
}

// 0x0046C6D0
void TSide::AddUnitIcon(u1 icon)
{
	if (icon != kNoTemplateVariant) {
		if (unitIconCount >= kMaxBuildIcons) {
			DebugFatal("AddUnitIcon", "Too many unit icons");
		}
		unitIcons[unitIconCount] = icon;
		unitIconCount++;
	}
}

// 0x0046C720
bf TSide::SpendMoney(s4 cost, const ch *context)
{
	if (cost > GetRealMoney() + cashDrip + spiceDrip) {
		return false;
	}
	if (spiceReal + spiceDrip > cost) {
		spiceDrip -= cost;
	} else {
		cost -= spiceReal + spiceDrip;
		spiceDrip = -spiceReal;
		cashDrip -= cost;
	}
	return true;
}

// 0x0046C790
bf TSide::AddSpiceDrip(s4 amount)
{
	spiceDrip += amount;
	return true;
}

// 0x0046C7B0
void TSide::AddCashDrip(s4 amount)
{
	cashDrip += amount;
}

// 0x0046C7D0
void TSide::UpdateCashDrip()
{
	if (cashReal + cashDrip < 0) {
		DebugFatal("UpdateCashDrip", "Invalid cash amount real %d + drip %d", cashReal, cashDrip);
	}
	if (spiceReal + spiceDrip < 0) {
		DebugFatal("UpdateCashDrip", "Invalid spice amount real %d + drip %d", spiceReal, spiceDrip);
	}
	if (cashDrip < 0 && spiceDrip > 0) {
		s4 spice = spiceDrip;
		if (abs(cashDrip) >= spice) {
			cashDrip += spiceDrip;
			cashReal -= spiceDrip;
			spiceReal += spiceDrip;
			spiceDrip = 0;
		} else {
			spiceDrip += cashDrip;
			spiceReal -= cashDrip;
			cashReal += cashDrip;
			cashDrip = 0;
		}
	} else if (cashDrip > 0 && spiceDrip < 0) {
		s4 cash = cashDrip;
		if (cash >= abs(spiceDrip)) {
			cashDrip += spiceDrip;
			cashReal -= spiceDrip;
			spiceReal += spiceDrip;
			spiceDrip = 0;
		} else {
			spiceDrip += cashDrip;
			spiceReal -= cashDrip;
			cashReal += cashDrip;
			cashDrip = 0;
		}
	}
	s4 step = (abs(cashDrip) + abs(spiceDrip)) / 16;
	if (step < 10) {
		step = 10;
	}
	if (cashDrip != 0) {
		if (sideId == gSideId) {
			QueueSound(GetSampleID("S_MONEYTICK"), eQueuedSoundRequireEmptyQueue, 15, 0);
		}
		if (cashDrip > step) {
			cashReal += step;
			cashDrip -= step;
		} else if (abs(cashDrip) > step) {
			cashReal -= step;
			cashDrip += step;
		} else {
			cashReal += cashDrip;
			cashDrip = 0;
		}
	}
	if (spiceDrip != 0) {
		if (sideId == gSideId) {
			QueueSound(GetSampleID("S_MONEYTICK"), eQueuedSoundRequireEmptyQueue, 15, 0);
		}
		if (spiceDrip > step) {
			spiceReal += step;
			spiceDrip -= step;
		} else if (abs(spiceDrip) > step) {
			spiceReal -= step;
			spiceDrip += step;
		} else {
			spiceReal += spiceDrip;
			spiceDrip = 0;
		}
	}
}

// 0x0046CA00
void TSide::UpdatePower()
{
	TObject *buildingObject = buildingHead;
	powerProduced = 0;
	powerUsed = 0;
	powerPercent = 0;
	if (buildingObject != NULL) {
		TBuilding *building;
		for (; buildingObject != NULL; buildingObject = buildingObject->next) {
			building = &buildingObject->building;
			u1 type = building->type;
			if (gBuildingTemplateAttributes[type].powerDrain < 0) {
				powerProduced += abs(gBuildingTemplateAttributes[type].powerDrain) * (100 * building->health / gBuildingTemplateAttributes[type].hitPoints) / 100;
			} else {
				powerUsed += gBuildingTemplateAttributes[type].powerDrain;
			}
		}
		if (powerProduced != 0) {
			powerProduced += kPowerRatioBias;
			powerUsed += kPowerRatioBias;
		}
		if (powerUsed != 0) {
			powerPercent = 100 * powerProduced / powerUsed;
		} else {
			powerPercent = kNoDemandPowerPercent;
		}
	}
}

// 0x0046CB00
void TSide::ClearUnitSelection()
{
	for (TObject *unitObject = unitHead; unitObject != NULL; unitObject = unitObject->next) {
		unitObject->unit.selectedGroup = false;
	}
}

// 0x0046CB20
void TSide::ClearBuildingSelection()
{
	for (TObject *buildingObject = buildingHead; buildingObject != NULL; buildingObject = buildingObject->next) {
		buildingObject->building.selected = false;
	}
}

// 0x0046CB40
bf TSide::SelectUnitGroup(u1 group, bf clearOther)
{
	s4 found = 0;
	for (TObject *object = unitHead; object != NULL && !found; object = object->next) {
		if (object->unit.aiGroup == group && object->unit.state != esMovingSimple) {
			found++;
		}
	}
	if (found) {
		for (object = unitHead; object != NULL; object = object->next) {
			if (object->unit.aiGroup == group && object->unit.state != esMovingSimple) {
				if ((object->unit.flags & (UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) == 0) {
					object->unit.selectedGroup = true;
				}
			} else if (clearOther != false) {
				object->unit.selectedGroup = false;
			}
		}
		for (object = buildingHead; object != NULL; object = object->next) {
			object->building.selected = false;
		}
		return true;
	}
	return false;
}

// 0x0046CBD0
void TSide::GetUnitGroupViewport(u1 group, s4 *x, s4 *y)
{
	TObject *unitObject = unitHead;
	TUnit *unit;
	while (unitObject != NULL) {
		unit = &unitObject->unit;
		if (unit->aiGroup == group) {
			*x = unit->x / kPositionOnePixel;
			*y = unit->y / kPositionOnePixel;
			*x = max(*x - gViewportWidth / 2, 0);
			*y = max(*y - gViewportHeight / 2, 0);
			*x = min(*x, gGameMap.width * kMapTilePixels - (gViewportWidth + 1));
			*y = min(*y, gGameMap.height * kMapTilePixels - (gViewportHeight + 1));
			/// #BUG On small maps both this routine and GetBattleFieldPos can return a negative viewport origin.
			unitObject = NULL;
		} else {
			unitObject = unitObject->next;
		}
	}
}

// 0x0046CCA0
s1 TSide::GetFreeQueuePos(TUnit *unit)
{
	if (unit->state == esAwaitingPickup) {
		return 0;
	}
	if (fCarryallCount == 0) {
		return kNoQueuePosition;
	}
	for (u1 i = 0; i < queueCount; i++) {
		if (queue[i].status == eSidePickupQueueFree) {
			return i;
		}
	}
	return kNoQueuePosition;
}

// 0x0046CD00
bf TSide::AddToQueue(TUnit *unit, u2 index, u1 position, u1 attribute, s4 resumeState)
{
	if (resumeState == esAwaitingPickup) {
		DebugFatal("SIDE.CPP", "Unit being added to queue in AwaitingPickup state");
	}
	if (position >= kPickupQueueSize) {
		DebugFatal("Side.cpp", "AddToQueue: Pos = %d", position);
	}

	for (u4 i = 0; i < queueCount; i++) {
		if (queue[i].unitIndex == index && queue[i].status != eSidePickupQueueFree) {
			if (queue[i].status != eSidePickupQueueAwaitingCarrier) {
				return false;
			}
			queue[i].status = eSidePickupQueueFree;
		}
	}

	queue[position].status = eSidePickupQueueAwaitingCarrier;
	queue[position].resumeState = resumeState;
	queue[position].waitTicks = 0;
	queue[position].fromX = unit->blockFromX;
	queue[position].fromY = unit->blockFromY;
	queue[position].toX = unit->targetX;
	queue[position].toY = unit->targetY;
	queue[position].unitIndex = index;
	queue[position].unknown0004 = attribute;
	return true;
}

// 0x0046CE00
s1 TSide::FindPickupQueuePos(TUnit *carrier)
{
	for (u1 i = 0; i < queueCount; i++) {
		if (queue[i].status == eSidePickupQueueAwaitingCarrier && IsClosestPickupCarrier(carrier, i)) {
			return i;
		}
	}
	return kNoQueuePosition;
}

// 0x0046CE70
bf TSide::IsClosestPickupCarrier(TUnit *carrier, u1 position)
{
	u1 x = queue[position].fromX;
	u1 y = queue[position].fromY;
	u4 distance = GetSquaredTileDistanceFromUnit(carrier, x, y);
	bf eligible = true;
	TUnit *unit;
	for (TObject *unitObject = unitHead; unitObject != NULL; unitObject = unitObject->next) {
		unit = &unitObject->unit;
		if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorCarryall && unit->state == esWaiting &&
			(unit->flags & UFLAGS_TEMPORARYAIRCRAFT) == 0 && GetSquaredTileDistanceFromUnit(unit, x, y) < distance) {
			eligible = false;
		}
	}
	return eligible;
}

// 0x0046CF10
void TSide::GetBattleFieldPos(s4 *x, s4 *y, bf selectUnit)
{
	s4 pixelX;
	s4 pixelY;
	TObject *object = NULL;
	TObject *candidate = buildingHead;
	if (primaryConyard != kNoPoolIndex) {
		object = &objectArray[primaryConyard];
	} else {
		for (; candidate != NULL; candidate = candidate->next) {
			if (object != NULL) {
				if (gBuildingTemplateAttributes[candidate->building.type].logicalGroup < gBuildingTemplateAttributes[object->building.type].logicalGroup) {
					object = candidate;
				}
			} else {
				object = candidate;
			}
		}
	}
	if (object != NULL) {
		if (object->recordKind != eObjectKindBuilding) {
			DebugFatal("Oh dear", "That shouldn't have happened");
		}
		pixelX = object->building.x / kPositionOnePixel;
		pixelY = object->building.y / kPositionOnePixel;
		if (gBuildingElements[gBuildingTemplateAttributes[object->building.type].buildingArtIndex][0] != NULL) {
			pixelY -= gBuildingElements[gBuildingTemplateAttributes[object->building.type].buildingArtIndex][0]->yOffset / 2;
		} else {
			pixelY -= gBuildingDataImages[gBuildingTemplateAttributes[object->building.type].buildingArtIndex]->yOffset / 2;
		}
		pixelX = max(pixelX - gViewportWidth / 2, 0);
		pixelY = max(pixelY - gViewportHeight / 2, 0);
		pixelX = min(pixelX, gGameMap.width * kMapTilePixels - (gViewportWidth + 1));
		pixelY = min(pixelY, gGameMap.height * kMapTilePixels - (gViewportHeight + 1));
		*x = pixelX;
		*y = pixelY;
		return;
	}

	for (candidate = unitHead; candidate != NULL; candidate = candidate->next) {
		if (object != NULL) {
			if (gUnitTemplateAttributes[candidate->unit.type].behavior == eUnitBehaviorMCV) {
				object = candidate;
			}
		} else {
			object = candidate;
		}
	}
	if (object != NULL) {
		pixelX = object->unit.x / kPositionOnePixel;
		pixelY = object->unit.y / kPositionOnePixel;
		pixelX = max(pixelX - gViewportWidth / 2, 0);
		pixelY = max(pixelY - gViewportHeight / 2, 0);
		pixelX = min(pixelX, gGameMap.width * kMapTilePixels - (gViewportWidth + 1));
		pixelY = min(pixelY, gGameMap.height * kMapTilePixels - (gViewportHeight + 1));
		if (selectUnit != false && gUnitTemplateAttributes[object->unit.type].behavior == eUnitBehaviorMCV) {
			ClearSideSelection(gSideId);
			object->unit.selectedGroup = true;
		}
		*x = pixelX;
		*y = pixelY;
	} else {
		*x = gViewportX;
		*y = gViewportY;
	}
}

// 0x0046D180
void TSide::UpdateQueue()
{
	if (queueCount > queueMinimumCount && queue[queueCount - 1].status == eSidePickupQueueFree) {
		queueCount--;
	}

	for (u1 i = 0; i < queueCount; i++) {
		if (queue[i].status == eSidePickupQueueReleasePending) {
			queue[i].status = eSidePickupQueueFree;
		}
		/// #BUG A free queue slot with no unit index also stops the game.
		if (queue[i].unitIndex == kNoPoolIndex) {
			DebugFatal("Side.CPP", "Index out of range (1)");
		}
		if (queue[i].status != eSidePickupQueueFree) {
			if (objectArray[queue[i].unitIndex].unit.state == esDestroyed) {
				queue[i].status = eSidePickupQueueReleasePending;
				UnitAdjustState(&objectArray[queue[i].unitIndex].unit, queue[i].resumeState);
			} else if (objectArray[queue[i].unitIndex].unit.state != esAwaitingPickup && objectArray[queue[i].unitIndex].unit.state != esBeingCarried) {
				if (objectArray[queue[i].unitIndex].unit.state == esAwaitingPickup) {
					UnitAdjustState(&objectArray[queue[i].unitIndex].unit, queue[i].resumeState);
					if (objectArray[queue[i].unitIndex].unit.state == esAwaitingPickup) {
						UnitAdjustState(&objectArray[queue[i].unitIndex].unit, esWaiting);
					}
				}
				queue[i].status = eSidePickupQueueReleasePending;
			}
			if ((queue[i].status == eSidePickupQueueAwaitingCarrier || queue[i].status == eSidePickupQueueCarrierAssigned) && ++queue[i].waitTicks >= 80) {
				UnitAdjustState(&objectArray[queue[i].unitIndex].unit, queue[i].resumeState);
				queue[i].status = eSidePickupQueueReleasePending;
			}
		}
	}
}

// 0x0046D2E0
TUnit *TransferUnitToSide(u1 sourceSide, u1 destinationSide, u4 index, bf preserveState)
{
	TSide *source = GetSide(sourceSide);
	TSide *destination = GetSide(destinationSide);
	if (index >= kMaxUnitsPerSide) {
		DebugFatal("SIDE.CPP", "INDEX OUT OF RANGE (2)");
	}
	TObject *sourceObject = &source->objectArray[index];
	TUnit *unit = &sourceObject->unit;
	if ((unit->flags & UFLAGS_REMOVEDFROMOCCUPANCY) != 0) {
		return NULL;
	}
	if (gUnitTemplateAttributes[unit->type].isInfantry != 0) {
		gGameMap.map[unit->blockFromX + gCellRows[unit->blockFromY]].flags &= ~(CFLAGS_FIRSTINFANTRYSLOTMASK << unit->cellSlotFrom);
		if ((unit->flags & UFLAGS_BLOCKTOMARKED) != 0) {
			gGameMap.map[unit->blockToX + gCellRows[unit->blockToY]].flags &= ~(CFLAGS_FIRSTINFANTRYSLOTMASK << unit->cellSlotTo);
		}
		unit->flags |= UFLAGS_SKIPINFANTRYDRAW | UFLAGS_REMOVEDFROMOCCUPANCY;
		UnitAdjustState(unit, esDestroyed);
		return NULL;
	}

	gGameMap.map[unit->blockFromX + gCellRows[unit->blockFromY]].flags &= ~CFLAGS_HASUNIT;
	if ((gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags & CFLAGS_INFANTRYSLOTS) != 0) {
		gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags &= ~kMapCellSideMask;
		gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags |=
			(gGameMap.map[gCellRows[unit->blockFromY] + unit->blockFromX].flags >> kMapCellInfantrySideShift) & kMapCellSideMask;
	}
	if ((unit->flags & UFLAGS_BLOCKTOMARKED) != 0) {
		gGameMap.map[unit->blockToX + gCellRows[unit->blockToY]].flags &= ~CFLAGS_HASUNIT;
		if ((gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags & CFLAGS_INFANTRYSLOTS) != 0) {
			gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags &= ~kMapCellSideMask;
			gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags |=
				(gGameMap.map[gCellRows[unit->blockToY] + unit->blockToX].flags >> kMapCellInfantrySideShift) & kMapCellSideMask;
		}
	}
	u2 newIndex = ModelAddUnit(destinationSide, unit->type, unit->blockFromX, unit->blockFromY,
		unit->blockFromX, unit->blockFromY, 0, 0);
	if (newIndex == kNoPoolIndex) {
		return NULL;
	}
	TObject *object = &destination->objectArray[newIndex];
	TUnit *copy = &object->unit;
	memcpy(object, sourceObject, offsetof(TObject, next));
	copy->selectedGroup = false;
	copy->damageSourceSide = kNoSideIndex;
	copy->damageSourceIndex = kNoPoolIndex;
	copy->activityAge = 0xFF;
	copy->enemySide = kNoSideIndex;
	copy->enemyIndex = kNoPoolIndex;
	unit->flags |= UFLAGS_SKIPINFANTRYDRAW | UFLAGS_REMOVEDFROMOCCUPANCY;
	copy->oldState = esWaiting;
	copy->targetX = copy->blockToX;
	copy->targetY = copy->blockToY;
	copy->aiGroup = kNoAIGroup;
	if (preserveState == false) {
		UnitAdjustState(copy, esMoving);
	}
	if ((copy->flags & UFLAGS_BLOCKTOMARKED) != 0) {
		if (gUnitTemplateAttributes[copy->type].isInfantry != 0) {
			gGameMap.map[copy->blockToX + gCellRows[copy->blockToY]].flags &= ~kMapCellSideMask;
			gGameMap.map[copy->blockToX + gCellRows[copy->blockToY]].flags |=
				(CFLAGS_FIRSTINFANTRYSLOTMASK << copy->cellSlotTo) | destinationSide;
			gGameMap.map[gCellRows[copy->blockToY] + copy->blockToX].flags &= ~kMapCellInfantrySideMask;
			gGameMap.map[gCellRows[copy->blockToY] + copy->blockToX].flags |= destinationSide << kMapCellInfantrySideShift;
		} else {
			gGameMap.map[copy->blockToX + gCellRows[copy->blockToY]].flags &= ~kMapCellSideMask;
			gGameMap.map[copy->blockToX + gCellRows[copy->blockToY]].flags |= destinationSide | CFLAGS_HASUNIT;
		}
	}
	copy->flags |= UFLAGS_SUPPRESSATTACKWARNINGONCE;
	UnitAdjustState(unit, esDestroyed);
	return &object->unit;
}

// 0x0046D6D0
bf TransferBuildingToSide(u1 sourceSide, u1 destinationSide, u4 index)
{
	TSide *source = GetSide(sourceSide);
	TSide *destination = GetSide(destinationSide);
	if (index >= kMaxUnitsPerSide) {
		DebugFatal("SIDE.CPP", "Index out of range (3) ");
	}
	TObject *sourceObject = &source->objectArray[index];
	TBuilding *building = &sourceObject->building;
	if ((building->flags & (BFLAGS_SELLANIMATED | BFLAGS_SELLIMMEDIATE)) != 0) {
		return false;
	}

	RemoveBuildingAndSkirt(building->type, POSITION_TO_TILE(building->x),
		(building->y / kPositionOnePixel - gBuildingTemplateAttributes[building->type].artHeight) / kMapTilePixels, sourceSide);

	u4 newIndex = ModelAddBuilding(destinationSide, building->type, POSITION_TO_TILE(building->x),
		(building->y / kPositionOnePixel - gBuildingTemplateAttributes[building->type].artHeight) / kMapTilePixels, false, true, true);
	if (newIndex == kNoPoolIndex) {
		return false;
	}
	TObject *object = &destination->objectArray[newIndex];
	TBuilding *copy = &object->building;
	memcpy(object, sourceObject, offsetof(TObject, next));
	copy->ownerSide = destinationSide;
	copy->objectIndex = newIndex;
	copy->damageSourceSide = kNoSideIndex;
	copy->damageSourceIndex = kNoPoolIndex;
	if (copy->selected == true) {
		ClearAllSelections();
		copy->selected = true;
	}
	DoCash();

	if (gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorRefinery || gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorSilo) {
		u4 share = source->spiceReal * 2000 / source->spiceCapacity;
		destination->AddSpiceDrip(share);
		source->SpendMoney(share, NULL);
	}

	sourceObject->building.destructionCountdown = 1;
	SetBuildingState(building, eBuildingStateDestroyed);
	building->flags |= BFLAGS_SUPPRESSDESTRUCTIONEFFECTS | BFLAGS_SKIPSORTEDDRAW;
	if ((copy->flags & BFLAGS_PRIMARY) != 0) {
		copy->flags &= ~BFLAGS_ANIMATIONLOOPING;
		copy->flags &= ~BFLAGS_PRIMARY;
	}
	copy->flags &= ~BFLAGS_REPAIRENABLED;
	copy->flags &= ~BFLAGS_SELLBLOCKED;
	copy->flags |= BFLAGS_AISELLPENDING;

	TUnit *unit;
	for (object = source->unitHead; object != NULL; object = object->next) {
		unit = &object->unit;
		if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorHarvester && unit->state == esHarvesterUnloading &&
				unit->refineryIndex == index) {
			GetSide(sourceSide)->unitsLost++;
			GetSide(sourceSide)->fUnitsLostByType[unit->type]++;
			TUnit *moved = TransferUnitToSide(sourceSide, destinationSide, object->index, true);
			if (moved != NULL) {
				moved->refineryIndex = newIndex;
			}
		}
	}
	SetBuildingState(copy, eBuildingStateIdle);
	return true;
}

// 0x0046D9A0
void TSide::RemovePrimaryBuilding(u1 type, u2 index)
{
	if (index >= kMaxUnitsPerSide) {
		DebugFatal("Side.CPP", "Index out of range (4)");
	}
	if (primaryConyard == index) {
		primaryConyard = FindOtherGroupBuilding(gBuildingTemplateAttributes[type].logicalGroup, sideId, index);
		if (primaryConyard != kNoPoolIndex) {
			objectArray[primaryConyard].building.flags |= BFLAGS_PRIMARY;
		}
	}
	if (primaryLightFactory == index) {
		primaryLightFactory = FindOtherGroupBuilding(gBuildingTemplateAttributes[type].logicalGroup, sideId, index);
		if (primaryLightFactory != kNoPoolIndex) {
			objectArray[primaryLightFactory].building.flags |= BFLAGS_PRIMARY;
		}
	}
	if (primaryHeavyFactory == index) {
		primaryHeavyFactory = FindOtherGroupBuilding(gBuildingTemplateAttributes[type].logicalGroup, sideId, index);
		if (primaryHeavyFactory != kNoPoolIndex) {
			objectArray[primaryHeavyFactory].building.flags |= BFLAGS_PRIMARY;
		}
	}
	if (primaryHighTech == index) {
		primaryHighTech = FindOtherGroupBuilding(gBuildingTemplateAttributes[type].logicalGroup, sideId, index);
		if (primaryHighTech != kNoPoolIndex) {
			objectArray[primaryHighTech].building.flags |= BFLAGS_PRIMARY;
		}
	}
	if (primaryAtHighTech == index) {
		primaryAtHighTech = FindOtherGroupBuilding(gBuildingTemplateAttributes[type].logicalGroup, sideId, index);
		if (primaryAtHighTech != kNoPoolIndex) {
			objectArray[primaryAtHighTech].building.flags |= BFLAGS_PRIMARY;
		}
	}
	if (primaryBarracks == index) {
		primaryBarracks = FindOtherGroupBuilding(gBuildingTemplateAttributes[type].logicalGroup, sideId, index);
		if (primaryBarracks != kNoPoolIndex) {
			objectArray[primaryBarracks].building.flags |= BFLAGS_PRIMARY;
		}
	}
	if (primaryWor == index) {
		primaryWor = FindOtherGroupBuilding(gBuildingTemplateAttributes[type].logicalGroup, sideId, index);
		if (primaryWor != kNoPoolIndex) {
			objectArray[primaryWor].building.flags |= BFLAGS_PRIMARY;
		}
	}
	if (primaryStarport == index) {
		primaryStarport = FindOtherGroupBuilding(gBuildingTemplateAttributes[type].logicalGroup, sideId, index);
		if (primaryStarport != kNoPoolIndex) {
			objectArray[primaryStarport].building.flags |= BFLAGS_PRIMARY;
		} else {
			fStarportDeliveryPending = false;
			ApplyRefund();
			for (u1 i = 0; i < kMaxDeliveries; i++) {
				if (deliveries[i].type == eSideDeliveryFrigate) {
					deliveries[i].status = eSideDeliveryInactive;
				}
			}
		}
	}
	if (fPrimaryAtreidesPalace == index) {
		fPrimaryAtreidesPalace = FindOtherGroupBuilding(gBuildingTemplateAttributes[type].logicalGroup, sideId, index);
		if (fPrimaryAtreidesPalace != kNoPoolIndex) {
			objectArray[fPrimaryAtreidesPalace].building.flags |= BFLAGS_PRIMARY;
		}
	}
	if (fPrimaryHarkonnenPalace == index) {
		fPrimaryHarkonnenPalace = FindOtherGroupBuilding(gBuildingTemplateAttributes[type].logicalGroup, sideId, index);
		if (fPrimaryHarkonnenPalace != kNoPoolIndex) {
			objectArray[fPrimaryHarkonnenPalace].building.flags |= BFLAGS_PRIMARY;
		}
	}
	if (fPrimaryOrdosPalace == index) {
		fPrimaryOrdosPalace = FindOtherGroupBuilding(gBuildingTemplateAttributes[type].logicalGroup, sideId, index);
		if (fPrimaryOrdosPalace != kNoPoolIndex) {
			objectArray[fPrimaryOrdosPalace].building.flags |= BFLAGS_PRIMARY;
		}
	}
}

// 0x0046DDC0
void TSide::UpdateStarport()
{
	if (fStarportPriceUpdateCountdown == 0) {
		s4 type;
		for (u4 i = 0; i < kMaxAllowableUnitTypes; i++) {
			if (pendingUnitCounts[i] != 0) {
				return;
			}
		}
		for (i = 0; i < kStarportSlotCount; i++) {
			type = starportTypes[i];
			u4 cost = GetUnitCost(type, sideId);
			u4 variation = (cost * gMissionVariables.starportCostVariationPercent) / 100;
			/// #BUG Empty slots use unit type -1. Zero price variation makes the random price calculation divide by zero.
#line 2186 "C:\\MsDev\\Projects\\July2000\\code\\side.cpp"
			starportPrices[type] = cost - variation + Random(__FILE__, __LINE__) % variation;
#line 1151 "C:\\MsDev\\Projects\\July2000\\code\\side.cpp"
		}
		fStarportPriceUpdateCountdown = gMissionVariables.starportUpdateDelay / 8;
	} else {
		fStarportPriceUpdateCountdown--;
	}
	if (fStarportStockUpdateCountdown == 0) {
		s4 type;
		for (u4 i = 0; i < kStarportSlotCount; i++) {
			type = starportTypes[i];
			/// #BUG Empty slots index stockCounts at -1. The mask gives only eight possible rolls for a stock increase.
#line 2211 "C:\\MsDev\\Projects\\July2000\\code\\side.cpp"
			if (stockCounts[type] < 5 && (Random(__FILE__, __LINE__) & 0x64) <=
#line 1164 "C:\\MsDev\\Projects\\July2000\\code\\side.cpp"
					gMissionVariables.starportStockIncreaseProb) {
				stockCounts[type]++;
			}
		}
		fStarportStockUpdateCountdown = gMissionVariables.starportStockIncreaseDelay / 8;
	} else {
		fStarportStockUpdateCountdown--;
	}
}

// 0x0046DEF0
void TSide::UpdateDeliveries()
{
	for (u4 i = 0; i < kMaxDeliveries; i++) {
		if (sideId == gSideId && deliveries[i].type == eSideDeliveryFrigate) {
			if (deliveries[i].status != eSideDeliveryPending) continue;
			if (deliveries[i].dispatched == false) {
				if (deliveries[i].tick > gGameTicks) {
					u4 remaining = deliveries[i].tick - gGameTicks;
					if (remaining < gMissionVariables.starportFrigateDelay / 4) {
						QueueHouseSound(HOUSE_SAMPLES("FRIGATEIN2"), eQueuedSoundAvoidDuplicates,
							gMissionVariables.starportFrigateDelay / 2, 0);
					} else if (remaining < gMissionVariables.starportFrigateDelay / 2) {
						QueueHouseSound(HOUSE_SAMPLES("FRIGATEIN3"), eQueuedSoundAvoidDuplicates,
							gMissionVariables.starportFrigateDelay / 2, 0);
					} else if (remaining < gMissionVariables.starportFrigateDelay * 3 / 4) {
						QueueHouseSound(HOUSE_SAMPLES("FRIGATEIN4"), eQueuedSoundAvoidDuplicates,
							gMissionVariables.starportFrigateDelay / 2, 0);
					} else {
						QueueHouseSound(HOUSE_SAMPLES("FRIGATEIN5"), eQueuedSoundAvoidDuplicates,
							gMissionVariables.starportFrigateDelay / 2, 0);
					}
				} else {
					QueueHouseSound(HOUSE_SAMPLES("FRIGATEIN1"), eQueuedSoundAvoidDuplicates,
						gMissionVariables.starportFrigateDelay / 2, 0);
				}
			}
		}
		if (deliveries[i].status == eSideDeliveryPending && deliveries[i].dispatched == false && deliveries[i].tick <= gGameTicks) {
			deliveries[i].dispatched = true;
			s2 x = deliveries[i].x;
			s2 y = deliveries[i].y;
			if (x < 0 || x >= gGameMap.width || y < 0 || y >= gGameMap.height) {
				DebugFatal("Side.cpp", "Delivery going off map");
			}
			if (deliveries[i].unitTypes[0] == kDeliveryUnitTerminator) {
				DebugFatal("Side.cpp", "Delivery has nothing to deliver!");
			}
			u1 facing = GetFacingRelativeToMap(&x, &y, 0);
			u2 index;
			TUnit *carrier;
			if (deliveries[i].type == eSideDeliveryCarryall) {
				index = ModelAddUnit(sideId, gTemplateGroupIDs.carryall, x, y, x, y, 0, 0);
				/// #BUG A failed carryall allocation postpones all later deliveries until another update.
				if (index == kNoPoolIndex) return;
				fCarryallCount--;
				carrier = &objectArray[index].unit;
				fUnitsBuilt--;
				fUnitsBuiltByType[carrier->type]--;
				carrier->targetX = deliveries[i].x;
				carrier->targetY = deliveries[i].y;
				carrier->x = x * kMapTilePixels * kPositionOnePixel;
				carrier->y = y * kMapTilePixels * kPositionOnePixel;
				carrier->facing = facing;
				carrier->barrelFacing = facing;
				if (sideId == gSideId && deliveries[i].deployAction != 4) {
					QueueHouseSound(HOUSE_SAMPLES("REINFORCE"), eQueuedSoundAvoidDuplicates, 0, 1);
				}
			} else if (deliveries[i].type == eSideDeliveryFrigate) {
				if (currentUnits[gTemplateGroupIDs.frigate] == 0) {
					if (primaryStarport == kNoPoolIndex) {
						ApplyRefund();
						return;
					}
					u2 starport = primaryStarport;
					x = POSITION_TO_TILE(objectArray[starport].building.x) + 1;
					y = POSITION_TO_TILE(objectArray[starport].building.y) - 2;
					facing = GetFacingRelativeToMap(&x, &y, 0);
					index = ModelAddUnit(sideId, gTemplateGroupIDs.frigate, x, y, x, y, 0, 0);
					if (index != kNoPoolIndex) {
						carrier = &objectArray[index].unit;
						fUnitsBuilt--;
						fUnitsBuiltByType[carrier->type]--;
						carrier->x = x * kMapTilePixels * kPositionOnePixel;
						carrier->y = y * kMapTilePixels * kPositionOnePixel;
						carrier->targetX = POSITION_TO_TILE(objectArray[starport].building.x) + 1;
						carrier->targetY = POSITION_TO_TILE(objectArray[starport].building.y) - 2;
						carrier->facing = facing;
						carrier->barrelFacing = facing;
						fStarportDeliveryPending = true;
					}
				} else {
					index = kNoPoolIndex;
					deliveries[i].dispatched = false;
				}
			} else {
				return;
			}
			if (index != kNoPoolIndex) {
				carrier->blockFromAge = i;
				carrier->flags |= UFLAGS_INVULNERABLE | UFLAGS_TEMPORARYAIRCRAFT | UFLAGS_PICKUPASSIGNED | UFLAGS_TRANSPORTATTACHED;
				u1 count = 0;
				bf terminated = false;
				for (u4 j = 0; j < kMaxDeliverySize; j++) {
					if (deliveries[i].unitTypes[j] != kDeliveryUnitTerminator && !terminated) {
						count++;
					} else {
						terminated = true;
					}
				}
				if (count == 1 && deliveries[i].type == eSideDeliveryCarryall) {
					carrier->flags |= UFLAGS_SINGLEUNITDELIVERY;
				}
				UnitAdjustState(carrier, esMoving);
			}
		}
	}
}

// 0x0046E3F0
bf TSide::FindBestBasePosition(u1 *x, u1 *y)
{
	TObject *object = buildingHead;
	if (object != NULL) {
		u4 index = primaryConyard;
		if (index == kNoPoolIndex) {
			index = object->index;
		}
		u1 anchorX = POSITION_TO_TILE(objectArray[index].building.x);
		u1 anchorY = POSITION_TO_TILE(objectArray[index].building.y);
		u4 count = 0;
		u4 sumX = 0, sumY = 0;
		u1 tileX, tileY;
		for (object = buildingHead; object != NULL; object = object->next) {
			tileX = POSITION_TO_TILE(object->building.x);
			tileY = POSITION_TO_TILE(object->building.y);
			if ((anchorX - tileX) * (anchorX - tileX) + (anchorY - tileY) * (anchorY - tileY) < 100) {
				sumX += tileX;
				sumY += tileY;
				count++;
			}
		}
		if (count == 0) {
			*x = anchorX;
			*y = anchorY;
			if (*x > gGameMap.width - 1) {
				*x = gGameMap.width - 1;
			}
			if (*y > gGameMap.height - 1) {
				*y = gGameMap.height - 1;
			}
			return true;
		}
		*x = sumX / count;
		*y = sumY / count;
		if (*x > gGameMap.width - 1) {
			*x = gGameMap.width - 1;
		}
		if (*y > gGameMap.height - 1) {
			*y = gGameMap.height - 1;
		}
		return true;
	}

	object = unitHead;
	while (object != NULL && (object->unit.flags & UFLAGS_AIRBORNE) != 0) {
		object = object->next;
	}
	if (object != NULL) {
		*x = POSITION_TO_TILE(object->unit.x);
		if (*x > gGameMap.width - 1) {
			*x = gGameMap.width - 1;
		}
		*y = POSITION_TO_TILE(object->unit.y);
		if (*y > gGameMap.height - 1) {
			*y = gGameMap.height - 1;
		}
	} else {
		*x = baseAreaMinX + (baseAreaMaxX - baseAreaMinX) / 2;
		*y = baseAreaMinY + (baseAreaMaxY - baseAreaMinY) / 2;
	}
	return false;
}

#ifdef PSX
// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x80047FFC
s4 TSide::CountUnitsTargeting(u2 index, u1 side)
{
	s4 count = 0;
	for (TObject *unitObject = unitHead; unitObject; unitObject = unitObject->next) {
		if (unitObject->unit.enemyIndex != kNoPoolIndex && unitObject->unit.enemyIndex == index && unitObject->unit.enemySide == side) count++;
	}
	return count;
}
#endif

// 0x0046E6B0
void TSide::BlowupAllSurrender()
{
	TObject *next;
	TObject *object = buildingHead;
	while (object != NULL) {
		next = object->next;
		if (object->building.state != eBuildingStateDestroyed) {
			DestroyBuilding(sideId, object->index, true);
		}
		object = next;
	}
	object = unitHead;
	TUnit *unit;
	while (object != NULL) {
		next = object->next;
		unit = &object->unit;
		if (unit->state != esDestroyed && gUnitTemplateAttributes[unit->type].behavior != eUnitBehaviorSandworm) {
			DestroyUnit(sideId, object->index);
		}
		object = next;
	}
	active = false;
}

// 0x0046E740
u2 FindOtherGroupBuilding(u1 group, u1 side, u2 index)
{
	for (TObject *buildingObject = GetSide(side)->buildingHead; buildingObject != NULL; buildingObject = buildingObject->next) {
		if (gBuildingTemplateAttributes[buildingObject->building.type].logicalGroup == group && buildingObject->index != index) {
			return buildingObject->index;
		}
	}
	return kNoPoolIndex;
}

// 0x0046E7A0
void TSide::ISideList()
{
	u1 usedGroups[kMaxAllowableBuildingTypes];
	u4 i;
	bf duplicate;
	u4 j;
	u4 count;
	u4 building;
	u4 upgrade;
	u4 type = 0;
	for (i = 0; i < sizeof(usedGroups); i++) {
		usedGroups[i] = 0;
	}
	for (count = 0; count < kStarportSlotCount; count++) {
		starportTypes[count] = -1;
	}
	count = 0;
	u4 houseId = fHouseID;
	while (type < gUnitTypeNum) {
		while (type < gUnitTypeNum && gUnitTemplateAttributes[type].starportable == 0) {
			type++;
		}
		if (type < gUnitTypeNum) {
			/// #BUG A ninth distinct group writes past starportTypes into upgradeTypes.
			if (count > kStarportSlotCount) {
				DebugFatal("ISideList", "Too many starportable units on side %d", houseId);
			}
			duplicate = false;
			if (count != 0) {
				for (j = 0; j < count; j++) {
					if (j >= kStarportSlotCount) {
						DebugFatal("DAMN!", "AN ERROR");
					}
					if (starportTypes[j] != -1) {
						if (starportTypes[j] < 0 || starportTypes[j] >= kMaxAllowableUnitTypes) {
							DebugFatal("Damn!", "Another error");
						}
						if (gUnitTemplateAttributes[starportTypes[j]].logicalGroup == gUnitTemplateAttributes[type].logicalGroup) {
							duplicate = true;
						}
					}
				}
			}
			if (!duplicate) {
				starportTypes[count] = MyVersionOfUnit(gUnitTemplateAttributes[type].logicalGroup, false);
				count++;
			}
			type++;
		}
	}

	upgrade = 0;
	for (building = 0; building < gBuildingTypeNum; building++) {
		if (upgrade >= kUpgradeSlotCount) {
			DebugFatal("ISideList", "Invalid data for upgrade");
		}
		if (gBuildingTemplateAttributes[building].techLevels[1] != kNoUpgradeTechLevel && usedGroups[gBuildingTemplateAttributes[building].logicalGroup] == 0) {
			upgradeTypes[upgrade] = MyVersionOfBuilding(gBuildingTemplateAttributes[building].logicalGroup, false);
			upgrade++;
			usedGroups[gBuildingTemplateAttributes[building].logicalGroup] = 1;
		}
	}
	for (; upgrade < kUpgradeSlotCount; upgrade++) {
		upgradeTypes[upgrade] = -1;
	}
	for (i = 0; i < kMaxAllowableUnitTypes; i++) {
		stockCounts[i] = 0;
		pendingUnitCounts[i] = 0;
		starportPrices[i] = 0;
	}
}

// 0x0046E9C0
void TSide::LetAITakeOver()
{
	if (gAIArray[sideId].fIsAI) {
		DebugFatal("SIDE.CPP", "LetAITakeOver - Side is already AI");
	}
	gAIArray[sideId].fIsAI = true;
	gAIArray[sideId].TakeOver();
	if (gGameType == GameTypeSerial || gGameType == GameTypeModem) {
		gAITakeoverInNetworkGame = true;
	}
}

// 0x0046EA50
void GenerateSurrenderOrder(bf aborted)
{
	TModelOrderData order;
	TSide *owner = GetSide(gSideId);
	if (owner != NULL) {
		if (aborted != false) {
			gHasLeftGame = 0;
			return;
		}
		order.type = eModelGameplayOrderSurrender;
		order.timing = gGameTicks;
		order.side = gSideId;
		order.indexCount = 0;
		order.packetType = eModelPacketOrder;
		SubmitModelOrder(&order);
		gHasLeftGame = 1;
	}
}

// 0x0046EAC0
bf TSide::ApplyRefund()
{
	if (refund == 0) {
		return false;
	}
	AddCashDrip(refund);
	ClearRefund();
	return true;
}

// 0x0046EAF0
void TSide::ClearRefund()
{
	refund = 0;
}

// 0x0046EB00
void TSide::ResetEnemy(u1 side)
{
	TUnit *unit;
	for (TObject *object = unitHead; object != NULL; object = object->next) {
		unit = &object->unit;
		if (unit->enemySide == side && unit->enemyIndex != kNoPoolIndex) {
			unit->enemySide = kNoSideIndex;
			unit->enemyIndex = kNoPoolIndex;
		}
	}
	TBuilding *building;
	for (object = buildingHead; object != NULL; object = object->next) {
		building = &object->building;
		if (building->enemySide == side && building->enemyIndex != kNoPoolIndex) {
			building->enemySide = kNoSideIndex;
			building->enemyIndex = kNoPoolIndex;
		}
	}
}
