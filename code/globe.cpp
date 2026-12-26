/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "interface.h"
#include "globe.h"
#include "error.h"
#include "main.h"
#include "sound.h"
#include "uimanager.h"
#include "winmain.h"
#include "image.h"
#include "mission.h"
#include "uiobject.h"

#include <stdio.h>
#include <string.h>

#define kRegionAnimationWidth 72
#define kRegionAnimationHeight 70
#define kGlobeBlendAlphaOne 32

// 0x004BE3F0
const TGlobeRegionRecord gGlobeRegions[kGlobeRegionCount] = {
	{ 0, 1, 72, 5, { { 0, 74 }, { 64, 73 }, { 85, 121 }, { 54, 165 }, { 0, 175 }, { 0, 0 }, { 0, 0 } } },
	{ 1, 1, 166, 5, { { 0, 175 }, { 37, 169 }, { 70, 234 }, { 49, 270 }, { 0, 271 }, { 0, 0 }, { 0, 0 } } },
	{ 2, 1, 245, 6, { { 0, 271 }, { 49, 270 }, { 63, 247 }, { 122, 281 }, { 111, 327 }, { 0, 328 }, { 0, 0 } } },
	{ 3, 34, 136, 7, { { 38, 169 }, { 55, 165 }, { 73, 139 }, { 121, 147 }, { 102, 269 }, { 63, 247 }, { 70, 235 } } },
	{ 4, 63, 71, 6, { { 64, 73 }, { 180, 73 }, { 194, 131 }, { 120, 147 }, { 73, 139 }, { 86, 121 }, { 0, 0 } } },
	{ 5, 112, 130, 5, { { 120, 147 }, { 194, 131 }, { 221, 149 }, { 217, 208 }, { 113, 201 }, { 0, 0 }, { 0, 0 } } },
	{ 6, 101, 198, 5, { { 113, 202 }, { 217, 209 }, { 209, 261 }, { 122, 281 }, { 101, 268 }, { 0, 0 }, { 0, 0 } } },
	{ 7, 107, 256, 4, { { 123, 281 }, { 209, 261 }, { 219, 327 }, { 111, 327 }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
	{ 8, 178, 72, 4, { { 181, 73 }, { 313, 73 }, { 221, 149 }, { 194, 131 }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
	{ 9, 206, 111, 6, { { 221, 149 }, { 267, 113 }, { 304, 175 }, { 271, 217 }, { 214, 232 }, { 217, 208 }, { 0, 0 } } },
	{ 10, 203, 210, 6, { { 214, 232 }, { 269, 216 }, { 286, 269 }, { 280, 327 }, { 220, 327 }, { 209, 261 }, { 0, 0 } } },
	{ 11, 276, 71, 5, { { 313, 73 }, { 396, 73 }, { 394, 114 }, { 369, 119 }, { 283, 99 }, { 0, 0 }, { 0, 0 } } },
	{ 12, 264, 101, 6, { { 282, 100 }, { 369, 119 }, { 371, 156 }, { 324, 189 }, { 305, 175 }, { 267, 113 }, { 0, 0 } } },
	{ 13, 263, 171, 5, { { 305, 175 }, { 364, 218 }, { 351, 276 }, { 286, 268 }, { 271, 217 }, { 0, 0 }, { 0, 0 } } },
	{ 14, 275, 267, 4, { { 286, 269 }, { 384, 280 }, { 470, 327 }, { 280, 327 }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
	{ 15, 313, 109, 6, { { 369, 119 }, { 395, 114 }, { 440, 186 }, { 364, 218 }, { 325, 189 }, { 371, 156 }, { 0, 0 } } },
	{ 16, 347, 188, 6, { { 364, 217 }, { 440, 188 }, { 449, 239 }, { 413, 295 }, { 384, 280 }, { 352, 276 }, { 0, 0 } } },
	{ 17, 391, 73, 5, { { 396, 73 }, { 471, 73 }, { 482, 132 }, { 411, 138 }, { 395, 114 }, { 0, 0 }, { 0, 0 } } },
	{ 18, 402, 115, 5, { { 410, 138 }, { 518, 130 }, { 519, 181 }, { 444, 206 }, { 441, 188 }, { 0, 0 }, { 0, 0 } } },
	{ 19, 435, 178, 6, { { 445, 207 }, { 519, 181 }, { 572, 196 }, { 566, 227 }, { 507, 245 }, { 449, 239 }, { 0, 0 } } },
	{ 20, 406, 234, 5, { { 449, 239 }, { 507, 245 }, { 505, 327 }, { 468, 327 }, { 412, 295 }, { 0, 0 }, { 0, 0 } } },
	{ 21, 470, 73, 4, { { 471, 73 }, { 572, 73 }, { 555, 127 }, { 483, 132 }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
	{ 22, 517, 126, 6, { { 517, 130 }, { 555, 127 }, { 639, 142 }, { 639, 172 }, { 573, 195 }, { 520, 181 }, { 0, 0 } } },
	{ 23, 563, 168, 5, { { 573, 196 }, { 639, 172 }, { 639, 244 }, { 611, 259 }, { 566, 288 }, { 0, 0 }, { 0, 0 } } },
	{ 24, 501, 227, 6, { { 508, 246 }, { 567, 228 }, { 611, 260 }, { 573, 290 }, { 571, 327 }, { 506, 327 }, { 0, 0 } } },
	{ 25, 547, 73, 4, { { 572, 73 }, { 639, 73 }, { 639, 141 }, { 555, 127 }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
	{ 26, 563, 242, 5, { { 573, 290 }, { 611, 260 }, { 638, 244 }, { 639, 327 }, { 570, 327 }, { 0, 0 }, { 0, 0 } } },
};

// 0x004DE604
bf gGlobeAnimationsPending = true;

// 0x00513790
POINT gGlobeRegionAnimationPositions[kGlobeRegionCount] = {0};

// 0x00513868
HRGN gGlobeRegionHandles[kGlobeRegionCount] = {0};

// 0x005138D4
s4 gGlobeFirstHouse = 0;

// 0x005138D8
s4 gGlobeRegionHouses[kGlobeRegionCount] = {0};

// 0x00513948
TImage * gGlobeRegionImages[kGlobeRegionCount] = {0};

// 0x005139B4
s4 gGlobeSecondHouse = 0;

// 0x005139B8
bf gGlobeRegionPending[kGlobeRegionCount] = {0};

// 0x005139D4
s4 gGlobeThirdHouse = 0;

// 0x005139D8
RECT gGlobeFadeRect = {0,0,0,0};

// 0x005139E8
bf gGlobeFullFade = false;

// 0x005139EC
bf gGlobeRegionFade = false;

// 0x005139F0
bf gGlobeReady = false;

// 0x005139F4
bf gGlobeBlitted = false;

// 0x005139F8
u1 gGlobeFadeLevel = 0;

// 0x005139FC
s4 gGlobeCurrentRegion = 0;

// 0x00513A00
TImage * gGlobeImage = NULL;

// 0x00513A04
bf gGlobeFirstAudioPlayed = false;

// 0x00513A08
bf gGlobeSecondAudioPlayed = false;

// 0x00513A0C
bf gGlobeThirdAudioPlayed = false;

// 0x00513A10
s4 gGlobePositionX = 0;

// 0x00513A14
s4 gGlobePositionY = 0;

// 0x00513A18
CInterface * gGlobeInterface = NULL;

// 0x004DE608
u1 gGlobeFadeLimit = kGlobeBlendAlphaOne;
// 0x004DE60C
u1 gGlobeFadeStep = 4;

// 0x004DE610
u1 gMissionNumber = 1;

// NO_OUT_OF_LINE_COUNTERPART
static inline void SetGlobeRegionHouse(u1 region, s4 house, bf pending)
{
	if (pending)
		gGlobeRegionPending[region] = true;
	gGlobeRegionHouses[region] = house;
}

// 0x0042BC60
void CreateGlobe(CInterface *globeInterface)
{
	ch regionName[200];
	ch mapName[200];
	u1 change;
	u1 regionIndex;
	gCDCheckHandler();
	gGlobeFirstAudioPlayed = false;
	gGlobeSecondAudioPlayed = false;
	gGlobeThirdAudioPlayed = false;
	gGlobeFirstHouse = gCampaignTable[gSideId][gMissionNumber].houseOrder[0];
	gGlobeSecondHouse = gCampaignTable[gSideId][gMissionNumber].houseOrder[1];
	gGlobeThirdHouse = gCampaignTable[gSideId][gMissionNumber].houseOrder[2];
	gGlobeInterface = globeInterface;
	for (u1 region = 0; region < kGlobeRegionCount; region++)
		gGlobeRegionHouses[region] = eGlobeRegionHouseUnassigned;
	memset(gGlobeRegionPending, 0, sizeof(gGlobeRegionPending));

	for (u1 mission = 0; mission < gMissionNumber - 1; mission++) {
		for (change = 0; change < ARRAY_SIZE(gCampaignTable[0][0].regionChanges[0]); change++) {
			if (gCampaignTable[gSideId][mission].regionChanges[eGlobeRegionHouseAtreides][change] > 0) {
				regionIndex = gCampaignTable[gSideId][mission].regionChanges[eGlobeRegionHouseAtreides][change] - 1;
				SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseAtreides, false);
			}
		}
		for (change = 0; change < ARRAY_SIZE(gCampaignTable[0][0].regionChanges[0]); change++) {
			if (gCampaignTable[gSideId][mission].regionChanges[eGlobeRegionHouseHarkonnen][change] > 0) {
				regionIndex = gCampaignTable[gSideId][mission].regionChanges[eGlobeRegionHouseHarkonnen][change] - 1;
				SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseHarkonnen, false);
			}
		}
		for (change = 0; change < ARRAY_SIZE(gCampaignTable[0][0].regionChanges[0]); change++) {
			if (gCampaignTable[gSideId][mission].regionChanges[eGlobeRegionHouseOrdos][change] > 0) {
				regionIndex = gCampaignTable[gSideId][mission].regionChanges[eGlobeRegionHouseOrdos][change] - 1;
				SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseOrdos, false);
			}
		}
		switch (gSideId) {
		case eGlobeRegionHouseAtreides:
			if (gCampaignTable[gSideId][mission].region1 > 0) {
				regionIndex = gCampaignTable[gSideId][mission].region1 - 1;
				SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseAtreides, false);
			}
			if (gCampaignTable[gSideId][mission].region2 > 0) {
				regionIndex = gCampaignTable[gSideId][mission].region2 - 1;
				SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseAtreides, false);
			}
			break;
		case eGlobeRegionHouseHarkonnen:
			if (gCampaignTable[gSideId][mission].region1 > 0) {
				regionIndex = gCampaignTable[gSideId][mission].region1 - 1;
				SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseHarkonnen, false);
			}
			if (gCampaignTable[gSideId][mission].region2 > 0) {
				regionIndex = gCampaignTable[gSideId][mission].region2 - 1;
				SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseHarkonnen, false);
			}
			break;
		case eGlobeRegionHouseOrdos:
			if (gCampaignTable[gSideId][mission].region1 > 0) {
				regionIndex = gCampaignTable[gSideId][mission].region1 - 1;
				SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseOrdos, false);
			}
			if (gCampaignTable[gSideId][mission].region2 > 0) {
				regionIndex = gCampaignTable[gSideId][mission].region2 - 1;
				SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseOrdos, false);
			}
			break;
		default:
			DebugFatal("CreateGlobe()", "Do not recognise gSideId %d", gSideId);
			break;
		}
	}

	for (region = 0; region < kGlobeRegionCount; region++) {
		gGlobeRegionHandles[region] = CreatePolygonRgn(gGlobeRegions[region].points, gGlobeRegions[region].pointCount, ALTERNATE);
		s4 sumX = 0;
		s4 sumY = 0;
		for (u1 point = 0; point < gGlobeRegions[region].pointCount; point++) {
			sumX += gGlobeRegions[region].points[point].x;
			sumY += gGlobeRegions[region].points[point].y;
		}
		/// #BUG No zero guard on the point-count divisor.
		gGlobeRegionAnimationPositions[region].x = sumX / gGlobeRegions[region].pointCount - 16;
		gGlobeRegionAnimationPositions[region].y = sumY / gGlobeRegions[region].pointCount - 32;
		switch (gGlobeRegionHouses[region]) {
		case eGlobeRegionHouseAtreides:
			sprintf(regionName, "UI_gfx\\Regions\\%c%d", 'a', region + 1);
			gGlobeRegionImages[region] = CreateImageFromFile(regionName, eImageBitDepthIndexed8);
			break;
		case eGlobeRegionHouseHarkonnen:
			sprintf(regionName, "UI_gfx\\Regions\\%c%d", 'h', region + 1);
			gGlobeRegionImages[region] = CreateImageFromFile(regionName, eImageBitDepthIndexed8);
			break;
		case eGlobeRegionHouseOrdos:
			sprintf(regionName, "UI_gfx\\Regions\\%c%d", 'o', region + 1);
			gGlobeRegionImages[region] = CreateImageFromFile(regionName, eImageBitDepthIndexed8);
			break;
		default:
			gGlobeRegionImages[region] = NULL;
			break;
		}
	}
	sprintf(mapName, "UI_gfx\\%s", "dunemap");
	gGlobeImage = CreateImageFromFile(mapName, 0);
	gGlobeBlitted = false;
	gGlobeAnimationsPending = true;
	gGlobeFullFade = true;
	gGlobeRegionFade = false;
	gGlobeReady = false;
	BlitGlobe(gGlobeImage);

	/// #BUG The previous-record index narrows to a byte: mission zero becomes 255.
	mission = gMissionNumber - 1;
	for (change = 0; change < ARRAY_SIZE(gCampaignTable[0][0].regionChanges[0]); change++) {
		if (gCampaignTable[gSideId][mission].regionChanges[eGlobeRegionHouseAtreides][change] > 0) {
			regionIndex = gCampaignTable[gSideId][mission].regionChanges[eGlobeRegionHouseAtreides][change] - 1;
			SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseAtreides, true);
		}
	}
	for (change = 0; change < ARRAY_SIZE(gCampaignTable[0][0].regionChanges[0]); change++) {
		if (gCampaignTable[gSideId][mission].regionChanges[eGlobeRegionHouseHarkonnen][change] > 0) {
			regionIndex = gCampaignTable[gSideId][mission].regionChanges[eGlobeRegionHouseHarkonnen][change] - 1;
			SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseHarkonnen, true);
		}
	}
	for (change = 0; change < ARRAY_SIZE(gCampaignTable[0][0].regionChanges[0]); change++) {
		if (gCampaignTable[gSideId][mission].regionChanges[eGlobeRegionHouseOrdos][change] > 0) {
			regionIndex = gCampaignTable[gSideId][mission].regionChanges[eGlobeRegionHouseOrdos][change] - 1;
			SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseOrdos, true);
		}
	}
	switch (gSideId) {
	case eGlobeRegionHouseAtreides:
		if (gCampaignTable[gSideId][mission].region1 > 0) {
			regionIndex = gCampaignTable[gSideId][mission].region1 - 1;
			SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseAtreides, true);
		}
		if (gCampaignTable[gSideId][mission].region2 > 0) {
			regionIndex = gCampaignTable[gSideId][mission].region2 - 1;
			SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseAtreides, true);
		}
		break;
	case eGlobeRegionHouseHarkonnen:
		if (gCampaignTable[gSideId][mission].region1 > 0) {
			regionIndex = gCampaignTable[gSideId][mission].region1 - 1;
			SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseHarkonnen, true);
		}
		if (gCampaignTable[gSideId][mission].region2 > 0) {
			regionIndex = gCampaignTable[gSideId][mission].region2 - 1;
			SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseHarkonnen, true);
		}
		break;
	case eGlobeRegionHouseOrdos:
		if (gCampaignTable[gSideId][mission].region1 > 0) {
			regionIndex = gCampaignTable[gSideId][mission].region1 - 1;
			SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseOrdos, true);
		}
		if (gCampaignTable[gSideId][mission].region2 > 0) {
			regionIndex = gCampaignTable[gSideId][mission].region2 - 1;
			SetGlobeRegionHouse(regionIndex, eGlobeRegionHouseOrdos, true);
		}
		break;
	default:
		DebugFatal("CreateGlobe()", "Do not recognise gSideId %d", gSideId);
		break;
	}
	for (region = 0; region < kGlobeRegionCount; region++) {
		switch (gGlobeRegionHouses[region]) {
		case eGlobeRegionHouseAtreides:
			sprintf(regionName, "UI_gfx\\Regions\\%c%d", 'a', region + 1);
			if (gGlobeRegionImages[region])
				FreeTImage(gGlobeRegionImages[region]);
			gGlobeRegionImages[region] = CreateImageFromFile(regionName, eImageBitDepthIndexed8);
			break;
		case eGlobeRegionHouseHarkonnen:
			sprintf(regionName, "UI_gfx\\Regions\\%c%d", 'h', region + 1);
			if (gGlobeRegionImages[region])
				FreeTImage(gGlobeRegionImages[region]);
			gGlobeRegionImages[region] = CreateImageFromFile(regionName, eImageBitDepthIndexed8);
			break;
		case eGlobeRegionHouseOrdos:
			sprintf(regionName, "UI_gfx\\Regions\\%c%d", 'o', region + 1);
			if (gGlobeRegionImages[region])
				FreeTImage(gGlobeRegionImages[region]);
			gGlobeRegionImages[region] = CreateImageFromFile(regionName, eImageBitDepthIndexed8);
			break;
		default:
			/// #BUG Discards the pointer without freeing it on the unassigned path.
			gGlobeRegionImages[region] = NULL;
			break;
		}
	}
}

// 0x0042C310
void DeleteGlobe(void)
{
	for (u1 region = 0; region < kGlobeRegionCount; region++) {
		DeleteObject(gGlobeRegionHandles[region]);
		if (gGlobeRegionImages[region]) {
			FreeTImage(gGlobeRegionImages[region]);
			gGlobeRegionImages[region] = NULL;
		}
	}
	if (gGlobeImage)
		FreeTImage(gGlobeImage);
	/// #BUG Leaves the main image and region handles stale after freeing them.
	gMouseCursorId = eCursorDefault;
}

// 0x0042C370
void BlitGlobe(TImage *image)
{
	if (!gGlobeBlitted) {
		gGlobeBlitted = true;
		RECT rect = {0, 0, image->width, image->height};
		for (u1 index = 0; index < kGlobeRegionCount; index++) {
			if (gGlobeRegionImages[index] && !gGlobeRegionPending[index]) {
				BlitClipTImage(image, &rect, gGlobeRegions[index].x, gGlobeRegions[index].y, gGlobeRegionImages[index], true, true);
			}
		}
	}
}

// 0x0042C400
void HandleGlobe(TImage *image, RECT *rect)
{
	POINT position;
	ch animationName[200];
	gMouseCursorId = CheckGlobeMissionAt(gMousePos.x, gMousePos.y) ? eCursorAttack : eCursorDefault;
	BlitGlobeFade(image, rect);
	if (gGlobeAnimationsPending && gGlobeBlitted && gGlobeReady) {
		gGlobeAnimationsPending = false;
		gGlobeInterface->FlagToRedraw();
		if (gCampaignTable[gSideId][gMissionNumber].region1 > 0) {
			SIZE size = { kRegionAnimationWidth, kRegionAnimationHeight };
			switch (gSideId) {
			case eGlobeRegionHouseAtreides:
				strcpy(animationName, "ATpoint");
				break;
			case eGlobeRegionHouseHarkonnen:
				strcpy(animationName, "HKpoint");
				break;
			case eGlobeRegionHouseOrdos:
				strcpy(animationName, "ORpoint");
				break;
			}
			if (!gCampaignTable[gSideId][gMissionNumber].point1.x && !gCampaignTable[gSideId][gMissionNumber].point1.y) {
				position.x = gGlobeRegionAnimationPositions[gCampaignTable[gSideId][gMissionNumber].region1 - 1].x;
				position.y = gGlobeRegionAnimationPositions[gCampaignTable[gSideId][gMissionNumber].region1 - 1].y;
			} else {
				position.x = gCampaignTable[gSideId][gMissionNumber].point1.x;
				position.y = gCampaignTable[gSideId][gMissionNumber].point1.y;
			}
			CAnimation *animation = gGlobeInterface->AddAnimations("region1anim", position, size, animationName, 14, true);
			animation->SetState(AnimLoopForwardCycle);
		}
		if (gCampaignTable[gSideId][gMissionNumber].region2 > 0) {
			SIZE size = { kRegionAnimationWidth, kRegionAnimationHeight };
			switch (gSideId) {
			case eGlobeRegionHouseAtreides:
				strcpy(animationName, "ATpoint");
				break;
			case eGlobeRegionHouseHarkonnen:
				strcpy(animationName, "HKpoint");
				break;
			case eGlobeRegionHouseOrdos:
				strcpy(animationName, "ORpoint");
				break;
			}
			/// #BUG No animation name for an invalid side; the buffer stays uninitialized or reused.
			if (!gCampaignTable[gSideId][gMissionNumber].point2.x && !gCampaignTable[gSideId][gMissionNumber].point2.y) {
				position.x = gGlobeRegionAnimationPositions[gCampaignTable[gSideId][gMissionNumber].region2 - 1].x;
				position.y = gGlobeRegionAnimationPositions[gCampaignTable[gSideId][gMissionNumber].region2 - 1].y;
			} else {
				position.x = gCampaignTable[gSideId][gMissionNumber].point2.x;
				position.y = gCampaignTable[gSideId][gMissionNumber].point2.y;
			}
			CAnimation *animation = gGlobeInterface->AddAnimations("region2anim", position, size, animationName, 14, true);
			animation->SetState(AnimLoopForwardCycle);
		}
	}
}

static inline bf FindGlobeHouseRegion(u1 *region, s4 house, bf &played, u1 order)
{
	for (u1 index = 0; index < kGlobeRegionCount; index++) {
		if (gGlobeRegionPending[index] && gGlobeRegionImages[index] && gGlobeRegionHouses[index] == house) {
			*region = index;
			if (!played && gSoundOn) {
				while (gQueuedSoundActive)
					SoundLoop();
				played = true;
				ch *audio = gCampaignTable[gSideId][gMissionNumber].houseAudio[order];
				if (strcmp(audio, "NONE")) {
					QueueSound(GetSampleID(audio), eQueuedSoundRequireEmptyQueue, 0, 0);
					SoundLoop();
				}
			}
			return true;
		}
	}
	return false;
}

// 0x0042C6B0
bf FindNextGlobeRegion(u1 *region)
{
	if (FindGlobeHouseRegion(region, gGlobeFirstHouse, gGlobeFirstAudioPlayed, 0)) return true;
	if (FindGlobeHouseRegion(region, gGlobeSecondHouse, gGlobeSecondAudioPlayed, 1)) return true;
	if (FindGlobeHouseRegion(region, gGlobeThirdHouse, gGlobeThirdAudioPlayed, 2)) return true;
	if (gSoundOn) {
		while (gQueuedSoundActive)
			SoundLoop();
	}
	return false;
}

// 0x0042C9B0
void BlitGlobeFade(TImage *image, RECT *rect)
{
	RECT bounds;
	u1 region;
	if (gGlobeFadeLevel > gGlobeFadeLimit) {
		gGlobeFadeLevel = 0;
		if (gGlobeFullFade) {
			gGlobeFullFade = false;
			gGlobeRegionFade = true;
			if (FindNextGlobeRegion(&region)) {
				bounds.left = 0;
				bounds.top = 0;
				bounds.right = gGlobeImage->width;
				bounds.bottom = gGlobeImage->height;
				BlitClipTImage(gGlobeInterface->GetfBackImage(), &bounds, 0, 0, gGlobeImage, true, true);
				gGlobeCurrentRegion = region + 1;
				gGlobeRegionPending[region] = false;
				BlitClipTImage(gGlobeImage, &bounds, gGlobeRegions[region].x, gGlobeRegions[region].y, gGlobeRegionImages[region], true, true);
				gGlobeFadeRect.left = gGlobeRegions[region].x;
				gGlobeFadeRect.top = gGlobeRegions[region].y;
				gGlobeFadeRect.right = gGlobeRegionImages[region]->width + gGlobeRegions[region].x;
				gGlobeFadeRect.bottom = gGlobeRegionImages[region]->height + gGlobeRegions[region].y;
				if (gGlobeFadeRect.right > bounds.right)
					gGlobeFadeRect.right = bounds.right;
				if (gGlobeFadeRect.bottom > bounds.bottom)
					gGlobeFadeRect.bottom = bounds.bottom;
			}
		} else if (gGlobeRegionFade) {
			bf found = false;
			if (FindNextGlobeRegion(&region)) {
				bounds.left = 0;
				bounds.top = 0;
				bounds.right = gGlobeImage->width;
				bounds.bottom = gGlobeImage->height;
				found = true;
				BlitClipTImage(gGlobeInterface->GetfBackImage(), &bounds, gGlobeRegions[gGlobeCurrentRegion - 1].x,
					gGlobeRegions[gGlobeCurrentRegion - 1].y, gGlobeRegionImages[gGlobeCurrentRegion - 1], true, true);
				gGlobeCurrentRegion = region + 1;
				gGlobeRegionPending[region] = false;
				BlitClipTImage(gGlobeImage, &bounds, gGlobeRegions[region].x, gGlobeRegions[region].y, gGlobeRegionImages[region], true, true);
				gGlobeFadeRect.left = gGlobeRegions[region].x;
				gGlobeFadeRect.top = gGlobeRegions[region].y;
				gGlobeFadeRect.right = gGlobeRegionImages[region]->width + gGlobeRegions[region].x;
				gGlobeFadeRect.bottom = gGlobeRegionImages[region]->height + gGlobeRegions[region].y;
				if (gGlobeFadeRect.right > bounds.right)
					gGlobeFadeRect.right = bounds.right;
				if (gGlobeFadeRect.bottom > bounds.bottom)
					gGlobeFadeRect.bottom = bounds.bottom;
			}
			if (!found) {
				bounds.left = 0;
				bounds.top = 0;
				bounds.right = gGlobeImage->width;
				bounds.bottom = gGlobeImage->height;
				BlitClipTImage(gGlobeInterface->GetfBackImage(), &bounds, gGlobeRegions[gGlobeCurrentRegion - 1].x,
					gGlobeRegions[gGlobeCurrentRegion - 1].y, gGlobeRegionImages[gGlobeCurrentRegion - 1], true, true);
				gGlobeReady = true;
				gGlobeRegionFade = false;
				SetMouseState(true);
			}
		}
	}
	if (gGlobeFullFade) {
		SetMouseState(false);
		BlendGlobeImages(gGlobeInterface->GetfBackImage(), gGlobeImage, rect, image, gGlobeFadeLevel);
		gGlobeFadeLevel += gGlobeFadeStep;
	} else if (gGlobeRegionFade) {
		SetMouseState(false);
		BlendGlobeImages(gGlobeInterface->GetfBackImage(), gGlobeImage, &gGlobeFadeRect, image, gGlobeFadeLevel);
		gGlobeFadeLevel += gGlobeFadeStep / 2;
	}
}

// 0x0042CD30
void BlendGlobeImages(TImage *fadeSource, TImage *fadeTarget, RECT *rect, TImage *dest, u1 alpha)
{
	u1 inverse = kGlobeBlendAlphaOne - alpha;
	/// #BUG Uses the destination width for both sources.
	for (s4 y = rect->top; y < rect->bottom; y++) {
		s4 row = y * dest->width;
		for (s4 x = rect->left; x < rect->right; x++) {
			s4 red, green, blue;
			s4 index = x + row;
			u2 *output = (u2 *)dest->buffer + index;
			u2 *sourcePixelPtr = (u2 *)fadeSource->buffer + index;
			u2 targetPixel = ((u2 *)fadeTarget->buffer)[index];
			if (gPixelFormat == eImagePixelFormatRGB565) {
				red = ((*sourcePixelPtr & kImageRGB565RedMask) * inverse + (targetPixel & kImageRGB565RedMask) * alpha) / kGlobeBlendAlphaOne & kImageRGB565RedMask;
				green = ((*sourcePixelPtr & kImageRGB565GreenMask) * inverse + (targetPixel & kImageRGB565GreenMask) * alpha) / kGlobeBlendAlphaOne & kImageRGB565GreenMask;
				blue = ((*sourcePixelPtr & kImageChannel5Mask) * inverse + (targetPixel & kImageChannel5Mask) * alpha) / kGlobeBlendAlphaOne & kImageChannel5Mask;
			} else {
				red = ((*sourcePixelPtr & kImageRGB555RedMask) * inverse + (targetPixel & kImageRGB555RedMask) * alpha) / kGlobeBlendAlphaOne & kImageRGB555RedMask;
				green = ((*sourcePixelPtr & kImageRGB555GreenMask) * inverse + (targetPixel & kImageRGB555GreenMask) * alpha) / kGlobeBlendAlphaOne & kImageRGB555GreenMask;
				blue = ((*sourcePixelPtr & kImageChannel5Mask) * inverse + (targetPixel & kImageChannel5Mask) * alpha) / kGlobeBlendAlphaOne & kImageChannel5Mask;
			}
			*output = red | green | blue;
		}
	}
}

// 0x0042CF10
void LoadGlobeMissionAt(s4 x, s4 y)
{
	s4 globeX = x - gGlobePositionX;
	s4 globeY = y - gGlobePositionY;
	if (gCampaignTable[gSideId][gMissionNumber].region1 > 0
		&& PtInRegion(gGlobeRegionHandles[gCampaignTable[gSideId][gMissionNumber].region1 - 1], globeX, globeY)) {
		gUIMgr->LoadMission(gCampaignTable[gSideId][gMissionNumber].mission1);
		return;
	}
	if (gCampaignTable[gSideId][gMissionNumber].region2 > 0
		&& PtInRegion(gGlobeRegionHandles[gCampaignTable[gSideId][gMissionNumber].region2 - 1], globeX, globeY)) {
		gUIMgr->LoadMission(gCampaignTable[gSideId][gMissionNumber].mission2);
	}
}

// 0x0042D020
bf CheckGlobeMissionAt(s4 x, s4 y)
{
	s4 globeX = x - gGlobePositionX;
	s4 globeY = y - gGlobePositionY;
	if (gCampaignTable[gSideId][gMissionNumber].region1 > 0
		&& PtInRegion(gGlobeRegionHandles[gCampaignTable[gSideId][gMissionNumber].region1 - 1], globeX, globeY)) {
		return true;
	}
	if (gCampaignTable[gSideId][gMissionNumber].region2 > 0
		&& PtInRegion(gGlobeRegionHandles[gCampaignTable[gSideId][gMissionNumber].region2 - 1], globeX, globeY)) {
		return true;
	}
	return false;
}

// 0x0042D0E0
void PreviousMission(void)
{
	if (gMissionNumber > 1) {
		gMissionNumber--;
		gUIMgr->QueueMenu(eUICommandBackMenuAndJumpTo, "GLOBE", 0);
	}
}

// 0x0042D110
void NextMission(void)
{
	if (gMissionNumber < ARRAY_SIZE(gCampaignTable[0]) - 1) {
		gMissionNumber++;
		gUIMgr->QueueMenu(eUICommandBackMenuAndJumpTo, "GLOBE", 0);
	}
}
