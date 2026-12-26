/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "image.h"
#include "main.h"
#include "memory.h"
#include "display.h"
#include "error.h"
#include "graphlib.h"
#include "setup.h"
#include "winmain.h"

#include <io.h>
#include <malloc.h>
#include <string.h>

#define kFontBlendWeightOne 32
#define kImageColouredBrightnessDivisor 6
#define kImageColouredBrightnessBias 3

#define kImageTransparentPixel 0xF81F
#define kImageShadowPixel 31

#define kBMPSourceWidthQuantum 4

// 0x0042EF90
TImage *CreateTImage(s4 width, s4 height, s4 bitDepth, const ch *name)
{
	TImage *image = (TImage *)MemoryAlloc(sizeof(TImage), name);
	image->width = width;
	image->height = height;
	image->originalHeight = (u1)height;
	image->originalWidth = (u1)width;
	image->bitDepth = (u1)bitDepth;
	image->palette = NULL;
	image->xOffset = 0;
	image->yOffset = 0;
	if (bitDepth == eImageBitDepthRGB16) {
		if (gBitsPerPixel != eImageBitDepthRGB16)
			DebugFatal("CreateTImage", "Creating 16-bit image for 8-bit game");
		image->buffer = (u1 *)MemoryAlloc(width * height * sizeof(u2), name);
	} else if (bitDepth == eImageBitDepthIndexed8) {
		image->buffer = (u1 *)MemoryAlloc(width * height, name);
	} else if (bitDepth == eImageBitDepthIndexed4) {
		image->buffer = (u1 *)MemoryAlloc(width * height / kImagePixelsPerPackedByte, name);
	} else {
		DebugFatal("IMAGE.CPP", "Unknown bit-depth for image (%d)", bitDepth);
	}
	return image;
}

// 0x0042F060
TImage *CreateTImageCopy(TImage *source)
{
	TImage *image = (TImage *)MemoryAlloc(sizeof(TImage), "CreateTImageCopy");
	image->width = source->width;
	image->height = source->height;
	image->originalWidth = source->originalWidth;
	image->originalHeight = source->originalHeight;
	image->bitDepth = source->bitDepth;
	image->palette = NULL;
	image->xOffset = source->xOffset;
	image->yOffset = source->yOffset;
	/// #BUG A four-bit image gives zero bytes per pixel, so the copy loses all its pixels.
	image->buffer = (u1 *)MemoryAlloc(
		(source->bitDepth >> kImageBitDepthToByteShift) * source->width * source->height, "CreateTImageCopy");
	memcpy(image->buffer, source->buffer, (source->bitDepth >> kImageBitDepthToByteShift) * source->width * source->height);
	if (source->palette != NULL) {
		image->palette = AllocTImagePalette(kImagePaletteEntryCount * sizeof(u2));
		/// #BUG The new palette data leaks. Both palettes now point to the same data with separate reference counts.
		*image->palette = *source->palette;
	}
	return image;
}

// 0x0042F120
TImagePalette *AllocTImagePalette(s4 dataBytes)
{
	TImagePalette *palette = (TImagePalette *)MemoryAlloc(sizeof(TImagePalette), "TImPal");
	palette->data = (u1 *)MemoryAlloc(dataBytes, "PalData");
	palette->references = 1;
	return palette;
}

// 0x0042F160
void FreeTImage(TImage *image)
{
	if (image != NULL) {
		if (image->buffer != NULL) {
			MemoryFree(image->buffer);
			image->buffer = NULL;
		}
		if (image->palette != NULL) {
			if (image->palette->references == 1) {
				MemoryFree(image->palette->data);
				image->palette->data = NULL;
				MemoryFree(image->palette);
				image->palette = NULL;
			} else {
				image->palette->references--;
			}
		}
		MemoryFree(image);
	}
}

#define CONVERT_555_TO_565(pixel) \
	red = (pixel) >> kImageRGB555RedShift; \
	green = (pixel) >> kImageRGB555GreenShift; \
	green &= kImageChannel5Mask; \
	green <<= kImageRGB565GreenBits - kImageChannel5Bits; \
	blue = (pixel) & kImageChannel5Mask; \
	(pixel) = (u2)((((red << kImageRGB565GreenBits) | green) << kImageChannel5Bits) | blue)

// 0x0042F1D0
TImage *CreateTImageWithTGA(const ch *filename, s4 format, s4 x, s4 y, s4 width, s4 height)
{
	s4 imageWidth, imageHeight;
	u1 red, green, blue;
	GetTGAData(filename, &imageWidth, &imageHeight);
	if (width + x > imageWidth)
		DebugFatal("CreateTImageWithTGA", "File %s not valid", filename);
	if (height + y > imageHeight)
		DebugFatal("CreateTImageWithTGA", "File %s not valid", filename);
	if (width) {
		imageWidth = width;
		imageHeight = height;
	}
	TImage *image = CreateTImage(imageWidth, imageHeight, eImageBitDepthRGB16, filename);
	u2 *pixels = (u2 *)image->buffer;
	LoadTGA(filename, pixels, x, y, imageWidth, imageHeight);
	u2 *top = pixels;
	u2 *bottom = pixels + imageWidth * (imageHeight - 1);
	for (u4 row = 0; row < (u4)(imageHeight / 2); row++) {
		for (u4 column = 0; column < (u4)imageWidth; column++) {
			if (format == eImagePixelFormatRGB565) {
				CONVERT_555_TO_565(*top);
				CONVERT_555_TO_565(*bottom);
			}
			u2 pixel = *top;
			*top++ = *bottom;
			*bottom++ = pixel;
		}
		bottom -= 2 * imageWidth;
	}
	if ((imageHeight & 1) && format == eImagePixelFormatRGB565) {
		u2 *middle = pixels + imageWidth * (imageHeight / 2);
		for (u4 column = 0; column < (u4)imageWidth; column++) {
			CONVERT_555_TO_565(*middle);
			middle++;
		}
	}
	return image;
}

// 0x0042F3D0
u2 RGB24ToRGB16(s4 format, RGBQUAD color)
{
	if (format == eImagePixelFormatRGB555) {
		u2 result = color.rgbRed >> kImageRGB8ToChannel5Shift;
		result <<= kImageChannel5Bits;
		result |= color.rgbGreen >> kImageRGB8ToChannel5Shift;
		result <<= kImageChannel5Bits;
		result |= color.rgbBlue >> kImageRGB8ToChannel5Shift;
		return result;
	}
	u2 result = color.rgbRed >> kImageRGB8ToChannel5Shift;
	result <<= kImageRGB565GreenBits;
	result |= color.rgbGreen >> kImageRGB8ToChannel6Shift;
	result <<= kImageChannel5Bits;
	result |= color.rgbBlue >> kImageRGB8ToChannel5Shift;
	return result;
}

// 0x0042F430
TImage *CreateSurfaceWithBMP(const ch *filename, s4 bitDepth, s4 format, s4 x, s4 y, s4 width, s4 height,
	bf remapToGamePalette, bf reservedTail, bf skipFirstTwo)
{
	s4 imageWidth, imageHeight;
	RGBQUAD bmpPalette[kImagePaletteEntryCount];
	TImage *image;
	GetBMPData(filename, &imageWidth, &imageHeight, 0);
	if (imageWidth % kBMPSourceWidthQuantum)
		DebugFatal("CreateSurfaceWithBMP", "file %s not width divisible by 4", filename);
	if (width && height) {
		if (width + x > imageWidth || height + y > imageHeight)
			DebugFatal("CreateSurfaceWithBMP", "Wrong size %d,%d for file %s", width, height, filename);
		imageWidth = width;
		imageHeight = height;
	}
	if (bitDepth == eImageBitDepthIndexed4) {
		image = CreateTImage(imageWidth, imageHeight, eImageBitDepthIndexed4, filename);
		LoadBMP(filename, image->buffer, x, y, imageWidth, imageHeight, 0);
		GetPaletteFromBMP(filename, (u1 *)bmpPalette);
		if (gBitsPerPixel == eImageBitDepthRGB16) {
			image->palette = AllocTImagePalette(kImageIndexed4EntryCount * sizeof(u2));
			for (s4 index = 0; index < kImageIndexed4EntryCount; index++)
				((u2 *)image->palette->data)[index] = RGB24ToRGB16(format, bmpPalette[index]);
		} else if (gBitsPerPixel == eImageBitDepthIndexed8) {
			image->palette = AllocTImagePalette(kImageIndexed4EntryCount);
			for (s4 index = 0; index < kImageIndexed4EntryCount; index++) {
				image->palette->data[index] = RGB24ToPal(bmpPalette[index].rgbRed >> kImageRGB8ToPaletteShift, bmpPalette[index].rgbGreen >> kImageRGB8ToPaletteShift,
					bmpPalette[index].rgbBlue >> kImageRGB8ToPaletteShift, gImagePalette, !skipFirstTwo, !skipFirstTwo, !reservedTail);
			}
			image->palette->data[0] = 0;
			image->palette->data[1] = 1;
		} else {
			DebugFatal("IMAGE.CPP", "Unrecognised destination depth (%d)", gBitsPerPixel);
		}
	} else if (bitDepth == eImageBitDepthIndexed8) {
		image = CreateTImage(imageWidth, imageHeight, eImageBitDepthIndexed8, filename);
		u1 *pixels = image->buffer;
		LoadBMP(filename, pixels, x, y, imageWidth, imageHeight, 0);
		if (gImagePalette && remapToGamePalette) {
			BMPPaletteToPalette(filename, imageWidth, imageHeight, gImagePalette, pixels, reservedTail, skipFirstTwo);
			image->palette = 0;
		} else {
			GetPaletteFromBMP(filename, (u1 *)bmpPalette);
			image->palette = AllocTImagePalette(kImagePaletteEntryCount * sizeof(u2));
			for (s4 index = 0; index < kImagePaletteEntryCount; index++)
				((u2 *)image->palette->data)[index] = RGB24ToRGB16(format, bmpPalette[index]);
		}
	} else {
		image = CreateTImage(imageWidth, imageHeight, eImageBitDepthRGB16, filename);
		GetPaletteFromBMP(filename, (u1 *)bmpPalette);
		u1 *buffer = (u1 *)MemoryAlloc(imageWidth * imageHeight, filename);
		LoadBMP(filename, buffer, x, y, imageWidth, imageHeight, 0);
		u1 *source = buffer;
		u2 *dest = (u2 *)image->buffer;
		for (u2 row = 0; row < imageHeight; row++) {
			for (u2 column = 0; column < imageWidth; column++) {
				*dest = RGB24ToRGB16(format, bmpPalette[*source]);
				dest++;
				source++;
			}
		}
		MemoryFree(buffer);
	}
	return image;
}

#include "moviecode/ddstuff.h"

// 0x0042F800
void BlitDirectDrawSurface(IDirectDrawSurface *surface, s4 drawingOffsetY, TImage *image, s4 shakeOffset)
{
	DDSURFACEDESC description;
	memset(&description, 0, sizeof(description));
	description.dwSize = sizeof(description);
	surface->Restore();
	while (1) {
		HRESULT result = surface->Lock(0, &description, 0, 0);
		if (!result)
			break;
		if (result != DDERR_WASSTILLDRAWING)
			return;
	}
	if (!gPrimarySurfaceRowGap && gScreenWidth == gScreenClipWidth) {
		s4 skip = abs(shakeOffset) * gScreenClipWidth;
		s4 offset = drawingOffsetY * gScreenClipWidth;
		if (gBitsPerPixel == eImageBitDepthIndexed8) {
			u1 *source = image->buffer;
			u1 *dest = offset + (u1 *)description.lpSurface;
			if (shakeOffset > 0) {
				memset(dest, 0, shakeOffset * gScreenClipWidth);
				dest += skip;
			} else {
				source += skip;
			}
			memcpy(dest, source, gScreenClipHeight * gScreenClipWidth - skip);
			if (shakeOffset < 0)
				memset(dest + (gScreenClipHeight * gScreenClipWidth - skip), 0, skip);
		} else {
			u1 *source = image->buffer;
			u1 *dest = (u1 *)description.lpSurface + offset * (s4)sizeof(u2);
			if (shakeOffset > 0) {
				memset(dest, 0, shakeOffset * gScreenClipWidth * (s4)sizeof(u2));
				dest += skip * (s4)sizeof(u2);
			} else {
				source += skip * (s4)sizeof(u2);
			}
			memcpy(dest, source, (gScreenClipHeight * gScreenClipWidth - skip) * (s4)sizeof(u2));
			if (shakeOffset < 0)
				memset(dest + (gScreenClipHeight * gScreenClipWidth - skip) * (s4)sizeof(u2), 0, skip * (s4)sizeof(u2));
		}
	} else {
		if (gBitsPerPixel == eImageBitDepthIndexed8) {
			u1 *source = image->buffer;
			u1 *dest = (gPrimarySurfaceRowGap + gScreenWidth) * drawingOffsetY + (u1 *)description.lpSurface;
			s4 rows = gScreenClipHeight;
			while (rows--) {
				memcpy(dest, source, gScreenClipWidth);
				dest += gPrimarySurfaceRowGap + gScreenWidth;
				source += image->width;
			}
		} else {
			/// #BUG The initial offset doubles the row gap, but the row advances do not.
			u1 *source = image->buffer;
			u1 *dest = (u1 *)description.lpSurface + (gPrimarySurfaceRowGap + gScreenWidth) * drawingOffsetY * (s4)sizeof(u2);
			s4 rows = gScreenClipHeight;
			while (rows--) {
				memcpy(dest, source, gScreenClipWidth * (s4)sizeof(u2));
				dest += gPrimarySurfaceRowGap + gScreenWidth * (s4)sizeof(u2);
				source += image->width * (s4)sizeof(u2);
			}
		}
	}
	surface->Unlock(&description);
}

// The size of a blit: the source rectangle, the whole source or the whole target.
#define GET_BLIT_SIZE() \
	if (rFrom) { \
		width = rFrom->right - rFrom->left; \
		height = rFrom->bottom - rFrom->top; \
	} else if (lpTIFrom) { \
		width = lpTIFrom->width; \
		height = lpTIFrom->height; \
	} else { \
		width = lpTITo->width; \
		height = lpTITo->height; \
	}

// 0x0042FAC0
void BlitTImage(TImage *lpTITo, s4 toX, s4 toY, TImage *lpTIFrom, tagRECT *rFrom, s4 preserveTransparentPixels, s4 renderShadowPixels)
{
	if (lpTIFrom == NULL)
		DebugFatal("BlitTImage", "TImage is NULL");
	s4 width, height;
	GET_BLIT_SIZE();
	if (!width || !height) return;
	if (width < 0)
		DebugFatal("BlitTImage", "Invalid blit, width %d (rFrom %d %d %d %d)", width, rFrom->left, rFrom->top, rFrom->right, rFrom->bottom);
	if (height < 0)
		DebugFatal("BlitTImage", "Invalid blit, height %d", height);
	if (toX + width > lpTITo->width)
		DebugFatal("BlitTSurface", "Invalid blit, width + toX > lpTITo->width");
	if (toY + height > lpTITo->height)
		DebugFatal("BlitTSurface", "Invalid blit, height + toY > lpTITo->height");
	if (rFrom && lpTIFrom) {
		if (rFrom->right > lpTIFrom->width)
			DebugFatal("BlitTImage", "Invalid blit, rFrom->right > lpTIFrom->width");
		if (rFrom->bottom > lpTIFrom->height)
			DebugFatal("BlitTImage", "Invalid blit, rFrom->bottom > lpTIFrom->height");
	}
	if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthRGB16) {
		if (!lpTIFrom->palette)
			DebugFatal("BlitTImage", "No palette on 8-bit TImage");
		u2 *dstRow = (u2 *)lpTITo->buffer + toY * lpTITo->width;
		u2 *palette = (u2 *)lpTIFrom->palette->data;
		u1 *srcRow = lpTIFrom->buffer;
		u2 *ptt;
		u1 *ptf;
		if (rFrom) srcRow += rFrom->top * lpTIFrom->width;
		if (preserveTransparentPixels && renderShadowPixels) {
			toX *= sizeof(u2);
			s4 rows = height;
			do {
				ptt = (u2 *)((u1 *)dstRow + toX);
				if (rFrom) ptf = srcRow + rFrom->left;
				else ptf = srcRow;
				__asm {
					mov edi, ptt
					mov esi, ptf
					mov edx, palette
					mov eax, width
					xor ebx, ebx
					push ebp
					mov ebp, eax
					xor eax, eax
					nop
				FadeBlend16:
					mov eax, [edi]
					mov bl, [esi]
					mov [edx], eax
					and eax, gPixelBlendMask
					shr eax, 1
					add edi, 2
					mov [edx+2], ax
					inc esi
					mov ax, [edx+ebx*2]
					dec ebp
					mov [edi-2], ax
					jne FadeBlend16
					pop ebp
				}
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			} while (--rows);
			return;
		}
		if (preserveTransparentPixels && !renderShadowPixels) {
			toX *= sizeof(u2);
			s4 rows = height;
			do {
				ptt = (u2 *)((u1 *)dstRow + toX);
				if (rFrom) ptf = srcRow + rFrom->left;
				else ptf = srcRow;
				u2 *pal = (u2 *)lpTIFrom->palette->data;
				s4 count = width;
				do {
					pal[0] = *ptt;
					*ptt = pal[*ptf];
					ptf++;
					ptt++;
				} while (--count);
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			} while (--rows);
			return;
		}
		if (!preserveTransparentPixels && !renderShadowPixels) {
			toX *= sizeof(u2);
			s4 rows = height;
			do {
				ptt = (u2 *)((u1 *)dstRow + toX);
				if (rFrom) ptf = srcRow + rFrom->left;
				else ptf = srcRow;
				s4 count = width;
				do {
					*ptt = ((u2 *)lpTIFrom->palette->data)[*ptf];
					ptt++;
					ptf++;
				} while (--count);
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			} while (--rows);
			return;
		}
		DebugFatal("BlitTImage", "Invalid blit");
		return;
	} else if (lpTIFrom->bitDepth == eImageBitDepthRGB16 && lpTITo->bitDepth == eImageBitDepthRGB16) {
		u2 *srcRow = NULL;
		u2 *dstRow = (u2 *)lpTITo->buffer + toY * lpTITo->width;
		s4 length;
		if (rFrom) {
			srcRow = (u2 *)lpTIFrom->buffer + rFrom->top * lpTIFrom->width;
			if (preserveTransparentPixels && renderShadowPixels) {
				toX *= sizeof(u2);
				s4 rows = height;
				do {
					u2 *ptt = (u2 *)((u1 *)dstRow + toX);
					u2 *ptf = srcRow + rFrom->left;
					if (ptf > (u2 *)lpTIFrom->buffer + lpTIFrom->width * lpTIFrom->height)
						DebugFatal("BlitTSurface", "Invalid blit, ptf");
					if (ptt > (u2 *)lpTITo->buffer + lpTITo->width * lpTITo->height)
						DebugFatal("BlitTSurface", "Invalid blit, ptt");
					s4 count = width;
					do {
						u2 pixel = *ptf;
						ptf++;
						if (pixel == kImageShadowPixel) {
							/// #BUG The half-brightness path keeps only the masked low byte.
							*ptt = (u1)((u1)(*ptt >> kImageHalfBrightnessShift) & (u1)(gPixelBlendMask >> kImageHalfBrightnessShift));
						} else if (pixel != kImageTransparentPixel) {
							*ptt = pixel;
						}
						ptt++;
					} while (--count);
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				} while (--rows);
				return;
			}
			if (preserveTransparentPixels && !renderShadowPixels) {
				toX *= sizeof(u2);
				s4 rows = height;
				do {
					u2 *ptt = (u2 *)((u1 *)dstRow + toX);
					u2 *ptf = srcRow + rFrom->left;
					if (ptf > (u2 *)lpTIFrom->buffer + lpTIFrom->width * lpTIFrom->height)
						DebugFatal("BlitTSurface", "Invalid blit, ptf");
					if (ptt > (u2 *)lpTITo->buffer + lpTITo->width * lpTITo->height)
						DebugFatal("BlitTSurface", "Invalid blit, ptt");
					s4 count = width;
					while (count--) {
						u2 pixel = *ptf;
						ptf++;
						if (pixel != kImageTransparentPixel)
							*ptt = pixel;
						ptt++;
					}
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				} while (--rows);
				return;
			}
			if (!preserveTransparentPixels && !renderShadowPixels) {
				length = width * sizeof(u2);
				toX *= sizeof(u2);
				s4 rows = height;
				do {
					memcpy((u1 *)dstRow + toX, srcRow + rFrom->left, length);
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				} while (--rows);
				return;
			}
			DebugFatal("BlitTImage", "Invalid blit");
			return;
		} else {
			srcRow = (u2 *)lpTIFrom->buffer;
			length = width * sizeof(u2);
			toX *= sizeof(u2);
			s4 rows = height;
			do {
				memcpy((u1 *)dstRow + toX, srcRow, length);
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			} while (--rows);
			return;
		}
	} else if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthIndexed8) {
		u1 *dstRow = toY * lpTITo->width + lpTITo->buffer;
		u1 *ptf;
		u1 *srcRow;
		u1 *ptt;
		if (rFrom) {
			if (preserveTransparentPixels && renderShadowPixels) {
				srcRow = rFrom->top * lpTIFrom->width + lpTIFrom->buffer;
				for (s4 rows = 0; rows < height; rows++) {
					ptt = dstRow + toX;
					ptf = srcRow + rFrom->left;
					__asm {
						mov edi, ptt
						mov esi, ptf
						mov edx, gWorkingPalette
						mov eax, width
						xor ebx, ebx
						mov ecx, gRemapToTransparentTable
						push ebp
						mov ebp, eax
						xor eax, eax
						nop
					FadeRemap8:
						mov al, [edi]
						mov bl, [esi]
						mov [edx], al
						mov bh, [eax+ecx]
						mov [edx+1], bh
						mov bh, 0
						mov al, [edx+ebx]
						inc esi
						inc edi
						dec ebp
						mov [edi-1], al
						jne FadeRemap8
						pop ebp
					}
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				}
				return;
			}
			if (preserveTransparentPixels && !renderShadowPixels) {
				srcRow = rFrom->top * lpTIFrom->width + lpTIFrom->buffer;
				for (s4 rows = 0; rows < height; rows++) {
					ptt = dstRow + toX;
					ptf = srcRow + rFrom->left;
					__asm {
						mov edi, ptt
						mov esi, ptf
						mov edx, gWorkingPalette
						mov eax, width
						xor ebx, ebx
						mov ecx, gRemapToTransparentTable
						push ebp
						mov ebp, eax
						xor eax, eax
						nop
					FadeCopy8:
						mov al, [edi]
						mov bl, [esi]
						mov [edx], al
						nop
						mov al, [edx+ebx]
						inc esi
						inc edi
						dec ebp
						mov [edi-1], al
						jne FadeCopy8
						pop ebp
					}
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				}
				return;
			}
			if (!preserveTransparentPixels && !renderShadowPixels) {
				srcRow = rFrom->top * lpTIFrom->width + lpTIFrom->buffer;
				for (s4 rows = 0; rows < height; rows++) {
					memcpy(dstRow + toX, srcRow + rFrom->left, width);
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				}
				return;
			}
			DebugFatal("BlitTImage", "Invalid blit");
			return;
		} else {
			srcRow = lpTIFrom->buffer;
			for (s4 rows = 0; rows < height; rows++) {
				memcpy(dstRow + toX, srcRow, width);
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			}
			return;
		}
	} else {
		if (lpTIFrom->bitDepth == eImageBitDepthIndexed4 && lpTITo->bitDepth == eImageBitDepthRGB16) {
			if (!lpTIFrom->palette)
				DebugFatal("BlitTImage", "No palette on 8-bit TImage");
			u2 *dstRow = (u2 *)lpTITo->buffer + toY * lpTITo->width;
			u1 *srcRow = lpTIFrom->buffer;
			if (rFrom) srcRow += rFrom->top * lpTIFrom->width / kImagePixelsPerPackedByte;
			toX *= sizeof(u2);
			s4 rows = height;
			do {
				u2 *ptt = (u2 *)((u1 *)dstRow + toX);
				u1 *ptf;
				if (rFrom) ptf = srcRow + rFrom->left / kImagePixelsPerPackedByte;
				else ptf = srcRow;
				/// #BUG Both expansion paths read rFrom->left even when rFrom is null.
				u1 parity = (u1)rFrom->left;
				s4 count = width;
				do {
					((u2 *)lpTIFrom->palette->data)[0] = *ptt;
					((u2 *)lpTIFrom->palette->data)[1] = (*ptt >> kImageHalfBrightnessShift) & ((u2)gPixelBlendMask >> kImageHalfBrightnessShift);
					parity++;
					if (parity & 1) {
						*ptt = ((u2 *)lpTIFrom->palette->data)[*ptf >> kImageIndexed4Bits];
					} else {
						*ptt = ((u2 *)lpTIFrom->palette->data)[*ptf & kImageIndexed4Mask];
						ptf++;
					}
					ptt++;
				} while (--count);
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width / kImagePixelsPerPackedByte;
			} while (--rows);
			return;
		}
		if (lpTIFrom->bitDepth == eImageBitDepthIndexed4 && lpTITo->bitDepth == eImageBitDepthIndexed8) {
			if (!lpTIFrom->palette)
				DebugFatal("BlitTImage", "No palette on 8-bit TImage");
			u1 *dstRow = toY * lpTITo->width + lpTITo->buffer;
			u1 *palette = lpTIFrom->palette->data;
			u1 *srcRow = lpTIFrom->buffer;
			if (rFrom) srcRow += rFrom->top * lpTIFrom->width / kImagePixelsPerPackedByte;
			s4 rows = height;
			do {
				u1 *ptt = dstRow + toX;
				u1 *ptf;
				if (rFrom) ptf = srcRow + rFrom->left / kImagePixelsPerPackedByte;
				else ptf = srcRow;
				u1 parity = (u1)rFrom->left;
				s4 count = width;
				do {
					*gWorkingPalette = *ptt;
					gWorkingPalette[1] = gRemapToTransparentTable[*ptt];
					parity++;
					if (parity & 1) {
						*ptt = gWorkingPalette[palette[*ptf >> kImageIndexed4Bits]];
					} else {
						*ptt = gWorkingPalette[palette[*ptf & kImageIndexed4Mask]];
						ptf++;
					}
					ptt++;
				} while (--count);
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width / kImagePixelsPerPackedByte;
			} while (--rows);
			return;
		}
		if (lpTIFrom->bitDepth == eImageBitDepthIndexed4 && lpTITo->bitDepth == eImageBitDepthIndexed4) {
			u1 *dstRow = toY * lpTITo->width / kImagePixelsPerPackedByte + lpTITo->buffer;
			u1 *srcRow = lpTIFrom->buffer;
			if (rFrom) srcRow += rFrom->top * lpTIFrom->width / kImagePixelsPerPackedByte;
			for (s4 rows = height; rows; rows--) {
				u1 *ptt = dstRow + toX;
				u1 *ptf;
				if (rFrom) ptf = srcRow + rFrom->left / kImagePixelsPerPackedByte;
				else ptf = srcRow;
				s4 count = width / kImagePixelsPerPackedByte;
				while (count--) *ptt++ = *ptf++;
				dstRow += lpTITo->width / kImagePixelsPerPackedByte;
				srcRow += lpTIFrom->width / kImagePixelsPerPackedByte;
			}
			return;
		}
		DebugFatal("BlitTImage", "Invalid blit type from %d-bit to %d-bit", lpTIFrom->bitDepth, lpTITo->bitDepth);
		return;
	}
}

// 0x004305F0
void BlitClipTImage(TImage *lpTITo, s4 x, s4 y, TImage *lpTIFrom, tagRECT *rect, s4 preserveTransparentPixels, s4 renderShadowPixels)
{
	RECT rFrom;
	if (!lpTITo || !lpTIFrom)
		DebugFatal("Image.cpp", "BlitClipTImage - image is NULL");
	if (x >= lpTITo->width)
		return;
	if (y >= lpTITo->height)
		return;
	if (x + lpTIFrom->width < 0)
		return;
	if (y + lpTIFrom->height < 0)
		return;
	s4 toX = x;
	s4 toY = y;
	if (rect) {
		if (rect->top >= lpTIFrom->height)
			return;
		if (rect->bottom < 0)
			return;
		if (rect->left >= lpTIFrom->width)
			return;
		if (rect->right < 0)
			return;
		rFrom = *rect;
		if (rFrom.top < 0) rFrom.top = 0;
		if (rFrom.left < 0) rFrom.left = 0;
		if (rFrom.right > lpTIFrom->width) rFrom.right = lpTIFrom->width;
		if (rFrom.bottom > lpTIFrom->height) rFrom.bottom = lpTIFrom->height;
	} else {
		rFrom.left = 0;
		rFrom.right = lpTIFrom->width;
		rFrom.top = 0;
		rFrom.bottom = lpTIFrom->height;
	}
	if (x < 0) {
		toX = 0;
		rFrom.left += abs(x);
	}
	if (y < 0) {
		toY = 0;
		rFrom.top += abs(y);
	}
	if (rFrom.right > lpTITo->width + (rFrom.left - toX))
		rFrom.right = lpTITo->width + (rFrom.left - toX);
	if (rFrom.bottom > lpTITo->height + (rFrom.top - toY))
		rFrom.bottom = lpTITo->height + (rFrom.top - toY);
	BlitTImage(lpTITo, toX, toY, lpTIFrom, &rFrom, preserveTransparentPixels, renderShadowPixels);
}

#define IS_BLIT_VISIBLE() \
	(x < clip->right && y < clip->bottom && x + lpTIFrom->width >= clip->left && y + lpTIFrom->height >= clip->top)

// Sets the target position and the source rectangle of a blit at x, y.
/// #BUG The clipped left/top is subtracted twice when opposite edges are both clipped.
#define CLIP_BLIT(rect) \
	toX = x; \
	toY = y; \
	rect.left = 0; \
	rect.right = lpTIFrom->width; \
	rect.top = 0; \
	rect.bottom = lpTIFrom->height; \
	if (toX < clip->left) { rect.left = clip->left - toX; toX = (s4)clip->left; } \
	if (toY < clip->top) { rect.top = clip->top - toY; toY = (s4)clip->top; } \
	if (toX + rect.right > clip->right) rect.right = clip->right - toX; \
	if (toY + rect.bottom > clip->bottom) rect.bottom = clip->bottom - toY

// 0x00430770
void BlitClipTImage(TImage *lpTITo, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom, s4 preserveTransparentPixels, s4 renderShadowPixels)
{
	s4 toY, toX;
	RECT rFrom;
	if (!lpTITo || !lpTIFrom)
		DebugFatal("Image.cpp", "BlitClipTImage - image is NULL (2)");
	if (IS_BLIT_VISIBLE()) {
		CLIP_BLIT(rFrom);
		BlitTImage(lpTITo, toX, toY, lpTIFrom, &rFrom, preserveTransparentPixels, renderShadowPixels);
	}
}

// 0x00430860
void ClearTImage(TImage *image, s4 color, s4 mode)
{
	if (!mode) {
		if (image->bitDepth == eImageBitDepthRGB16) {
			memset(image->buffer, color & 0xffff, image->width * image->height * sizeof(u2));
		} else {
			memset(image->buffer, color & 0xff, image->width * image->height);
		}
	} else {
		DebugFatal("ClearTImage", "Not supported yet");
	}
}

#define DRAW_LINE(type) \
	type *dst = (type *)dest->buffer; \
	if (y1 == y2) { \
		if (x1 <= x2) { \
			dst += y1 * dest->width + x1; \
			for (s4 x = x1; x <= x2; x++) *dst++ = color; \
		} else { \
			dst += y1 * dest->width + x2; \
			for (s4 x = x2; x <= x1; x++) *dst++ = color; \
		} \
	} else if (x1 == x2) { \
		if (y1 < y2) { \
			dst += y1 * dest->width + x1; \
			for (y = y1; y <= y2; y++) { \
				*dst = color; \
				dst += dest->width; \
			} \
		} else { \
			dst += y2 * dest->width + x1; \
			for (y = y2; y <= y1; y++) { \
				*dst = color; \
				dst += dest->width; \
			} \
		} \
	} else if (abs(x1 - x2) == abs(y1 - y2)) { \
		if (y1 < y2 && x1 < x2) { \
			dst += y1 * dest->width + x1; \
			for (y = y1; y <= y2; y++) { \
				*dst = color; \
				dst += dest->width + 1; \
			} \
		} else if (y1 > y2 && x1 > x2) { \
			dst += y2 * dest->width + x2; \
			for (y = y2; y <= y1; y++) { \
				*dst = color; \
				dst += dest->width + 1; \
			} \
		} else if (y1 < y2 && x1 > x2) { \
			dst += y1 * dest->width + x1; \
			for (y = y1; y <= y2; y++) { \
				*dst = color; \
				dst += dest->width - 1; \
			} \
		} else if (y1 > y2 && x1 < x2) { \
			dst += y2 * dest->width + x2; \
			for (y = y2; y <= y1; y++) { \
				*dst = color; \
				dst += dest->width - 1; \
			} \
		} \
	}

// 0x004308F0
void DrawLineClipTImage(TImage *dest, tagRECT *clip, s4 x1, s4 y1, s4 x2, s4 y2, s2 color)
{
	if (clip->right - 1 >= dest->width)
		DebugFatal("DrawLineClipTImage", "clip rect outside TImage to");
	if (clip->bottom - 1 >= dest->height)
		DebugFatal("DrawLineClipTImage", "clip rect outside TImage to");
	if (x1 < clip->left && x2 < clip->left) return;
	if (x1 < clip->left) x1 = clip->left;
	if (x2 < clip->left) x2 = clip->left;
	if (x1 > clip->right - 1 && x2 > clip->right - 1) return;
	if (x1 > clip->right - 1) x1 = clip->right - 1;
	if (x2 > clip->right - 1) x2 = clip->right - 1;
	if (y1 < clip->top && y2 < clip->top) return;
	if (y1 < clip->top) y1 = clip->top;
	if (y2 < clip->top) y2 = clip->top;
	if (y1 > clip->bottom - 1 && y2 > clip->bottom - 1) return;
	if (y1 > clip->bottom - 1) y1 = clip->bottom - 1;
	if (y2 > clip->bottom - 1) y2 = clip->bottom - 1;
	/// #BUG Clamps each endpoint independently and draws only horizontal, vertical and 45-degree lines.
	s4 y;
	if (dest->bitDepth == eImageBitDepthRGB16) {
		DRAW_LINE(u2);
	} else {
		DRAW_LINE(u1);
	}
}

// 0x00430D10
void DrawRectClipTImage(TImage *dest, tagRECT *rect, s4 x1, s4 y1, s4 x2, s4 y2, u2 color)
{
	DrawLineClipTImage(dest, rect, x1, y1, x2, y1, color);
	DrawLineClipTImage(dest, rect, x1, y2, x2, y2, color);
	DrawLineClipTImage(dest, rect, x1, y1, x1, y2, color);
	DrawLineClipTImage(dest, rect, x2, y1, x2, y2, color);
}

// 0x00430D90
TImage *CropTImage(TImage *image, s4 backgroundValue)
{
	TImage *newImage;
	u2 background = backgroundValue;
	bf found = false;
	s4 right = 0;
	s4 left = image->width;
	s4 height = image->height;
	s4 top = height;
	s4 bottom = 0;
	s4 x;
	s4 y;
	if (image->bitDepth == eImageBitDepthRGB16) {
		RECT rect;
		u2 *pixels = (u2 *)image->buffer;
		for (y = 0; y < height; y++) {
			for (x = 0; x < image->width; x++) {
				if (*pixels++ != background) {
					found = true;
					if (x <= left) left = x;
					if (x >= right) right = x;
					if (y <= top) top = y;
					if (y >= bottom) bottom = y;
				}
			}
		}
		if (!found) {
			FreeTImage(image);
			return 0;
		}
		right++;
		bottom++;
		rect.top = top;
		rect.left = left;
		rect.right = right;
		rect.bottom = bottom;
		newImage = CreateTImage(right - left, bottom - top, eImageBitDepthRGB16, 0);
		BlitTImage(newImage, 0, 0, image, &rect, 0, 0);
	} else if (image->bitDepth == eImageBitDepthIndexed8) {
		RECT rect;
		u1 *pixels = image->buffer;
		for (y = 0; y < height; y++) {
			for (x = 0; x < image->width; x++) {
				if (*pixels++ != background) {
					found = true;
					if (x < left) left = x;
					if (x > right) right = x;
					if (y < top) top = y;
					if (y > bottom) bottom = y;
				}
			}
		}
		if (!found) {
			FreeTImage(image);
			return 0;
		}
		right++;
		bottom++;
		rect.top = top;
		rect.left = left;
		rect.right = right;
		rect.bottom = bottom;
		newImage = CreateTImage(right - left, bottom - top, eImageBitDepthIndexed8, 0);
		BlitTImage(newImage, 0, 0, image, &rect, 0, 0);
		if (image->palette)
			newImage->palette = SharePalette(image->palette);
	} else if (image->bitDepth == eImageBitDepthIndexed4) {
		RECT rect;
		u1 *pixels = image->buffer;
		s4 byteWidth;
		for (y = 0; y < height; y++) {
			byteWidth = image->width / kImagePixelsPerPackedByte;
			for (x = 0; x < byteWidth; x++) {
				if (*pixels++ != background) {
					found = true;
					if (x < left) left = x;
					if (x > right) right = x;
					if (y < top) top = y;
					if (y > bottom) bottom = y;
				}
			}
		}
		if (!found) {
			FreeTImage(image);
			return 0;
		}
		bottom++;
		right = right * kImagePixelsPerPackedByte + kImagePixelsPerPackedByte;
		rect.top = top;
		left *= kImagePixelsPerPackedByte;
		rect.left = left;
		rect.right = right;
		rect.bottom = bottom;
		newImage = CreateTImage(right - left, bottom - top, eImageBitDepthIndexed4, 0);
		BlitTImage(newImage, 0, 0, image, &rect, 0, 0);
		if (image->palette)
			newImage->palette = SharePalette(image->palette);
	} else {
		DebugFatal("Image.cpp", "Unknown image depth %d", image->bitDepth);
	}
	newImage->originalWidth = (u1)image->width;
	newImage->originalHeight = (u1)image->height;
	newImage->xOffset = image->xOffset - left;
	newImage->yOffset = image->yOffset - top;
	newImage->width = right - left;
	newImage->height = bottom - top;
	FreeTImage(image);
	return newImage;
}

// 0x004310C0
void BlitClipTImageShadeToBlackWrapper(TImage *lpTITo, s4 format, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom)
{
	BlitClipTImageShadeToBlack(lpTITo, format, clip, x, y, lpTIFrom);
}

/// #DECOMP RGB565 takes only five green bits here and leaves bit 5 clear.
#define MAKE_RGB565(red, green, blue) ((((red) << kImageChannel5Bits | (green)) << kImageRGB565GreenBits) | (blue))
#define MAKE_RGB555(red, green, blue) ((((red) << kImageChannel5Bits | (green)) << kImageChannel5Bits) | (blue))

// NO_OUT_OF_LINE_COUNTERPART
static inline void BlitTImageShadeToBlack(TImage *lpTITo, s4 toX, s4 toY, TImage *lpTIFrom, tagRECT *rFrom)
{
	if (lpTIFrom == NULL)
		DebugFatal("BlitTImage", "TImage is NULL");
	s4 width, height;
	GET_BLIT_SIZE();
	if (width + toX > lpTITo->width) DebugFatal("BlitTSurface", "Invalid blit, width + toX > lpTITo->width");
	if (height + toY > lpTITo->height) DebugFatal("BlitTSurface", "Invalid blit, height + toY > lpTITo->height");
	if (rFrom && lpTIFrom) {
		if (rFrom->right > lpTIFrom->width) DebugFatal("BlitTImage", "Invalid blit, rFrom->right > lpTIFrom->width");
		if (rFrom->bottom > lpTIFrom->height) DebugFatal("BlitTImage", "Invalid blit, rFrom->bottom > lpTIFrom->height");
	}
	if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthRGB16) {
		u1 *dstRow = lpTITo->buffer + toY * lpTITo->width * (s4)sizeof(u2);
		u1 *srcRow;
		if (rFrom) {
			srcRow = lpTIFrom->buffer + rFrom->top * lpTIFrom->width;
			if (gPixelFormat == eImagePixelFormatRGB565) {
				for (; height > 0; height--) {
					s2 *ptt = (s2 *)(dstRow + toX * (s4)sizeof(u2));
					ch *ptf = (ch *)srcRow + rFrom->left;
					s4 count = width;
					while (count--) {
						s4 pixel = *ptt;
						ch amount = *ptf++;
						*ptt++ = MAKE_RGB565(gFadeSubtractTable[pixel >> kImageRGB565RedShift & kImageChannel5Mask][amount],
							gFadeSubtractTable[pixel >> kImageRGB565GreenUpper5Shift & kImageChannel5Mask][amount],
							gFadeSubtractTable[pixel & kImageChannel5Mask][amount]);
					}
					dstRow += lpTITo->width * (s4)sizeof(u2);
					srcRow += lpTIFrom->width;
				}
			} else {
				for (; height > 0; height--) {
					s2 *ptt = (s2 *)(dstRow + toX * (s4)sizeof(u2));
					ch *ptf = (ch *)srcRow + rFrom->left;
					s4 count = width;
					while (count--) {
						s4 pixel = *ptt;
						ch amount = *ptf++;
						*ptt++ = MAKE_RGB555(gFadeSubtractTable[pixel >> kImageRGB555RedShift & kImageChannel5Mask][amount],
							gFadeSubtractTable[pixel >> kImageRGB555GreenShift & kImageChannel5Mask][amount],
							gFadeSubtractTable[pixel & kImageChannel5Mask][amount]);
					}
					dstRow += lpTITo->width * (s4)sizeof(u2);
					srcRow += lpTIFrom->width;
				}
			}
		} else {
			DebugFatal("BlitTImageShade", "Not yet implemented this blit");
			return;
		}
	} else {
		u1 *dstRow = lpTITo->buffer + toY * lpTITo->width;
		u1 *srcRow;
		if (rFrom) {
			srcRow = lpTIFrom->buffer + rFrom->top * lpTIFrom->width;
			for (; height > 0; height--) {
				u1 *ptt = dstRow + toX;
				u1 *ptf = srcRow + rFrom->left;
				for (s4 count = width; count > 0; count--) {
					*ptt = gRemapToBlackTables[*ptt + *ptf * kImagePaletteEntryCount];
					ptt++;
					ptf++;
				}
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			}
		} else {
			srcRow = lpTIFrom->buffer;
			for (; height > 0; height--) {
				memcpy(dstRow + toX, srcRow, width);
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			}
		}
	}
}

// 0x004310F0
void BlitClipTImageShadeToBlack(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom)
{
	s4 toX, toY;
	RECT rFrom;
	if (IS_BLIT_VISIBLE()) {
		CLIP_BLIT(rFrom);
		BlitTImageShadeToBlack(lpTITo, toX, toY, lpTIFrom, &rFrom);
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void ClearTImageRect(TImage *lpTITo, s4 toX, s4 toY, TImage *lpTIFrom, tagRECT *rFrom)
{
	if (lpTIFrom == NULL)
		DebugFatal("BlitTImage", "TImage is NULL");
	s4 width, height;
	GET_BLIT_SIZE();
	if (width + toX > lpTITo->width) DebugFatal("BlitTSurface", "Invalid blit, width + toX > lpTITo->width");
	if (height + toY > lpTITo->height) DebugFatal("BlitTSurface", "Invalid blit, height + toY > lpTITo->height");
	if (rFrom && lpTIFrom) {
		if (rFrom->right > lpTIFrom->width) DebugFatal("BlitTImage", "Invalid blit, rFrom->right > lpTIFrom->width");
		if (rFrom->bottom > lpTIFrom->height) DebugFatal("BlitTImage", "Invalid blit, rFrom->bottom > lpTIFrom->height");
	}
	if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthRGB16) {
		u2 *ptt = (u2 *)lpTITo->buffer + toY * lpTITo->width;
		if (rFrom) {
			for (; height != 0; height--) {
				memset((u1 *)ptt + toX * (s4)sizeof(u2), 0, width * (s4)sizeof(u2));
				ptt += lpTITo->width;
			}
		} else {
			u1 *ptf = lpTIFrom->buffer;
			for (s4 row = 0; row < height; row++) {
				memset((u1 *)ptt + toX * (s4)sizeof(u2), 0, width * (s4)sizeof(u2));
				ptt += lpTITo->width;
				ptf += lpTIFrom->width;
			}
		}
	} else {
		u1 *ptt = toY * lpTITo->width + lpTITo->buffer;
		if (rFrom) {
			u1 *ptf = rFrom->top * lpTIFrom->width + lpTIFrom->buffer;
			for (s4 row = 0; row < height; row++) {
				memset(ptt + toX, 0, width);
				ptt += lpTITo->width;
				ptf += lpTIFrom->width;
			}
		} else {
			u1 *ptf = lpTIFrom->buffer;
			for (s4 row = 0; row < height; row++) {
				memcpy(ptt + toX, ptf, width);
				ptt += lpTITo->width;
				ptf += lpTIFrom->width;
			}
		}
	}
}

// 0x00431560
void ClearClipTImageUsingSourceBounds(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom)
{
	s4 toX, toY;
	RECT rFrom;
	if (IS_BLIT_VISIBLE()) {
		CLIP_BLIT(rFrom);
		ClearTImageRect(lpTITo, toX, toY, lpTIFrom, &rFrom);
	}
}

// 0x004318A0
void GenerateHalfBrightnessPaletteLookup(u1 *lookup, u1 *palette)
{
	u1 *color = palette;
	for (u4 index = 0; index < kImagePaletteEntryCount; index++, color += kImagePaletteChannels) {
		lookup[index] = RGB24ToPal(color[0] >> kImageHalfBrightnessShift, color[1] >> kImageHalfBrightnessShift, color[2] >> kImageHalfBrightnessShift, palette, false, false, true);
	}
}

// 0x004318F0
void GenerateFadeToBlackPalLookup(u1 *lookup, u1 *palette, u1 steps)
{
	for (u4 index = 0; index < kImagePaletteEntryCount; index++)
		*lookup++ = (u1)index;
	for (u4 step = 1; step < steps; step++) {
		u1 brightness = (u1)(steps - step - 1);
		u1 *color = palette;
		for (u4 index = 0; index < kImagePaletteEntryCount; index++) {
			*lookup++ = RGB24ToPal(brightness * color[0] / steps, brightness * color[1] / steps,
				brightness * color[2] / steps, palette, false, false, true);
			color += kImagePaletteChannels;
		}
	}
}

// 0x004319B0
void GenerateFadeToWhitePalLookup(u1 *lookup, u1 *palette, u1 steps)
{
	for (u4 index = 0; index < kImagePaletteEntryCount; index++)
		*lookup++ = (u1)index;
	for (u4 step = 1; step < steps; step++) {
		u1 *color = palette;
		for (u4 index = 0; index < kImagePaletteEntryCount; index++) {
			u1 red = color[0];
			u1 green = color[1];
			u1 blue = color[2];
			*lookup++ = RGB24ToPal((u1)((kImagePaletteComponentMax - red) * step / steps + red), (u1)((kImagePaletteComponentMax - green) * step / steps + green),
				(u1)((kImagePaletteComponentMax - blue) * step / steps + blue), palette, false, false, true);
			color += kImagePaletteChannels;
		}
	}
}

// 0x00431AA0
void GenerateTintedByPaletteDarkenedPalLookup(u1 *lookup, u1 *palette)
{
	u1 *output = lookup;
	for (s4 row = 0; row < kImagePaletteEntryCount; row++) {
		for (s4 column = 0; column < kImagePaletteEntryCount; column++) {
			*output++ = RGB24ToPal((u1)((palette[column * kImagePaletteChannels] + palette[row * kImagePaletteChannels]) / 2),
				(u1)((palette[row * kImagePaletteChannels + 1] + palette[column * kImagePaletteChannels + 1]) / 2),
				(u1)((palette[column * kImagePaletteChannels + 2] + palette[row * kImagePaletteChannels + 2]) / 2), palette, false, false, true);
		}
	}
	for (u4 index = 0; index < kImagePaletteEntryCount; index++) {
		lookup[index] = (u1)index;
		lookup[index * kImagePaletteEntryCount] = (u1)index;
	}
}

// 0x00431B50
void GenerateTintedByPaletteBrightenedPalLookup(u1 *lookup, u1 *palette)
{
	s4 column;
	s4 row;
	u1 *dest = lookup;
	for (row = 0; row < kImagePaletteEntryCount; row++) {
		for (column = 0; column < kImagePaletteEntryCount; column++) {
			*dest++ = RGB24ToPal(
				(u1)min(palette[column * kImagePaletteChannels] + palette[row * kImagePaletteChannels], kImagePaletteComponentMax),
				(u1)min(palette[column * kImagePaletteChannels + 1] + palette[row * kImagePaletteChannels + 1], kImagePaletteComponentMax),
				(u1)min(palette[column * kImagePaletteChannels + 2] + palette[row * kImagePaletteChannels + 2], kImagePaletteComponentMax),
				palette, false, false, true);
		}
	}
}

// 0x00431C40
u1 RGB24ToPal(u1 red, u1 green, u1 blue, u1 *palette,
	bf includeFirst, bf includeSecond, bf includeReservedTail)
{
	u1 *entry = palette;
	s4 bestDistanceSquared = 0x8000000;
	u1 start = 0;
	if (!includeFirst) {
		start = 1;
		entry += kImagePaletteChannels;
	}
	if (!includeSecond) {
		start++;
		entry += kImagePaletteChannels;
	}
	u1 bestIndex = start;
	u4 end = includeReservedTail ? kImagePaletteEntryCount : kImagePaletteSearchEnd;
	for (u4 index = start; index < end; index++) {
		u1 r = *entry++;
		u1 g = *entry++;
		u1 b = *entry++;
		s4 dr = red - r;
		s4 dg = green - g;
		s4 db = blue - b;
		s4 distanceSquared = dr * dr + dg * dg + db * db;
		if (distanceSquared < bestDistanceSquared) {
			bestDistanceSquared = distanceSquared;
			bestIndex = (u1)index;
		}
	}
	return bestIndex;
}

// 0x00431D50
void BMPPaletteToPalette(const ch *filename, u4 width, u4 height, u1 *palette,
	u1 *pixels, bf reservedTail, bf skipFirstTwo)
{
	u1 lookup[kImagePaletteEntryCount];
	u1 bmpPalette[sizeof(lookup) * sizeof(RGBQUAD)];
	u4 count = reservedTail ? kImagePaletteSearchEnd : sizeof(lookup);
	u4 index;
	GetPaletteFromBMP(filename, bmpPalette);
	for (index = 0; index < sizeof(lookup); index++)
		lookup[index] = (u1)index;
	for (index = skipFirstTwo ? 2 : 0; index < count; index++) {
		lookup[index] = RGB24ToPal(bmpPalette[index * sizeof(RGBQUAD) + 2] >> kImageRGB8ToPaletteShift, bmpPalette[index * sizeof(RGBQUAD) + 1] >> kImageRGB8ToPaletteShift,
			bmpPalette[index * sizeof(RGBQUAD)] >> kImageRGB8ToPaletteShift, palette, !skipFirstTwo, !skipFirstTwo, !reservedTail);
	}
	for (u4 row = 0; row < height; row++) {
		for (u4 column = 0; column < width; column++) {
			*pixels = lookup[*pixels];
			pixels++;
		}
	}
}

// 0x00431E40
void BlitFontChar(TImage *dest, s4 x, s4 y, TImage *source, u1 color8, u2 color16)
{
	if (source->bitDepth != eImageBitDepthIndexed8)
		DebugFatal("BlitFontChar", "Source image is not 8-bit");
	/// #BUG A glyph that ends at the last column is not drawn; the last row is allowed.
	if (x + source->width < dest->width && y + source->height <= dest->height) {
		if (dest->bitDepth == eImageBitDepthRGB16) {
			u2 *dst16 = (u2 *)dest->buffer + (y * dest->width + x);
			u1 *src = source->buffer;
			for (s4 row = 0; row < source->height; row++) {
				for (s4 col = 0; col < source->width; col++) {
					if (*src++) *dst16 = color16;
					dst16++;
				}
				dst16 += dest->width - source->width;
			}
		} else if (dest->bitDepth == eImageBitDepthIndexed8) {
			u1 *dst8 = y * dest->width + dest->buffer + x;
			u1 *src = source->buffer;
			for (s4 row = 0; row < source->height; row++) {
				for (s4 col = 0; col < source->width; col++) {
					if (*src++) *dst8 = color8;
					dst8++;
				}
				dst8 += dest->width - source->width;
			}
		}
	}
}

// 0x00431F50
void BlitFontCharPal(TImage *dest, s4 x, s4 y, TImage *source, u2 *palette)
{
	if (source->bitDepth != eImageBitDepthIndexed8)
		DebugFatal("BlitFontChar", "Source image is not 8-bit");
	/// #BUG A glyph that ends at the last column is not drawn; the last row is allowed.
	if (x + source->width >= dest->width)
		return;
	if (y + source->height > dest->height)
		return;
	if (dest->bitDepth == eImageBitDepthRGB16) {
		u2 *dst16 = (u2 *)dest->buffer + (y * dest->width + x);
		u1 *src = source->buffer;
		for (s4 row = 0; row < source->height; row++) {
			for (s4 col = 0; col < source->width; col++) {
				palette[0] = *dst16;
				*dst16++ = palette[*src++];
			}
			dst16 += dest->width - source->width;
		}
	} else if (dest->bitDepth == eImageBitDepthIndexed8) {
		u1 *dst8 = dest->buffer + y * dest->width + x;
		u1 *src = source->buffer;
		for (s4 row = 0; row < source->height; row++) {
			for (s4 col = 0; col < source->width; col++) {
				((u1 *)palette)[0] = *dst8;
				*dst8++ = ((u1 *)palette)[*src++];
			}
			dst8 += dest->width - source->width;
		}
	}
}

// 0x00432060
void BlitFontCharRGB(TImage *dest, s4 x, s4 y, TImage *source, u1 color8, u2 color16, u1 weight)
{
	if (source->bitDepth != eImageBitDepthIndexed8)
		DebugFatal("BlitFontChar", "Source image is not 8-bit");
	if (dest->bitDepth == eImageBitDepthRGB16) {
		u2 *dst = (u2 *)dest->buffer + x + dest->width * y;
		u1 *src = source->buffer;
		u1 inverse = (u1)(kFontBlendWeightOne - weight);
		/// #BUG No destination bounds check, unlike BlitFontChar.
		for (s4 row = 0; row < source->height; row++) {
			for (s4 col = 0; col < source->width; col++) {
				if (*src++) {
					s4 red, green, blue;
					if (gPixelFormat == eImagePixelFormatRGB565) {
						red = ((weight * (color16 & kImageRGB565RedMask) + inverse * (*dst & kImageRGB565RedMask)) / kFontBlendWeightOne) & kImageRGB565RedMask;
						green = ((weight * (color16 & kImageRGB565GreenMask) + inverse * (*dst & kImageRGB565GreenMask)) / kFontBlendWeightOne) & kImageRGB565GreenMask;
						blue = ((weight * (color16 & kImageChannel5Mask) + inverse * (*dst & kImageChannel5Mask)) / kFontBlendWeightOne) & kImageChannel5Mask;
					} else {
						red = ((weight * (color16 & kImageRGB555RedMask) + inverse * (*dst & kImageRGB555RedMask)) / kFontBlendWeightOne) & kImageRGB555RedMask;
						green = ((weight * (color16 & kImageRGB555GreenMask) + inverse * (*dst & kImageRGB555GreenMask)) / kFontBlendWeightOne) & kImageRGB555GreenMask;
						blue = ((weight * (color16 & kImageChannel5Mask) + inverse * (*dst & kImageChannel5Mask)) / kFontBlendWeightOne) & kImageChannel5Mask;
					}
					*dst = (u2)(red | green | blue);
				}
				dst++;
			}
			dst += dest->width - source->width;
		}
	} else if (dest->bitDepth == eImageBitDepthIndexed8) {
		u1 *dst = dest->buffer + x + dest->width * y;
		u1 *src = source->buffer;
		for (s4 row = 0; row < source->height; row++) {
			for (s4 col = 0; col < source->width; col++) {
				if (*src++) *dst = color8;
				dst++;
			}
			dst += dest->width - source->width;
		}
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void BlitTImageCopy(TImage *lpTITo, s4 toX, s4 toY, TImage *lpTIFrom, tagRECT *rFrom)
{
	if (lpTIFrom == NULL)
		DebugFatal("BlitTImage", "TImage is NULL");
	s4 width, height;
	GET_BLIT_SIZE();
	if (width + toX > lpTITo->width) DebugFatal("BlitTSurface", "Invalid blit, width + toX > lpTITo->width");
	if (height + toY > lpTITo->height) DebugFatal("BlitTSurface", "Invalid blit, height + toY > lpTITo->height");
	if (rFrom && lpTIFrom) {
		if (rFrom->right > lpTIFrom->width) DebugFatal("BlitTImage", "Invalid blit, rFrom->right > lpTIFrom->width");
		if (rFrom->bottom > lpTIFrom->height) DebugFatal("BlitTImage", "Invalid blit, rFrom->bottom > lpTIFrom->height");
	}
	if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthRGB16) {
		DebugFatal("BlitTImageCopy", "Not implemented this blit");
		return;
	}
	if (lpTIFrom->bitDepth == eImageBitDepthRGB16 && lpTITo->bitDepth == eImageBitDepthRGB16) {
		u2 *ptt = (u2 *)lpTITo->buffer + toY * lpTITo->width;
		u2 *ptf;
		if (rFrom) {
			ptf = (u2 *)lpTIFrom->buffer + rFrom->top * lpTIFrom->width;
			while (height != 0) {
				memcpy((u1 *)ptt + toX * (s4)sizeof(u2), ptf + rFrom->left, width * (s4)sizeof(u2));
				ptt += lpTITo->width;
				ptf += lpTIFrom->width;
				height--;
			}
		} else {
			ptf = (u2 *)lpTIFrom->buffer;
			while (height != 0) {
				memcpy((u1 *)ptt + toX * (s4)sizeof(u2), ptf, width * (s4)sizeof(u2));
				ptt += lpTITo->width;
				ptf += lpTIFrom->width;
				height--;
			}
		}
	} else if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthIndexed8) {
		u1 *ptt = toY * lpTITo->width + lpTITo->buffer;
		u1 *ptf;
		if (rFrom) {
			ptf = rFrom->top * lpTIFrom->width + lpTIFrom->buffer;
			while (height != 0) {
				memcpy(ptt + toX, ptf + rFrom->left, width);
				ptt += lpTITo->width;
				ptf += lpTIFrom->width;
				height--;
			}
		} else {
			ptf = lpTIFrom->buffer;
			while (height != 0) {
				memcpy(ptt + toX, ptf, width);
				ptt += lpTITo->width;
				ptf += lpTIFrom->width;
				height--;
			}
		}
	} else {
		DebugFatal("BlitTImage", "Invalid blit from 16-bit to 8-bit TImage (2)");
	}
}

// 0x004322D0
void BlitClipTImageCopy(TImage *lpTITo, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom)
{
	s4 toX, toY;
	RECT rFrom;
	if (IS_BLIT_VISIBLE()) {
		CLIP_BLIT(rFrom);
		BlitTImageCopy(lpTITo, toX, toY, lpTIFrom, &rFrom);
	}
}

// 0x004326B0
void BlitClipTImageColoured(TImage *lpTITo, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom, s4 preserveZero)
{
	s4 toX, toY;
	RECT region;

	if (IS_BLIT_VISIBLE()) {
		CLIP_BLIT(region);
		RECT *rFrom = &region;
		if (lpTIFrom == NULL)
			DebugFatal("BlitTImage", "TImage is NULL");
		s4 width, height;
		GET_BLIT_SIZE();
		if (width + toX > lpTITo->width) DebugFatal("BlitTSurface", "Invalid blit");
		if (height + toY > lpTITo->height) DebugFatal("BlitTSurface", "Invalid blit");
		if (rFrom && lpTIFrom) {
			if (rFrom->right > lpTIFrom->width) DebugFatal("BlitTImage", "Invalid blit");
			if (rFrom->bottom > lpTIFrom->height) DebugFatal("BlitTImage", "Invalid blit");
		}
		if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthRGB16) {
			if (!lpTIFrom->palette)
				DebugFatal("BlitTImage", "No palette on 8-bit TImage");
			u2 *dstRow = (u2 *)lpTITo->buffer + lpTITo->width * toY;
			if (rFrom) {
				u1 *srcRow = lpTIFrom->buffer + lpTIFrom->width * rFrom->top;
				if (gPixelFormat == eImagePixelFormatRGB565) {
					if (preserveZero) {
						for (u4 row = height; row; row--) {
							u2 *ptt = dstRow + toX;
							u1 *ptf = srcRow + rFrom->left;
							s4 count = width;
							while (count--) {
								((u2 *)lpTIFrom->palette->data)[1] = (u2)(((u2)gPixelBlendMask >> kImageHalfBrightnessShift) & (*ptt >> kImageHalfBrightnessShift));
								if (*ptf) {
									u2 brightness = ((u2 *)lpTIFrom->palette->data)[*ptf] & kImageChannel5Mask;
									brightness += (((u2 *)lpTIFrom->palette->data)[*ptf] >> kImageRGB565GreenUpper5Shift) & kImageChannel5Mask;
									brightness += ((u2 *)lpTIFrom->palette->data)[*ptf] >> kImageRGB565RedShift;
									brightness /= kImageColouredBrightnessDivisor;
									brightness += kImageColouredBrightnessBias;
									*ptt = (u2)MAKE_RGB565(brightness, brightness, brightness);
								}
								ptt++;
								ptf++;
							}
							dstRow += lpTITo->width;
							srcRow += lpTIFrom->width;
						}
					} else {
						for (u4 row = height; row; row--) {
							u2 *ptt = dstRow + toX;
							u1 *ptf = srcRow + rFrom->left;
							s4 count = width;
							while (count--) {
								u2 brightness = ((u2 *)lpTIFrom->palette->data)[*ptf] & kImageChannel5Mask;
								brightness += (((u2 *)lpTIFrom->palette->data)[*ptf] >> kImageRGB565GreenUpper5Shift) & kImageChannel5Mask;
								brightness += ((u2 *)lpTIFrom->palette->data)[*ptf] >> kImageRGB565RedShift;
								brightness /= kImageColouredBrightnessDivisor;
								brightness += kImageColouredBrightnessBias;
								*ptt = (u2)MAKE_RGB565(brightness, brightness, brightness);
								ptt++;
								ptf++;
							}
							dstRow += lpTITo->width;
							srcRow += lpTIFrom->width;
						}
					}
				} else {
					if (preserveZero) {
						for (u4 row = height; row; row--) {
							u2 *ptt = dstRow + toX;
							u1 *ptf = srcRow + rFrom->left;
							s4 count = width;
							while (count--) {
								((u2 *)lpTIFrom->palette->data)[1] = (u2)(((u2)gPixelBlendMask >> kImageHalfBrightnessShift) & (*ptt >> kImageHalfBrightnessShift));
								if (*ptf) {
									u2 brightness = ((u2 *)lpTIFrom->palette->data)[*ptf] & kImageChannel5Mask;
									brightness += (((u2 *)lpTIFrom->palette->data)[*ptf] >> kImageRGB555GreenShift) & kImageChannel5Mask;
									brightness += (((u2 *)lpTIFrom->palette->data)[*ptf] >> kImageRGB555RedShift) & kImageChannel5Mask;
									brightness /= kImageColouredBrightnessDivisor;
									brightness += kImageColouredBrightnessBias;
									*ptt = (u2)MAKE_RGB555(brightness, brightness, brightness);
								}
								ptt++;
								ptf++;
							}
							dstRow += lpTITo->width;
							srcRow += lpTIFrom->width;
						}
					} else {
						for (u4 row = height; row; row--) {
							u2 *ptt = dstRow + toX;
							u1 *ptf = srcRow + rFrom->left;
							s4 count = width;
							while (count--) {
								u2 brightness = ((u2 *)lpTIFrom->palette->data)[*ptf] & kImageChannel5Mask;
								brightness += (((u2 *)lpTIFrom->palette->data)[*ptf] >> kImageRGB555GreenShift) & kImageChannel5Mask;
								brightness += (((u2 *)lpTIFrom->palette->data)[*ptf] >> kImageRGB555RedShift) & kImageChannel5Mask;
								brightness /= kImageColouredBrightnessDivisor;
								brightness += kImageColouredBrightnessBias;
								*ptt = (u2)MAKE_RGB555(brightness, brightness, brightness);
								ptt++;
								ptf++;
							}
							dstRow += lpTITo->width;
							srcRow += lpTIFrom->width;
						}
					}
				}
			} else {
				DebugFatal("BlitTImage", "Not yet implemented this blit");
				return;
			}
		} else if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthIndexed8) {
			u1 *dstRow = lpTITo->buffer + lpTITo->width * toY;
			u1 *srcRow;
			if (rFrom) {
				srcRow = lpTIFrom->buffer + lpTIFrom->width * rFrom->top;
				if (preserveZero) {
					for (u4 row = height; row; row--) {
						u1 *ptt = dstRow + toX;
						u1 *ptf = srcRow + rFrom->left;
						s4 count = width;
						while (count--) {
							gClosestPalette[0] = *ptt;
							*ptt++ = gClosestPalette[*ptf++];
						}
						dstRow += lpTITo->width;
						srcRow += lpTIFrom->width;
					}
				} else {
					for (u4 row = height; row; row--) {
						u1 *ptt = dstRow + toX;
						u1 *ptf = srcRow + rFrom->left;
						s4 count = width;
						while (count--)
							*ptt++ = gClosestPalette[*ptf++];
						dstRow += lpTITo->width;
						srcRow += lpTIFrom->width;
					}
				}
			} else {
				srcRow = lpTIFrom->buffer;
				for (s4 row = height; row > 0; row--) {
					memcpy(dstRow + toX, srcRow, width);
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				}
			}
		} else {
			DebugFatal("BlitClipTImageColoured", "Invalid blit");
		}
	}
}

// 0x00432D80
void BlitClipTImageShadeToBlackMasked(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom, TImage *shade)
{
	s4 toX, toY;
	RECT region;
	u1 *level;
	u1 amount;

	if (IS_BLIT_VISIBLE()) {
		CLIP_BLIT(region);
		RECT *rFrom = &region;
		if (lpTIFrom == NULL)
			DebugFatal("BlitTImage", "TImage is NULL");
		s4 width, height;
		GET_BLIT_SIZE();
		if (width + toX > lpTITo->width) DebugFatal("BlitTSurface", "Invalid blit");
		if (height + toY > lpTITo->height) DebugFatal("BlitTSurface", "Invalid blit");
		if (rFrom && lpTIFrom) {
			if (rFrom->right > lpTIFrom->width) DebugFatal("BlitTImage", "Invalid blit");
			if (rFrom->bottom > lpTIFrom->height) DebugFatal("BlitTImage", "Invalid blit");
		}
		if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthRGB16) {
			u2 *dstRow = (u2 *)lpTITo->buffer + lpTITo->width * toY;
			if (rFrom) {
				u1 *srcRow = lpTIFrom->buffer + lpTIFrom->width * rFrom->top;
				u1 *shadeRow = shade->buffer + shade->width * rFrom->top;
				if (gPixelFormat == eImagePixelFormatRGB565) {
					for (s4 row = height; row > 0; row--) {
						u2 *ptt = dstRow + toX;
						u1 *ptf = srcRow + rFrom->left;
						level = shadeRow + rFrom->left;
						for (s4 count = width; count != 0; count--) {
							amount = *level++;
							if (*ptf) {
								/// #BUG Clears green bit 5 even when the amount is zero.
								*ptt = MAKE_RGB565(max((*ptt >> kImageRGB565RedShift) - amount, 0),
									max(((*ptt >> kImageRGB565GreenUpper5Shift) & kImageChannel5Mask) - amount, 0),
									max((*ptt & kImageChannel5Mask) - amount, 0));
							}
							ptf++;
							ptt++;
						}
						dstRow += lpTITo->width;
						srcRow += lpTIFrom->width;
						shadeRow += shade->width;
					}
				} else {
					for (s4 row = height; row > 0; row--) {
						u1 *ptf = srcRow + rFrom->left;
						u2 *ptt = dstRow + toX;
						level = shadeRow + rFrom->left;
						if (ptf > lpTIFrom->buffer + lpTIFrom->height * lpTIFrom->width)
							DebugFatal("BlitTSurface", "Invalid blit");
						if (ptt > (u2 *)lpTITo->buffer + lpTITo->width * lpTITo->height)
							DebugFatal("BlitTSurface", "Invalid blit");
						for (s4 count = width; count != 0; count--) {
							amount = *level++;
							if (*ptf) {
								*ptt = MAKE_RGB555(max(((*ptt >> kImageRGB555RedShift) & kImageChannel5Mask) - amount, 0),
									max(((*ptt >> kImageRGB555GreenShift) & kImageChannel5Mask) - amount, 0),
									max((*ptt & kImageChannel5Mask) - amount, 0));
							}
							ptf++;
							ptt++;
						}
						dstRow += lpTITo->width;
						srcRow += lpTIFrom->width;
						shadeRow += shade->width;
					}
				}
			} else {
				DebugFatal("BlitTImageShade", "Not yet implemented this blit");
			}
		} else {
			u1 *dstRow = lpTITo->buffer + lpTITo->width * toY;
			if (rFrom) {
				u1 *srcRow = lpTIFrom->buffer + lpTIFrom->width * rFrom->top;
				u1 *shadeRow = shade->buffer + shade->width * rFrom->top;
				for (s4 row = height; row > 0; row--) {
					u1 *level = shadeRow + rFrom->left;
					u1 *ptf = srcRow + rFrom->left;
					u1 *ptt = dstRow + toX;
					for (s4 count = width; count > 0; count--) {
						u1 amount = *level;
						if (*ptf) {
							if (*ptf == 1) amount = 1;
							*ptt = gRemapToBlackTables[*ptt + amount * kImagePaletteEntryCount];
						}
						ptf++;
						level++;
						ptt++;
					}
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
					shadeRow += shade->width;
				}
			} else {
				u1 *srcRow = lpTIFrom->buffer;
				for (s4 row = height; row > 0; row--) {
					memcpy(dstRow + toX, srcRow, width);
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				}
			}
		}
	}
}

// 0x00433340
void BlitClipTImageShadeToWhite(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom)
{
	s4 toX, toY;
	RECT region;
	if (IS_BLIT_VISIBLE()) {
		CLIP_BLIT(region);
		RECT *rFrom = &region;
		s4 count;
		s2 *ptt;
		u1 *ptf;
		u1 amount;
		if (lpTIFrom == NULL)
			DebugFatal("BlitTImage", "TImage is NULL");
		s4 width, height;
		GET_BLIT_SIZE();
		if (width + toX > lpTITo->width) DebugFatal("BlitTSurface", "Invalid blit");
		if (height + toY > lpTITo->height) DebugFatal("BlitTSurface", "Invalid blit");
		if (rFrom != NULL && lpTIFrom != NULL) {
			if (rFrom->right > lpTIFrom->width) DebugFatal("BlitTImage", "Invalid blit");
			if (rFrom->bottom > lpTIFrom->height) DebugFatal("BlitTImage", "Invalid blit");
		}
		if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthRGB16) {
			s2 *dstRow = (s2 *)lpTITo->buffer + toY * lpTITo->width;
			u1 *srcRow;
			if (rFrom != NULL) {
				srcRow = lpTIFrom->buffer + rFrom->top * lpTIFrom->width;
				if (gPixelFormat == eImagePixelFormatRGB565) {
					for (; height > 0; height--) {
						ptt = dstRow + toX;
						ptf = srcRow + rFrom->left;
						for (count = width; count != 0; count--) {
							amount = *ptf++;
							*ptt = MAKE_RGB565(gFadeAddTable[*ptt >> kImageRGB565RedShift & kImageChannel5Mask][amount],
								gFadeAddTable[*ptt >> kImageRGB565GreenUpper5Shift & kImageChannel5Mask][amount],
								gFadeAddTable[*ptt & kImageChannel5Mask][amount]);
							ptt++;
						}
						dstRow += lpTITo->width;
						srcRow += lpTIFrom->width;
					}
				} else {
					for (; height > 0; height--) {
						ptt = dstRow + toX;
						ptf = srcRow + rFrom->left;
						for (count = width; count != 0; count--) {
							amount = *ptf++;
							s4 red = min(((*ptt >> kImageRGB555RedShift) & kImageChannel5Mask) + amount, kImageChannel5Max);
							s4 green = min(((*ptt >> kImageRGB555GreenShift) & kImageChannel5Mask) + amount, kImageChannel5Max);
							s4 blue = min((*ptt & kImageChannel5Mask) + amount, kImageChannel5Max);
							*ptt = MAKE_RGB555(red, green, blue);
							ptt++;
						}
						dstRow += lpTITo->width;
						srcRow += lpTIFrom->width;
					}
				}
			} else {
				DebugFatal("BlitTImageShade", "Not yet implemented this blit");
				return;
			}
		} else {
			u1 *dstRow = lpTITo->buffer + toY * lpTITo->width;
			u1 *srcRow;
			if (rFrom != NULL) {
				srcRow = lpTIFrom->buffer + rFrom->top * lpTIFrom->width;
				for (; height > 0; height--) {
					ptf = srcRow + rFrom->left;
					u1 *ptt = dstRow + toX;
					for (count = width; count > 0; count--) {
						*ptt = gRemapToWhiteTables[(*ptf << kImagePaletteIndexBits) + *ptt];
						ptf++;
						ptt++;
					}
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				}
			} else {
				srcRow = lpTIFrom->buffer;
				for (; height > 0; height--) {
					memcpy(dstRow + toX, srcRow, width);
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				}
			}
		}
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void BlitTImageShadeToRedOrWhite(TImage *lpTITo, s4 toX, s4 toY, TImage *lpTIFrom, tagRECT *rFrom)
{
	u1 amount;
	if (lpTIFrom == NULL)
		DebugFatal("BlitTImage", "TImage is NULL");
	s4 width, height;
	GET_BLIT_SIZE();
	if (width + toX > lpTITo->width) DebugFatal("BlitTSurface", "Invalid blit");
	if (height + toY > lpTITo->height) DebugFatal("BlitTSurface", "Invalid blit");
	if (rFrom && lpTIFrom) {
		if (rFrom->right > lpTIFrom->width) DebugFatal("BlitTImage", "Invalid blit");
		if (rFrom->bottom > lpTIFrom->height) DebugFatal("BlitTImage", "Invalid blit");
	}
	if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthRGB16) {
		s2 *dstRow = (s2 *)lpTITo->buffer + lpTITo->width * toY;
		if (rFrom) {
			u1 *srcRow = lpTIFrom->buffer + lpTIFrom->width * rFrom->top;
			if (gPixelFormat == eImagePixelFormatRGB565) {
				for (; height > 0; height--) {
					s2 *ptt = dstRow + toX;
					u1 *ptf = srcRow + rFrom->left;
					s4 count = width;
					while (count--) {
						s4 pixel = *ptt;
						amount = *ptf++;
						*ptt++ = MAKE_RGB565(min(((pixel >> kImageRGB565RedShift) & kImageChannel5Mask) + amount, kImageChannel5Max),
							max(((pixel >> kImageRGB565GreenUpper5Shift) & kImageChannel5Mask) - amount, 0),
							max((pixel & kImageChannel5Mask) - amount, 0));
					}
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				}
			} else {
				for (; height > 0; height--) {
					s2 *ptt = dstRow + toX;
					u1 *ptf = srcRow + rFrom->left;
					s4 count = width;
					while (count--) {
						s4 pixel = *ptt;
						amount = *ptf++;
						/// #BUG RGB555 raises all three channels; RGB565 lowers green and blue above.
						*ptt++ = MAKE_RGB555(min(((pixel >> kImageRGB555RedShift) & kImageChannel5Mask) + amount, kImageChannel5Max),
							min(((pixel >> kImageRGB555GreenShift) & kImageChannel5Mask) + amount, kImageChannel5Max),
							min((pixel & kImageChannel5Mask) + amount, kImageChannel5Max));
					}
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				}
			}
		} else {
			DebugFatal("BlitTImageShade", "Not yet implemented this blit");
			return;
		}
	} else {
		u1 *dstRow = lpTITo->buffer + lpTITo->width * toY;
		u1 *srcRow;
		if (rFrom) {
			srcRow = lpTIFrom->buffer + lpTIFrom->width * rFrom->top;
			for (; height > 0; height--) {
				u1 *ptf = srcRow + rFrom->left;
				u1 *ptt = dstRow + toX;
				for (s4 count = width; count > 0; count--) {
					*ptt = gRemapToWhiteTables[(*ptf << kImagePaletteIndexBits) + *ptt];
					ptf++;
					ptt++;
				}
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			}
		} else {
			srcRow = lpTIFrom->buffer;
			for (; height > 0; height--) {
				memcpy(dstRow + toX, srcRow, width);
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			}
		}
	}
}

// 0x004337D0
void BlitClipTImageShadeToRedOrWhite(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom)
{
	s4 toX, toY;
	RECT rFrom;
	if (IS_BLIT_VISIBLE()) {
		CLIP_BLIT(rFrom);
		BlitTImageShadeToRedOrWhite(lpTITo, toX, toY, lpTIFrom, &rFrom);
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void BlitTImageShadeToGreenOrWhite(TImage *lpTITo, s4 toX, s4 toY, TImage *lpTIFrom, tagRECT *rFrom)
{
	u1 amount;
	if (lpTIFrom == NULL)
		DebugFatal("BlitTImage", "TImage is NULL");
	s4 width, height;
	GET_BLIT_SIZE();
	if (width + toX > lpTITo->width) DebugFatal("BlitTSurface", "Invalid blit");
	if (height + toY > lpTITo->height) DebugFatal("BlitTSurface", "Invalid blit");
	if (rFrom && lpTIFrom) {
		if (rFrom->right > lpTIFrom->width) DebugFatal("BlitTImage", "Invalid blit");
		if (rFrom->bottom > lpTIFrom->height) DebugFatal("BlitTImage", "Invalid blit");
	}
	if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthRGB16) {
		s2 *dstRow = (s2 *)lpTITo->buffer + lpTITo->width * toY;
		if (rFrom) {
			u1 *srcRow = lpTIFrom->buffer + lpTIFrom->width * rFrom->top;
			if (gPixelFormat == eImagePixelFormatRGB565) {
				for (; height > 0; height--) {
					s2 *ptt = dstRow + toX;
					u1 *ptf = srcRow + rFrom->left;
					s4 count = width;
					while (count--) {
						s2 pixel = *ptt;
						amount = *ptf++;
						/// #BUG RGB565 keeps blue; RGB555 lowers it below.
						*ptt++ = MAKE_RGB565(max(((pixel >> kImageRGB565RedShift) & kImageChannel5Mask) - amount, 0),
							min(((pixel >> kImageRGB565GreenUpper5Shift) & kImageChannel5Mask) + amount, kImageChannel5Max),
							pixel & kImageChannel5Mask);
					}
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				}
			} else {
				for (; height > 0; height--) {
					s2 *ptt = dstRow + toX;
					u1 *ptf = srcRow + rFrom->left;
					s4 count = width;
					while (count--) {
						s4 pixel = *ptt;
						amount = *ptf++;
						*ptt++ = MAKE_RGB555(max(((pixel >> kImageRGB555RedShift) & kImageChannel5Mask) - amount, 0),
							min(((pixel >> kImageRGB555GreenShift) & kImageChannel5Mask) + amount, kImageChannel5Max),
							max((pixel & kImageChannel5Mask) - amount, 0));
					}
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				}
			}
		} else {
			DebugFatal("BlitTImageShade", "Not yet implemented this blit");
			return;
		}
	} else {
		u1 *dstRow = lpTITo->buffer + lpTITo->width * toY;
		u1 *srcRow;
		if (rFrom) {
			srcRow = lpTIFrom->buffer + lpTIFrom->width * rFrom->top;
			for (; height > 0; height--) {
				u1 *ptf = srcRow + rFrom->left;
				u1 *ptt = dstRow + toX;
				for (s4 count = width; count > 0; count--) {
					*ptt = gRemapToWhiteTables[(*ptf << kImagePaletteIndexBits) + *ptt];
					ptf++;
					ptt++;
				}
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			}
		} else {
			srcRow = lpTIFrom->buffer;
			for (; height > 0; height--) {
				memcpy(dstRow + toX, srcRow, width);
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			}
		}
	}
}

// 0x00433C50
void BlitClipTImageShadeToGreenOrWhite(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom)
{
	s4 toX, toY;
	RECT rFrom;
	if (IS_BLIT_VISIBLE()) {
		CLIP_BLIT(rFrom);
		BlitTImageShadeToGreenOrWhite(lpTITo, toX, toY, lpTIFrom, &rFrom);
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline s4 AverageChannel(s2 destinationPixel, u2 sourcePixel, s4 mask)
{
	return ((destinationPixel & mask) + (sourcePixel & mask)) / 2 & mask;
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void BlitTImageAverageBlend(TImage *lpTITo, s4 toX, s4 toY, TImage *lpTIFrom, tagRECT *rFrom)
{
	u1 *ptf;
	if (lpTIFrom == NULL)
		DebugFatal("BlitTImage", "TImage is NULL");
	s4 width, height;
	GET_BLIT_SIZE();
	if (width + toX > lpTITo->width) DebugFatal("BlitTSurface", "Invalid blit");
	if (height + toY > lpTITo->height) DebugFatal("BlitTSurface", "Invalid blit");
	if (rFrom && lpTIFrom) {
		if (rFrom->right > lpTIFrom->width) DebugFatal("BlitTImage", "Invalid blit");
		if (rFrom->bottom > lpTIFrom->height) DebugFatal("BlitTImage", "Invalid blit");
	}
	if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthRGB16) {
		u2 *dstRow = (u2 *)lpTITo->buffer + lpTITo->width * toY;
		if (rFrom) {
			u1 *srcRow = lpTIFrom->buffer + lpTIFrom->width * rFrom->top;
			if (gPixelFormat == eImagePixelFormatRGB565) {
				for (; height > 0; height--) {
					u2 *ptt = dstRow + toX;
					ptf = srcRow + rFrom->left;
					s4 count = width;
					while (count--) {
						if (*ptf) {
							u2 color = ((u2 *)lpTIFrom->palette->data)[*ptf];
							s2 pixel = *ptt;
							s4 red = AverageChannel(pixel, color, kImageRGB565RedMask);
							s4 green = AverageChannel(pixel, color, kImageRGB565GreenMask);
							s4 blue = AverageChannel(pixel, color, kImageChannel5Mask);
							*ptt = red | green | blue;
						}
						ptt++;
						ptf++;
					}
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				}
			} else {
				for (; height > 0; height--) {
					u2 *ptt = dstRow + toX;
					ptf = srcRow + rFrom->left;
					s4 count = width;
					while (count--) {
						if (*ptf) {
							u2 color = ((u2 *)lpTIFrom->palette->data)[*ptf];
							/// #TODO Did both pixel formats read pixel only for red, as in BlitTImageAdditiveBlend? That form scores 99.69 here.
							s2 pixel = *ptt;
							s4 red = AverageChannel(pixel, color, kImageRGB555RedMask);
							s4 green = AverageChannel(*ptt, color, kImageRGB555GreenMask);
							s4 blue = AverageChannel(*ptt, color, kImageChannel5Mask);
							*ptt = red | green | blue;
						}
						ptt++;
						ptf++;
					}
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				}
			}
		} else {
			DebugFatal("BlitTImageShade", "Not yet implemented this blit");
			return;
		}
	} else {
		u1 *dstRow = lpTITo->buffer + lpTITo->width * toY;
		u1 *srcRow;
		if (rFrom) {
			srcRow = lpTIFrom->buffer + lpTIFrom->width * rFrom->top;
			for (; height > 0; height--) {
				u1 *ptt = dstRow + toX;
				u1 *ptf = srcRow + rFrom->left;
				for (s4 count = width; count > 0; count--) {
					gWorkingPalette[0] = *ptt;
					*ptt = gRemapToTintedDarkenedTables[(gWorkingPalette[*ptf] << kImagePaletteIndexBits) + *ptt];
					ptt++;
					ptf++;
				}
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			}
		} else {
			srcRow = lpTIFrom->buffer;
			for (; height > 0; height--) {
				memcpy(dstRow + toX, srcRow, width);
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			}
		}
	}
}

// 0x004340E0
void BlitClipTImageAverageBlend(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom)
{
	s4 toX, toY;
	RECT rFrom;
	if (IS_BLIT_VISIBLE()) {
		CLIP_BLIT(rFrom);
		BlitTImageAverageBlend(lpTITo, toX, toY, lpTIFrom, &rFrom);
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void BlitTImageShadowMasked(TImage *lpTITo, s4 toX, s4 toY, TImage *lpTIFrom, tagRECT *rFrom)
{
	if (lpTIFrom == NULL)
		DebugFatal("BlitTImage", "TImage is NULL");
	s4 width, height;
	GET_BLIT_SIZE();
	if (width + toX > lpTITo->width) DebugFatal("BlitTSurface", "Invalid blit");
	if (height + toY > lpTITo->height) DebugFatal("BlitTSurface", "Invalid blit");
	if (rFrom && lpTIFrom) {
		if (rFrom->right > lpTIFrom->width) DebugFatal("BlitTImage", "Invalid blit");
		if (rFrom->bottom > lpTIFrom->height) DebugFatal("BlitTImage", "Invalid blit");
	}
	if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthRGB16) {
		u1 *dstRow = lpTITo->buffer + toY * lpTITo->width * (s4)sizeof(u2);
		u1 *srcRow;
		if (rFrom) {
			srcRow = lpTIFrom->buffer + rFrom->top * lpTIFrom->width;
			for (; height > 0; height--) {
				u2 *ptt = (u2 *)(dstRow + toX * (s4)sizeof(u2));
				u1 *ptf = srcRow + rFrom->left;
				s4 count = width;
				while (count--) {
					u1 index = *ptf++;
					if (index)
						*ptt = (u2)(*ptt >> kImageHalfBrightnessShift) & (u2)(gPixelBlendMask >> kImageHalfBrightnessShift);
					ptt++;
				}
				srcRow += lpTIFrom->width;
				dstRow += lpTITo->width * (s4)sizeof(u2);
			}
		} else {
			DebugFatal("BlitTImageShade", "Not yet implemented this blit");
			return;
		}
	} else {
		u1 *dstRow = lpTITo->buffer + toY * lpTITo->width;
		u1 *srcRow;
		if (rFrom) {
			srcRow = lpTIFrom->buffer + rFrom->top * lpTIFrom->width;
			for (; height > 0; height--) {
				u1 *ptt = dstRow + toX;
				u1 *ptf = srcRow + rFrom->left;
				for (s4 count = width; count > 0; count--) {
					if (*ptf)
						*ptt = gRemapToBlackTables[*ptt + kImageShadowBlackRemapOffset];
					ptt++;
					ptf++;
				}
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			}
		} else {
			srcRow = lpTIFrom->buffer;
			for (; height > 0; height--) {
				memcpy(dstRow + toX, srcRow, width);
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			}
		}
	}
}

// 0x00434620
void BlitClipTImageShadowMasked(TImage *lpTITo, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom)
{
	s4 toX, toY;
	RECT rFrom;
	if (IS_BLIT_VISIBLE()) {
		CLIP_BLIT(rFrom);
		BlitTImageShadowMasked(lpTITo, toX, toY, lpTIFrom, &rFrom);
	}
}

// 0x00434970
TImagePalette *SharePalette(TImagePalette *palette)
{
	if (!palette)
		DebugFatal("IMAGE.CPP SharePalette", "Palette is NULL");
	palette->references++;
	return palette;
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void BlitTImageAdditiveBlend(TImage *lpTITo, s4 toX, s4 toY, TImage *lpTIFrom, tagRECT *rFrom)
{
	u2 color;
	s4 count;
	s2 *ptt;
	u1 *ptf;
	u2 *palette;
	u1 index;
	if (lpTIFrom == NULL)
		DebugFatal("BlitTImage", "TImage is NULL");
	s4 width, height;
	GET_BLIT_SIZE();
	if (width + toX > lpTITo->width) DebugFatal("BlitTSurface", "Invalid blit");
	if (height + toY > lpTITo->height) DebugFatal("BlitTSurface", "Invalid blit");
	if (rFrom && lpTIFrom) {
		if (rFrom->right > lpTIFrom->width) DebugFatal("BlitTImage", "Invalid blit");
		if (rFrom->bottom > lpTIFrom->height) DebugFatal("BlitTImage", "Invalid blit");
	}
	if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthRGB16) {
		s2 *dstRow = (s2 *)lpTITo->buffer + toY * lpTITo->width;
		u1 *srcRow;
		if (rFrom) {
			palette = (u2 *)lpTIFrom->palette->data;
			srcRow = lpTIFrom->buffer + rFrom->top * lpTIFrom->width;
			if (gPixelFormat == eImagePixelFormatRGB565) {
				for (; height > 0; height--) {
					ptf = srcRow + rFrom->left;
					ptt = dstRow + toX;
					count = width;
					while (count--) {
						index = *ptf++;
						color = palette[index];
						s2 pixel = *ptt;
						*ptt++ = MAKE_RGB565(gFadeAddTable[(pixel >> kImageRGB565RedShift) & kImageChannel5Mask][color >> kImageRGB565RedShift],
							gFadeAddTable[(*ptt >> kImageRGB565GreenUpper5Shift) & kImageChannel5Mask][(color >> kImageRGB565GreenUpper5Shift) & kImageChannel5Mask],
							gFadeAddTable[*ptt & kImageChannel5Mask][color & kImageChannel5Mask]);
					}
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				}
			} else {
				for (; height > 0; height--) {
					ptf = srcRow + rFrom->left;
					ptt = dstRow + toX;
					count = width;
					while (count--) {
						index = *ptf++;
						color = palette[index];
						s2 pixel = *ptt;
						*ptt++ = MAKE_RGB555(gFadeAddTable[(pixel >> kImageRGB555RedShift) & kImageChannel5Mask][(color >> kImageRGB555RedShift) & kImageChannel5Mask],
							gFadeAddTable[(*ptt >> kImageRGB555GreenShift) & kImageChannel5Mask][(color >> kImageRGB555GreenShift) & kImageChannel5Mask],
							gFadeAddTable[*ptt & kImageChannel5Mask][color & kImageChannel5Mask]);
					}
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				}
			}
		} else {
			DebugFatal("BlitTImageShade", "Not yet implemented this blit");
			return;
		}
	} else {
		u1 *dstRow = lpTITo->buffer + toY * lpTITo->width;
		u1 *srcRow;
		if (rFrom) {
			srcRow = lpTIFrom->buffer + rFrom->top * lpTIFrom->width;
			for (; height > 0; height--) {
				u1 *ptt = dstRow + toX;
				u1 *ptf = srcRow + rFrom->left;
				count = width;
				while (count--) {
					*ptt = gRemapToTintedBrightenedTables[*ptf * kImagePaletteEntryCount + *ptt];
					ptt++;
					ptf++;
				}
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			}
		} else {
			srcRow = lpTIFrom->buffer;
			for (; height > 0; height--) {
				memcpy(dstRow + toX, srcRow, width);
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
			}
		}
	}
}

// 0x004349A0
void BlitClipTImageAdditiveBlend(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom)
{
	s4 toX, toY;
	RECT rFrom;
	if (IS_BLIT_VISIBLE()) {
		CLIP_BLIT(rFrom);
		BlitTImageAdditiveBlend(lpTITo, toX, toY, lpTIFrom, &rFrom);
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void BlitTImageMaskedWithShadow16(TImage *lpTITo, s4 toX, s4 toY, TImage *lpTIFrom, tagRECT *rFrom, TImage *mask, s4 width, s4 height)
{
	u2 *dstRow = (u2 *)lpTITo->buffer + lpTITo->width * toY;
	if (rFrom != NULL) {
		u1 *srcRow = lpTIFrom->buffer + lpTIFrom->width * rFrom->top;
		u1 *maskRow = mask->buffer + mask->width * rFrom->top;
		u2 *palette = (u2 *)lpTIFrom->palette->data;
		for (; height > 0; height--) {
			u2 *ptt = dstRow + toX;
			u1 *ptf = srcRow + rFrom->left;
			u1 *gate = maskRow + rFrom->left;
			s4 count = width;
			while (count-- != 0) {
				palette[0] = *ptt;
				palette[1] = (u2)((*ptt >> kImageHalfBrightnessShift) & ((u2)gPixelBlendMask >> kImageHalfBrightnessShift));
				*ptt = palette[*gate & *ptf];
				ptt++;
				ptf++;
				gate++;
			}
			dstRow += lpTITo->width;
			srcRow += lpTIFrom->width;
			maskRow += mask->width;
		}
	} else {
		DebugFatal("BlitTImageShade", "Not yet implemented this blit");
		return;
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void BlitTImageMaskedWithShadowRow8(u1 *ptt, u1 *ptf, u1 *gate, s4 width)
{
	for (s4 count = width; count > 0; count--) {
		u1 enabled = *gate;
		gWorkingPalette[0] = *ptt;
		gWorkingPalette[1] = gRemapToTransparentTable[*ptt];
		if (enabled != 0) *ptt = gWorkingPalette[*ptf];
		ptt++;
		ptf++;
		gate++;
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void BlitTImageShadeToBlackMaskedOffset16(TImage *lpTITo, s4 toX, s4 toY, TImage *lpTIFrom, tagRECT *rFrom, TImage *shade, u1 offset, s4 width, s4 height)
{
	u1 *level;
	u1 amount;
	u2 *dstRow = (u2 *)lpTITo->buffer + lpTITo->width * toY;
	if (rFrom != NULL) {
		u1 *srcRow = lpTIFrom->buffer + lpTIFrom->width * rFrom->top;
		u1 *shadeRow = shade->buffer + shade->width * rFrom->top;
		if (gPixelFormat == eImagePixelFormatRGB565) {
			for (s4 row = 0; row < height; row++) {
				u2 *ptt = dstRow + toX;
				u1 *ptf = srcRow + rFrom->left;
				level = shadeRow + rFrom->left;
				for (s4 count = width; count != 0; count--) {
					u1 shadeLevel = *level++;
					amount = shadeLevel > offset ? shadeLevel - offset : 0;
					if (*ptf != 0) {
						/// #BUG Clears green bit 5 even when the amount is zero.
						*ptt = MAKE_RGB565(max((*ptt >> kImageRGB565RedShift) - amount, 0),
							max(((*ptt >> kImageRGB565GreenUpper5Shift) & kImageChannel5Mask) - amount, 0),
							max((*ptt & kImageChannel5Mask) - amount, 0));
					}
					ptf++;
					ptt++;
				}
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
				shadeRow += shade->width;
			}
		} else {
			for (s4 row = 0; row < height; row++) {
				u1 *ptf = srcRow + rFrom->left;
				u2 *ptt = dstRow + toX;
				level = shadeRow + rFrom->left;
				if (ptf > lpTIFrom->buffer + lpTIFrom->height * lpTIFrom->width)
					DebugFatal("BlitTSurface", "Invalid blit");
				if (ptt > (u2 *)lpTITo->buffer + lpTITo->width * lpTITo->height)
					DebugFatal("BlitTSurface", "Invalid blit");
				for (s4 count = width; count != 0; count--) {
					u1 shadeLevel = *level++;
					amount = shadeLevel > offset ? shadeLevel - offset : 0;
					if (*ptf != 0) {
						*ptt = MAKE_RGB555(max(((*ptt >> kImageRGB555RedShift) & kImageChannel5Mask) - amount, 0),
							max(((*ptt >> kImageRGB555GreenShift) & kImageChannel5Mask) - amount, 0),
							max((*ptt & kImageChannel5Mask) - amount, 0));
					}
					ptf++;
					ptt++;
				}
				dstRow += lpTITo->width;
				srcRow += lpTIFrom->width;
				shadeRow += shade->width;
			}
		}
	} else {
		DebugFatal("BlitTImageShade", "Not yet implemented this blit");
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void BlitTImageShadeToBlackMaskedOffset8(TImage *lpTITo, s4 toX, s4 toY, TImage *lpTIFrom, tagRECT *rFrom, TImage *shade, u1 offset, s4 width, s4 height)
{
	u1 *dstRow = lpTITo->buffer + lpTITo->width * toY;
	if (rFrom != NULL) {
		u1 *srcRow = lpTIFrom->buffer + lpTIFrom->width * rFrom->top;
		u1 *shadeRow = shade->buffer + shade->width * rFrom->top;
		for (s4 row = 0; row < height; row++) {
			u1 *level = shadeRow + rFrom->left;
			u1 *ptf = srcRow + rFrom->left;
			u1 *ptt = dstRow + toX;
			for (s4 count = width; count > 0; count--) {
				u1 amount = max(*level - offset, 0);
				if (*ptf != 0) {
					if (*ptf == 1) amount = 1;
					*ptt = gRemapToBlackTables[*ptt + amount * kImagePaletteEntryCount];
				}
				ptf++;
				level++;
				ptt++;
			}
			dstRow += lpTITo->width;
			srcRow += lpTIFrom->width;
			shadeRow += shade->width;
		}
	} else {
		u1 *srcRow = lpTIFrom->buffer;
		for (s4 row = 0; row < height; row++) {
			memcpy(dstRow + toX, srcRow, width);
			dstRow += lpTITo->width;
			srcRow += lpTIFrom->width;
		}
	}
}

// 0x00434EA0
void BlitClipTImageMaskedWithShadow(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y, TImage *lpTIFrom, TImage *mask)
{
	s4 toX, toY;
	RECT region;
	if (IS_BLIT_VISIBLE()) {
		CLIP_BLIT(region);
		RECT *rFrom = &region;
		if (lpTIFrom == NULL)
			DebugFatal("BlitTImage", "TImage is NULL");
		s4 width, height;
		GET_BLIT_SIZE();
		if (width + toX > lpTITo->width) DebugFatal("BlitTSurface", "Invalid blit");
		if (height + toY > lpTITo->height) DebugFatal("BlitTSurface", "Invalid blit");
		if (rFrom && lpTIFrom) {
			if (rFrom->right > lpTIFrom->width) DebugFatal("BlitTImage", "Invalid blit");
			if (rFrom->bottom > lpTIFrom->height) DebugFatal("BlitTImage", "Invalid blit");
		}
		if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthRGB16) {
			BlitTImageMaskedWithShadow16(lpTITo, toX, toY, lpTIFrom, rFrom, mask, width, height);
		} else {
			u1 *dstRow = lpTITo->buffer + lpTITo->width * toY;
			u1 *srcRow;
			if (rFrom) {
				srcRow = lpTIFrom->buffer + lpTIFrom->width * rFrom->top;
				u1 *maskRow = mask->buffer + mask->width * rFrom->top;
				for (; height > 0; height--) {
					u1 *ptt = dstRow + toX;
					u1 *ptf = srcRow + rFrom->left;
					u1 *gate = maskRow + rFrom->left;
					BlitTImageMaskedWithShadowRow8(ptt, ptf, gate, width);
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
					maskRow += mask->width;
				}
			} else {
				srcRow = lpTIFrom->buffer;
				for (; height > 0; height--) {
					memcpy(dstRow + toX, srcRow, width);
					dstRow += lpTITo->width;
					srcRow += lpTIFrom->width;
				}
			}
		}
	}
}

// 0x004352C0
void AdjustPalette(u2 *pixels, u4 count)
{
	while (count > 0) {
		u1 red = (*pixels >> kImageRGB565RedShift) & kImageChannel5Mask;
		u1 green = (*pixels >> kImageRGB565GreenUpper5Shift) & kImageChannel5Mask;
		u1 blue = *pixels & kImageChannel5Mask;
		red = (u1)min(red * 50 / 100, kImageChannel5Max);
		green = (u1)min(green * 50 / 100, kImageChannel5Max);
		blue = (u1)min(blue * 82 / 100, kImageChannel5Max);
		*pixels++ = (u2)MAKE_RGB565(red, green, blue);
		count--;
	}
}

// 0x004353B0
void BlitClipTImageShadeToBlackMaskedOffset(TImage *lpTITo, s4 unusedFormat, tagRECT *clip, s4 x, s4 y,
	TImage *lpTIFrom, TImage *shade, u1 offset)
{
	s4 toX, toY;
	RECT region;
	if (IS_BLIT_VISIBLE()) {
		CLIP_BLIT(region);
		RECT *rFrom = &region;
		if (lpTIFrom == NULL)
			DebugFatal("BlitTImage", "TImage is NULL");
		s4 width, height;
		GET_BLIT_SIZE();
		if (width + toX > lpTITo->width) DebugFatal("BlitTSurface", "Invalid blit");
		if (height + toY > lpTITo->height) DebugFatal("BlitTSurface", "Invalid blit");
		if (rFrom && lpTIFrom) {
			if (rFrom->right > lpTIFrom->width) DebugFatal("BlitTImage", "Invalid blit");
			if (rFrom->bottom > lpTIFrom->height) DebugFatal("BlitTImage", "Invalid blit");
		}
		if (lpTIFrom->bitDepth == eImageBitDepthIndexed8 && lpTITo->bitDepth == eImageBitDepthRGB16) {
			BlitTImageShadeToBlackMaskedOffset16(lpTITo, toX, toY, lpTIFrom, rFrom, shade, offset, width, height);
		} else {
			BlitTImageShadeToBlackMaskedOffset8(lpTITo, toX, toY, lpTIFrom, rFrom, shade, offset, width, height);
		}
	}
}
