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

#pragma once

#define WIN32_LEAN_AND_MEAN
#ifndef _WIN32
#define _WIN32
#endif
#include <windows.h>
#include <windowsx.h>
#include <ddraw.h>
#include "../layoutcheck.h"

extern	LPDIRECTDRAWSURFACE	PaletteSurface;

void 		Process_DD_Result(HRESULT result, int display_ok_msg);
BOOL 		Set_Video_Mode(int w, int h, int bits_per_pixel);
void 		Reset_Video_Mode(void);
unsigned 	Get_Free_Video_Memory(void);
void 		Wait_Blit(void);
unsigned 	Get_Video_Hardware_Capabilities(void);

extern "C" void Wait_Vert_Blank(void);
extern "C" void Set_DD_Palette (void *palette);

extern void (*Gbuffer_Focus_Loss_Function)(void);
extern	void (*Misc_Focus_Loss_Function)(void);

extern	void (*Misc_Focus_Restore_Function)(void);

#define	MAX_SURFACES	20

class SurfaceMonitorClass {

	public:

		SurfaceMonitorClass();

		void	Add_DD_Surface (LPDIRECTDRAWSURFACE);
		void	Remove_DD_Surface (LPDIRECTDRAWSURFACE);
		BOOL	Got_Surface_Already (LPDIRECTDRAWSURFACE);
		void	Restore_Surfaces (void);
		int		GetPrimarySurfaceColorMode(void);

		BOOL	SurfacesRestored;

	private:

		LPDIRECTDRAWSURFACE	Surface[MAX_SURFACES];
		BOOL						InFocus;

};

extern	SurfaceMonitorClass	AllSurfaces;

extern "C" unsigned char CurrentPalette[768];

int GetPrimaryColorMode(void);

LAYOUT_CHECK(SurfaceMonitorOriginalSize, sizeof(SurfaceMonitorClass) == 0x58);
