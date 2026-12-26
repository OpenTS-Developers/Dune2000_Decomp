/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_MOVIE_AUDIO_H
#define DUNE_MOVIE_AUDIO_H

#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>

extern LPDIRECTSOUND Direct_Sound_Object;
extern LPDIRECTSOUNDBUFFER DDSoundBuffer;

int Audio_Init(HWND window);
void Audio_Uninit(void);

#endif
