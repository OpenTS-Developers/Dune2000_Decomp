/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_DISPLAY_H
#define DUNE_DISPLAY_H

#include "always.h"
#include "pathfind.h"

struct TImage;
struct TObject;

#define kCraterOffsetCount 16
#define kIconSweepQuarterTurn 90
#define kIconSweepHalfTurn (2 * kIconSweepQuarterTurn)
#define kIconSweepThreeQuarterTurn (3 * kIconSweepQuarterTurn)
#define kIconSweepFullTurn (4 * kIconSweepQuarterTurn)
#define kIconSweepLastTangent (kIconSweepQuarterTurn - 1)
#define kDisplayMessageCapacity 5

struct TDisplayMessageData {
	u4 count;
	u4 writeSlot;
	u4 readSlot;
	u4 expiresAt[kDisplayMessageCapacity];
	s4 messageKind[kDisplayMessageCapacity];
	ch text[kDisplayMessageCapacity][128];
};
LAYOUT_CHECK(DisplayMessageLayoutCheck, sizeof(TDisplayMessageData) == 0x2B4 && offsetof(TDisplayMessageData, writeSlot) == 4 &&
	offsetof(TDisplayMessageData, readSlot) == 8 && offsetof(TDisplayMessageData, expiresAt) == 0x0C &&
	offsetof(TDisplayMessageData, messageKind) == 0x20 && offsetof(TDisplayMessageData, text) == 0x34);

#define kLensImageMaxDimension 16
#define kLensPointCount (kLensImageMaxDimension * kLensImageMaxDimension)

struct TDisplayLensPoint { s4 x; s4 y; };
LAYOUT_CHECK(DisplayLensPointLayoutCheck, sizeof(TDisplayLensPoint) == 8 && offsetof(TDisplayLensPoint, y) == 4);

enum eCellOwnershipFlag { CELLOWNERSHIPFLAGS_BUILDING = 0x01, CELLOWNERSHIPFLAGS_CONCRETE = 0x02 };

enum eDisplayPowerImage {
	eDisplayPowerBarBackground = 0,
	eDisplayPowerBarLow = 1,
	eDisplayPowerBarMedium = 2,
	eDisplayPowerBarFull = 3
};

struct TDisplaySprite {
	s4 x;
	s4 y;
	u1 spriteKind;
	TObject *object;
	TImage *baseImage;
	TImage *barrelImage;
	TImage *animationImage;
	TDisplaySprite *next;
	u1 side;
	bf selection;
	u1 healthBarSize;
	s4 health;
	s4 maxHealth;
	s4 sortY;
	s4 animationFlags;
};
LAYOUT_CHECK(DisplaySpriteLayoutCheck, sizeof(TDisplaySprite) == 0x34 && offsetof(TDisplaySprite, spriteKind) == 8 &&
	offsetof(TDisplaySprite, object) == 0x0C && offsetof(TDisplaySprite, baseImage) == 0x10 && offsetof(TDisplaySprite, barrelImage) == 0x14 &&
	offsetof(TDisplaySprite, animationImage) == 0x18 && offsetof(TDisplaySprite, next) == 0x1C && offsetof(TDisplaySprite, side) == 0x20 &&
	offsetof(TDisplaySprite, selection) == 0x21 && offsetof(TDisplaySprite, healthBarSize) == 0x22 && offsetof(TDisplaySprite, health) == 0x24 &&
	offsetof(TDisplaySprite, maxHealth) == 0x28 && offsetof(TDisplaySprite, sortY) == 0x2C && offsetof(TDisplaySprite, animationFlags) == 0x30);
LAYOUT_CHECK(DisplaySpriteWidthsCheck, sizeof(((TDisplaySprite *)0)->spriteKind) == 1 && sizeof(((TDisplaySprite *)0)->side) == 1 &&
	sizeof(((TDisplaySprite *)0)->selection) == 1 && sizeof(((TDisplaySprite *)0)->healthBarSize) == 1 &&
	sizeof(((TDisplaySprite *)0)->baseImage) == 4 && sizeof(((TDisplaySprite *)0)->animationFlags) == 4 &&
	sizeof(((TDisplaySprite *)0)->health) == 4 && sizeof(((TDisplaySprite *)0)->maxHealth) == 4);

#define kDisplayListLimit 1000

extern TDisplayMessageData gMessageData;
extern TDisplayLensPoint gLensData[kLensPointCount];
extern s4 gUIIconFlashTick;
extern s4 gUpgradeIconFlashTick;
extern s4 gCraterOffsetX[kCraterOffsetCount];
extern s4 gCraterOffsetY[kCraterOffsetCount];
extern RGBQUAD gDisplayDebugBlue;
extern RGBQUAD gDisplayDebugGreen;
extern ch gDisplayDebugText[100];
extern s4 gCursorFrame;
extern s4 gMouseCursorTick;
extern u4 gDebugPathPointCount;
extern POINT gDebugPathPoints[kMaxPathPoints + 1];
extern u4 gDebugPathObstacleStartCount;
extern u4 gDebugPathObstacleEndCount;
extern POINT gDebugPathObstacleStarts[kPathObstacleCapacity];
extern POINT gDebugPathObstacleEnds[kPathObstacleCapacity];
extern s2 gDebugPathLineColor;
extern RGBQUAD gDisplayDebugColor;
extern ch gRadarScoreText[100];
extern TDisplaySprite gDisplayList[kDisplayListLimit];
extern TDisplaySprite *gCurrentDisplayList;

void BlitWhereTooltipWas(TImage *image);
void BlitImageWhereMouseWas(TImage *image);
void BlitMouse(TImage *image, bf draw);
void BlitTooltip(TImage *image);
void BlitBandBox(TImage *image);
void BlitTiles(TImage *image);
void BlitShroud(TImage *image);
void DebugBlitPaletteGrid(TImage *image);
void DebugBlitTileGrid(TImage *image);
void DebugBlitPath(TImage *image);
void DebugBlitFlaggedTiles(TImage *image);
void DebugPrintOnScreen(TImage *image);
void BlitCredits(TImage *image, tagRECT *clip, u4 credits, s4 x, s4 y, u1 advance);
void BlitPlayerCredits(TImage *image);
void InitMessageData(void);
void BlitMessages(TImage *image);
void QueueMessage(const ch *text, s4 messageKind);
void FreeMessageSlot(void);
void BlitPowerbar(TImage *image);
void BlitColourFadeIn(s4 weight, TImage *dest, s4 x, s4 y, TImage *source);
void BlitRadarScore(TImage *image);
void BlitRadarHouseImage(TImage *image);
void BlitRadar(TImage *image);
void UpdateIconImage(TImage *source, TImage *dest, u2 firstAngle, u2 lastAngle);
void BlitUIIcons(TImage *image, s4 strip1Prev, s4 strip1Cur, s4 strip2Prev, s4 strip2Cur, bf redrawAll);
void BlitUIStarportIcons(TImage *image, u1 side);
void BlitUIUpgradeIcons(TImage *image, u4 techLevel, bf redrawAll);
void BlitSidebarButtons(TImage *image);
void BlitBuildingFoundation(TImage *image);
void BlitBullets(TImage *image);
void BlitOverlayExplosions(TImage *image);
void BlitExplosionsByHeight(TImage *image, bf highPass);
bf HandleBuildingPlacement(u1 side, u4 skirtMask, u4 unusedOccupancyMask, TImage *image);
bf HandleConcretePlacement(u4 mask, u4 newConcreteMask, TImage *image, bf anyValid);
void GetCellOwnershipStatus(s4 x, s4 y, u1 side, u1 *flags);
void BlitGame(TImage *image);
void BlitSortedObjects(TImage *image);
void BlitAirborneAndTransportedUnits(TImage *image, bf highPass);
bf AddToDisplayList(s4 x, s4 y, s4 animationFlags, TImage *baseImage, TImage *barrelImage, TImage *animationImage, u4 *count, TDisplaySprite **head, RECT *clip, u1 side, bf selection, u1 healthBarSize, s4 health, s4 maxHealth, u1 spriteKind, void *object);
void InitLensData(s4 diameter);
void SetLensImage(s4 x, s4 y, TImage *lensImage, TImage *source);
void BlitInfantryOnVehicleTiles(TImage *image);

#endif
