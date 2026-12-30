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

#include "palette.h"
#include "ddstuff.h"
#include "vqa.h"

// 0x004F0ED8
GraphicBufferClass *VQASoftwareBuffer = NULL;
// 0x004F0EDC
GraphicBufferClass *VQASecondSoftwareBuffer = NULL;
// 0x004F0EE0
GraphicBufferClass *VQAVideoBuffer = NULL;
// 0x004F0EE4
GraphicBufferClass *VQAVisibleBuffer = NULL;

// 0x00403C90
void VQA_Set_DD_Palette( void *palette )
{
	Set_DD_Palette( palette );
}

#if DUNE_PATCH <= 103
// 1.03: 0x00403CB0
extern "C" void __cdecl SetPalette(unsigned char *palette, long numbytes, unsigned long slowpal)
{
	VQA_ScalePalette( palette );
	VQA_Set_DD_Palette( palette );
}

#endif
// 0x00403CA0
void VQA_ScalePalette( unsigned char *palette )
{
	for ( int i = 0; i < ( SIZE_OF_PALETTE * 3 ); i ++ ) {
		palette[ i ] <<= 2;
	}
}
