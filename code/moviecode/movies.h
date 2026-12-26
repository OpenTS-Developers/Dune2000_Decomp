/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#ifndef DUNE_MOVIES_H
#define DUNE_MOVIES_H

long Audio_Handler_Dummy(void);

int Play_VQA(const char *filename);
void *Movie_Lock_Surface(void);
int Movie_Get_Surface_Pitch(void);
int Movie_Unlock_Surface(void);
void Movie_Blit_To_Screen(void);

#define MOVIE_PLAY_ONCE		0
#define MOVIE_PLAY_LOOPED	1
#define MOVIE_PLAY_SEEK		2

class VQAClass;
class GraphicBufferClass;
extern int MovieDrawRateOverride;
extern int MovieFrameRate;
extern int MovieDrawRate;
extern int MovieLoopEndFrame;
extern int MovieLoopIterations;
extern VQAClass *MovieObject;
extern GraphicBufferClass *MovieWorkingBuffer;
extern int MovieLoopByFrames;
extern int MovieLoopId;
extern int MovieLoopStartFrame;
extern int MovieAlternatePlayback;
extern int MoviePlaybackMode;

extern int SoundInitialized;

#endif
