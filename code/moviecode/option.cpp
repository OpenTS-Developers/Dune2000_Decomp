/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "option.h"

#include "movies.h"

// 0x004F0ED4
unsigned char VQOptions[4] = {0};

// 0x00403AA0
void Initialize_Options(void)
{
	for (int flag = 0; flag < VQ_OPTION_COUNT; flag++) {
		Clear_Option(flag);
	}
	Set_Option(OPTION_RESOLUTION_640X400);
	if (!SoundInitialized) {
		Set_Option(OPTION_NO_AUDIO);
	}
}

// 0x00403AE0
void Set_Option(int flag)
{
	unsigned char v = (1 << (unsigned char)flag % (unsigned)OPTION_SLOTS);
	int pos = flag >> OPTION_SHIFT;
	VQOptions[pos] |= v;
}

// 0x00403B00
void Clear_Option(int flag)
{
	unsigned char v = (1 << (unsigned char)flag % (unsigned)OPTION_SLOTS);
	int pos = flag >> OPTION_SHIFT;
	VQOptions[pos] &= ~v;
}

// 0x00403B30
int Get_Option(int flag)
{
	unsigned char v = (1 << (unsigned char)flag % (unsigned)OPTION_SLOTS);
	int pos = flag >> OPTION_SHIFT;
	if (VQOptions[pos] & v) {
		return(true);
	}
	return(false);
}
