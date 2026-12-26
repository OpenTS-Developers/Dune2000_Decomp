/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

typedef enum VQOptionType {
	OPTION_PLAY_FROM_MIXFILE,
	OPTION_ALLOW_FRAME_SKIP,
	OPTION_USE_LOOPS,
	OPTION_NO_AUDIO,
	OPTION_SIMPLE_TIMER_CALLBACK,
	OPTION_SHOW_FRAME_NUMBER,
	OPTION_AUTOMATIC_RESOLUTION,
	OPTION_SCALE_320X200_TO_640X400,
	OPTION_RESOLUTION_640X400,
	OPTION_RESOLUTION_640X480,
	OPTION_HALF_SIZE,
	OPTION_ALTERNATE_UNVQ,
	OPTION_NO_TRANSPARENCY,
	OPTION_13,
	OPTION_14,
	OPTION_NO_BUFFER,
	OPTION_SOFTWARE_BUFFER,
	OPTION_MONO_DISPLAY,
} VQAOptionType;

#define VQ_OPTION_COUNT 18
#define OPTION_SLOTS 8
#define OPTION_SHIFT 3

void Initialize_Options(void);
void Set_Option(int flag);
void Clear_Option(int flag);
int Get_Option(int flag);
extern unsigned char VQOptions[4];
