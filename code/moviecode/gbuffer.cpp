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

#ifndef GBUFFER_H
#include "gbuffer.h"
#include "../winmain.h"
#include "ddstuff.h"

#include <stdio.h>

#endif
#pragma inline

// 0x004F0EA0
int		TotalLocks;

//int	CacheAllowed;

// 0x004028C0
GraphicViewPortClass::GraphicViewPortClass(void)
{
}

// 0x004028D0
GraphicViewPortClass::~GraphicViewPortClass(void)
{
 	Offset			= 0;
	Width				= 0;
	Height			= 0;
	XAdd				= 0;
	XPos				= 0;
	YPos				= 0;
	Pitch				= 0;
	IsDirectDraw	= FALSE;
	LockCount		= 0;
	GraphicBuff		= NULL;
}

// 0x004028F0
void GraphicViewPortClass::Attach(GraphicBufferClass *gbuffer, int x, int y, int w, int h)
{

	if (this == Get_Graphic_Buffer())  {
		return;
	}

	if (x < 0)
		x = 0;
	if (x >= gbuffer->Get_Width())
		x = gbuffer->Get_Width() - 1;
	if (y < 0)
		y = 0;
	if (y >= gbuffer->Get_Height())
		y = gbuffer->Get_Height() - 1;

	if (x + w > gbuffer->Get_Width())
		w = gbuffer->Get_Width() - x;

	if (y + h > gbuffer->Get_Height())
		h = gbuffer->Get_Height() - y;

 	Offset 		= gbuffer->Get_Offset() + ((gbuffer->Get_Width()+gbuffer->Get_Pitch()) * y) + x;

 	XPos			= x;
 	YPos			= y;
 	XAdd			= gbuffer->Get_Width() - w;
 	Width			= w;
 	Height		= h;
	Pitch			= gbuffer->Get_Pitch();
 	GraphicBuff = gbuffer;
	IsDirectDraw= gbuffer->IsDirectDraw;
}

// 0x004029A0
void GraphicBufferClass::DD_Init(GBC_Enum flags)
{

	memset (&VideoSurfaceDescription , 0 , sizeof ( VideoSurfaceDescription ));

	VideoSurfaceDescription.dwSize			= sizeof( VideoSurfaceDescription );
	VideoSurfaceDescription.dwFlags 			= DDSD_CAPS;
	VideoSurfaceDescription.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;


	if (!(flags & GBC_VISIBLE)) {
		VideoSurfaceDescription.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
		VideoSurfaceDescription.dwFlags 		  |=	DDSD_HEIGHT | DDSD_WIDTH;
		VideoSurfaceDescription.dwHeight			= Height;
		VideoSurfaceDescription.dwWidth			= Width;
	}

	if ( Width == 320 ) {
		VideoSurfaceDescription.ddsCaps.dwCaps |= DDSCAPS_MODEX;
	}

	DirectDraw2Interface->CreateSurface( &VideoSurfaceDescription , &VideoSurfacePtr , NULL);
	PrimaryVideoSurface = VideoSurfacePtr;
	AllSurfaces.Add_DD_Surface (VideoSurfacePtr);

	if ( GBC_VISIBLE & flags ){
		PaletteSurface=VideoSurfacePtr;
	}

	Allocated		= FALSE;

	IsDirectDraw	= TRUE;
	Offset			= NOT_LOCKED;
	LockCount		= 0;
}

// 0x00402A60
void GraphicBufferClass::Init(int w, int h, void *buffer, long size, GBC_Enum flags)
{
	Size			= size;
	Width			= w;
	Height		= h;

	if (flags & (GBC_VIDEOMEM | GBC_VISIBLE)) {
		DD_Init(flags);
	} else {
		if (buffer) {
			Buffer		= (BYTE *)buffer;
			Allocated	= FALSE;
		} else {
			if (!Size) Size = w*h;
			Buffer		= new BYTE[Size];
			Allocated	= TRUE;
		}
		Offset			= (long)Buffer;
		IsDirectDraw	= FALSE;
	}

	Pitch			= 0;
	XAdd			= 0;
	XPos			= 0;
	YPos			= 0;
	GraphicBuff	= this;
}

// 0x00402AE0
GraphicBufferClass::GraphicBufferClass(int w, int h, void *buffer)
{
	Init(w, h, buffer, w * h, GBC_NONE);
}

// 0x00402B50
GraphicBufferClass::GraphicBufferClass(int w, int h, GBC_Enum flags)
{
	Init(w, h, NULL, w * h, flags);
}

// 0x00402BC0
GraphicBufferClass::~GraphicBufferClass()
{
	if ( IsDirectDraw ){

		if ( VideoSurfacePtr ){

			while ( LockCount ){

				if (VideoSurfacePtr->Unlock ( NULL ) == DDERR_SURFACELOST){
					if (Gbuffer_Focus_Loss_Function){
						Gbuffer_Focus_Loss_Function();
					}
					AllSurfaces.Restore_Surfaces();
				}
			}

			VideoSurfacePtr->Release();
			PrimaryVideoSurface = NULL;
			AllSurfaces.Remove_DD_Surface (VideoSurfacePtr);
			//VideoSurfacePtr = NULL;
		}
	}
}

extern	void Colour_Debug (int call_number);

// 0x00402C90
BOOL GraphicBufferClass::Lock(void)
{
	HRESULT	result;
	int		restore_attempts=0;

	if (!IsDirectDraw) return(TRUE);

	if (!VideoSurfacePtr) return (FALSE);

	if (!GameInFocus) return (FALSE);


	Block_Mouse(this);

	if (LockCount){
		LockCount++;
		Unblock_Mouse(this);
		return(TRUE);
	}

	if (VideoSurfacePtr){
		while (!LockCount && restore_attempts<2) {
			result = VideoSurfacePtr->Lock ( NULL
										, &(VideoSurfaceDescription)
										, DDLOCK_WAIT
										, NULL);

			switch (result){
				case DD_OK :
					Offset	= (unsigned long)VideoSurfaceDescription.lpSurface;
					Pitch		= VideoSurfaceDescription.lPitch;
					Pitch	  -= Width;
					LockCount++;
					TotalLocks++;
					//Colour_Debug (1);
					Unblock_Mouse(this);
					return (TRUE);

				case DDERR_SURFACELOST :
					if (Gbuffer_Focus_Loss_Function){
						Gbuffer_Focus_Loss_Function();
					}
					AllSurfaces.Restore_Surfaces();
					restore_attempts++;
					break;

				default :
					Unblock_Mouse(this);
					return (FALSE);
			}
		}
	}
	//Colour_Debug(1);
	Unblock_Mouse(this);
	return (FALSE);
}

// 0x00402D80
BOOL GraphicBufferClass::Unlock(void)
{

	if (!(LockCount && IsDirectDraw)) {
		return(TRUE);
	}

	if (LockCount == 1 && VideoSurfacePtr) {
		Block_Mouse(this);
		if ( VideoSurfacePtr->Unlock ( NULL ) != DD_OK ){
			Unblock_Mouse(this);
			return(FALSE);
		} else {
			Offset=NOT_LOCKED;
			LockCount--;
			Unblock_Mouse(this);
			return(TRUE);
		}
	}
	//Colour_Debug (0);
	LockCount--;
	return(TRUE);
}

// 0x00402DF0
HRESULT GraphicViewPortClass::DD_Linear_Blit_To_Linear (
								  GraphicViewPortClass &dest
								, int source_x
								, int source_y
								, int dest_x
								, int dest_y
								, int width
								, int height
								, BOOL mask )

{
	RECT	source_rectangle;
	RECT	dest_rectangle;
	int		key_source=0;

	if ( mask ){
		key_source=DDBLT_KEYSRC;
	}


	source_rectangle.left 	= source_x;
	source_rectangle.top  	= source_y;
	source_rectangle.right	= source_x+width;
	source_rectangle.bottom	= source_y+height;

	dest_rectangle.left 	= dest_x;
	dest_rectangle.top  	= dest_y;
	dest_rectangle.right	= dest_x+width;
	dest_rectangle.bottom	= dest_y+height;

   return (	dest.GraphicBuff->Get_DD_Surface()->Blt ( &dest_rectangle,
												GraphicBuff->Get_DD_Surface(),
												&source_rectangle,
												key_source | DDBLT_WAIT | DDBLT_ASYNC,
												NULL ) );
}
