/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_IMAGE_H
#define DUNE_IMAGE_H

#include "always.h"

struct IDirectDrawSurface;

struct TImagePalette {
	u4 references;
	u1 *data;
};
LAYOUT_CHECK(TImagePaletteLayoutCheck, sizeof(TImagePalette) == 8 && offsetof(TImagePalette, references) == 0
	&& sizeof(((TImagePalette *)0)->references) == 4 && offsetof(TImagePalette, data) == 4
	&& sizeof(((TImagePalette *)0)->data) == 4);

struct TImage {
	s4 width;
	s4 height;
	s4 xOffset;
	s4 yOffset;
	u1 *buffer;
	TImagePalette *palette;
	u1 bitDepth;
	u1 originalHeight;
	u1 originalWidth;
};
LAYOUT_CHECK(TImageLayoutCheck, sizeof(TImage) == 0x1C && offsetof(TImage, width) == 0
	&& offsetof(TImage, height) == 4 && offsetof(TImage, xOffset) == 8 && offsetof(TImage, yOffset) == 12
	&& sizeof(((TImage *)0)->width) == 4 && sizeof(((TImage *)0)->height) == 4
	&& sizeof(((TImage *)0)->xOffset) == 4 && sizeof(((TImage *)0)->yOffset) == 4
	&& offsetof(TImage, buffer) == 16 && sizeof(((TImage *)0)->buffer) == 4
	&& offsetof(TImage, palette) == 20 && sizeof(((TImage *)0)->palette) == 4
	&& offsetof(TImage, bitDepth) == 24 && sizeof(((TImage *)0)->bitDepth) == 1
	&& offsetof(TImage, originalHeight) == 25 && sizeof(((TImage *)0)->originalHeight) == 1
	&& offsetof(TImage, originalWidth) == 26 && sizeof(((TImage *)0)->originalWidth) == 1);

#define kImageRGB565RedMask 0xF800
#define kImageRGB565GreenMask 0x7E0
#define kImageRGB555RedMask 0x7C00
#define kImageRGB555GreenMask 0x3E0
#define kImageChannel5Mask 0x1F
#define kImageChannel5Bits 5
#define kImageChannel5Max kImageChannel5Mask
#define kImageRGB565GreenBits 6
#define kImageRGB555RedShift 10
#define kImageRGB565RedShift 11
#define kImageRGB555GreenShift 5
#define kImageRGB565GreenUpper5Shift 6
#define kImageRGB8ToChannel5Shift 3
#define kImageRGB8ToChannel6Shift 2
#define kImageRGB8ToPaletteShift 2
#define kImagePaletteToRGB8Shift 2
#define kImagePaletteComponentMax 63
#define kImageIndexed4Bits 4
#define kImageIndexed4Mask 0x0F
#define kImagePaletteIndexBits 8
#define kImagePaletteReservedTailEntries 16
#define kImagePaletteSearchEnd (kImagePaletteEntryCount - kImagePaletteReservedTailEntries)
#define kImagePaletteEntryCount (1 << kImagePaletteIndexBits)
#define kImageRGB565RedHalfMask (kImageRGB565RedMask & (kImageRGB565RedMask >> kImageHalfBrightnessShift))
#define kImageRGB565GreenHalfMask (kImageRGB565GreenMask & (kImageRGB565GreenMask >> kImageHalfBrightnessShift))
#define kImageRGB555RedHalfMask (kImageRGB555RedMask & (kImageRGB555RedMask >> kImageHalfBrightnessShift))
#define kImageRGB555GreenHalfMask (kImageRGB555GreenMask & (kImageRGB555GreenMask >> kImageHalfBrightnessShift))
#define kImageChannel5HalfMask (kImageChannel5Mask & (kImageChannel5Mask >> kImageHalfBrightnessShift))
#define kImageHalfBrightnessShift 1
#define kImageShadowBlackRemapRow 8
#define kImageShadowBlackRemapOffset (kImageShadowBlackRemapRow * kImagePaletteEntryCount)

enum eImageBitDepth {
	eImageBitDepthIndexed1 = 1,
	eImageBitDepthIndexed4 = 4,
	eImageBitDepthIndexed8 = 8,
	eImageBitDepthRGB16 = 16
};

#define kImageBitDepthToByteShift 3
#define kImageIndexed4EntryCount (1 << kImageIndexed4Bits)
#define kImagePixelsPerPackedByte (kImagePaletteIndexBits / kImageIndexed4Bits)
#define kImagePaletteChannels 3

enum eImagePixelFormat {
	eImagePixelFormatRGB555 = 0xCACA,
	eImagePixelFormatRGB565 = 0xFBCE
};

TImage *CreateTImage(s4 width, s4 height, s4 bitDepth, const ch *name);
TImage *CreateTImageCopy(TImage *source);
TImagePalette *AllocTImagePalette(s4 dataBytes);
void FreeTImage(TImage *image);
TImage *CreateTImageWithTGA(const ch *, s4, s4, s4, s4, s4);
u2 RGB24ToRGB16(s4 format, tagRGBQUAD color);
TImage *CreateSurfaceWithBMP(const ch *, s4, s4, s4, s4, s4, s4, bf, bf, bf);
void BlitDirectDrawSurface(IDirectDrawSurface *surface, s4 drawingOffsetY, TImage *image, s4 shakeOffset);
/// #BUG A null rectangle faults on 4-bit expansion.
void BlitTImage(TImage *lpTITo, s4 toX, s4 toY, TImage *lpTIFrom, tagRECT *rFrom, s4 preserveTransparentPixels, s4 renderShadowPixels);
void BlitClipTImage(TImage *lpTITo, s4 x, s4 y, TImage *lpTIFrom, tagRECT *rect, s4 preserveTransparentPixels, s4 renderShadowPixels);
void BlitClipTImage(TImage *lpTITo, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom, s4 preserveTransparentPixels, s4 renderShadowPixels);
void ClearTImage(TImage *image, s4 color, s4 mode);
void DrawLineClipTImage(TImage *, tagRECT *, s4, s4, s4, s4, s2);
void DrawRectClipTImage(TImage *, tagRECT *, s4, s4, s4, s4, u2);
TImage *CropTImage(TImage *image, s4 backgroundValue);
void BlitClipTImageShadeToBlackWrapper(TImage *lpTITo, s4 format, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom);
void BlitClipTImageShadeToBlack(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom);
void ClearClipTImageUsingSourceBounds(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom);
void GenerateHalfBrightnessPaletteLookup(u1 *lookup, u1 *palette);
void GenerateFadeToBlackPalLookup(u1 *lookup, u1 *palette, u1 steps);
void GenerateFadeToWhitePalLookup(u1 *lookup, u1 *palette, u1 steps);
void GenerateTintedByPaletteDarkenedPalLookup(u1 *lookup, u1 *palette);
void GenerateTintedByPaletteBrightenedPalLookup(u1 *lookup, u1 *palette);
u1 RGB24ToPal(u1 red, u1 green, u1 blue, u1 *palette, bf includeFirst, bf includeSecond, bf includeReservedTail);
void BMPPaletteToPalette(const ch *filename, u4 width, u4 height, u1 *palette, u1 *pixels, bf reservedTail, bf skipFirstTwo);
void BlitFontChar(TImage *, s4, s4, TImage *, u1, u2);
void BlitFontCharPal(TImage *, s4, s4, TImage *, u2 *);
void BlitFontCharRGB(TImage *, s4, s4, TImage *, u1, u2, u1);
void BlitClipTImageCopy(TImage *lpTITo, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom);
void BlitClipTImageColoured(TImage *lpTITo, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom, s4 preserveZero);
void BlitClipTImageShadeToBlackMasked(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom, TImage *shade);
void BlitClipTImageShadeToWhite(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom);
void BlitClipTImageShadeToRedOrWhite(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom);
void BlitClipTImageShadeToGreenOrWhite(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom);
void BlitClipTImageAverageBlend(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom);
void BlitClipTImageShadowMasked(TImage *lpTITo, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom);
TImagePalette *SharePalette(TImagePalette *palette);
void BlitClipTImageAdditiveBlend(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom);
void BlitClipTImageMaskedWithShadow(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom, TImage *mask);
void AdjustPalette(u2 *pixels, u4 count);
void BlitClipTImageShadeToBlackMaskedOffset(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom, TImage *shade, u1 offset);

#endif
