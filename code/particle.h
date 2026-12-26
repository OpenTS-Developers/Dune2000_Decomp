/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_PARTICLE_H
#define DUNE_PARTICLE_H

#include "always.h"

struct TImage;

struct TParticle {
	float x;
	float y;
	float stepX;
	float stepY;
	s4 remainingSteps;
	s2 colour;
	bf used;
};
LAYOUT_CHECK(ParticleSizeCheck, sizeof(TParticle) == 0x18);
LAYOUT_CHECK(ParticleOffsetsCheck, offsetof(TParticle, x) == 0 && offsetof(TParticle, y) == 0x04 &&
	offsetof(TParticle, stepX) == 0x08 && offsetof(TParticle, stepY) == 0x0C && offsetof(TParticle, remainingSteps) == 0x10 &&
	offsetof(TParticle, colour) == 0x14 && offsetof(TParticle, used) == 0x16);
LAYOUT_CHECK(ParticleWidthsCheck, sizeof(((TParticle *)0)->x) == 4 && sizeof(((TParticle *)0)->y) == 4 &&
	sizeof(((TParticle *)0)->stepX) == 4 && sizeof(((TParticle *)0)->stepY) == 4 && sizeof(((TParticle *)0)->remainingSteps) == 4 &&
	sizeof(((TParticle *)0)->colour) == 2 && sizeof(((TParticle *)0)->used) == 1);

#define kMaxParticles 4096

extern TParticle gParticles[kMaxParticles];
extern u4 gParticleCount;

void InitParticles(void);
void ParticlesLoop(void);
void BlitParticles(TImage *image);
void CreateParticles(u2 x, u2 y);

#endif
