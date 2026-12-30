/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "main.h"
#include "coordinates.h"
#include "image.h"
#include "display.h"
#include "winmain.h"
#include "graphlib.h"
#include "error.h"
#include "mission.h"
#include "world.h"
#include "side.h"
#include "setup.h"
#include "particle.h"
#include "ai.h"
#include "map.h"
#include "networkcode/wchat.h"
#include "uimanager.h"
#include "network.h"
#include "pathfind.h"
#include "sound.h"
#include "uiobject.h"
#include "unit.h"

#include <malloc.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum eDisplaySpriteKind { eDisplayBuildingSprite = 1, eDisplayUnitSprite = 2 };

enum eDisplaySpriteDrawFlag { SPRITEDRAWFLAGS_ANIMATIONBRIGHTENED = 0x00000004 };

// 0x004DDF30
RGBQUAD gDisplayDebugBlue = { 255, 30, 30, 0 };
// 0x004DDF34
RGBQUAD gDisplayDebugGreen = { 20, 255, 20, 0 };
// 0x004DDF38
RGBQUAD gDisplayDebugColor = { 220, 200, 200, 0 };

// 0x00502ED8
s4 gCraterOffsetY[kCraterOffsetCount] = {0};
// 0x00502F18
POINT gDebugPathObstacleEnds[kPathObstacleCapacity] = {0};
// 0x00503318
s2 gDebugPathLineColor = { gColorDarkRed16 };
// 0x00503320
TDisplayLensPoint gLensData[kLensPointCount] = {0};
// 0x00503B20
ch gDisplayDebugText[100] = {0};
// 0x00503B88
POINT gDebugPathObstacleStarts[kPathObstacleCapacity] = {0};
// 0x00503F88
s4 gCraterOffsetX[kCraterOffsetCount] = {0};
// 0x00503FC8
ch gRadarScoreText[100] = {0};
// 0x00504030
TDisplayMessageData gMessageData = {0};
// 0x005042E8
TDisplaySprite gDisplayList[kDisplayListLimit] = {0};

#define kCraterDamageShift 4
#define kDebugWarningWidth 400
#define kSidebarIconTextOffsetY 16
#define kMouseSaveRegionPixels 48
#define kMouseSaveRegionHalfPixels (kMouseSaveRegionPixels / 2)
#define kCursorFrameAdvanceCalls 3
#define kDisplayMessageDurationTicks 200
#define kUIIconFlashLastPhase 40
#define kUIIconFlashRedBlueBias 20
#define kUIIconFlashGreenBias 46
#define kIconFlashFontFirstEntry 2
#define kIconFlashFontEntryCount (kImageIndexed4EntryCount - kIconFlashFontFirstEntry)
#define kDisplaySpriteCullRadius 128
#define kLensCoordinateScale (-0.6666666666666666)

// 0x004239B0
void BlitWhereTooltipWas(TImage *image)
{
	if (gTooltipData.visible)
		BlitClipTImage(image, gTooltipData.left, gTooltipData.top, gTooltipData.savedImage, 0, false, 0);
}

// 0x004239F0
void BlitImageWhereMouseWas(TImage *image)
{
	BlitClipTImage(image, gLastMousePos.x, gLastMousePos.y, gMouseSavedImage, 0, false, 0);
}

// 0x00423A20
void BlitMouse(TImage *image, bf draw)
{
	s4 x = gMousePos.x;
	s4 y = gMousePos.y;
	x -= gMouseImages[gMouseCursorId][gCursorFrame]->xOffset + kMouseSaveRegionHalfPixels;
	y -= gMouseImages[gMouseCursorId][gCursorFrame]->yOffset + kMouseSaveRegionHalfPixels;
	RECT sourceRect = {x, y, x + kMouseSaveRegionPixels, y + kMouseSaveRegionPixels};
	s4 destY = 0;
	if (y < 0) {
		destY = abs(y);
		sourceRect.top = 0;
	}
	s4 destX = 0;
	if (x < 0) {
		destX = abs(x);
		sourceRect.left = 0;
	}
	gWorkingPalette = gIdentityPalette;
	BlitClipTImage(gMouseSavedImage, destX, destY, image, &sourceRect, false, 0);
	if (draw)
		BlitClipTImage(image, x, y, gMouseImages[gMouseCursorId][gCursorFrame], 0, true, 1);
	if (!(++gMouseCursorTick % kCursorFrameAdvanceCalls))
		gCursorFrame = (gCursorFrame + 1) % (s4)ARRAY_SIZE(gMouseImages[0]);
	gLastMousePos.y = y;
	gLastMousePos.x = x;
}

// 0x00423B40
void BlitTooltip(TImage *image)
{
	RGBQUAD black = {0, 0, 0, 0};
	if (gTooltipData.visible) {
		BlitClipTImage(gTooltipData.savedImage, 0, 0, image, &gTooltipData.savedRect, false, 0);
		GL_DrawButton(image, &gTooltipData.bodyRect, black, gTooltipData.color, gTooltipData.color);
		if (gTooltipData.detailValue != -1) {
			GL_DrawButton(image, &gTooltipData.detailRect, black, gTooltipData.color, gTooltipData.color);
			s4 width = min(gTooltipData.detailRect.right - gTooltipData.detailRect.left - 2, gTooltipData.bodyRect.right - gTooltipData.bodyRect.left - 2);
			GL_DrawHorizontalLine(image, gTooltipData.detailRect.left + 1, gTooltipData.detailRect.top, width, black);
			GL_DrawString(image, gTooltipData.detailText, gTooltipData.detailRect.left + 3, gTooltipData.detailRect.top,
				0, gTooltipData.color, kFontNativeColorFromRGB);
		}
		GL_DrawString(image, gTooltipData.text, gTooltipData.left + 3, gTooltipData.top, 0, gTooltipData.color, kFontNativeColorFromRGB);
	}
}

// 0x00423C50
void BlitBandBox(TImage *image)
{
	if (gTacticalData.draggingBandBox) {
		s4 right = gMousePos.x;
		s4 bottom = gMousePos.y;
		RECT clip = {0, gTabHeight + 1, gViewportWidth - 1, gTabHeight + gViewportHeight};
		if (gMouseLeftHeld) {
			s4 left = gTacticalData.bandBoxStartX - gViewportX;
			s4 startY = gTacticalData.bandBoxStartY;
			startY += gTabHeight;
			s4 top = startY - gViewportY;
			if (left > right) {
				s4 swap = left;
				left = right;
				right = swap;
			}
			if (top > bottom) {
				s4 swap = top;
				top = bottom;
				bottom = swap;
			}
			if (image->bitDepth == eImageBitDepthRGB16) {
				DrawRectClipTImage(image, &clip, left, top, right, bottom, gColorTan16);
			} else {
				DrawRectClipTImage(image, &clip, left, top, right, bottom, gColorTan8);
			}
		}
	}
}

// 0x00423D20
void BlitTiles(TImage *image)
{
	u1 craterType, bank;
	s4 viewportX = gViewportX;
	s4 viewportY = gViewportY;
	s4 tileX;
	s4 tileY;
	s4 offsetX = viewportX % kMapTilePixels;
	s4 offsetY = viewportY % kMapTilePixels;
	RECT clip = {0, gTabHeight, gViewportWidth, gTabHeight + gViewportHeight};
	tileY = (viewportY - offsetY) / kMapTilePixels;
	tileX = (viewportX - offsetX) / kMapTilePixels;
	TGameMapCell *cell = &gGameMap.map[tileX + gCellRows[tileY]];
	s4 pattern = tileY + tileX;
	for (s4 screenY = -offsetY; screenY < gViewportHeight - offsetY + kMapTilePixels; screenY += kMapTilePixels) {
		for (s4 screenX = -offsetX; screenX < gViewportWidth - offsetX + kMapTilePixels; screenX += kMapTilePixels) {
#if DUNE_PATCH <= 102
			if (!gShroudEnabled || cell->shroudIndex % kMapShroudVariantStride != kMapHiddenShroudShape) {
#else
			if (cell->shroudIndex % kMapShroudVariantStride != kMapHiddenShroudShape) {
#endif
				BlitClipTImageCopy(image, &clip, screenX, screenY + gTabHeight, gTilesetResource[cell->tileIndex]);
				if (cell->craterDamage > kCraterDamageThreshold) {
					craterType = cell->craterDamage >> kCraterDamageShift;
					bank = (pattern % 2) << 4;
					if (cell->flags & CFLAGS_BUILDABLE) {
						BlitClipTImage(image, &clip, gCraterOffsetX[pattern % kCraterOffsetCount] + screenX, gCraterOffsetY[(pattern + kCraterOffsetCount) % kCraterOffsetCount] + screenY + gTabHeight,
							gCraterImages[(craterType + bank) * 2], true, true);
					} else if (cell->flags & CFLAGS_SAND) {
						BlitClipTImage(image, &clip, gCraterOffsetX[pattern % kCraterOffsetCount] + screenX, gCraterOffsetY[(pattern + kCraterOffsetCount) % kCraterOffsetCount] + screenY + gTabHeight,
							gCraterImages[(craterType + bank) * 2 + 1], true, true);
					}
				}
			}
			pattern++;
			cell++;
		}
		pattern -= gViewportWidth / kMapTilePixels;
		cell += gCellRows[1] - gViewportWidth / kMapTilePixels - 1;
	}
}

// 0x00423FB0
void BlitShroud(TImage *image)
{
	s4 viewportX = gViewportX;
	s4 viewportY = gViewportY;
	s4 offsetX = viewportX % kMapTilePixels;
	s4 offsetY = viewportY % kMapTilePixels;
	RECT clip = {0, gTabHeight, gViewportWidth, gTabHeight + gViewportHeight};
	TGameMapCell *cell = &gGameMap.map[(viewportX - offsetX) / kMapTilePixels + gCellRows[(viewportY - offsetY) / kMapTilePixels]];
	for (s4 screenY = -offsetY; screenY < gViewportHeight - offsetY + kMapTilePixels; screenY += kMapTilePixels) {
		for (s4 screenX = -offsetX; screenX < gViewportWidth - offsetX + kMapTilePixels; screenX += kMapTilePixels) {
			s4 shroud = cell->shroudIndex;
			if (shroud % kMapShroudVariantStride) {
				if (shroud % kMapShroudVariantStride == kMapHiddenShroudShape)
					ClearClipTImageUsingSourceBounds(image, gPixelFormat, &clip, screenX, screenY + gTabHeight, gShroudImages[shroud]);
				else
					BlitClipTImageShadeToBlackWrapper(image, gPixelFormat, &clip, screenX, screenY + gTabHeight, gShroudImages[shroud]);
			}
			cell++;
		}
		cell += gCellRows[1] - gViewportWidth / kMapTilePixels - 1;
	}
}

// 0x00424140
void DebugBlitPaletteGrid(TImage *image)
{
	if (gBitsPerPixel == eImageBitDepthIndexed8) {
		u4 x = 16, y = 128;
		for (u4 color = 0; color < kImagePaletteEntryCount; color++) {
			for (u4 pixelX = x; pixelX < x + 4; pixelX++) {
				for (u4 pixelY = y; pixelY < y + 4; pixelY++) {
					if (image->bitDepth == eImageBitDepthRGB16) {
						((u2 *)image->buffer)[pixelY * image->width + pixelX] = (u2)color;
					} else {
						image->buffer[pixelY * image->width + pixelX] = (u1)color;
					}
				}
			}
			x += 4;
			if (x >= 80) {
				y += 4;
				x = 16;
			}
		}
	}
}

// 0x004241E0
void DebugBlitTileGrid(TImage *image)
{
	u2 offsetX = (u2)(gViewportX % kMapTilePixels);
	u2 offsetY = (u2)(gViewportY % kMapTilePixels);
	RECT clip = {0, gTabHeight, gViewportWidth, gTabHeight + gViewportHeight};
	for (s4 y = -offsetY; y < gViewportHeight; y += kMapTilePixels)
		DrawLineClipTImage(image, &clip, 0, y + gTabHeight, gViewportWidth, y + gTabHeight, 0);
	for (s4 x = -offsetX; x < gViewportWidth; x += kMapTilePixels)
		DrawLineClipTImage(image, &clip, x, gTabHeight, x, gTabHeight + gViewportHeight, 0);
	for (u4 side = 0; side < ARRAY_SIZE(gAIArray); side++) {
		CEnemyAI *ai = &gAIArray[side];
		TSide *owner = GetSide(side);
		DrawRectClipTImage(image, &clip, owner->baseAreaMinX * kMapTilePixels - gViewportX, owner->baseAreaMinY * kMapTilePixels + gTabHeight - gViewportY,
			owner->baseAreaMaxX * kMapTilePixels - gViewportX, owner->baseAreaMaxY * kMapTilePixels + gTabHeight - gViewportY, 0xFFC0);
		if (ai->fIsAI && ai->fConcrete) {
			TImage *preview = gBuildingElements[gBuildingTemplateAttributes[ai->fBuildingPlacementType].buildingArtIndex][0];
			if (!preview) preview = gBuildingDataImages[gBuildingTemplateAttributes[ai->fBuildingPlacementType].buildingArtIndex];
			BlitClipTImageAverageBlend(image, gPixelFormat, &clip, ai->fBuildingPlacementX * kMapTilePixels - preview->xOffset - gViewportX,
				gBuildingTemplateAttributes[ai->fBuildingPlacementType].artHeight - preview->yOffset + (ai->fBuildingPlacementY + 1) * kMapTilePixels - gViewportY, preview);
		}
	}
}

// 0x004243E0
void DebugBlitPath(TImage *image)
{
	if (gDebugPathPointCount >= 2) {
		RECT clip = {0, gTabHeight, gViewportWidth, gTabHeight + gViewportHeight};
		s4 previousX = gDebugPathPoints[0].x;
		s4 previousY = gDebugPathPoints[0].y;
		POINT *point = gDebugPathPoints + 1;
		u4 count = gDebugPathPointCount - 1;
		while (count--) {
			s4 x = point->x;
			s4 y = point->y;
			point++;
			DrawLineClipTImage(image, &clip, previousX * kMapTilePixels - gViewportX + kMapTileCenterPixels, previousY * kMapTilePixels + gTabHeight - gViewportY + kMapTileCenterPixels,
				x * kMapTilePixels - gViewportX + kMapTileCenterPixels, y * kMapTilePixels + gTabHeight - gViewportY + kMapTileCenterPixels, gDebugPathLineColor);
			previousX = x;
			previousY = y;
		}
		point = gDebugPathObstacleStarts;
		for (count = gDebugPathObstacleStartCount; count; count--) {
			s4 x = point->x;
			s4 y = point->y;
			point++;
			x = x * kMapTilePixels - gViewportX + kMapTileCenterPixels;
			y = y * kMapTilePixels + gTabHeight - gViewportY + kMapTileCenterPixels;
			DrawRectClipTImage(image, &clip, x - 2, y - 2, x + 2, y + 2, gDebugPathLineColor);
			DrawRectClipTImage(image, &clip, x - 1, y - 1, x + 1, y + 1, gDebugPathLineColor);
		}
		point = gDebugPathObstacleEnds;
		for (count = gDebugPathObstacleEndCount; count; count--) {
			s4 x = point->x;
			s4 y = point->y;
			point++;
			x = x * kMapTilePixels - gViewportX + kMapTileCenterPixels;
			y = y * kMapTilePixels + gTabHeight - gViewportY + kMapTileCenterPixels;
			DrawRectClipTImage(image, &clip, x - 3, y - 3, x + 3, y + 3, gDebugPathLineColor);
		}
	}
}

// Outlines a tile so many pixels inside its edge, in the colour for the depth of the image.
#define DRAW_TILE_FRAME(inset, color) \
	if (image->bitDepth == eImageBitDepthRGB16) \
		DrawRectClipTImage(image, &clip, screenX + (inset), screenY + gTabHeight + (inset), screenX + (kMapTilePixels - (inset)), \
			screenY + gTabHeight + (kMapTilePixels - (inset)), color##16); \
	else \
		DrawRectClipTImage(image, &clip, screenX + (inset), screenY + gTabHeight + (inset), screenX + (kMapTilePixels - (inset)), \
			screenY + gTabHeight + (kMapTilePixels - (inset)), color##8)

// 0x004245E0
void DebugBlitFlaggedTiles(TImage *image)
{
	u2 offsetX = (u2)(gViewportX % kMapTilePixels);
	u2 offsetY = (u2)(gViewportY % kMapTilePixels);
	RECT clip = {0, gTabHeight, gViewportWidth, gTabHeight + gViewportHeight};
	for (s4 screenY = -offsetY; screenY < gViewportHeight; screenY += kMapTilePixels) {
		for (s4 screenX = -offsetX; screenX < gViewportWidth; screenX += kMapTilePixels) {
			u2 tileY = (u2)((gViewportY + screenY) / kMapTilePixels);
			u2 tileX = (u2)((gViewportX + screenX) / kMapTilePixels);
			u4 flags = gGameMap.map[tileX + gCellRows[tileY]].flags;
			if (flags & CFLAGS_DEPLOYOCCUPIEDMASK) {
				if ((flags & CFLAGS_HASBUILDING) && (flags & CFLAGS_HASUNIT) && !(flags & CFLAGS_INFANTRYSLOTS)) {
					DRAW_TILE_FRAME(1, gColorMutedGreen);
				} else if (flags & CFLAGS_INFANTRYSLOTS) {
					DRAW_TILE_FRAME(1, gColorBlueGrey);
				} else if (flags & CFLAGS_HASBUILDING) {
					DRAW_TILE_FRAME(1, gColorTan);
				} else if (flags & CFLAGS_HASUNIT) {
					DRAW_TILE_FRAME(1, gColorDarkRed);
				}
				if (flags & CFLAGS_WALLORTURRET) {
					/// #BUG Passes the 8-bit red value even to a 16-bit image.
					DrawRectClipTImage(image, &clip, screenX + 2, screenY + gTabHeight + 2, screenX + 4, screenY + gTabHeight + 4, gColorDarkRed8);
				}
			} else {
				u4 walkOn = flags & CFLAGS_WALKABLE;
				if (!walkOn || !(flags & CFLAGS_DRIVEABLE)) {
					DRAW_TILE_FRAME(1, gColorDarkBlue);
				}
				if (walkOn && !(flags & CFLAGS_DRIVEABLE)) {
					if (image->bitDepth == eImageBitDepthRGB16) {
						DrawRectClipTImage(image, &clip, screenX + 1, screenY + gTabHeight + 1, screenX + 31, screenY + gTabHeight + 31, gColorLightBlue16);
						DrawRectClipTImage(image, &clip, screenX + 2, screenY + gTabHeight + 2, screenX + 30, screenY + gTabHeight + 30, gColorLightBlue16);
					} else {
						DrawRectClipTImage(image, &clip, screenX + 1, screenY + gTabHeight + 1, screenX + 31, screenY + gTabHeight + 31, gColorLightBlue8);
						DrawRectClipTImage(image, &clip, screenX + 2, screenY + gTabHeight + 2, screenX + 30, screenY + gTabHeight + 30, gColorLightBlue8);
					}
				}
			}
			if (flags & CFLAGS_CONCRETE) {
				DRAW_TILE_FRAME(6, gColorTan);
			}
			if (flags & CFLAGS_SANDWORMOCCUPANCY) {
				DRAW_TILE_FRAME(2, gColorDarkRed);
			}
			if (flags & CFLAGS_AIRBORNEOCCUPANCY) {
				/// #BUG Always uses the 16-bit green value, whatever the depth.
				DrawRectClipTImage(image, &clip, screenX + 4, screenY + gTabHeight + 4, screenX + 28, screenY + gTabHeight + 28, gColorMutedGreen16);
			}
		}
	}
}

#define DEBUG_DRAW_STRING(text, x, y) GL_DrawString(image, text, x, y, 0, gDisplayDebugBlue, kFontNativeColorFromRGB)

// 0x004249B0
void DebugPrintOnScreen(TImage *image)
{
	DebugBlitPaletteGrid(image);
	if (gModelSyncLostAtTick != -1) {
		sprintf(gDisplayDebugText, "ERROR: ERROR: Network Out of Sync at tick %d", gModelSyncLostAtTick);
		DEBUG_DRAW_STRING(gDisplayDebugText, 100, 250);
	}
	if (gModelLatencyOutOfSync) {
		sprintf(gDisplayDebugText, "ERROR: ERROR: !!! Latency is out of sync");
		DEBUG_DRAW_STRING(gDisplayDebugText, 100, 265);
	}
	if (gModelHasStalled) {
		if (!gModelStallType) {
			sprintf(gDisplayDebugText, "ORDER STALL: ORDER STALL");
			DEBUG_DRAW_STRING(gDisplayDebugText, 100, 265);
		} else if (gModelStallType == 1) {
			sprintf(gDisplayDebugText, "PULSE STALL: PULSE STALL");
			DEBUG_DRAW_STRING(gDisplayDebugText, 100, 265);
		}
	}
	if (gPixelFormat == eImagePixelFormatRGB555)
		sprintf(gDisplayDebugText, "PIXEL_555 R=%04X G=%04X B=%04X", gRedPixelMask, gGreenPixelMask, gBluePixelMask);
	else
		sprintf(gDisplayDebugText, "PIXEL_565 R=%04X G=%04X B=%04X", gRedPixelMask, gGreenPixelMask, gBluePixelMask);
	DEBUG_DRAW_STRING(gDisplayDebugText, 40, 280);
	sprintf(gDisplayDebugText, "%ld MTPS", gModelTicksPerSecond);
	DEBUG_DRAW_STRING(gDisplayDebugText, 420, 300);
	sprintf(gDisplayDebugText, "%ld FPS", gMyCurrentFrameRate);
	DEBUG_DRAW_STRING(gDisplayDebugText, 420, 310);
	sprintf(gDisplayDebugText, "%ld PCT", gLimitedModelPct);
	DEBUG_DRAW_STRING(gDisplayDebugText, 420, 320);
	sprintf(gDisplayDebugText, "%ld LMPS", gLimitedModelRate);
	DEBUG_DRAW_STRING(gDisplayDebugText, 420, 330);
	sprintf(gDisplayDebugText, "%ld Vol", gSFXVolume);
	DEBUG_DRAW_STRING(gDisplayDebugText, 420, 350);
	sprintf(gDisplayDebugText, "%ld fps", gTimerLastFrameCount);
	DEBUG_DRAW_STRING(gDisplayDebugText, 420, 360);
	sprintf(gDisplayDebugText, "%ld ticks", gGameTicks);
	DEBUG_DRAW_STRING(gDisplayDebugText, 420, 370);
	if (gIsNetworkGame) {
		if (IsSessionHost()) {
#if DUNE_PATCH <= 102
			sprintf(gDisplayDebugText, "%d %d %ld HOST Lat", gModelResentPackets, gModelBadOrderCount, gGameTicksLatency);
#else
			sprintf(gDisplayDebugText, "%d %d H(%d)", gModelResentPackets, gModelReceiveMemberCount, gGameTicksLatency);
#endif
			DEBUG_DRAW_STRING(gDisplayDebugText, 360, 380);
		} else {
#if DUNE_PATCH <= 102
			sprintf(gDisplayDebugText, "%ld %d C(%d) Lat", gModelResentPackets, gModelBadOrderCount, gGameTicksLatency);
#else
			sprintf(gDisplayDebugText, "%ld %d C(%d)", gModelResentPackets, gModelReceiveMemberCount, gGameTicksLatency);
#endif
			DEBUG_DRAW_STRING(gDisplayDebugText, 360, 380);
		}
	}
	sprintf(gDisplayDebugText, "%d MySideId %d", gModelStallRatePenalty, gSideId);
	DEBUG_DRAW_STRING(gDisplayDebugText, 300, 370);
	if (gModelPrintAckAck) {
		DEBUG_DRAW_STRING("ACK ACK", 50, 200);
		gModelPrintAckAck = false;
	}
#if DUNE_PATCH > 102
	sprintf(gDisplayDebugText, "WQS: %d = %d (%d 2WL) (%dbps)\n",
		gModelResendScanCount, gModelResentPackets, gModelResendDelayMs, gModelLastSentBytes);
	DEBUG_DRAW_STRING(gDisplayDebugText, 30, 220);
	sprintf(gDisplayDebugText, "Orders: %d", gModelOrderCount);
	DEBUG_DRAW_STRING(gDisplayDebugText, 30, 240);
#endif
	if (gMousePos.x >= gViewportWidth || gMousePos.y <= gTabHeight) {
		sprintf(gDisplayDebugText, "Mouse %d %d ", gMousePos.x, gMousePos.y);
	} else {
		u4 tileX = ((u4)gViewportX + gMousePos.x) >> kMapTilePixelShift;
		u4 tileY = ((u4)gMousePos.y + gViewportY - gTabHeight) >> kMapTilePixelShift;
		u4 cell = tileX + gCellRows[tileY];
		sprintf(gDisplayDebugText, "Mouse %d %d Over Tile %d %d Data %08X (col %04X)", gMousePos.x, gMousePos.y,
			tileX, tileY, gGameMap.map[cell].flags, *(u2 *)gTilesetResource[gGameMap.map[cell].tileIndex]->buffer);
	}
	DEBUG_DRAW_STRING(gDisplayDebugText, 40, 380);
	DEBUG_DRAW_STRING(gMissionBloxFileName, 10, 52);
	DEBUG_DRAW_STRING(gMissionAttribFileName, 10, 62);
	DEBUG_DRAW_STRING(gMissionBriefingName, 10, 72);
	DEBUG_DRAW_STRING(gMissionMap, 10, 82);
	if (gIsNetworkGame) {
		DEBUG_DRAW_STRING("Network settings", 250, 50);
		sprintf(gDisplayDebugText, "Units=%ld", gNetUnitCount);
		DEBUG_DRAW_STRING(gDisplayDebugText, 250, 70);
		sprintf(gDisplayDebugText, "Credits=%ld", gNetStartingCredits);
		DEBUG_DRAW_STRING(gDisplayDebugText, 250, 90);
		sprintf(gDisplayDebugText, "TechLevel=%ld", gNetTechLevel);
		DEBUG_DRAW_STRING(gDisplayDebugText, 250, 110);
		sprintf(gDisplayDebugText, "AI Players=%ld", gNetAIPlayers);
		DEBUG_DRAW_STRING(gDisplayDebugText, 250, 130);
		sprintf(gDisplayDebugText, "Worms=%d", gNetWorms);
		DEBUG_DRAW_STRING(gDisplayDebugText, 250, 150);
		sprintf(gDisplayDebugText, "Crates=%d", gNetCrates);
		DEBUG_DRAW_STRING(gDisplayDebugText, 250, 170);
		for (u1 player = 0; player < gTotalPlayers; player++) {
			sprintf(gDisplayDebugText, "%d %d(%d) Player %d : %s (%d) house (%d-%d-%d)",
				gOrderQueue[player].pulseReceived, gOrderQueue[player].lastContiguousOrderID, gOrderQueue[player].lastProcessedOrderID, player,
				gScorePlayerNames[player], gOrderQueue[player].handicap, gOrderQueue[player].houseId, gSideHouseIDs[player],
				GetSide(player)->fHouseID);
			DEBUG_DRAW_STRING(gDisplayDebugText, 200, 15 * player + 190);
			gOrderQueue[player].pulseReceived = 0;
		}
	}
	if (gDebugWarningVisible) {
		RECT area;
		RGBQUAD frameColour = {100, 100, 100, 100};
		RGBQUAD textColour = {80, 80, 250, 0};
		area.left = ((u4)gViewportWidth - kDebugWarningWidth) >> 1;
		area.top = gTabHeight + 20;
		area.right = area.left + kDebugWarningWidth;
		area.bottom = area.top + 60;
		BlitRectShadow(image, &area);
		GL_DrawRect(image, &area, frameColour);
		GL_DrawStringCentered(image, gWarningTitleBuffer, area.left, area.top + 15, area.right - area.left, 0, textColour);
		GL_DrawStringCentered(image, gWarningMessageBuffer, area.left, area.top + 35, area.right - area.left, 0, textColour);
	}
	if (gSoundOn) {
		DEBUG_DRAW_STRING("Channel", 40, 300);
		DEBUG_DRAW_STRING("ID", 40, 315);
		DEBUG_DRAW_STRING("Vol", 40, 330);
		s4 channel = 0;
		for (u4 x = 100; x < 100 + kChannelCount * 30; x += 30) {
			sprintf(gDisplayDebugText, "%d", channel);
			DEBUG_DRAW_STRING(gDisplayDebugText, x, 300);
			HSAMPLE sample = gSampleMgr->fChannels[channel].sample;
			if (AIL_sample_status(sample) & SMP_PLAYING) {
				sprintf(gDisplayDebugText, "%d", gSampleMgr->fChannels[channel].sampleId);
				GL_DrawString(image, gDisplayDebugText, x, 315, 0, gDisplayDebugGreen, kFontNativeColorFromRGB);
				sprintf(gDisplayDebugText, "%d", AIL_sample_volume(sample));
				GL_DrawString(image, gDisplayDebugText, x, 330, 0, gDisplayDebugGreen, kFontNativeColorFromRGB);
			}
			channel++;
		}
		s4 priority = 0;
		for (u4 y = 350; y < 350 + kAudioPriorityCount * 15; y += 15, priority++) {
			sprintf(gDisplayDebugText, "Queue %d", priority);
			DEBUG_DRAW_STRING(gDisplayDebugText, 40, y);
			u4 head = gAudioQueueHead[priority];
			if (head != gAudioQueueTail[priority]) {
				s4 x = 100;
				do {
					sprintf(gDisplayDebugText, "[%d]", gAudioQueueArray[head][priority]);
					DEBUG_DRAW_STRING(gDisplayDebugText, x, y);
					x += 30;
					head = (head + 1) % 5;
				} while (head != gAudioQueueTail[priority]);
			}
		}
	}
}

// 0x004254A0
void BlitCredits(TImage *image, tagRECT *clip, u4 credits, s4 x, s4 y, u1 advance)
{
	u4 divisor = 10000000;
	bf seenDigit = false;
	if (credits >= 9999999) credits = 9999999;
	while (divisor) {
		u4 digit = credits / divisor;
		credits -= digit * divisor;
		if (digit) seenDigit = true;
		if (digit || seenDigit || divisor == 1)
			BlitClipTImage(image, clip, x, y, gCreditNumberImages[digit], true, true);
		else
			BlitClipTImage(image, clip, x, y, gCreditNumberImages[10], true, true);
		x += advance;
		divisor /= 10;
	}
}

// 0x00425560
void BlitPlayerCredits(TImage *image)
{
	RECT clip = {0, 0, image->width, image->height};
	TSide *side = GetSide(gSideId);
	BlitCredits(image, &clip, side->GetRealMoney(), gCreditsTextXPos, gCreditsTextYPos, 10);
}

// 0x004255C0
void InitMessageData(void)
{
	gMessageData.writeSlot = 0;
	gMessageData.readSlot = 0;
	gMessageData.count = 0;
}

// 0x004255E0
void BlitMessages(TImage *image)
{
#if DUNE_PATCH > 102
	DrawDrawOfferStatus(image);
#endif
	if (gMissionTimerTicks != kMissionTimerDisabled) {
		ch buffer[80];
		s4 minutes = gMissionTimerTicks / (25 * 60);
		s4 seconds = (gMissionTimerTicks / 25) % 60;
		sprintf(buffer, "%02d:%02d", minutes, seconds);
		GL_DrawStringPal(image, buffer, 420, gTabHeight + 4, gFontIndex, gFontPalIndex1);
	}
	if (gMessageData.count) {
		s4 y = gTabHeight + 4;
		if (IsCurrentlyShown("PAGE_INGAME") || IsCurrentlyShown("GAMEMESSAGE")) y += 20;
		u4 slot = gMessageData.writeSlot;
		for (u4 i = 0; i < gMessageData.count; i++) {
			if (slot == 0) slot = kDisplayMessageCapacity - 1; else slot--;
			GL_DrawStringPal(image, gMessageData.text[slot], 8, y, gFontIndex, gFontPalIndex1);
			y += 20;
		}
		if (gMessageData.expiresAt[gMessageData.readSlot] < gGameTicks)
			FreeMessageSlot();
	}
}

// 0x00425720
void QueueMessage(const ch *text, s4 messageKind)
{
	u4 length = strlen(text);
	if (length > sizeof(gMessageData.text[0]) - 1) {
		length = sizeof(gMessageData.text[0]) - 1;
	}
	u4 slot = gMessageData.writeSlot;
	memcpy(gMessageData.text[slot], text, length);
	gMessageData.text[slot][length] = 0;
	gMessageData.messageKind[slot] = messageKind;
	ch *buffer = gMessageData.text[slot];

	/// #BUG The loop requires the message to fit, so an overlong message is never shortened.
#if DUNE_PATCH <= 102
	if (GL_GetStringWidth(buffer, gFontIndex) + 8U >= gViewportWidth) {
		while (GL_GetStringWidth(buffer, gFontIndex) + 8U < gViewportWidth) {
#else
	if (GL_GetStringWidth(buffer, gFontIndex) + 8 >= gViewportWidth) {
		while (GL_GetStringWidth(buffer, gFontIndex) + 8 < gViewportWidth) {
#endif
			gMessageData.text[slot][strlen(buffer) - 1] = 0;
		}
	}

	gMessageData.expiresAt[slot] = gGameTicks + kDisplayMessageDurationTicks;
	gMessageData.writeSlot = (slot + 1) % kDisplayMessageCapacity;
	if (gMessageData.count == kDisplayMessageCapacity) {
		gMessageData.readSlot = gMessageData.writeSlot;
	} else {
		gMessageData.count++;
	}
}

// 0x00425830
void FreeMessageSlot(void)
{
	if (gMessageData.count) {
		gMessageData.count--;
		gMessageData.readSlot = (gMessageData.readSlot + 1) % kDisplayMessageCapacity;
	}
}

// 0x00425860
void BlitPowerbar(TImage *image)
{
	TSide *side = GetSide(gSideId);
	u4 previous = side->drawnPowerPercent;
	u4 barHeight = side->powerPercent;
	if (previous == kDrawnPowerPercentUnset) {
		BlitTImage(image, gPowerBarX, gPowerBarY, gPowerBarImages[eDisplayPowerBarBackground], 0, 0, 0);
		previous = 0;
	}
	if (barHeight == previous) return;
	/// #DECOMP Only this height clamp became signed after 1.02; the other comparisons are unsigned.
	if ((us4)barHeight > gPowerBarImages[eDisplayPowerBarBackground]->height) barHeight = gPowerBarImages[eDisplayPowerBarBackground]->height;
	if (previous > barHeight) {
		RECT sourceRect = {0, gPowerBarImages[eDisplayPowerBarBackground]->height - previous, gPowerBarImages[eDisplayPowerBarBackground]->width,
			gPowerBarImages[eDisplayPowerBarBackground]->height - barHeight};
		BlitTImage(image, gPowerBarX, gPowerBarY - previous + gPowerBarImages[eDisplayPowerBarBackground]->height,
			gPowerBarImages[eDisplayPowerBarBackground], &sourceRect, 0, 0);
	}
	s4 frame = eDisplayPowerBarMedium;
	if (barHeight >= 100) frame = eDisplayPowerBarFull;
	else if (barHeight <= 50) frame = eDisplayPowerBarLow;
	s4 oldFrame = eDisplayPowerBarMedium;
	if (previous >= 100) oldFrame = eDisplayPowerBarFull;
	else if (previous <= 50) oldFrame = eDisplayPowerBarLow;
	if (frame == oldFrame) {
		if (previous < barHeight) {
			RECT sourceRect = {0, gPowerBarImages[eDisplayPowerBarBackground]->height - barHeight, gPowerBarImages[eDisplayPowerBarBackground]->width,
				gPowerBarImages[eDisplayPowerBarBackground]->height - previous};
			BlitTImage(image, gPowerBarX, gPowerBarY - barHeight + gPowerBarImages[eDisplayPowerBarBackground]->height,
				gPowerBarImages[frame], &sourceRect, 0, 0);
		}
	} else {
		RECT sourceRect = {0, gPowerBarImages[eDisplayPowerBarBackground]->height - barHeight, gPowerBarImages[eDisplayPowerBarBackground]->width,
			gPowerBarImages[eDisplayPowerBarBackground]->height};
		BlitTImage(image, gPowerBarX, gPowerBarY - barHeight + gPowerBarImages[eDisplayPowerBarBackground]->height,
			gPowerBarImages[frame], &sourceRect, 0, 0);
	}
	side->drawnPowerPercent = barHeight;
}

#define kColourFadeWeightOne 64

// NO_OUT_OF_LINE_COUNTERPART
static inline s4 BlendChannel(u2 from, u2 to, u2 weight, u2 inverse, s4 mask)
{
	return ((from & mask) * weight + (to & mask) * inverse) / kColourFadeWeightOne & mask;
}

// 0x004259F0
void BlitColourFadeIn(s4 weight, TImage *dest, s4 x, s4 y, TImage *source)
{
	if (dest->bitDepth == eImageBitDepthRGB16 && source->bitDepth == eImageBitDepthIndexed8) {
		if (!source->palette)
			DebugFatal("ColourFadeIn", "Null palette");
		s4 inverse = kColourFadeWeightOne - weight;
		u1 *input = source->buffer;
		u2 *row = (u2 *)dest->buffer + x + dest->width * y;
		for (u4 rowIndex = 0; rowIndex < source->height; rowIndex++) {
			u2 *output = row;
			for (u4 column = 0; column < source->width; column++) {
				u2 *palette = (u2 *)source->palette->data;
				u2 from = palette[*input];
				u2 to = *output;
				s4 red, green, blue;
				if (gPixelFormat == eImagePixelFormatRGB565) {
					red = BlendChannel(from, to, weight, inverse, kImageRGB565RedMask);
					green = BlendChannel(from, to, weight, inverse, kImageRGB565GreenMask);
					blue = BlendChannel(from, to, weight, inverse, kImageChannel5Mask);
				} else {
					red = BlendChannel(from, to, weight, inverse, kImageRGB555RedMask);
					green = BlendChannel(from, to, weight, inverse, kImageRGB555GreenMask);
					blue = BlendChannel(from, to, weight, inverse, kImageChannel5Mask);
				}
				*output = red | green | blue;
				input++;
				output++;
			}
			row += dest->width;
		}
	} else {
		RECT sourceRect = {0, 0, source->width, source->height};
		BlitTImage(dest, x, y, source, &sourceRect, 0, 0);
	}
}

#define kRadarScoreSkipTickMask 0x10

// 0x00425C60
void BlitRadarScore(TImage *image)
{
	if (gGameTicks & kRadarScoreSkipTickMask) return;
	TSide *side;
	s4 y = gRadarLocationY;
	BlitTImage(image, gRadarLocationX, y, gUIImage, 0, 0, 0);
	if (gDisplayDebugScores) {
		GL_DrawString(image, "s, ub bb, ul bl, uk bk", gRadarLocationX, y, 0, gDisplayDebugColor, kFontNativeColorFromRGB);
		y += 20;
	} else {
		GL_DrawString(image, GetTextString(GetTextID("UI_Name"), true), gRadarLocationX, y, 0, gDisplayDebugColor, kFontNativeColorFromRGB);
		GL_DrawStringRightAligned(image, GetTextString(GetTextID("UI_Score"), true),
			gRadarLocationX + gRadarSideImages[0]->width, y, 0, gDisplayDebugColor, kFontNativeColorFromRGB);
		y += 20;
	}
	for (u4 index = 0; index < gSidesToProcess; index++) {
		side = GetSide(index);
		if (index != gSideId && gAIArray[index].fIsAI != true && !gOrderQueue[index].networkParticipant)
			continue;
		s4 colorIndex;
		if (gBitsPerPixel == eImageBitDepthRGB16) colorIndex = gRadarSideColors16[index];
		else colorIndex = gRadarSideColors8[index];
		if (gDisplayDebugScores) {
			sprintf(gRadarScoreText, "%d, %2d %2d, %2d %2d, %2d %2d", index,
				side->fUnitsBuilt, side->fBuildingsBuilt, side->unitsLost, side->buildingsLost, side->unitsKilled, side->buildingsDestroyed);
			GL_DrawString(image, gRadarScoreText, gRadarLocationX, y, 0, gDisplayDebugColor, colorIndex);
			y += 12;
		} else {
			bf shown = true;
			if (gIsNetworkGame) {
				if (gAIArray[index].fIsAI && gDeadOrder[index] == 0xFF) {
					GL_DrawString(image, GetTextString(GetTextID("UI_Computer"), true),
						gRadarLocationX, y, 0, gDisplayDebugColor, colorIndex);
				} else if (gDeadOrder[index] == 0xFF) {
					GL_DrawString(image, gScorePlayerNames[index], gRadarLocationX, y, 0, gDisplayDebugColor, colorIndex);
				} else {
					shown = false;
				}
			} else if (index == gSideId) {
				GL_DrawString(image, gNetPlayerName, gRadarLocationX, y, 0, gDisplayDebugColor, colorIndex);
			} else if (gAIArray[index].fIsAI && gDeadOrder[index] == 0xFF) {
				GL_DrawString(image, GetTextString(GetTextID("UI_Computer"), true),
					gRadarLocationX, y, 0, gDisplayDebugColor, colorIndex);
			} else {
				shown = false;
			}
			if (shown) {
				u4 score = side->unitsKilled + side->buildingsDestroyed;
				sprintf(gRadarScoreText, "%d", score);
				GL_DrawStringRightAligned(image, gRadarScoreText, gRadarLocationX + gRadarSideImages[0]->width,
					y, 0, gDisplayDebugColor, colorIndex);
				y += 12;
			}
		}
	}
	gTacticalData.radarFade = 1;
}

// 0x00425FA0
void BlitRadarHouseImage(TImage *image)
{
	if (gTacticalData.radarFade <= kColourFadeWeightOne) {
		u4 side = gSideHouseIDs[gSideId];
		if (side >= ARRAY_SIZE(gRadarSideImages)) side = eSideHouseAtreides;
		BlitColourFadeIn(gTacticalData.radarFade, image, gRadarLocationX, gRadarLocationY, gRadarSideImages[side]);
		gTacticalData.radarFade++;
	}
}

// 0x00426000
void BlitRadar(TImage *image)
{
	u1 side;
	u1 x;
	u1 y;
#if DUNE_PATCH <= 102
	u2 viewportColor;
	s4 left, top;
#endif
	RECT clip = {0, 0, image->width, image->height};
	if (gTacticalData.radarFade) {
		BlitTImage(image, gRadarLocationX, gRadarLocationY, gUIImage, 0, 0, 0);
		gTacticalData.radarFade = 0;
	}
	s4 offsetX = (gRadarSideImages[0]->width - gGameMap.width) / 2;
	s4 offsetY = (gRadarSideImages[0]->height - gGameMap.height) / 2;
	s4 origin = image->width * (offsetY + gRadarLocationY) + offsetX + gRadarLocationX;
#if DUNE_PATCH <= 102
	if (gShroudEnabled) {
		BlitTImage(image, offsetX + gRadarLocationX, offsetY + gRadarLocationY, gRadarRevealedMap, 0, 0, 0);
	} else {
		BlitTImage(image, offsetX + gRadarLocationX, offsetY + gRadarLocationY, gRadarUnshroudedMap, 0, 0, 0);
	}
#else
	BlitTImage(image, offsetX + gRadarLocationX, offsetY + gRadarLocationY, gRadarRevealedMap, 0, 0, 0);
#endif
	if (image->bitDepth == eImageBitDepthRGB16) {
		u2 *pixels = (u2 *)image->buffer + origin;
		for (side = 0; side < gSidesToProcess; side++) {
			u2 color = gRadarSideColors16[side];
			for (TObject *unitObject = GetSide(side)->unitHead; unitObject; unitObject = unitObject->next) {
				TUnit *unit = &unitObject->unit;
				x = unit->blockToX;
				y = unit->blockToY;
#if DUNE_PATCH <= 102
				if (x < gGameMap.width && y < gGameMap.height && (!gGameMap.map[x + gCellRows[y]].shroudIndex || !gShroudEnabled)
#else
				if (x < gGameMap.width && y < gGameMap.height && !gGameMap.map[x + gCellRows[y]].shroudIndex
#endif
					&& (side == gSideId || !(unit->flags & UFLAGS_STEALTH))) {
					u2 *pixel = pixels + image->width * y + x;
					ch behavior = gUnitTemplateAttributes[unit->type].behavior;
					if (behavior == eUnitBehaviorSandworm) *pixel = gColorTan16;
					else if (!(unit->flags & UFLAGS_AIRBORNE) || behavior == eUnitBehaviorOrnithopter) *pixel = color;
				}
			}
		}
#if DUNE_PATCH <= 102
		left = gViewportX / kMapTilePixels + offsetX + gRadarLocationX;
		top = gViewportY / kMapTilePixels + offsetY + gRadarLocationY;
		viewportColor = gColorDarkGreen16;
#else
		s4 left = gViewportX / kMapTilePixels + offsetX + gRadarLocationX;
		s4 top = gViewportY / kMapTilePixels + offsetY + gRadarLocationY;
		DrawRectClipTImage(image, &clip, left, top, gViewportWidth / kMapTilePixels - 1 + left, gViewportHeight / kMapTilePixels + top, gColorDarkGreen16);
#endif
	} else {
		u1 *pixels = image->buffer + origin;
		for (side = 0; side < gSidesToProcess; side++) {
			u1 color = gRadarSideColors8[side];
			TSide *sideData = GetSide(side);
			for (TObject *unitObject = sideData->unitHead; unitObject; unitObject = unitObject->next) {
				TUnit *unit = &unitObject->unit;
				x = unit->blockToX;
				y = unit->blockToY;
#if DUNE_PATCH <= 102
				if (x < gGameMap.width && y < gGameMap.height && (!gGameMap.map[x + gCellRows[y]].shroudIndex || !gShroudEnabled)
#else
				if (x < gGameMap.width && y < gGameMap.height && !gGameMap.map[x + gCellRows[y]].shroudIndex
#endif
					&& (side == gSideId || !(unit->flags & UFLAGS_STEALTH))) {
					u1 *pixel = pixels + image->width * y + x;
					ch behavior = gUnitTemplateAttributes[unit->type].behavior;
					if (behavior == eUnitBehaviorSandworm) *pixel = gColorTan8;
					else if (!(unit->flags & UFLAGS_AIRBORNE) || behavior == eUnitBehaviorOrnithopter) *pixel = color;
				}
			}
		}
#if DUNE_PATCH <= 102
		left = gViewportX / kMapTilePixels + offsetX + gRadarLocationX;
		top = gViewportY / kMapTilePixels + offsetY + gRadarLocationY;
		viewportColor = gColorDarkGreen8;
#else
		s4 left = gViewportX / kMapTilePixels + offsetX + gRadarLocationX;
		s4 top = gViewportY / kMapTilePixels + offsetY + gRadarLocationY;
		DrawRectClipTImage(image, &clip, left, top, gViewportWidth / kMapTilePixels - 1 + left, gViewportHeight / kMapTilePixels + top, gColorDarkGreen8);
#endif
	}
#if DUNE_PATCH <= 102
	DrawRectClipTImage(image, &clip, left, top, gViewportWidth / kMapTilePixels - 1 + left, gViewportHeight / kMapTilePixels + top, viewportColor);
#endif
}

#define kIconTangentFractionBits 8
#define kIconBuildProgressFractionBits 6

#define COPY_ICON_ROW8(start, count) memcpy(output start, input start, count)

#define COPY_ICON_ROW16(start, count) \
	pixel = output start; \
	index = input start; \
	remaining = count; \
	palette = (u2 *)source->palette->data; \
	while (remaining--) *pixel++ = palette[*index++]

// Copies the part of the icon between the two angles, a quarter at a time.
#define SWEEP_ICON(pixels, COPY_ROW) \
	if (firstAngle < kIconSweepQuarterTurn) { \
		width = dest->width; \
		offset = dest->height / 2 * dest->width; \
		output = pixels + offset + width / 2; \
		input = source->buffer + offset + width / 2; \
		firstStep = gTangentValues[firstAngle]; \
		lastStep = lastAngle < kIconSweepQuarterTurn ? gTangentValues[lastAngle] : gTangentValues[kIconSweepLastTangent]; \
		for (row = 0; row < dest->height / 2; row++) { \
			firstX = row * firstStep >> kIconTangentFractionBits; \
			lastX = row * lastStep >> kIconTangentFractionBits; \
			if (firstX > width / 2) firstX = width / 2; \
			if (lastX > width / 2) lastX = width / 2; \
			COPY_ROW(+ firstX, lastX - firstX); \
			width = dest->width; \
			output -= width; \
			input -= width; \
		} \
	} \
	if (firstAngle < kIconSweepHalfTurn && lastAngle > kIconSweepQuarterTurn) { \
		width = dest->width; \
		offset = dest->height / 2 * dest->width; \
		output = pixels + offset + width / 2; \
		input = source->buffer + offset + width / 2; \
		firstStep = firstAngle > kIconSweepQuarterTurn ? gTangentValues[kIconSweepHalfTurn - firstAngle] : gTangentValues[kIconSweepLastTangent]; \
		lastStep = lastAngle < kIconSweepHalfTurn ? gTangentValues[kIconSweepHalfTurn - lastAngle] : gTangentValues[0]; \
		for (row = 1; row < dest->height / 2; row++) { \
			firstX = row * firstStep >> kIconTangentFractionBits; \
			lastX = row * lastStep >> kIconTangentFractionBits; \
			if (firstX > width / 2) firstX = width / 2; \
			if (lastX > width / 2) lastX = width / 2; \
			COPY_ROW(+ lastX, firstX - lastX); \
			width = dest->width; \
			output += width; \
			input += width; \
		} \
	} \
	if (firstAngle < kIconSweepThreeQuarterTurn && lastAngle > kIconSweepHalfTurn) { \
		width = dest->width; \
		offset = dest->height / 2 * dest->width; \
		output = pixels + offset + width / 2; \
		input = source->buffer + offset + width / 2; \
		firstStep = firstAngle > kIconSweepHalfTurn ? gTangentValues[firstAngle - kIconSweepHalfTurn] : gTangentValues[0]; \
		lastStep = lastAngle < kIconSweepThreeQuarterTurn ? gTangentValues[lastAngle - kIconSweepHalfTurn] : gTangentValues[kIconSweepLastTangent]; \
		for (row = 1; row < dest->height / 2; row++) { \
			firstX = row * firstStep >> kIconTangentFractionBits; \
			lastX = row * lastStep >> kIconTangentFractionBits; \
			if (firstX > width / 2) firstX = width / 2; \
			if (lastX > width / 2) lastX = width / 2; \
			COPY_ROW(- lastX, lastX - firstX); \
			width = dest->width; \
			output += width; \
			input += width; \
		} \
	} \
	if (lastAngle > kIconSweepThreeQuarterTurn) { \
		width = dest->width; \
		offset = dest->height / 2 * dest->width; \
		output = pixels + offset + width / 2; \
		input = source->buffer + offset + width / 2; \
		firstStep = firstAngle > kIconSweepThreeQuarterTurn ? gTangentValues[kIconSweepFullTurn - firstAngle] : gTangentValues[kIconSweepLastTangent]; \
		lastStep = lastAngle < kIconSweepFullTurn ? gTangentValues[kIconSweepFullTurn - lastAngle] : gTangentValues[0]; \
		for (row = 0; row < dest->height / 2; row++) { \
			firstX = row * firstStep >> kIconTangentFractionBits; \
			lastX = row * lastStep >> kIconTangentFractionBits; \
			if (firstX > width / 2) firstX = width / 2; \
			if (lastX > width / 2) lastX = width / 2; \
			COPY_ROW(- firstX, firstX - lastX); \
			width = dest->width; \
			output -= width; \
			input -= width; \
		} \
	}

// 0x004263B0
void UpdateIconImage(TImage *source, TImage *dest, u2 firstAngle, u2 lastAngle)
{
	if (dest->bitDepth == eImageBitDepthIndexed8 && source->bitDepth == eImageBitDepthIndexed8) {
		s4 width;
		s4 offset;
		u1 *output;
		u1 *input;
		u2 firstStep;
		u2 lastStep;
		s4 row;
		s4 firstX;
		s4 lastX;
		SWEEP_ICON(dest->buffer, COPY_ICON_ROW8);
	} else if (dest->bitDepth == eImageBitDepthRGB16 && source->bitDepth == eImageBitDepthIndexed8) {
		s4 width;
		s4 offset;
		u2 *output;
		u1 *input;
		u2 firstStep;
		u2 lastStep;
		s4 row;
		s4 firstX;
		s4 lastX;
		u2 *pixel;
		u2 *palette;
		u1 *index;
		u4 remaining;
		SWEEP_ICON((u2 *)dest->buffer, COPY_ICON_ROW16);
	} else {
		DebugFatal("UpdateIconImage", "Invalid format");
	}
}

// 0x00426E80
void BlitUIIcons(TImage *image, s4 strip1Prev, s4 strip1Cur, s4 strip2Prev, s4 strip2Cur, bf redrawAll)
{
	RECT fullRect = {0, 0, image->width, image->height};
	s4 x = gSidebarStrip1X;
	s4 y = gSidebarStrip1Y;
	RECT strip1Rect = {gSidebarStrip1X, gSidebarStrip1Y, gSidebarStrip1X + gBuildingConstructionIconImage->width,
		gSidebarStrip1Y + gSidebarIconRowSpacing * gSidebarIconCount};
	s4 iconCount = gSidebarIconCount;
	gWorkingPalette = gIdentityPalette;
	if (strip1Cur != strip1Prev) {
		y -= gBuildingConstructionIconImage->height / 2;
		iconCount++;
		if (strip1Cur < strip1Prev) strip1Prev--;
	}
	u4 tick = ++gUIIconFlashTick;
	if ((s4)tick > kUIIconFlashLastPhase) {
		tick = 0;
		gUIIconFlashTick = 0;
	}
	RGBQUAD flashColour = {tick + kUIIconFlashRedBlueBias, tick - kUIIconFlashGreenBias, tick + kUIIconFlashRedBlueBias, 0};
	if (gBitsPerPixel == eImageBitDepthRGB16) {
		u2 flash16 = RGB24ToRGB16(gPixelFormat, flashColour);
		u2 *palette = (u2 *)(GL_GetFontPalette(gFontPalIndex2) + kIconFlashFontFirstEntry * sizeof(u2));
		for (s4 i = 0; i < kIconFlashFontEntryCount; i++) palette[i] = flash16;
	} else {
		ch palIndex = RGB24ToPal(flashColour.rgbRed >> kImageRGB8ToPaletteShift, flashColour.rgbGreen >> kImageRGB8ToPaletteShift, flashColour.rgbBlue >> kImageRGB8ToPaletteShift, gImagePalette, false, false, true);
		ch *palette = GL_GetFontPalette(gFontPalIndex2) + kIconFlashFontFirstEntry;
		for (s4 i = 0; i < kIconFlashFontEntryCount; i++) palette[i] = palIndex;
	}
	TSide *side = GetSide(gSideId);
	if (side->fBuildingBuildJob.itemType >= 100)
		DebugFatal("BlitUIIcons", "Invalid index");
	if (side->fBuildingBuildJob.itemType >= 0) {
		if (redrawAll) {
			BlitClipTImageColoured(gBuildingConstructionIconImage, &fullRect, 0, 0, gBuildingUIIcons[side->fBuildingBuildJob.itemType], 0);
			UpdateIconImage(gBuildingUIIcons[side->fBuildingBuildJob.itemType], gBuildingConstructionIconImage, 0, side->fBuildingBuildJob.progress >> kIconBuildProgressFractionBits);
		} else {
			if (!side->fBuildingBuildJob.previousProgress)
				BlitClipTImageColoured(gBuildingConstructionIconImage, &fullRect, 0, 0, gBuildingUIIcons[side->fBuildingBuildJob.itemType], 0);
			UpdateIconImage(gBuildingUIIcons[side->fBuildingBuildJob.itemType], gBuildingConstructionIconImage,
				side->fBuildingBuildJob.previousProgress >> kIconBuildProgressFractionBits, side->fBuildingBuildJob.progress >> kIconBuildProgressFractionBits);
		}
	}
	s4 i;
	for (i = 0; i < iconCount; i++) {
		if ((u1)side->buildingIcons[strip1Prev + i] != 0xFF) {
			if (side->fBuildingBuildJob.itemType < 0) {
				BlitClipTImage(image, &strip1Rect, x, y + gSidebarIconRowSpacing * i, gBuildingUIIcons[side->buildingIcons[strip1Prev + i]], false, false);
			} else if (side->buildingIcons[strip1Prev + i] == side->fBuildingBuildJob.itemType) {
				BlitClipTImage(image, &strip1Rect, x, y + gSidebarIconRowSpacing * i, gBuildingConstructionIconImage, false, false);
				if (y == gSidebarStrip1Y) {
					if (side->fBuildingBuildJob.onHold)
						GL_DrawStringCenteredPal(image, GetTextString(GetTextID("Hold"), true), x,
							y + gSidebarIconRowSpacing * i + kSidebarIconTextOffsetY, gSidebarIconWidth, gFontIndex, gFontPalIndex2);
					if (side->fBuildingBuildJob.progress >= kBuildProgressComplete) {
						GL_DrawStringCenteredPal(image, GetTextString(GetTextID("Ready"), true), x,
							y + gSidebarIconRowSpacing * i + kSidebarIconTextOffsetY, gSidebarIconWidth, gFontIndex, gFontPalIndex2);
						RECT readyRect = {x, y + gSidebarIconRowSpacing * i, x + gBuildingConstructionIconImage->width - 1,
							y + gBuildingConstructionIconImage->height + gSidebarIconRowSpacing * i - 1};
						GL_DrawRect(image, &readyRect, flashColour);
					}
				}
			} else {
				BlitClipTImageColoured(image, &strip1Rect, x, y + gSidebarIconRowSpacing * i, gBuildingUIIcons[side->buildingIcons[strip1Prev + i]], 0);
			}
		} else {
			BlitClipTImage(image, &strip1Rect, x, y + gSidebarIconRowSpacing * i, gSidebarEmptyIconImage, false, false);
		}
	}
	for (u4 slot = 0; slot < MAX_BUILDABLE_UNITS; slot++) {
		TSideBuildJob *job = &side->fUnitBuildJobs[slot];
		if (job->itemType >= 0) {
			if (redrawAll) {
				BlitClipTImageColoured(gUnitConstructionIconImages[slot], &fullRect, 0, 0, gUnitUIIcons[job->itemType], 0);
				UpdateIconImage(gUnitUIIcons[job->itemType], gUnitConstructionIconImages[slot], 0, job->progress >> kIconBuildProgressFractionBits);
			} else {
				if (!job->previousProgress)
					BlitClipTImageColoured(gUnitConstructionIconImages[slot], &fullRect, 0, 0, gUnitUIIcons[job->itemType], 0);
				UpdateIconImage(gUnitUIIcons[job->itemType], gUnitConstructionIconImages[slot], job->previousProgress >> kIconBuildProgressFractionBits, job->progress >> kIconBuildProgressFractionBits);
			}
		}
	}

	s4 strip2X = gSidebarStrip2X;
	s4 strip2Y = gSidebarStrip2Y;
	iconCount = gSidebarIconCount;
	RECT strip2Rect = {gSidebarStrip2X, gSidebarStrip2Y, gSidebarStrip2X + gUnitConstructionIconImages[0]->width,
		gSidebarStrip2Y + gSidebarIconRowSpacing * gSidebarIconCount};
	if (strip2Cur != strip2Prev) {
		strip2Y -= gUnitConstructionIconImages[0]->height / 2;
		iconCount++;
		if (strip2Cur < strip2Prev) strip2Prev--;
	}
	for (i = 0; i < iconCount; i++) {
		u4 unitType = side->unitIcons[strip2Prev + i];
		if (unitType != -1) {
			s4 matchingIndex = -1;
			bf productionMatch = false;
			s4 firstPrerequisite = gUnitTemplateAttributes[unitType].firstPrerequisite;
			for (u4 j = 0; j < MAX_BUILDABLE_UNITS; j++) {
				TSideBuildJob *scan = &side->fUnitBuildJobs[j];
				s4 itemType = scan->itemType;
				if (itemType >= 0) {
					if (gUnitTemplateAttributes[itemType].firstPrerequisite == firstPrerequisite) {
						if (!IS_SPECIAL_WEAPON(gUnitTemplateAttributes[itemType].behavior))
							productionMatch = true;
					}
					if (unitType == itemType) matchingIndex = j;
				}
			}
			if (IS_SPECIAL_WEAPON(gUnitTemplateAttributes[unitType].behavior))
				productionMatch = true;
			if (!productionMatch) {
				BlitClipTImage(image, &strip2Rect, strip2X, strip2Y + gSidebarIconRowSpacing * i, gUnitUIIcons[unitType], false, false);
			} else {
				if (matchingIndex >= 0) {
					BlitClipTImage(image, &strip2Rect, strip2X, strip2Y + gSidebarIconRowSpacing * i, gUnitConstructionIconImages[matchingIndex], false, false);
					if (strip2Y == gSidebarStrip2Y) {
						if (side->fUnitBuildJobs[matchingIndex].onHold)
							GL_DrawStringCenteredPal(image, GetTextString(GetTextID("Hold"), true), strip2X,
								strip2Y + gSidebarIconRowSpacing * i + kSidebarIconTextOffsetY, gSidebarIconWidth, gFontIndex, gFontPalIndex2);
						if (side->fUnitBuildJobs[matchingIndex].progress >= kBuildProgressComplete) {
							GL_DrawStringCenteredPal(image, GetTextString(GetTextID("Ready"), true), strip2X,
								strip2Y + gSidebarIconRowSpacing * i + kSidebarIconTextOffsetY, gSidebarIconWidth, gFontIndex, gFontPalIndex2);
							RECT readyRect = {strip2X, strip2Y + gSidebarIconRowSpacing * i, strip2X + gBuildingConstructionIconImage->width - 1,
								strip2Y + gBuildingConstructionIconImage->height + gSidebarIconRowSpacing * i - 1};
							GL_DrawRect(image, &readyRect, flashColour);
						}
					}
				} else {
					BlitClipTImageColoured(image, &strip2Rect, strip2X, strip2Y + gSidebarIconRowSpacing * i, gUnitUIIcons[unitType], 0);
				}
			}
		} else {
			BlitClipTImage(image, &strip2Rect, strip2X, strip2Y + gSidebarIconRowSpacing * i, gSidebarEmptyIconImage, false, false);
		}
	}
}

// 0x00427690
void BlitUIStarportIcons(TImage *image, u1 side)
{
	TSide *sideData = GetSide(side);
	u4 totalPending = 0;
	RECT fullRect = {0, 0, image->width, image->height};
	/// #BUG An empty offer reads before the pending counts and can select an invalid stock or icon entry.
	for (u4 slot = 0; slot < kStarportSlotCount; slot++) {
		totalPending += sideData->pendingUnitCounts[sideData->starportTypes[slot]];
	}
	for (u4 i = 0; i < kStarportSlotCount; i++) {
		u4 type = sideData->starportTypes[i];
		if (!(i & 1)) {
			if (sideData->stockCounts[type] && !sideData->fStarportDeliveryPending && totalPending < 6)
				BlitClipTImage(image, gSidebarStrip1X, gSidebarIconRowSpacing * (i >> 1) + gSidebarStrip1Y, gUnitUIIcons[type], 0, false, 0);
			else
				BlitClipTImageColoured(image, &fullRect, gSidebarStrip1X, gSidebarIconRowSpacing * (i >> 1) + gSidebarStrip1Y, gUnitUIIcons[type], 0);
			BlitClipTImage(image, &fullRect, gSidebarStrip1X + 4, gSidebarIconRowSpacing * (i >> 1) + 4 + gSidebarStrip1Y,
				gTemplateNumberImages[sideData->pendingUnitCounts[type]], true, true);
		} else {
			if (sideData->stockCounts[type] && !sideData->fStarportDeliveryPending && totalPending < 6)
				BlitClipTImage(image, gSidebarStrip2X, gSidebarIconRowSpacing * (i >> 1) + gSidebarStrip1Y, gUnitUIIcons[type], 0, false, 0);
			else
				BlitClipTImageColoured(image, &fullRect, gSidebarStrip2X, gSidebarIconRowSpacing * (i >> 1) + gSidebarStrip1Y, gUnitUIIcons[type], 0);
			BlitClipTImage(image, &fullRect, gSidebarStrip2X + 4, gSidebarIconRowSpacing * (i >> 1) + 4 + gSidebarStrip1Y,
				gTemplateNumberImages[sideData->pendingUnitCounts[type]], true, true);
		}
	}
}

// The upgrade icons fill the two strips by turns.
// NO_OUT_OF_LINE_COUNTERPART
static inline void BlitIcon(TImage *image, u4 i, TImage *&icon)
{
	if (!(i & 1))
		BlitClipTImage(image, gSidebarStrip1X, (i >> 1) * gSidebarIconRowSpacing + gSidebarStrip1Y, icon, 0, false, 0);
	else
		BlitClipTImage(image, gSidebarStrip2X, (i >> 1) * gSidebarIconRowSpacing + gSidebarStrip1Y, icon, 0, false, 0);
}

// 0x004278A0
void BlitUIUpgradeIcons(TImage *image, u4 techLevel, bf redrawAll)
{
	TSide *side = GetSide(gSideId);
	RECT fullRect = {0, 0, image->width, image->height};
	if (++gUpgradeIconFlashTick > kUIIconFlashLastPhase)
		gUpgradeIconFlashTick = 0;
	RGBQUAD flashColour = {gUpgradeIconFlashTick + kUIIconFlashRedBlueBias, gUpgradeIconFlashTick - kUIIconFlashGreenBias,
		gUpgradeIconFlashTick + kUIIconFlashRedBlueBias, 0};
	if (side->fUpgradeBuildJob.itemType >= 0) {
		if (redrawAll) {
			BlitClipTImageColoured(gBuildingConstructionIconImage, &fullRect, 0, 0, gBuildingUIIcons[side->fUpgradeBuildJob.itemType], 0);
			UpdateIconImage(gBuildingUIIcons[side->fUpgradeBuildJob.itemType], gBuildingConstructionIconImage, 0, side->fUpgradeBuildJob.progress >> kIconBuildProgressFractionBits);
		} else {
			if (!side->fUpgradeBuildJob.previousProgress)
				BlitClipTImageColoured(gBuildingConstructionIconImage, &fullRect, 0, 0, gBuildingUIIcons[side->fUpgradeBuildJob.itemType], 0);
			UpdateIconImage(gBuildingUIIcons[side->fUpgradeBuildJob.itemType], gBuildingConstructionIconImage,
				side->fUpgradeBuildJob.previousProgress >> kIconBuildProgressFractionBits, side->fUpgradeBuildJob.progress >> kIconBuildProgressFractionBits);
		}
	}
	for (u4 i = 0; i < kUpgradeSlotCount; i++) {
		s4 icon = side->upgradeTypes[i];
		/// #BUG An empty upgrade slot reads the building template at index -1.
		u4 group = gBuildingTemplateAttributes[icon].logicalGroup;
		if (icon != -1 && side->buildingCounts[group]) {
			if (side->fUpgradeBuildJob.itemType >= 0) {
				if (side->fUpgradeBuildJob.itemType == icon) {
					BlitIcon(image, i, gBuildingConstructionIconImage);
					if (side->fUpgradeBuildJob.onHold) {
						if (!(i & 1))
							GL_DrawStringCentered(image, GetTextString(GetTextID("Hold"), true), gSidebarStrip1X,
								gSidebarIconRowSpacing * (i >> 1) + gSidebarStrip1Y + kSidebarIconTextOffsetY, gSidebarIconWidth, 0, flashColour);
						else
							GL_DrawStringCentered(image, GetTextString(GetTextID("Hold"), true), gSidebarStrip2X,
								gSidebarIconRowSpacing * (i >> 1) + gSidebarStrip1Y + kSidebarIconTextOffsetY, gSidebarIconWidth, 0, flashColour);
					}
				} else if (!(i & 1))
					BlitClipTImageColoured(image, &fullRect, gSidebarStrip1X, gSidebarIconRowSpacing * (i >> 1) + gSidebarStrip1Y, gBuildingUIIcons[icon], 0);
				else
					BlitClipTImageColoured(image, &fullRect, gSidebarStrip2X, gSidebarIconRowSpacing * (i >> 1) + gSidebarStrip1Y, gBuildingUIIcons[icon], 0);
			} else {
				u4 level = side->buildingUpgradeLevels[group];
				bf allowed = false;
				if (level < kBuildingUpgradeLevels)
					allowed = techLevel >= gBuildingTemplateAttributes[side->upgradeTypes[i]].techLevels[level + 1];
				if (allowed) {
					BlitIcon(image, i, gBuildingUIIcons[icon]);
				} else if (!(i & 1))
					BlitClipTImageColoured(image, &fullRect, gSidebarStrip1X, gSidebarIconRowSpacing * (i >> 1) + gSidebarStrip1Y, gBuildingUIIcons[icon], 0);
				else
					BlitClipTImageColoured(image, &fullRect, gSidebarStrip2X, gSidebarIconRowSpacing * (i >> 1) + gSidebarStrip1Y, gBuildingUIIcons[icon], 0);
			}
		} else BlitIcon(image, i, gSidebarEmptyIconImage);
	}
}

// 0x00427CC0
void BlitSidebarButtons(TImage *image)
{
	u4 i;
	for (i = 0; i < eSidebarButtonCount; i++) {
		if (!gSidebarButtons[i].state && gSidebarButtons[i].drawnState != gSidebarButtons[i].state) {
			gSidebarButtons[i].drawnState = gSidebarButtons[i].state;
			BlitClipTImage(image, gSidebarButtons[i].x, gSidebarButtons[i].y, gSidebarButtons[i].images[eSidebarButtonDisabled], 0, true, 0);
		}
	}
	for (i = 0; i < eSidebarButtonCount; i++) {
		if (gSidebarButtons[i].state && gSidebarButtons[i].drawnState != gSidebarButtons[i].state) {
			gSidebarButtons[i].drawnState = gSidebarButtons[i].state;
			BlitClipTImage(image, gSidebarButtons[i].x, gSidebarButtons[i].y, gSidebarButtons[i].images[gSidebarButtons[i].state], 0, true, 0);
		}
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void SetSideColours(TImage *image, u1 bank)
{
	if (image->palette && image->bitDepth == eImageBitDepthIndexed8)
		memcpy(image->palette->data + (kImagePaletteSearchEnd * sizeof(u2)), gColoursBinPalette[bank], sizeof(gColoursBinPalette[0]));
}

// 0x00427D50
void BlitBuildingFoundation(TImage *image)
{
	RECT rect = {0, gTabHeight, gViewportWidth, gTabHeight + gViewportHeight};
	for (u1 i = 0; i < gSidesToProcess; i++) {
		TObject *buildingObject = GetSide(i)->buildingHead;
		u1 sideBank = gSideColourIDs[i];
		if (gBitsPerPixel == eImageBitDepthIndexed8)
			gWorkingPalette = gSidePaletteBanks[sideBank];
		while (buildingObject) {
			TBuilding *building = &buildingObject->building;
			if (!(building->flags & BFLAGS_SKIPSORTEDDRAW)) {
				s4 type = building->type;
				if (type >= gBuildingTypeNum)
					DebugFatal("BlitBuildingFoundation", "Error with data, buildingType = %d", type);
				s4 art = gBuildingTemplateAttributes[type].buildingArtIndex;
				TImage *foundation;
				if (!gBuildingElements[art][0] && (us4)building->health < (us4)gBuildingTemplateAttributes[type].hitPoints / 2
					&& !(building->flags & BFLAGS_BUILDUPMASK))
					foundation = gBuildingAlternateElements[art][0];
				else
					foundation = gBuildingDataImages[art];
				if (foundation) {
					SetSideColours(foundation, sideBank);
					bf drawFoundation = true;
					if (building->flags & BFLAGS_BUILDUPMASK)
						drawFoundation = false;
					if (!drawFoundation && building->buildupFrame / 3 >= gBuildingTemplateAttributes[type].buildupFramesToShow)
						drawFoundation = true;
					if (drawFoundation) {
						s4 x = building->x / kPositionOnePixel - foundation->xOffset - gViewportX;
						s4 y = gTabHeight + building->y / kPositionOnePixel - foundation->yOffset - gViewportY;
						if (building->colourFlashCountdown & COLOURFLASHFLAGS_COLOURED)
							BlitClipTImageColoured(image, &rect, x, y, foundation, 1);
						else
							BlitClipTImage(image, &rect, x, y, foundation, true, true);
						if (!gBuildingElements[gBuildingTemplateAttributes[type].buildingArtIndex][0]
							&& (building->flags & BFLAGS_ANIMATIONSTATEMASK) && (building->flags & BFLAGS_HASANIMATION)
							&& (us4)building->health >= (us4)gBuildingTemplateAttributes[type].hitPoints / 2
							&& !(building->flags & BFLAGS_BUILDUPMASK)) {
							foundation = gBuildingAnimationImages[gBuildingTemplateAttributes[type].buildingAnimation]
								[building->animationFrame / gBuildingTemplateAttributes[gBuildingTemplateAttributes[type].buildingAnimation].animationSpeed];
							if (foundation)
								BlitClipTImage(image, &rect, building->x / kPositionOnePixel - foundation->xOffset - gViewportX,
									gTabHeight + building->y / kPositionOnePixel - foundation->yOffset - gViewportY, foundation, true, true);
						}
					}
				}
			}
			buildingObject = buildingObject->next;
		}
	}
}

#define kDisplayHeightPassThreshold (20 * kPositionOnePixel)
#define kDeliveryPayloadHeightOffset (10 * kPositionOnePixel)

// 0x00428070
void BlitBullets(TImage *image)
{
	RECT clip = {0, gTabHeight, gViewportWidth, gTabHeight + gViewportHeight};
	for (u4 side = 0; side < gSidesToProcess; side++) {
		for (TObject *bulletObject = GetSide(side)->bulletHead; bulletObject; bulletObject = bulletObject->next) {
			TBullet *bullet = &bulletObject->bullet;
			if (bullet->launchDelay) continue;
			s4 bulletType = bullet->type;
			TImage *frame = gBulletElements[(s1)gBulletTemplateAttributes[bulletType].projectileArtIndex][bullet->animationFrame];
			s4 x = bullet->x / kPositionOnePixel - frame->xOffset - gViewportX;
			s4 y = bullet->y / kPositionOnePixel - frame->yOffset + gTabHeight - gViewportY;
			s4 height = bullet->height / kPositionOnePixel;
			if (bulletType >= gBulletTypeNum)
				DebugFatal("BlitBullets", "bulletType >= gBulletTypeNum");
			if (bullet->flags & BULLETFLAGS_CAPTURELENS)
				SetLensImage(x, y - height, frame, image);
			if (bullet->flags & BULLETFLAGS_DRAWSHADOW)
				BlitClipTImageShadowMasked(image, &clip, x, y, frame);
			if (bullet->flags & BULLETFLAGS_DRAWBRIGHTENED)
				BlitClipTImageAdditiveBlend(image, gPixelFormat, &clip, x, y - height, frame);
			else
				BlitClipTImage(image, &clip, x, y - height, frame, true, true);
		}
	}
}

// 0x00428220
void BlitOverlayExplosions(TImage *image)
{
	RECT clip = {0, gTabHeight, gViewportWidth, gTabHeight + gViewportHeight};
	u4 frameCount = gExplosionArtFrameCounts[gTemplateGroupIDs.overlayExplosionBank];
	for (u4 i = 0; i < kMaxOverlayExplosions; i++) {
		if (gOverlayExplosions[i].frame < frameCount) {
			TImage *frame = gExplosionElements[gTemplateGroupIDs.overlayExplosionBank][gOverlayExplosions[i].frame];
			BlitClipTImageShadeToBlackWrapper(image, gPixelFormat, &clip, gOverlayExplosions[i].x - frame->xOffset - gViewportX,
				gOverlayExplosions[i].y - frame->yOffset + gTabHeight - gViewportY, frame);
			if (++gOverlayExplosions[i].frameTicks > 2) {
				gOverlayExplosions[i].frameTicks = 0;
				gOverlayExplosions[i].frame++;
			}
		}
	}
}

// 0x004282F0
void BlitExplosionsByHeight(TImage *image, bf highPass)
{
	RECT clip = {0, gTabHeight, gViewportWidth, gTabHeight + gViewportHeight};
	for (u1 sideIndex = 0; sideIndex < gSidesToProcess; sideIndex++) {
		TSide *side = GetSide(sideIndex);
		u1 sideBank = gSideColourIDs[sideIndex];
		if (gBitsPerPixel == eImageBitDepthIndexed8) gWorkingPalette = gSidePaletteBanks[sideBank];
		for (TObject *explosionObject = side->explosionHead; explosionObject; explosionObject = explosionObject->next) {
			TExplosion *explosion = &explosionObject->explosion;
			if (!((highPass && explosion->height >= kDisplayHeightPassThreshold) || (!highPass && explosion->height < kDisplayHeightPassThreshold)))
				continue;
			s4 explosionType = explosion->type;
			s4 explosionAni = explosion->animationFrame;
			if (explosionType > gExplosionTypeNum)
				DebugFatal("Blitexplosions", "explosionType > gExplosionTypeNum (%d)", explosionType);
			if (explosionAni > 40)
				DebugFatal("Blitexplosions", "explosionAni > kMaxExplosionAnimations");
			TImage *frame = gExplosionElements[explosionType][explosionAni];
			s4 x = explosion->x / kPositionOnePixel - frame->xOffset - gViewportX;
			s4 y = explosion->y / kPositionOnePixel - explosion->height / kPositionOnePixel - frame->yOffset + gTabHeight - gViewportY;
			if (explosion->flags & EXPLOSIONFLAGS_USESIDEPALETTE) SetSideColours(frame, sideBank);
			u4 flags = explosion->flags;
			if (flags & (EXPLOSIONFLAGS_DELAYDRAWING | EXPLOSIONFLAGS_PATTERNHIDDEN)) continue;
			if (flags & EXPLOSIONFLAGS_DRAWBLACK)
				BlitClipTImageShadeToBlackWrapper(image, gPixelFormat, &clip, x, y, frame);
			else if (flags & EXPLOSIONFLAGS_DRAWWHITE)
				BlitClipTImageShadeToWhite(image, gPixelFormat, &clip, x, y, frame);
			else if (flags & EXPLOSIONFLAGS_DRAWDARKENED)
				BlitClipTImageAverageBlend(image, gPixelFormat, &clip, x, y, frame);
			else if (flags & EXPLOSIONFLAGS_DRAWREDORWHITE)
				BlitClipTImageShadeToRedOrWhite(image, gPixelFormat, &clip, x, y, frame);
			else if (flags & EXPLOSIONFLAGS_DRAWGREENORWHITE)
				BlitClipTImageShadeToGreenOrWhite(image, gPixelFormat, &clip, x, y, frame);
			else if (flags & EXPLOSIONFLAGS_DRAWBRIGHTENED)
				BlitClipTImageAdditiveBlend(image, gPixelFormat, &clip, x, y, frame);
			else
				BlitClipTImage(image, &clip, x, y, frame, true, true);
		}
	}
}

#define kPlacementFootprintSideCells 4
#define kPlacementNeighborRadiusCells 2
#define kPlacementNeighborEndOffsetCells (kPlacementNeighborRadiusCells + 1)
#define kSaboteurChargeBarShift 5
#define kSaboteurChargeBarSteps 5

// 0x004285C0
bf HandleBuildingPlacement(u1 side, u4 skirtMask, u4 unusedOccupancyMask, TImage *image)
{
	bf allValid = true;
	u1 ownership;
	bf outside;
	bf nearOwned;
	u4 bit;
	s4 cellY;
	s4 column;
	s4 cellX;
	s4 screenY;
	s4 screenX;
	s4 worldX;
	u1 dy;
	u1 dx;
	s4 x;
	s4 y;
	s4 probeY;
	s4 probeX;
	s4 firstX;
	s4 firstY;
	s4 lastX;
	s4 lastY;
	u4 flags;
	s4 count;
	bf owned;
	TImage *marker;
	bit = 1;
	nearOwned = false;
	RECT clip = {0, gTabHeight, gViewportWidth, gTabHeight + gViewportHeight};
	s4 mouseY = gMousePos.y;
	if (mouseY < gTabHeight) return false;
	worldX = gViewportX + gMousePos.x;
	cellX = worldX / kMapTilePixels;
	cellY = (u4)(mouseY - gTabHeight + gViewportY) / kMapTilePixels;
	screenX = gMousePos.x - worldX % kMapTilePixels;
	screenY = mouseY - (u4)(mouseY - gTabHeight + gViewportY) % kMapTilePixels - gTabHeight;
	if (gViewportY <= kMapTilePixels && kMapTilePixels - gViewportY > screenY) screenY = kMapTilePixels - gViewportY;
	if (cellY <= 1) cellY = 1;
	outside = false;
	ownership = 0;
	for (dy = 0; dy < kPlacementFootprintSideCells; dy++) {
		for (dx = 0; dx < kPlacementFootprintSideCells; dx++) {
			y = cellY + dy;
			if (skirtMask & bit) {
				x = cellX + dx;
				if (x < gGameMap.width && y < gGameMap.height) {
					firstY = max(cellY + dy - kPlacementNeighborRadiusCells, 0);
					firstX = max(cellX + dx - kPlacementNeighborRadiusCells, 0);
					lastY = min(y + kPlacementNeighborEndOffsetCells, gGameMap.height);
					lastX = min(x + kPlacementNeighborEndOffsetCells, gGameMap.width);
					for (probeY = firstY; probeY < lastY; probeY++)
						for (probeX = firstX; probeX < lastX; probeX++)
							GetCellOwnershipStatus(probeX, probeY, side, &ownership);
				} else {
					outside = true;
				}
			}
			bit *= 2;
		}
	}
	if (ownership && !outside) nearOwned = true;
	bit = 1;
	for (dy = 0; dy < kPlacementFootprintSideCells; dy++) {
		column = 0;
		for (count = kPlacementFootprintSideCells; count; count--) {
			if (skirtMask & bit) {
				if (cellX + column < gGameMap.width && cellY + dy < gGameMap.height) {
					flags = gGameMap.map[gCellRows[cellY + dy] + cellX + column].flags;
					owned = (ownership & CELLOWNERSHIPFLAGS_BUILDING) || (ownership & CELLOWNERSHIPFLAGS_CONCRETE);
					if (!(flags & CFLAGS_PLACEMENTBLOCKEDMASK) && (flags & CFLAGS_BUILDABLE) && nearOwned && cellY + dy >= 1 && owned) {
						marker = flags & CFLAGS_CONCRETE ? gBuildingPlacementConcreteImage : gBuildingPlacementClearImage;
					} else {
						marker = gBuildingPlacementBlockedImage;
						allValid = false;
					}
				} else {
					marker = gBuildingPlacementBlockedImage;
					allValid = false;
				}
				BlitClipTImage(image, &clip, screenX + column * kMapTilePixels, gTabHeight + screenY + dy * kMapTilePixels, marker, true, true);
			}
			bit *= 2;
			column++;
		}
	}
	return allValid;
}

// 0x004288D0
bf HandleConcretePlacement(u4 mask, u4 newConcreteMask, TImage *image, bf anyValid)
{
	bf allValid;
	u1 ownership;
	bf outside;
	bf someValid;
	u4 bit;
	s4 cellY;
	s4 cellX;
	bf nearOwned;
	s4 screenY;
	s4 screenX;
	s4 worldX;
	u1 dy;
	u1 dx;
	s4 x;
	s4 y;
	s4 probeY;
	s4 probeX;
	s4 firstX;
	s4 firstY;
	s4 lastX, lastY;
	u4 flags;
	s4 row;
	allValid = true;
	someValid = false;
	bit = 1;
	nearOwned = false;
	RECT clip = {0, gTabHeight, gViewportWidth, gTabHeight + gViewportHeight};
	s4 mouseY = gMousePos.y;
	if (mouseY < gTabHeight) return false;
	worldX = gViewportX + gMousePos.x;
	cellX = worldX / kMapTilePixels;
	cellY = (u4)(mouseY - gTabHeight + gViewportY) / kMapTilePixels;
	screenX = gMousePos.x - worldX % kMapTilePixels;
	screenY = mouseY - (u4)(mouseY - gTabHeight + gViewportY) % kMapTilePixels - gTabHeight;
	if (gViewportY <= kMapTilePixels && kMapTilePixels - gViewportY > screenY) screenY = kMapTilePixels - gViewportY;
	if (cellY <= 1) cellY = 1;
	outside = false;
	ownership = 0;
	for (dy = 0; dy < kPlacementFootprintSideCells; dy++) {
		for (dx = 0; dx < kPlacementFootprintSideCells; dx++) {
			y = cellY + dy;
			if (mask & bit) {
				x = cellX + dx;
				if (x < gGameMap.width && y < gGameMap.height) {
					firstY = max(cellY + dy - kPlacementNeighborRadiusCells, 0);
					firstX = max(cellX + dx - kPlacementNeighborRadiusCells, 0);
					lastY = min(y + kPlacementNeighborEndOffsetCells, gGameMap.height);
					lastX = min(x + kPlacementNeighborEndOffsetCells, gGameMap.width);
					for (probeY = firstY; probeY < lastY; probeY++)
						for (probeX = firstX; probeX < lastX; probeX++)
							GetCellOwnershipStatus(probeX, probeY, gSideId, &ownership);
				} else {
					outside = true;
				}
			}
			bit *= 2;
		}
	}
	if (ownership && !outside) nearOwned = true;
	bit = 1;
	for (dy = 0; dy < kPlacementFootprintSideCells; dy++) {
		for (dx = 0; dx < kPlacementFootprintSideCells; dx++) {
			if (mask & bit) {
				if (cellX + dx < gGameMap.width && cellY + dy < gGameMap.height) {
					row = gCellRows[cellY + dy];
					flags = gGameMap.map[row + cellX + dx].flags;
					if (!(flags & CFLAGS_PLACEMENTBLOCKEDMASK) && (!anyValid || !(flags & CFLAGS_CONCRETE)) && (flags & CFLAGS_BUILDABLE) && nearOwned &&
						cellY + dy >= 1) {
						if (!(flags & CFLAGS_CONCRETE) && (newConcreteMask & bit))
							BlitClipTImage(image, &clip, screenX + dx * kMapTilePixels, gTabHeight + screenY + dy * kMapTilePixels, gBuildingPlacementClearImage, true, true);
						else
							BlitClipTImage(image, &clip, screenX + dx * kMapTilePixels, gTabHeight + screenY + dy * kMapTilePixels, gBuildingPlacementConcreteImage, true, true);
						someValid = true;
					} else {
						BlitClipTImage(image, &clip, screenX + dx * kMapTilePixels, gTabHeight + screenY + dy * kMapTilePixels, gBuildingPlacementBlockedImage, true, true);
						allValid = false;
					}
				} else {
					allValid = false;
				}
			}
			bit *= 2;
		}
	}
	if (anyValid)
		return someValid;
	return allValid;
}

// 0x00428C30
void GetCellOwnershipStatus(s4 x, s4 y, u1 side, u1 *flags)
{
	if (x >= 0 && x < gGameMap.width && y >= 1 && y < gGameMap.height) {
		u4 tileFlags = gGameMap.map[x + gCellRows[y]].flags;
		if ((tileFlags & CFLAGS_HASBUILDING) && (tileFlags & kMapCellSideMask) == side) *flags |= CELLOWNERSHIPFLAGS_BUILDING;
		if ((tileFlags & CFLAGS_CONCRETE) && ((tileFlags >> kMapCellConcreteSideShift) & kMapCellSideMask) == side) *flags |= CELLOWNERSHIPFLAGS_CONCRETE;
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void BlitBuildingPlacement(TImage *image)
{
	s4 type = GetSide(gSideId)->fBuildingBuildJob.itemType;
	if (type < 0) {
		gTacticalData.sidebarActionMode = eSidebarActionNone;
	} else if (gBuildingTemplateAttributes[type].behavior == eBuildingBehaviorConcrete) {
		gTacticalData.placementValid = HandleConcretePlacement(gBuildingTemplateAttributes[type].occupancyMask,
			gBuildingTemplateAttributes[type].occupancyMask, image, true);
	} else {
		gTacticalData.placementValid = HandleBuildingPlacement(gSideId, gBuildingTemplateAttributes[type].skirtMask,
			gBuildingTemplateAttributes[type].occupancyMask, image);
	}
}

// 0x00428CA0
void BlitGame(TImage *image)
{
	if (gTacticalData.sidebarActionMode == eSidebarActionPlaceBuilding) {
		BlitBuildingPlacement(image);
	}
	BlitInfantryOnVehicleTiles(image);
	BlitBuildingFoundation(image);
	BlitParticles(image);
	BlitSortedObjects(image);
	BlitBullets(image);
	BlitOverlayExplosions(image);
#if DUNE_PATCH <= 102
	if (gShroudEnabled) BlitShroud(image);
#else
	BlitShroud(image);
#endif
	RECT clip = {0, 0, gViewportWidth, gViewportHeight};
#if DUNE_PATCH > 102
	if (!gLocalDrawOffered || !gRemoteDrawOffered) {
#endif
		if (gLose) {
			BlitClipTImage(image, &clip, (gViewportWidth - gDisplayLoseImage->width) / 2,
				(gViewportHeight - gDisplayLoseImage->height) / 2 + gTabHeight, gDisplayLoseImage, true, true);
			return;
		}
		if (gWin) {
			BlitClipTImage(image, &clip, (gViewportWidth - gDisplayWinImage->width) / 2,
				(gViewportHeight - gDisplayWinImage->height) / 2 + gTabHeight, gDisplayWinImage, true, true);
		}
#if DUNE_PATCH > 102
	}
#endif
}

#define kBuildingRepairDrawTickMask 0x20

// NO_OUT_OF_LINE_COUNTERPART
static inline TImage *GetStealthImage(TObject *object)
{
	return gTemplateStealthImages[(gGameTicks + object->index) & 15];
}

// 0x00428E30
void BlitSortedObjects(TImage *image)
{
	u4 count = 0;
	TDisplaySprite *head = 0;
	TImage *base;
	u1 barSize;
	TImage *barrel;
	TImage *outline;
	u1 healthBarSize;
	s4 x;
	s4 y;
	RECT clip = {0, gTabHeight, gViewportWidth, gTabHeight + gViewportHeight};
	for (u1 crate = 0; crate < ARRAY_SIZE(gCrates); crate++) {
		if (gCrates[crate].active == true)
			BlitClipTImage(image, &clip, kMapTilePixels * gCrates[crate].x - gViewportX,
				gTabHeight + kMapTilePixels * gCrates[crate].y - gViewportY, gTemplateCrateImages[gCrates[crate].imageIndex], true, true);
	}
	for (u1 sideId = 0; sideId < gSidesToProcess; sideId++) {
		TSide *side = GetSide(sideId);
		TBuilding *building;
		for (TObject *buildingObject = side->buildingHead; buildingObject; buildingObject = buildingObject->next) {
			building = &buildingObject->building;
			TImage *animation = 0;
			if (!(building->flags & BFLAGS_SKIPSORTEDDRAW)) {
				s4 type = building->type;
				s4 animationFlags = 0;
				if (type >= gBuildingTypeNum) DebugFatal("BlitVehicles", "Error with vehicle data");
				bf damaged;
				if ((us4)building->health < (us4)(gBuildingTemplateAttributes[type].hitPoints >> 1)) damaged = true;
				else damaged = false;
				u1 frame = building->artFrame;
				u1 behavior = gBuildingTemplateAttributes[type].behavior;
				if (behavior == eBuildingBehaviorWall || behavior == eBuildingBehaviorTurret) frame = building->wallImage;
				if (behavior == eBuildingBehaviorConcrete) DebugFatal("Display.cpp", "Building type is concrete");
				s4 art = gBuildingTemplateAttributes[type].buildingArtIndex;
				if (gBuildingTemplateAttributes[type].behavior == eBuildingBehaviorSilo) {
					if (side->spiceCapacity) {
						u4 filled = (u4)(4500 * (u4)side->spiceReal) / side->spiceCapacity / 1500;
						s4 last = gBuildingArtDirectionCounts[art] - 1;
						if ((us4)filled < last) frame = (u1)filled;
						else frame = (u1)last;
					} else {
						frame = 0;
					}
				}
				base = gBuildingElements[art][frame];
				barSize = gBuildingTemplateAttributes[type].healthBarSize;
				x = building->x / kPositionOnePixel - gViewportX;
				y = gTabHeight + building->y / kPositionOnePixel - gViewportY;
				if (gBuildingTemplateAttributes[type].barrelArtIndex != -1)
					barrel = gBuildingElements[gBuildingTemplateAttributes[type].barrelArtIndex][gBuildingTemplateAttributes[type].directionFrames[building->barrelFacing]];
				else
					barrel = 0;
				u4 buildup = building->flags & BFLAGS_BUILDUPMASK;
				if (buildup) {
					s4 buildupFrame = building->buildupFrame / 3;
					animation = gBuildingBuildupImages[gBuildingTemplateAttributes[type].buildupArt][buildupFrame];
					if (!base || buildupFrame < gBuildingTemplateAttributes[type].buildupFramesToShow) {
						base = animation;
						animation = 0;
						barrel = 0;
					}
				}
				if ((building->flags & BFLAGS_ANIMATIONSTATEMASK) && (building->flags & BFLAGS_HASANIMATION) && !damaged && !buildup) {
					animation = gBuildingAnimationImages[gBuildingTemplateAttributes[type].buildingAnimation][
						building->animationFrame / gBuildingTemplateAttributes[gBuildingTemplateAttributes[type].buildingAnimation].animationSpeed];
					if (gBuildingTemplateAttributes[type].flags & BTFLAGS_ANIMATIONBRIGHTENED) animationFlags = SPRITEDRAWFLAGS_ANIMATIONBRIGHTENED;
				}
				AddToDisplayList(x, y, animationFlags, base, barrel, animation, &count, &head, &clip,
					sideId, building->selected, barSize, building->health, gBuildingTemplateAttributes[type].hitPoints, eDisplayBuildingSprite, building);
			}
		}
		TUnit *unit;
		for (TObject *unitObject = side->unitHead; unitObject; unitObject = unitObject->next) {
			unit = &unitObject->unit;
			if (!(unit->flags & UFLAGS_INFANTRYONVEHICLETILE)) {
				u1 frame = unit->animationFrame;
				s4 type = unit->type;
				if (type >= gUnitTypeNum) DebugFatal("BlitVehicles", "Error with vehicle data");
				if (!(unit->flags & UFLAGS_SKIPSORTEDDRAWMASK)) {
					u1 rotation = gUnitTemplateAttributes[type].directionFrames[unit->facing];
					if (rotation >= kMaxUnitRotations) DebugFatal("BlitVehicles", "Error with vehicle data");
					if (unit->infantryAnimation >= 9) rotation = unit->infantryAnimation - 9;
					s4 art = gUnitTemplateAttributes[type].unitArtIndex;
					if (art > 90) DebugFatal("Display.cpp", "BaseImage is out of range");
					if (frame > kMaxAnimations) DebugFatal("Display.cpp", "Animation frame out of range");
					if (rotation > kMaxUnitRotations) DebugFatal("Display.cpp", "Rotation frame out of range");
					if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorHarvester && unit->animationFrame) {
						base = gExplosionElements[gTemplateGroupIDs.harvesterExplosion][unit->animationFrame];
						if (!base) DebugFatal("Display.cpp", "BaseImage is NULL for harvester explosion, frame %d", unit->animationFrame);
					} else {
						base = gUnitElements[art][frame][rotation];
						if (!base) DebugFatal("Display.cpp", "BaseImage is NULL for %s", gUnitResourceNames[unit->type]);
					}
					barSize = gUnitTemplateAttributes[type].healthBarSize;
					s4 x = unit->x / kPositionOnePixel - gViewportX;
					s4 y = gTabHeight + unit->y / kPositionOnePixel - unit->height / kPositionOnePixel - gViewportY;
					if (gUnitTemplateAttributes[type].barrelArtIndex != -1) {
						u1 barrelRotation = gUnitTemplateAttributes[type].directionFrames[unit->barrelFacing];
						if (barrelRotation >= kMaxUnitRotations) DebugFatal("BlitVehicles", "Error with vehicle data");
						barrel = gUnitElements[gUnitTemplateAttributes[type].barrelArtIndex][0][barrelRotation];
					} else {
						barrel = 0;
					}
					AddToDisplayList(x, y, 0, base, barrel, 0, &count, &head, &clip,
						sideId, unit->selectedGroup, barSize, unit->health, gUnitTemplateAttributes[type].hitPoints, eDisplayUnitSprite, unit);
				}
			}
		}
	}
	gCurrentDisplayList = head;
	for (TDisplaySprite *sprite = head; sprite; sprite = sprite->next) {
		u1 paletteIndex = gSideColourIDs[sprite->side];
		if (gBitsPerPixel == eImageBitDepthIndexed8) gWorkingPalette = gSidePaletteBanks[paletteIndex];
		bf damaged = false;
		if (sprite->spriteKind == eDisplayBuildingSprite) {
			if (sprite->object->building.type >= 100) DebugFatal("DISPLAY.CPP", "Building type out of range %d / %d", sprite->object->building.type, 100);
			if ((us4)sprite->object->building.health < (us4)(gBuildingTemplateAttributes[sprite->object->building.type].hitPoints >> 1)) damaged = true;
			else damaged = false;
		}
		base = sprite->baseImage;
		if (base) {
			if (sprite->spriteKind == eDisplayBuildingSprite && damaged && !(sprite->object->building.flags & BFLAGS_BUILDUPMASK)) {
				base = gBuildingAlternateElements[gBuildingTemplateAttributes[sprite->object->building.type].buildingArtIndex][sprite->object->building.wallImage];
				if (!base) base = sprite->baseImage;
			}
			SetSideColours(base, paletteIndex);
			if (sprite->spriteKind == eDisplayBuildingSprite) {
				s4 x = sprite->x - base->xOffset;
				y = sprite->y - base->yOffset;
				if (sprite->barrelImage) {
					x += gBuildingTemplateAttributes[sprite->object->building.type].entryOrBarrelOffsetX;
					y += gBuildingTemplateAttributes[sprite->object->building.type].entryOrBarrelOffsetY;
				}
				if (sprite->object->building.colourFlashCountdown & COLOURFLASHFLAGS_COLOURED) BlitClipTImageColoured(image, &clip, x, y, base, 1);
				else BlitClipTImage(image, &clip, x, y, base, true, true);
			} else if (sprite->spriteKind == eDisplayUnitSprite) {
				if (sprite->object->unit.colourFlashCountdown & COLOURFLASHFLAGS_COLOURED) {
					BlitClipTImageColoured(image, &clip, sprite->x - base->xOffset, sprite->y - base->yOffset, base, 1);
				} else {
					u4 stealth = sprite->object->unit.flags & UFLAGS_STEALTH;
					if (!stealth && !sprite->object->unit.concealmentCountdown) {
						BlitClipTImage(image, &clip, sprite->x - base->xOffset, sprite->y - base->yOffset, base, true, true);
					} else {
						if (sprite->side == gSideId) {
							BlitClipTImageShadeToBlackMasked(image, gPixelFormat, &clip, sprite->x - base->xOffset, sprite->y - base->yOffset, base,
								GetStealthImage(sprite->object));
						} else {
							u1 fade = sprite->object->unit.concealmentCountdown;
							if (fade) {
								if (stealth)
									BlitClipTImageShadeToBlackMaskedOffset(image, gPixelFormat, &clip, sprite->x - base->xOffset, sprite->y - base->yOffset, base,
										GetStealthImage(sprite->object), 11 - (fade >> 1));
								else
									BlitClipTImageShadeToBlackMaskedOffset(image, gPixelFormat, &clip, sprite->x - base->xOffset, sprite->y - base->yOffset, base,
										GetStealthImage(sprite->object), fade >> 1);
							}
						}
						if (sprite->object->unit.concealmentCountdown) {
							if (sprite->object->unit.flags & UFLAGS_STEALTH)
								BlitClipTImageMaskedWithShadow(image, gPixelFormat, &clip, sprite->x - base->xOffset, sprite->y - base->yOffset, base,
									gTemplateUnstealthImages[11 - (sprite->object->unit.concealmentCountdown >> 1)]);
							else
								BlitClipTImageMaskedWithShadow(image, gPixelFormat, &clip, sprite->x - base->xOffset, sprite->y - base->yOffset, base,
									gTemplateUnstealthImages[sprite->object->unit.concealmentCountdown >> 1]);
						}
					}
				}
			} else {
				BlitClipTImage(image, &clip, sprite->x - base->xOffset, sprite->y - base->yOffset, base, true, true);
			}
			barrel = sprite->barrelImage;
			if (barrel) {
				SetSideColours(barrel, paletteIndex);
				if (sprite->spriteKind == eDisplayBuildingSprite) {
					s4 x = gBuildingTemplateAttributes[sprite->object->building.type].entryOrBarrelOffsetX - barrel->xOffset + sprite->x;
					y = gBuildingTemplateAttributes[sprite->object->building.type].entryOrBarrelOffsetY + sprite->y - barrel->yOffset;
					if (sprite->object->building.colourFlashCountdown & COLOURFLASHFLAGS_COLOURED) BlitClipTImageColoured(image, &clip, x, y, barrel, 1);
					else BlitClipTImage(image, &clip, x, y, barrel, true, true);
				} else if (sprite->spriteKind == eDisplayUnitSprite) {
					s4 x = sprite->x - barrel->xOffset;
					s4 spriteY = sprite->y;
					y = spriteY - barrel->yOffset;
					if (sprite->object->unit.firingAge < 1) {
						u4 facing = sprite->object->unit.barrelFacing;
						x -= gSinValues[facing][64] / kPositionOnePixel;
						y += gCosValues[facing][64] / kPositionOnePixel;
					}
					if (sprite->object->unit.colourFlashCountdown & COLOURFLASHFLAGS_COLOURED) {
						BlitClipTImageColoured(image, &clip, x, y, barrel, 1);
					} else {
						u4 stealth = sprite->object->unit.flags & UFLAGS_STEALTH;
						if (!stealth && !sprite->object->unit.concealmentCountdown) {
							BlitClipTImage(image, &clip, x, y, barrel, true, true);
						} else {
							if (sprite->side == gSideId) {
								BlitClipTImageShadeToBlackMasked(image, gPixelFormat, &clip, x, y, barrel,
									GetStealthImage(sprite->object));
							} else {
								/// #BUG Places the barrel by the offsets of the base image.
								u1 fade = sprite->object->unit.concealmentCountdown;
								if (fade) {
									if (stealth)
										BlitClipTImageShadeToBlackMaskedOffset(image, gPixelFormat, &clip, sprite->x - base->xOffset, spriteY - base->yOffset, barrel,
											GetStealthImage(sprite->object), 11 - (fade >> 1));
									else
										BlitClipTImageShadeToBlackMaskedOffset(image, gPixelFormat, &clip, sprite->x - base->xOffset, spriteY - base->yOffset, barrel,
											GetStealthImage(sprite->object), fade >> 1);
								}
							}
							if (sprite->object->unit.concealmentCountdown) {
								if (sprite->object->unit.flags & UFLAGS_STEALTH)
									BlitClipTImageMaskedWithShadow(image, gPixelFormat, &clip, sprite->x - barrel->xOffset, sprite->y - barrel->yOffset, barrel,
										gTemplateUnstealthImages[11 - (sprite->object->unit.concealmentCountdown >> 1)]);
								else
									BlitClipTImageMaskedWithShadow(image, gPixelFormat, &clip, sprite->x - barrel->xOffset, sprite->y - barrel->yOffset, barrel,
										gTemplateUnstealthImages[sprite->object->unit.concealmentCountdown >> 1]);
							}
						}
					}
				} else {
					BlitClipTImage(image, &clip, sprite->x - barrel->xOffset, sprite->y - barrel->yOffset, barrel, true, true);
				}
			}
			TImage *animation = sprite->animationImage;
			if (animation) {
				SetSideColours(animation, paletteIndex);
				if (sprite->spriteKind == eDisplayBuildingSprite) {
					if (sprite->object->building.colourFlashCountdown & COLOURFLASHFLAGS_COLOURED)
						BlitClipTImageColoured(image, &clip, sprite->x - animation->xOffset, sprite->y - animation->yOffset, animation, 1);
					else if (sprite->animationFlags & SPRITEDRAWFLAGS_ANIMATIONBRIGHTENED)
						BlitClipTImageAdditiveBlend(image, gPixelFormat, &clip, sprite->x - animation->xOffset, sprite->y - animation->yOffset, animation);
					else
						BlitClipTImage(image, &clip, sprite->x - animation->xOffset, sprite->y - animation->yOffset, animation, true, true);
				} else if (sprite->spriteKind == eDisplayUnitSprite) {
					s4 x = sprite->x - animation->xOffset;
					y = sprite->y - animation->yOffset;
					/// #BUG The coloured and ordinary paths draw the barrel image instead of the animation.
					if (sprite->object->unit.colourFlashCountdown & COLOURFLASHFLAGS_COLOURED) {
						BlitClipTImageColoured(image, &clip, x, y, barrel, 1);
					} else if (sprite->object->unit.flags & UFLAGS_STEALTH) {
						if (sprite->side == gSideId) BlitClipTImageShadeToBlackMasked(image, gPixelFormat, &clip, x, y, animation,
							GetStealthImage(sprite->object));
					} else {
						BlitClipTImage(image, &clip, x, y, barrel, true, true);
					}
				} else {
					BlitClipTImage(image, &clip, sprite->x - animation->xOffset, sprite->y - animation->yOffset, animation, true, true);
				}
			}
		}
		if (sprite->spriteKind == eDisplayBuildingSprite && (sprite->object->building.flags & BFLAGS_REPAIRENABLED) &&
			((gGameTicks + sprite->object->index) & kBuildingRepairDrawTickMask)) {
			if (!base) {
				outline = gBuildingDataImages[gBuildingTemplateAttributes[sprite->object->building.type].buildingArtIndex];
				BlitClipTImage(image, &clip, outline->width / 2 - outline->xOffset - gSpannerImage->width / 2 + sprite->x,
					sprite->y + outline->height / 2 - outline->yOffset - gSpannerImage->height / 2, gSpannerImage, true, true);
			} else {
				BlitClipTImage(image, &clip, base->width / 2 - base->xOffset - gSpannerImage->width / 2 + sprite->x,
					sprite->y + base->height / 2 - base->yOffset - gSpannerImage->height / 2, gSpannerImage, true, true);
			}
		}
		if (sprite->selection) {
			s4 yOffset;
			if (!base) yOffset = gBuildingDataImages[gBuildingTemplateAttributes[sprite->object->building.type].buildingArtIndex]->yOffset;
			else yOffset = base->yOffset;
			healthBarSize = sprite->healthBarSize;
			if (sprite->spriteKind == eDisplayBuildingSprite) {
				y = sprite->y - yOffset;
				x = sprite->x;
				if (gBuildingTemplateAttributes[sprite->object->building.type].behavior == eBuildingBehaviorSilo) y -= 6;
				if (gBuildingTemplateAttributes[sprite->object->building.type].barrelArtIndex != -1) y -= 12;
			} else {
				x = sprite->x - gTemplateBarImages[healthBarSize]->width / 2;
				y = sprite->y - 5 * gHealthBarHeights[healthBarSize] / 8;
				if (gUnitTemplateAttributes[sprite->object->unit.type].isInfantry) y -= 8;
			}
			BlitClipTImage(image, &clip, x, y, gTemplateBarImages[healthBarSize], true, true);
			BlitClipTImage(image, &clip, x, y + 4, gSelectionTopLeftImage, true, true);
			BlitClipTImage(image, &clip, x - gSelectionTopRightImage->width + gTemplateBarImages[healthBarSize]->width, y + 4, gSelectionTopRightImage, true, true);
			BlitClipTImage(image, &clip, x, y - gSelectionTopRightImage->height + gHealthBarHeights[healthBarSize] + 4, gSelectionBottomLeftImage, true, true);
			BlitClipTImage(image, &clip, x - gSelectionTopRightImage->width + gTemplateBarImages[healthBarSize]->width,
				y - gSelectionTopRightImage->height + gHealthBarHeights[healthBarSize] + 4, gSelectionBottomRightImage, true, true);
			u1 healthWidth = (gTemplateBarImages[healthBarSize]->width - 3) * sprite->health / sprite->maxHealth;
			if (sprite->spriteKind == eDisplayBuildingSprite) {
				/// #BUG Counts down here and again below, so a selected building flashes half as long.
				if (sprite->object->building.colourFlashCountdown) sprite->object->building.colourFlashCountdown--;
				if (sprite->side == gSideId) {
					if (sprite->object->building.flags & BFLAGS_PRIMARY) BlitClipTImage(image, &clip, x + 2,
						y - gSelectionTopRightImage->height + gHealthBarHeights[healthBarSize] - 4, gTemplateNumberImages[1], true, true);
					s4 buildingType = sprite->object->building.type;
					TSide *side = GetSide(sprite->side);
					u1 blobs, filled;
					if (gBuildingTemplateAttributes[buildingType].behavior == eBuildingBehaviorRefinery) {
						blobs = 16;
						u4 amount = (side->spiceReal << 4) / side->spiceCapacity;
						if ((us4)amount > 15) filled = 15;
						else filled = amount;
					} else if (gBuildingTemplateAttributes[buildingType].behavior == eBuildingBehaviorSilo) {
						blobs = 8;
						u4 amount = (side->spiceReal << 3) / side->spiceCapacity;
						if ((us4)amount > 7) filled = 7;
						else filled = amount;
					} else {
						blobs = 0;
						filled = 0;
					}
					if (blobs) {
						s4 blobX = x - 1;
						us4 segment;
						for (segment = 0; (u4)segment < filled; segment++) {
							blobX += 3;
							BlitClipTImage(image, &clip, blobX, y + gHealthBarHeights[healthBarSize] - 1, gTemplateBlobImages[1], true, true);
						}
						for (segment = filled; segment < blobs - 1; segment++) {
							blobX += 3;
							BlitClipTImage(image, &clip, blobX, y + gHealthBarHeights[healthBarSize] - 1, gTemplateBlobImages[0], true, true);
						}
					}
					if (sprite->side == gSideId && GetSide(sprite->side)->buildingUpgradeLevels[gBuildingTemplateAttributes[sprite->object->building.type].logicalGroup])
						BlitClipTImage(image, &clip, x + 2, y + 6, gTemplateMiscIconImages[0], true, true);
				}
			}
			s2 color;
			if (gBitsPerPixel == eImageBitDepthRGB16) {
				if (sprite->health < sprite->maxHealth / 3) color = gColorDarkRed16;
				else if (sprite->health < sprite->maxHealth / 2) color = gColorYellow16;
				else color = gColorDarkGreen16;
			} else {
				if (sprite->health < sprite->maxHealth / 3) color = gColorDarkRed8;
				else if (sprite->health < sprite->maxHealth / 2) color = gColorYellow8;
				else color = gColorDarkGreen8;
			}
			s4 endX = healthWidth + x + 1;
			DrawLineClipTImage(image, &clip, x + 1, y + 1, endX, y + 1, color);
			DrawLineClipTImage(image, &clip, x + 1, y + 2, endX, y + 2, color);
			if (sprite->side == gSideId && sprite->spriteKind == eDisplayUnitSprite) {
				u1 numberOffset = 6;
				if (gUnitTemplateAttributes[sprite->object->unit.type].behavior == eUnitBehaviorHarvester) {
					s4 blobX = x - 1;
					s4 segment;
					for (segment = 0; (u4)segment < sprite->object->unit.behaviorData; segment++) {
						blobX += 3;
						BlitClipTImage(image, &clip, blobX, y + gHealthBarHeights[healthBarSize] - 1, gTemplateBlobImages[1], true, true);
					}
					for (segment = sprite->object->unit.behaviorData; (u4)segment < 7; segment++) {
						blobX += 3;
						BlitClipTImage(image, &clip, blobX, y + gHealthBarHeights[healthBarSize] - 1, gTemplateBlobImages[0], true, true);
					}
					numberOffset = 10;
				} else if (gUnitTemplateAttributes[sprite->object->unit.type].behavior == eUnitBehaviorSaboteur) {
					s4 blobY = y + gHealthBarHeights[healthBarSize] + 1;
					us4 segment;
					for (segment = 0; segment < (sprite->object->unit.behaviorData >> kSaboteurChargeBarShift); segment++) {
						blobY -= 3;
						BlitClipTImage(image, &clip, x, blobY, gTemplateBlobImages[1], true, true);
					}
					for (segment = sprite->object->unit.behaviorData >> kSaboteurChargeBarShift; (u4)segment < kSaboteurChargeBarSteps; segment++) {
						blobY -= 3;
						BlitClipTImage(image, &clip, x, blobY, gTemplateBlobImages[0], true, true);
					}
					numberOffset = 10;
				}
				if (sprite->object->unit.aiGroup != kNoAIGroup && sprite->object->unit.aiGroup < 10)
					BlitClipTImage(image, &clip, x + 2, y - numberOffset + gHealthBarHeights[healthBarSize], gTemplateNumberImages[sprite->object->unit.aiGroup], true, true);
				if (sprite->object->unit.state == esAwaitingPickup) BlitClipTImage(image, &clip, x + 2, y + 6, gTemplateMiscIconImages[2], true, true);
			}
		}
		if (!gFullscreen && sprite->spriteKind == eDisplayUnitSprite) {
			healthBarSize = sprite->healthBarSize;
			s4 x = sprite->x - gTemplateBarImages[healthBarSize]->width / 2;
			s4 barHeight = gHealthBarHeights[healthBarSize];
			s4 y = sprite->y - barHeight * 5 / 8;
			if (sprite->object->unit.aiGroup != kNoAIGroup && sprite->object->unit.aiGroup < 10) BlitClipTImage(image, &clip, x + 2, y + barHeight - 6,
				gTemplateNumberImages[sprite->object->unit.aiGroup], true, true);
			if (sprite->object->unit.state == esGuarding) BlitClipTImage(image, &clip, x + 2, y + 2, gTemplateNumberImages[0], true, true);
			else if (sprite->object->unit.flags & UFLAGS_ATTACKOBJECTMODE) BlitClipTImage(image, &clip, x + 2, y + 2, gTemplateNumberImages[1], true, true);
		}
		if (sprite->spriteKind == eDisplayBuildingSprite && sprite->object->building.colourFlashCountdown) sprite->object->building.colourFlashCountdown--;
		if (sprite->spriteKind == eDisplayUnitSprite && sprite->object->unit.colourFlashCountdown) sprite->object->unit.colourFlashCountdown--;
	}
	BlitExplosionsByHeight(image, false);
	BlitAirborneAndTransportedUnits(image, false);
	BlitExplosionsByHeight(image, true);
	BlitAirborneAndTransportedUnits(image, true);
}

// 0x0042A5D0
void BlitAirborneAndTransportedUnits(TImage *image, bf highPass)
{
	u1 sideIndex;
	u1 type;
	u1 sideBank;
	TSide *side;
	RECT clip = {0, gTabHeight, gViewportWidth, gTabHeight + gViewportHeight};
	for (sideIndex = 0; sideIndex < gSidesToProcess; sideIndex++) {
		sideBank = gSideColourIDs[sideIndex];
		if (gBitsPerPixel == eImageBitDepthIndexed8)
			gWorkingPalette = gSidePaletteBanks[sideBank];
		side = GetSide(sideIndex);
		for (TObject *unitObject = side->unitHead; unitObject; unitObject = unitObject->next) {
			if ((unitObject->unit.flags & (UFLAGS_AIRBORNE | UFLAGS_TRANSPORTATTACHED)) && !(unitObject->unit.flags & UFLAGS_SKIPINFANTRYDRAW)) {
				type = unitObject->unit.type;
				if (!highPass) {
					TImage *frame = gUnitElements[(u1)gUnitTemplateAttributes[type].unitArtIndex][unitObject->unit.animationFrame]
						[gUnitTemplateAttributes[unitObject->unit.type].directionFrames[unitObject->unit.facing]];
					SetSideColours(frame, sideBank);
					s4 unitHeight = (u1)(unitObject->unit.height / kPositionOnePixel);
					s4 x = unitObject->unit.x / kPositionOnePixel - frame->xOffset - gViewportX;
					s4 y = unitObject->unit.y / kPositionOnePixel - frame->yOffset + gTabHeight - gViewportY;
					if (!(unitObject->unit.flags & UFLAGS_AIRBORNE) || (unitObject->unit.flags & UFLAGS_DEATHHANDMISSILE))
						BlitClipTImage(image, &clip, x, y - unitHeight, frame, true, true);
					else
						BlitClipTImageShadowMasked(image, &clip, x, y, frame);
					if (unitObject->unit.flags & UFLAGS_SINGLEUNITDELIVERY) {
						type = side->deliveries[unitObject->unit.blockFromAge].unitTypes[0];
						TImage *overlay = gUnitElements[(u1)gUnitTemplateAttributes[type].unitArtIndex][unitObject->unit.animationFrame]
							[gUnitTemplateAttributes[type].directionFrames[unitObject->unit.facing]];
						BlitClipTImage(image, &clip, unitObject->unit.x / kPositionOnePixel - overlay->xOffset - gViewportX,
							unitObject->unit.y / kPositionOnePixel - (u1)((unitObject->unit.height - kDeliveryPayloadHeightOffset) / kPositionOnePixel)
								- overlay->yOffset + gTabHeight - gViewportY, overlay, true, true);
					}
				}
			}
		}
	}
	for (sideIndex = 0; sideIndex < gSidesToProcess; sideIndex++) {
		sideBank = gSideColourIDs[sideIndex];
		if (gBitsPerPixel == eImageBitDepthIndexed8)
			gWorkingPalette = gSidePaletteBanks[sideBank];
		TUnit *unit;
		for (TObject *unitObject = GetSide(sideIndex)->unitHead; unitObject; unitObject = unitObject->next) {
			unit = &unitObject->unit;
			if ((unit->flags & UFLAGS_AIRBORNE) && !(unit->flags & UFLAGS_SKIPINFANTRYDRAW)) {
				type = unit->type;
				if (highPass && unit->height >= kDisplayHeightPassThreshold || !highPass && unit->height < kDisplayHeightPassThreshold) {
					u1 direction = gUnitTemplateAttributes[unit->type].directionFrames[unit->facing];
					TImage *frame = gUnitElements[(u1)gUnitTemplateAttributes[type].unitArtIndex][unit->animationFrame][direction];
					SetSideColours(frame, sideBank);
					s4 x = unit->x / kPositionOnePixel - frame->xOffset - gViewportX;
					s4 y = unit->y / kPositionOnePixel - frame->yOffset + gTabHeight - gViewportY;
					BlitClipTImage(image, &clip, x, y - (u1)(unit->height / kPositionOnePixel), frame, true, true);
					if (unit->aiGroup != kNoAIGroup && unit->aiGroup < 10)
						BlitClipTImage(image, &clip, x + 2, y, gTemplateNumberImages[unit->aiGroup], true, true);
				}
			}
		}
	}
}

// 0x0042AA90
bf AddToDisplayList(s4 x, s4 y, s4 animationFlags, TImage *baseImage, TImage *barrelImage, TImage *animationImage,
	u4 *count, TDisplaySprite **head, RECT *clip, u1 side, bf selection,
	u1 healthBarSize, s4 health, s4 maxHealth, u1 spriteKind, void *object)
{
	if (x - kDisplaySpriteCullRadius >= clip->right || x + kDisplaySpriteCullRadius <= clip->left || y - kDisplaySpriteCullRadius >= clip->bottom || y + kDisplaySpriteCullRadius <= clip->top)
		return false;

	s4 sortY = y;
	if (((TObject *)object)->recordKind == eObjectKindBuilding) {
		TBuilding *building = &((TObject *)object)->building;
		if (gBuildingTemplateAttributes[building->type].flags & BTFLAGS_HASSKIRT) sortY = y - kMapTilePixels;
	}

	TDisplaySprite *following = *head;
	TDisplaySprite *previous = 0;
	TDisplaySprite *current;
	for (current = *head; current && current->sortY < sortY; current = current->next)
		previous = current;
	if (current == following) {
		*head = &gDisplayList[*count];
	} else if (!current) {
		if (!previous) DebugFatal("AddToDisplayList", "Old ptr is NULL");
		previous->next = &gDisplayList[*count];
		following = 0;
	} else {
		following = previous->next;
		previous->next = &gDisplayList[*count];
	}
	if (*count >= kDisplayListLimit) DebugFatal("SortSprites", "Sort list too large");
	gDisplayList[*count].x = x;
	gDisplayList[*count].y = y;
	gDisplayList[*count].sortY = sortY;
	gDisplayList[*count].baseImage = baseImage;
	gDisplayList[*count].barrelImage = barrelImage;
	gDisplayList[*count].animationImage = animationImage;
	gDisplayList[*count].spriteKind = spriteKind;
	gDisplayList[*count].next = following;
	gDisplayList[*count].side = side;
	gDisplayList[*count].selection = selection;
	gDisplayList[*count].healthBarSize = healthBarSize;
	gDisplayList[*count].health = health;
	gDisplayList[*count].maxHealth = maxHealth;
	gDisplayList[*count].object = (TObject *)object;
	gDisplayList[*count].animationFlags = animationFlags;
	(*count)++;
	return true;
}

// 0x0042ACE0
void InitLensData(s4 diameter)
{
	TDisplayLensPoint *point = gLensData;
	for (us4 y = 0; y < diameter; y++) {
		for (us4 x = 0; x < diameter; x++) {
			u4 half = (u4)diameter >> 1;
			s4 dy = y - half;
			double radius = half;
			s4 dx = x - half;
			s4 distanceSquared = dx * dx + dy * dy;
			if (sqrt(distanceSquared) <= radius) {
				point->x = half - (s4)(dx * kLensCoordinateScale);
				point->y = half - (s4)(dy * kLensCoordinateScale);
			} else {
				point->x = x; point->y = y;
			}
			point++;
		}
	}
}

// 0x0042ADA0
void SetLensImage(s4 x, s4 y, TImage *lensImage, TImage *source)
{
	if (!lensImage) DebugFatal("SetLensImage", "Invalid lensImage");
	if (lensImage->width > kLensImageMaxDimension || lensImage->height > kLensImageMaxDimension)
		DebugFatal("SetLensImage", "Invalid lensImage");
	if (x < 0 || y < 0) return;
	/// #BUG Using width for both axes can skip rows or run past the bottom of a non-square image.
	if (x + lensImage->width > source->width) return;
	if (y + lensImage->width > source->height) return;
	TDisplayLensPoint *point;
	if (lensImage->bitDepth == eImageBitDepthRGB16 && source->bitDepth == eImageBitDepthRGB16) {
		u2 *out = (u2 *)lensImage->buffer;
		u2 *origin = (u2 *)source->buffer + (y * source->width + x);
		point = gLensData;
		for (s4 row = 0; row < lensImage->width; row++) {
			for (s4 col = 0; col < lensImage->width; col++) {
				*out++ = origin[point->y * source->width + point->x];
				point++;
			}
		}
	} else if (lensImage->bitDepth == eImageBitDepthIndexed8 && source->bitDepth == eImageBitDepthIndexed8) {
		u1 *out = lensImage->buffer;
		u1 *origin = y * source->width + source->buffer + x;
		point = gLensData;
		for (s4 row = 0; row < lensImage->width; row++) {
			for (s4 col = 0; col < lensImage->width; col++) {
				*out++ = origin[point->y * source->width + point->x];
				point++;
			}
		}
	} else {
		DebugFatal("SetLensImage", "invalid operation");
	}
}

// 0x0042AF00
void BlitInfantryOnVehicleTiles(TImage *image)
{
	RECT clip = {0, gTabHeight, gViewportWidth, gTabHeight + gViewportHeight};
	for (u1 sideId = 0; sideId < gSidesToProcess; sideId++) {
		TSide *side = GetSide(sideId);
		u1 paletteIndex = gSideColourIDs[sideId];
		if (gBitsPerPixel == eImageBitDepthIndexed8) gWorkingPalette = gSidePaletteBanks[paletteIndex];
		for (TObject *unitObject = side->unitHead; unitObject; unitObject = unitObject->next) {
			TUnit *unit = &unitObject->unit;
			u4 frame = unit->animationFrame;
			u4 type = unit->type;
			if ((unit->flags & UFLAGS_INFANTRYONVEHICLETILE) && gUnitTemplateAttributes[type].isInfantry && !(unit->flags & UFLAGS_SKIPINFANTRYDRAW)) {
				u4 direction = gUnitTemplateAttributes[type].directionFrames[unit->facing];
				if (unit->infantryAnimation >= 9) direction = unit->infantryAnimation - 9;
				TImage *sprite = gUnitElements[gUnitTemplateAttributes[type].unitArtIndex][frame][direction];
				s4 x = unit->x / kPositionOnePixel - gViewportX;
				s4 y = gTabHeight + unit->y / kPositionOnePixel - unit->height / kPositionOnePixel - gViewportY;
				SetSideColours(sprite, paletteIndex);
				if (unit->colourFlashCountdown & COLOURFLASHFLAGS_COLOURED) {
					BlitClipTImageColoured(image, &clip, x - sprite->xOffset, y - sprite->yOffset, sprite, 1);
				} else if (!(unit->flags & UFLAGS_STEALTH) && !unit->concealmentCountdown) {
					BlitClipTImage(image, &clip, x - sprite->xOffset, y - sprite->yOffset, sprite, true, true);
				} else {
					if (sideId == gSideId)
						BlitClipTImageShadeToBlackMasked(image, gPixelFormat, &clip, x - sprite->xOffset, y - sprite->yOffset, sprite, GetStealthImage(unitObject));
					/// #BUG Fades the opposite way to BlitSortedObjects: the two mask indices are swapped.
					if (unit->concealmentCountdown) {
						if (unit->flags & UFLAGS_STEALTH) {
							BlitClipTImageMaskedWithShadow(image, gPixelFormat, &clip, x - sprite->xOffset, y - sprite->yOffset, sprite,
								gTemplateUnstealthImages[unit->concealmentCountdown >> 1]);
						} else {
							BlitClipTImageMaskedWithShadow(image, gPixelFormat, &clip, x - sprite->xOffset, y - sprite->yOffset, sprite,
								gTemplateUnstealthImages[11 - (unit->concealmentCountdown >> 1)]);
						}
					}
				}
				if (unit->selectedGroup) {
					u4 barSize = gUnitTemplateAttributes[unit->type].healthBarSize;
					x -= gTemplateBarImages[barSize]->width / 2;
					y -= 5 * gHealthBarHeights[barSize] / 8;
					if (gUnitTemplateAttributes[unit->type].isInfantry) y -= 8;
					BlitClipTImage(image, &clip, x, y, gTemplateBarImages[barSize], true, true);
					BlitClipTImage(image, &clip, x, y + 4, gSelectionTopLeftImage, true, true);
					BlitClipTImage(image, &clip, x - gSelectionTopRightImage->width + gTemplateBarImages[barSize]->width, y + 4, gSelectionTopRightImage, true, true);
					BlitClipTImage(image, &clip, x, y - gSelectionTopRightImage->height + gHealthBarHeights[barSize] + 4, gSelectionBottomLeftImage, true, true);
					BlitClipTImage(image, &clip, x - gSelectionTopRightImage->width + gTemplateBarImages[barSize]->width,
						y - gSelectionTopRightImage->height + gHealthBarHeights[barSize] + 4, gSelectionBottomRightImage, true, true);
					u4 strength = gUnitTemplateAttributes[unit->type].hitPoints;
					s4 healthWidth = (u1)(((gTemplateBarImages[barSize]->width - 3) * unit->health) / strength);
					s2 color;
					if (gBitsPerPixel == eImageBitDepthRGB16) {
						if ((us4)unit->health < (us4)(strength / 3)) color = gColorDarkRed16;
						else if ((us4)unit->health < (us4)(strength / 2)) color = gColorYellow16;
						else color = gColorDarkGreen16;
					} else {
						if ((us4)unit->health < (us4)(strength / 3)) color = gColorDarkRed8;
						else if ((us4)unit->health < (us4)(strength / 2)) color = gColorYellow8;
						else color = gColorDarkGreen8;
					}
					s4 endX = healthWidth + x + 1;
					DrawLineClipTImage(image, &clip, x + 1, y + 1, endX, y + 1, color);
					DrawLineClipTImage(image, &clip, x + 1, y + 2, endX, y + 2, color);
					if (sideId == gSideId) {
						u1 numberOffset = 6;
						if (gUnitTemplateAttributes[unit->type].behavior == eUnitBehaviorSaboteur) {
							s4 blobY = y + gHealthBarHeights[barSize] + 1;
							us4 count;
							for (count = 0; count < (unit->behaviorData >> kSaboteurChargeBarShift); count++) {
								blobY -= 3;
								BlitClipTImage(image, &clip, x, blobY, gTemplateBlobImages[1], true, true);
							}
							for (count = unit->behaviorData >> kSaboteurChargeBarShift; (u4)count < kSaboteurChargeBarSteps; count++) {
								blobY -= 3;
								BlitClipTImage(image, &clip, x, blobY, gTemplateBlobImages[0], true, true);
							}
							numberOffset = 10;
						}
						if (unit->aiGroup != kNoAIGroup && unit->aiGroup < 10)
							BlitClipTImage(image, &clip, x + 2, y - numberOffset + gHealthBarHeights[barSize],
								gTemplateNumberImages[unit->aiGroup], true, true);
						if (unit->state == esAwaitingPickup)
							BlitClipTImage(image, &clip, x + 2, y + 6, gTemplateMiscIconImages[2], true, true);
					}
				}
			}
		}
	}
}

// 0x00510E08 Never referenced.
u4 gDisplayUnknown00510E08 = 0;
// 0x00510E10
POINT gDebugPathPoints[kMaxPathPoints + 1] = {0};
// 0x00512D58
TDisplaySprite *gCurrentDisplayList = NULL;
// 0x00512D5C
u4 gDebugPathPointCount = 0;
// 0x00512D60
u4 gDebugPathObstacleStartCount = 0;
// 0x00512D64
u4 gDebugPathObstacleEndCount = 0;
// 0x00512D68
s4 gCursorFrame = 0;
// 0x00512D6C
s4 gMouseCursorTick = 0;
// 0x00512D70
s4 gUIIconFlashTick = 0;
// 0x00512D74
s4 gUpgradeIconFlashTick = 0;
