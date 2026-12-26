/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#line 11 "C:\\MsDev\\Projects\\July2000\\code\\particle.cpp"
#include "particle.h"
#include "image.h"
#include "main.h"
#include "map.h"
#include "setup.h"
#include "winmain.h"
#include "coordinates.h"
#include "world.h"
#include "display.h"

struct TParticleVector {
	float x;
	float y;
	// ADDRESS_UNRESOLVED
	TParticleVector() { x = 0; y = 0; }
};

void AddParticle(TParticleVector position, TParticleVector step, u2 remainingSteps, s2 colour);
void RemoveParticle(TParticle *p);
u2 FadeParticleColour(u2 rgb, float brightnessScale);

#define kParticleEmissionAttempts 4
#define kParticleSpreadRadius 12
#define kParticleStepRange 200
#define kParticleStepDivisor 1000
#define kParticleColourFade 0.85f
#define kParticleBlackRemapRow 2
#define kParticleLifetimeRange 30
#define kParticleMovingLifetimeBase 10
#define kParticleStillLifetimeBase 50
#define kParticleBlackRemapOffset (kParticleBlackRemapRow * kImagePaletteEntryCount)

// 0x006B9920
TParticle gParticles[kMaxParticles] = {0};
// 0x006D1920
u4 gParticleCount = 0;

// 0x0045D440
void InitParticles(void)
{
	gParticleCount = 0;
	TParticle *p = gParticles;
	for (s4 i = 0; i < kMaxParticles; i++, p++) {
		p->used = false;
	}
}

// 0x0045D460
void AddParticle(TParticleVector position, TParticleVector step, u2 remainingSteps, s2 colour)
{
	if (gParticleCount < kMaxParticles) {
		TParticle *p = gParticles;
		while (p->used) {
			p++;
		}
		p->x = position.x;
		p->y = position.y;
		p->stepX = step.x;
		p->stepY = step.y;
		p->used = true;
		p->remainingSteps = remainingSteps;
		p->colour = colour;
		gParticleCount++;
	}
}

// 0x0045D4D0
void RemoveParticle(TParticle *p)
{
	p->used = false;
	gParticleCount--;
}

// 0x0045D4F0
void ParticlesLoop(void)
{
	if (gParticleCount != 0) {
		TParticle *p = gParticles;
		for (s4 i = 0; i < kMaxParticles; i++, p++) {
			if (p->used) {
				if (p->remainingSteps == 0) {
					RemoveParticle(p);
				} else {
					p->remainingSteps--;
					p->x += p->stepX;
					p->y += p->stepY;
				}
			}
		}
	}
}

// 0x0045D550
void BlitParticles(TImage *image)
{
	if (gParticleCount != 0) {
		TParticle *p = gParticles;
		for (s4 i = 0; i < kMaxParticles; i++, p++) {
			if (p->used) {
				s4 tabHeight;
				s4 worldX;
				s4 worldY;

				/// #DECOMP Particle coordinates follow the current rounding mode.
				__asm {
					mov eax, p
					fld dword ptr [eax]
					fld dword ptr [eax+4]
					fxch st(1)
					fistp worldX
					fistp worldY
				}
				tabHeight = gTabHeight;
				s4 x = worldX - gViewportX;
				s4 y = worldY + tabHeight - gViewportY;
				if (x > 0 && x < gViewportWidth &&
					y > tabHeight && y < tabHeight + gViewportHeight) {
					s4 tileX = worldX >> kMapTilePixelShift;
					s4 tileY = worldY >> kMapTilePixelShift;
					if (!gShroudEnabled ||
						gGameMap.map[gCellRows[tileY] + tileX].shroudIndex % kMapShroudVariantStride != kMapHiddenShroudShape) {
						s2 colour = p->colour;
						if (image->bitDepth == eImageBitDepthRGB16) {
							((s2 *)image->buffer)[image->width * y + x] = colour;
						} else {
							image->buffer[image->width * y + x] = colour;
						}
					}
				}
			}
		}
	}
}

// 0x0045D650
u2 FadeParticleColour(u2 rgb, float brightnessScale)
{
	u1 red;
	u1 blue;
	u1 green;
	u2 result;
	if (gPixelFormat == eImagePixelFormatRGB555) {
		red = (rgb >> kImageRGB555RedShift) & kImageChannel5Mask;
		green = (rgb >> kImageChannel5Bits) & kImageChannel5Mask;
		blue = rgb & kImageChannel5Mask;
	} else {
		red = (rgb >> kImageRGB565RedShift) & kImageChannel5Mask;
		green = (rgb >> kImageChannel5Bits) & ((1 << kImageRGB565GreenBits) - 1);
		blue = rgb & kImageChannel5Mask;
	}
	red = red * brightnessScale;
	green = green * brightnessScale;
	blue = blue * brightnessScale;
	if (gPixelFormat == eImagePixelFormatRGB555) {
		result = red << kImageChannel5Bits;
	} else {
		result = red << kImageRGB565GreenBits;
	}
	result |= green;
	result <<= kImageChannel5Bits;
	result |= blue;
	return result;
}

// 0x0045D730
void CreateParticles(u2 x, u2 y)
{
	TParticleVector position;
	TParticleVector step;
	TParticleVector stationaryStep;
	for (s4 i = 0; i < kParticleEmissionAttempts; i++) {
#line 276 "C:\\MsDev\\Projects\\July2000\\code\\particle.cpp"
		s4 spreadX = kParticleSpreadRadius - (Random(__FILE__, __LINE__) % (2 * kParticleSpreadRadius + 1));
		s4 spreadY = kParticleSpreadRadius - (Random(__FILE__, __LINE__) % (2 * kParticleSpreadRadius + 1));
#line 186 "C:\\MsDev\\Projects\\July2000\\code\\particle.cpp"
		if (spreadX * spreadX + spreadY * spreadY < kParticleSpreadRadius * kParticleSpreadRadius) {
			position.x = x + spreadX;
			position.y = y + spreadY;
#line 285 "C:\\MsDev\\Projects\\July2000\\code\\particle.cpp"
			step.x = (Random(__FILE__, __LINE__) % kParticleStepRange) / (double)kParticleStepDivisor;
			step.y = (Random(__FILE__, __LINE__) % kParticleStepRange) / (double)kParticleStepDivisor;
#line 193 "C:\\MsDev\\Projects\\July2000\\code\\particle.cpp"
			if (spreadX < 0) {
				step.x = -step.x;
			}
			if (spreadY < 0) {
				step.y = -step.y;
			}
			s4 tilePixelX = x % kMapTilePixels;
			s4 tilePixelY = y % kMapTilePixels;
			u4 tileIndex = gGameMap.map[gCellRows[y / kMapTilePixels] + (x / kMapTilePixels)].tileIndex;
			s2 colour;
			if (gTilesetResource[tileIndex]->bitDepth == eImageBitDepthRGB16) {
				colour = FadeParticleColour(((u2 *)gTilesetResource[tileIndex]->buffer)[tilePixelY * kMapTilePixels + tilePixelX], kParticleColourFade);
			} else {
				colour = gRemapToBlackTables[kParticleBlackRemapOffset + gTilesetResource[tileIndex]->buffer[tilePixelY * kMapTilePixels + tilePixelX]];
			}
#line 324 "C:\\MsDev\\Projects\\July2000\\code\\particle.cpp"
			AddParticle(position, step, Random(__FILE__, __LINE__) % kParticleLifetimeRange + kParticleMovingLifetimeBase, colour);
			AddParticle(position, stationaryStep, Random(__FILE__, __LINE__) % kParticleLifetimeRange + kParticleStillLifetimeBase, colour);
#line 212 "C:\\MsDev\\Projects\\July2000\\code\\particle.cpp"
		}
	}
}
