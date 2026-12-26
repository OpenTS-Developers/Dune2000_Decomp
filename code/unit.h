/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_UNIT_H
#define DUNE_UNIT_H

#include "always.h"

enum eUnitBehavior {
	eUnitBehaviorOrdinary = 0,
	eUnitBehaviorHarvester = 1,
	eUnitBehaviorCarryall = 2,
	eUnitBehaviorEngineer = 3,
	eUnitBehaviorSaboteur = 4,
	eUnitBehaviorSandworm = 5,
	eUnitBehaviorMCV = 6,
	eUnitBehaviorDevastator = 7,
	eUnitBehaviorFrigate = 8,
	eUnitBehaviorOrnithopter = 9,
	eUnitBehaviorDeathHand = 10,
	eUnitBehaviorSardaukar = 11,
	eUnitBehaviorFremen = 12,
	eUnitBehaviorFremenNonStealth = 13,
	eUnitBehaviorThumper = 14,
	eUnitBehaviorBird = 15,
	eUnitBehaviorDeviator = 16
};

enum eUnitVoiceFamily {
	eUnitVoiceFamilyVehicle = 0,
	eUnitVoiceFamilyInfantry = 1,
	eUnitVoiceFamilySardaukar = 2,
	eUnitVoiceFamilyFremen = 3,
	eUnitVoiceFamilyEngineer = 4,
	eUnitVoiceFamilySaboteur = 5
};

enum eBuildingBehavior {
	eBuildingBehaviorOrdinary = 0,
	eBuildingBehaviorOutpost = 1,
	eBuildingBehaviorConstruction = 2,
	eBuildingBehaviorWindtrap = 3,
	eBuildingBehaviorRefinery = 4,
	eBuildingBehaviorSilo = 5,
	eBuildingBehaviorRepair = 6,
	eBuildingBehaviorLightFactory = 7,
	eBuildingBehaviorHeavyFactory = 8,
	eBuildingBehaviorHighTechFactory = 9,
	eBuildingBehaviorAtreidesHighTechFactory = 10,
	eBuildingBehaviorBarracks = 11,
	eBuildingBehaviorWOR = 12,
	eBuildingBehaviorStarPort = 13,
	eBuildingBehaviorWall = 14,
	eBuildingBehaviorConcrete = 15,
	eBuildingBehaviorTurret = 16,
	eBuildingBehaviorHarkonnenPalace = 17,
	eBuildingBehaviorOrdosPalace = 18,
	eBuildingBehaviorAtreidesPalace = 19
};

/// #TODO What property does the building attribute between selectable and has-skirt set with mask 0x00000100?
enum eBuildingTemplateFlag
{
	BTFLAGS_ANIMATIONLOOPING = 0x00000010,
	BTFLAGS_HASANIMATION = 0x00000040,
	BTFLAGS_UNKNOWN00000100 = 0x00000100,
	BTFLAGS_SELECTABLE = 0x00000200,
	BTFLAGS_CAPTURABLE = 0x00000400,
	BTFLAGS_SCENERY = 0x00004000,
	BTFLAGS_HASSKIRT = 0x00200000,
	BTFLAGS_FREMENBARRACKS = 0x00400000,
	BTFLAGS_ANIMATIONBRIGHTENED = 0x00800000
};

#define kBuildingFootprintSide 4
#define kAircraftHeightPixels 60
#define kBulletGravity 8192
#define kNoPoolIndex 0xFFFF

struct TUnit {
	u4 speed;
	u4 health;
	u4 flags;
	u2 enemyIndex;
	s4 state;
	s4 oldState;
	u1 type;
	bf selectedGroup;
	u1 turnCountdown;
	u1 barrelTurnCountdown;
	u1 firingCountdown;
	u1 colourFlashCountdown;
	u1 animationFrame;
	s4 infantryAnimation;
	u1 infantryAnimationBank;
	u1 stateDelay;
	union {
		u1 enemySide;
		u1 carriedUnitResumeState;
	};
	u1 smokeCountdown;
	u1 aiGroup;
	u1 behaviorData;
	u1 activityAge;
	u1 firingAge;
	u1 blockFromAge;
	u1 oldSide;
	u1 deliveryOrDeviationData;
	u1 destructionCountdown;
	u1 damageSourceSide;
	u1 concealmentCountdown;
	u2 damageSourceIndex;
	s4 x;
	s4 y;
	s4 height;
	s4 destinationPixelX;
	s4 destinationPixelY;
	u1 targetX;
	u1 targetY;
	u1 blockFromX;
	u1 blockFromY;
	u1 blockToX;
	u1 blockToY;
	u1 stepsMin;
	u1 movementSteps;
	u1 savedTargetX;
	u1 savedTargetY;
	u1 cellSlotTo;
	u1 cellSlotFrom;
	u1 facing;
	u1 barrelFacing;
	u1 targetBarrelFacing;
	u2 refineryIndex;
	u2 repairPadIndex;
	u1 routeX[12];
	u1 routeY[12];
	u1 routeCount;
	u1 routeMode;
	u2 routeLength;
	u2 routeDelay;
	bf routeBlocked;
};
LAYOUT_CHECK(UnitCarriedStateOverlapCheck, offsetof(TUnit, enemySide) == 0x26 && offsetof(TUnit, carriedUnitResumeState) == 0x26 &&
	sizeof(((TUnit *)0)->enemySide) == 1 && sizeof(((TUnit *)0)->carriedUnitResumeState) == 1 && sizeof(TUnit) == 0x7C);
LAYOUT_CHECK(UnitFiringCountdownLayoutCheck, offsetof(TUnit, firingCountdown) == 0x1C &&
	sizeof(((TUnit *)0)->firingCountdown) == 1 && sizeof(TUnit) == 0x7C);
LAYOUT_CHECK(UnitPayloadStrideCheck, sizeof(TUnit) == 0x7C);
LAYOUT_CHECK(UnitScalarWidthsCheck, sizeof(u2) == 2 && sizeof(u4) == 4 && sizeof(s4) == 4 && sizeof(TUnit *) == 4);
#define UNIT_OFFSET_CHECK(field, offset) LAYOUT_CHECK(UnitOffset_##field, offsetof(TUnit, field) == offset)
UNIT_OFFSET_CHECK(speed, 0x00);
UNIT_OFFSET_CHECK(health, 0x04);
UNIT_OFFSET_CHECK(turnCountdown, 0x1A);
UNIT_OFFSET_CHECK(barrelTurnCountdown, 0x1B);
UNIT_OFFSET_CHECK(infantryAnimation, 0x20);
UNIT_OFFSET_CHECK(infantryAnimationBank, 0x24);
UNIT_OFFSET_CHECK(stateDelay, 0x25);
UNIT_OFFSET_CHECK(activityAge, 0x2A);
UNIT_OFFSET_CHECK(facing, 0x54);
UNIT_OFFSET_CHECK(barrelFacing, 0x55);
UNIT_OFFSET_CHECK(targetBarrelFacing, 0x56);
UNIT_OFFSET_CHECK(firingCountdown, 0x1C);
UNIT_OFFSET_CHECK(colourFlashCountdown, 0x1D);
UNIT_OFFSET_CHECK(flags, 0x08);
UNIT_OFFSET_CHECK(enemyIndex, 0x0C);
UNIT_OFFSET_CHECK(state, 0x10);
UNIT_OFFSET_CHECK(oldState, 0x14);
UNIT_OFFSET_CHECK(type, 0x18);
UNIT_OFFSET_CHECK(selectedGroup, 0x19);
UNIT_OFFSET_CHECK(animationFrame, 0x1E);
UNIT_OFFSET_CHECK(enemySide, 0x26);
UNIT_OFFSET_CHECK(smokeCountdown, 0x27);
UNIT_OFFSET_CHECK(aiGroup, 0x28);
UNIT_OFFSET_CHECK(behaviorData, 0x29);
UNIT_OFFSET_CHECK(firingAge, 0x2B);
UNIT_OFFSET_CHECK(blockFromAge, 0x2C);
UNIT_OFFSET_CHECK(oldSide, 0x2D);
UNIT_OFFSET_CHECK(deliveryOrDeviationData, 0x2E);
UNIT_OFFSET_CHECK(destructionCountdown, 0x2F);
UNIT_OFFSET_CHECK(damageSourceSide, 0x30);
UNIT_OFFSET_CHECK(concealmentCountdown, 0x31);
UNIT_OFFSET_CHECK(damageSourceIndex, 0x32);
UNIT_OFFSET_CHECK(height, 0x3C);
UNIT_OFFSET_CHECK(destinationPixelX, 0x40);
UNIT_OFFSET_CHECK(destinationPixelY, 0x44);
UNIT_OFFSET_CHECK(stepsMin, 0x4E);
UNIT_OFFSET_CHECK(savedTargetX, 0x50);
UNIT_OFFSET_CHECK(savedTargetY, 0x51);
UNIT_OFFSET_CHECK(refineryIndex, 0x58);
LAYOUT_CHECK(UnitByteRoleWidthsCheck, sizeof(((TUnit *)0)->firingAge) == 1 && sizeof(((TUnit *)0)->blockFromAge) == 1 &&
	sizeof(((TUnit *)0)->savedTargetX) == 1 && sizeof(((TUnit *)0)->savedTargetY) == 1 && sizeof(((TUnit *)0)->oldSide) == 1);
LAYOUT_CHECK(UnitPoolIndexWidthsCheck, sizeof(((TUnit *)0)->enemyIndex) == 2 && sizeof(((TUnit *)0)->refineryIndex) == 2 &&
	sizeof(((TUnit *)0)->repairPadIndex) == 2);
LAYOUT_CHECK(UnitFlatFieldWidthsCheck, sizeof(((TUnit *)0)->smokeCountdown) == 1 && sizeof(((TUnit *)0)->aiGroup) == 1 &&
	sizeof(((TUnit *)0)->behaviorData) == 1 && sizeof(((TUnit *)0)->firingAge) == 1 && sizeof(((TUnit *)0)->blockFromAge) == 1 &&
	sizeof(((TUnit *)0)->oldSide) == 1 && sizeof(((TUnit *)0)->deliveryOrDeviationData) == 1 && sizeof(((TUnit *)0)->destructionCountdown) == 1 &&
	sizeof(((TUnit *)0)->damageSourceSide) == 1 && sizeof(((TUnit *)0)->damageSourceIndex) == 2 && sizeof(((TUnit *)0)->height) == 4 &&
	sizeof(((TUnit *)0)->destinationPixelX) == 4 && sizeof(((TUnit *)0)->destinationPixelY) == 4 && sizeof(((TUnit *)0)->stepsMin) == 1 &&
	sizeof(((TUnit *)0)->movementSteps) == 1 && sizeof(((TUnit *)0)->facing) == 1 &&
	sizeof(((TUnit *)0)->barrelFacing) == 1 && sizeof(((TUnit *)0)->targetBarrelFacing) == 1 &&
	sizeof(((TUnit *)0)->refineryIndex) == 2);
UNIT_OFFSET_CHECK(x, 0x34);
UNIT_OFFSET_CHECK(y, 0x38);
UNIT_OFFSET_CHECK(targetX, 0x48);
UNIT_OFFSET_CHECK(targetY, 0x49);
UNIT_OFFSET_CHECK(routeX, 0x5C);
UNIT_OFFSET_CHECK(routeY, 0x68);
LAYOUT_CHECK(UnitRouteLaneLengthCheck, sizeof(((TUnit *)0)->routeX) == 12 && sizeof(((TUnit *)0)->routeY) == 12);
UNIT_OFFSET_CHECK(blockFromX, 0x4A);
UNIT_OFFSET_CHECK(blockFromY, 0x4B);
UNIT_OFFSET_CHECK(blockToX, 0x4C);
UNIT_OFFSET_CHECK(blockToY, 0x4D);
UNIT_OFFSET_CHECK(movementSteps, 0x4F);
UNIT_OFFSET_CHECK(cellSlotTo, 0x52);
UNIT_OFFSET_CHECK(cellSlotFrom, 0x53);
UNIT_OFFSET_CHECK(repairPadIndex, 0x5A);
UNIT_OFFSET_CHECK(routeCount, 0x74);
UNIT_OFFSET_CHECK(routeMode, 0x75);
UNIT_OFFSET_CHECK(routeLength, 0x76);
UNIT_OFFSET_CHECK(routeDelay, 0x78);
UNIT_OFFSET_CHECK(routeBlocked, 0x7A);
#undef UNIT_OFFSET_CHECK
LAYOUT_CHECK(UnitRefineryLayoutCheck, offsetof(TUnit, refineryIndex) == 0x58 && sizeof(((TUnit *)0)->refineryIndex) == 2 &&
	offsetof(TUnit, targetBarrelFacing) == 0x56 && sizeof(((TUnit *)0)->targetBarrelFacing) == 1);
LAYOUT_CHECK(UnitProjectileRecordOffsetsCheck, offsetof(TUnit, behaviorData) == 0x29 && offsetof(TUnit, height) == 0x3C &&
	sizeof(((TUnit *)0)->behaviorData) == 1 && sizeof(((TUnit *)0)->height) == 4);

struct TUnitTemplateAttributes {
	u1 houseMask;
	u1 logicalGroup;
	u1 armour;
	u1 turningSpeed;
	u4 hitPoints;
	u4 speed;
	s1 primaryWeapon;
	s1 secondaryWeapon;
	u1 rateOfFire;
	u1 barrelTurningSpeed;
	u1 shroudRadius;
	bf isInfantry;
	s4 unitArtIndex;
	s4 barrelArtIndex;
	u4 cost;
	u4 productionRate;
	u1 techLevel;
	bf starportable;
	bf hasBarrel;
	u1 firstUpgradeLevel;
	s4 firstPrerequisite;
	u1 firstHouseMask;
	u1 behavior;
	u1 unknown002E; // Read from the template text file; never used.
	s1 impactExplosion;
	s4 secondPrerequisite;
	u1 unknown0034; // Read from the template text file; never used.
	bf canCrush;
	u1 healthBarSize;
	u1 muzzleRadius;
	u4 flags;
	u1 directionFrames[32];
	s4 reportingSounds[3][3];
	s4 confirmationSounds[3][3];
	u4 responsePriority;
	u1 firingExplosion;
	u1 vehicleType;
	bf skirmishOrNetworkOnly;
	u1 unknown00AB[0x55]; // Never set by the template reader or used.
};
LAYOUT_CHECK(UnitTemplateReviewedFieldsCheck,
	offsetof(TUnitTemplateAttributes, starportable) == 0x25 && sizeof(((TUnitTemplateAttributes *)0)->starportable) == 1
	&& offsetof(TUnitTemplateAttributes, canCrush) == 0x35 && sizeof(((TUnitTemplateAttributes *)0)->canCrush) == 1
	&& offsetof(TUnitTemplateAttributes, skirmishOrNetworkOnly) == 0xAA && sizeof(((TUnitTemplateAttributes *)0)->skirmishOrNetworkOnly) == 1
	&& offsetof(TUnitTemplateAttributes, unknown00AB) == 0xAB && sizeof(((TUnitTemplateAttributes *)0)->unknown00AB) == 0x55
	&& sizeof(TUnitTemplateAttributes) == 0x100);
LAYOUT_CHECK(UnitTemplateStrideCheck, sizeof(TUnitTemplateAttributes) == 0x100);
LAYOUT_CHECK(UnitTemplateOffsetsCheck, offsetof(TUnitTemplateAttributes, speed) == 0x08 && offsetof(TUnitTemplateAttributes, primaryWeapon) == 0x0C &&
	offsetof(TUnitTemplateAttributes, isInfantry) == 0x11 && offsetof(TUnitTemplateAttributes, cost) == 0x1C &&
	offsetof(TUnitTemplateAttributes, firstPrerequisite) == 0x28 && offsetof(TUnitTemplateAttributes, firstHouseMask) == 0x2C &&
	offsetof(TUnitTemplateAttributes, behavior) == 0x2D && offsetof(TUnitTemplateAttributes, canCrush) == 0x35 &&
	offsetof(TUnitTemplateAttributes, vehicleType) == 0xA9);
LAYOUT_CHECK(UnitTemplateNewOffsetsCheck, offsetof(TUnitTemplateAttributes, turningSpeed) == 0x03 && offsetof(TUnitTemplateAttributes, hitPoints) == 0x04 &&
	offsetof(TUnitTemplateAttributes, rateOfFire) == 0x0E && offsetof(TUnitTemplateAttributes, barrelTurningSpeed) == 0x0F &&
	offsetof(TUnitTemplateAttributes, flags) == 0x38);
LAYOUT_CHECK(UnitTemplateBarrelOffsetCheck, offsetof(TUnitTemplateAttributes, hasBarrel) == 0x26 &&
	sizeof(((TUnitTemplateAttributes *)0)->hasBarrel) == 1);
LAYOUT_CHECK(UnitTemplatePrerequisiteOffsetsCheck, offsetof(TUnitTemplateAttributes, houseMask) == 0x00 &&
	offsetof(TUnitTemplateAttributes, logicalGroup) == 0x01 &&
	offsetof(TUnitTemplateAttributes, techLevel) == 0x24 &&
	offsetof(TUnitTemplateAttributes, firstUpgradeLevel) == 0x27 &&
	offsetof(TUnitTemplateAttributes, firstPrerequisite) == 0x28 &&
	offsetof(TUnitTemplateAttributes, secondPrerequisite) == 0x30);
LAYOUT_CHECK(UnitTemplatePrerequisiteWidthsCheck, sizeof(((TUnitTemplateAttributes *)0)->houseMask) == 1 &&
	sizeof(((TUnitTemplateAttributes *)0)->logicalGroup) == 1 &&
	sizeof(((TUnitTemplateAttributes *)0)->techLevel) == 1 &&
	sizeof(((TUnitTemplateAttributes *)0)->firstUpgradeLevel) == 1 &&
	sizeof(((TUnitTemplateAttributes *)0)->firstPrerequisite) == 4 &&
	sizeof(((TUnitTemplateAttributes *)0)->secondPrerequisite) == 4);
LAYOUT_CHECK(UnitShroudRadiusAliasCheck, offsetof(TUnitTemplateAttributes, shroudRadius) == 0x10 &&
	sizeof(((TUnitTemplateAttributes *)0)->shroudRadius) == 1 && offsetof(TUnitTemplateAttributes, isInfantry) == 0x11);
LAYOUT_CHECK(UnitDrawingLayoutCheck, offsetof(TUnitTemplateAttributes, unitArtIndex) == 0x14 &&
	sizeof(((TUnitTemplateAttributes *)0)->unitArtIndex) == 4 && offsetof(TUnitTemplateAttributes, healthBarSize) == 0x36 &&
	offsetof(TUnitTemplateAttributes, directionFrames) == 0x3C && sizeof(((TUnitTemplateAttributes *)0)->directionFrames) == 32);
LAYOUT_CHECK(UnitResponseLayoutCheck, offsetof(TUnitTemplateAttributes, reportingSounds) == 0x5C &&
	offsetof(TUnitTemplateAttributes, confirmationSounds) == 0x80 && offsetof(TUnitTemplateAttributes, responsePriority) == 0xA4 &&
	sizeof(((TUnitTemplateAttributes *)0)->reportingSounds) == 36 && sizeof(((TUnitTemplateAttributes *)0)->confirmationSounds) == 36 &&
	sizeof(((TUnitTemplateAttributes *)0)->responsePriority) == 4);

struct TCellSpotLocation {
	s4 x;
	s4 y;
};
LAYOUT_CHECK(CellSpotLocationLayoutCheck, sizeof(TCellSpotLocation) == 8 && offsetof(TCellSpotLocation, y) == 4);

#define kCellSpotCount 5

struct TBuilding {
	s4 x;
	s4 y;
	u1 unknown0008[0x0C]; // Never read or written.
	u1 targetX;
	u1 targetY;
	u1 minTileX;
	u1 minTileY;
	u1 maxTileX;
	u1 maxTileY;
	u1 unknown001A[6]; // Never read or written.
	u1 wallImage;
	u1 barrelFacing;
	u1 targetBarrelFacing;
	u4 health;
	u4 flags;
	u2 enemyIndex;
	s4 state;
	u1 type;
	bf selected;
	u1 barrelTurnCountdown;
	union {
		u1 firingCountdown;
		u1 assignedHarvesterCount;
	};
	u1 colourFlashCountdown;
	u1 artFrame;
	u1 unknown003A; // Set to 0 when the building is added; never read.
	u1 destructionCountdown;
	u1 enemySide;
	u1 smokeCountdown;
	u1 buildupFrame;
	u1 animationFrame;
	u1 ownerSide;
	u1 activityAge;
	u2 objectIndex;
	s4 buildupStartTick;
	u4 addedTick;
	u4 smokeMask;
	u1 damageSourceSide;
	u2 damageSourceIndex;
};
LAYOUT_CHECK(BuildingSharedCounterLayoutCheck, offsetof(TBuilding, firingCountdown) == 0x37 &&
	offsetof(TBuilding, assignedHarvesterCount) == 0x37 && sizeof(((TBuilding *)0)->firingCountdown) == 1 &&
	sizeof(((TBuilding *)0)->assignedHarvesterCount) == 1 && sizeof(TBuilding) == 0x54);
LAYOUT_CHECK(BuildingPayloadStrideCheck, sizeof(TBuilding) == 0x54);
#define BUILDING_OFFSET_CHECK(field, offset) LAYOUT_CHECK(BuildingOffset_##field, offsetof(TBuilding, field) == offset)
BUILDING_OFFSET_CHECK(targetX, 0x14);
BUILDING_OFFSET_CHECK(targetY, 0x15);
BUILDING_OFFSET_CHECK(x, 0x00);
BUILDING_OFFSET_CHECK(y, 0x04);
BUILDING_OFFSET_CHECK(minTileX, 0x16);
BUILDING_OFFSET_CHECK(minTileY, 0x17);
BUILDING_OFFSET_CHECK(maxTileX, 0x18);
BUILDING_OFFSET_CHECK(maxTileY, 0x19);
BUILDING_OFFSET_CHECK(barrelFacing, 0x21);
BUILDING_OFFSET_CHECK(barrelTurnCountdown, 0x36);
BUILDING_OFFSET_CHECK(health, 0x24);
BUILDING_OFFSET_CHECK(flags, 0x28);
BUILDING_OFFSET_CHECK(firingCountdown, 0x37);
LAYOUT_CHECK(BuildingFlagsWidthCheck, sizeof(((TBuilding *)0)->flags) == 4);
BUILDING_OFFSET_CHECK(enemyIndex, 0x2C);
BUILDING_OFFSET_CHECK(state, 0x30);
BUILDING_OFFSET_CHECK(colourFlashCountdown, 0x38);
BUILDING_OFFSET_CHECK(type, 0x34);
BUILDING_OFFSET_CHECK(enemySide, 0x3C);
#undef BUILDING_OFFSET_CHECK
LAYOUT_CHECK(BuildingDamageSourceLayoutCheck, offsetof(TBuilding, damageSourceSide) == 0x50 && sizeof(TBuilding) == 0x54 &&
	offsetof(TBuilding, damageSourceIndex) == 0x52 && sizeof(TBuilding) == 0x54 &&
	sizeof(((TBuilding *)0)->damageSourceSide) == 1 && sizeof(((TBuilding *)0)->damageSourceIndex) == 2);

struct TBuildingTemplateAttributes {
	u4 hitPoints;
	u1 houseMask;
	u1 armour;
	u1 barrelTurningSpeed;
	u1 rateOfFire;
	u4 shakeOnDeath;
	s1 primaryWeapon;
	s1 secondaryWeapon;
	u1 shroudRadius;
	bf weaponEnabled;
	u1 techLevels[4];
	s4 buildingArtIndex;
	s4 barrelArtIndex;
	u4 costs[4];
	u4 productionRates[4];
	s4 powerDrain;
	s4 firstPrerequisite;
	u1 firstHouseMask;
	u1 firstUpgradeLevel;
	s4 secondPrerequisite;
	u1 secondHouseMask;
	u1 secondUpgradeLevel;
	bf requiresPower;
	s1 deathExplosion;
	u4 skirtMask;
	u4 occupancyMask;
	u4 flags;
	u1 behavior;
	u1 aiSellPriority;
	u1 unknown005E; // Read from the template text file; never used.
	u1 healthBarSize;
	s1 entryOrBarrelOffsetX;
	s1 entryOrBarrelOffsetY;
	s1 exitOffsetX;
	s1 exitOffsetY;
	u1 directionFrames[32];
	u1 unknown0084; // Never set by the template reader or used.
	/// #BUG Used as a divisor without a zero check.
	u1 animationSpeed;
	u1 artHeight;
	u1 artWidth;
	u1 logicalGroup;
	u1 buildupFramesToShow;
	u1 buildupArt;
	u1 buildingAnimation;
	u1 firingExplosion;
	u1 unknown008D[0x7F]; // Never set by the template reader or used.
};
LAYOUT_CHECK(BuildingReviewedFieldsCheck,
	offsetof(TBuilding, minTileX) == 0x16 && offsetof(TBuilding, minTileY) == 0x17 && offsetof(TBuilding, maxTileX) == 0x18
	&& offsetof(TBuilding, maxTileY) == 0x19 && sizeof(((TBuilding *)0)->minTileX) == 1 && sizeof(((TBuilding *)0)->minTileY) == 1
	&& sizeof(((TBuilding *)0)->maxTileX) == 1 && sizeof(((TBuilding *)0)->maxTileY) == 1 && offsetof(TBuildingTemplateAttributes, barrelArtIndex) == 0x18
	&& sizeof(((TBuildingTemplateAttributes *)0)->barrelArtIndex) == 4 && offsetof(TBuildingTemplateAttributes, aiSellPriority) == 0x5D
	&& sizeof(((TBuildingTemplateAttributes *)0)->aiSellPriority) == 1 && offsetof(TBuildingTemplateAttributes, unknown005E) == 0x5E
	&& sizeof(((TBuildingTemplateAttributes *)0)->unknown005E) == 1 && sizeof(TBuildingTemplateAttributes) == 0x10C);
LAYOUT_CHECK(BuildingTemplateStrideCheck, sizeof(TBuildingTemplateAttributes) == 0x10C
	&& offsetof(TBuildingTemplateAttributes, healthBarSize) == 0x5F && sizeof(((TBuildingTemplateAttributes *)0)->healthBarSize) == 1);
LAYOUT_CHECK(BuildingTemplateOffsetsCheck, offsetof(TBuildingTemplateAttributes, hitPoints) == 0x00 && offsetof(TBuildingTemplateAttributes, powerDrain) == 0x3C &&
	offsetof(TBuildingTemplateAttributes, occupancyMask) == 0x54 && offsetof(TBuildingTemplateAttributes, behavior) == 0x5C);
LAYOUT_CHECK(BuildingTemplateTurningOffsetCheck, offsetof(TBuildingTemplateAttributes, barrelTurningSpeed) == 0x06);
#define BUILDING_TEMPLATE_OFFSET_CHECK(field, offset) \
	LAYOUT_CHECK(BuildingTemplateOffset_##field, offsetof(TBuildingTemplateAttributes, field) == offset)
	BUILDING_TEMPLATE_OFFSET_CHECK(houseMask, 0x04);
BUILDING_TEMPLATE_OFFSET_CHECK(techLevels, 0x10);
BUILDING_TEMPLATE_OFFSET_CHECK(firstPrerequisite, 0x40);
BUILDING_TEMPLATE_OFFSET_CHECK(firstHouseMask, 0x44);
BUILDING_TEMPLATE_OFFSET_CHECK(firstUpgradeLevel, 0x45);
BUILDING_TEMPLATE_OFFSET_CHECK(secondPrerequisite, 0x48);
BUILDING_TEMPLATE_OFFSET_CHECK(secondHouseMask, 0x4C);
BUILDING_TEMPLATE_OFFSET_CHECK(secondUpgradeLevel, 0x4D);
BUILDING_TEMPLATE_OFFSET_CHECK(flags, 0x58);
BUILDING_TEMPLATE_OFFSET_CHECK(armour, 0x05);
BUILDING_TEMPLATE_OFFSET_CHECK(artWidth, 0x87);
BUILDING_TEMPLATE_OFFSET_CHECK(logicalGroup, 0x88);
#undef BUILDING_TEMPLATE_OFFSET_CHECK
LAYOUT_CHECK(BuildingTemplatePrerequisiteWidthsCheck, sizeof(((TBuildingTemplateAttributes *)0)->houseMask) == 1 &&
	sizeof(((TBuildingTemplateAttributes *)0)->techLevels[0]) == 1 &&
	sizeof(((TBuildingTemplateAttributes *)0)->firstPrerequisite) == 4 &&
	sizeof(((TBuildingTemplateAttributes *)0)->firstHouseMask) == 1 &&
	sizeof(((TBuildingTemplateAttributes *)0)->firstUpgradeLevel) == 1 &&
	sizeof(((TBuildingTemplateAttributes *)0)->secondPrerequisite) == 4 &&
	sizeof(((TBuildingTemplateAttributes *)0)->secondHouseMask) == 1 &&
	sizeof(((TBuildingTemplateAttributes *)0)->secondUpgradeLevel) == 1 &&
	sizeof(((TBuildingTemplateAttributes *)0)->flags) == 4 &&
	sizeof(((TBuildingTemplateAttributes *)0)->artWidth) == 1 &&
	sizeof(((TBuildingTemplateAttributes *)0)->logicalGroup) == 1);
LAYOUT_CHECK(BuildingUpdateLayoutCheck, offsetof(TBuilding, wallImage) == 0x20 && offsetof(TBuildingTemplateAttributes, shroudRadius) == 0x0E &&
	offsetof(TBuilding, destructionCountdown) == 0x3B && offsetof(TBuilding, smokeCountdown) == 0x3D &&
	offsetof(TBuilding, buildupFrame) == 0x3E && offsetof(TBuilding, animationFrame) == 0x3F && offsetof(TBuilding, activityAge) == 0x41 &&
	offsetof(TBuilding, smokeMask) == 0x4C && offsetof(TBuildingTemplateAttributes, buildingArtIndex) == 0x14 &&
	offsetof(TBuildingTemplateAttributes, animationSpeed) == 0x85 && offsetof(TBuildingTemplateAttributes, buildupFramesToShow) == 0x89 &&
	offsetof(TBuildingTemplateAttributes, buildupArt) == 0x8A && offsetof(TBuildingTemplateAttributes, buildingAnimation) == 0x8B);
LAYOUT_CHECK(UnitTargetingOffsetsCheck, offsetof(TUnit, movementSteps) == 0x4F &&
	offsetof(TUnitTemplateAttributes, secondaryWeapon) == 0x0D &&
	offsetof(TBuildingTemplateAttributes, primaryWeapon) == 0x0C &&
	offsetof(TBuildingTemplateAttributes, secondaryWeapon) == 0x0D &&
	offsetof(TBuildingTemplateAttributes, artHeight) == 0x86);
LAYOUT_CHECK(UnitShootingOffsetsCheck, offsetof(TUnit, firingAge) == 0x2B &&
	offsetof(TUnitTemplateAttributes, barrelArtIndex) == 0x18 && offsetof(TUnitTemplateAttributes, muzzleRadius) == 0x37 &&
	offsetof(TUnitTemplateAttributes, firingExplosion) == 0xA8 && offsetof(TBuilding, firingCountdown) == 0x37 &&
	offsetof(TBuildingTemplateAttributes, rateOfFire) == 0x07 && offsetof(TBuildingTemplateAttributes, weaponEnabled) == 0x0F &&
	offsetof(TBuildingTemplateAttributes, requiresPower) == 0x4E && offsetof(TBuildingTemplateAttributes, entryOrBarrelOffsetX) == 0x60 &&
	offsetof(TBuildingTemplateAttributes, entryOrBarrelOffsetY) == 0x61 && offsetof(TBuildingTemplateAttributes, directionFrames) == 0x64 &&
	offsetof(TBuildingTemplateAttributes, firingExplosion) == 0x8C);
LAYOUT_CHECK(UnitShootingWidthsCheck, sizeof(((TUnit *)0)->firingAge) == 1 &&
	sizeof(((TUnitTemplateAttributes *)0)->barrelArtIndex) == 4 && sizeof(((TUnitTemplateAttributes *)0)->muzzleRadius) == 1 &&
	sizeof(((TUnitTemplateAttributes *)0)->firingExplosion) == 1 && sizeof(((TBuilding *)0)->firingCountdown) == 1 &&
	sizeof(((TBuildingTemplateAttributes *)0)->rateOfFire) == 1 && sizeof(((TBuildingTemplateAttributes *)0)->weaponEnabled) == 1 &&
	sizeof(((TBuildingTemplateAttributes *)0)->requiresPower) == 1 && sizeof(((TBuildingTemplateAttributes *)0)->entryOrBarrelOffsetX) == 1 &&
	sizeof(((TBuildingTemplateAttributes *)0)->entryOrBarrelOffsetY) == 1 && sizeof(((TBuildingTemplateAttributes *)0)->directionFrames) == 32 &&
	sizeof(((TBuildingTemplateAttributes *)0)->firingExplosion) == 1);
LAYOUT_CHECK(BuildingExitPoint2LayoutCheck, offsetof(TBuildingTemplateAttributes, exitOffsetX) == 0x62 &&
	offsetof(TBuildingTemplateAttributes, exitOffsetY) == 0x63 && sizeof(((TBuildingTemplateAttributes *)0)->exitOffsetX) == 1 &&
	sizeof(((TBuildingTemplateAttributes *)0)->exitOffsetY) == 1);
LAYOUT_CHECK(BuildingDeathShakeLayoutCheck, offsetof(TBuildingTemplateAttributes, shakeOnDeath) == 0x08 &&
	sizeof(((TBuildingTemplateAttributes *)0)->shakeOnDeath) == 4);
LAYOUT_CHECK(TemplateEconomyGeometryCheck, offsetof(TUnitTemplateAttributes, productionRate) == 0x20 &&
	sizeof(((TUnitTemplateAttributes *)0)->productionRate) == 4 && offsetof(TBuildingTemplateAttributes, techLevels) == 0x10 &&
	sizeof(((TBuildingTemplateAttributes *)0)->techLevels) == 4 && offsetof(TBuildingTemplateAttributes, costs) == 0x1C &&
	sizeof(((TBuildingTemplateAttributes *)0)->costs) == 0x10 && offsetof(TBuildingTemplateAttributes, productionRates) == 0x2C &&
	sizeof(((TBuildingTemplateAttributes *)0)->productionRates) == 0x10);

enum eBuildingFlag
{
	BFLAGS_REPAIRENABLED = 0x00000001,
	BFLAGS_BUILDUPACTIVE = 0x00000002,
	BFLAGS_SELLANIMATED = 0x00000004,
	BFLAGS_BUILDUPMASK = 0x00000006,
	BFLAGS_SELLIMMEDIATE = 0x00000008,
	BFLAGS_ANIMATIONLOOPING = 0x00000010,
	BFLAGS_ANIMATIONONCE = 0x00000020,
	BFLAGS_ANIMATIONSTATEMASK = 0x00000030,
	BFLAGS_HASANIMATION = 0x00000040,
	BFLAGS_PRIMARY = 0x00000080,
	BFLAGS_SELECTABLE = 0x00000200,
	BFLAGS_CAPTURABLE = 0x00000400,
	BFLAGS_PROTECTIONREQUESTED = 0x00000800,
	BFLAGS_DAMAGEDTHISTICK = 0x00001000,
	BFLAGS_SOLD = 0x00002000,
	BFLAGS_SCENERY = 0x00004000,
	BFLAGS_HEALTHDECAY = 0x00008000,
	BFLAGS_SUPPRESSDESTRUCTIONEFFECTS = 0x00010000,
	BFLAGS_REFUNDONREMOVAL = 0x00020000,
	BFLAGS_CREWEVACUATIONPENDING = 0x00040000,
	BFLAGS_CREWEVACUATIONATTEMPTED = 0x00080000,
	BFLAGS_SKIPSORTEDDRAW = 0x00100000,
	BFLAGS_SELLBLOCKED = 0x01000000,
	BFLAGS_AISELLPENDING = 0x02000000,
	BFLAGS_AISELLREQUESTED = 0x04000000
};

struct TInfantryAnimationFrames {
	u4 firstFrame;
	u4 lastFrame;
};
LAYOUT_CHECK(InfantryAnimationFramesSizeCheck, sizeof(TInfantryAnimationFrames) == 8 && offsetof(TInfantryAnimationFrames, lastFrame) == 4);

#define kNoWeapon -1
#define kNoBullet 0xFF
#define kNoExplosion 0xFF

struct TBulletTemplateAttributes {
	u4 projectileSpeed;
	s4 damage;
	u4 flags;
	s4 firingSound;
	u1 projectileArtIndex;
	s1 hitExplosion;
	u1 trailExplosion;
	u1 unknown0013; // Read from the template text file; only copied to TBullet::unknown001B.
	bf antiAircraft;
	u1 warhead;
	u4 range;
};
LAYOUT_CHECK(BulletTemplateLayoutCheck, sizeof(TBulletTemplateAttributes) == 0x1C &&
	offsetof(TBulletTemplateAttributes, projectileArtIndex) == 0x10 && sizeof(((TBulletTemplateAttributes *)0)->projectileArtIndex) == 1 &&
	offsetof(TBulletTemplateAttributes, antiAircraft) == 0x14 &&
	offsetof(TBulletTemplateAttributes, range) == 0x18);
LAYOUT_CHECK(UnitProjectileTemplateOffsetsCheck, offsetof(TUnitTemplateAttributes, armour) == 2 &&
	offsetof(TUnitTemplateAttributes, impactExplosion) == 0x2F && offsetof(TBuildingTemplateAttributes, armour) == 5 &&
	offsetof(TBulletTemplateAttributes, damage) == 4 && offsetof(TBulletTemplateAttributes, warhead) == 0x15);
LAYOUT_CHECK(UnitProjectileTemplateWidthsCheck, sizeof(((TUnitTemplateAttributes *)0)->armour) == 1 &&
	sizeof(((TUnitTemplateAttributes *)0)->impactExplosion) == 1 && sizeof(((TBuildingTemplateAttributes *)0)->armour) == 1 &&
	sizeof(((TBulletTemplateAttributes *)0)->damage) == 4 && sizeof(((TBulletTemplateAttributes *)0)->warhead) == 1);

#define kUnitOldStateUnset 1

enum eUnitState {
	esDummyState = 0,
	esInactive = 1,
	esWaiting = 2,
	esGuarding = 3,
	esAttackingUnit = 4,
	esAttackingBuilding = 5,
	esAttackingTile = 6,
	esMoving = 7,
	esMovingSimple = 8,
	esClearingTile = 9,
	esAttackTileOnRoute = 10,
	esHarvestApproach = 11,
	esHarvestSearch = 12,
	esRefineryApproach = 13,
	esHarvesterOpening = 14,
	esHarvesterUnloading = 15,
	esHarvesterClosing = 16,
	esDestroyed = 17,
	esAwaitingPickup = 18,
	esBeingCarried = 19,
	esUnknownState20 = 20,
	esCarrierLanding = 21,
	esCarrierRising = 22,
	esInfiltrating = 23,
	esRepairApproach = 24,
	esRepairing = 25,
	esLeavingBuilding = 26,
	esSandwormMoving = 27,
	esSandwormSearching = 28,
	esSandwormSleeping = 29,
	esDeploying = 30,
	esDevastatorCountdown = 31,
	esThumping = 32,
	esStateDelay = 33
};
LAYOUT_CHECK(UnitStateDomainCheck, esDummyState == 0 && kUnitOldStateUnset == 1 &&
	sizeof(((TUnit *)0)->state) == 4 && sizeof(((TUnit *)0)->oldState) == 4);

// The units of the special weapons are built apart from the others.
#define IS_SPECIAL_WEAPON(behavior) \
	((behavior) == eUnitBehaviorOrnithopter || (behavior) == eUnitBehaviorDeathHand || (behavior) == eUnitBehaviorSaboteur \
		|| (behavior) == eUnitBehaviorFremen)
#define IS_GROUND_BEHAVIOR(behavior) \
	((behavior) != eUnitBehaviorCarryall && (behavior) != eUnitBehaviorFrigate && (behavior) != eUnitBehaviorOrnithopter \
		&& (behavior) != eUnitBehaviorDeathHand && (behavior) != eUnitBehaviorSandworm)
#define UFLAGS_BLOCKTOMARKED 0x10000000UL
#define UFLAGS_ROUTEREVALIDATIONONTURN 0x80000000UL

enum eUnitTemplateFlag { UTFLAGS_FIXEDBARREL = 0x00008000, UTFLAGS_REGENERATESHEALTH = 0x00800000 };

enum eUnitFlag
{
	UFLAGS_DAMAGEDTHISTICK = 0x00000001,
	UFLAGS_HASFIRED = 0x00000002,
	UFLAGS_STEALTH = 0x00000004,
	UFLAGS_PROTECTIONREQUESTED = 0x00000008,
	UFLAGS_CANCONCEAL = 0x00000010,
	UFLAGS_TURNINGFORMOVEMENT = 0x00000020,
	UFLAGS_AIRBORNE = 0x00000040,
	UFLAGS_DEVIATIONREGROUPPENDING = 0x00000080,
	UFLAGS_TRANSPORTATTACHED = 0x00000100,
	UFLAGS_PICKUPASSIGNED = 0x00000200,
	UFLAGS_AIRBORNEHEADINGACTIVE = 0x00000400,
	UFLAGS_TEMPORARYAIRCRAFT = 0x00000800,
	UFLAGS_DEVIATED = 0x00001000,
	UFLAGS_LEAVINGMAP = 0x00004000,
	UFLAGS_FIXEDBARREL = 0x00008000,
	UFLAGS_NOAPPROACHSLOWDOWN = 0x00010000,
	UFLAGS_DEATHHANDMISSILE = 0x00020000,
	UFLAGS_DELIVERED = 0x00040000,
	UFLAGS_LASTINDELIVERY = 0x00080000,
	UFLAGS_ATTACKOBJECTMODE = 0x00100000,
	UFLAGS_SKIPINFANTRYDRAW = 0x00200000,
	UFLAGS_SKIPSORTEDDRAWMASK = 0x00200140,
	UFLAGS_REMOVEDFROMOCCUPANCY = 0x00400000,
	UFLAGS_REGENERATESHEALTH = 0x00800000,
	UFLAGS_INFANTRYONVEHICLETILE = 0x01000000,
	UFLAGS_SUPPRESSATTACKWARNINGONCE = 0x02000000,
	UFLAGS_UNKNOWN04000000 = 0x04000000,
	UFLAGS_INVULNERABLE = 0x08000000,
	UFLAGS_SINGLEUNITDELIVERY = 0x20000000,
	UFLAGS_ROUTEREVALIDATIONPENDING = 0x40000000
};

enum eBuildingState {
	eBuildingStateIdle = 2,
	eBuildingStateAttackUnit = 4,
	eBuildingStateAttackBuilding = 5,
	eBuildingStateAttackTile = 6,
	eBuildingStateDestroyed = 17
};

struct TBullet {
	u4 remainingFlightTicks;
	u4 flags;
	s4 velocityX;
	s4 velocityY;
	u4 projectileSpeed;
	u2 sourceIndex;
	u2 homingIndex;
	u1 type;
	u1 homingSide;
	u1 ownerSide;
	u1 unknown001B; // Copied from the bullet template; never read.
	u2 targetX;
	u2 targetY;
	s4 launchDelay;
	s4 x;
	s4 y;
	s4 height;
	u1 unknown0030[4]; // Never read or written.
	s4 fallSpeed;
	u1 unknown0038[0x0C]; // Never read or written.
	u1 animationFrame;
	u1 facing;
	u1 previousFacing;
};
LAYOUT_CHECK(BulletPayloadStrideCheck, sizeof(TBullet) == 0x48);
LAYOUT_CHECK(ModelCreationOffsetsCheck, offsetof(TBuilding, artFrame) == 0x39 && offsetof(TBuilding, unknown003A) == 0x3A &&
	offsetof(TBuilding, addedTick) == 0x48 && sizeof(((TBuilding *)0)->addedTick) == 4 &&
	offsetof(TBuildingTemplateAttributes, occupancyMask) == 0x54 && sizeof(((TBuildingTemplateAttributes *)0)->occupancyMask) == 4 &&
	offsetof(TBullet, ownerSide) == 0x1A && offsetof(TBullet, unknown001B) == 0x1B);
LAYOUT_CHECK(BulletCountdownWidthsCheck, offsetof(TBullet, remainingFlightTicks) == 0 && sizeof(((TBullet *)0)->remainingFlightTicks) == 4 &&
	offsetof(TBullet, launchDelay) == 0x20 && sizeof(((TBullet *)0)->launchDelay) == 4 && sizeof(TBullet) == 0x48);
LAYOUT_CHECK(BulletUpdateOffsetsCheck, offsetof(TBullet, flags) == 4 && offsetof(TBullet, velocityX) == 8 &&
	offsetof(TBullet, velocityY) == 0x0C && offsetof(TBullet, projectileSpeed) == 0x10 && offsetof(TBullet, sourceIndex) == 0x14 &&
	offsetof(TBullet, homingIndex) == 0x16 && offsetof(TBullet, type) == 0x18 && offsetof(TBullet, homingSide) == 0x19 &&
	offsetof(TBullet, targetX) == 0x1C && offsetof(TBullet, targetY) == 0x1E && offsetof(TBullet, launchDelay) == 0x20 &&
	offsetof(TBullet, x) == 0x24 && offsetof(TBullet, y) == 0x28 && offsetof(TBullet, height) == 0x2C &&
	offsetof(TBullet, fallSpeed) == 0x34 && offsetof(TBullet, animationFrame) == 0x44 && offsetof(TBullet, facing) == 0x45 &&
	offsetof(TBullet, previousFacing) == 0x46);

enum eBulletFlag {
	BULLETFLAGS_APPLYGRAVITY = 0x0001,
	BULLETFLAGS_DRAWSHADOW = 0x0002,
	BULLETFLAGS_EMITTRAIL = 0x0010,
	BULLETFLAGS_HOMING = 0x0020,
	BULLETFLAGS_DAMAGEAIRBORNE = 0x0040,
	BULLETFLAGS_ANIMATE = 0x0080,
	BULLETFLAGS_FALLTOIMPACT = 0x0100,
	BULLETFLAGS_DRAWBRIGHTENED = 0x0200,
	BULLETFLAGS_BOUNCEONIMPACT = 0x0400,
	BULLETFLAGS_CAPTURELENS = 0x0800,
	BULLETFLAGS_COLLIDEWITHWALLSANDTURRETS = 0x1000
};

enum eColourFlashFlag { COLOURFLASHFLAGS_COLOURED = 0x02 };

enum eExplosionFlag {
	EXPLOSIONFLAGS_RISE = 0x0001,
	EXPLOSIONFLAGS_DRAWBLACK = 0x0002,
	EXPLOSIONFLAGS_DRAWWHITE = 0x0004,
	EXPLOSIONFLAGS_USESIDEPALETTE = 0x0008,
	EXPLOSIONFLAGS_DRAWDARKENED = 0x0010,
	EXPLOSIONFLAGS_DELAYDRAWING = 0x0020,
	EXPLOSIONFLAGS_DRAWREDORWHITE = 0x0040,
	EXPLOSIONFLAGS_DRAWGREENORWHITE = 0x0080,
	EXPLOSIONFLAGS_DRAWBRIGHTENED = 0x0200,
	EXPLOSIONFLAGS_FIRINGPATTERN = 0x00000400,
	EXPLOSIONFLAGS_PATTERNHIDDEN = 0x0800,
	EXPLOSIONFLAGS_APPLYVELOCITY = 0x00001000
};

struct TExplosion {
	u1 type;
	u1 animationFrame;
	u1 delay;
	u4 flags;
	u2 attachedIndex;
	s4 x;
	s4 y;
	s4 height;
	u1 unknown0018[0x18]; // Never read or written.
	s4 velocityX;
	s4 velocityY;
};
LAYOUT_CHECK(ExplosionPayloadStrideCheck, sizeof(TExplosion) == 0x38);
LAYOUT_CHECK(UnitEffectsPoolStrideCheck, sizeof(TBullet) == 0x48 && sizeof(TExplosion) == 0x38 &&
	offsetof(TExplosion, flags) == 4 && offsetof(TExplosion, attachedIndex) == 8 &&
	offsetof(TExplosion, x) == 0x0C && offsetof(TExplosion, y) == 0x10 && offsetof(TExplosion, height) == 0x14 &&
	offsetof(TExplosion, velocityX) == 0x30 && offsetof(TExplosion, velocityY) == 0x34 && offsetof(TBuilding, ownerSide) == 0x40 &&
	offsetof(TBuilding, objectIndex) == 0x42 && offsetof(TBuilding, buildupStartTick) == 0x44);
LAYOUT_CHECK(ExplosionScalarGeometryCheck, offsetof(TExplosion, type) == 0x00 && offsetof(TExplosion, animationFrame) == 0x01 &&
	offsetof(TExplosion, delay) == 0x02 && offsetof(TExplosion, flags) == 0x04 && sizeof(((TExplosion *)0)->type) == 1 &&
	sizeof(((TExplosion *)0)->animationFrame) == 1 && sizeof(((TExplosion *)0)->delay) == 1 && sizeof(((TExplosion *)0)->flags) == 4);
LAYOUT_CHECK(DisplayEffectLayoutCheck, sizeof(TBullet) == 0x48 && sizeof(TExplosion) == 0x38 &&
	offsetof(TBullet, type) == 0x18 && offsetof(TBullet, launchDelay) == 0x20 && offsetof(TBullet, flags) == 0x04 &&
	offsetof(TBullet, x) == 0x24 && offsetof(TBullet, animationFrame) == 0x44 &&
	offsetof(TExplosion, type) == 0x00 && offsetof(TExplosion, animationFrame) == 0x01 && offsetof(TExplosion, flags) == 0x04 &&
	offsetof(TExplosion, x) == 0x0C && offsetof(TExplosion, height) == 0x14);
LAYOUT_CHECK(DisplayEffectWidthsCheck, sizeof(((TBullet *)0)->type) == 1 && sizeof(((TBullet *)0)->animationFrame) == 1 &&
	sizeof(((TBullet *)0)->launchDelay) == 4 && sizeof(((TBullet *)0)->flags) == 4 && sizeof(((TExplosion *)0)->type) == 1 &&
	sizeof(((TExplosion *)0)->animationFrame) == 1 && sizeof(((TExplosion *)0)->flags) == 4);

enum eObjectKind {
	eObjectKindFree = 0,
	eObjectKindUnit = 1,
	eObjectKindBuilding = 2,
	eObjectKindBullet = 3,
	eObjectKindExplosion = 4
};

struct TObject {
	union {
		TUnit unit;
		TBuilding building;
		TBullet bullet;
		TExplosion explosion;
	};
	TObject *next;
	TObject *prev;
	TObject **headLink;
	TObject **tailLink;
	u2 index;
	u4 recordKind;
};
LAYOUT_CHECK(ObjectStorageStrideCheck, sizeof(TObject) == 0x94);
LAYOUT_CHECK(ObjectTailGeometryCheck, offsetof(TObject, next) == 0x7C && offsetof(TObject, prev) == 0x80 &&
	offsetof(TObject, headLink) == 0x84 && offsetof(TObject, tailLink) == 0x88 && offsetof(TObject, index) == 0x8C &&
	offsetof(TObject, recordKind) == 0x90 && sizeof(((TObject *)0)->next) == 4 && sizeof(((TObject *)0)->prev) == 4 &&
	sizeof(((TObject *)0)->headLink) == 4 && sizeof(((TObject *)0)->tailLink) == 4 && sizeof(((TObject *)0)->index) == 2 &&
	sizeof(((TObject *)0)->recordKind) == 4 &&
	offsetof(TObject, recordKind) - offsetof(TObject, index) - sizeof(((TObject *)0)->index) == 2 &&
	offsetof(TObject, unit) == 0 && offsetof(TObject, building) == 0 && offsetof(TObject, bullet) == 0 &&
	offsetof(TObject, explosion) == 0 && sizeof(TObject) == 0x94);

extern const TCellSpotLocation gCellSpotLocations[kCellSpotCount];
extern u2 gHarvestedSandTiles[8];
extern TInfantryAnimationFrames gInfantryAnimationFrames[16];

LAYOUT_CHECK(UnitSpeedFloatWidthCheck, sizeof(float) == 4);

void DebugPathQueue(TUnit *unit, POINT *pathPoints, ch pathStatus);
void GetNextSquare(TUnit *unit, u1 side, u2 unitIndex);
bf UnitTurnTowards(TUnit *unit, u1 facing);
void UnitTurnBarrelTowards(TUnit *unit, u1 facing);
void BuildingTurnBarrelTowards(TBuilding *building, u1 facing);
void UnitSetInfantryAnimation(TUnit *unit, s4 animation);
void UnitAdvanceInfantryAnimation(TUnit *unit);
void UnitUpdateIdleBarrel(TUnit *unit);
void BuildingUpdateIdleBarrel(TBuilding *building);
bf MoveUnit(TUnit *unit, u1 side, u2 index);
bf UnitUpdateDeathHand(TUnit *unit, u1 side, u2 unitIndex);
bf UnitUpdateAircraft(TUnit *unit, u1 side, u2 unitIndex, bf skipTargeting);
bf UnitSetSpeed(TUnit *unit, u4 speed);
bf UnitStepFacing(u1 facing, TUnit *unit);
bf MoveUnitSimple(TUnit *unit, u1 side, bf clearFrom, bf markTo);
void UnitShootTarget(TUnit *unit, u1 side, u2 unitIndex, s4 targetX, s4 targetY, u1 targetSide, s2 targetIndex, u4 targetKind);
void BuildingShootTarget(TBuilding *building, u1 side, u2 buildingIndex, s4 targetX, s4 targetY, u1 targetSide, s2 targetIndex, u4 targetKind);
bf UnitAcquireAndShoot(TUnit *unit, u1 side, u2 unitIndex, u1 *targetSide, u2 *targetIndex);
bf BuildingAcquireAndShoot(TBuilding *building, u1 side, u2 buildingIndex, u1 *targetSide, u2 *targetIndex);
bf AttackUnit(TUnit *unit, u1 side, u2 unitIndex);
bf AttackBuilding(TUnit *unit, u1 side, u2 unitIndex);
bf AttackUnitTile(TUnit *unit, u1 side, u2 unitIndex);
bf BuildingAttackTile(TBuilding *building, u1 side, u2 buildingIndex);
bf IsInRange(u2 x1, u2 y1, u2 x2, u2 y2, u2 range);
bf CanBuildingAttackTile(TBuilding *building, u1 x, u1 y, bf airborne);
bf CanUnitAttackTile(TUnit *unit, u1 x, u1 y, bf airborne);
void GetBuildingInRange(s4 x, s4 y, TBuilding *building, s4 *tileX, s4 *tileY);
/// #BUG Empty occupancy leaves both outputs holding parameter bits.
bf IsBuildingInRange(TBuilding *building, TBuilding *target, s4 *tileX, s4 *tileY);
bf IsBuildingInRange(TBuilding *building, TBuilding *target);
/// #BUG Empty occupancy leaves the Y output indeterminate and X holding the unit pointer.
bf CanUnitAttackBuilding(TUnit *unit, TBuilding *building, s4 *tileX, s4 *tileY);
bf CanUnitAttackBuilding(TUnit *unit, TBuilding *building);
bf BuildingAttackUnit(TBuilding *building, u1 side, u2 buildingIndex);
bf BuildingAttackBuilding(TBuilding *building, u1 side, u2 buildingIndex);
void BuildingEvacuateCrew(TBuilding *building, u1 side);
bf FindBestPositionForCrew(u1 *x, u1 *y, u1 side);
bf RequestUnitsClearTile(TUnit *excludedUnit, u1 unusedSide, u1 tileX, u1 tileY);
bf UpdateUnit(TUnit *unit, u1 side, u2 index);
bf UpdateBuilding(TBuilding *building, u1 side, u2 index);
bf UpdateBullet(TBullet *bullet, u1 side);
void DestroyBuilding(u1 side, u2 index, bf sold);
void DestroyUnit(u1 side, u2 index);
void ClosestBuildingTile(TBuilding *building, s4 x, s4 y, s4 *tileX, s4 *tileY);
bf UnitTouchesBuildingCell(TUnit *unit);
void DamageTiles(u4 x, u4 y, u4 height, u1 bulletType, u1 attackingSide, u2 attackingIndex, bf deviate);
bf UpdateExplosion(TExplosion *explosion, u1 side);
bf UnitAdjustState(TUnit *unit, s4 state);
bf SetBuildingState(TBuilding *building, s4 state);
bf UnitHasMovement(TUnit *unit);
s4 GetFacingXY(s4 deltaX, s4 deltaY);
bf GetBestDriveOnTile(u1 side, u1 *x, u1 *y);
bf UnitDeliverPayload(TUnit *carrier, u1 side);
u1 GetFacingRelativeToMap(s2 *x, s2 *y, u1 offset);
void MakeOrnithopter(u1 side, s4 entryX, s4 entryY, u1 targetX, u1 targetY);
void LaunchDeathHand(u1 side, u1 targetX, u1 targetY);
s1 NewBestBullet(s1 primary, s1 secondary, u4 distanceSquared, u1 targetSide, u2 targetIndex, u1 targetKind);
bf PickupCrate(TUnit *unit, u1 side, u2 index);
void ApplyStealthCrate(u1 tileX, u1 tileY, u1 side);
void PlayUnitResponse(bf confirmation);
void UnitStartColourFlash(TUnit *unit);
void BuildingStartColourFlash(TBuilding *building);
bf ClearTileAirborneOccupancy(u1 tileX, u1 tileY);
bf SetTileAirborneOccupancy(u1 tileX, u1 tileY);
u4 GetSpeed(TUnit *unit, u1 unusedSide);
bf UnitCanMove(TUnit *unit, s4 allowAwaitingPickup);
void UpdateSideVisibility(u1 side);
bf UnitBeginConcealment(TUnit *unit);
bf UnitEndConcealment(TUnit *unit);
bf UnitIsConcealed(TUnit *unit);
void UnitUpdateConcealment(TUnit *unit, u1 side);
bf HasOtherSideConcealmentDetectorNearTile(u1 x, u1 y, u1 side, u1 radius);
void MakeSidesHostile(u1 firstSide, u1 secondSide);
void CrushUnit(TUnit *unit, u1 side, u2 index, u1 attackingSide, u2 attackingIndex);
bf CheckUnitCrushContacts(TUnit *unit, u1 side, u2 index);
bf IsDeviatedUnitOldSidePresent(TUnit *unit);

#endif
