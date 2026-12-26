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

#ifndef DUNE_MOVIE_PALETTE_H
#define DUNE_MOVIE_PALETTE_H

#define SIZE_OF_PALETTE		256

void VQA_Set_DD_Palette( void *palette );
void VQA_ScalePalette( unsigned char *palette );

#endif
