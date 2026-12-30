/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "graphlib.h"
#include "file.h"
#include "memory.h"
#include "setup.h"
#include "winmain.h"
#include "image.h"

#include <limits.h>
#include <memory.h>
#include <stdlib.h>
#include <string.h>

struct TGraphTGAHeader {
	u1 idLength;
	u1 colorMapType;
	u1 imageType;
	u1 colorMapSpecification[5];
	u1 xOrigin[2];
	u1 yOrigin[2];
	u1 width[2];
	u1 height[2];
	u1 pixelDepth;
	u1 descriptor;
};
LAYOUT_CHECK(GraphTGAHeaderLayoutCheck, sizeof(TGraphTGAHeader) == 18 && offsetof(TGraphTGAHeader, idLength) == 0
	&& offsetof(TGraphTGAHeader, colorMapType) == 1 && offsetof(TGraphTGAHeader, imageType) == 2
	&& offsetof(TGraphTGAHeader, colorMapSpecification) == 3 && sizeof(((TGraphTGAHeader *)0)->colorMapSpecification) == 5
	&& offsetof(TGraphTGAHeader, xOrigin) == 8 && offsetof(TGraphTGAHeader, yOrigin) == 10
	&& offsetof(TGraphTGAHeader, width) == 12 && sizeof(((TGraphTGAHeader *)0)->width) == 2
	&& offsetof(TGraphTGAHeader, height) == 14 && sizeof(((TGraphTGAHeader *)0)->height) == 2
	&& offsetof(TGraphTGAHeader, pixelDepth) == 16 && offsetof(TGraphTGAHeader, descriptor) == 17);

// 0x00513A20
u1 gFontCharRemap[kFontGlyphCount] = {0};
// 0x00513B20
TGraphFontRecord gFont[kFontCount] = {0};
// 0x00515B60
u2 *gFontPalettes[kFontPaletteCount] = {0};
// 0x00515BA0
ch gFontPaletteInUse[kFontPaletteCount] = {0};
// 0x00515BB0
bf gDoAdjustPalette = false;

#define kBitmapSignature 0x4D42
#define kFontSpaceCharacter 32

// 0x0042D140
void GL_DrawRect(TImage *image, RECT *rect, RGBQUAD rgb24)
{
	GL_DrawVerticalLine(image, rect->left, rect->top, rect->bottom - rect->top, rgb24);
	GL_DrawHorizontalLine(image, rect->left, rect->bottom - 1, rect->right - rect->left, rgb24);
	GL_DrawVerticalLine(image, rect->right - 1, rect->top, rect->bottom - rect->top, rgb24);
	GL_DrawHorizontalLine(image, rect->left, rect->top, rect->right - rect->left, rgb24);
}

// 0x0042D1C0
void GL_InitFontPalettes()
{
	memset(gFontPalettes, 0, sizeof(gFontPalettes));
	memset(gFontPaletteInUse, 0, sizeof(gFontPaletteInUse));
}

// NO_OUT_OF_LINE_COUNTERPART
static inline u1 GL_GetPaletteColour(RGBQUAD rgb24)
{
	return RGB24ToPal(rgb24.rgbRed >> kImageRGB8ToPaletteShift, rgb24.rgbGreen >> kImageRGB8ToPaletteShift, rgb24.rgbBlue >> kImageRGB8ToPaletteShift, gImagePalette, false, false, true);
}

// 0x0042D1F0
void GL_DrawFilledRect(TImage *image, RECT *rect, RGBQUAD rgb24)
{
	if (gBitsPerPixel == eImageBitDepthIndexed8) {
		u1 color = GL_GetPaletteColour(rgb24);
		u1 *row = image->buffer + image->width * rect->top + rect->left;
		s4 width = rect->right - rect->left;
		for (s4 y = 0; y < rect->bottom - rect->top; y++) {
			memset(row, color, width);
			row += image->width;
		}
	} else if (gBitsPerPixel == eImageBitDepthRGB16) {
		u2 color16 = RGB24ToRGB16(gPixelFormat, rgb24);
		u2 *pixel = (u2 *)image->buffer + image->width * rect->top + rect->left;
		s4 width = rect->right - rect->left;
		for (s4 y = 0; y < rect->bottom - rect->top; y++) {
			for (s4 x = 0; x < width; x++) {
				*pixel++ = color16;
			}
			pixel += image->width - width;
		}
	}
}

// 0x0042D360
void BlitRectShadow(TImage *image, RECT *rect)
{
	if (gBitsPerPixel == eImageBitDepthIndexed8) {
		u1 *pixel = image->buffer + image->width * rect->top + rect->left;
		s4 width = rect->right - rect->left;
		for (s4 y = 0; y < rect->bottom - rect->top; y++) {
			for (s4 x = 0; x < width; x++) {
				*pixel = gRemapToBlackTables[kImageShadowBlackRemapOffset + *pixel];
				pixel++;
			}
			pixel += image->width - width;
		}
	} else if (gBitsPerPixel == eImageBitDepthRGB16) {
		u2 *pixel = (u2 *)image->buffer + image->width * rect->top + rect->left;
		s4 width = rect->right - rect->left;
		for (s4 y = 0; y < rect->bottom - rect->top; y++) {
			for (s4 x = 0; x < width; x++) {
				*pixel = (*pixel >> kImageHalfBrightnessShift) & ((u2)gPixelBlendMask >> kImageHalfBrightnessShift);
				pixel++;
			}
			pixel += image->width - width;
		}
	}
}

// 0x0042D450
void GL_DrawHorizontalLine(TImage *image, s4 x, s4 y, s4 count, RGBQUAD rgb24)
{
	if (gBitsPerPixel == eImageBitDepthIndexed8) {
		u1 color = GL_GetPaletteColour(rgb24);
		u1 *row = image->buffer + y * image->width + x;
		memset(row, color, count);
	} else if (gBitsPerPixel == eImageBitDepthRGB16) {
		u2 color16 = RGB24ToRGB16(gPixelFormat, rgb24);
		u2 *pixel = (u2 *)image->buffer + (y * image->width + x);
		for (s4 i = 0; i < count; i++) {
			*pixel++ = color16;
		}
	}
}

// 0x0042D520
void GL_DrawVerticalLine(TImage *image, s4 x, s4 y, s4 count, RGBQUAD rgb24)
{
	if (gBitsPerPixel == eImageBitDepthIndexed8) {
		u1 color = GL_GetPaletteColour(rgb24);
		u1 *pixel = image->buffer + y * image->width + x;
		while (count > 0) {
			*pixel = color;
			pixel += image->width;
			count--;
		}
	} else if (gBitsPerPixel == eImageBitDepthRGB16) {
		u2 color16 = RGB24ToRGB16(gPixelFormat, rgb24);
		u2 *pixel16 = (u2 *)image->buffer + (y * image->width + x);
		while (count > 0) {
			*pixel16 = color16;
			count--;
			pixel16 += image->width;
		}
	}
}

// 0x0042D5D0
void GL_DrawButtonWithText(TImage *image, RECT *rect, RGBQUAD fill, RGBQUAD highlight,
	RGBQUAD shadow, const ch *text, RGBQUAD textColor, ch fontIndex)
{
	GL_DrawButton(image, rect, fill, highlight, shadow);
	s4 xOffset = rect->right - rect->left - GL_GetStringWidth(text, fontIndex);
	s4 yOffset = rect->bottom - rect->top - gFont[(u1)fontIndex].glyphs[0]->height;
	GL_DrawString(image, text, rect->left + xOffset / 2, rect->top + yOffset / 2, fontIndex, textColor, kFontNativeColorFromRGB);
}

// 0x0042D660
void GL_DrawButton(TImage *image, RECT *rect, RGBQUAD fill, RGBQUAD highlight, RGBQUAD shadow)
{
	GL_DrawFilledRect(image, rect, fill);
	GL_DrawVerticalLine(image, rect->left, rect->top, rect->bottom - rect->top, highlight);
	GL_DrawHorizontalLine(image, rect->left, rect->bottom - 1, rect->right - rect->left, shadow);
	GL_DrawVerticalLine(image, rect->right - 1, rect->top, rect->bottom - rect->top, shadow);
	GL_DrawHorizontalLine(image, rect->left, rect->top, rect->right - rect->left, highlight);
}

// 0x0042D6F0
bf GL_ReadFont(const ch *name, u1 fontIndex, ch letterSpacing,
	u1 minimumWidth, ch firstCharacter, ch spaceWidth)
{
	s4 width;
	s4 height;
	s4 sheetHeight;
	s4 sheetWidth;
	ch filename[200];

	if (!gReadBinaries) {
		wsprintfA(filename, "%s.bmp", name);
		s4 column = 0;
		GetBMPData(filename, &sheetWidth, &sheetHeight, 0);
		RECT rect;
		rect.bottom = sheetHeight;
		gFont[fontIndex].height = (u1)sheetHeight;
		rect.top = 0;
		TImage *sheet;
		u1 *pixels = (sheet = CreateSurfaceWithBMP(filename, eImageBitDepthIndexed8, gPixelFormat, 0, 0, sheetWidth, sheetHeight, false, false, true))->buffer;
		for (s4 glyph = 0; glyph < kFontGlyphCount; glyph++) {
			bf occupied = false;
			while (!occupied && column < sheet->width) {
				for (s4 row = 0; row < sheetHeight; row++) {
					if (pixels[row * sheet->width + column] != 0) {
						occupied = true;
					}
				}
				if (!occupied) {
					column++;
				}
			}
			u4 left = column;
			bf done = false;
			u4 right;
			while (!done) {
				occupied = false;
				for (s4 row = 0; row < sheetHeight; row++) {
					if (column < sheet->width) {
						if (pixels[row * sheet->width + column] != 0) {
							occupied = true;
						}
					}
				}
				column++;
				right = column;
				if (!occupied) {
					if (column - left >= minimumWidth) {
						done = true;
					}
				}
			}
			occupied = false;
			while (!occupied) {
				for (s4 row = 0; row < sheetHeight; row++) {
					if ((us4)right < sheet->width) {
						if (pixels[row * sheet->width + right] != 0) {
							occupied = true;
						}
					}
				}
				if (!occupied) {
					right--;
				}
			}
			right++;
			if (right > left) {
				gFont[fontIndex].glyphs[glyph] = CreateTImage(right - left, sheetHeight, eImageBitDepthIndexed8, "FONT");
			} else {
				gFont[fontIndex].glyphs[glyph] = NULL;
			}
			rect.left = left;
			rect.right = right;
			if (gFont[fontIndex].glyphs[glyph] != NULL) {
				BlitClipTImage(gFont[fontIndex].glyphs[glyph], 0, 0, sheet, &rect, false, 0);
			}
		}
		gFont[fontIndex].spaceWidth = spaceWidth;
		gFont[fontIndex].used = true;
		gFont[fontIndex].firstCharacter = firstCharacter;
		gFont[fontIndex].letterSpacing = letterSpacing;
		FreeTImage(sheet);
		if (!gWriteBinaries) {
			return true;
		}
		sprintf(filename, "%s.fnt", name);
		FILE *file = FileOpen(filename, "wb", NULL);
		if (file == NULL) {
			return true;
		}
		FileWrite(&gFont[fontIndex], 1, sizeof(TGraphFontRecord), file);
		for (s4 i = 0; i < kFontGlyphCount; i++) {
			if (gFont[fontIndex].glyphs[i] != 0) {
				width = gFont[fontIndex].glyphs[i]->width;
				height = gFont[fontIndex].glyphs[i]->height;
				FileWrite(&width, 1, sizeof(width), file);
				FileWrite(&height, 1, sizeof(height), file);
				FileWrite(gFont[fontIndex].glyphs[i]->buffer, 1, width * height, file);
			} else {
				width = 0;
				height = 0;
				FileWrite(&width, 1, sizeof(width), file);
				FileWrite(&height, 1, sizeof(height), file);
			}
		}
		FileClose(file);
	} else {
		sprintf(filename, "%s.fnt", name);
		FILE *file = FileOpen(filename, "rb", NULL);
		if (file == NULL) {
			FileFatal(filename, false);
			return true;
		}
		FileRead(&gFont[fontIndex], 1, sizeof(TGraphFontRecord), file);
		for (s4 i = 0; i < kFontGlyphCount; i++) {
			FileRead(&width, 1, sizeof(width), file);
			FileRead(&height, 1, sizeof(height), file);
			if (width == 0 && height == 0) {
				gFont[fontIndex].glyphs[i] = 0;
			} else {
				gFont[fontIndex].glyphs[i] = CreateTImage(width, height, eImageBitDepthIndexed8, 0);
				FileRead(gFont[fontIndex].glyphs[i]->buffer, 1, width * height, file);
			}
		}
		FileClose(file);
	}
	return true;
}

// 0x0042DB30
ch GL_DeinitFonts()
{
	ch freed = 0;
	for (u1 font = 0; font < kFontCount; font++) {
		if (GL_FreeFont((ch)font)) freed++;
	}
	return freed;
}

// 0x0042DB70
bf GL_FreeFont(ch fontIndex)
{
	u1 font = fontIndex;
	if (!gFont[font].used) return false;
	for (s4 glyph = 0; glyph < kFontGlyphCount; glyph++) {
		if (gFont[font].glyphs[glyph]) FreeTImage(gFont[font].glyphs[glyph]);
	}
	/// #BUG A later draw using this font can follow freed glyph pointers.
	gFont[font].used = false;
	return true;
}

// 0x0042DBD0
void GL_InitFonts()
{
	GL_InitFontPalettes();
	for (u1 font = 0; font < kFontCount; font++) {
		gFont[font].used = false;
		memset(gFont[font].glyphs, 0, sizeof(gFont[font].glyphs));
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline u1 GetFontCharacter(ch character)
{
	return gFontCharRemap[(u1)character];
}

// 0x0042DC00
void GL_DrawString(TImage *image, const ch *text, s4 x, s4 y, u1 fontIndex, RGBQUAD rgb24, s4 nativeColor)
{
	u1 color8;
	u2 color16;
	if (nativeColor != kFontNativeColorFromRGB) {
		if (gBitsPerPixel == eImageBitDepthIndexed8) {
			color8 = (u1)nativeColor;
			color16 = 0;
		} else {
			color16 = (u2)nativeColor;
			color8 = 0;
		}
	} else if (gBitsPerPixel == eImageBitDepthIndexed8) {
		color8 = GL_GetPaletteColour(rgb24);
		color16 = 0;
	} else {
		color16 = RGB24ToRGB16(gPixelFormat, rgb24);
		color8 = 0;
	}
	u1 first = gFont[fontIndex].firstCharacter;
	for (; *text; text++) {
		u1 character = GetFontCharacter(*text);
		if (character == kFontSpaceCharacter) {
			x += gFont[fontIndex].spaceWidth;
		} else {
			TImage *glyph = gFont[fontIndex].glyphs[character - first];
			BlitFontChar(image, x - glyph->xOffset, y - glyph->yOffset, glyph, color8, color16);
			x += gFont[fontIndex].letterSpacing + gFont[fontIndex].glyphs[character - first]->width;
		}
	}
}

// 0x0042DD50
void GL_DrawStringRightAligned(TImage *image, const ch *text, s4 x, s4 y, u1 fontIndex, RGBQUAD rgb24, s4 nativeColor)
{
	GL_DrawString(image, text, x - GL_GetStringWidth(text, fontIndex), y, fontIndex, rgb24, nativeColor);
}

// 0x0042DD90
void GL_DrawStringPal(TImage *image, const ch *text, s4 x, s4 y, u1 fontIndex, u1 paletteIndex)
{
	u1 first = gFont[fontIndex].firstCharacter;
	for (; *text; text++) {
		u1 character = GetFontCharacter(*text);
		if (character == kFontSpaceCharacter) x += gFont[fontIndex].spaceWidth;
		else {
			TImage *glyph = gFont[fontIndex].glyphs[character - first];
			BlitFontCharPal(image, x - glyph->xOffset, y - glyph->yOffset, glyph, gFontPalettes[paletteIndex]);
			x += gFont[fontIndex].letterSpacing + gFont[fontIndex].glyphs[character - first]->width;
		}
	}
}

// 0x0042DE70
void GL_DrawStringRGB(TImage *image, const ch *text, s4 x, s4 y, u1 fontIndex,
	RGBQUAD rgb24, u1 weight)
{
	u1 color8;
	u2 color16;
	if (gBitsPerPixel == eImageBitDepthIndexed8) {
		color8 = GL_GetPaletteColour(rgb24);
		color16 = 0;
	} else {
		color16 = RGB24ToRGB16(gPixelFormat, rgb24);
		color8 = 0;
	}
	u1 first = gFont[fontIndex].firstCharacter;
	for (; *text; text++) {
		u1 character = GetFontCharacter(*text);
		if (character == kFontSpaceCharacter) x += gFont[fontIndex].spaceWidth;
		else {
			TImage *glyph = gFont[fontIndex].glyphs[character - first];
			BlitFontCharRGB(image, x - glyph->xOffset, y - glyph->yOffset, glyph, color8, color16, weight);
			x += gFont[fontIndex].letterSpacing + gFont[fontIndex].glyphs[character - first]->width;
		}
	}
}

// 0x0042DFB0
s4 GL_GetStringWidth(const ch *text, u1 fontIndex)
{
	s4 width = 0;
	u1 first = gFont[fontIndex].firstCharacter;
	for (; *text; text++) {
		u1 character = GetFontCharacter(*text);
		if (character == kFontSpaceCharacter) {
			width += gFont[fontIndex].spaceWidth;
		} else {
			width += gFont[fontIndex].glyphs[character - first]->width
				+ gFont[fontIndex].letterSpacing;
		}
	}
	return width;
}

#include "error.h"
#include "display.h"

// 0x0042E050
void GL_DrawStringCentered(TImage *image, const ch *text, s4 x, s4 y, u4 areaWidth,
	u1 fontIndex, RGBQUAD rgb24)
{
	s4 offset = (areaWidth - GL_GetStringWidth(text, fontIndex)) >> 1;
	/// #BUG An overwide string wraps the unsigned difference. The offset stays positive and places the text far to the right.
	if (offset < 0) DebugFatal("GL_DrawStringCentered", "Can't place text");
	GL_DrawString(image, text, x + offset, y, fontIndex, rgb24, kFontNativeColorFromRGB);
}

// 0x0042E0B0
void GL_DrawStringCenteredPal(TImage *image, const ch *text, s4 x, s4 y, u4 areaWidth,
	u1 fontIndex, u1 paletteIndex)
{
	s4 offset = (areaWidth - GL_GetStringWidth(text, fontIndex)) >> 1;
	/// #BUG An overwide string wraps the unsigned difference. The offset stays positive and places the text far to the right.
	if (offset < 0) DebugFatal("GL_DrawStringCentered", "Can't place text");
	GL_DrawStringPal(image, text, x + offset, y, fontIndex, paletteIndex);
}

// 0x0042E110
void GL_DrawStringCenteredRGB(TImage *image, const ch *text, s4 x, s4 y, u4 areaWidth,
	u1 fontIndex, RGBQUAD rgb24, u1 weight)
{
	s4 offset = (areaWidth - GL_GetStringWidth(text, fontIndex)) >> 1;
	/// #BUG An overwide string wraps the unsigned difference. The offset stays positive and places the text far to the right.
	if (offset < 0) DebugFatal("GL_DrawStringCentered", "Can't place text");
	GL_DrawStringRGB(image, text, x + offset, y, fontIndex, rgb24, weight);
}

// 0x0042E170
void GL_CenterRect(TImage *image, RECT *rect)
{
	s4 width = rect->right - rect->left;
	rect->left = (image->width - width) / 2;
	rect->right = rect->left + width;
}

// 0x0042E1A0
ch GL_GetFontHeight(ch fontIndex)
{
	return (ch)gFont[(u1)fontIndex].height;
}

// 0x0042E1C0
ch GL_ReadFontPalette(const ch *name)
{
	ch filename[200];
	RGBQUAD colors[kImagePaletteEntryCount];

	ch handle = GL_FindFreeFontPaletteHandle();
	if (handle == kNoFontPaletteHandle) {
		DebugFatal("Graphlib.cpp", "No free font palette handles");
	}
	gFontPaletteInUse[handle] = 1;
	if (!gReadBinaries) {
		sprintf(filename, "%s.bmp", name);
		GetPaletteFromBMP(filename, (u1 *)colors);
		if (gWriteBinaries) {
			sprintf(filename, "%s.fpl", name);
			FILE *file = FileOpen(filename, "wb", NULL);
			if (file != NULL) {
				FileWrite(colors, 1, sizeof(colors), file);
				FileClose(file);
			}
		}
	} else {
		sprintf(filename, "%s.fpl", name);
		FILE *file = FileOpen(filename, "rb", NULL);
		if (file != NULL) {
			FileRead(colors, 1, sizeof(colors), file);
			FileClose(file);
		} else {
			FileFatal(filename, false);
		}
	}
	if (gBitsPerPixel == eImageBitDepthIndexed8) {
		u1 *palette8 = (u1 *)(gFontPalettes[handle] = (u2 *)MemoryAlloc(kFontPaletteEntryCount * sizeof(*palette8), 0));
		for (s4 count = 0; count < kFontPaletteEntryCount; count++) {
			*palette8++ = RGB24ToPal(colors[count].rgbRed >> kImageRGB8ToPaletteShift, colors[count].rgbGreen >> kImageRGB8ToPaletteShift, colors[count].rgbBlue >> kImageRGB8ToPaletteShift, gImagePalette, false, false, true);
		}
	} else {
		u2 *palette16 = gFontPalettes[handle] = (u2 *)MemoryAlloc(kFontPaletteEntryCount * sizeof(*palette16), 0);
		for (s4 count = 0; count < kFontPaletteEntryCount; count++) {
			*palette16++ = RGB24ToRGB16(gPixelFormat, colors[count]);
		}
	}
	return handle;
}

// 0x0042E3B0
ch GL_FindFreeFontPaletteHandle()
{
	ch handle = 0;
	/// #BUG A full table reads slot 16 before the bound check.
	while (gFontPaletteInUse[handle] == 1 && handle < kFontPaletteCount) handle++;
	return handle == kFontPaletteCount ? (ch)kNoFontPaletteHandle : handle;
}

// 0x0042E3E0
void GL_DeinitFontPalettes()
{
	for (u4 palette = 0; palette < kFontPaletteCount; palette++) {
		if (gFontPaletteInUse[palette] == 1) {
			gFontPaletteInUse[palette] = 0;
			MemoryFree(gFontPalettes[palette]);
		}
	}
}

// 0x0042E420
ch *GL_GetFontPalette(ch paletteIndex)
{
	u1 palette = paletteIndex;
	if (!gFontPaletteInUse[palette]) DebugFatal("Graphlib.cpp", "Trying to get address of invalid handle");
	return (ch *)gFontPalettes[palette];
}

// 0x0042E450
void LoadFonts()
{
	ch value[52];
	ch filename[80];
	ch line[52];
	if (!gReadBinaries) {
		sprintf(filename, "%s.map", "font");
		memset(gFontCharRemap, kFontSpaceCharacter, kFontSpaceCharacter);
		for (u4 character = kFontSpaceCharacter; character < kFontASCIIEnd; character++) gFontCharRemap[character] = (u1)character;
		memset(gFontCharRemap + kFontASCIIEnd, kFontSpaceCharacter, sizeof(gFontCharRemap) - kFontASCIIEnd);
		bf done = false;
		FILE *file = FileOpen(filename, "rt", NULL);
		if (file) {
			while (!done) {
				if (FileGetNextLine(file, line, 50)) {
					u4 offset = 0;
					ReadValueInLine(line, value, 50, &offset);
					if (strlen(value) != 1) DebugFatal("GRAPHLIB.CPP", "No character found (%s)", line);
					u1 character = (u1)value[0];
					/// #BUG If the mapping number is missing, atoi can reuse the character token.
					ReadValueInLine(line, value, 50, &offset);
					gFontCharRemap[character] = (u1)atoi(value);
				} else done = true;
			}
			FileClose(file);
		}
		if (gWriteBinaries) {
			sprintf(filename, "bin\\%s.bin", "font");
			file = FileOpen(filename, "wb", NULL);
			if (file) {
				FileWrite(gFontCharRemap, 1, sizeof(gFontCharRemap), file);
				FileClose(file);
			}
		}
	} else {
		sprintf(filename, "bin\\%s.bin", "font");
		FILE *file = FileOpen(filename, "rb", NULL);
		if (!file) {
			FileFatal(filename, false);
			return;
		}
		FileRead(gFontCharRemap, 1, sizeof(gFontCharRemap), file);
		FileClose(file);
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline s4 ReadTGAWord(const u1 *littleEndianBytes)
{
	return littleEndianBytes[0] + (littleEndianBytes[1] << CHAR_BIT);
}

// 0x0042E660
void LoadTGA(const ch *filename, void *buffer, s4 xOffset, s4 yOffset, s4 destWidth, s4 destHeight)
{
	TGraphTGAHeader header;
	u1 *row = (u1 *)buffer;
	FILE *file = FileOpen(filename, "rb", NULL);
	if (!file) DebugFatal("LoadTGA", "File %s Not Found\n", filename);
	FileRead(&header, 1, sizeof(header), file);
	s4 width = ReadTGAWord(header.width);
	s4 height = ReadTGAWord(header.height);
	if (header.pixelDepth == eImageBitDepthRGB16) {
		if (width == destWidth && height == destHeight) {
			FileRead(buffer, sizeof(u2), width * height, file);
			FileClose(file);
			return;
		}
		if (yOffset + destHeight < height) {
			FileSeek(file, (height - yOffset - destHeight) * width * sizeof(u2), SEEK_CUR);
		}
		for (u2 y = 0; y < destHeight; y++) {
			if (xOffset) FileSeek(file, xOffset * sizeof(u2), SEEK_CUR);
			if (FileRead(row, sizeof(u2), destWidth, file) != (u4)destWidth) {
				FileClose(file);
				DebugFatal("LoadTGA", "Can't read image");
			}
			row += destWidth * sizeof(u2);
			s4 rowSkipPixels = width - xOffset - destWidth;
			if (rowSkipPixels) FileSeek(file, rowSkipPixels * sizeof(u2), SEEK_CUR);
		}
	} else {
		DebugFatal("LoadTGA", "Pixel Depth %d not supported: file %s\n", header.pixelDepth, filename);
	}
	FileClose(file);
}

// 0x0042E810
void GetTGAData(const ch *filename, s4 *width, s4 *height)
{
	TGraphTGAHeader header;
	FILE *file = FileOpen(filename, "rb", NULL);
	if (!file) DebugFatal("LoadTGA", "File %s Not Found\n", filename);
	FileRead(&header, 1, sizeof(header), file);
	*width = ReadTGAWord(header.width);
	*height = ReadTGAWord(header.height);
	FileClose(file);
}

// 0x0042E8B0
bf GetPaletteFromBMP(const ch *filename, u1 *palette)
{
	BITMAPFILEHEADER header;
	BITMAPINFOHEADER info;
	FILE *file = FileOpen(filename, "rb", NULL);
	if (!file) {
		DebugFatal("GetPaletteFromBMP", "Can't open file");
		return false;
	}
	FileSeek(file, 0, SEEK_SET);
	if (FileRead(&header, 1, sizeof(header), file) != sizeof(header)) {
		FileClose(file);
		DebugFatal("GetPaletteFromBMP", "Can't read bif");
		return false;
	}
	if (header.bfType != kBitmapSignature) {
		FileClose(file);
		DebugFatal("GetPaletteFromBMP", "Not BM format");
		return false;
	}
	if (FileRead(&info, 1, sizeof(info), file) != sizeof(info)) {
		FileClose(file);
		DebugFatal("GetPaletteFromBMP", "Can't read bih");
		return false;
	}
	BITMAPINFO *bitmap = (BITMAPINFO *)MemoryAlloc(sizeof(BITMAPINFOHEADER) + kImagePaletteEntryCount * sizeof(RGBQUAD), filename);
	if (!bitmap) {
		FileClose(file);
		DebugFatal("GetPaletteFromBMP", "Can't allocate lpbinfo");
		return false;
	}
	memset(bitmap, 0, sizeof(BITMAPINFOHEADER) + kImagePaletteEntryCount * sizeof(RGBQUAD));
	memcpy(bitmap, &info, sizeof(info));
	u4 colorCount = GetBMPPaletteColorCount(&info);
	/// #BUG A BMP with more than 256 colours in biClrUsed can overrun the allocated colour table.
	if (FileRead(bitmap->bmiColors, 1, colorCount * sizeof(RGBQUAD), file) != colorCount * sizeof(RGBQUAD)) {
		FileClose(file);
		DebugFatal("GetPaletteFromBMP", "Can't read color table");
		return false;
	}
	for (u2 color = 0; color < colorCount; color++) {
		palette[color * sizeof(RGBQUAD) + 2] = bitmap->bmiColors[color].rgbRed;
		palette[color * sizeof(RGBQUAD) + 1] = bitmap->bmiColors[color].rgbGreen;
		palette[color * sizeof(RGBQUAD)] = bitmap->bmiColors[color].rgbBlue;
	}
	FileClose(file);
	MemoryFree(bitmap);
	return true;
}

// 0x0042EAA0
s4 GetBMPPaletteColorCount(const BITMAPINFOHEADER *info)
{
	s4 count;
	switch (info->biBitCount) {
	case eImageBitDepthIndexed1: count = 1 << eImageBitDepthIndexed1; break;
	case eImageBitDepthIndexed4: count = 1 << eImageBitDepthIndexed4; break;
	case eImageBitDepthIndexed8: count = 1 << eImageBitDepthIndexed8; break;
	default: count = 0; break;
	}
	if (info->biClrUsed) count = info->biClrUsed;
	return count;
}

// 0x0042EAE0
void GetBMPData(const ch *filename, s4 *width, s4 *height, u1 *bitCount)
{
	BITMAPFILEHEADER header;
	BITMAPINFOHEADER info;
	FILE *file = FileOpen(filename, "rb", NULL);
	if (!file) DebugFatal("GetBMPData", "File %s Not Found\n", filename);
	FileSeek(file, 0, SEEK_SET);
	if (FileRead(&header, 1, sizeof(header), file) != sizeof(header)) {
		FileClose(file);
		DebugFatal("GetBMPData", "Can't read bif %s", filename);
	}
	if (header.bfType != kBitmapSignature) {
		FileClose(file);
		DebugFatal("GetBMPData", "Not BM format %s", filename);
	}
	if (FileRead(&info, 1, sizeof(info), file) != sizeof(info)) {
		FileClose(file);
		DebugFatal("GetBMPData", "Can't read bih %s", filename);
	}
	*width = info.biWidth;
	*height = info.biHeight;
	if (bitCount) *bitCount = (u1)info.biBitCount;
	FileClose(file);
}

// 0x0042EBE0
s4 LoadBMP(const ch *filename, void *buffer, s4 xOffset, s4 yOffset, s4 destWidth, s4 destHeight, s4 rowGap)
{
	s4 seekResult;
	BITMAPFILEHEADER header;
	BITMAPINFOHEADER info;
	FILE *file = FileOpen(filename, "rb", NULL);
	if (!file) DebugFatal("LoadBMP", "File %s Not Found\n", filename);
	seekResult = FileSeek(file, 0, SEEK_SET);
	if (FileRead(&header, 1, sizeof(header), file) != sizeof(header)) {
		FileClose(file);
		DebugFatal("LoadBMP", "Can't read bif %s", filename);
		return 0;
	}
	if (header.bfType != kBitmapSignature) {
		FileClose(file);
		DebugFatal("LoadBMP", "Not BM format %s", filename);
		return 0;
	}
	if (FileRead(&info, 1, sizeof(info), file) != sizeof(info)) {
		FileClose(file);
		DebugFatal("LoadBMP", "Can't read bih %s", filename);
		return 0;
	}
	BITMAPINFO *bitmap = (BITMAPINFO *)MemoryAlloc(sizeof(BITMAPINFOHEADER) + kImagePaletteEntryCount * sizeof(RGBQUAD), filename);
	if (!bitmap) {
		FileClose(file);
		DebugFatal("LoadBMP", "Can't allocate lpbinfo %s", filename);
		return 0;
	}
	memset(bitmap, 0, sizeof(BITMAPINFOHEADER) + kImagePaletteEntryCount * sizeof(RGBQUAD));
	memcpy(bitmap, &info, sizeof(info));
	u4 colorCount = GetBMPPaletteColorCount(&info);
	/// #BUG A BMP with more than 256 colours in biClrUsed can overrun the allocated colour table.
	if (FileRead(bitmap->bmiColors, 1, colorCount * sizeof(RGBQUAD), file) != colorCount * sizeof(RGBQUAD)) {
		FileClose(file);
		DebugFatal("LoadBMP", "Can't read color table %s", filename);
		return 0;
	}
	u4 size = info.biWidth * info.biHeight * info.biBitCount / CHAR_BIT;
	FileSeek(file, seekResult + header.bfOffBits, SEEK_SET);
	s4 width = info.biWidth;
	s4 height = info.biHeight;
	u1 *pixels = (u1 *)buffer;
	if (width == destWidth && height == destHeight && !rowGap) {
		u4 read = FileRead(buffer, 1, size, file);
		if (read != size) {
			FileClose(file);
			DebugFatal("LoadBMP", "Could only read %d bytes of %d %s", read, size, filename);
			return 0;
		}
	} else {
		u1 *row = pixels;
		if (yOffset + destHeight < info.biHeight) {
			FileSeek(file, info.biWidth * (info.biHeight - yOffset - destHeight), SEEK_CUR);
		}
		for (u2 y = 0; y < destHeight; y++) {
			if (xOffset) FileSeek(file, xOffset, SEEK_CUR);
			if (FileRead(row, 1, destWidth, file) != (u4)destWidth) {
				FileClose(file);
				DebugFatal("LoadBMP", "Can't read image %s", filename);
				return 0;
			}
			row += destWidth;
			s4 rowSkipPixels = width - xOffset - destWidth;
			if (rowSkipPixels) {
				FileSeek(file, rowSkipPixels, SEEK_CUR);
			}
			row += rowGap;
		}
		width = destWidth;
		height = destHeight;
	}
	if (info.biBitCount == eImageBitDepthIndexed4) width /= 2;
	u1 *top = pixels;
	u1 *bottom = pixels + (height - 1) * (width + rowGap);
	for (u2 y = 0; y < height / 2; y++) {
		for (u2 x = 0; x < width; x++) {
			u1 value = *top;
			*top = *bottom;
			*bottom = value;
			top++;
			bottom++;
		}
		top += rowGap;
		bottom -= 2 * width + rowGap;
	}
	FileClose(file);
	MemoryFree(bitmap);
	return 1;
}
