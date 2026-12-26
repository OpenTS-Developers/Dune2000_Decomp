/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_GRAPHLIB_H
#define DUNE_GRAPHLIB_H

#include "always.h"

struct TImage;

#define kFontCount 8
#define kFontGlyphCount 256
#define kFontPaletteCount 16
#define kFontPaletteEntryCount 16
#define kNoFontPaletteHandle (-1)
#define kFontNativeColorFromRGB (-1)
#define kFontASCIIEnd 128
LAYOUT_CHECK(GraphRectLayoutCheck, sizeof(RECT) == 16 && offsetof(RECT, left) == 0 && offsetof(RECT, top) == 4
	&& offsetof(RECT, right) == 8 && offsetof(RECT, bottom) == 12
	&& sizeof(((RECT *)0)->left) == 4 && sizeof(((RECT *)0)->top) == 4
	&& sizeof(((RECT *)0)->right) == 4 && sizeof(((RECT *)0)->bottom) == 4);

struct TGraphFontRecord {
	bf used;
	u1 spaceWidth;
	u1 firstCharacter;
	u1 letterSpacing;
	u1 height;
	TImage *glyphs[kFontGlyphCount];
};
LAYOUT_CHECK(GraphFontLayoutCheck, sizeof(TGraphFontRecord) == 0x408 && offsetof(TGraphFontRecord, used) == 0
	&& offsetof(TGraphFontRecord, spaceWidth) == 1 && offsetof(TGraphFontRecord, firstCharacter) == 2
	&& offsetof(TGraphFontRecord, letterSpacing) == 3 && offsetof(TGraphFontRecord, height) == 4
	&& sizeof(((TGraphFontRecord *)0)->height) == 1 && offsetof(TGraphFontRecord, glyphs) == 8
	&& sizeof(((TGraphFontRecord *)0)->glyphs) == 0x400);

extern TGraphFontRecord gFont[kFontCount];
extern u1 gFontCharRemap[256];
extern u2 *gFontPalettes[16];
extern ch gFontPaletteInUse[kFontPaletteCount];
extern bf gDoAdjustPalette;

void GL_DrawRect(TImage *image, RECT *rect, RGBQUAD rgb24);
void GL_InitFontPalettes();
void GL_DrawFilledRect(TImage *image, RECT *rect, RGBQUAD rgb24);
void BlitRectShadow(TImage *image, RECT *rect);
void GL_DrawHorizontalLine(TImage *image, s4 x, s4 y, s4 count, RGBQUAD rgb24);
void GL_DrawVerticalLine(TImage *image, s4 x, s4 y, s4 count, RGBQUAD rgb24);
void GL_DrawButtonWithText(TImage *image, RECT *rect, RGBQUAD fill, RGBQUAD highlight, RGBQUAD shadow, const ch *text, RGBQUAD textColor, ch fontIndex);
void GL_DrawButton(TImage *image, RECT *rect, RGBQUAD fill, RGBQUAD highlight, RGBQUAD shadow);
bf GL_ReadFont(const ch *name, u1 fontIndex, ch letterSpacing, u1 minimumWidth, ch firstCharacter, ch spaceWidth);
ch GL_DeinitFonts();
bf GL_FreeFont(ch fontIndex);
void GL_InitFonts();
void GL_DrawString(TImage *image, const ch *text, s4 x, s4 y, u1 fontIndex, RGBQUAD rgb24, s4 nativeColor);
void GL_DrawStringRightAligned(TImage *image, const ch *text, s4 x, s4 y, u1 fontIndex, RGBQUAD rgb24, s4 nativeColor);
void GL_DrawStringPal(TImage *image, const ch *text, s4 x, s4 y, u1 fontIndex, u1 paletteIndex);
void GL_DrawStringRGB(TImage *image, const ch *text, s4 x, s4 y, u1 fontIndex, RGBQUAD rgb24, u1 weight);
s4 GL_GetStringWidth(const ch *text, u1 fontIndex);
void GL_DrawStringCentered(TImage *image, const ch *text, s4 x, s4 y, u4 areaWidth, u1 fontIndex, RGBQUAD rgb24);
void GL_DrawStringCenteredPal(TImage *image, const ch *text, s4 x, s4 y, u4 areaWidth, u1 fontIndex, u1 paletteIndex);
void GL_DrawStringCenteredRGB(TImage *image, const ch *text, s4 x, s4 y, u4 areaWidth, u1 fontIndex, RGBQUAD rgb24, u1 weight);
void GL_CenterRect(TImage *image, RECT *rect);
ch GL_GetFontHeight(ch fontIndex);
ch GL_ReadFontPalette(const ch *name);
ch GL_FindFreeFontPaletteHandle();
void GL_DeinitFontPalettes();
ch *GL_GetFontPalette(ch paletteIndex);
void LoadFonts();
void LoadTGA(const ch *filename, void *buffer, s4 xOffset, s4 yOffset, s4 destWidth, s4 destHeight);
void GetTGAData(const ch *filename, s4 *width, s4 *height);
bf GetPaletteFromBMP(const ch *filename, u1 *palette);
s4 GetBMPPaletteColorCount(const BITMAPINFOHEADER *info);
void GetBMPData(const ch *filename, s4 *width, s4 *height, u1 *bitCount);
s4 LoadBMP(const ch *filename, void *buffer, s4 xOffset, s4 yOffset, s4 destWidth, s4 destHeight, s4 rowGap);

#endif
