/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#line 11 "C:\\MsDev\\Projects\\July2000\\code\\Setup.cpp"
#include "setup.h"
#include "ai.h"
#include "display.h"
#include "error.h"
#include "file.h"
#include "graphlib.h"
#include "image.h"
#include "interface.h"
#include "main.h"
#include "map.h"
#include "memory.h"
#include "mission.h"
#include "model.h"
#include "moviecode/ddstuff.h"
#include "moviecode/movies.h"
#include "side.h"
#include "uimanager.h"
#include "winmain.h"
#include "world.h"
#include "coordinates.h"
#include "network.h"
#include "particle.h"
#include "uiobject.h"

#include <ctype.h>
#include <io.h>
#include <malloc.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum eImageResourceRecordKind {
	eImageResourceAbsent = 0,
	eImageResourceIndependent = 1,
	eImageResourceSharedPalette = 2
};

enum eSetupMapCommand {
	eSetupMapEmpty = 0,
	eSetupMapSparseSpice = 1,
	eSetupMapDenseSpice = 2,
	eSetupMapSuperDenseSpice = 3,
	eSetupMapPlayerFlag = 23,
	eSetupMapBloom5 = 41,
	eSetupMapBloom10 = 42,
	eSetupMapBloom25 = 43,
	eSetupMapBloom50 = 44,
	eSetupMapBloom255 = 45,
	eSetupMapConcrete2x2 = 60,
	eSetupMapConcrete3x3 = 61,
	eSetupMapConcrete4x4 = 62
};

enum eTemplateHouseFlag {
	HOUSEFLAGS_ATREIDES = 0x01,
	HOUSEFLAGS_HARKONNEN = 0x02,
	HOUSEFLAGS_ORDOS = 0x04,
	HOUSEFLAGS_EMPEROR = 0x08,
	HOUSEFLAGS_FREMEN = 0x10,
	HOUSEFLAGS_SMUGGLER = 0x20,
	HOUSEFLAGS_MERCENARY = 0x40,
	HOUSEFLAGS_OTHER = 0x80,
};

enum eBulletResourceFlag {
	BULLETRESOURCEFLAGS_BALLISTICARC = 0x0001,
	BULLETRESOURCEFLAGS_DRAWSHADOW = 0x0002,
	BULLETRESOURCEFLAGS_UNKNOWN00000004 = 0x0004,
	BULLETRESOURCEFLAGS_HASTRAIL = 0x10,
	BULLETRESOURCEFLAGS_HOMING = 0x0020,
	BULLETRESOURCEFLAGS_AIRBORNEDAMAGE = 0x0040,
	BULLETRESOURCEFLAGS_ANIMATED = 0x0080,
	BULLETRESOURCEFLAGS_FALLSFROMSOURCEHEIGHT = 0x0100,
	BULLETRESOURCEFLAGS_DRAWBRIGHTENED = 0x0200,
	BULLETRESOURCEFLAGS_SOUNDMARKER = 0x800,
	BULLETRESOURCEFLAGS_COLLIDEWITHWALLSANDTURRETS = 0x1000
};

enum eSetupReadStatus {
	eSetupReadFailure = 0,
	eSetupReadSuccess = 1,
	eSetupReadEndOfFile = 17
};

#define MAPOBJECTFLAGS_BUILDING 0x80000000UL
#define kMapObjectAbsent 0xFFFFFFFFUL
#define kMapObjectSideShift 16
#define kMapObjectSideMask 0xFF0000
#define kMapObjectCodeMask 0xFFFF
#define kMapObjectBuildingVariantTag 0xFFFF8000UL

enum eSetupMapObjectCode {
	eSetupMapObjectConcrete2x2 = 200,
	eSetupMapObjectConcrete3x3 = 201,
	eSetupMapObjectConcrete4x4 = 202
};

enum eArmourFileSection {
	eArmourFileNoSection = 0,
	eArmourFileArmourSection = 1,
	eArmourFileWarheadSection = 2
};

enum eVehicleType {
	eVehicleInfantry = 0,
	eVehicleTracked = 1,
	eVehicleWheeled = 2,
	eVehicleFlying = 3,
};

#define kTileTemplateCount 1000
#define kResourcePaletteBytes 512
#define kSidePaletteStart 128
#define kRadarSideShade 8
#define kTemplateSpeedScale 1024
#define kCraterOffsetRange 12
#define kMaxMapObjects 1000
#define kPaletteRemapBytes 147712
#define kPaletteFadeSteps 32

// FORCED: stands in for a function the linker dropped
void BlankWindow(HDC dc, s4 width, s4 height)
{
	PatBlt(dc, 0, 0, width, height, BLACKNESS);
}

// 0x006D5FD0
s4 gExplosionArtFrameCounts[kMaxAllowableExplosionTypes];

// 0x006D60D0
TImage * gSidebarEmptyIconImage;

// 0x006D60D8
TTemplateGroupIDs gTemplateGroupIDs;

// 0x006D6130
TImage *gPowerBarImages[4];

// 0x006D6140
ch gSidebarImageNames[15][kResourceNameBytes];

// 0x006D7BA0
TImage * gRadarRevealedMap;

// 0x006D7BA8
tagPOINT gSpawnLocations[kMaxSides];

// 0x006D7BE8
TImage *gCraterImages[kCraterImagePairs * 2];

// 0x006D7CE8 Never referenced.
u1 gSetupUnknown006D7CE8[256];

// 0x006D7DE8
u4 gTileTemplateData[kTileTemplateCount];

// 0x006D8D88
TImage * gTemplateBlobImages[2];

// 0x006D8D90
TImage *gDisplayWinImage;

// 0x006D8D98
TImage *gRadarSideImages[3];

// 0x006D8DA8
u1 gFadeAddTable[(kImageChannel5Max + 1)][(kImageChannel5Max + 1)];

// 0x006D91A8
u2 gTangentValues[kIconSweepQuarterTurn + 1];

// 0x006D9260
TImage * gUnitUIIcons[kMaxAllowableUnitTypes];

// 0x006D9350
u1 gSidePaletteBanks[kMaxSides][kImagePaletteEntryCount];

// 0x006D9B50
TemplateTypeCount gSetupUnitTemplateCount;

// 0x006D9B58
TImage * gTilesetResource[800];

// 0x006DA7D8
ch gUnitTemplateNames[kMaxAllowableUnitTypes][kTemplateNameBytes];

// 0x006DB390
ch gBulletTemplateNames[kMaxAllowableBulletTypes][kTemplateNameBytes];

// 0x006DC010
TImage *gDisplayLoseImage;

// 0x006DC018
TImage * gTemplateUnstealthImages[12];

// 0x006DC048
TImage *gMouseImages[33][8];

// 0x006DC468
TImage * gSpannerImage;

// 0x006DC470
ch gMissionBriefingName[200];

// 0x00786D48
s4 gViewportWidth = gScreenClipWidth - gSidebarWidth;

// 0x006DC538
s4 gViewportHeight = gScreenClipHeight - gTabHeight;

// 0x006DC540
TBuildingTemplateAttributes gBuildingTemplateAttributes[kMaxAllowableBuildingTypes];

// 0x006E2DF0
TImage * gTemplateNumberImages[10];

// 0x006E2E18
TemplateTypeCount gWarheadCount;

// 0x006E2E20
TImage *gExplosionElements[kMaxAllowableExplosionTypes][kMaxExplosionAnimations];

// 0x006E5620
u1 gIdentityPalette[kImagePaletteEntryCount];

// 0x006E5720
TImage *gCreditNumberImages[11];

// 0x006E5750
s4 gExplosionArtFlags[kMaxAllowableExplosionTypes];

// 0x006E5850
TemplateTypeCount gSetupBuildingTemplateCount;

// 0x006E5854
TImage * gBuildingPlacementConcreteImage;

// 0x006E5858
TImage * gUnitConstructionIconImages[10];

// 0x006E5880
TImage * gBuildingDataImages[kMaxAllowableBuildingElements];

// 0x006E5A60
s4 gBuildingArtDirectionCounts[kMaxAllowableBuildingElements];

// 0x006E5C40
TImage *gBuildingElements[kMaxAllowableBuildingElements][kMaxUnitRotations];

// 0x006E9840
s4 gSinValues[kFacingCount][kDirectionMagnitudeCount];

// 0x006F9840
ch gMissionMap[200];

// 0x006F9908
ch gBuildingResourceNames[kMaxAllowableBuildingTypes][kResourceNameBytes];

// 0x007048D0
ch gOrdosRadarImageName[kResourceNameBytes];

// 0x00704A98
s4 gCosValues[kFacingCount][kDirectionMagnitudeCount];

// 0x00714A98
u1 gBuildupArtFrames[kMaxAllowableBuildingTypes];

// 0x00714B00
TImage *gBulletElements[kMaxAllowableBulletTypes][kMaxUnitRotations];

// 0x00716B00
TImage *gBuildingAnimationImages[kMaxAllowableBuildingTypes][kMaxBuildingFrames];

// 0x0071ACA0
TImage *gUnitElements[kMaxAllowableUnitElements][kMaxAnimations][kMaxUnitRotations];

// 0x0077D3A0
TBuildingSmokeFileData gBuildingSmokeData[kMaxAllowableBuildingTypes];

// 0x0077E088
ch gAtreidesRadarImageName[kResourceNameBytes];

// 0x0077E250
TUnitTemplateAttributes gUnitTemplateAttributes[kMaxAllowableUnitTypes];

// 0x00781E50
TImage *gMouseSavedImage;

// 0x00781E54
TImage * gRadarUnshroudedMap;

// 0x00781E58
TExplosionAttributes gExplosionAttributes[kMaxAllowableExplosionTypes];

// 0x00782058
TImage * gTemplateMiscIconImages[4];

// 0x00782068
TBulletTemplateAttributes gBulletTemplateAttributes[kMaxAllowableBulletTypes];

// 0x00782768
TImage *gUIImage;

// 0x00782770
s4 gUnitArtFrameCounts[kMaxAllowableUnitElements];

// 0x007828D8
ch gHarkonnenRadarImageName[kResourceNameBytes];

// 0x00782AA0
bf gUsedSpawnLocations[kMaxSides];

// 0x00782AA8
TImage *gBuildingBuildupImages[kMaxAllowableBuildingTypes][kMaxBuildingFrames];

// 0x00786C48
u2 gColoursBinPalette[kMaxSides][kShadesPerSide];

// 0x00786D50
TImage * gTemplateStealthImages[16] = {0};

// 0x00786D90
ch gArmourNames[12][kTemplateNameBytes] = {0};

// 0x00786FE8
TImage * gBuildingPlacementClearImage = 0;

// 0x00786FEC
TemplateTypeCount gSpawnLocationCount = 0;

// 0x00786FF0
u1 gRadarSideColors8[kMaxSides] = {0};

// 0x00786FF8
u4 gMapTileFlags[800] = {0};

// 0x00787C78
TImage * gBuildingUIIcons[kMaxAllowableBuildingTypes] = {0};

// 0x00787E08
ch gBuildingTemplateNames[kMaxAllowableBuildingTypes][kTemplateNameBytes] = {0};

// 0x00789190
TemplateTypeCount gArmourCount = 0;

// 0x00789194
TImage * gBuildingConstructionIconImage = 0;

// 0x00789198
TImage * gTemplateBarImages[6] = {0};

// 0x007891B0
ch gUnitResourceNames[kMaxAllowableUnitTypes][kResourceNameBytes] = {0};

// 0x0078FB28
TImage * gSelectionBottomLeftImage = 0;

// 0x0078FB2C
TImage * gSelectionBottomRightImage = 0;

// 0x0078FB30
ch gWarheadNames[30][kTemplateNameBytes] = {0};

// 0x00790110
u1 gFadeSubtractTable[(kImageChannel5Max + 1)][(kImageChannel5Max + 1)] = {0};

// 0x00790510
u1 gMapSpiceSeeds[64] = {0};

// 0x00790550
TWarheadFileData gWarheadData[30] = {0};

// 0x007907A8
TImage *gBuildingAlternateElements[kMaxAllowableBuildingElements][kMaxUnitRotations] = {0};

// 0x007943A8
ch gExplosionTemplateNames[kMaxAllowableExplosionTypes][kTemplateNameBytes] = {0};

// 0x00795028
TImage *gShroudImages[64] = {0};

// 0x00795128
float gSpeedFactors[kSpeedTerrainCount][kVehicleTypeCount] = {0};

// 0x007951A8
TImage * gTemplateCrateImages[8] = {0};

// 0x007951C8
TImage * gSelectionTopLeftImage = 0;

// 0x007951D0
s4 gUnitArtDirectionCounts[kMaxAllowableUnitElements] = {0};

// 0x00795338
TImage * gSelectionTopRightImage = 0;

// 0x00795340
s4 gBulletArtDirectionCounts[kMaxAllowableBulletTypes] = {0};

// 0x00795440
TImage * gBuildingPlacementBlockedImage = 0;

// 0x00795448
ch gBriefingLoadingMenu[100] = {0};

// 0x007954B0
u1 gBuildingAnimationFrames[kMaxAllowableBuildingTypes] = {0};

// 0x00795518
u2 gRadarSideColors16[kMaxSides] = {0};

// 0x00795528
s4 gNumUnitElements = 0;

// 0x0079552C
s4 gNumBuildingElements = 0;

// 0x00795530
s4 gNumBulletElements = 0;

// 0x00795534
s4 gNumExplosionElements = 0;

// 0x00795538
u1 gUnitTypeNum = 0;

// 0x0079553C
u1 gBuildingTypeNum = 0;

// 0x00795540
u1 gBulletTypeNum = 0;

// 0x00795544
u1 gExplosionTypeNum = 0;

// 0x00795548
u1 * gRemapToTransparentTable = 0;

// 0x0079554C
u1 * gRemapToTintedBrightenedTables = 0;

// 0x00795550
u1 * gRemapToBlackTables = 0;

// 0x00795554
u1 * gRemapToWhiteTables = 0;

// 0x00795558
u1 * gRemapToTintedDarkenedTables = 0;

// 0x0079555C
u1 * gPaletteRemapResource = 0;

// 0x00795560
s4 gCreditsTextYPos = 0;

// 0x00795564
s4 gTemplateResourceSize = 0;

// 0x00795568
ch * gTemplateResourceBuffer = 0;

// 0x0079556C
TImagePalette * gResourcePalette = 0;

// 0x00795570
ch * gResourceFileBuffer = 0;

// 0x00795574
ch * gMouseRes = 0;

// 0x00795578
ch * gUIRes = 0;

// 0x004E3D40
s4 gColourTablesPixelFormat = -1;
// 0x004E3D48
ch gVehicleTypeNames[8][kVehicleNameBytes] = {"Infantry", "Tracked", "Wheeled", "Flying", "", "", "", ""};
// 0x004E3E48
u1 gHealthBarHeights[6] = {19, 24, 32, 64, 96, 32};
// 0x004E3E50
ch gUIBackgroundTGAName[kResourceNameBytes] = "uinew.tga";
// 0x004E4018
ch gUIBackgroundBMPName[kResourceNameBytes] = "uinew.bmp";

#if DUNE_PATCH <= 102
// 0x004E41DC
u4 gTabHeight = 20;
#else
// 0x004E41DC
s4 gTabHeight = 20;
#endif
// 0x004E41E0
s4 gSidebarWidth = 160;
#if DUNE_PATCH <= 102
// 0x004E41E4
u4 gRadarLocationX = 497;
// 0x004E41E8
u4 gRadarLocationY = 8;
// 0x004E41EC
u4 gSidebarIconCount = 4;
#else
// 0x004E41E4
s4 gRadarLocationX = 497;
// 0x004E41E8
s4 gRadarLocationY = 8;
// 0x004E41EC
s4 gSidebarIconCount = 4;
#endif
// 0x004E41F0
s4 gSidebarIconWidth = 60;
// 0x004E41F4
s4 gSidebarIconImageHeight = 47;
// 0x004E41F8
s4 gSidebarIconRowSpacing = 47;
#if DUNE_PATCH <= 102
// 0x004E41FC
u4 gSidebarStrip1X = 501;
// 0x004E4200
u4 gSidebarStrip1Y = 184;
// 0x004E4204
u4 gSidebarStrip2X = 563;
// 0x004E4208
u4 gSidebarStrip2Y = 184;
// 0x004E420C
u4 gPowerBarX = 485;
// 0x004E4210
u4 gPowerBarY = 172;
#else
// 0x004E41FC
s4 gSidebarStrip1X = 501;
// 0x004E4200
s4 gSidebarStrip1Y = 184;
// 0x004E4204
s4 gSidebarStrip2X = 563;
// 0x004E4208
s4 gSidebarStrip2Y = 184;
// 0x004E420C
s4 gPowerBarX = 485;
// 0x004E4210
s4 gPowerBarY = 172;
#endif
// 0x004E4214
s4 gCreditsTextXPos = 390;
// 0x004E4218 Never referenced.
s4 gSetupUnknown004E4218 = 80;
// 0x004E421C Never referenced.
s4 gSetupUnknown004E421C = 10;

LAYOUT_CHECK(SetupAttributeReaderAliasLayoutCheck, sizeof(s4) == 4 && sizeof(u1) == 1
	&& offsetof(TUnitTemplateAttributes, productionRate) == 0x20 && sizeof(((TUnitTemplateAttributes *)0)->productionRate) == 4
	&& offsetof(TUnitTemplateAttributes, reportingSounds) == 0x5C && sizeof(((TUnitTemplateAttributes *)0)->reportingSounds) == 36
	&& offsetof(TUnitTemplateAttributes, confirmationSounds) == 0x80 && sizeof(((TUnitTemplateAttributes *)0)->confirmationSounds) == 36
	&& offsetof(TUnitTemplateAttributes, responsePriority) == 0xA4
	&& offsetof(TUnitTemplateAttributes, skirmishOrNetworkOnly) == 0xAA && offsetof(TUnitTemplateAttributes, healthBarSize) == 0x36
	&& offsetof(TBuildingTemplateAttributes, rateOfFire) == 7 && offsetof(TBuildingTemplateAttributes, shakeOnDeath) == 8
	&& offsetof(TBuildingTemplateAttributes, shroudRadius) == 0x0E && offsetof(TBuildingTemplateAttributes, techLevels) == 0x10
	&& offsetof(TBuildingTemplateAttributes, costs) == 0x1C && sizeof(((TBuildingTemplateAttributes *)0)->costs) == 0x10
	&& offsetof(TBuildingTemplateAttributes, productionRates) == 0x2C && sizeof(((TBuildingTemplateAttributes *)0)->productionRates) == 0x10
	&& offsetof(TBuildingTemplateAttributes, requiresPower) == 0x4E && offsetof(TBuildingTemplateAttributes, aiSellPriority) == 0x5D
	&& offsetof(TBuildingTemplateAttributes, buildupFramesToShow) == 0x89 && offsetof(TBuildingTemplateAttributes, flags) == 0x58);

LAYOUT_CHECK(SetupTemplateReaderWidthsCheck, sizeof(((TBuildingTemplateAttributes *)0)->shakeOnDeath) == 4
	&& offsetof(TBuildingTemplateAttributes, techLevels) == 0x10 && sizeof(((TBuildingTemplateAttributes *)0)->techLevels) == 4
	&& sizeof(((TBuildingTemplateAttributes *)0)->costs[0]) == 4 && sizeof(((TBuildingTemplateAttributes *)0)->productionRates[0]) == 4
	&& sizeof(TUnitTemplateAttributes) == 0x100 && sizeof(TBuildingTemplateAttributes) == 0x10C);
LAYOUT_CHECK(SetupGroupSelectorLayoutCheck, offsetof(TTemplateGroupIDs, carryallGroup) == 0x00 && offsetof(TTemplateGroupIDs, barracks) == 0x01
	&& offsetof(TTemplateGroupIDs, wor) == 0x02 && offsetof(TTemplateGroupIDs, lightFactory) == 0x03 && offsetof(TTemplateGroupIDs, heavyFactory) == 0x04
	&& offsetof(TTemplateGroupIDs, highTech) == 0x05 && offsetof(TTemplateGroupIDs, atreidesHighTech) == 0x06
	&& offsetof(TTemplateGroupIDs, scenery) == 0x09 && offsetof(TTemplateGroupIDs, atreidesPalace) == 0x0A
	&& offsetof(TTemplateGroupIDs, harkonnenPalace) == 0x0B && offsetof(TTemplateGroupIDs, ordosPalace) == 0x0C
	&& offsetof(TTemplateGroupIDs, frigate) == 0x0E && offsetof(TTemplateGroupIDs, harvester) == 0x10
	&& offsetof(TTemplateGroupIDs, carryall) == 0x11 && offsetof(TTemplateGroupIDs, ornithopter) == 0x12
	&& offsetof(TTemplateGroupIDs, deathHand) == 0x13 && offsetof(TTemplateGroupIDs, crateBullet) == 0x17
	&& offsetof(TTemplateGroupIDs, devastatorBullet) == 0x33 && offsetof(TTemplateGroupIDs, deathHandBullet) == 0x34
	&& offsetof(TTemplateGroupIDs, crateRevealExplosion) == 0x35 && offsetof(TTemplateGroupIDs, cashExplosion) == 0x36
	&& offsetof(TTemplateGroupIDs, crateNoMapExplosion) == 0x37 && offsetof(TTemplateGroupIDs, crateStealthExplosion) == 0x38
	&& sizeof(((TTemplateGroupIDs *)0)->harvester) == 1 && sizeof(((TTemplateGroupIDs *)0)->deathHand) == 1
	&& sizeof(((TTemplateGroupIDs *)0)->debris) == 24 && sizeof(TTemplateGroupIDs) == 86);

#define kResourcePixelShiftMask 0xFFC07FC0
#define kResourcePixelPreserveMask 0x001F001F

// 0x0045FED0
TImagePalette *AddTImageToResource(FILE *file, TImage *image, TImagePalette *sharedPalette)
{
	u1 recordKind;
	if (image) {
		if (sharedPalette) {
			recordKind = eImageResourceSharedPalette;
		} else {
			recordKind = eImageResourceIndependent;
		}
	}
	else {
		recordKind = eImageResourceAbsent;
	}
	FileWrite(&recordKind, 1, 1, file);
	if (!recordKind) {
		return 0;
	}
	FileWrite(image, 1, sizeof(*image), file);
	if (image->buffer) {
		if (image->bitDepth == eImageBitDepthRGB16) {
			FileWrite(image->buffer, 2, image->width * image->height, file);
		} else if (image->bitDepth == eImageBitDepthIndexed8) {
			FileWrite(image->buffer, 1, image->width * image->height, file);
		}
		else {
			DebugFatal("AddTImageToResource", "Error");
		}
	}
	if (image->palette && !sharedPalette) {
		sharedPalette = image->palette;
		FileWrite(image->palette, 1, sizeof(*image->palette), file);
		if (image->palette->data) {
			FileWrite(image->palette->data, 1, kResourcePaletteBytes, file);
		}
		else {
			DebugFatal("AddTImageToResource", "Invalid palette, since data==NULL");
		}
	}
	return sharedPalette;
}

// 1.02 counts resource image loops unsigned.
#if DUNE_PATCH <= 102
typedef u4 ResourceImageIndex;
#else
typedef s4 ResourceImageIndex;
#endif

// 0x0045FFD0
void AddTImagesToResource(const ch *filename)
{
	FILE *file = FileOpen(filename, "wb", NULL);
	if (!file) {
		DebugFatal("AddTImagesToResource", "File %s Not Found\n", filename);
	}
	AddTImageToResource(file, gBuildingPlacementClearImage, 0);
	AddTImageToResource(file, gBuildingPlacementBlockedImage, 0);
	AddTImageToResource(file, gBuildingPlacementConcreteImage, 0);
	AddTImageToResource(file, gSpannerImage, 0);
	AddTImageToResource(file, gSidebarEmptyIconImage, 0);
	AddTImageToResource(file, gSelectionTopLeftImage, 0);
	AddTImageToResource(file, gSelectionTopRightImage, 0);
	AddTImageToResource(file, gSelectionBottomLeftImage, 0);
	AddTImageToResource(file, gSelectionBottomRightImage, 0);
	TImagePalette *palette = 0;
	for (ResourceImageIndex index = 0; index < 6; index++) {
		palette = AddTImageToResource(file, gTemplateBarImages[index], palette);
	}
	palette = 0;
	for (index = 0; index < 2; index++) {
		palette = AddTImageToResource(file, gTemplateBlobImages[index], palette);
	}
	palette = 0;
	for (index = 0; index < 10; index++) {
		palette = AddTImageToResource(file, gTemplateNumberImages[index], palette);
	}
	palette = 0;
	for (index = 0; index < 11; index++) {
		palette = AddTImageToResource(file, gCreditNumberImages[index], palette);
	}
	palette = 0;
	for (index = 0; index < 64; index++) {
		palette = AddTImageToResource(file, gShroudImages[index], palette);
	}
	palette = 0;
	for (index = 0; index < 8; index++) {
		palette = AddTImageToResource(file, gTemplateCrateImages[index], palette);
	}
	palette = 0;
	for (index = 0; index < 4; index++) {
		palette = AddTImageToResource(file, gTemplateMiscIconImages[index], palette);
	}
	for (ResourceImageIndex lane = 0; lane < 2; lane++) {
		palette = 0;
		for (ResourceImageIndex crater = 0; crater < kCraterImagePairs; crater++) {
			palette = AddTImageToResource(file, gCraterImages[crater * 2 + lane], palette);
		}
	}
	for (index = 0; index < 16; index++) {
		palette = AddTImageToResource(file, gTemplateStealthImages[index], palette);
	}
	for (index = 0; index < 12; index++) {
		palette = AddTImageToResource(file, gTemplateUnstealthImages[index], palette);
	}
	for (ResourceImageIndex element = 0; element < gNumUnitElements; element++) {
		palette = 0;
		for (ResourceImageIndex frame = 0; frame < gUnitArtFrameCounts[element]; frame++) {
			for (ResourceImageIndex direction = 0; direction < gUnitArtDirectionCounts[element]; direction++) {
				palette = AddTImageToResource(file, gUnitElements[element][frame][direction], palette);
			}
		}
	}
	for (element = 0; element < gNumBuildingElements; element++) {
		AddTImageToResource(file, gBuildingDataImages[element], 0);
		for (ResourceImageIndex direction = 0; direction < gBuildingArtDirectionCounts[element]; direction++) {
			AddTImageToResource(file, gBuildingElements[element][direction], 0);
		}
		for (direction = 0; direction < gBuildingArtDirectionCounts[element]; direction++) {
			AddTImageToResource(file, gBuildingAlternateElements[element][direction], 0);
		}
	}
	for (element = 0; element < gBulletTypeNum; element++) {
		for (ResourceImageIndex direction = 0; direction < gBulletArtDirectionCounts[element]; direction++) {
			AddTImageToResource(file, gBulletElements[element][direction], 0);
		}
	}
	for (element = 0; element < gNumExplosionElements; element++) {
		for (ResourceImageIndex frame = 0; frame < gExplosionArtFrameCounts[element]; frame++) {
			AddTImageToResource(file, gExplosionElements[element][frame], 0);
		}
	}
	for (ResourceImageIndex type = 0; type < gUnitTypeNum; type++) {
		AddTImageToResource(file, gUnitUIIcons[type], 0);
	}
	for (index = 0; index < 10; index++) {
		AddTImageToResource(file, gUnitConstructionIconImages[index], 0);
	}
	for (type = 0; type < gBuildingTypeNum; type++) {
		AddTImageToResource(file, gBuildingUIIcons[type], 0);
	}
	AddTImageToResource(file, gBuildingConstructionIconImage, 0);
	for (type = 0; type < gBuildingTypeNum; type++) {
		if (gBuildupArtFrames[type] > 0) {
			for (ResourceImageIndex frame = 0; frame < gBuildupArtFrames[type]; frame++) {
				AddTImageToResource(file, gBuildingBuildupImages[type][frame], 0);
			}
		}
	}
	for (type = 0; type < gBuildingTypeNum; type++) {
		if (gBuildingAnimationFrames[type] > 0) {
			for (ResourceImageIndex frame = 0; frame < gBuildingAnimationFrames[type]; frame++) {
				AddTImageToResource(file, gBuildingAnimationImages[type][frame], 0);
			}
		}
	}
	FileClose(file);
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void Convert555To565(u4 *pixels, u4 count)
{
	while (count--) {
        *pixels = (*pixels & kResourcePixelShiftMask) << 1 | *pixels & kResourcePixelPreserveMask;
		pixels++;
	}
}

// 0x00460550
TImage *SetTImageToResource(ch **cursor)
{
	u1 recordKind = *(*cursor)++;
	if (!recordKind) {
		return 0;
	}
	TImage *image = (TImage *)*cursor;
    *cursor += sizeof(TImage);
	if (image->buffer) {
		image->buffer = (u1 *)*cursor;
		if (image->bitDepth == eImageBitDepthRGB16) {
            *cursor += 2 * image->width * image->height;
			u4 *pixels = (u4 *)image->buffer;
			if (gPixelFormat == eImagePixelFormatRGB565) Convert555To565(pixels, (u4)(image->width * image->height) / 2);
		} else if (image->bitDepth == eImageBitDepthIndexed8) {
            *cursor += image->width * image->height;
		}
		else {
			DebugFatal("SetTImageToResource", "Error");
		}
	}
	if (image->palette) {
		if (recordKind == eImageResourceIndependent) {
			image->palette = (TImagePalette *)*cursor;
			gResourcePalette = image->palette;
            *cursor += sizeof(TImagePalette);
			if (image->palette->data) {
				image->palette->data = (u1 *)*cursor;
				u4 *colors = (u4 *)image->palette->data;
				if (gPixelFormat == eImagePixelFormatRGB565) Convert555To565(colors, 128);
                *cursor += kResourcePaletteBytes;
			}
			else {
				DebugFatal("SetTImageToResource", "Invalid palette");
			}
		} else if (recordKind == eImageResourceSharedPalette) {
			if (!gResourcePalette) {
				DebugFatal("SetTImageToResource", "Invalid NULL palette");
			}
			image->palette = gResourcePalette;
		}
		else {
			DebugFatal("SetTImageToResource", "Invalid flag");
		}
	}
	return image;
}

// 0x004606D0
void SetTemplateResourceImages()
{
	ch *cursor = gTemplateResourceBuffer;
	gBuildingPlacementClearImage = SetTImageToResource(&cursor);
	gBuildingPlacementBlockedImage = SetTImageToResource(&cursor);
	gBuildingPlacementConcreteImage = SetTImageToResource(&cursor);
	gSpannerImage = SetTImageToResource(&cursor);
	gSidebarEmptyIconImage = SetTImageToResource(&cursor);
	gSelectionTopLeftImage = SetTImageToResource(&cursor);
	gSelectionTopRightImage = SetTImageToResource(&cursor);
	gSelectionBottomLeftImage = SetTImageToResource(&cursor);
	gSelectionBottomRightImage = SetTImageToResource(&cursor);
	for (ResourceImageIndex index = 0; index < 6; index++) {
		gTemplateBarImages[index] = SetTImageToResource(&cursor);
	}
	for (index = 0; index < 2; index++) {
		gTemplateBlobImages[index] = SetTImageToResource(&cursor);
	}
	for (index = 0; index < 10; index++) {
		gTemplateNumberImages[index] = SetTImageToResource(&cursor);
	}
	for (index = 0; index < 11; index++) {
		gCreditNumberImages[index] = SetTImageToResource(&cursor);
	}
	for (index = 0; index < 64; index++) {
		gShroudImages[index] = SetTImageToResource(&cursor);
	}
	for (index = 0; index < 8; index++) {
		gTemplateCrateImages[index] = SetTImageToResource(&cursor);
	}
	for (index = 0; index < 4; index++) {
		gTemplateMiscIconImages[index] = SetTImageToResource(&cursor);
	}
	for (ResourceImageIndex lane = 0; lane < 2; lane++) {
		for (ResourceImageIndex crater = 0; crater < kCraterImagePairs; crater++) {
			gCraterImages[crater * 2 + lane] = SetTImageToResource(&cursor);
		}
	}
	for (index = 0; index < 16; index++) {
		gTemplateStealthImages[index] = SetTImageToResource(&cursor);
	}
	for (index = 0; index < 12; index++) {
		gTemplateUnstealthImages[index] = SetTImageToResource(&cursor);
	}
	for (ResourceImageIndex element = 0; element < gNumUnitElements; element++) {
		for (ResourceImageIndex frame = 0; frame < gUnitArtFrameCounts[element]; frame++) {
			for (ResourceImageIndex direction = 0; direction < gUnitArtDirectionCounts[element]; direction++) {
				gUnitElements[element][frame][direction] = SetTImageToResource(&cursor);
			}
		}
	}
	for (element = 0; element < gNumBuildingElements; element++) {
		gBuildingDataImages[element] = SetTImageToResource(&cursor);
		for (ResourceImageIndex direction = 0; direction < gBuildingArtDirectionCounts[element]; direction++) {
			gBuildingElements[element][direction] = SetTImageToResource(&cursor);
		}
		for (direction = 0; direction < gBuildingArtDirectionCounts[element]; direction++) {
			gBuildingAlternateElements[element][direction] = SetTImageToResource(&cursor);
		}
	}
	for (element = 0; element < gBulletTypeNum; element++) {
		for (ResourceImageIndex direction = 0; direction < gBulletArtDirectionCounts[element]; direction++) {
			gBulletElements[element][direction] = SetTImageToResource(&cursor);
		}
	}
	for (element = 0; element < gNumExplosionElements; element++) {
		for (ResourceImageIndex frame = 0; frame < gExplosionArtFrameCounts[element]; frame++) {
			gExplosionElements[element][frame] = SetTImageToResource(&cursor);
		}
	}
	for (ResourceImageIndex type = 0; type < gUnitTypeNum; type++) {
		gUnitUIIcons[type] = SetTImageToResource(&cursor);
	}
	for (index = 0; index < 10; index++) {
		gUnitConstructionIconImages[index] = SetTImageToResource(&cursor);
	}
	for (type = 0; type < gBuildingTypeNum; type++) {
		gBuildingUIIcons[type] = SetTImageToResource(&cursor);
	}
	gBuildingConstructionIconImage = SetTImageToResource(&cursor);
	for (type = 0; type < gBuildingTypeNum; type++) {
		for (ResourceImageIndex frame = 0; frame < gBuildupArtFrames[type]; frame++) {
			gBuildingBuildupImages[type][frame] = SetTImageToResource(&cursor);
		}
	}
	for (type = 0; type < gBuildingTypeNum; type++) {
		for (ResourceImageIndex frame = 0; frame < gBuildingAnimationFrames[type]; frame++) {
			gBuildingAnimationImages[type][frame] = SetTImageToResource(&cursor);
		}
	}
}

// 0x00460BE0
void LoadTemplateResource(const ch *filename)
{
	FILE *file = FileOpen(filename, "rb", NULL);
	if (!file) {
		FileFatal(filename, false);
	}
	gTemplateResourceSize = filelength(fileno(file));
	gTemplateResourceBuffer = (ch *)MemoryAlloc(gTemplateResourceSize, 0);
	gResourcePalette = 0;
	FileRead(gTemplateResourceBuffer, 1, gTemplateResourceSize, file);
	FileClose(file);
	SetTemplateResourceImages();
}

// 0x00460C60
void ReleaseTemplateResource()
{
	MemoryFree(gTemplateResourceBuffer);
	gTemplateResourceBuffer = 0;
	gTemplateResourceSize = 0;
	gResourcePalette = 0;
}

// Writing 16-bit resources requires RGB555.
#define CHECK_RESOURCE_FORMAT() \
	if (gBitsPerPixel == eImageBitDepthRGB16 && gPixelFormat != eImagePixelFormatRGB555) DebugFatal("Setup", "Creating RES file on non 555 machine")

// 0x00460C80
TImage *LoadUIBBImage()
{
	TImage *image;
	if (!gReadBinaries) {
		if (gBitsPerPixel == eImageBitDepthRGB16) {
			image = CreateTImageWithTGA(gUIBackgroundTGAName, gPixelFormat, 0, 0, 0, 0);
		} else {
			image = CreateSurfaceWithBMP(gUIBackgroundBMPName, gBitsPerPixel, gPixelFormat, 0, 0, kInterfaceCanvasWidth, kInterfaceCanvasHeight, true, false, true);
		}
	} else {
		image = CreateTImage(gScreenClipWidth, gScreenClipHeight, gBitsPerPixel, 0);
		FILE *file;
		if (gBitsPerPixel == eImageBitDepthRGB16) {
			file = FileOpen("uibb.r16", "rb", NULL);
			if (!file) {
				FileFatal("uibb.r16", false);
			}
		} else {
			file = FileOpen("uibb.r8", "rb", NULL);
			if (!file) {
				FileFatal("uibb.r8", false);
			}
		}
		u4 size = filelength(fileno(file));
		FileRead(image->buffer, 1, size, file);
		if (gPixelFormat == eImagePixelFormatRGB565) {
			if (image->bitDepth == eImageBitDepthRGB16) {
				Convert555To565((u4 *)image->buffer, (u4)(image->width * image->height) / 2);
			}
			if (image->palette && image->palette->data) {
				Convert555To565((u4 *)image->palette->data, 128);
			}
		}
		FileClose(file);
	}
	if (gWriteBinaries) {
		CHECK_RESOURCE_FORMAT();
		FILE *file;
		if (gBitsPerPixel == eImageBitDepthRGB16) {
			file = FileOpen("uibb.r16", "wb", NULL);
		} else {
			file = FileOpen("uibb.r8", "wb", NULL);
		}
		if (!file) {
			DebugFatal("LoadTImageResource", "Mouse RES Not Found\n");
		}
		if (gBitsPerPixel == eImageBitDepthRGB16) {
			FileWrite(image->buffer, 1, gScreenClipHeight * gScreenClipWidth * 2, file);
		} else {
			FileWrite(image->buffer, 1, gScreenClipHeight * gScreenClipWidth, file);
		}
		FileClose(file);
	}
	return image;
}

// 0x00460EC0
void LoadUIGraphics()
{
	if (!gReadBinaries) {
		LoadUIData();
		LoadUIButtons();
		LoadUIImages();
	} else {
		ch filename[kResourceNameBytes + 2];
		if (gBitsPerPixel == eImageBitDepthRGB16) {
			sprintf(filename, "ui_%s.r16", GetTextString(GetTextID("language"), true));
		} else {
			sprintf(filename, "ui_%s.r8", GetTextString(GetTextID("language"), true));
		}
		FILE *file = FileOpen(filename, "rb", NULL);
		if (!file) {
			FileFatal(filename, false);
		}
		s4 size = filelength(fileno(file));
		if (gUIRes) {
			DebugFatal("Setup", "Mouse res already loaded");
		}
		gUIRes = (ch *)MemoryAlloc(size, 0);
		FileRead(gUIRes, 1, size, file);
		FileClose(file);
		ch *cursor = gUIRes;
		for (u1 button = 0; button < eSidebarButtonCount; button++) {
			gSidebarButtons[button].x = *(s4 *)cursor;
			cursor += 4;
			gSidebarButtons[button].y = *(s4 *)cursor;
			cursor += 4;
			gSidebarButtons[button].images[eSidebarButtonReady] = SetTImageToResource(&cursor);
			gSidebarButtons[button].images[eSidebarButtonPressed] = SetTImageToResource(&cursor);
			gSidebarButtons[button].images[eSidebarButtonDisabled] = SetTImageToResource(&cursor);
		}
		gPowerBarImages[eDisplayPowerBarBackground] = SetTImageToResource(&cursor);
		gPowerBarImages[eDisplayPowerBarLow] = SetTImageToResource(&cursor);
		gPowerBarImages[eDisplayPowerBarMedium] = SetTImageToResource(&cursor);
		gPowerBarImages[eDisplayPowerBarFull] = SetTImageToResource(&cursor);
		gDisplayWinImage = SetTImageToResource(&cursor);
		gDisplayLoseImage = SetTImageToResource(&cursor);
		gRadarSideImages[0] = SetTImageToResource(&cursor);
		gRadarSideImages[1] = SetTImageToResource(&cursor);
		gRadarSideImages[2] = SetTImageToResource(&cursor);
		gUIImage = SetTImageToResource(&cursor);
	}
	if (gWriteBinaries) {
		CHECK_RESOURCE_FORMAT();
		ch filename[kResourceNameBytes + 2];
		if (gBitsPerPixel == eImageBitDepthRGB16) {
			sprintf(filename, "ui_%s.r16", GetTextString(GetTextID("language"), true));
		} else {
			sprintf(filename, "ui_%s.r8", GetTextString(GetTextID("language"), true));
		}
		FILE *file = FileOpen(filename, "wb", NULL);
		if (!file) {
			DebugFatal("LoadUIGraphics", "UI RES Not Found\n");
		}
		for (u1 button = 0; button < eSidebarButtonCount; button++) {
			FileWrite(&gSidebarButtons[button].x, 1, 4, file);
			FileWrite(&gSidebarButtons[button].y, 1, 4, file);
			AddTImageToResource(file, gSidebarButtons[button].images[eSidebarButtonReady], 0);
			AddTImageToResource(file, gSidebarButtons[button].images[eSidebarButtonPressed], 0);
			AddTImageToResource(file, gSidebarButtons[button].images[eSidebarButtonDisabled], 0);
		}
		AddTImageToResource(file, gPowerBarImages[eDisplayPowerBarBackground], 0);
		AddTImageToResource(file, gPowerBarImages[eDisplayPowerBarLow], 0);
		AddTImageToResource(file, gPowerBarImages[eDisplayPowerBarMedium], 0);
		AddTImageToResource(file, gPowerBarImages[eDisplayPowerBarFull], 0);
		AddTImageToResource(file, gDisplayWinImage, 0);
		AddTImageToResource(file, gDisplayLoseImage, 0);
		AddTImageToResource(file, gRadarSideImages[0], 0);
		AddTImageToResource(file, gRadarSideImages[1], 0);
		AddTImageToResource(file, gRadarSideImages[2], 0);
		AddTImageToResource(file, gUIImage, 0);
		FileClose(file);
	}
}

// 0x004612B0
void ReleaseUIGraphics()
{
	if (!gReadBinaries) {
		FreeSidebarImages();
		FreeRadarImages();
	} else {
		if (!gUIRes) {
			DebugFatal("Setup", "Mouse res not loaded");
		}
		MemoryFree(gUIRes);
		gUIRes = 0;
	}
}

#define READ_UI_VALUE() \
	if (!ReadValueInLine(line, value, 450, &offset)) DebugFatal("LoadUIData", "Invalid data")

// 0x00461300
void LoadUIData()
{
	u4 offset = 0;
	ch value[452];
	ch line[452];
	ch filename[kResourceNameBytes + 2];
	sprintf(filename, "ui_%s.dat", GetTextString(GetTextID("language"), true));
	FILE *file = FileOpen(filename, "rt", NULL);
	if (!file) {
		DebugFatal("LoadUIData", "Cannot open file");
	}
	offset = 0;
	if (!FileGetNextLine(file, line, 450)) {
		DebugFatal("LoadUIData", "Invalid data");
	}
	if (!ReadValueInLine(line, gUIBackgroundTGAName, 450, &offset)) {
		DebugFatal("LoadUIData", "Invalid data");
	}
	if (!ReadValueInLine(line, gUIBackgroundBMPName, 450, &offset)) {
		DebugFatal("LoadUIData", "Invalid data");
	}
	offset = 0;
	if (!FileGetNextLine(file, line, 450)) {
		DebugFatal("LoadUIData", "Invalid data");
	}
	READ_UI_VALUE();
	gTabHeight = ReadValue(value);
	gViewportHeight = gScreenClipHeight - gTabHeight;
	READ_UI_VALUE();
	gSidebarWidth = ReadValue(value);
	gViewportWidth = gScreenClipWidth - gSidebarWidth;
	offset = 0;
	if (!FileGetNextLine(file, line, 450)) {
		DebugFatal("LoadUIData", "Invalid data");
	}
	if (!ReadValueInLine(line, gAtreidesRadarImageName, 450, &offset)) {
		DebugFatal("LoadUIData", "Invalid data");
	}
	if (!ReadValueInLine(line, gHarkonnenRadarImageName, 450, &offset)) {
		DebugFatal("LoadUIData", "Invalid data");
	}
	if (!ReadValueInLine(line, gOrdosRadarImageName, 450, &offset)) {
		DebugFatal("LoadUIData", "Invalid data");
	}
	offset = 0;
	if (!FileGetNextLine(file, line, 450)) {
		DebugFatal("LoadUIData", "Invalid data");
	}
	READ_UI_VALUE();
	gRadarLocationX = ReadValue(value);
	READ_UI_VALUE();
	gRadarLocationY = ReadValue(value);
	for (u4 i = 0; i < eSidebarButtonCount; i++) {
		offset = 0;
		if (!FileGetNextLine(file, line, 450)) {
			DebugFatal("LoadUIData", "Invalid data");
		}
		if (!ReadValueInLine(line, gSidebarImageNames[i], 450, &offset)) {
			DebugFatal("LoadUIData", "Invalid data");
		}
		READ_UI_VALUE();
		gSidebarButtons[i].x = ReadValue(value);
		READ_UI_VALUE();
		gSidebarButtons[i].y = ReadValue(value);
	}
	offset = 0;
	if (!FileGetNextLine(file, line, 450)) {
		DebugFatal("LoadUIData", "Invalid data");
	}
	READ_UI_VALUE();
	gSidebarIconCount = ReadValue(value);
	offset = 0;
	if (!FileGetNextLine(file, line, 450)) {
		DebugFatal("LoadUIData", "Invalid data");
	}
	READ_UI_VALUE();
	gSidebarIconWidth = ReadValue(value);
	READ_UI_VALUE();
	gSidebarIconImageHeight = ReadValue(value);
	READ_UI_VALUE();
	gSidebarIconRowSpacing = ReadValue(value);
	offset = 0;
	if (!FileGetNextLine(file, line, 450)) {
		DebugFatal("LoadUIData", "Invalid data");
	}
	READ_UI_VALUE();
	gSidebarStrip1X = ReadValue(value);
	READ_UI_VALUE();
	gSidebarStrip1Y = ReadValue(value);
	offset = 0;
	if (!FileGetNextLine(file, line, 450)) {
		DebugFatal("LoadUIData", "Invalid data");
	}
	READ_UI_VALUE();
	gSidebarStrip2X = ReadValue(value);
	READ_UI_VALUE();
	gSidebarStrip2Y = ReadValue(value);
	offset = 0;
	if (!FileGetNextLine(file, line, 450)) {
		DebugFatal("LoadUIData", "Invalid data");
	}
	READ_UI_VALUE();
	gPowerBarX = ReadValue(value);
	READ_UI_VALUE();
	gPowerBarY = ReadValue(value);
	offset = 0;
	if (!FileGetNextLine(file, line, 450)) {
		DebugFatal("LoadUIData", "Invalid data");
	}
	READ_UI_VALUE();
	gCreditsTextXPos = ReadValue(value);
	READ_UI_VALUE();
	gCreditsTextYPos = ReadValue(value);
	FileClose(file);
}

// 0x00461C00
void SetupPaletteColors()
{
	for (u1 side = 0; side < kMaxSides; side++) {
		if (gIsNetworkGame || gGameType == GameTypeSkirmish) {
			gSideColourIDs[side] = gOrderQueue[side].colourId;
		} else {
			gSideColourIDs[side] = side;
		}
		for (u1 shade = 0; shade < ARRAY_SIZE(gColoursBinPalette[side]); shade++) {
			if (gBitsPerPixel == eImageBitDepthIndexed8) {
				u2 color = gColoursBinPalette[side][shade];
				u1 red;
				u1 green;
				if (gColourTablesPixelFormat == eImagePixelFormatRGB555) {
					red = ((color >> kImageRGB555RedShift) & kImageChannel5Mask) << 1;
					green = ((color >> kImageRGB555GreenShift) & kImageChannel5Mask) << 1;
				} else {
					red = ((color >> kImageRGB565RedShift) & kImageChannel5Mask) << 1;
					green = ((color >> kImageRGB565GreenUpper5Shift) & kImageChannel5Mask) << 1;
				}
				gImagePalette[(side * kShadesPerSide + shade + kSidePaletteStart) * kImagePaletteChannels] = red;
				gImagePalette[(side * kShadesPerSide + shade + kSidePaletteStart) * kImagePaletteChannels + 1] = green;
				gImagePalette[(side * kShadesPerSide + shade + kSidePaletteStart) * kImagePaletteChannels + 2] = (color & kImageChannel5Mask) << 1;
			}
		}
	}
}

// 0x00461D10
void GetColourTables()
{
	gColourTablesPixelFormat = gPixelFormat;
	if (gReadBinaries) {
		FILE *file = FileOpen("bin\\Colours.bin", "rb", NULL);
		if (!file) {
			FileFatal("bin\\Colours.bin", false);
			return;
		}
		FileRead(gColoursBinPalette, 1, sizeof(gColoursBinPalette), file);
		FileClose(file);
		u4 *colors = (u4 *)gColoursBinPalette;
		if (gPixelFormat == eImagePixelFormatRGB565) {
			for (s4 count = 0; count < 64; count++) {
                *colors = (*colors & kResourcePixelShiftMask) << 1 | *colors & kResourcePixelPreserveMask;
				colors++;
			}
		}
	} else {
		FILE *file = FileOpen("colours.txt", "rb", NULL);
		if (!file) DebugFatal("GetColourTables", "Cannot open file");
		RGBQUAD color;
		color.rgbReserved = 0;
		u2 *entry = gColoursBinPalette[0];
		for (s4 row = 0; row < kMaxSides; row++) {
			for (s4 column = 0; column < kShadesPerSide; column++) {
				s4 red;
				s4 green;
				s4 blue;
				fscanf(file, " %d %d %d ", &red, &green, &blue);
				color.rgbBlue = blue;
				color.rgbGreen = green;
				color.rgbRed = red;
				gColourTablesPixelFormat = gPixelFormat;
                *entry++ = RGB24ToRGB16(gPixelFormat, color);
			}
		}
		FileClose(file);
		if (gWriteBinaries) {
			file = FileOpen("bin\\Colours.bin", "wb", NULL);
			if (file) {
				FileWrite(gColoursBinPalette, 1, sizeof(gColoursBinPalette), file);
				FileClose(file);
			}
		}
	}
}

// 0x00461EA0
void LoadUIImages()
{
	gRadarSideImages[0] = CreateSurfaceWithBMP(gAtreidesRadarImageName, eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, true, false, true);
	gRadarSideImages[1] = CreateSurfaceWithBMP(gHarkonnenRadarImageName, eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, true, false, true);
	gRadarSideImages[2] = CreateSurfaceWithBMP(gOrdosRadarImageName, eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, true, false, true);
	gUIImage = CreateSurfaceWithBMP(gUIBackgroundBMPName, eImageBitDepthIndexed8, gPixelFormat, gRadarLocationX, gRadarLocationY,
		gRadarSideImages[0]->width, gRadarSideImages[0]->height, true, false, true);
}

// 0x00461F60
void SetupRadarMap()
{
	gRadarRevealedMap = CreateTImage(gGameMap.width, gGameMap.height, gBitsPerPixel, "SetupRadarMap");
	gRadarUnshroudedMap = CreateTImage(gGameMap.width, gGameMap.height, gBitsPerPixel, "SetupRadarMap");
}

// 0x00461FB0
void SetupRadarColors()
{
	if (gBitsPerPixel == eImageBitDepthRGB16) {
		for (u1 side = 0; side < kMaxSides; side++) {
			u2 color = gColoursBinPalette[gSideColourIDs[side]][kRadarSideShade];
			gRadarSideColors16[side] = color;
		}
	}
	else {
		for (u1 side = 0; side < kMaxSides; side++) {
			gRadarSideColors8[side] = gSideColourIDs[side] * kShadesPerSide + kSidePaletteStart + kRadarSideShade;
		}
	}
}

// 0x00462010
void SetPixelOnRadar8(u1 x, u1 y, u1 color)
{
	if (x >= gRadarUnshroudedMap->width || y >= gRadarUnshroudedMap->height) {
		DebugFatal("SetPixelOnRadar8", "Invalid coord");
	}
	gRadarUnshroudedMap->buffer[y * gGameMap.width + x] = color;
	u1 *pixel = gRadarRevealedMap->buffer + y * gGameMap.width + x;
	if (!gGameMap.map[gCellRows[y] + x].shroudIndex) {
        *pixel = color;
	}
}

// 0x004620B0
void SetPixelOnRadar16(u1 x, u1 y, u2 color)
{
	if (x >= gRadarUnshroudedMap->width || y >= gRadarUnshroudedMap->height) {
		DebugFatal("SetPixelOnRadar16", "Invalid coord");
	}
	((u2 *)gRadarUnshroudedMap->buffer)[y * gGameMap.width + x] = color;
	u2 *pixel = (u2 *)gRadarRevealedMap->buffer + y * gGameMap.width + x;
	if (*pixel != (u2)gColorBlack16) {
        *pixel = color;
	}
}

// 0x00462140
void GenerateRadarMap()
{
	ClearTImage(gRadarRevealedMap, 0, 0);
	if (gBitsPerPixel == eImageBitDepthRGB16) {
		u2 *pixel16 = (u2 *)gRadarUnshroudedMap->buffer;
		for (s4 y = 0; y < gGameMap.height; y++) {
			for (s4 x = 0; x < gGameMap.width; x++) {
				u4 flags = gGameMap.map[gCellRows[y] + x].flags;
				if (flags & CFLAGS_HASBUILDING) *pixel16 = gRadarSideColors16[flags & kMapCellSideMask];
				else if (flags & kMapCellSpiceMask) *pixel16 = gRadarSpiceColor16;
				else if (flags & CFLAGS_SAND) *pixel16 = gRadarSandColor16;
				else if (flags & CFLAGS_DRIVEABLE) *pixel16 = gRadarDriveOnColor16;
				else *pixel16 = gRadarNotDriveOnColor16;
				pixel16++;
			}
		}
	} else {
		u1 *pixel8 = gRadarUnshroudedMap->buffer;
		for (s4 y = 0; y < gGameMap.height; y++) {
			for (s4 x = 0; x < gGameMap.width; x++) {
				u4 flags = gGameMap.map[gCellRows[y] + x].flags;
				if (flags & CFLAGS_HASBUILDING) *pixel8 = gRadarSideColors8[flags & kMapCellSideMask];
				else if (flags & kMapCellSpiceMask) *pixel8 = gRadarSpiceColor8;
				else if (flags & CFLAGS_SAND) *pixel8 = gRadarSandColor8;
				else if (flags & CFLAGS_DRIVEABLE) *pixel8 = gRadarDriveOnColor8;
				else *pixel8 = gRadarNotDriveOnColor8;
				pixel8++;
			}
		}
	}
}

// 0x00462290
void LoadSelectionImages()
{
	ch filename[80];
	s4 width;
	s4 height;
	for (u1 index = 0; index < ARRAY_SIZE(gTemplateBarImages); index++) {
		wsprintfA(filename, "select\\bar%d.bmp", index);
		GetBMPData(filename, &width, &height, 0);
		gTemplateBarImages[index] = CreateSurfaceWithBMP(filename, eImageBitDepthIndexed8, gPixelFormat, 0, 0, width, height, true, false, true);
	}
	gSelectionTopLeftImage = CropTImage(CreateSurfaceWithBMP("select\\sel_tl.bmp", eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, true, false, true), 0);
	gSelectionTopRightImage = CropTImage(CreateSurfaceWithBMP("select\\sel_tr.bmp", eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, true, false, true), 0);
	gSelectionBottomLeftImage = CropTImage(CreateSurfaceWithBMP("select\\sel_bl.bmp", eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, true, false, true), 0);
	gSelectionBottomRightImage = CropTImage(CreateSurfaceWithBMP("select\\sel_br.bmp", eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, true, false, true), 0);
	for (index = 0; index < ARRAY_SIZE(gTemplateBlobImages); index++) {
		wsprintfA(filename, "select\\blob%d.bmp", index);
		GetBMPData(filename, &width, &height, 0);
		gTemplateBlobImages[index] = CreateSurfaceWithBMP(filename, eImageBitDepthIndexed8, gPixelFormat, 0, 0, width, height, true, false, true);
	}
	for (index = 0; index < ARRAY_SIZE(gTemplateNumberImages); index++) {
		wsprintfA(filename, "num%d.bmp", index);
		GetBMPData(filename, &width, &height, 0);
		gTemplateNumberImages[index] = CreateSurfaceWithBMP(filename, eImageBitDepthIndexed8, gPixelFormat, 0, 0, width, height, true, false, true);
	}
	for (index = 0; index < ARRAY_SIZE(gCreditNumberImages); index++) {
		gCreditNumberImages[index] = CreateSurfaceWithBMP("select\\UI_0to9.bmp", eImageBitDepthIndexed8, gPixelFormat, index * 10, 0, 10, 14, true, true, true);
	}
	wsprintfA(filename, "stealth.bmp");
	for (index = 0; index < ARRAY_SIZE(gTemplateStealthImages); index++) {
		gTemplateStealthImages[index] = CreateSurfaceWithBMP(filename, eImageBitDepthIndexed8, gPixelFormat, index * 64, 0, 64, 64, false, false, true);
	}
	wsprintfA(filename, "unstealt.bmp");
	for (index = 0; index < ARRAY_SIZE(gTemplateUnstealthImages); index++) {
		gTemplateUnstealthImages[index] = CreateSurfaceWithBMP(filename, eImageBitDepthIndexed8, gPixelFormat, index * 64, 0, 64, 64, false, false, true);
	}
	for (index = 0; index < 4; index++) {
		u1 base = index * 4;
		u1 next = base + 4;
		u1 *first = gTemplateStealthImages[base]->buffer;
		u1 *last = gTemplateStealthImages[next % 16]->buffer;
		for (u1 frame = base; frame < next; frame++) {
			u1 *dest = gTemplateStealthImages[frame]->buffer;
			for (s4 y = 0; y < 64; y++) {
				u1 *firstRow = first + y * 64;
				u1 *lastRow = last + y * 64;
				u1 *destRow = dest + y * 64;
				for (s4 x = 0; x < 64; x++) {
					destRow[x] = firstRow[x] + (lastRow[x] - firstRow[x]) * (frame - base) / 4;
				}
			}
		}
	}
}

// 0x004626A0
void LoadMouse(const ch *filename, const ch *allocationName)
{
	ch *cursor;
	if (!gReadBinaries) {
		for (s4 bank = 0; bank < 33; bank++) {
			for (s4 frame = 0; frame < 8; frame++) {
				gMouseImages[bank][frame] = CreateSurfaceWithBMP("mouse48.bmp", eImageBitDepthIndexed8, gPixelFormat, frame * 48, bank * 48, 48, 48, true, false, true);
				gMouseImages[bank][frame] = CropTImage(gMouseImages[bank][frame], 0);
			}
		}
		gMouseSavedImage = CreateTImage(48, 48, gBitsPerPixel, allocationName);
		ClearTImage(gMouseSavedImage, 0, 0);
	} else {
		FILE *file;
		if (gBitsPerPixel == eImageBitDepthRGB16) {
			file = FileOpen("mouse.r16", "rb", NULL);
			if (!file) {
				FileFatal("mouse.r16", false);
			}
		} else {
			file = FileOpen("mouse.r8", "rb", NULL);
			if (!file) {
				FileFatal("mouse.r8", false);
			}
		}
		s4 size = filelength(fileno(file));
		if (gMouseRes) {
			DebugFatal("Setup", "Mouse res already loaded");
		}
		gMouseRes = (ch *)MemoryAlloc(size, 0);
		FileRead(gMouseRes, 1, size, file);
		FileClose(file);
		cursor = gMouseRes;
		for (s4 bank = 0; bank < 33; bank++) {
			for (s4 frame = 0; frame < 8; frame++) {
				gMouseImages[bank][frame] = SetTImageToResource(&cursor);
			}
		}
		gMouseSavedImage = SetTImageToResource(&cursor);
	}
	if (gWriteBinaries) {
		CHECK_RESOURCE_FORMAT();
		FILE *file;
		if (gBitsPerPixel == eImageBitDepthRGB16) {
			file = FileOpen("mouse.r16", "wb", NULL);
		} else {
			file = FileOpen("mouse.r8", "wb", NULL);
		}
		if (!file) {
			DebugFatal("LoadTImageResource", "Mouse RES Not Found\n");
		}
		for (s4 bank = 0; bank < 33; bank++) {
			for (s4 frame = 0; frame < 8; frame++) {
				AddTImageToResource(file, gMouseImages[bank][frame], 0);
			}
		}
		AddTImageToResource(file, gMouseSavedImage, 0);
		FileClose(file);
	}
}

// 0x004628E0
void LoadUIButtons()
{
	s4 width;
	s4 height;
	ch text[200];
	ch language[200];
	for (u1 index = 0; index < eSidebarButtonCount; index++) {
		GetBMPData(gSidebarImageNames[index], &width, &height, 0);
		width /= 2;
		gSidebarButtons[index].images[eSidebarButtonReady] = CreateSurfaceWithBMP(gSidebarImageNames[index], eImageBitDepthIndexed8, gPixelFormat, 0, 0, width, height, true, true, true);
		gSidebarButtons[index].images[eSidebarButtonPressed] = CreateSurfaceWithBMP(gSidebarImageNames[index], eImageBitDepthIndexed8, gPixelFormat, width, 0, width, height, true, true, true);
		if (gBitsPerPixel == eImageBitDepthRGB16) {
			gSidebarButtons[index].images[eSidebarButtonDisabled] = CreateTImageWithTGA(gUIBackgroundTGAName, gPixelFormat, gSidebarButtons[index].x, gSidebarButtons[index].y, width, height);
		} else {
			gSidebarButtons[index].images[eSidebarButtonDisabled] = CreateSurfaceWithBMP(gUIBackgroundBMPName, eImageBitDepthIndexed8, gPixelFormat, gSidebarButtons[index].x, gSidebarButtons[index].y, width, height, true, true, true);
		}
	}
	if (gBitsPerPixel == eImageBitDepthRGB16) {
		gPowerBarImages[eDisplayPowerBarLow] = CreateTImageWithTGA("powerr.tga", gPixelFormat, 0, 0, 0, 0);
		gPowerBarImages[eDisplayPowerBarMedium] = CreateTImageWithTGA("powery.tga", gPixelFormat, 0, 0, 0, 0);
		gPowerBarImages[eDisplayPowerBarFull] = CreateTImageWithTGA("powerg.tga", gPixelFormat, 0, 0, 0, 0);
		gPowerBarImages[eDisplayPowerBarBackground] = CreateTImageWithTGA(gUIBackgroundTGAName, gPixelFormat, gPowerBarX, gPowerBarY,
			gPowerBarImages[eDisplayPowerBarLow]->width, gPowerBarImages[eDisplayPowerBarLow]->height);
	} else {
		gPowerBarImages[eDisplayPowerBarLow] = CreateSurfaceWithBMP("powerr.bmp", eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, true, false, true);
		gPowerBarImages[eDisplayPowerBarMedium] = CreateSurfaceWithBMP("powery.bmp", eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, true, false, true);
		gPowerBarImages[eDisplayPowerBarFull] = CreateSurfaceWithBMP("powerg.bmp", eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, true, false, true);
		gPowerBarImages[eDisplayPowerBarBackground] = CreateSurfaceWithBMP(gUIBackgroundBMPName, eImageBitDepthIndexed8, gPixelFormat, gPowerBarX, gPowerBarY,
			gPowerBarImages[eDisplayPowerBarLow]->width, gPowerBarImages[eDisplayPowerBarLow]->height, true, false, true);
	}
	if (gPowerBarImages[eDisplayPowerBarBackground]->height != 200) {
		DebugFatal("LoadUIButtons", "Require the powerbar graphics to be 200 high");
	}
	wsprintfA(language, "%s", GetTextString(GetTextID("language"), true));
	wsprintfA(text, "missac%c.bmp", language[0]);
	gDisplayWinImage = CropTImage(CreateSurfaceWithBMP(text, eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, true, true, true), 0);
	wsprintfA(text, "missf%c.bmp", language[0]);
	gDisplayLoseImage = CropTImage(CreateSurfaceWithBMP(text, eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, true, true, true), 0);
}

// 0x00462C20
void LoadTImageResource(ch *name)
{
	FILE *file = FileOpen(name, "wb", NULL);
	if (!file) {
		DebugFatal("LoadTImageResource", "File %s Not Found\n", name);
	}
	for (u4 i = 0; i < kTilesetResourceCount; i++) {
		AddTImageToResource(file, gTilesetResource[i], 0);
	}
	FileClose(file);
}

// 0x00462C80
TImage *ReadResource(ch *name)
{
	FILE *file = FileOpen(name, "rb", NULL);
	if (!file) {
		FileFatal(name, false);
	}
	s4 size = filelength(fileno(file));
	gResourceFileBuffer = (ch *)MemoryAlloc(size, 0);
	FileRead(gResourceFileBuffer, 1, size, file);
	FileClose(file);
	ch *cursor = gResourceFileBuffer;
	TImage *result;
	for (u4 index = 0; index < kTilesetResourceCount; index++) {
		result = SetTImageToResource(&cursor);
		gTilesetResource[index] = result;
	}
	return result;
}

// 0x00462D10
void LoadTilesetResource(const ch *name)
{
	ch filename[80];
	s4 width;
	s4 height;
	if (gBitsPerPixel == eImageBitDepthIndexed8) {
		if (!gReadBinaries) {
			wsprintfA(filename, "%s.bmp", name);
			GetBMPData(filename, &width, &height, 0);
			u4 columns = width / kMapTilePixels;
			for (u4 tile = 0; tile < kTilesetResourceCount; tile++) {
				gTilesetResource[tile] = CreateSurfaceWithBMP(filename, gBitsPerPixel, gPixelFormat, kMapTilePixels * (tile % columns),
					kMapTilePixels * (tile / columns), kMapTilePixels, kMapTilePixels, true, false, false);
			}
		}
		if (gWriteBinaries) {
			CHECK_RESOURCE_FORMAT();
			wsprintfA(filename, "%s.r8", name);
			LoadTImageResource(filename);
		}
		if (gReadBinaries) {
			wsprintfA(filename, "%s.r8", name);
			ReadResource(filename);
		}
	}
	else {
		if (!gReadBinaries) {
			wsprintfA(filename, "%s.bmp", name);
			GetBMPData(filename, &width, &height, 0);
			wsprintfA(filename, "%s.tga", name);
			u4 columns = width / kMapTilePixels;
			for (u4 tile = 0; tile < kTilesetResourceCount; tile++) {
				gTilesetResource[tile] = CreateTImageWithTGA(filename, gPixelFormat, kMapTilePixels * (tile % columns), kMapTilePixels * (tile / columns), kMapTilePixels, kMapTilePixels);
				if (gDoAdjustPalette) {
					AdjustPalette((u2 *)gTilesetResource[tile]->buffer, gTilesetResource[tile]->width * gTilesetResource[tile]->height);
				}
			}
		}
		if (gWriteBinaries) {
			CHECK_RESOURCE_FORMAT();
			wsprintfA(filename, "%s.r16", name);
			LoadTImageResource(filename);
		}
		if (gReadBinaries) {
#if DUNE_PATCH <= 103
			wsprintfA(filename, "%s.r16", name);
			ReadResource(filename);
#else
			if (strcmpi(name, "bloxxmas")) {
				wsprintfA(filename, "%s.r16", name);
				ReadResource(filename);
			}
			else {
				wsprintfA(filename, "%s.r8", name);
				ReadResource(filename);
				if (!gImagePalette) {
					gImagePalette = (u1 *)MemoryAlloc(kImagePaletteEntryCount * kImagePaletteChannels, NULL);
					ReadPalette();
				}
				TImagePalette *palette = AllocTImagePalette(kImagePaletteEntryCount * sizeof(u2));
				RGBQUAD color;
				for (s4 cindex = 0; cindex < kImagePaletteEntryCount; cindex++) {
					color.rgbRed = gImagePalette[cindex * kImagePaletteChannels] << kImagePaletteToRGB8Shift;
					color.rgbGreen = gImagePalette[cindex * kImagePaletteChannels + 1] << kImagePaletteToRGB8Shift;
					color.rgbBlue = gImagePalette[cindex * kImagePaletteChannels + 2] << kImagePaletteToRGB8Shift;
					((u2 *)palette->data)[cindex] = RGB24ToRGB16(gPixelFormat, color);
				}
				ch *buffer = (ch *)MemoryAlloc(kTilesetResourceCount * (1 + sizeof(TImage) + kMapTilePixels * kMapTilePixels * sizeof(u2)), 0);
				ch *cursor = buffer;
				for (u4 index = 0; index < kTilesetResourceCount; index++) {
					TImage *converted = CreateTImage(kMapTilePixels, kMapTilePixels, eImageBitDepthRGB16, NULL);
					gTilesetResource[index]->palette = palette;
					BlitTImage(converted, 0, 0, gTilesetResource[index], 0, 0, 0);
					memcpy(cursor, converted, sizeof(*converted));
					gTilesetResource[index] = (TImage *)cursor;
					cursor += sizeof(TImage);
					memcpy(cursor, converted->buffer, kMapTilePixels * kMapTilePixels * sizeof(u2));
					gTilesetResource[index]->buffer = (u1 *)cursor;
					cursor += kMapTilePixels * kMapTilePixels * sizeof(u2);
					FreeTImage(converted);
				}
				MemoryFree(palette->data);
				MemoryFree(palette);
				MemoryFree(gResourceFileBuffer);
				gResourceFileBuffer = buffer;
				MemoryFree(gImagePalette);
				gImagePalette = 0;
			}
#endif
		}
	}
}

// 0x00463130
s4 ReadValue(ch *string)
{
	if (!strcmp(string, "YES") || !strcmp(string, "TRUE")) {
		return 1;
	}
	if (!strcmp(string, "NO") || !strcmp(string, "FALSE")) {
		return 0;
	}
	return atoi(string);
}

// 0x00463240
float ReadFloat(ch *buffer)
{
	/// #BUG sscanf writes into the pointer slot; on failure the result is the pointer bits, not zero.
	sscanf(buffer, "%f", &buffer);
	return *(float *)&buffer;
}

// 0x00463260
bf ReadValueInLine(ch *line, ch *token, u4 length, u4 *offset)
{
	s4 written = 0;
	ch character;
	if (*offset >= length) {
		DebugFatal("SETUP.CPP", "Reading past end of array");
	}
	if (!line[*offset]) {
		return false;
	}
	do {
		if (*offset >= length) {
			DebugFatal("SETUP.CPP", "Reading past end of array");
		}
		character = toupper(line[(*offset)++]);
	}
	while ((character == ' ' || character == '\t' || character == ',') && *offset < length);

	if (character == '"') {
		/// #BUG A long quoted value can overrun the token buffer.
		do {
			character = toupper(line[(*offset)++]);
			token[written++] = character;
		}
		while (character != '"' && character && character != '\n');
		token[written - 1] = 0;
		if (!character) {
			return false;
		}
	}
	else {
		if (length <= 0) {
			DebugFatal("Setup.cpp", "Marker out of range");
		}
		token[0] = character;
		u4 tokenWritten = 1;
		do {
			if (tokenWritten >= length) {
				DebugFatal("SETUP.CPP", "Writing past end of array");
			}
			character = toupper(line[(*offset)++]);
			token[tokenWritten++] = character;
		}
		while (character != ' ' && character != ',' && character != '\t' && character != '\n' && character);
		token[tokenWritten - 1] = 0;
		/// #BUG A final token without a delimiter is copied but reported missing, also in WriteMessageToBuffer.
		if (!character) {
			return false;
		}
	}
	return strlen(token) ? true : false;
}

// 0x004633B0
bf WriteMessageToBuffer(ch *line, ch *messageText, u4 length, u4 *offset)
{
	u4 written = 0;
	ch character;
	if (!line[*offset]) {
		return false;
	}
	do {
		if (*offset > length) {
			DebugFatal("SETUP.CPP", "Reading past end of array");
		}
		character = toupper(line[(*offset)++]);
	}
	while ((character == ' ' || character == '\t' || character == ',') && *offset < length);

	if (character == '"') {
		/// #BUG Long quoted messages can overrun the output buffer.
		do {
			character = line[*offset];
			messageText[written++] = character;
			(*offset)++;
		}
		while (character != '"' && character && character != '\n');
		messageText[written - 1] = 0;
		if (!character) {
			return false;
		}
	}
	else {
		messageText[0] = character;
		written = 1;
		do {
			/// #BUG At written == length the next character lands one byte past the buffer.
			if (written > length) {
				DebugFatal("SETUP.CPP", "Writing past end of array");
			}
			character = line[*offset];
			messageText[written++] = character;
			(*offset)++;
		}
		while (character != ' ' && character != ',' && character != '\t' && character != '\n' && character);
		messageText[written - 1] = 0;
		if (!character) {
			return false;
		}
	}
	if (strlen(messageText) == 0) {
		return false;
	}
	return true;
}

// Returns from the reader when the line ends early.
#define READ_VALUE() \
	if (!ReadValueInLine(line, value, 450, &offset)) return eSetupReadFailure

// 0x004634A0
u1 ReadAnimations(ch *name, ch *filename, s4 *width, s4 *height, u4 *frameCount,
	FILE *file, ch *artOption, ch *dataImageName, s4 *flags)
{
	u4 offset = 0;
	ch line[452];
	ch value[452];
	if (!FileGetNextLine(file, line, 450)) {
		return eSetupReadEndOfFile;
	}
	if (!ReadValueInLine(line, name, 450, &offset)) {
		return eSetupReadFailure;
	}
	if (!ReadValueInLine(line, filename, 450, &offset)) {
		return eSetupReadFailure;
	}
	READ_VALUE();
    *width = ReadValue(value);
	READ_VALUE();
    *height = ReadValue(value);
	if (!ReadValueInLine(line, value, 450, &offset)) {
        *frameCount = 1;
	} else {
        *frameCount = ReadValue(value);
	}
	/// #BUG A long art option can overflow the 200-byte buffer used for units and explosions.
	if (artOption && !ReadValueInLine(line, artOption, 450, &offset)) {
		return eSetupReadFailure;
	}
	if (dataImageName && !ReadValueInLine(line, dataImageName, 450, &offset)) {
		return eSetupReadFailure;
	}
	if (flags) {
		READ_VALUE();
        *flags = ReadValue(value);
	}
	return eSetupReadSuccess;
}

// 0x004636B0
u1 ReadLinkText(ch *unitName, ch *baseName, ch *turretName, ch *iconName, ch *primaryBulletName, ch *secondaryBulletName,
	ch *buildupName, u1 *buildupFrameCount, u1 *buildupFramesToShow, ch *animationName,
	u1 *animationFrameCount, u1 *animationFlags, u1 *animationSpeed, FILE *file)
{
	u4 offset = 0;
	ch line[452];
	ch value[452];
	if (!FileGetNextLine(file, line, 450)) {
		return eSetupReadFailure;
	}
	if (!ReadValueInLine(line, unitName, 450, &offset)) {
		return eSetupReadFailure;
	}
	if (!ReadValueInLine(line, baseName, 450, &offset)) {
		return eSetupReadFailure;
	}
	if (!ReadValueInLine(line, turretName, 450, &offset)) {
		return eSetupReadFailure;
	}
	if (!ReadValueInLine(line, iconName, 450, &offset)) {
		return eSetupReadFailure;
	}
	if (!ReadValueInLine(line, primaryBulletName, 450, &offset)) {
		return eSetupReadFailure;
	}
	if (!ReadValueInLine(line, secondaryBulletName, 450, &offset)) {
		return eSetupReadFailure;
	}
	if (!ReadValueInLine(line, buildupName, 450, &offset)) {
		return eSetupReadFailure;
	}
	READ_VALUE();
    *buildupFrameCount = ReadValue(value);
	READ_VALUE();
    *buildupFramesToShow = ReadValue(value);
	if (!ReadValueInLine(line, animationName, 450, &offset)) {
		return eSetupReadFailure;
	}
	READ_VALUE();
    *animationFrameCount = ReadValue(value);
	READ_VALUE();
    *animationFlags = ReadValue(value);
	READ_VALUE();
    *animationSpeed = ReadValue(value);
	return eSetupReadSuccess;
}

// 0x00463990
u1 ReadUnitAttributes(ch *name, ch *typeName, ch *firstPrerequisiteName, ch *secondPrerequisiteName,
	TUnitTemplateAttributes *attributes, FILE *file)
{
	u4 offset = 0;
	ch value[452];
	ch line[452];
	attributes->flags = 0;
	if (!FileGetNextLine(file, line, 450)) {
		return eSetupReadEndOfFile;
	}
	if (!ReadValueInLine(line, name, 450, &offset)) {
		return eSetupReadFailure;
	}
	if (strstr(name, "HARVESTER")) {
		attributes->behavior = eUnitBehaviorHarvester;
	} else if (strstr(name, "CARRYALL")) {
		attributes->behavior = eUnitBehaviorCarryall;
	} else if (strstr(name, "ENGINEER")) {
		attributes->behavior = eUnitBehaviorEngineer;
	} else if (strstr(name, "SABOTEUR")) {
		attributes->behavior = eUnitBehaviorSaboteur;
	} else if (strstr(name, "SANDWORM")) {
		attributes->behavior = eUnitBehaviorSandworm;
	} else if (strstr(name, "MCV")) {
		attributes->behavior = eUnitBehaviorMCV;
	} else if (strstr(name, "DEVASTATOR")) {
		attributes->behavior = eUnitBehaviorDevastator;
	} else if (strstr(name, "FRIGATE")) {
		attributes->behavior = eUnitBehaviorFrigate;
	} else if (strstr(name, "ORNITHOPTER")) {
		attributes->behavior = eUnitBehaviorOrnithopter;
	} else if (strstr(name, "DEATH HAND")) {
		attributes->behavior = eUnitBehaviorDeathHand;
	} else if (strstr(name, "SARDAUKAR")) {
		attributes->behavior = eUnitBehaviorSardaukar;
	} else if (strstr(name, "FREMEN")) {
		attributes->behavior = eUnitBehaviorFremen;
	} else if (strstr(name, "FR Non Stealth")) {
		/// #BUG The upper-case name cannot match the mixed-case text, so this test misses non-stealth Fremen.
		attributes->behavior = eUnitBehaviorFremenNonStealth;
	} else if (strstr(name, "THUMPER")) {
		attributes->behavior = eUnitBehaviorThumper;
	} else if (strstr(name, "BIRD")) {
		attributes->behavior = eUnitBehaviorBird;
	} else if (strstr(name, "Deviator")) {
		/// #BUG The upper-case name cannot match the mixed-case text, so a Deviator can get ordinary behaviour.
		attributes->behavior = eUnitBehaviorDeviator;
	} else {
		attributes->behavior = eUnitBehaviorOrdinary;
	}
	if (!ReadValueInLine(line, typeName, 450, &offset)) {
		return eSetupReadFailure;
	}
	READ_VALUE();
	attributes->houseMask = BuildHouseBits(value);
	READ_VALUE();
	attributes->armour = GetTypeIndex(value, gArmourNames[0], gArmourCount, kTemplateNameBytes);
	if (attributes->armour == gArmourCount) {
		DebugFatal("Setup.cpp", "Unknown armour type [%s]", value);
	}
	READ_VALUE();
	attributes->hitPoints = ReadValue(value);
	READ_VALUE();
	attributes->speed = ReadValue(value) * kTemplateSpeedScale;
	READ_VALUE();
	attributes->barrelTurningSpeed = attributes->turningSpeed = ReadValue(value);
	READ_VALUE();
	attributes->rateOfFire = ReadValue(value);
	READ_VALUE();
	attributes->shroudRadius = ReadValue(value);
	if (attributes->shroudRadius >= 8) {
		DebugFatal("SETUP.CPP", "View distance out of range");
	}
	READ_VALUE();
	attributes->hasBarrel = ReadValue(value);
	READ_VALUE();
	attributes->cost = ReadValue(value);
	READ_VALUE();
	attributes->productionRate = ReadValue(value);
	READ_VALUE();
	attributes->techLevel = ReadValue(value);
	READ_VALUE();
	attributes->starportable = ReadValue(value);
	if (!ReadValueInLine(line, firstPrerequisiteName, 450, &offset)) {
		return eSetupReadFailure;
	}
	ReadValue(firstPrerequisiteName);
	READ_VALUE();
	attributes->firstHouseMask = BuildHouseBits(value);
	if (!ReadValueInLine(line, secondPrerequisiteName, 450, &offset)) {
		return eSetupReadFailure;
	}
	ReadValue(secondPrerequisiteName);
	READ_VALUE();
	attributes->firstUpgradeLevel = ReadValue(value);
	READ_VALUE();
	attributes->isInfantry = ReadValue(value);
	READ_VALUE();
	attributes->unknown002E = ReadValue(value);
	READ_VALUE();
	s4 index;
	if (!strcmpi(value, "NONE")) {
		index = -1;
	} else {
		index = GetTypeIndex(value, gExplosionTemplateNames[0], kMaxAllowableExplosionTypes, kTemplateNameBytes);
		/// #BUG The check is equality, although the diagnostic says >=.
		if (index == gExplosionTypeNum) {
			DebugFatal("ReadBulletAttributes", "index >= gExplosionTypeNum");
		}
	}
	attributes->impactExplosion = index;
	READ_VALUE();
	attributes->unknown0034 = ReadValue(value);
	READ_VALUE();
	attributes->canCrush = ReadValue(value);
	READ_VALUE();
	attributes->healthBarSize = ReadValue(value);
	READ_VALUE();
	attributes->muzzleRadius = ReadValue(value);
	READ_VALUE();
	if (ReadValue(value)) {
		attributes->flags |= UTFLAGS_FIXEDBARREL;
	} else if (attributes->barrelTurningSpeed > 0) {
		attributes->barrelTurningSpeed--;
	}
	if (attributes->behavior == eUnitBehaviorSaboteur) {
		attributes->responsePriority = eUnitVoiceFamilySaboteur;
		for (s4 house = 0; house < 3; house++) {
			attributes->reportingSounds[house][0] = GetSampleID("S_OR_SAB_REP1");
			attributes->reportingSounds[house][1] = GetSampleID("S_OR_SAB_REP2");
			attributes->reportingSounds[house][2] = GetSampleID("S_OR_SAB_REP3");
			attributes->confirmationSounds[house][0] = GetSampleID("S_OR_SAB_CON1");
			attributes->confirmationSounds[house][1] = GetSampleID("S_OR_SAB_CON2");
			attributes->confirmationSounds[house][2] = GetSampleID("S_OR_SAB_CON3");
		}
	} else if (attributes->behavior == eUnitBehaviorEngineer) {
		attributes->responsePriority = eUnitVoiceFamilyEngineer;
		attributes->reportingSounds[0][0] = GetSampleID("S_ALL_ENG_REP1");
		attributes->reportingSounds[0][1] = GetSampleID("S_ALL_ENG_REP2");
		attributes->reportingSounds[0][2] = GetSampleID("S_ALL_ENG_REP3");
		attributes->confirmationSounds[0][0] = GetSampleID("S_ALL_ENG_CON1");
		attributes->confirmationSounds[0][1] = GetSampleID("S_ALL_ENG_CON2");
		attributes->confirmationSounds[0][2] = GetSampleID("S_ALL_ENG_CON3");
		attributes->reportingSounds[1][0] = GetSampleID("S_HK_ENG_REP1");
		attributes->reportingSounds[1][1] = GetSampleID("S_HK_ENG_REP2");
		attributes->reportingSounds[1][2] = GetSampleID("S_HK_ENG_REP3");
		attributes->confirmationSounds[1][0] = GetSampleID("S_HK_ENG_CON1");
		attributes->confirmationSounds[1][1] = GetSampleID("S_HK_ENG_CON2");
		attributes->confirmationSounds[1][2] = GetSampleID("S_HK_ENG_CON3");
		attributes->reportingSounds[2][0] = GetSampleID("S_OR_ENG_REP1");
		attributes->reportingSounds[2][1] = GetSampleID("S_OR_ENG_REP2");
		attributes->reportingSounds[2][2] = GetSampleID("S_OR_ENG_REP3");
		attributes->confirmationSounds[2][0] = GetSampleID("S_OR_ENG_CON1");
		attributes->confirmationSounds[2][1] = GetSampleID("S_OR_ENG_CON2");
		attributes->confirmationSounds[2][2] = GetSampleID("S_OR_ENG_CON3");
	} else if (attributes->behavior == eUnitBehaviorFremen || attributes->behavior == eUnitBehaviorFremenNonStealth) {
		attributes->responsePriority = eUnitVoiceFamilyFremen;
		for (s4 house = 0; house < 3; house++) {
			attributes->reportingSounds[house][0] = GetSampleID("S_AT_FRE_REP1");
			attributes->reportingSounds[house][1] = GetSampleID("S_AT_FRE_REP2");
			attributes->reportingSounds[house][2] = GetSampleID("S_AT_FRE_REP3");
			attributes->confirmationSounds[house][0] = GetSampleID("S_AT_FRE_CON1");
			attributes->confirmationSounds[house][1] = GetSampleID("S_AT_FRE_CON2");
			attributes->confirmationSounds[house][2] = GetSampleID("S_AT_FRE_CON3");
		}
	} else if (attributes->behavior == eUnitBehaviorSardaukar) {
		attributes->responsePriority = eUnitVoiceFamilySardaukar;
		for (s4 house = 0; house < 3; house++) {
			attributes->reportingSounds[house][0] = GetSampleID("S_ALL_SAR_REP1");
			attributes->reportingSounds[house][1] = GetSampleID("S_ALL_SAR_REP2");
			attributes->reportingSounds[house][2] = GetSampleID("S_ALL_SAR_REP2");
			attributes->confirmationSounds[house][0] = GetSampleID("S_ALL_SAR_CON1");
			attributes->confirmationSounds[house][1] = GetSampleID("S_ALL_SAR_CON2");
			attributes->confirmationSounds[house][2] = GetSampleID("S_ALL_SAR_CON2");
		}
	} else if (attributes->isInfantry) {
		attributes->responsePriority = eUnitVoiceFamilyInfantry;
		attributes->reportingSounds[0][0] = GetSampleID("S_AT_INF_REP1");
		attributes->reportingSounds[0][1] = GetSampleID("S_AT_INF_REP2");
		attributes->reportingSounds[0][2] = GetSampleID("S_AT_INF_REP3");
		attributes->reportingSounds[1][0] = GetSampleID("S_HK_INF_REP1");
		attributes->reportingSounds[1][1] = GetSampleID("S_HK_INF_REP2");
		attributes->reportingSounds[1][2] = GetSampleID("S_HK_INF_REP3");
		attributes->reportingSounds[2][0] = GetSampleID("S_OR_INF_REP1");
		attributes->reportingSounds[2][1] = GetSampleID("S_OR_INF_REP2");
		attributes->reportingSounds[2][2] = GetSampleID("S_OR_INF_REP3");
		attributes->confirmationSounds[0][0] = GetSampleID("S_AT_INF_CON1");
		attributes->confirmationSounds[0][1] = GetSampleID("S_AT_INF_CON2");
		attributes->confirmationSounds[0][2] = GetSampleID("S_AT_INF_CON3");
		attributes->confirmationSounds[1][0] = GetSampleID("S_HK_INF_CON1");
		attributes->confirmationSounds[1][1] = GetSampleID("S_HK_INF_CON2");
		attributes->confirmationSounds[1][2] = GetSampleID("S_HK_INF_CON3");
		attributes->confirmationSounds[2][0] = GetSampleID("S_OR_INF_CON1");
		attributes->confirmationSounds[2][1] = GetSampleID("S_OR_INF_CON2");
		attributes->confirmationSounds[2][2] = GetSampleID("S_OR_INF_CON3");
	} else {
		attributes->responsePriority = eUnitVoiceFamilyVehicle;
		attributes->reportingSounds[0][0] = GetSampleID("S_AT_VEH_REP1");
		attributes->reportingSounds[0][1] = GetSampleID("S_AT_VEH_REP2");
		attributes->reportingSounds[0][2] = GetSampleID("S_AT_VEH_REP3");
		attributes->reportingSounds[1][0] = GetSampleID("S_HK_VEH_REP1");
		attributes->reportingSounds[1][1] = GetSampleID("S_HK_VEH_REP2");
		attributes->reportingSounds[1][2] = GetSampleID("S_HK_VEH_REP3");
		attributes->reportingSounds[2][0] = GetSampleID("S_OR_VEH_REP1");
		attributes->reportingSounds[2][1] = GetSampleID("S_OR_VEH_REP2");
		attributes->reportingSounds[2][2] = GetSampleID("S_OR_VEH_REP3");
		attributes->confirmationSounds[0][0] = GetSampleID("S_AT_VEH_CON1");
		attributes->confirmationSounds[0][1] = GetSampleID("S_AT_VEH_CON2");
		attributes->confirmationSounds[0][2] = GetSampleID("S_AT_VEH_CON3");
		attributes->confirmationSounds[1][0] = GetSampleID("S_HK_VEH_CON1");
		attributes->confirmationSounds[1][1] = GetSampleID("S_HK_VEH_CON2");
		attributes->confirmationSounds[1][2] = GetSampleID("S_HK_VEH_CON3");
		attributes->confirmationSounds[2][0] = GetSampleID("S_OR_VEH_CON1");
		attributes->confirmationSounds[2][1] = GetSampleID("S_OR_VEH_CON2");
		attributes->confirmationSounds[2][2] = GetSampleID("S_OR_VEH_CON3");
	}
	READ_VALUE();
	if (!strcmpi(value, "NONE")) {
		index = -1;
	} else {
		index = GetTypeIndex(value, gExplosionTemplateNames[0], gExplosionTypeNum, kTemplateNameBytes);
		if (index >= gExplosionTypeNum) {
			DebugFatal("ReadBulletAttributes", "index >= gExplosionTypeNum");
		}
	}
	attributes->firingExplosion = index;
	READ_VALUE();
	if (ReadValue(value)) {
		attributes->flags |= UTFLAGS_REGENERATESHEALTH;
	}
	READ_VALUE();
	index = GetTypeIndex(value, gVehicleTypeNames[0], ARRAY_SIZE(gVehicleTypeNames), kVehicleNameBytes);
	if (index == ARRAY_SIZE(gVehicleTypeNames)) {
		/// #BUG The error names the bullet reader even though the vehicle type comes from a unit.
		DebugFatal("ReadBulletAttributes", "unknown vehicle type (%s)", value);
	}
	attributes->vehicleType = index;
	READ_VALUE();
	attributes->skirmishOrNetworkOnly = ReadValue(value);
	return eSetupReadSuccess;
}

// 0x00464960
u1 ReadBuildingAttributes(ch *name, ch *typeName, ch *unusedSecondPrerequisite, TBuildingTemplateAttributes *attributes, FILE *file)
{
	u4 offset = 0;
	ch value[452];
	ch line[452];
	if (!FileGetNextLine(file, line, 450)) {
		return eSetupReadEndOfFile;
	}
	if (!ReadValueInLine(line, name, 450, &offset)) {
		return eSetupReadFailure;
	}
	if (strstr(name, "OUTPOST")) {
		attributes->behavior = eBuildingBehaviorOutpost;
	} else if (strstr(name, "CONSTRUCTION")) {
		attributes->behavior = eBuildingBehaviorConstruction;
	} else if (strstr(name, "WINDTRAP")) {
		attributes->behavior = eBuildingBehaviorWindtrap;
	} else if (strstr(name, "REFINERY")) {
		attributes->behavior = eBuildingBehaviorRefinery;
	} else if (strstr(name, "SILO")) {
		attributes->behavior = eBuildingBehaviorSilo;
	} else if (strstr(name, "REPAIR")) {
		attributes->behavior = eBuildingBehaviorRepair;
	} else if (strstr(name, "LIGHT FACTORY")) {
		attributes->behavior = eBuildingBehaviorLightFactory;
	} else if (strstr(name, "HEAVY FACTORY")) {
		attributes->behavior = eBuildingBehaviorHeavyFactory;
	} else if (strstr(name, "ATREIDES HIGH TECH FACTORY")) {
		attributes->behavior = eBuildingBehaviorAtreidesHighTechFactory;
	} else if (strstr(name, "HIGH TECH FACTORY")) {
		attributes->behavior = eBuildingBehaviorHighTechFactory;
	} else if (strstr(name, "BARRACKS")) {
		attributes->behavior = eBuildingBehaviorBarracks;
	} else if (strstr(name, "WOR")) {
		attributes->behavior = eBuildingBehaviorWOR;
	} else if (strstr(name, "STAR PORT")) {
		attributes->behavior = eBuildingBehaviorStarPort;
	} else if (strstr(name, "WALL")) {
		attributes->behavior = eBuildingBehaviorWall;
	} else if (strstr(name, "CONCRETE")) {
		attributes->behavior = eBuildingBehaviorConcrete;
	} else if (strstr(name, "TURRET")) {
		attributes->behavior = eBuildingBehaviorTurret;
	} else if (strstr(name, "ATREIDES PALACE")) {
		attributes->behavior = eBuildingBehaviorAtreidesPalace;
	} else if (strstr(name, "HARKONNEN PALACE")) {
		attributes->behavior = eBuildingBehaviorHarkonnenPalace;
	} else if (strstr(name, "ORDOS PALACE")) {
		attributes->behavior = eBuildingBehaviorOrdosPalace;
	} else {
		attributes->behavior = eBuildingBehaviorOrdinary;
	}
	if (strstr(name, "FREMEN BARRACKS")) {
		attributes->flags |= BTFLAGS_FREMENBARRACKS;
	}
	/// #BUG Tests the incoming output buffer before its first token is read into it.
	if (strstr(typeName, "SCENERY")) {
		attributes->flags |= BTFLAGS_SCENERY;
	}
	if (!ReadValueInLine(line, typeName, 450, &offset)) {
		return eSetupReadFailure;
	}
	READ_VALUE();
	attributes->houseMask = BuildHouseBits(value);
	READ_VALUE();
	attributes->armour = GetTypeIndex(value, gArmourNames[0], gArmourCount, kTemplateNameBytes);
	if (attributes->armour == gArmourCount) {
		DebugFatal("Setup.cpp", "Unknown armour type [%s]", value);
	}
	READ_VALUE();
	attributes->hitPoints = ReadValue(value);
	READ_VALUE();
	attributes->shakeOnDeath = ReadValue(value);
	READ_VALUE();
	attributes->rateOfFire = ReadValue(value);
	READ_VALUE();
	attributes->shroudRadius = ReadValue(value);
	READ_VALUE();
	attributes->weaponEnabled = ReadValue(value);
	for (u4 upgrade = 0; upgrade < 4; upgrade++) {
		READ_VALUE();
		attributes->techLevels[upgrade] = ReadValue(value);
		READ_VALUE();
		attributes->costs[upgrade] = ReadValue(value);
		READ_VALUE();
		attributes->productionRates[upgrade] = ReadValue(value);
	}
	READ_VALUE();
	attributes->powerDrain = ReadValue(value);
	READ_VALUE();
	attributes->requiresPower = ReadValue(value);
	READ_VALUE();
	if (!strcmpi(value, "None")) {
		attributes->firstPrerequisite = -1;
	} else {
		attributes->firstPrerequisite = GetTypeIndex(value, gBuildingTemplateNames[0], gSetupBuildingTemplateCount, kTemplateNameBytes);
	}
	if (attributes->firstPrerequisite == gSetupBuildingTemplateCount) {
		DebugFatal("ReadBuildingAttribs", "Couldn't identify req. building1 (%s)", value);
	}
	READ_VALUE();
	attributes->firstHouseMask = BuildHouseBits(value);
	READ_VALUE();
	attributes->firstUpgradeLevel = ReadValue(value);
	READ_VALUE();
	if (!strcmpi(value, "None")) {
		attributes->secondPrerequisite = -1;
	} else {
		attributes->secondPrerequisite = GetTypeIndex(value, gBuildingTemplateNames[0], gSetupBuildingTemplateCount, kTemplateNameBytes);
	}
	if (attributes->secondPrerequisite == gSetupBuildingTemplateCount) {
		DebugFatal("ReadBuildingAttribs", "Couldn't identify req. building1 (%s)", value);
	}
	READ_VALUE();
	attributes->secondHouseMask = BuildHouseBits(value);
	READ_VALUE();
	attributes->secondUpgradeLevel = ReadValue(value);
	READ_VALUE();
	s4 index;
	if (!strcmpi(value, "NONE")) {
		index = -1;
	} else {
		index = GetTypeIndex(value, gExplosionTemplateNames[0], kMaxAllowableExplosionTypes, kTemplateNameBytes);
		if (index >= gExplosionTypeNum) {
			DebugFatal("ReadBulletAttributes", "index >= gExplosionTypeNum");
		}
	}
	attributes->deathExplosion = index;
	READ_VALUE();
	attributes->aiSellPriority = ReadValue(value);
	READ_VALUE();
	attributes->skirtMask = ReadValue(value);
	READ_VALUE();
	attributes->occupancyMask = ReadValue(value);
	u1 maxY = 0;
	u1 maxX = 0;
	u4 bit = 1;
	for (u1 y = 0; y < 4; y++) {
		for (u1 x = 0; x < 4; x++) {
			if (attributes->skirtMask & bit) {
				if (x > maxX) maxX = x;
				if (y > maxY) maxY = y;
			}
			bit *= 2;
		}
	}
	attributes->artHeight = (maxY + 1) * kMapTilePixels;
	attributes->artWidth = (maxX + 1) * kMapTilePixels;
	if (!ReadValueInLine(line, value, 450, &offset)) {
		attributes->unknown005E = 0;
	} else {
		attributes->unknown005E = ReadValue(value);
	}
	READ_VALUE();
	attributes->healthBarSize = ReadValue(value);
	READ_VALUE();
	attributes->entryOrBarrelOffsetX = ReadValue(value);
	READ_VALUE();
	attributes->entryOrBarrelOffsetY = ReadValue(value);
	READ_VALUE();
	attributes->exitOffsetX = ReadValue(value);
	READ_VALUE();
	attributes->exitOffsetY = ReadValue(value);
	READ_VALUE();
	if (ReadValue(value)) {
		attributes->flags |= BTFLAGS_CAPTURABLE;
	}
	READ_VALUE();
	if (ReadValue(value)) {
		attributes->flags |= BTFLAGS_SELECTABLE;
	}
	READ_VALUE();
	if (ReadValue(value)) {
		attributes->flags |= BTFLAGS_UNKNOWN00000100;
	}
	READ_VALUE();
	if (ReadValue(value)) {
		attributes->flags |= BTFLAGS_HASSKIRT;
	}
	READ_VALUE();
	if (!strcmpi(value, "NONE")) {
		index = -1;
	} else {
		index = GetTypeIndex(value, gExplosionTemplateNames[0], kMaxAllowableExplosionTypes, kTemplateNameBytes);
		if (index >= gExplosionTypeNum) {
			DebugFatal("ReadBulletAttributes", "index >= gExplosionTypeNum");
		}
	}
	attributes->firingExplosion = index;
	READ_VALUE();
	if (ReadValue(value)) {
		attributes->flags |= BTFLAGS_ANIMATIONBRIGHTENED;
	}
	return eSetupReadSuccess;
}

// 0x004656E0
u1 BuildHouseBits(ch *string)
{
	u1 bits = 0;
	if (strchr(string, 'A')) {
		bits = HOUSEFLAGS_ATREIDES;
	}
	if (strchr(string, 'H')) {
		bits |= HOUSEFLAGS_HARKONNEN;
	}
	if (strchr(string, 'O')) {
		bits |= HOUSEFLAGS_ORDOS;
	}
	if (strchr(string, 'E')) {
		bits |= HOUSEFLAGS_EMPEROR;
	}
	if (strchr(string, 'F')) {
		bits |= HOUSEFLAGS_FREMEN;
	}
	if (strchr(string, 'S')) {
		bits |= HOUSEFLAGS_SMUGGLER;
	}
	if (strchr(string, 'M')) {
		bits |= HOUSEFLAGS_MERCENARY;
	}
	if (strchr(string, 'X')) {
		bits |= HOUSEFLAGS_OTHER;
	}
	return bits;
}

// 0x00465780
u1 ReadBulletAttributes(ch *name, TBulletTemplateAttributes *attributes, FILE *file)
{
	u4 offset = 0;
	ch value[452];
	ch line[452];
	attributes->flags = 0;
	if (!FileGetNextLine(file, line, 450)) {
		return eSetupReadEndOfFile;
	}
	if (!ReadValueInLine(line, name, 450, &offset)) {
		return eSetupReadFailure;
	}
	if (!strcmpi(name, "SOUND")) {
		attributes->flags |= BULLETRESOURCEFLAGS_SOUNDMARKER;
	}
	READ_VALUE();
	attributes->projectileSpeed = ReadValue(value) * kTemplateSpeedScale;
	READ_VALUE();
	attributes->damage = ReadValue(value);
	READ_VALUE();
	attributes->range = ReadValue(value);
	READ_VALUE();
	attributes->warhead = GetTypeIndex(value, gWarheadNames[0], gWarheadCount, kTemplateNameBytes);
	if (attributes->warhead == gWarheadCount) {
		DebugFatal("Setup.cpp", "Warhead [%s] not recognised", value);
	}
	READ_VALUE();
	attributes->antiAircraft = ReadValue(value);
	READ_VALUE();
	s4 index;
	if (!strcmpi(value, "NONE")) {
		index = -1;
	}
	else {
		index = GetTypeIndex(value, gExplosionTemplateNames[0], kMaxAllowableExplosionTypes, kTemplateNameBytes);
		if (index >= gExplosionTypeNum) {
			DebugFatal("ReadBulletAttributes", "index >= gExplosionTypeNum");
		}
	}
	attributes->hitExplosion = index;
	READ_VALUE();
	if (ReadValue(value)) {
		attributes->flags |= BULLETRESOURCEFLAGS_BALLISTICARC;
	}
	READ_VALUE();
	if (ReadValue(value)) {
		attributes->flags |= BULLETRESOURCEFLAGS_DRAWSHADOW;
	}
	READ_VALUE();
	if (ReadValue(value)) {
		attributes->flags |= BULLETRESOURCEFLAGS_UNKNOWN00000004;
	}
	READ_VALUE();
	if (!strcmpi(value, "NO")) {
		index = -1;
	}
	else {
		index = GetTypeIndex(value, gExplosionTemplateNames[0], kMaxAllowableExplosionTypes, kTemplateNameBytes);
		if (index >= gExplosionTypeNum) {
			DebugFatal("ReadBulletAttributes", "index >= gExplosionTypeNum");
		}
	}
	attributes->trailExplosion = index;
	if (index != -1) {
		attributes->flags |= BULLETRESOURCEFLAGS_HASTRAIL;
	}
	READ_VALUE();
	if (ReadValue(value)) {
		attributes->flags |= BULLETRESOURCEFLAGS_HOMING;
	}
	READ_VALUE();
	if (ReadValue(value)) {
		attributes->flags |= BULLETRESOURCEFLAGS_AIRBORNEDAMAGE;
	}
#if DUNE_PATCH <= 103
	if (ReadValueInLine(line, value, 450, &offset)) {
		attributes->firingSound = GetSampleID(value);
	}
	else {
		attributes->firingSound = -1;
	}
#else
	READ_VALUE();
	if (!strcmpi(value, "None")) {
		attributes->firingSound = -1;
	}
	else {
		attributes->firingSound = GetSampleID(value);
	}
#endif
	READ_VALUE();
	if (ReadValue(value)) {
		attributes->flags |= BULLETRESOURCEFLAGS_ANIMATED;
	}
	if (ReadValueInLine(line, value, 450, &offset)) {
		attributes->unknown0013 = ReadValue(value);
	}
	READ_VALUE();
	if (ReadValue(value)) {
		attributes->flags |= BULLETRESOURCEFLAGS_FALLSFROMSOURCEHEIGHT;
	}
	READ_VALUE();
	if (ReadValue(value)) {
		attributes->flags |= BULLETRESOURCEFLAGS_DRAWBRIGHTENED;
	}
	if (ReadValueInLine(line, value, 450, &offset)) {
		if (ReadValue(value)) {
			attributes->flags |= BULLETRESOURCEFLAGS_COLLIDEWITHWALLSANDTURRETS;
		}
		return eSetupReadSuccess;
	}

	return eSetupReadFailure;
}

// 0x00465D50
u1 ReadExplosionAttributes(ch *name, TExplosionAttributes *attributes, FILE *file)
{
	u4 offset = 0;
	ch value[452];
	ch line[452];
	if (!FileGetNextLine(file, line, 450)) {
		return eSetupReadEndOfFile;
	}
	if (!ReadValueInLine(line, name, 450, &offset)) {
		return eSetupReadFailure;
	}
	READ_VALUE();
	if (!strcmpi(value, "None")) {
		attributes->sound = -1;
	}
	else {
		attributes->sound = GetSampleID(value);
	}
	if (ReadValueInLine(line, value, 450, &offset)) {
		attributes->firingPattern = ReadValue(value);
		return eSetupReadSuccess;
	}

	return eSetupReadFailure;
}

// 0x00465E60
void ReadDataTypes()
{
	ch filename[100];
	ch line[452];
	ch value[452];
	ch templateName[452];
	if (!gReadBinaries) {
		sprintf(filename, "%s.dat", "tiledata");
		memset(gTileTemplateData, 0xFF, sizeof(gTileTemplateData));
		FILE *file = FileOpen(filename, "rt", NULL);
		if (!file) {
			DebugFatal("ReadDataTypes", "Cannot open file");
		}
		while (FileGetNextLine(file, line, 450)) {
			u4 offset = 0;
			/// #BUG Missing tokens can reuse old values and an invalid tile number can write past the tile table.
			ReadValueInLine(line, value, 450, &offset);
			s4 tile = ReadValue(value);
			ReadValueInLine(line, value, 449, &offset);
			ReadValueInLine(line, value, 449, &offset);
			ReadValueInLine(line, value, 449, &offset);
			ReadValueInLine(line, value, 449, &offset);
			ReadValueInLine(line, templateName, 450, &offset);
			ReadValueInLine(line, value, 450, &offset);
			u1 objectSide = ReadValue(value);
			u1 index = GetTypeIndex(templateName, gUnitTemplateNames[0], kMaxAllowableUnitTypes, kTemplateNameBytes);
			if (index != kMaxAllowableUnitTypes) {
				gTileTemplateData[tile] = index | (objectSide << kMapObjectSideShift);
			}
			else {
				index = GetTypeIndex(templateName, gBuildingTemplateNames[0], kMaxAllowableBuildingTypes, kTemplateNameBytes);
				if (index != kMaxAllowableBuildingTypes) {
					gTileTemplateData[tile] = index | ((objectSide | kMapObjectBuildingVariantTag) << kMapObjectSideShift);
				}
			}
		}
		FileClose(file);
		if (gWriteBinaries) {
			sprintf(filename, "bin\\%s.bin", "tiledata");
			file = FileOpen(filename, "wb", NULL);
			if (file) {
				FileWrite(gTileTemplateData, 1, sizeof(gTileTemplateData), file);
				FileClose(file);
			}
		}
	}
	else {
		sprintf(filename, "bin\\%s.bin", "tiledata");
		FILE *file = FileOpen(filename, "rb", NULL);
		if (!file) {
			FileFatal(filename, false);
			return;
		}
		FileRead(gTileTemplateData, 1, sizeof(gTileTemplateData), file);
		FileClose(file);
	}
}

// 0x00466140
void LoadData()
{
	u4 frame, direction;
	s4 baseArt = -1;
	s4 turretArt = -1;
	u1 numBuildingElements = 0;
	s4 linkLine = 0;
	s4 bitmapWidth, bitmapHeight;
	u1 bitmapDepth;
	s4 width, height;
	u4 frames;
	RECT rect, animationRect;
	ch message[200], explosionName[kResourceNameBytes], typeName[kResourceNameBytes], unitName[kResourceNameBytes], filename[kResourceNameBytes], bulletName[kResourceNameBytes];
	ch linked[200], turretMessage[200], prerequisite1[kResourceNameBytes], bulletArtName[kResourceNameBytes], secondaryBulletName[kResourceNameBytes];
	ch turretName[kResourceNameBytes], baseName[kResourceNameBytes], prerequisite2[kResourceNameBytes], buildupName[kResourceNameBytes], animationName[kResourceNameBytes];
	ch baseMessage[200], unitArtName[kResourceNameBytes], explosionAttributeName[kResourceNameBytes], alternateName[kResourceNameBytes], iconName[kResourceNameBytes], dataImageName[kResourceNameBytes], buildingArtName[kResourceNameBytes];
	ch unitArtNames[kMaxAllowableUnitElements][kResourceNameBytes], buildingArtNames[kMaxAllowableBuildingElements][kResourceNameBytes];
	u1 buildupFrames, buildupFramesToShow, animationFrames, animationFlags, animationSpeed;

	if (gBitsPerPixel == eImageBitDepthIndexed8) {
		gDoAdjustPalette = false;
	}
	gTemplateGroupIDs.debrisCount = 0;
	FILE *file;
	if (gReadBinaries) {
		file = FileOpen("bin\\circles.bin", "rb", NULL);
		if (!file) {
			FileFatal("bin\\circles.bin", false);
		} else {
			FileRead(gMapCircleMask0, 1, sizeof(gMapCircleMask0), file);
			FileRead(gMapCircleMask1, 1, sizeof(gMapCircleMask1), file);
			FileRead(gMapCircleMask2, 1, sizeof(gMapCircleMask2), file);
			FileRead(gMapCircleMask3, 1, sizeof(gMapCircleMask3), file);
			FileRead(gMapCircleMask4, 1, sizeof(gMapCircleMask4), file);
			FileRead(gMapCircleMask5, 1, sizeof(gMapCircleMask5), file);
			FileRead(gMapCircleMask6, 1, sizeof(gMapCircleMask6), file);
			FileRead(gMapCircleMask7, 1, sizeof(gMapCircleMask7), file);
			FileClose(file);
		}
	} else {
		GetBMPData("SCircles.bmp", &bitmapWidth, &bitmapHeight, 0);
		TImage *image = CreateSurfaceWithBMP("SCircles.bmp", eImageBitDepthIndexed8, gPixelFormat, 0, 0, bitmapWidth, bitmapHeight, false, false, true);
		MakeCirclesDataFromImage(gMapCircleMask1, 1, image);
		MakeCirclesDataFromImage(gMapCircleMask2, 2, image);
		MakeCirclesDataFromImage(gMapCircleMask3, 3, image);
		MakeCirclesDataFromImage(gMapCircleMask4, 4, image);
		MakeCirclesDataFromImage(gMapCircleMask5, 5, image);
		MakeCirclesDataFromImage(gMapCircleMask6, 6, image);
		MakeCirclesDataFromImage(gMapCircleMask7, 7, image);
		FreeTImage(image);
		if (gWriteBinaries) {
			file = FileOpen("bin\\circles.bin", "wb", NULL);
			if (file) {
				FileWrite(gMapCircleMask0, 1, sizeof(gMapCircleMask0), file);
				FileWrite(gMapCircleMask1, 1, sizeof(gMapCircleMask1), file);
				FileWrite(gMapCircleMask2, 1, sizeof(gMapCircleMask2), file);
				FileWrite(gMapCircleMask3, 1, sizeof(gMapCircleMask3), file);
				FileWrite(gMapCircleMask4, 1, sizeof(gMapCircleMask4), file);
				FileWrite(gMapCircleMask5, 1, sizeof(gMapCircleMask5), file);
				FileWrite(gMapCircleMask6, 1, sizeof(gMapCircleMask6), file);
				FileWrite(gMapCircleMask7, 1, sizeof(gMapCircleMask7), file);
				FileClose(file);
			}
		}
	}
	for (u4 seedRow = 0; seedRow < 8; seedRow++) {
		for (u4 column = 0; column < 8; column++) {
#line SOURCE_LINE(3818, 3818, 3922) SOURCE_FILE(Setup.cpp)
			gMapSpiceSeeds[seedRow * 8 + column] = Random(__FILE__, __LINE__) & 3;
#line 2621 SOURCE_FILE(Setup.cpp)
		}
	}
	for (u4 offset = 0; offset < kCraterOffsetCount; offset++) {
#line SOURCE_LINE(3825, 3825, 3929) SOURCE_FILE(Setup.cpp)
		gCraterOffsetX[offset] = Random(__FILE__, __LINE__) % kCraterOffsetRange - kCraterOffsetRange;
		gCraterOffsetY[offset] = Random(__FILE__, __LINE__) % kCraterOffsetRange - kCraterOffsetRange;
#line 2628 SOURCE_FILE(Setup.cpp)
	}
	for (u4 row = 0; row < (kImageChannel5Max + 1); row++) {
		for (u4 column = 0; column < (kImageChannel5Max + 1); column++) {
			gFadeAddTable[row][column] = min(row + column, kImageChannel5Max);
			gFadeSubtractTable[row][column] = max((s4)(row - column), 0);
		}
	}
	if (!gReadBinaries) {
		gBuildingPlacementClearImage = CreateSurfaceWithBMP("block1.bmp", eImageBitDepthIndexed8, gPixelFormat, 0, 0, kMapTilePixels, kMapTilePixels, true, false, true);
		gBuildingPlacementBlockedImage = CreateSurfaceWithBMP("block2.bmp", eImageBitDepthIndexed8, gPixelFormat, 0, 0, kMapTilePixels, kMapTilePixels, true, false, true);
		gBuildingPlacementConcreteImage = CreateSurfaceWithBMP("block3.bmp", eImageBitDepthIndexed8, gPixelFormat, 0, 0, kMapTilePixels, kMapTilePixels, true, false, true);
		gSidebarEmptyIconImage = CreateSurfaceWithBMP("ico\\ico_0.bmp", eImageBitDepthIndexed8, gPixelFormat, 0, 0, gSidebarIconWidth, gSidebarIconImageHeight, true, false, true);
		gSpannerImage = CreateSurfaceWithBMP("spanner.bmp", eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, true, false, true);
		LoadSelectionImages();
		for (u1 row = 0; row < 4; row++) {
			for (u4 column = 0; column < kMapShroudVariantStride; column++) {
				gShroudImages[row * kMapShroudVariantStride + column] = CreateSurfaceWithBMP("Shroud2.bmp", eImageBitDepthIndexed8, gPixelFormat, column * kMapTilePixels, row * kMapTilePixels, kMapTilePixels, kMapTilePixels, false, false, true);
			}
		}
		for (u4 crate = 0; crate < ARRAY_SIZE(gTemplateCrateImages); crate++) {
			gTemplateCrateImages[crate] = CreateSurfaceWithBMP("Crate.bmp", eImageBitDepthIndexed8, gPixelFormat, crate * kMapTilePixels, 0, kMapTilePixels, kMapTilePixels, true, true, true);
			if (gDoAdjustPalette) {
				AdjustPalette((u2 *)gTemplateCrateImages[crate]->palette->data, kImagePaletteEntryCount);
			}
		}
		for (u4 misc = 0; misc < ARRAY_SIZE(gTemplateMiscIconImages); misc++) {
			gTemplateMiscIconImages[misc] = CreateSurfaceWithBMP("MiscIcon.bmp", eImageBitDepthIndexed8, gPixelFormat, misc * 16, 0, 16, 16, true, false, true);
		}
		for (u4 lane = 0; lane < 2; lane++) {
			for (u4 crater = 0; crater < ARRAY_SIZE(gCraterImages) / 2; crater++) {
				gCraterImages[crater * 2 + lane] = CreateSurfaceWithBMP("crater.bmp", eImageBitDepthIndexed8, gPixelFormat, crater * kMapTilePixels, lane * kMapTilePixels, kMapTilePixels, kMapTilePixels, true, true, true);
				if (gDoAdjustPalette) {
					AdjustPalette((u2 *)gCraterImages[crater * 2 + lane]->palette->data, kImagePaletteEntryCount);
				}
			}
		}
		file = FileOpen("Graphics.dat", "rt", NULL);
		if (!file) {
			DebugFatal("LoadGraphics", "Cannot open file");
		}
		u1 numUnitElements = 0;
		u1 status;
		do {
			status = ReadAnimations(unitArtName, filename, &width, &height, &frames, file, message, 0, 0);
			/// #BUG An empty unit art file leaves the direction string uninitialised.
			u1 directions = ReadValue(message);
			gUnitArtFrameCounts[numUnitElements] = frames;
			gUnitArtDirectionCounts[numUnitElements] = directions;
			if (frames >= kMaxAnimations) {
				DebugFatal("LoadGraphics", "kMaxAnimations exceeded for %s", unitArtName);
			}
			if (status == eSetupReadSuccess) {
				wsprintf(unitArtNames[numUnitElements], "%s", unitArtName);
				if (!gReadBinaries) {
					ch *extension = strchr(filename, '.');
					TImage *sheet;
					if (!strcmpi(extension + 1, "tga")) {
						sheet = CreateTImageWithTGA(filename, gPixelFormat, 0, 0, 0, 0);
					} else {
						sheet = CreateSurfaceWithBMP(filename, eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, true, true, true);
					}
					if (gDoAdjustPalette) {
						AdjustPalette((u2 *)sheet->palette->data, kImagePaletteEntryCount);
					}
					if (numUnitElements > kMaxAllowableUnitTypes) {
						DebugFatal("Setup.cpp", "numUnitElements (%d) > kMaxAllowableUnitTypes (%d)", numUnitElements, kMaxAllowableUnitTypes);
					}
					for (frame = 0; frame < frames; frame++) {
						for (direction = 0; direction < directions; direction++) {
							rect.left = width * direction;
							rect.top = height * frame;
							rect.right = width * (direction + 1);
							rect.bottom = height * (frame + 1);
							gUnitElements[numUnitElements][frame][direction] = CreateTImage(width, height, eImageBitDepthIndexed8, "LoadGraphics:gUnitElements");
							BlitTImage(gUnitElements[numUnitElements][frame][direction], 0, 0, sheet, &rect, 0, 0);
							if (sheet->palette) {
								gUnitElements[numUnitElements][frame][direction]->palette = SharePalette(sheet->palette);
							}
							/// #BUG This checks a row address instead of the new image at [numUnitElements][frame][direction].
							if (!gUnitElements[numUnitElements][direction]) {
								DebugFatal("Error", "Failed to create TImage for file %s", filename);
							} else {
								gUnitElements[numUnitElements][frame][direction]->xOffset = gUnitElements[numUnitElements][frame][direction]->width / 2;
								gUnitElements[numUnitElements][frame][direction]->yOffset = gUnitElements[numUnitElements][frame][direction]->height / 2;
								gUnitElements[numUnitElements][frame][direction] = CropTImage(gUnitElements[numUnitElements][frame][direction], 0);
							}
						}
					}
					FreeTImage(sheet);
				}
				if (++numUnitElements >= kMaxAllowableUnitElements) {
					DebugFatal("LoadGraphics", "numUnitElements > kMaxAllowableUnitElements");
				}
			} else if (status == eSetupReadFailure) {
				wsprintf(message, "Missing data for element %c%s%c (element %d) in GRAPHICS.DAT", '"', unitArtName, '"', numUnitElements);
				DebugFatal("LoadGraphics", message);
			}
		} while (status == eSetupReadSuccess);
		FileClose(file);
		u4 unitArtCount = numUnitElements;
		gNumUnitElements = numUnitElements;
		file = FileOpen("bGraphic.dat", "rt", NULL);
		if (!file) {
			DebugFatal("LoadGraphics", "Cannot open file");
		}
		do {
			status = ReadAnimations(buildingArtName, filename, &width, &height, &frames, file, alternateName, dataImageName, 0);
			if (frames > kMaxUnitRotations) {
				DebugFatal("LoadGraphics", "animations > kMaxUnitRotations");
			}
			gBuildingArtDirectionCounts[numBuildingElements] = frames;
			if (status == eSetupReadSuccess) {
				wsprintf(buildingArtNames[numBuildingElements], "%s", buildingArtName);
				if (!gReadBinaries) {
					if (strcmpi(alternateName, "NONE")) {
						GetBMPData(alternateName, &bitmapWidth, &bitmapHeight, &bitmapDepth);
						bitmapWidth = (u4)bitmapWidth / width;
						for (direction = 0; direction < bitmapWidth; direction++) {
							gBuildingAlternateElements[numBuildingElements][direction] = CreateSurfaceWithBMP(alternateName, eImageBitDepthIndexed8, gPixelFormat, width * direction, 0, width, height, true, true, true);
							if (gDoAdjustPalette) {
								AdjustPalette((u2 *)gBuildingAlternateElements[numBuildingElements][direction]->palette->data, kImagePaletteEntryCount);
							}
							gBuildingAlternateElements[numBuildingElements][direction]->xOffset = 0;
							gBuildingAlternateElements[numBuildingElements][direction]->yOffset = gBuildingAlternateElements[numBuildingElements][direction]->height;
							gBuildingAlternateElements[numBuildingElements][direction] = CropTImage(gBuildingAlternateElements[numBuildingElements][direction], 0);
						}
					} else {
						gBuildingAlternateElements[numBuildingElements][0] = 0;
					}
					if (strcmpi(dataImageName, "NONE")) {
						gBuildingDataImages[numBuildingElements] = CreateSurfaceWithBMP(dataImageName, eImageBitDepthIndexed8, gPixelFormat, 0, 0, width, height, true, true, true);
						if (gDoAdjustPalette) {
							AdjustPalette((u2 *)gBuildingDataImages[numBuildingElements]->palette->data, kImagePaletteEntryCount);
						}
						gBuildingDataImages[numBuildingElements]->xOffset = 0;
						gBuildingDataImages[numBuildingElements]->yOffset = gBuildingDataImages[numBuildingElements]->height;
						gBuildingDataImages[numBuildingElements] = CropTImage(gBuildingDataImages[numBuildingElements], 0);
					} else {
						gBuildingDataImages[numBuildingElements] = 0;
					}
					if (strcmpi(filename, "NONE")) {
						ch *extension = strchr(filename, '.');
						TImage *sheet;
						if (!strcmpi(extension + 1, "tga")) {
							sheet = CreateTImageWithTGA(filename, gPixelFormat, 0, 0, 0, 0);
						} else {
							sheet = CreateSurfaceWithBMP(filename, eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, true, true, true);
						}
						if (gDoAdjustPalette) {
							AdjustPalette((u2 *)sheet->palette->data, kImagePaletteEntryCount);
						}
						if (numBuildingElements >= kMaxAllowableBuildingTypes) {
							DebugFatal("LoadGraphics", "numUnitElements (%d) > kMaxAllowableBuildingTypes (%d)", unitArtCount, kMaxAllowableBuildingTypes);
						}
						for (direction = 0; direction < frames; direction++) {
							rect.left = width * direction;
							rect.top = 0;
							rect.right = width * (direction + 1);
							rect.bottom = height;
							gBuildingElements[numBuildingElements][direction] = CreateTImage(width, height, eImageBitDepthIndexed8, "LoadGraphics:gBuildingElements");
							BlitTImage(gBuildingElements[numBuildingElements][direction], 0, 0, sheet, &rect, 0, 0);
							if (sheet->palette) {
								gBuildingElements[numBuildingElements][direction]->palette = SharePalette(sheet->palette);
							}
							gBuildingElements[numBuildingElements][direction]->yOffset = gBuildingElements[numBuildingElements][direction]->height;
							gBuildingElements[numBuildingElements][direction] = CropTImage(gBuildingElements[numBuildingElements][direction], 0);
						}
						FreeTImage(sheet);
					} else {
						gBuildingElements[numBuildingElements][0] = 0;
					}
				}
				if (++numBuildingElements >= kMaxAllowableBuildingElements) {
					DebugFatal("Setup.cpp", "Too many building elements - Increase kMaxAllowableBuildingElements %d/%d)", numBuildingElements, kMaxAllowableBuildingElements);
				}
			} else if (status == eSetupReadFailure) {
				wsprintf(message, "Missing data for element %c%s%c (element %d) in BGRAPHIC.DAT", '"', buildingArtName, '"', numBuildingElements);
				DebugFatal("Error", message);
			}
		} while (status == eSetupReadSuccess);
		FileClose(file);
		u4 buildingArtCount = numBuildingElements;
		gNumBuildingElements = numBuildingElements;
		file = FileOpen("bulgraph.dat", "rt", NULL);
		if (!file) {
			DebugFatal("LoadGraphics", "Cannot open file");
		}
		do {
			status = ReadAnimations(bulletArtName, filename, &width, &height, &frames, file, 0, 0, 0);
			if (status == eSetupReadSuccess) {
				if (strstr(bulletArtName, "DEBRIS")) {
					if (gTemplateGroupIDs.debrisCount < sizeof(gTemplateGroupIDs.debris)) {
						gTemplateGroupIDs.debris[gTemplateGroupIDs.debrisCount++] = gNumBulletElements;
					}
				} else if (strstr(bulletArtName, "BARREL")) {
					gTemplateGroupIDs.barrelBullet = gNumBulletElements;
				} else if (strstr(bulletArtName, "CRATE")) {
					gTemplateGroupIDs.crateBullet = gNumBulletElements;
				} else if (strstr(bulletArtName, "SARDDEATH")) {
					gTemplateGroupIDs.sardaukarDeathBullet = gNumBulletElements;
				} else if (strstr(bulletArtName, "SOUND")) {
					if (frames != 1) {
						DebugFatal("LoadGraphics", "Sonic tank bullet has one animation only");
					}
					InitLensData(width);
				}
				if (!gReadBinaries) {
					if (strstr(bulletArtName, "SOUND")) {
						gBulletElements[gNumBulletElements][0] = CreateTImage(width, width, gBitsPerPixel, 0);
						gBulletElements[gNumBulletElements][0]->xOffset = (u4)width / 2;
						gBulletElements[gNumBulletElements][0]->yOffset = (u4)width / 2;
					} else {
						for (direction = 0; direction < frames; direction++) {
							gBulletElements[gNumBulletElements][direction] = CreateSurfaceWithBMP(filename, eImageBitDepthIndexed8, gPixelFormat,
								width * direction, 0, width, height, true, false, true);
							gBulletElements[gNumBulletElements][direction]->xOffset = gBulletElements[gNumBulletElements][direction]->width / 2;
							gBulletElements[gNumBulletElements][direction]->yOffset = gBulletElements[gNumBulletElements][direction]->height / 2;
							gBulletElements[gNumBulletElements][direction] = CropTImage(gBulletElements[gNumBulletElements][direction], 0);
						}
					}
				}
				gBulletArtDirectionCounts[gNumBulletElements] = frames;
				if (++gNumBulletElements >= kMaxAllowableBulletTypes) {
					DebugFatal("LoadGraphics", "gNumBulletElements > kMaxAllowableBulletTypes");
				}
			} else if (status == eSetupReadFailure) {
				wsprintf(message, "Missing data for element %c%s%c (element %d) in BULGRAPH.DAT", '"', bulletArtName, '"', gBulletTypeNum);
				DebugFatal("Error", message);
			}
		} while (status == eSetupReadSuccess);
		FileClose(file);
		file = FileOpen("explgrap.dat", "rt", NULL);
		if (!file) {
			DebugFatal("LoadGraphics", "Cannot open file");
		}
		do {
			status = ReadAnimations(explosionName, filename, &width, &height, &frames, file, message, 0, &gExplosionArtFlags[gNumExplosionElements]);
			u1 usePalette = ReadValue(message);
			if (status == eSetupReadSuccess) {
				if (!strcmpi(explosionName, "EX_PUFF")) {
					gTemplateGroupIDs.overlayExplosionBank = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_WHITEN1")) {
					gTemplateGroupIDs.whiteDeathExplosion = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_SMOKE3")) {
					gTemplateGroupIDs.smoke3Explosion = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_FLASH")) {
					gTemplateGroupIDs.flashExplosion = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_HARV")) {
					gTemplateGroupIDs.harvesterExplosion = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_HARVDUST0")) {
					gTemplateGroupIDs.harvesterDust[0] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_HARVDUST1")) {
					gTemplateGroupIDs.harvesterDust[1] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_HARVDUST2")) {
					gTemplateGroupIDs.harvesterDust[2] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_HARVDUST3")) {
					gTemplateGroupIDs.harvesterDust[3] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_HARVDUST4")) {
					gTemplateGroupIDs.harvesterDust[4] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_HARVDUST5")) {
					gTemplateGroupIDs.harvesterDust[5] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_HARVDUST6")) {
					gTemplateGroupIDs.harvesterDust[6] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_HARVDUST7")) {
					gTemplateGroupIDs.harvesterDust[7] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_CASH")) {
					gTemplateGroupIDs.cashExplosion = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_CrateReveal")) {
					gTemplateGroupIDs.crateRevealExplosion = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_CrateNoMap")) {
					gTemplateGroupIDs.crateNoMapExplosion = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_CrateStealth")) {
					gTemplateGroupIDs.crateStealthExplosion = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_DHM")) {
					gTemplateGroupIDs.deathHandMissileExplosion = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_DEATHHAND")) {
					gTemplateGroupIDs.deathHandExplosion = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_SPICEBLOOM")) {
					gTemplateGroupIDs.spiceBloomExplosion = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_WORMSN1")) {
					gTemplateGroupIDs.wormSwallow[0] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_WORMSN2")) {
					gTemplateGroupIDs.wormSwallow[1] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_WORMSN3")) {
					gTemplateGroupIDs.wormSwallow[2] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_WORMSN4")) {
					gTemplateGroupIDs.wormSwallow[3] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_WORMSN5")) {
					gTemplateGroupIDs.wormSwallow[4] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_WORMSN6")) {
					gTemplateGroupIDs.wormSwallow[5] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_THPUFF")) {
					gTemplateGroupIDs.thumperPuffExplosion = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_REF")) {
					gTemplateGroupIDs.refineryExplosion = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_DEVSPARK1")) {
					gTemplateGroupIDs.devastatorSpark[0] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_DEVSPARK2")) {
					gTemplateGroupIDs.devastatorSpark[1] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_DEVSPARK3")) {
					gTemplateGroupIDs.devastatorSpark[2] = gNumExplosionElements;
				} else if (!strcmpi(explosionName, "EX_DEVDEATH")) {
					gTemplateGroupIDs.devastatorDeathExplosion = gNumExplosionElements;
				}
			}
			if (status == eSetupReadSuccess) {
				if (!gReadBinaries) {
					if (frames > kMaxExplosionAnimations) {
						DebugFatal("LoadGraphics", "Increase kMaxExplosionAnimations");
					}
					TImage *sheet;
					if (usePalette) {
						sheet = CreateSurfaceWithBMP(filename, eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, true, true, true);
					} else {
						sheet = CreateSurfaceWithBMP(filename, eImageBitDepthIndexed8, gPixelFormat, 0, 0, 0, 0, false, true, true);
					}
					for (frame = 0; frame < frames; frame++) {
						rect.left = width * frame;
						rect.top = 0;
						rect.right = width * (frame + 1);
						rect.bottom = height;
						gExplosionElements[gNumExplosionElements][frame] = CreateTImage(width, height, eImageBitDepthIndexed8, "LoadGraphics:gExplosionElements");
						BlitTImage(gExplosionElements[gNumExplosionElements][frame], 0, 0, sheet, &rect, 0, 0);
						if (sheet->palette) {
							gExplosionElements[gNumExplosionElements][frame]->palette = SharePalette(sheet->palette);
						}
						gExplosionElements[gNumExplosionElements][frame]->xOffset = gExplosionElements[gNumExplosionElements][frame]->width / 2;
						gExplosionElements[gNumExplosionElements][frame]->yOffset = gExplosionElements[gNumExplosionElements][frame]->height / 2;
						gExplosionElements[gNumExplosionElements][frame] = CropTImage(gExplosionElements[gNumExplosionElements][frame], 0);
					}
					if (gNumExplosionElements >= kMaxAllowableExplosionTypes) {
						DebugFatal("LoadGraphics", "gNumExplosionElements > kMaxAllowableExplosionTypes");
					}
					FreeTImage(sheet);
				}
				gExplosionArtFrameCounts[gNumExplosionElements] = frames;
				gNumExplosionElements++;
			} else if (status == eSetupReadFailure) {
				wsprintf(message, "Missing data for element %c%s%c (element %d) in EXPLGRAP.DAT", '"', explosionName, '"', gNumExplosionElements);
				DebugFatal("Error", message);
			}
		} while (status == eSetupReadSuccess);
		FileClose(file);
		u1 numExplosions = 0;
		file = FileOpen("ExplAtrb.dat", "rt", NULL);
		if (!file) {
			DebugFatal("LoadGraphics", "Cannot open file");
		}
		do {
			status = ReadExplosionAttributes(explosionAttributeName, &gExplosionAttributes[numExplosions], file);
			if (status == eSetupReadSuccess) {
				wsprintf(gExplosionTemplateNames[numExplosions], "%s", explosionAttributeName);
				u1 type = GetTypeIndex(explosionAttributeName, gExplosionTemplateNames[0], kMaxAllowableExplosionTypes, kTemplateNameBytes);
				gExplosionAttributes[numExplosions].templateNameIndex = type;
				if (type == kMaxAllowableExplosionTypes) {
					wsprintf(message, "Explosion not found (%s)", explosionAttributeName);
					DebugFatal("Setup.CPP", message);
				}
				if (++numExplosions >= kMaxAllowableExplosionTypes) {
					DebugFatal("LoadGraphics", "numExplosions >= kMaxAllowableExplosionTypes");
				}
			} else if (status == eSetupReadFailure) {
				/// #BUG The missing explosion message prints prerequisite1 before it has been set.
				wsprintf(message, "Explosion %c%s%c (%d)\n", '"', prerequisite1, '"', 1);
				DebugFatal("Missing Data", message);
			}
		} while (status == eSetupReadSuccess);
		FileClose(file);
		gExplosionTypeNum = numExplosions;
		ReadArmour();
		ReadSpeed();
		u1 numBullets = 0;
		file = FileOpen("BullAtrb.dat", "rt", NULL);
		if (!file) {
			DebugFatal("LoadGraphics", "Cannot open file");
		}
		do {
			status = ReadBulletAttributes(bulletName, &gBulletTemplateAttributes[numBullets], file);
			if (status == eSetupReadSuccess) {
				if (!strcmpi(bulletName, "SpiceExpl")) {
					gTemplateGroupIDs.spiceExplosionBullet = numBullets;
				} else if (!strcmpi(bulletName, "DEVASTATOR")) {
					gTemplateGroupIDs.devastatorBullet = numBullets;
				} else if (!strcmpi(bulletName, "DHM")) {
					gTemplateGroupIDs.deathHandBullet = numBullets;
				}
				wsprintf(gBulletTemplateNames[numBullets], "%s", bulletName);
				if (++numBullets >= kMaxAllowableBulletTypes) {
					DebugFatal("LoadGraphics", "numBullets >= kMaxAllowableBulletTypes");
				}
				bf found = false;
				for (u4 index = 0; index < numBullets; index++) {
					if (!strcmp(bulletName, gBulletTemplateNames[index])) {
						found = true;
						gBulletTemplateAttributes[numBullets - 1].projectileArtIndex = index;
					}
				}
				if (!found) {
					wsprintf(message, "Bullet not found (%s)", bulletName);
					DebugFatal("Setup.CPP", message);
				}
			} else if (status == eSetupReadFailure) {
				/// #BUG The error calls the bullet a building and prints the uninitialised prerequisite name.
				wsprintf(message, "Building %c%s%c (%d)\n", '"', prerequisite1, '"', 1);
				DebugFatal("Missing Data", message);
			}
		} while (status == eSetupReadSuccess);
		FileClose(file);
		gBulletTypeNum = numBullets;
		gTemplateGroupIDs.barracks = kNoBuildingTemplateGroup;
		gTemplateGroupIDs.wor = kNoBuildingTemplateGroup;
		gTemplateGroupIDs.lightFactory = kNoBuildingTemplateGroup;
		gTemplateGroupIDs.heavyFactory = kNoBuildingTemplateGroup;
		gTemplateGroupIDs.highTech = kNoBuildingTemplateGroup;
		gTemplateGroupIDs.atreidesHighTech = kNoBuildingTemplateGroup;
		gTemplateGroupIDs.refinery = kNoBuildingTemplateGroup;
		gTemplateGroupIDs.atreidesPalace = kNoBuildingTemplateGroup;
		gTemplateGroupIDs.harkonnenPalace = kNoBuildingTemplateGroup;
		gTemplateGroupIDs.ordosPalace = kNoBuildingTemplateGroup;
		gTemplateGroupIDs.barrelGroup = kNoBuildingTemplateGroup;
		gTemplateGroupIDs.scenery = kNoBuildingTemplateGroup;
		gTemplateGroupIDs.concreteGroup = kNoBuildingTemplateGroup;
		u1 numBuildings = 0;
		gSetupBuildingTemplateCount = 0;
		file = FileOpen("BuilAtrb.dat", "rt", NULL);
		if (!file) {
			DebugFatal("LoadGraphics", "Cannot open file");
		}
		do {
			status = ReadBuildingAttributes(prerequisite1, typeName, prerequisite2, &gBuildingTemplateAttributes[numBuildings], file);
			u1 type = GetTypeIndex(typeName, gBuildingTemplateNames[0], gSetupBuildingTemplateCount, kTemplateNameBytes);
			gBuildingTemplateAttributes[numBuildings].logicalGroup = type;
			if (type == gSetupBuildingTemplateCount) {
				if (strstr(typeName, "BARRACKS")) gTemplateGroupIDs.barracks = gSetupBuildingTemplateCount;
				if (strstr(typeName, "WOR")) gTemplateGroupIDs.wor = gSetupBuildingTemplateCount;
				if (strstr(typeName, "LIGHT_FACTORY")) gTemplateGroupIDs.lightFactory = gSetupBuildingTemplateCount;
				if (strstr(typeName, "HEAVY_FACTORY")) gTemplateGroupIDs.heavyFactory = gSetupBuildingTemplateCount;
				if (strstr(typeName, "HIGH_TECH")) gTemplateGroupIDs.highTech = gSetupBuildingTemplateCount;
				if (strstr(typeName, "AT_HIGH_TECH")) gTemplateGroupIDs.atreidesHighTech = gSetupBuildingTemplateCount;
				if (strstr(typeName, "REFINERY")) gTemplateGroupIDs.refinery = gSetupBuildingTemplateCount;
				if (strstr(typeName, "BARREL")) gTemplateGroupIDs.barrelGroup = gSetupBuildingTemplateCount;
				if (strstr(typeName, "SCENERY")) gTemplateGroupIDs.scenery = gSetupBuildingTemplateCount;
				if (strstr(typeName, "ATREIDES_PALACE")) gTemplateGroupIDs.atreidesPalace = gSetupBuildingTemplateCount;
				if (strstr(typeName, "HARKONNEN_PALACE")) gTemplateGroupIDs.harkonnenPalace = gSetupBuildingTemplateCount;
				if (strstr(typeName, "ORDOS_PALACE")) gTemplateGroupIDs.ordosPalace = gSetupBuildingTemplateCount;
				if (strstr(typeName, "CONCRETE")) {
					gTemplateGroupIDs.concreteGroup = gSetupBuildingTemplateCount;
					gTemplateGroupIDs.concreteType = numBuildings;
				}
				wsprintf(gBuildingTemplateNames[gSetupBuildingTemplateCount++], "%s", typeName);
			}
			if (status == eSetupReadSuccess) {
				strcpy(gBuildingResourceNames[numBuildings], prerequisite1);
				if (++numBuildings >= kMaxAllowableBuildingTypes) {
					DebugFatal("LoadGraphics", "numBuildings >= kMaxAllowableBuildingTypes");
				}
			} else if (status == eSetupReadFailure) {
				wsprintf(message, "Building %c%s%c (%d)\n", '"', prerequisite1, '"', numBuildings + 1);
				DebugFatal("Missing Data", message);
			}
		} while (status == eSetupReadSuccess);
		FileClose(file);
		gBuildingTypeNum = numBuildings;
		u1 numUnits = 0;
		gSetupUnitTemplateCount = 0;
		file = FileOpen("UnitAtrb.dat", "rt", NULL);
		if (!file) {
			DebugFatal("LoadGraphics", "Cannot open file");
		}
		do {
			if (numUnits >= kMaxAllowableUnitTypes) {
				DebugFatal("LoadGraphics", "numUnits >= kMaxAllowableUnitTypes");
			}
			status = ReadUnitAttributes(unitName, typeName, prerequisite1, prerequisite2, &gUnitTemplateAttributes[numUnits], file);
			gUnitTemplateAttributes[numUnits].logicalGroup = GetTypeIndex(typeName, gUnitTemplateNames[0], gSetupUnitTemplateCount, kTemplateNameBytes);
			if (gUnitTemplateAttributes[numUnits].logicalGroup == gSetupUnitTemplateCount) {
				if (strstr(typeName, "CARRYALL")) {
					gTemplateGroupIDs.carryallGroup = gUnitTemplateAttributes[numUnits].logicalGroup;
				}
				wsprintf(gUnitTemplateNames[gSetupUnitTemplateCount++], "%s", typeName);
			}
			if (status == eSetupReadSuccess) {
				wsprintf(gUnitResourceNames[numUnits++], "%s", unitName);
				if (numUnits >= kMaxAllowableUnitTypes) {
					DebugFatal("Too many units", "Check UNITATRB.DAT");
				}
				bf found = false;
				gUnitTemplateAttributes[numUnits - 1].firstPrerequisite = GetTypeIndex(prerequisite1, gBuildingTemplateNames[0], gSetupBuildingTemplateCount, kTemplateNameBytes);
				if (gUnitTemplateAttributes[numUnits - 1].firstPrerequisite != gSetupBuildingTemplateCount) {
					found = true;
				}
				if (!strcmpi(prerequisite1, "NONE")) {
					gUnitTemplateAttributes[numUnits - 1].firstPrerequisite = -1;
					found = true;
				}
				if (!found) {
					wsprintf(message, "Building dependency (1) not found (%s) for unit %s", prerequisite1, unitName);
					DebugFatal("Setup.CPP", message);
				}
				found = false;
				gUnitTemplateAttributes[numUnits - 1].secondPrerequisite = GetTypeIndex(prerequisite2, gBuildingTemplateNames[0], gSetupBuildingTemplateCount, kTemplateNameBytes);
				if (gUnitTemplateAttributes[numUnits - 1].secondPrerequisite != gSetupBuildingTemplateCount) {
					found = true;
				}
				if (!strcmpi(prerequisite2, "NONE")) {
					gUnitTemplateAttributes[numUnits - 1].secondPrerequisite = -1;
					found = true;
				}
				if (!found) {
					wsprintf(message, "Building dependency (2) not found (%s) for unit %s", prerequisite2, unitName);
					DebugFatal("Setup.CPP", message);
				}
			} else if (status == eSetupReadFailure) {
				wsprintf(linked, "Unit %c%s%c (%d)\n", '"', unitName, '"', numUnits + 1);
				DebugFatal("Missing Data", linked);
			}
		} while (status == eSetupReadSuccess);
		FileClose(file);
		gUnitTypeNum = numUnits;
		for (u4 unit = 0; unit < numUnits; unit++) {
			linked[unit] = 0;
		}
		file = FileOpen("LinkText.dat", "rt", NULL);
		if (!file) {
			DebugFatal("LoadGraphics", "Cannot open file");
		}
		do {
			status = ReadLinkText(unitName, baseName, turretName, iconName, bulletName, secondaryBulletName, buildupName,
				&buildupFrames, &buildupFramesToShow, animationName, &animationFrames, &animationFlags, &animationSpeed, file);
			if (status != eSetupReadFailure) {
				linkLine++;
				bf isUnit = false;
				bf isBuilding = false;
				s4 type = GetTypeIndex(unitName, gUnitResourceNames[0], kMaxAllowableUnitTypes, kResourceNameBytes);
				if (type != kMaxAllowableUnitTypes) {
					isUnit = true;
				}
				if (!isUnit) {
					type = GetTypeIndex(unitName, gBuildingResourceNames[0], kMaxAllowableBuildingTypes, kResourceNameBytes);
					if (type != kMaxAllowableBuildingTypes) {
						isBuilding = true;
					}
				}
				if (!isUnit && !isBuilding) {
					DebugFatal("Identification", "Couldn't identify unit name %c%s%c (unit %d)\n", '"', unitName, '"', linkLine);
				}
				bf foundBase = false, foundTurret = false;
				linked[type] = 1;
				if (isUnit) {
					for (u4 index = 0; index < unitArtCount; index++) {
						if (!strcmp(unitArtNames[index], baseName)) {
							foundBase = true;
							baseArt = index;
						} else if (!strcmpi(baseName, "NONE")) {
							foundBase = true;
							baseArt = -1;
						}
						if (!strcmp(unitArtNames[index], turretName)) {
							foundTurret = true;
							turretArt = index;
						} else if (!strcmpi(turretName, "NONE")) {
							foundTurret = true;
							turretArt = -1;
						}
					}
				} else {
					for (u4 index = 0; index < buildingArtCount; index++) {
						if (!strcmp(buildingArtNames[index], baseName)) {
							foundBase = true;
							baseArt = index;
						} else if (!strcmpi(baseName, "NONE")) {
							foundBase = true;
							baseArt = -1;
						}
						if (!strcmp(buildingArtNames[index], turretName)) {
							foundTurret = true;
							turretArt = index;
						} else if (!strcmpi(turretName, "NONE")) {
							foundTurret = true;
							turretArt = -1;
						}
					}
				}
				if (!foundBase) {
					wsprintf(baseMessage, "Couldn't identify base name %c%s%c in unit %c%s%c (unit %d)\n", '"', baseName, '"', '"', unitName, '"', numUnits);
					DebugFatal("Identification", baseMessage);
				}
				if (!foundTurret) {
					wsprintf(turretMessage, "Couldn't identify turret name %c%s%c in unit %c%s%c (unit %d)\n", '"', turretName, '"', '"', unitName, '"', numUnits);
					DebugFatal("Identification", turretMessage);
				}
				if (isUnit) {
					if (type >= kMaxAllowableUnitTypes) {
						DebugFatal("LoadGraphics", "unitType >= kMaxAllowableUnitTypes");
					}
					gUnitTemplateAttributes[type].unitArtIndex = baseArt;
					gUnitTemplateAttributes[type].barrelArtIndex = turretArt;
					if (strstr(unitName, "FRIGATE")) gTemplateGroupIDs.frigate = type;
					if (strstr(unitName, "MCV")) gTemplateGroupIDs.mcv = type;
					if (strstr(unitName, "CARRYALL")) gTemplateGroupIDs.carryall = type;
					if (strstr(unitName, "HARVESTER")) gTemplateGroupIDs.harvester = type;
					if (strstr(unitName, "ORNITHOPTER")) gTemplateGroupIDs.ornithopter = type;
					if (strstr(unitName, "DEATH HAND")) gTemplateGroupIDs.deathHand = type;
					if (strstr(unitName, "SABOTEUR")) gTemplateGroupIDs.saboteur = type;
					if (strstr(unitName, "FREMEN")) gTemplateGroupIDs.fremen = type;
					if (!gReadBinaries && strcmpi(iconName, "NONE")) {
						gUnitUIIcons[type] = CreateSurfaceWithBMP(iconName, eImageBitDepthIndexed8, gPixelFormat, 0, 0, gSidebarIconWidth, gSidebarIconImageHeight, true, false, true);
					}
					if (baseArt >= 0) {
						if (turretArt >= 0 && gUnitArtDirectionCounts[baseArt] != gUnitArtDirectionCounts[turretArt]) {
							DebugFatal("SETUP", "Different rotations for base and turret for unit %s", unitName);
						}
						u4 directions = gUnitArtDirectionCounts[baseArt];
						u1 halfStep = kFacingCount / (s4)(directions * 2);
						for (direction = 0; direction < kFacingCount; direction++) {
							gUnitTemplateAttributes[type].directionFrames[direction] = (direction + halfStep) * directions / kFacingCount % directions;
						}
					}
					u1 weapon;
					if (!strcmpi(bulletName, "NONE")) {
						weapon = kNoWeapon;
					} else {
						weapon = GetTypeIndex(bulletName, gBulletTemplateNames[0], gBulletTypeNum, kTemplateNameBytes);
						if (weapon == gBulletTypeNum) {
							DebugFatal("LoadGraphics", "Can't find %s in bulletList", bulletName);
						}
					}
					gUnitTemplateAttributes[type].primaryWeapon = weapon;
					if (!strcmpi(secondaryBulletName, "NONE")) {
						weapon = kNoWeapon;
					} else {
						weapon = GetTypeIndex(secondaryBulletName, gBulletTemplateNames[0], gBulletTypeNum, kTemplateNameBytes);
						if (weapon == gBulletTypeNum) {
							DebugFatal("LoadGraphics", "Can't find %s in bulletList", secondaryBulletName);
						}
					}
					gUnitTemplateAttributes[type].secondaryWeapon = weapon;
				} else {
					if (type < 0 || type >= kMaxAllowableBuildingTypes) {
						DebugFatal("LoadGraphics", "unitType >= kMaxAllowableBuildingTypes");
					}
					gBuildingTemplateAttributes[type].buildupFramesToShow = buildupFramesToShow;
					gBuildingTemplateAttributes[type].buildingArtIndex = baseArt;
					gBuildingTemplateAttributes[type].barrelArtIndex = turretArt;
					if (!gReadBinaries) {
						gBuildingUIIcons[type] = CreateSurfaceWithBMP(iconName, eImageBitDepthIndexed8, gPixelFormat, 0, 0, gSidebarIconWidth, gSidebarIconImageHeight, true, false, true);
					}
					if (turretArt >= 0) {
						u4 rotations = gBuildingArtDirectionCounts[turretArt];
						for (direction = 0; direction < kFacingCount; direction++) {
							gBuildingTemplateAttributes[type].directionFrames[direction] = direction * rotations / kFacingCount;
						}
					}
					u1 weapon;
					if (!strcmpi(bulletName, "NONE")) {
						weapon = kNoWeapon;
					} else {
						weapon = GetTypeIndex(bulletName, gBulletTemplateNames[0], gBulletTypeNum, kTemplateNameBytes);
						if (weapon == gBulletTypeNum) {
							DebugFatal("LoadGraphics", "Can't find %s in bulletList", bulletName);
						}
					}
					gBuildingTemplateAttributes[type].primaryWeapon = weapon;
					if (!strcmpi(secondaryBulletName, "NONE")) {
						weapon = kNoWeapon;
					} else {
						weapon = GetTypeIndex(secondaryBulletName, gBulletTemplateNames[0], gBulletTypeNum, kTemplateNameBytes);
						if (weapon == gBulletTypeNum) {
							DebugFatal("LoadGraphics", "Can't find %s in bulletList", secondaryBulletName);
						}
					}
					gBuildingTemplateAttributes[type].secondaryWeapon = weapon;
					if (!strcmpi(buildupName, "NONE")) {
						gBuildupArtFrames[type] = 0;
					} else {
						gBuildingTemplateAttributes[type].buildupArt = type;
						gBuildupArtFrames[type] = buildupFrames;
						u1 index = GetTypeIndex(buildupName, gBuildingResourceNames[0], gBuildingTypeNum, kResourceNameBytes);
						if (index != gBuildingTypeNum) {
							gBuildingTemplateAttributes[type].buildupArt = index;
						} else if (buildupFrames) {
							if (buildupFrames > kMaxBuildingFrames) {
								DebugFatal("LoadGraphics", "kMaxBuildingFrames exceeded");
							}
							if (!gReadBinaries) {
								u1 bitmapDepth;
								GetBMPData(buildupName, &bitmapWidth, &bitmapHeight, &bitmapDepth);
								width = bitmapWidth / buildupFrames;
								height = bitmapHeight;
								TImage *sheet = CreateSurfaceWithBMP(buildupName, bitmapDepth, gPixelFormat, 0, 0, 0, 0, true, true, true);
								if (gDoAdjustPalette) {
									AdjustPalette((u2 *)sheet->palette->data, kImagePaletteEntryCount);
								}
								for (frame = 0; frame < buildupFrames; frame++) {
									rect.left = width * frame;
									rect.top = 0;
									rect.right = width * (frame + 1);
									rect.bottom = height;
									gBuildingBuildupImages[type][frame] = CreateTImage(width, height, bitmapDepth, "Build Anim");
									BlitTImage(gBuildingBuildupImages[type][frame], 0, 0, sheet, &rect, 0, 0);
									gBuildingBuildupImages[type][frame]->xOffset = 0;
									gBuildingBuildupImages[type][frame]->yOffset = gBuildingBuildupImages[type][frame]->height;
									if (sheet->palette) {
										gBuildingBuildupImages[type][frame]->palette = SharePalette(sheet->palette);
									}
									gBuildingBuildupImages[type][frame] = CropTImage(gBuildingBuildupImages[type][frame], 0);
								}
								FreeTImage(sheet);
							}
						}
					}
					if (!strcmpi(animationName, "NONE")) {
						gBuildingAnimationFrames[type] = 0;
					} else {
						u1 index = GetTypeIndex(animationName, gBuildingResourceNames[0], gBuildingTypeNum, kResourceNameBytes);
						if (index != gBuildingTypeNum) {
							gBuildingTemplateAttributes[type].buildingAnimation = index;
							gBuildingTemplateAttributes[type].flags |= BTFLAGS_HASANIMATION;
							gBuildingTemplateAttributes[type].animationSpeed = animationSpeed;
							if (animationFlags) {
								gBuildingTemplateAttributes[type].flags |= BTFLAGS_ANIMATIONLOOPING;
							}
						} else if (animationFrames) {
							gBuildingAnimationFrames[type] = animationFrames;
							gBuildingTemplateAttributes[type].flags |= BTFLAGS_HASANIMATION;
							gBuildingTemplateAttributes[type].animationSpeed = animationSpeed;
							gBuildingTemplateAttributes[type].buildingAnimation = type;
							if (animationFlags) {
								gBuildingTemplateAttributes[type].flags |= BTFLAGS_ANIMATIONLOOPING;
							}
							if (!gReadBinaries) {
								u1 bitmapDepth;
								GetBMPData(animationName, &bitmapWidth, &bitmapHeight, &bitmapDepth);
								width = bitmapWidth / animationFrames;
								height = bitmapHeight;
								TImage *sheet = CreateSurfaceWithBMP(animationName, bitmapDepth, gPixelFormat, 0, 0, 0, 0, true, true, true);
								if (gDoAdjustPalette) {
									AdjustPalette((u2 *)sheet->palette->data, kImagePaletteEntryCount);
								}
								for (frame = 0; frame < animationFrames; frame++) {
									animationRect.left = width * frame;
									animationRect.top = 0;
									animationRect.right = width * (frame + 1);
									animationRect.bottom = height;
									gBuildingAnimationImages[type][frame] = CreateTImage(width, height, bitmapDepth, "Build Anim");
									BlitTImage(gBuildingAnimationImages[type][frame], 0, 0, sheet, &animationRect, 0, 0);
									gBuildingAnimationImages[type][frame]->xOffset = 0;
									gBuildingAnimationImages[type][frame]->yOffset = gBuildingAnimationImages[type][frame]->height;
									gBuildingAnimationImages[type][frame] = CropTImage(gBuildingAnimationImages[type][frame], 0);
									if (sheet->palette) {
										gBuildingAnimationImages[type][frame]->palette = SharePalette(sheet->palette);
									}
								}
								FreeTImage(sheet);
							}
						}
					}
				}
			}
		} while (status != eSetupReadFailure);
		FileClose(file);
		if (!gReadBinaries) {
			if (gBitsPerPixel == eImageBitDepthIndexed8) {
				gBuildingConstructionIconImage = CreateTImageCopy(gBuildingUIIcons[0]);
			} else {
				gBuildingConstructionIconImage = CreateTImage(gBuildingUIIcons[0]->width, gBuildingUIIcons[0]->height, eImageBitDepthRGB16, "CONSTRUCTION8");
			}
			for (u4 index = 0; index < ARRAY_SIZE(gUnitConstructionIconImages); index++) {
				if (gUnitUIIcons[index]) {
					if (gBitsPerPixel == eImageBitDepthIndexed8) {
						gUnitConstructionIconImages[index] = CreateTImageCopy(gUnitUIIcons[index]);
					} else {
						gUnitConstructionIconImages[index] = CreateTImage(gUnitUIIcons[index]->width, gUnitUIIcons[index]->height, eImageBitDepthRGB16, "CONSTRUCTION16");
					}
				}
			}
		}
		for (u4 index = 0; index < numUnits; index++) {
			if (!linked[index]) {
				wsprintf(turretMessage, "Unit %c%s%c not found in LINKTEXT.DAT", '"', gUnitResourceNames[index], '"');
				DebugFatal("Error", turretMessage);
			}
		}
		ReadDataTypes();
		ReadSmokeData();
		if (gWriteBinaries) {
			file = FileOpen("bin\\Templates.bin", "wb", NULL);
			if (file) {
				FileWrite(gUnitTemplateAttributes, 1, sizeof(gUnitTemplateAttributes), file);
				FileWrite(gBuildingTemplateAttributes, 1, sizeof(gBuildingTemplateAttributes), file);
				FileWrite(gBulletTemplateAttributes, 1, sizeof(gBulletTemplateAttributes), file);
				FileWrite(gExplosionAttributes, 1, sizeof(gExplosionAttributes), file);
				FileWrite(gUnitArtFrameCounts, 1, sizeof(gUnitArtFrameCounts), file);
				FileWrite(gUnitArtDirectionCounts, 1, sizeof(gUnitArtDirectionCounts), file);
				FileWrite(&gNumUnitElements, 1, sizeof(gNumUnitElements), file);
				FileWrite(&gUnitTypeNum, 1, sizeof(gUnitTypeNum), file);
				FileWrite(&gNumExplosionElements, 1, sizeof(gNumExplosionElements), file);
				FileWrite(gExplosionArtFrameCounts, 1, sizeof(gExplosionArtFrameCounts), file);
				FileWrite(&gExplosionTypeNum, 1, sizeof(gExplosionTypeNum), file);
				FileWrite(&gNumBulletElements, 1, sizeof(gNumBulletElements), file);
				FileWrite(gBulletArtDirectionCounts, 1, sizeof(gBulletArtDirectionCounts), file);
				FileWrite(&gBulletTypeNum, 1, sizeof(gBulletTypeNum), file);
				FileWrite(&gNumBuildingElements, 1, sizeof(gNumBuildingElements), file);
				FileWrite(gBuildingArtDirectionCounts, 1, sizeof(gBuildingArtDirectionCounts), file);
				FileWrite(&gBuildingTypeNum, 1, sizeof(gBuildingTypeNum), file);
				FileWrite(gBuildingResourceNames, 1, sizeof(gBuildingResourceNames), file);
				FileWrite(gBulletTemplateNames, 1, sizeof(gBulletTemplateNames), file);
				FileWrite(gExplosionTemplateNames, 1, sizeof(gExplosionTemplateNames), file);
				FileWrite(gUnitResourceNames, 1, sizeof(gUnitResourceNames), file);
				FileWrite(gUnitTemplateNames, 1, sizeof(gUnitTemplateNames), file);
				FileWrite(gBuildingTemplateNames, 1, sizeof(gBuildingTemplateNames), file);
				FileWrite(&gTemplateGroupIDs, 1, sizeof(gTemplateGroupIDs), file);
				FileWrite(gExplosionArtFlags, 1, sizeof(gExplosionArtFlags), file);
				FileWrite(gBuildingAnimationFrames, 1, sizeof(gBuildingAnimationFrames), file);
				FileWrite(gBuildupArtFrames, 1, sizeof(gBuildupArtFrames), file);
				FileWrite(&gSetupBuildingTemplateCount, 1, sizeof(gSetupBuildingTemplateCount), file);
				FileWrite(&gSetupUnitTemplateCount, 1, sizeof(gSetupUnitTemplateCount), file);
				FileClose(file);
			}
			if (gWriteBinaries) {
				CHECK_RESOURCE_FORMAT();
				if (gBitsPerPixel == eImageBitDepthIndexed8) {
					AddTImagesToResource("data.r8");
				} else {
					AddTImagesToResource("data.r16");
				}
			}
		}
	} else {
		file = FileOpen("bin\\Templates.bin", "rb", NULL);
		if (!file) {
			FileFatal("bin\\Templates.bin", false);
		} else {
			FileRead(gUnitTemplateAttributes, 1, sizeof(gUnitTemplateAttributes), file);
			FileRead(gBuildingTemplateAttributes, 1, sizeof(gBuildingTemplateAttributes), file);
			FileRead(gBulletTemplateAttributes, 1, sizeof(gBulletTemplateAttributes), file);
			FileRead(gExplosionAttributes, 1, sizeof(gExplosionAttributes), file);
			FileRead(gUnitArtFrameCounts, 1, sizeof(gUnitArtFrameCounts), file);
			FileRead(gUnitArtDirectionCounts, 1, sizeof(gUnitArtDirectionCounts), file);
			FileRead(&gNumUnitElements, 1, sizeof(gNumUnitElements), file);
			FileRead(&gUnitTypeNum, 1, sizeof(gUnitTypeNum), file);
			FileRead(&gNumExplosionElements, 1, sizeof(gNumExplosionElements), file);
			FileRead(gExplosionArtFrameCounts, 1, sizeof(gExplosionArtFrameCounts), file);
			FileRead(&gExplosionTypeNum, 1, sizeof(gExplosionTypeNum), file);
			FileRead(&gNumBulletElements, 1, sizeof(gNumBulletElements), file);
			FileRead(gBulletArtDirectionCounts, 1, sizeof(gBulletArtDirectionCounts), file);
			FileRead(&gBulletTypeNum, 1, sizeof(gBulletTypeNum), file);
			FileRead(&gNumBuildingElements, 1, sizeof(gNumBuildingElements), file);
			FileRead(gBuildingArtDirectionCounts, 1, sizeof(gBuildingArtDirectionCounts), file);
			FileRead(&gBuildingTypeNum, 1, sizeof(gBuildingTypeNum), file);
			FileRead(gBuildingResourceNames, 1, sizeof(gBuildingResourceNames), file);
			FileRead(gBulletTemplateNames, 1, sizeof(gBulletTemplateNames), file);
			FileRead(gExplosionTemplateNames, 1, sizeof(gExplosionTemplateNames), file);
			FileRead(gUnitResourceNames, 1, sizeof(gUnitResourceNames), file);
			FileRead(gUnitTemplateNames, 1, sizeof(gUnitTemplateNames), file);
			FileRead(gBuildingTemplateNames, 1, sizeof(gBuildingTemplateNames), file);
			FileRead(&gTemplateGroupIDs, 1, sizeof(gTemplateGroupIDs), file);
			FileRead(gExplosionArtFlags, 1, sizeof(gExplosionArtFlags), file);
			FileRead(gBuildingAnimationFrames, 1, sizeof(gBuildingAnimationFrames), file);
			FileRead(gBuildupArtFrames, 1, sizeof(gBuildupArtFrames), file);
			FileRead(&gSetupBuildingTemplateCount, 1, sizeof(gSetupBuildingTemplateCount), file);
			FileRead(&gSetupUnitTemplateCount, 1, sizeof(gSetupUnitTemplateCount), file);
			FileClose(file);
			InitLensData(kLensImageMaxDimension);
		}
		ReadDataTypes();
		ReadSmokeData();
		ReadArmour();
		ReadSpeed();
		if (gBitsPerPixel == eImageBitDepthIndexed8) {
			LoadTemplateResource("data.r8");
		} else {
			LoadTemplateResource("data.r16");
		}
	}
}

// 0x00469790
void SetupMapStuff(ch *unusedFilename)
{
	u1 objectX[kMaxMapObjects];
	u1 objectY[kMaxMapObjects];
	u4 objects[kMaxMapObjects];
	u4 x, y;
	u1 index;
	u1 addX, addY;
	u1 side;
	s4 mcv;
	u1 spawn = 0xFF;
	u4 objectCount = 0;
	u4 wormCount = 0;
	u1 totalPlayers;
	u1 unitType = 0xFF;
	u1 objectSide;
	u4 command;
	u4 farthest;
	u4 nearest;
	u1 other;
	s4 dx, dy;
	u4 distance;
	gSpawnLocationCount = 0;
	for (y = 0; y < gGameMap.height; y++) {
		for (x = 0; x < gGameMap.width; x++) {
			command = gGameMap.map[gCellRows[y] + x].flags;
			gGameMap.map[gCellRows[y] + x].flags = gMapTileFlags[gGameMap.map[gCellRows[y] + x].tileIndex];
			switch (command) {
			case eSetupMapEmpty:
				break;
			case eSetupMapSparseSpice:
				gGameMap.map[gCellRows[y] + x].tileIndex = kSparseSpiceTile;
				gGameMap.map[gCellRows[y] + x].flags = eMapSpiceLevel2 | CFLAGS_DRIVEABLE | CFLAGS_WALKABLE | CFLAGS_SAND;
				break;
			case eSetupMapDenseSpice:
				gGameMap.map[gCellRows[y] + x].tileIndex = kDenseSpiceTile;
				gGameMap.map[gCellRows[y] + x].flags = eMapSpiceLevel4 | CFLAGS_DRIVEABLE | CFLAGS_WALKABLE | CFLAGS_SAND;
				break;
			case eSetupMapSuperDenseSpice:
				DebugFatal("Setup.cpp", "SuperDense spice found on map %d,%d", x, y);
				break;
			case eSetupMapPlayerFlag:
				if (gSpawnLocationCount >= kMaxSides) {
					DebugFatal("Setup.CPP", "Too many flags on map");
				}
				gSpawnLocations[gSpawnLocationCount].x = x;
				gSpawnLocations[gSpawnLocationCount].y = y;
				gUsedSpawnLocations[gSpawnLocationCount] = false;
				gSpawnLocationCount++;
				break;
			case eSetupMapBloom5:
#line SOURCE_LINE(5386, 5386, 5490) SOURCE_FILE(Setup.cpp)
				PlaceCrate(x, y, Random(__FILE__, __LINE__) % kSpiceBloomDelayRangeTicks + kSpiceBloomMinDelayTicks, eCrateRepeatingSpiceBloom, kSpiceBloomImageIndex, 5);
#line 3560 SOURCE_FILE(Setup.cpp)
				gGameMap.map[gCellRows[y] + x].tileIndex = kSparseSpiceTile;
				gGameMap.map[gCellRows[y] + x].flags = eMapSpiceLevel2 | CFLAGS_HASCRATE | CFLAGS_DRIVEABLE | CFLAGS_WALKABLE | CFLAGS_SAND;
				break;
			case eSetupMapBloom10:
#line SOURCE_LINE(5392, 5392, 5496) SOURCE_FILE(Setup.cpp)
				PlaceCrate(x, y, Random(__FILE__, __LINE__) % kSpiceBloomDelayRangeTicks + kSpiceBloomMinDelayTicks, eCrateRepeatingSpiceBloom, kSpiceBloomImageIndex, 10);
#line 3567 SOURCE_FILE(Setup.cpp)
				gGameMap.map[gCellRows[y] + x].tileIndex = kSparseSpiceTile;
				gGameMap.map[gCellRows[y] + x].flags = eMapSpiceLevel2 | CFLAGS_HASCRATE | CFLAGS_DRIVEABLE | CFLAGS_WALKABLE | CFLAGS_SAND;
				break;
			case eSetupMapBloom25:
#line SOURCE_LINE(5398, 5398, 5502) SOURCE_FILE(Setup.cpp)
				PlaceCrate(x, y, Random(__FILE__, __LINE__) % kSpiceBloomDelayRangeTicks + kSpiceBloomMinDelayTicks, eCrateRepeatingSpiceBloom, kSpiceBloomImageIndex, 25);
#line 3574 SOURCE_FILE(Setup.cpp)
				gGameMap.map[gCellRows[y] + x].tileIndex = kSparseSpiceTile;
				gGameMap.map[gCellRows[y] + x].flags = eMapSpiceLevel2 | CFLAGS_HASCRATE | CFLAGS_DRIVEABLE | CFLAGS_WALKABLE | CFLAGS_SAND;
				break;
			case eSetupMapBloom50:
#line SOURCE_LINE(5404, 5404, 5508) SOURCE_FILE(Setup.cpp)
				PlaceCrate(x, y, Random(__FILE__, __LINE__) % kSpiceBloomDelayRangeTicks + kSpiceBloomMinDelayTicks, eCrateRepeatingSpiceBloom, kSpiceBloomImageIndex, 50);
#line 3581 SOURCE_FILE(Setup.cpp)
				gGameMap.map[gCellRows[y] + x].tileIndex = kSparseSpiceTile;
				gGameMap.map[gCellRows[y] + x].flags = eMapSpiceLevel2 | CFLAGS_HASCRATE | CFLAGS_DRIVEABLE | CFLAGS_WALKABLE | CFLAGS_SAND;
				break;
			case eSetupMapBloom255:
#line SOURCE_LINE(5410, 5410, 5514) SOURCE_FILE(Setup.cpp)
				PlaceCrate(x, y, Random(__FILE__, __LINE__) % kSpiceBloomDelayRangeTicks + kSpiceBloomMinDelayTicks, eCrateRepeatingSpiceBloom, kSpiceBloomImageIndex, 255);
#line 3588 SOURCE_FILE(Setup.cpp)
				gGameMap.map[gCellRows[y] + x].tileIndex = kSparseSpiceTile;
				gGameMap.map[gCellRows[y] + x].flags = eMapSpiceLevel2 | CFLAGS_HASCRATE | CFLAGS_DRIVEABLE | CFLAGS_WALKABLE | CFLAGS_SAND;
				break;
			default:
				/// #BUG A map command of 1000 or more can index past gTileTemplateData.
				if (gTileTemplateData[command] != kMapObjectAbsent) {
					/// #BUG The 1001st object overruns all three arrays.
					objectX[objectCount] = x;
					objectY[objectCount] = y;
					switch (command) {
					case eSetupMapConcrete2x2:
						objects[objectCount++] = MAPOBJECTFLAGS_BUILDING | eSetupMapObjectConcrete2x2;
						break;
					case eSetupMapConcrete3x3:
						objects[objectCount++] = MAPOBJECTFLAGS_BUILDING | eSetupMapObjectConcrete3x3;
						break;
					case eSetupMapConcrete4x4:
						objects[objectCount++] = MAPOBJECTFLAGS_BUILDING | eSetupMapObjectConcrete4x4;
						break;
					default:
						objects[objectCount++] = gTileTemplateData[command];
						break;
					}
				}
				break;
			}
		}
	}
	GenerateRadarMap();
	if (gSpawnLocationCount != kMaxSides && (gGameType == GameTypeSkirmish || gIsNetworkGame)) {
		DebugFatal("Setup.cpp", "Map needs %d flags (found %d)", kMaxSides, gSpawnLocationCount);
	}
	RECT region = {0, 0, gGameMap.width, gGameMap.height};
	UpdateSpiceInRegion(&region);
	if (gIsNetworkGame || gGameType == GameTypeSkirmish) {
		if (gGameType == GameTypeSkirmish) {
			gTotalPlayers = 1;
		}
		for (side = 0; side < kMaxSides; side++) gAIArray[side].fIsAI = false;
		index = max(gTotalPlayers, 1);
		for (side = 1; side < kMaxSides; side++) {
			memcpy(&gAIArray[side], &gAIArray[0], sizeof(CEnemyAI));
			gAIArray[side].fSide = side;
		}
		for (side = index; side < index + gNetAIPlayers; side++) { /// #BUG Too many players can overrun gSideHouseIDs before the player count check.
#line SOURCE_LINE(5536, 5536, 5640) SOURCE_FILE(Setup.cpp)
			gSideHouseIDs[side] = Random(__FILE__, __LINE__) % 3;
#line 3636 SOURCE_FILE(Setup.cpp)
			GetSide(side)->fHouseID = gSideHouseIDs[side];
			gAIArray[side].fSide = side;
			gAIArray[side].fIsAI = true;
		}
		mcv = -1;
		for (side = 0; side < kMaxAllowableUnitTypes; side++) {
			if (gUnitTemplateAttributes[side].behavior == eUnitBehaviorMCV) mcv = side;
		}
		totalPlayers = max(gTotalPlayers, 1) + gNetAIPlayers;
		if (mcv != -1) {
			if (totalPlayers > 8) DebugFatal("SETUP.CPP", "totalPlayers has silly value (%d, %d [AI])", gTotalPlayers, gNetAIPlayers);
			for (side = 0; side < totalPlayers; side++) {
				if (!side) {
#line SOURCE_LINE(5568, 5568, 5672) SOURCE_FILE(Setup.cpp)
					spawn = Random(__FILE__, __LINE__) % gSpawnLocationCount;
#line 3652 SOURCE_FILE(Setup.cpp)
				} else {
					farthest = 0;
					for (index = 0; index < gSpawnLocationCount; index++) {
						if (!gUsedSpawnLocations[index]) {
							nearest = 0xFFFFF;
							for (other = 0; other < gSpawnLocationCount; other++) {
								if (index != other && gUsedSpawnLocations[other] == true) {
									dx = gSpawnLocations[index].x - gSpawnLocations[other].x;
									dy = gSpawnLocations[index].y - gSpawnLocations[other].y;
									distance = sqrt(dx * dx + dy * dy);
									if (distance < nearest) nearest = distance;
								}
							}
							if (nearest > farthest) {
								spawn = index;
								farthest = nearest;
							}
						}
					}
				}
				gUsedSpawnLocations[spawn] = true;
				x = (u1)gSpawnLocations[spawn].x;
				y = (u1)gSpawnLocations[spawn].y;
				addX = x;
				addY = y;
				FindWalkableAndDriveableTile(&addX, &addY, 6);
				ModelAddUnit(side, GetSide(side)->MyVersionOfUnit(gUnitTemplateAttributes[mcv].logicalGroup, false), addX, addY, addX, addY, 0, 0);
				for (other = 0; other < gNetUnitCount; other++) {
					if (gMissionTechPositions[gNetTechLevel][other].atreidesUnit != -1) {
						s4 unitX = x + gMissionTechPositions[gNetTechLevel][other].spawnOffsetX;
						s4 unitY = y + gMissionTechPositions[gNetTechLevel][other].spawnOffsetY;
						if (unitX < 0) unitX = 0;
						if (unitY < 0) unitY = 0;
						if (unitX > gGameMap.width - 1) unitX = gGameMap.width - 1;
						if (unitY > gGameMap.height - 1) unitY = gGameMap.height - 1;
						u1 house = gSideHouseIDs[side];
						switch (house) {
						case eSideHouseAtreides:
							unitType = GetSide(side)->MyVersionOfUnit(gMissionTechPositions[gNetTechLevel][other].atreidesUnit, false);
							break;
						case eSideHouseHarkonnen:
							unitType = GetSide(side)->MyVersionOfUnit(gMissionTechPositions[gNetTechLevel][other].harkonnenUnit, false);
							break;
						case eSideHouseOrdos:
							unitType = GetSide(side)->MyVersionOfUnit(gMissionTechPositions[gNetTechLevel][other].ordosUnit, false);
							break;
						default:
							DebugFatal("SETUP.CPP", "Illegal side!");
							break;
						}
						addX = unitX;
						addY = unitY;
						FindWalkableAndDriveableTile(&addX, &addY, 6);
						ModelAddUnit(side, unitType, addX, addY, addX, addY, 0, 0);
					}
				}
				for (x = 0; x < objectCount; x++) {
					objectSide = (objects[x] & kMapObjectSideMask) >> kMapObjectSideShift;
					if (!(objects[x] & MAPOBJECTFLAGS_BUILDING)) {
						u1 type = GetSide(objectSide)->MyVersionOfUnit(objects[x], false);
						if (gUnitTemplateAttributes[type].behavior == eUnitBehaviorSandworm) {
							wormCount++;
							if ((!gIsNetworkGame && gGameType != GameTypeSkirmish) || wormCount <= gNetWorms) {
								addX = objectX[x];
								addY = objectY[x];
								ModelAddUnit(objectSide, type, addX, addY, addX, addY, 0, 0);
							}
						}
					}
				}
			}
		} else {
			DebugFatal("Setup.cpp", "There is no MCV!");
		}
	} else {
		for (x = 0; x < objectCount; x++) {
			objectSide = (objects[x] & kMapObjectSideMask) >> kMapObjectSideShift;
			if (objects[x] & MAPOBJECTFLAGS_BUILDING) {
				switch (objects[x] & kMapObjectCodeMask) {
				case eSetupMapObjectConcrete2x2:
					AddConcrete(7, GetSide(7)->MyVersionOfBuilding(gTemplateGroupIDs.concreteGroup, false), objectX[x], objectY[x], true, 0x33);
					break;
				case eSetupMapObjectConcrete3x3:
					AddConcrete(7, GetSide(7)->MyVersionOfBuilding(gTemplateGroupIDs.concreteGroup, false), objectX[x], objectY[x], true, 0x777);
					break;
				case eSetupMapObjectConcrete4x4:
					AddConcrete(7, GetSide(7)->MyVersionOfBuilding(gTemplateGroupIDs.concreteGroup, false), objectX[x], objectY[x], true, 0xFFFF);
					break;
				default:
					ModelAddBuilding(objectSide, GetSide(objectSide)->MyVersionOfBuilding(objects[x], false), objectX[x], objectY[x], true, false, false);
					break;
				}
			} else {
				u1 type = GetSide(objectSide)->MyVersionOfUnit(objects[x], false);
				ModelAddUnit(objectSide, type, objectX[x], objectY[x], objectX[x], objectY[x], 0, 0);
				if (gUnitTemplateAttributes[type].behavior == eUnitBehaviorSandworm) wormCount++;
			}
		}
		if (!wormCount) DebugFatal("Setup.cpp", "No worms found on this map (%s)", gMissionMap);
	}
}

// 0x0046A300
void UnloadMouse()
{
	if (gReadBinaries) {
		if (!gMouseRes) {
			DebugFatal("Setup", "Mouse res not loaded");
		}
		MemoryFree(gMouseRes);
		gMouseRes = 0;
		return;
	}
	for (s4 bank = 0; bank < 33; bank++) {
		for (s4 frame = 0; frame < 8; frame++) {
			FreeTImage(gMouseImages[bank][frame]);
		}
	}
	FreeTImage(gMouseSavedImage);
}

// 0x0046A380
void FreeSidebarImages()
{
	for (s4 button = 0; button < eSidebarButtonCount; button++) {
		for (s4 state = 0; state < 3; state++) {
			FreeTImage(gSidebarButtons[button].images[state]);
		}
	}
	FreeTImage(gPowerBarImages[eDisplayPowerBarBackground]);
	FreeTImage(gPowerBarImages[eDisplayPowerBarLow]);
	FreeTImage(gPowerBarImages[eDisplayPowerBarMedium]);
	FreeTImage(gPowerBarImages[eDisplayPowerBarFull]);
	FreeTImage(gDisplayWinImage);
	FreeTImage(gDisplayLoseImage);
}

// 0x0046A410
void FreeResources()
{
	if (!gReadBinaries) {
		for (s4 i = 0; i < kTilesetResourceCount; i++) {
			FreeTImage(gTilesetResource[i]);
			gTilesetResource[i] = 0;
		}
	} else {
		MemoryFree(gResourceFileBuffer);
	}
}

// 0x0046A450
void FreeTemplateImages()
{
	if (!gReadBinaries) {
		FreeTImage(gBuildingPlacementClearImage);
		FreeTImage(gBuildingPlacementBlockedImage);
		FreeTImage(gBuildingPlacementConcreteImage);
		FreeTImage(gSpannerImage);
		FreeTImage(gSidebarEmptyIconImage);
		FreeTImage(gSelectionTopLeftImage);
		FreeTImage(gSelectionTopRightImage);
		FreeTImage(gSelectionBottomLeftImage);
		FreeTImage(gSelectionBottomRightImage);
		for (s4 index = 0; index < 6; index++) {
			FreeTImage(gTemplateBarImages[index]);
		}
		for (index = 0; index < 2; index++) {
			FreeTImage(gTemplateBlobImages[index]);
		}
		for (index = 0; index < 10; index++) {
			FreeTImage(gTemplateNumberImages[index]);
		}
		for (index = 0; index < 11; index++) {
			FreeTImage(gCreditNumberImages[index]);
		}
		for (index = 0; index < 64; index++) {
			FreeTImage(gShroudImages[index]);
		}
		for (index = 0; index < 8; index++) {
			FreeTImage(gTemplateCrateImages[index]);
		}
		for (index = 0; index < 4; index++) {
			FreeTImage(gTemplateMiscIconImages[index]);
		}
		for (index = 0; index < 2; index++) {
			for (s4 row = 0; row < kCraterImagePairs; row++) {
				FreeTImage(gCraterImages[row * 2 + index]);
			}
		}
		for (index = 0; index < 16; index++) {
			FreeTImage(gTemplateStealthImages[index]);
		}
		for (index = 0; index < 12; index++) {
			FreeTImage(gTemplateUnstealthImages[index]);
		}
	}
	if (!gReadBinaries) {
		for (s4 element = 0; element < gNumUnitElements; element++) {
			for (s4 frame = 0; frame < gUnitArtFrameCounts[element]; frame++) {
				for (s4 direction = 0; direction < gUnitArtDirectionCounts[element]; direction++) {
					FreeTImage(gUnitElements[element][frame][direction]);
				}
			}
		}
	}
	gNumUnitElements = 0;
	if (!gReadBinaries) {
		for (s4 element = 0; element < gNumBuildingElements; element++) {
			FreeTImage(gBuildingDataImages[element]);
			for (s4 direction = 0; direction < gBuildingArtDirectionCounts[element]; direction++) {
				FreeTImage(gBuildingElements[element][direction]);
				FreeTImage(gBuildingAlternateElements[element][direction]);
			}
		}
	}
	gNumBuildingElements = 0;
	if (!gReadBinaries) {
		for (s4 element = 0; element < gBulletTypeNum; element++) {
			for (s4 direction = 0; direction < gBulletArtDirectionCounts[element]; direction++) {
				FreeTImage(gBulletElements[element][direction]);
			}
		}
	}
	gBulletTypeNum = 0;
	gNumBulletElements = 0;
	if (!gReadBinaries) {
		for (s4 element = 0; element < gExplosionTypeNum; element++) {
			for (s4 frame = 0; frame < gExplosionArtFrameCounts[element]; frame++) {
				FreeTImage(gExplosionElements[element][frame]);
			}
		}
	}
	gExplosionTypeNum = 0;
	gNumExplosionElements = 0;
	if (!gReadBinaries) {
		for (s4 type = 0; type < gUnitTypeNum; type++) {
			FreeTImage(gUnitUIIcons[type]);
		}
		for (s4 index = 0; index < 10; index++) {
			FreeTImage(gUnitConstructionIconImages[index]);
		}
		for (type = 0; type < gBuildingTypeNum; type++) {
			FreeTImage(gBuildingUIIcons[type]);
			if (gBuildupArtFrames[type] > 0) {
				for (s4 frame = 0; frame < gBuildupArtFrames[type]; frame++) {
					FreeTImage(gBuildingBuildupImages[type][frame]);
				}
			}
			if (gBuildingAnimationFrames[type] > 0) {
				for (s4 frame = 0; frame < gBuildingAnimationFrames[type]; frame++) {
					FreeTImage(gBuildingAnimationImages[type][frame]);
				}
			}
		}
		FreeTImage(gBuildingConstructionIconImage);
	}
	gUnitTypeNum = 0;
	gBuildingTypeNum = 0;
	if (gImagePalette) {
		MemoryFree(gImagePalette);
		gImagePalette = 0;
	}
	if (gPaletteRemapResource) {
		MemoryFree(gPaletteRemapResource);
		gPaletteRemapResource = 0;
	}
	if (gReadBinaries) {
		ReleaseTemplateResource();
	}
}

// 0x0046A960
void FreeRadarMaps()
{
	FreeTImage(gRadarUnshroudedMap);
	gRadarUnshroudedMap = 0;
	FreeTImage(gRadarRevealedMap);
	gRadarRevealedMap = 0;
}

// 0x0046A9A0
void FreeRadarImages()
{
	FreeTImage(gRadarSideImages[0]);
	gRadarSideImages[0] = 0;
	FreeTImage(gRadarSideImages[1]);
	gRadarSideImages[1] = 0;
	FreeTImage(gRadarSideImages[2]);
	gRadarSideImages[2] = 0;
	FreeTImage(gUIImage);
	gUIImage = 0;
}

// 0x0046AA00
void DoPaletteStuff()
{
	gWorkingPalette = gIdentityPalette;
	if (!gImagePalette) {
		gImagePalette = (u1 *)MemoryAlloc(kImagePaletteEntryCount * kImagePaletteChannels, "DoPaletteStuff");
	}
	u1 *table = (u1 *)MemoryAlloc(kPaletteRemapBytes, "8-bit Palette block");
	gPaletteRemapResource = table;
	gRemapToBlackTables = table;
	table += kImagePaletteEntryCount * kPaletteFadeSteps;
	gRemapToWhiteTables = table;
	table += kImagePaletteEntryCount * kPaletteFadeSteps;
	gRemapToTintedDarkenedTables = table;
	table += kImagePaletteEntryCount * kImagePaletteEntryCount;
	gRemapToTintedBrightenedTables = table;
	table += kImagePaletteEntryCount * kImagePaletteEntryCount;
	gRemapToTransparentTable = table;
	ReadPalette();
	SetupPaletteColors();
	SetPalette(gImagePalette);
	if (!gReadBinaries) {
		GenerateHalfBrightnessPaletteLookup(gRemapToTransparentTable, gImagePalette);
		GenerateTintedByPaletteBrightenedPalLookup(gRemapToTintedBrightenedTables, gImagePalette);
		GenerateFadeToBlackPalLookup(gRemapToBlackTables, gImagePalette, kPaletteFadeSteps);
		GenerateFadeToWhitePalLookup(gRemapToWhiteTables, gImagePalette, kPaletteFadeSteps);
		GenerateTintedByPaletteDarkenedPalLookup(gRemapToTintedDarkenedTables, gImagePalette);
		if (gWriteBinaries) {
			FILE *file = FileOpen("Palette.res", "wb", NULL);
			if (file) {
				FileWrite(gPaletteRemapResource, 1, kPaletteRemapBytes, file);
				FileClose(file);
			}
		}
	} else {
		FILE *file = FileOpen("Palette.res", "rb", NULL);
		if (!file) {
			FileFatal("Palette.res", false);
		} else {
			FileRead(gPaletteRemapResource, 1, kPaletteRemapBytes, file);
			FileClose(file);
		}
	}
	for (u4 side = 0; side < kMaxSides; side++) {
		for (u4 color = 0; color < kImagePaletteEntryCount; color++) {
			gSidePaletteBanks[side][color] = color;
		}
		for (color = 0; color < kImagePaletteReservedTailEntries; color++) {
			gSidePaletteBanks[side][kImagePaletteSearchEnd + color] = color + (side + 8) * kImagePaletteReservedTailEntries;
		}
	}
	for (u4 color = 0; color < kImagePaletteEntryCount; color++) {
		gIdentityPalette[color] = color;
	}
}

// 0x0046ABE0
void ReadPalette()
{
	u1 colors[kImagePaletteEntryCount * sizeof(RGBQUAD)];
	u1 *palette = gImagePalette;
	if (gReadBinaries) {
		FILE *file = FileOpen("bin\\Palette.bin", "rb", NULL);
		if (!file) {
			FileFatal("bin\\Palette.bin", false);
			return;
		}
		FileRead(gImagePalette, 1, kImagePaletteEntryCount * kImagePaletteChannels, file);
		FileClose(file);
	}
	else {

		GetPaletteFromBMP("gamepal.bmp", colors);
		u1 *color = colors;
		for (s4 i = 0; i < kImagePaletteEntryCount; i++) {
            *palette++ = color[2] >> kImageRGB8ToPaletteShift;
            *palette++ = color[1] >> kImageRGB8ToPaletteShift;
            *palette++ = color[0] >> kImageRGB8ToPaletteShift;
			color += sizeof(RGBQUAD);
		}
		if (gWriteBinaries) {
			FILE *file = FileOpen("bin\\Palette.bin", "wb", NULL);
			if (file) {
				FileWrite(gImagePalette, 1, kImagePaletteEntryCount * kImagePaletteChannels, file);
				FileClose(file);
			}
		}
	}
}

// 0x0046ACE0
void MakeCirclesDataFromImage(u1 *mask, u1 radius, TImage *image)
{
	s4 r;
	s4 width;
	s4 side;
	s4 centerX;
	s4 maskCenter;
	s4 center;
	u1 *pixels;
	pixels = image->buffer;
	width = image->width;
	r = radius;
	side = r * 2 + 1;
	centerX = width / 2 - 1;
	maskCenter = (side + 1) * r;
	center = (width * r + centerX + 1) * width + centerX;
	for (s4 y = -r; y < r + 1; y++) {
		for (s4 x = -r; x < r + 1; x++) {
			if (pixels[y * width + center + x]) {
				mask[y * side + maskCenter + x] = 0;
			} else {
				mask[y * side + maskCenter + x] = 0xFF;
			}
		}
	}
}

// 0x0046AD80
void ReadSmokeData()
{
	ch filename[200];
	ch value[452];
	ch line[452];
	u4 offset;
	if (!gReadBinaries) {
		sprintf(filename, "%s.dat", "builexp");
		for (u4 index = 0; index < kMaxAllowableBuildingTypes; index++) {
			gBuildingSmokeData[index].count = 0;
		}
		FILE *file = FileOpen(filename, "rt", NULL);
		if (!file) {
			return;
		}
		bf done = false;
		do {
			if (FileGetNextLine(file, line, 450)) {
				offset = 0;
				ReadValueInLine(line, value, 450, &offset);
				u1 building = GetTypeIndex(value, gBuildingResourceNames[0], kMaxAllowableBuildingTypes, kResourceNameBytes);
				if (building == kMaxAllowableBuildingTypes) {
					DebugFatal("SETUP.CPP", "ReadSmokeData cannot identify building (%s)", value);
				}
				u1 count = 0;
				bf finished = false;
				do {
					/// #BUG Without END the reader can reuse the last smoke entry at EOF and write beyond the explosion list.
					FileGetNextLine(file, line, 450);
					offset = 0;
					ReadValueInLine(line, value, 450, &offset);
					if (!strcmpi(value, "END")) {
						finished = true;
					}
					else {
						u1 explosion = GetTypeIndex(value, gExplosionTemplateNames[0], kMaxAllowableExplosionTypes, kTemplateNameBytes);
						if (explosion == kMaxAllowableExplosionTypes) {
							DebugFatal("SETUP.CPP", "ReadSmokeData cannot identify explosion (%s)", value);
						}
						gBuildingSmokeData[building].explosion[count] = explosion;
						ReadValueInLine(line, value, 450, &offset);
						gBuildingSmokeData[building].offsetX[count] = ReadValue(value);
						ReadValueInLine(line, value, 450, &offset);
						gBuildingSmokeData[building].offsetY[count] = ReadValue(value);
						ReadValueInLine(line, value, 450, &offset);
						gBuildingSmokeData[building].emissionInterval[count] = ReadValue(value);
						count++;
					}
				}
				while (!finished);
				gBuildingSmokeData[building].count = count;
			} else {
				done = true;
			}
		} while (!done);
		FileClose(file);
		if (gWriteBinaries) {
			sprintf(filename, "bin\\%s.bin", "builexp");
			file = FileOpen(filename, "wb", NULL);
			if (file) {
				FileWrite(gBuildingSmokeData, 1, sizeof(gBuildingSmokeData), file);
				FileClose(file);
			}
		}
	}
	else {
		sprintf(filename, "bin\\%s.bin", "builexp");
		FILE *file = FileOpen(filename, "rb", NULL);
		if (!file) {
			FileFatal(filename, false);
			return;
		}
		FileRead(gBuildingSmokeData, 1, sizeof(gBuildingSmokeData), file);
		FileClose(file);
	}
}

// 0x0046B0F0
void ReadArmour()
{
	ch filename[80];
	ch value[452];
	ch line[452];
	gArmourCount = 0;
	gWarheadCount = 0;
	s4 warhead = -1;
	bf done = false;
	u1 section = eArmourFileNoSection;
	u4 offset;
	if (!gReadBinaries) {
		sprintf(filename, "%s.dat", "armour");
		FILE *file = FileOpen(filename, "rt", NULL);
		if (!file) {
			return;
		}
		do {
			if (!FileGetNextLine(file, line, 450)) {
				done = true;
			} else {
				offset = 0;
				ReadValueInLine(line, value, 450, &offset);
				if (!strcmpi(value, "[armour]")) {
					section = eArmourFileArmourSection;
				} else if (!strcmpi(value, "[warhead]")) {
					section = eArmourFileWarheadSection;
				}
				else {
					switch (section) {
					case eArmourFileNoSection:
						DebugFatal("Setup.CPP", "ReadArmour: File must have header before anything else");
						break;
					case eArmourFileArmourSection:
						wsprintfA(gArmourNames[gArmourCount], "%s", value);
						gArmourCount++;
						break;
					case eArmourFileWarheadSection:
						if (value[0] == '{') {
							ParseName(value, line);
							wsprintfA(gWarheadNames[gWarheadCount], "%s", line);
							warhead = gWarheadCount;
							for (s4 armour = 0; armour < ARRAY_SIZE(gWarheadData[warhead].armourValues); armour++) {
								gWarheadData[warhead].armourValues[armour] = 0;
							}
							gWarheadData[warhead].radius = 16;
							gWarheadData[warhead].infantryDeath = 0;
							gWarheadCount++;
						}
						else {
							if (!gWarheadCount) {
								DebugFatal("Setup.cpp", "ReadArmour: Must have warhead-type header");
							}
							if (!strcmpi(value, "radius")) {
								ReadValueInLine(line, value, 450, &offset);
								if (strcmpi(value, "=")) {
									DebugFatal("Setup.cpp", "ReadArmour: '=' missing in line [%s]", line);
								}
								ReadValueInLine(line, value, 450, &offset);
								gWarheadData[warhead].radius = (u1)ReadValue(value);
							} else if (!strcmpi(value, "infdeath")) {
								ReadValueInLine(line, value, 450, &offset);
								if (strcmpi(value, "=")) {
									DebugFatal("Setup.cpp", "ReadArmour: '=' missing in line [%s]", line);
								}
								ReadValueInLine(line, value, 450, &offset);
								gWarheadData[warhead].infantryDeath = ReadValue(value);
							}
							else {
								s4 armour = GetTypeIndex(value, gArmourNames[0], gArmourCount, kTemplateNameBytes);
								if (armour == gArmourCount) {
									DebugFatal("Setup.cpp", "ReadArmour: Unknown parameter type [%s]", value);
								}
								ReadValueInLine(line, value, 450, &offset);
								if (strcmpi(value, "=")) {
									DebugFatal("Setup.cpp", "ReadArmour: '=' missing in line [%s]", line);
								}
								ReadValueInLine(line, value, 450, &offset);
								gWarheadData[warhead].armourValues[armour] = ReadValue(value);
							}
						}
						break;
					}
				}
			}
		} while (!done);
		FileClose(file);
		if (gWriteBinaries) {
			sprintf(filename, "bin\\%s.bin", "armour");
			file = FileOpen(filename, "wb", NULL);
			if (file) {
				FileWrite(gWarheadData, 1, sizeof(gWarheadData), file);
				FileWrite(gWarheadNames, 1, sizeof(gWarheadNames), file);
				FileWrite(gArmourNames, 1, sizeof(gArmourNames), file);
				FileWrite(&gWarheadCount, 1, sizeof(gWarheadCount), file);
				FileWrite(&gArmourCount, 1, sizeof(gArmourCount), file);
				FileClose(file);
			}
		}
	}
	else {
		sprintf(filename, "bin\\%s.bin", "armour");
		FILE *file = FileOpen(filename, "rb", NULL);
		if (!file) {
			FileFatal(filename, false);
			return;
		}
		FileRead(gWarheadData, 1, sizeof(gWarheadData), file);
		FileRead(gWarheadNames, 1, sizeof(gWarheadNames), file);
		FileRead(gArmourNames, 1, sizeof(gArmourNames), file);
		FileRead(&gWarheadCount, 1, sizeof(gWarheadCount), file);
		FileRead(&gArmourCount, 1, sizeof(gArmourCount), file);
		FileClose(file);
	}
}

// 0x0046B690
void ReadSpeed()
{
	ch filename[80];
	ch value[452];
	ch line[452];
	if (!gReadBinaries) {
		sprintf(filename, "%s.dat", "speed");
		bf done = false;
		s4 terrainIndex = -1;
		for (s4 i = 0; i < ARRAY_SIZE(gSpeedFactors); i++) {
			for (s4 vehicle = 0; vehicle < ARRAY_SIZE(gSpeedFactors[0]); vehicle++) {
				gSpeedFactors[i][vehicle] = 1.0f;
			}
		}
		FILE *file = FileOpen(filename, "rt", NULL);
		if (file) {
			while (!done) {
				if (!FileGetNextLine(file, line, 450)) {
					done = true;
					continue;
				}
				u4 offset = 0;
				ReadValueInLine(line, value, 450, &offset);
				if (value[0] == '{') {
					ParseName(value, line);
					terrainIndex = ReadValue(line) - 1;
				}
				else {
					if (terrainIndex < 0 || terrainIndex >= (s4)ARRAY_SIZE(gSpeedFactors)) {
						DebugFatal("Setup.cpp", "Illegal speed type (%d)", terrainIndex + 1);
					}
					u1 vehicle = GetTypeIndex(value, gVehicleTypeNames[0], kVehicleTypeCount, kVehicleNameBytes);
					if (vehicle == kVehicleTypeCount) {
						DebugFatal("Setup.cpp", "Vehicle type not recognised (%s)", value);
					}
					else {
						ReadValueInLine(line, value, 450, &offset);
						if (strcmp(value, "=")) {
							DebugFatal("Setup.cpp", "= expected");
						}
						ReadValueInLine(line, value, 450, &offset);
						gSpeedFactors[terrainIndex][vehicle] = (u4)ReadValue(value) * 0.01;
					}
				}
			}
		}
		/// #BUG If the speed file fails to open, FileClose passes NULL to fclose.
		FileClose(file);
		if (gWriteBinaries) {
			sprintf(filename, "bin\\%s.bin", "speed");
			file = FileOpen(filename, "wb", NULL);
			if (file) {
				FileWrite(gSpeedFactors, 1, sizeof(gSpeedFactors), file);
				FileWrite(gVehicleTypeNames, 1, sizeof(gVehicleTypeNames), file);
				FileClose(file);
			}
		}
	}
	else {
		sprintf(filename, "bin\\%s.bin", "speed");
		FILE *file = FileOpen(filename, "rb", NULL);
		if (!file) {
			FileFatal(filename, false);
			return;
		}
		FileRead(gSpeedFactors, 1, sizeof(gSpeedFactors), file);
		FileRead(gVehicleTypeNames, 1, sizeof(gVehicleTypeNames), file);
		FileClose(file);
	}
}
