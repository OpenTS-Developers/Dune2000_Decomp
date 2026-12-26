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

// 0x00403C90
void VQA_Set_DD_Palette( void *palette )
{
	Set_DD_Palette( palette );
}

// 0x00403CA0
void VQA_ScalePalette( unsigned char *palette )
{
	for ( int i = 0; i < ( SIZE_OF_PALETTE * 3 ); i ++ ) {
		palette[ i ] <<= 2;
	}
}
