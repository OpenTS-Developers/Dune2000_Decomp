/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_SETUP_H
#define DUNE_SETUP_H

#include "always.h"
#include "unit.h"

#include <stdio.h>

struct TImage;
struct TImagePalette;

#define kMaxAllowableUnitTypes 60
#define kMaxAllowableBuildingTypes 100
#define kMaxAllowableUnitElements 90
#define kMaxAllowableBuildingElements 120
#define kMaxAllowableBulletTypes 64
#define kMaxAllowableExplosionTypes 64
#define kMaxAnimations 35
#define kMaxExplosionAnimations 40
#define kMaxBuildingFrames 42
#define kMaxUnitRotations 32
#define kResourceNameBytes 450
#define kTemplateNameBytes 50
#define kDirectionMagnitudeCount 512
#define kShadesPerSide 16
#define kSpeedTerrainCount 8
#define kVehicleTypeCount 4
#define kCraterImagePairs 32
#define kVehicleNameBytes 32
#define kTilesetResourceCount 800

typedef u1 TemplateTypeCount;
LAYOUT_CHECK(TemplateTypeCountWidthCheck, sizeof(TemplateTypeCount) == 1);

struct TExplosionAttributes {
	u1 templateNameIndex;
	u1 firingPattern;
	s4 sound;
};
LAYOUT_CHECK(ExplosionNameIndexReviewedCheck,
	offsetof(TExplosionAttributes, templateNameIndex) == 0 && sizeof(((TExplosionAttributes *)0)->templateNameIndex) == 1 && sizeof(TExplosionAttributes) == 8);
LAYOUT_CHECK(ExplosionAttributesLayoutCheck, sizeof(TExplosionAttributes) == 8 && offsetof(TExplosionAttributes, firingPattern) == 1
	&& offsetof(TExplosionAttributes, sound) == 4);

#define kNoBuildingTemplateGroup 0xFF

struct TTemplateGroupIDs {
	u1 carryallGroup;
	u1 barracks;
	u1 wor;
	u1 lightFactory;
	u1 heavyFactory;
	u1 highTech;
	u1 atreidesHighTech;
	u1 refinery;
	u1 barrelGroup;
	u1 scenery;
	u1 atreidesPalace;
	u1 harkonnenPalace;
	u1 ordosPalace;
	u1 concreteGroup;
	u1 frigate;
	u1 mcv;
	u1 harvester;
	u1 carryall;
	u1 ornithopter;
	u1 deathHand;
	u1 saboteur;
	u1 fremen;
	u1 barrelBullet;
	u1 crateBullet;
	u1 sardaukarDeathBullet;
	u1 debris[24];
	u1 debrisCount;
	u1 spiceExplosionBullet;
	u1 devastatorBullet;
	u1 deathHandBullet;
	u1 crateRevealExplosion;
	u1 cashExplosion;
	u1 crateNoMapExplosion;
	u1 crateStealthExplosion;
	u1 overlayExplosionBank;
	u1 whiteDeathExplosion;
	u1 smoke3Explosion;
	u1 flashExplosion;
	u1 deathHandMissileExplosion;
	u1 deathHandExplosion;
	u1 spiceBloomExplosion;
	u1 harvesterExplosion;
	u1 harvesterDust[8];
	u1 wormSwallow[6];
	u1 thumperPuffExplosion;
	u1 refineryExplosion;
	u1 devastatorSpark[3];
	u1 devastatorDeathExplosion;
	u1 concreteType;
};
LAYOUT_CHECK(TemplateGroupSerializedExtentCheck, offsetof(TTemplateGroupIDs, debris) == 0x19
	&& offsetof(TTemplateGroupIDs, debrisCount) == 0x31 && offsetof(TTemplateGroupIDs, concreteType) == 0x55
	&& offsetof(TTemplateGroupIDs, ornithopter) == 0x12 && offsetof(TTemplateGroupIDs, deathHand) == 0x13
	&& sizeof(TTemplateGroupIDs) == 86
	&& offsetof(TTemplateGroupIDs, spiceExplosionBullet) == 0x32 && offsetof(TTemplateGroupIDs, overlayExplosionBank) == 0x39
	&& offsetof(TTemplateGroupIDs, deathHandMissileExplosion) == 0x3D && offsetof(TTemplateGroupIDs, deathHandExplosion) == 0x3E
	&& offsetof(TTemplateGroupIDs, spiceBloomExplosion) == 0x3F
	&& sizeof(((TTemplateGroupIDs *)0)->deathHandMissileExplosion) == 1
	&& sizeof(((TTemplateGroupIDs *)0)->deathHandExplosion) == 1
	&& sizeof(((TTemplateGroupIDs *)0)->spiceBloomExplosion) == 1);
LAYOUT_CHECK(TemplateConcreteOffsetCheck, offsetof(TTemplateGroupIDs, concreteGroup) == 0x0D);
LAYOUT_CHECK(TemplateRefineryOffset, offsetof(TTemplateGroupIDs, refinery) == 7);
LAYOUT_CHECK(TemplateMCVOffset, offsetof(TTemplateGroupIDs, mcv) == 15);
LAYOUT_CHECK(TemplateHarvesterOffset, offsetof(TTemplateGroupIDs, harvester) == 16 && sizeof(((TTemplateGroupIDs *)0)->harvester) == 1);
LAYOUT_CHECK(TemplateGroupByteOffsets, offsetof(TTemplateGroupIDs, deathHand) == 0x13
	&& offsetof(TTemplateGroupIDs, overlayExplosionBank) == 0x39 && offsetof(TTemplateGroupIDs, saboteur) == 0x14
	&& offsetof(TTemplateGroupIDs, fremen) == 0x15 && sizeof(((TTemplateGroupIDs *)0)->saboteur) == 1
	&& sizeof(((TTemplateGroupIDs *)0)->fremen) == 1
	&& offsetof(TTemplateGroupIDs, barrelGroup) == 8 && offsetof(TTemplateGroupIDs, barrelBullet) == 0x16
	&& offsetof(TTemplateGroupIDs, sardaukarDeathBullet) == 0x18 && offsetof(TTemplateGroupIDs, whiteDeathExplosion) == 0x3A
	&& offsetof(TTemplateGroupIDs, spiceExplosionBullet) == 0x32 && sizeof(((TTemplateGroupIDs *)0)->spiceExplosionBullet) == 1);

struct TWarheadFileData {
	u1 armourValues[12];
	u4 radius;
	u1 infantryDeath;
};
LAYOUT_CHECK(WarheadFileDataLayoutCheck, sizeof(TWarheadFileData) == 20 && offsetof(TWarheadFileData, radius) == 12
	&& offsetof(TWarheadFileData, infantryDeath) == 16);

struct TBuildingSmokeFileData {
	u1 count;
	s1 offsetX[8];
	s1 offsetY[8];
	u1 explosion[8];
	u1 emissionInterval[8];
};
LAYOUT_CHECK(BuildingSmokeFileDataLayoutCheck, sizeof(TBuildingSmokeFileData) == 33
	&& offsetof(TBuildingSmokeFileData, offsetX) == 1 && offsetof(TBuildingSmokeFileData, offsetY) == 9
	&& offsetof(TBuildingSmokeFileData, explosion) == 17 && offsetof(TBuildingSmokeFileData, emissionInterval) == 25);

extern u1 gHealthBarHeights[6];
extern u1 *gRemapToBlackTables;
extern s4 gViewportWidth;
extern s4 gViewportHeight;
extern s4 gTemplateResourceSize;
extern ch *gTemplateResourceBuffer;
extern TImage *gBuildingPlacementClearImage;
extern TImage *gBuildingPlacementBlockedImage;
extern TImage *gBuildingPlacementConcreteImage;
extern TImage *gSpannerImage;
extern TImage *gSidebarEmptyIconImage;
extern TImage *gSelectionTopLeftImage;
extern TImage *gSelectionTopRightImage;
extern TImage *gSelectionBottomLeftImage;
extern TImage *gSelectionBottomRightImage;
extern TImage *gTemplateBarImages[];
extern TImage *gTemplateBlobImages[];
extern TImage *gTemplateNumberImages[];
extern TImage *gTemplateCrateImages[];
extern TImage *gTemplateMiscIconImages[];
extern TImage *gTemplateStealthImages[];
extern TImage *gTemplateUnstealthImages[];
extern TImage *gUnitConstructionIconImages[];
extern TImage *gBuildingConstructionIconImage;
extern s4 gNumUnitElements;
extern s4 gNumBuildingElements;
extern s4 gNumExplosionElements;
extern s4 gUnitArtFrameCounts[];
extern s4 gUnitArtDirectionCounts[];
extern s4 gBuildingArtDirectionCounts[];
extern s4 gBulletArtDirectionCounts[];
extern s4 gExplosionArtFrameCounts[];
extern u1 gUnitTypeNum;
extern u1 gBuildingTypeNum;
extern u1 gBulletTypeNum;
extern u1 gBuildupArtFrames[];
extern u1 gBuildingAnimationFrames[];
extern TImage *gUnitElements[][kMaxAnimations][kMaxUnitRotations];
extern TImage *gBuildingElements[][kMaxUnitRotations];
extern TImage *gBuildingAlternateElements[][kMaxUnitRotations];
extern TImage *gBulletElements[][kMaxUnitRotations];
extern TImage *gExplosionElements[][kMaxExplosionAnimations];
extern TImage *gUnitUIIcons[];
extern TImage *gBuildingDataImages[];
extern TImage *gBuildingUIIcons[];
extern TImage *gBuildingBuildupImages[][kMaxBuildingFrames];
extern TImage *gBuildingAnimationImages[][kMaxBuildingFrames];
extern tagPOINT gSpawnLocations[];
extern TImagePalette *gResourcePalette;
extern ch *gResourceFileBuffer;
extern ch *gMouseRes;
extern ch *gUIRes;
extern ch gUIBackgroundTGAName[kResourceNameBytes];
extern ch gUIBackgroundBMPName[kResourceNameBytes];
extern ch gAtreidesRadarImageName[kResourceNameBytes];
extern ch gHarkonnenRadarImageName[kResourceNameBytes];
extern ch gOrdosRadarImageName[kResourceNameBytes];
extern s4 gSidebarWidth;
extern ch gSidebarImageNames[15][kResourceNameBytes];
#if DUNE_PATCH <= 102
extern u4 gSidebarIconCount;
#else
extern s4 gSidebarIconCount;
#endif
extern s4 gSidebarIconWidth;
extern s4 gSidebarIconImageHeight;
extern s4 gSidebarIconRowSpacing;
#if DUNE_PATCH <= 102
extern u4 gSidebarStrip1X;
extern u4 gSidebarStrip1Y;
extern u4 gSidebarStrip2X;
extern u4 gSidebarStrip2Y;
#else
extern s4 gSidebarStrip1X;
extern s4 gSidebarStrip1Y;
extern s4 gSidebarStrip2X;
extern s4 gSidebarStrip2Y;
#endif
extern TemplateTypeCount gSpawnLocationCount;
extern TemplateTypeCount gWarheadCount;
extern ch gWarheadNames[][kTemplateNameBytes];
extern ch gUnitTemplateNames[][kTemplateNameBytes];
extern ch gUnitResourceNames[kMaxAllowableUnitTypes][kResourceNameBytes];
extern ch gBuildingTemplateNames[kMaxAllowableBuildingTypes][kTemplateNameBytes];
extern ch gExplosionTemplateNames[][kTemplateNameBytes];
extern u1 gExplosionTypeNum;
extern u4 gTileTemplateData[];
extern TExplosionAttributes gExplosionAttributes[];
extern TTemplateGroupIDs gTemplateGroupIDs;
extern u2 gColoursBinPalette[][kShadesPerSide];
extern TImage *gRadarRevealedMap;
extern TImage *gRadarUnshroudedMap;
extern u2 gRadarSideColors16[];
extern u1 gRadarSideColors8[];
extern TemplateTypeCount gArmourCount;
extern ch gArmourNames[][kTemplateNameBytes];
extern TWarheadFileData gWarheadData[];
extern ch gVehicleTypeNames[][kVehicleNameBytes];
extern float gSpeedFactors[][kVehicleTypeCount];
extern TBuildingSmokeFileData gBuildingSmokeData[];
extern ch gBuildingResourceNames[][kResourceNameBytes];
extern TemplateTypeCount gSetupBuildingTemplateCount;
extern s4 gColourTablesPixelFormat;
extern u1 *gPaletteRemapResource;
extern s4 gNumBulletElements;
extern u1 *gRemapToWhiteTables;
extern u1 *gRemapToTintedDarkenedTables;
extern u1 *gRemapToTintedBrightenedTables;
extern u1 *gRemapToTransparentTable;
extern TemplateTypeCount gSetupUnitTemplateCount;
extern ch gBulletTemplateNames[][kTemplateNameBytes];
extern s4 gExplosionArtFlags[];
extern u1 gFadeAddTable[][32];
extern u1 gFadeSubtractTable[][32];
#if DUNE_PATCH <= 102
extern u4 gTabHeight;
extern u4 gRadarLocationX;
extern u4 gRadarLocationY;
extern u4 gPowerBarX;
extern u4 gPowerBarY;
#else
extern s4 gTabHeight;
extern s4 gRadarLocationX;
extern s4 gRadarLocationY;
extern s4 gPowerBarX;
extern s4 gPowerBarY;
#endif
extern s4 gCreditsTextXPos;
extern TImage *gPowerBarImages[4];
extern TImage *gCraterImages[kCraterImagePairs * 2];
extern TImage *gDisplayWinImage;
extern TImage *gRadarSideImages[3];
extern u2 gTangentValues[91];
extern u1 gSidePaletteBanks[8][256];
extern TImage *gTilesetResource[];
extern TImage *gDisplayLoseImage;
extern TImage *gMouseImages[33][8];
extern ch gMissionBriefingName[200];
extern u1 gIdentityPalette[256];
extern TImage *gCreditNumberImages[11];
extern s4 gSinValues[][kDirectionMagnitudeCount];
extern ch gMissionMap[200];
extern s4 gCosValues[][kDirectionMagnitudeCount];
extern TImage *gMouseSavedImage;
extern TImage *gUIImage;
extern bf gUsedSpawnLocations[8];
extern u4 gMapTileFlags[800];
extern u1 gMapSpiceSeeds[64];
extern TImage *gShroudImages[64];
extern ch gBriefingLoadingMenu[100];
extern s4 gCreditsTextYPos;
extern TUnitTemplateAttributes gUnitTemplateAttributes[];
extern TBuildingTemplateAttributes gBuildingTemplateAttributes[];
extern TBulletTemplateAttributes gBulletTemplateAttributes[];

LAYOUT_CHECK(SetupImageArrayLayoutCheck, sizeof(gUnitElements[0]) == 0x1180 && sizeof(gUnitElements[0][0]) == 0x80
	&& sizeof(gBuildingElements[0]) == 0x80 && sizeof(gBuildingAlternateElements[0]) == 0x80 && sizeof(gBulletElements[0]) == 0x80
	&& sizeof(gExplosionElements[0]) == 0xA0 && sizeof(gBuildingBuildupImages[0]) == 0xA8
	&& sizeof(gBuildingAnimationImages[0]) == 0xA8);

TImagePalette *AddTImageToResource(FILE *file, TImage *image, TImagePalette *sharedPalette);
void AddTImagesToResource(const ch *filename);
TImage *SetTImageToResource(ch **cursor);
void SetTemplateResourceImages();
void LoadTemplateResource(const ch *filename);
void ReleaseTemplateResource();
TImage *LoadUIBBImage();
void LoadUIGraphics();
void ReleaseUIGraphics();
void LoadUIData();
void SetupPaletteColors();
void GetColourTables(void);
void LoadUIImages();
void SetupRadarMap();
void SetupRadarColors();
void SetPixelOnRadar8(u1 x, u1 y, u1 color);
void SetPixelOnRadar16(u1 x, u1 y, u2 color);
void GenerateRadarMap();
void LoadSelectionImages();
void LoadMouse(const ch *filename, const ch *allocationName);
void LoadUIButtons();
void LoadTImageResource(ch *name);
TImage *ReadResource(ch *name);
void LoadTilesetResource(const ch *name);
s4 ReadValue(ch *string);
float ReadFloat(ch *buffer);
bf ReadValueInLine(ch *line, ch *token, u4 length, u4 *offset);
bf WriteMessageToBuffer(ch *line, ch *messageText, u4 length, u4 *offset);
u1 ReadAnimations(ch *name, ch *filename, s4 *width, s4 *height, u4 *frameCount, FILE *file, ch *artOption, ch *dataImageName, s4 *flags);
u1 ReadLinkText(ch *unitName, ch *baseName, ch *turretName, ch *iconName, ch *bulletName1, ch *bulletName2, ch *buildupName, u1 *buildupFrameCount, u1 *buildupFramesToShow, ch *animationName, u1 *animationFrameCount, u1 *animationFlags, u1 *animationSpeed, FILE *file);
u1 ReadUnitAttributes(ch *name, ch *typeName, ch *firstPrerequisiteName, ch *secondPrerequisiteName, TUnitTemplateAttributes *attributes, FILE *file);
u1 ReadBuildingAttributes(ch *name, ch *typeName, ch *unusedSecondPrerequisite, TBuildingTemplateAttributes *attributes, FILE *file);
u1 BuildHouseBits(ch *string);
u1 ReadBulletAttributes(ch *name, TBulletTemplateAttributes *attributes, FILE *file);
u1 ReadExplosionAttributes(ch *name, TExplosionAttributes *attributes, FILE *file);
void ReadDataTypes();
void LoadData();
void SetupMapStuff(ch *unusedFilename);
void UnloadMouse(void);
void FreeSidebarImages();
void FreeResources();
void FreeTemplateImages();
void FreeRadarMaps();
void FreeRadarImages();
void DoPaletteStuff();
void ReadPalette();
void MakeCirclesDataFromImage(u1 *mask, u1 radius, TImage *image);
void ReadSmokeData();
void ReadArmour();
void ReadSpeed();

#endif
