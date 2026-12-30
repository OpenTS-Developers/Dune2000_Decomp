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

#line 15 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Ddstuff.cpp"
#include "ddstuff.h"
#include "unvqtblc.h"
#include "../surferror.h"
#include "../network.h"
#include "../winmain.h"
#include "assert.h"
#include "gbuffer.h"

// 0x004F0620
void (*Gbuffer_Focus_Loss_Function)(void);

// 0x004F0680
PALETTEENTRY				PaletteEntries[256];
// 0x004F0A80
extern "C" {
	unsigned char CurrentPalette[768] = {0};
}

// 0x004F0D80
LPDIRECTDRAWPALETTE	PalettePtr = NULL;
// 0x004F0D84
LPDIRECTDRAWSURFACE	PaletteSurface=NULL;
// 0x004F0D88
BOOL						FirstPaletteSet=FALSE;
// 0x004F0628
SurfaceMonitorClass	AllSurfaces;
// ADDRESS_UNRESOLVED
BOOL						CanVblankSync = TRUE;

#if 0
// ADDRESS_UNRESOLVED
BOOL						SystemToVideoBlits =FALSE;
// ADDRESS_UNRESOLVED
BOOL						VideoToSystemBlits =FALSE;
// ADDRESS_UNRESOLVED
BOOL						SystemToSystemBlits = FALSE;
#endif

// 0x004F0D8C
extern	void (*Misc_Focus_Loss_Function)(void) = NULL;
//extern	void (*Misc_Focus_Restore_Function)(void) = NULL;

// 0x004023D0
BOOL Set_Video_Mode(int w, int h, int bits_per_pixel)
{
	HRESULT result;

	OutputDebugString("Set Video Mode\n");

	if ( DirectDrawObject == NULL ){
		DebugLog("Failed:  Got into gDirectDraw Check\n", 0);
		FlushDebugLog();
		//MessageBox(MainWindow, "In Set_Video_Mode. About to call DirectDrawCreate.","Note", MB_ICONEXCLAMATION|MB_OK);
		result = DirectDrawCreate(NULL, &DirectDrawObject, NULL);
		Process_DD_Result(result, FALSE);
		if (w==320){
			result = DirectDrawObject->SetCooperativeLevel(MainWindow, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN | DDSCL_ALLOWMODEX);
		} else {
			//MessageBox(MainWindow, "In Set_Video_Mode. About to call SetCooperativeLevel.","Note", MB_ICONEXCLAMATION|MB_OK);
			result = DirectDrawObject->SetCooperativeLevel(MainWindow, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN);
		}
		Process_DD_Result(result, FALSE);
	}

	//MessageBox(MainWindow, "In Set_Video_Mode. About to call call SetDisplayMode.","Note", MB_ICONEXCLAMATION|MB_OK);
	PrimaryVideoSurface->Release();
	PrimaryVideoSurface = NULL;
	result = DirectDraw2Interface->SetDisplayMode ( w , h , bits_per_pixel, 0, 0 );
	if (result != DD_OK){
//		Process_DD_Result(result, FALSE);
		DebugLog("Failed:  Could not set video mode.\n", 0);
		FlushDebugLog();
	}

	OutputDebugString("Set Display Mode\n");

	//MessageBox(MainWindow, "In Set_Video_Mode. About to call CreatePalette.","Note", MB_ICONEXCLAMATION|MB_OK);
	result = DirectDraw2Interface->CreatePalette( DDPCAPS_8BIT | DDPCAPS_ALLOW256, &PaletteEntries[0] , &PalettePtr ,NULL);
	Process_DD_Result(result, FALSE);
	FirstPaletteSet = false;

	OutputDebugString("All Done\n");

	return (TRUE);
}

// 0x004024D0
void Reset_Video_Mode(void)
{
	OutputDebugString("Reset Video Mode\n");
	DebugLog("Resetting....\n", 0);
	FlushDebugLog();
	PrimarySurfaceResetPending = 1;
	PrimarySurfaceInit();
}

// 0x00402500
int GetPrimaryColorMode(void)
{
	return AllSurfaces.GetPrimarySurfaceColorMode();
}

// 0x00402510
void Set_DD_Palette ( void *palette )
{

	if (!palette) return;

	int	j;
	int	k;
	char	*palette_get;

	if ( DirectDrawObject && PaletteSurface ){

		k=0;

		memcpy(CurrentPalette, palette, 768);

		palette_get = (char*)palette;

		for( j=0 ; j<256 ; j++ )
		{
			PaletteEntries[k].peRed = (unsigned char)((*palette_get++));
			PaletteEntries[k].peGreen = (unsigned char)((*palette_get++));
			PaletteEntries[k].peBlue = (unsigned char)((*palette_get++));
			k++;
		}

		if ( !FirstPaletteSet ){
			//MessageBox(MainWindow, "In Set_DD_Palette. About to call SetPalette","Note", MB_ICONEXCLAMATION|MB_OK);
			PaletteSurface->SetPalette( PalettePtr );
			FirstPaletteSet=TRUE;
		}

		//MessageBox(MainWindow, "In Set_DD_Palette. About to call SetEntries","Note", MB_ICONEXCLAMATION|MB_OK);
		PalettePtr->SetEntries( 0 , 0 , 256 , &PaletteEntries[0] );
	}
	//MessageBox(MainWindow, "Leaving Set_DD_Palette","Note", MB_ICONEXCLAMATION|MB_OK);
}

// 0x004025B0
SurfaceMonitorClass::SurfaceMonitorClass(void)
{
	for (int i=0 ; i<MAX_SURFACES ; i++)
	{
		Surface[i]=NULL;
	}
	InFocus=FALSE;
	SurfacesRestored=FALSE;
}

// 0x004025D0
void SurfaceMonitorClass::Add_DD_Surface (LPDIRECTDRAWSURFACE new_surface)
{
	if ( !Got_Surface_Already (new_surface) ){
		for (int i=0 ; i<MAX_SURFACES ; i++)
		{
			if ( Surface[i]==NULL ){
				Surface[i]=new_surface;
				return;
			}
		}
	}
}

// 0x00402610
void SurfaceMonitorClass::Remove_DD_Surface (LPDIRECTDRAWSURFACE old_surface)
{
	for (int i=0 ; i<MAX_SURFACES ; i++)
	{
		if ( Surface[i]==old_surface ){
			Surface[i]=NULL;
			return;
		}
	}
}

// 0x00402640
BOOL SurfaceMonitorClass::Got_Surface_Already (LPDIRECTDRAWSURFACE test_surface)
{
	for (int i=0 ; i<MAX_SURFACES ; i++)
	{
		if ( Surface[i]==test_surface ){
			return(TRUE);
		}
	}
	return (FALSE);
}

// 0x00402670
int SurfaceMonitorClass::GetPrimarySurfaceColorMode(void)
{
	for (int i = 0; i < MAX_SURFACES; i++) {
		IDirectDrawSurface * s = Surface[i];
		if (s != NULL) {
			DDSURFACEDESC desc;
			desc.dwSize = sizeof(DDSURFACEDESC);
			desc.dwFlags = DDSD_CAPS | DDSD_PIXELFORMAT;
			HRESULT res = s->GetSurfaceDesc(&desc);
#line 444 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Ddstuff.cpp"
			assert(res == DD_OK);
#line 217 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Ddstuff.cpp"
			if (desc.ddsCaps.dwCaps & DDSCAPS_PRIMARYSURFACE) {
				if (desc.ddpfPixelFormat.dwRBitMask == COLORMODE_655_RED_MASK) {
					return COLORMODE_655;
				}
				if (desc.ddpfPixelFormat.dwGBitMask == COLORMODE_565_GREEN_MASK) {
					return COLORMODE_565;
				}
				if (desc.ddpfPixelFormat.dwBBitMask == COLORMODE_556_BLUE_MASK) {
					return COLORMODE_556;
				}
				return COLORMODE_555;
			}
		}
	}
#line 465 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Ddstuff.cpp"
	assert(0);
#line 234 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Ddstuff.cpp"
	return COLORMODE_555;
}

// 0x00402740
void SurfaceMonitorClass::Restore_Surfaces (void)
{
	if (GameInFocus){
		for (int i=0 ; i<MAX_SURFACES ; i++)
		{
			if ( Surface[i] ){
				if (Surface[i]->Restore() != DD_OK){
					if (Misc_Focus_Loss_Function){
						Misc_Focus_Loss_Function();
					}
					return;
				}
			}
		}

		//if (Misc_Focus_Restore_Function){
		//	Misc_Focus_Restore_Function();
		//}

		SurfacesRestored = TRUE;

		Set_DD_Palette (CurrentPalette);
	}
}

// 0x004027A0
void Process_DD_Result(HRESULT result, int display_ok_msg)
{
	if (result != DD_OK) {
		DebugLog(DirectDrawErrorString(result), 0);
		FlushDebugLog();
	}
}
