/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_GLOBE_H
#define DUNE_GLOBE_H

#include "always.h"

class CInterface;
struct TImage;

#define kMaxGlobeRegionPoints 7
#define kGlobeRegionCount 27

struct TGlobeRegionRecord
{
	s4 regionIndex;
	s4 x;
	s4 y;
	u1 pointCount;
	POINT points[kMaxGlobeRegionPoints];
};
LAYOUT_CHECK(GlobeRegionStrideCheck, sizeof(TGlobeRegionRecord) == 0x48);
LAYOUT_CHECK(GlobeRegionOffsetsCheck, offsetof(TGlobeRegionRecord, regionIndex) == 0x00 &&
	offsetof(TGlobeRegionRecord, x) == 0x04 && offsetof(TGlobeRegionRecord, y) == 0x08 &&
	offsetof(TGlobeRegionRecord, pointCount) == 0x0C &&
	offsetof(TGlobeRegionRecord, points) == 0x10 && sizeof(((TGlobeRegionRecord *)0)->points) == 0x38);

enum eGlobeRegionHouse
{
	eGlobeRegionHouseAtreides = 0,
	eGlobeRegionHouseHarkonnen = 1,
	eGlobeRegionHouseOrdos = 2,
	eGlobeRegionHouseUnassigned = 3
};

extern const TGlobeRegionRecord gGlobeRegions[kGlobeRegionCount];
extern POINT gGlobeRegionAnimationPositions[kGlobeRegionCount];
extern s4 gGlobeRegionHouses[kGlobeRegionCount];
extern s4 gGlobeFirstHouse;
extern s4 gGlobeSecondHouse;
extern s4 gGlobeThirdHouse;
extern bf gGlobeFirstAudioPlayed;
extern bf gGlobeSecondAudioPlayed;
extern bf gGlobeThirdAudioPlayed;
extern bf gGlobeAnimationsPending;
extern u1 gGlobeFadeLimit;
extern u1 gGlobeFadeStep;
extern HRGN gGlobeRegionHandles[kGlobeRegionCount];
extern s4 gGlobePositionX;
extern s4 gGlobePositionY;
extern u1 gMissionNumber;
extern TImage *gGlobeRegionImages[kGlobeRegionCount];
extern bf gGlobeRegionPending[kGlobeRegionCount];
extern RECT gGlobeFadeRect;
extern bf gGlobeFullFade;
extern bf gGlobeRegionFade;
extern bf gGlobeReady;
extern bf gGlobeBlitted;
extern u1 gGlobeFadeLevel;
extern s4 gGlobeCurrentRegion;
extern TImage *gGlobeImage;
extern CInterface *gGlobeInterface;

void CreateGlobe(CInterface *globeInterface);
void DeleteGlobe(void);
void BlitGlobe(TImage *image);
void HandleGlobe(TImage *image, RECT *rect);
bf FindNextGlobeRegion(u1 *region);
void BlitGlobeFade(TImage *image, RECT *rect);
void BlendGlobeImages(TImage *fadeSource, TImage *fadeTarget, RECT *rect, TImage *dest, u1 alpha);
void LoadGlobeMissionAt(s4 x, s4 y);
bf CheckGlobeMissionAt(s4 x, s4 y);
void PreviousMission(void);
void NextMission(void);

#endif
