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

#ifndef DUNE_UNVQTBLC_H
#define DUNE_UNVQTBLC_H

enum HiColorMode {
	COLORMODE_INVALID = -1,
	COLORMODE_655 = 0,
	COLORMODE_565 = 1,
	COLORMODE_556 = 2,
	COLORMODE_555 = 3
};
#define COLORMODE_655_RED_MASK 0xFC00
#define COLORMODE_565_GREEN_MASK 0x7E0
#define COLORMODE_556_BLUE_MASK 0x3F

extern "C" {
void __cdecl ASM_UnVQ1_4x4_Table(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);
void __cdecl ASM_UnVQ1_4x2_Table(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);
}

int Hicolor_Init_Table(int cmode);
void Hicolor_Clear_Table(void);
void Hicolor_Translate(unsigned short *buffer, int size);

void UnVQ2_4x4_Table(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);
void UnVQ2_4x2_Table(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);
void UnVQ1_4x4_Table(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);
void UnVQ1_4x2_Table(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

#endif
