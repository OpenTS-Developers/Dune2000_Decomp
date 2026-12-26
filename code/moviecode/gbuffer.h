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

#ifndef _WIN32
#define _WIN32
#endif

#define WIN32_LEAN_AND_MEAN
#include <ddraw.h>


#ifndef GBUFFER_H
#define GBUFFER_H

#ifndef BUFFER_H
#include "buffer.h"
#endif

#include <stdlib.h>
#include "bitblit.h"
#include "scale.h"
#include "clear.h"
#include "../layoutcheck.h"

enum GBC_Enum {
	GBC_NONE				= 0,
	GBC_VIDEOMEM		= 1,
	GBC_VISIBLE			= 2,
};

#define	NOT_LOCKED		NULL

#define	DEFAULT_SCREEN_WIDTH		320
#define	DEFAULT_SCREEN_HEIGHT	200

class GraphicViewPortClass;
class GraphicBufferClass;

class GraphicViewPortClass {
	public:

		GraphicViewPortClass(GraphicBufferClass* graphic_buff, int x, int y, int w, int h);
		GraphicViewPortClass();
		~GraphicViewPortClass();

		long	Get_Offset(void);
		int	Get_Height(void);
		int	Get_Width(void);
		int	Get_XAdd(void);
		int	Get_XPos(void);
		int	Get_YPos(void);
		int	Get_Pitch(void);
		inline BOOL	Get_IsDirectDraw(void);
		GraphicBufferClass	*Get_Graphic_Buffer(void);

		long	Size_Of_Region(int w, int h);
		void	Clear(unsigned char color = 0);
		HRESULT	Blit(	GraphicViewPortClass& dest, int x_pixel, int y_pixel, int dx_pixel,
						int dy_pixel, int pixel_width, int pixel_height, BOOL trans = FALSE);
		HRESULT	Blit(	GraphicViewPortClass& dest, int dx, int dy, BOOL trans = FALSE);
		HRESULT	Blit(	GraphicViewPortClass& dest, BOOL trans = FALSE);
		BOOL	Scale(	GraphicViewPortClass &dest, int src_x, int src_y, int dst_x,
							int dst_y, int src_w, int src_h, int dst_w, int dst_h, BOOL trans = FALSE, char *remap = NULL);
		BOOL	Scale(	GraphicViewPortClass &dest, int src_x, int src_y, int dst_x,
							int dst_y, int src_w, int src_h, int dst_w, int dst_h, char *remap);
		BOOL	Scale(	GraphicViewPortClass &dest, BOOL trans = FALSE, char *remap = NULL);
		BOOL	Scale(	GraphicViewPortClass &dest, char *remap);

		inline BOOL 	Lock ();
		BOOL 	Unlock();
		inline BOOL 	Unlock_Inline();
		inline int		Get_LockCount();

		HRESULT DD_Linear_Blit_To_Linear ( GraphicViewPortClass &dest, int source_x, int source_y, int dest_x, int dest_y, int width	, int height, BOOL mask );

		VOID Attach(GraphicBufferClass *graphic_buff, int x, int y, int w, int h);
		void Attach(GraphicBufferClass *video_buff, int w, int h);

	protected:

		long					Offset;
		int						Width;
		int						Height;
		int						XAdd;
		int						XPos;
		int						YPos;
		long					Pitch;
		GraphicBufferClass		*GraphicBuff;
		BOOL					IsDirectDraw;
		int						LockCount;
};

class GraphicBufferClass : public GraphicViewPortClass, public BufferClass {

	public:
		GraphicBufferClass(int w, int h, GBC_Enum flags);
		GraphicBufferClass(int w, int h,	void *buffer, long size);
		GraphicBufferClass(int w, int h, void *buffer = 0);
		GraphicBufferClass(void);
		~GraphicBufferClass();

		void DD_Init(GBC_Enum flags);
		void Init(int w, int h, void *buffer, long size, GBC_Enum flags);
		void Un_Init(void);
		void GraphicBufferClass::Attach_DD_Surface (GraphicBufferClass * attach_buffer);
		BOOL Lock(void);
		BOOL Unlock(void);

		LPDIRECTDRAWSURFACE Get_DD_Surface ( void );

	protected:
		LPDIRECTDRAWSURFACE	VideoSurfacePtr;
		DDSURFACEDESC			VideoSurfaceDescription;

};


// ADDRESS_UNRESOLVED
inline int GraphicViewPortClass::Get_LockCount(void)
{
	return (LockCount);
}

// ADDRESS_UNRESOLVED
inline BOOL GraphicViewPortClass::Get_IsDirectDraw(void)
{
	return (IsDirectDraw);
}

// ADDRESS_UNRESOLVED
inline LPDIRECTDRAWSURFACE GraphicBufferClass::Get_DD_Surface ( void )
{
	return ( VideoSurfacePtr );
}

// ADDRESS_UNRESOLVED
inline BOOL GraphicViewPortClass::Lock(void)
{
	BOOL lock = GraphicBuff->Lock();
	if ( !lock ) return(FALSE);

	if (this != GraphicBuff) {
		Attach(GraphicBuff, XPos, YPos,  Width, Height);
	}
	return(TRUE);
}

/// #DECOMP Inline form of Unlock, expanded in place by Scale and Clear.
// 0x00402800
inline BOOL GraphicViewPortClass::Unlock_Inline(void)
{
	BOOL unlock = GraphicBuff->Unlock();
	if (!unlock) return(FALSE);
	if (this != GraphicBuff && IsDirectDraw && !GraphicBuff->LockCount) {
		Offset = 0;
	}
	return(TRUE);
}

// ADDRESS_UNRESOLVED
inline long GraphicViewPortClass::Get_Offset(void)
{
	return(Offset);
}

// ADDRESS_UNRESOLVED
inline int GraphicViewPortClass::Get_Height(void)
{
	return(Height);
}

// ADDRESS_UNRESOLVED
inline int GraphicViewPortClass::Get_Width(void)
{
	return(Width);
}

// ADDRESS_UNRESOLVED
inline int GraphicViewPortClass::Get_XAdd(void)
{
	return(XAdd);
}

// ADDRESS_UNRESOLVED
inline int GraphicViewPortClass::Get_XPos(void)
{
	return(XPos);
}

// ADDRESS_UNRESOLVED
inline int GraphicViewPortClass::Get_YPos(void)
{
	return(YPos);
}

// ADDRESS_UNRESOLVED
inline GraphicBufferClass *GraphicViewPortClass::Get_Graphic_Buffer(void)
{
	return (GraphicBuff);
}

// ADDRESS_UNRESOLVED
inline void	GraphicViewPortClass::Clear(unsigned char color)
{
	if (Lock()){
		Buffer_Clear(this, color);
	}
	Unlock_Inline();
}

// ADDRESS_UNRESOLVED
inline HRESULT	GraphicViewPortClass::Blit(	GraphicViewPortClass& dest, int x_pixel, int y_pixel, int dx_pixel,
				int dy_pixel, int pixel_width, int pixel_height, BOOL trans)
{
	HRESULT		return_code=0;

	if ( IsDirectDraw && dest.IsDirectDraw ){
	return(DD_Linear_Blit_To_Linear( dest, XPos+x_pixel, YPos+y_pixel
								, dest.Get_XPos()+dx_pixel, dest.Get_YPos()+dy_pixel
								, pixel_width, pixel_height, trans));
	} else {

		if (Lock()){
			if (dest.Lock()){
				return_code=(Linear_Blit_To_Linear(this, &dest, x_pixel, y_pixel
														, dx_pixel, dy_pixel
														, pixel_width, pixel_height, trans));
			}
			dest.Unlock();
		}
		Unlock();
	}

	return ( return_code );
}

// ADDRESS_UNRESOLVED
inline HRESULT	GraphicViewPortClass::Blit(	GraphicViewPortClass& dest, int dx, int dy, BOOL trans)
{
	HRESULT		return_code=0;


	if ( IsDirectDraw && dest.IsDirectDraw ){
	return(DD_Linear_Blit_To_Linear( dest, XPos, YPos
								, dest.Get_XPos()+dx, dest.Get_YPos()+dy
								, Width, Height, trans));
	} else {

		if (Lock()){
			if (dest.Lock()){
				return_code=(Linear_Blit_To_Linear(this, &dest, 0, 0
														, dx, dy
														, Width, Height, trans));
			}
			dest.Unlock();
		}
		Unlock();
	}

	return (return_code);
}

/// #DECOMP Destination-first max operands.
// ADDRESS_UNRESOLVED
inline HRESULT	GraphicViewPortClass::Blit(	GraphicViewPortClass& dest, BOOL trans)
{
	HRESULT		return_code=0;


	if ( IsDirectDraw && dest.IsDirectDraw ){
	return(DD_Linear_Blit_To_Linear( dest, XPos, YPos
								, dest.Get_XPos(), dest.Get_YPos()
								, max( dest.Get_Width(), Width)
								, max( dest.Get_Height(), Height)
								, trans));
	} else {

		if (Lock()){
			if (dest.Lock()){
				return_code=(Linear_Blit_To_Linear(this, &dest, 0, 0
														, 0, 0
														, Width, Height, trans));
			}
			dest.Unlock();
		}
		Unlock();
	}

	return (return_code);
}

// ADDRESS_UNRESOLVED
inline BOOL	GraphicViewPortClass::Scale(	GraphicViewPortClass &dest, int src_x, int src_y, int dst_x,
					int dst_y, int src_w, int src_h, int dst_w, int dst_h, BOOL trans, char *remap)
{
	BOOL	return_code=0;
	if (Lock()){
		if (dest.Lock()){
			return_code = (Linear_Scale_To_Linear(this, &dest, src_x, src_y, dst_x, dst_y, src_w, src_h, dst_w, dst_h, trans, remap));
		}
		dest.Unlock_Inline();
	}
	Unlock_Inline();
	return ( return_code );
}

// ADDRESS_UNRESOLVED
inline BOOL	GraphicViewPortClass::Scale(	GraphicViewPortClass &dest, int src_x, int src_y, int dst_x,
					int dst_y, int src_w, int src_h, int dst_w, int dst_h, char *remap)
{
	BOOL	return_code=0;
	if (Lock()){
		if (dest.Lock()){
			return_code = (Linear_Scale_To_Linear(this, &dest, src_x, src_y, dst_x, dst_y, src_w, src_h, dst_w, dst_h, FALSE, remap));
		}
		dest.Unlock();
	}
	Unlock();
	return ( return_code );
}

// ADDRESS_UNRESOLVED
inline BOOL	GraphicViewPortClass::Scale(	GraphicViewPortClass &dest, BOOL trans, char *remap)
{
	BOOL	return_code=0;
	if (Lock()){
		if (dest.Lock()){
			return_code = (Linear_Scale_To_Linear(this,	&dest, 0, 0, 0, 0, Width, Height, dest.Get_Width(), dest.Get_Height(), trans, remap));
		}
		dest.Unlock();
	}
	Unlock();
	return ( return_code );
}

// ADDRESS_UNRESOLVED
inline BOOL	GraphicViewPortClass::Scale(	GraphicViewPortClass &dest, char *remap)
{
	BOOL	return_code=0;
	if (Lock()){
		if (dest.Lock()){
			return_code = (Linear_Scale_To_Linear(this, &dest, 0, 0, 0, 0, Width, Height, dest.Get_Width(), dest.Get_Height(), FALSE, remap));
		}
		dest.Unlock();
	}
	Unlock();
	return ( return_code );
}

// ADDRESS_UNRESOLVED
inline int GraphicViewPortClass::Get_Pitch(void)
{
	return(Pitch);
}

LAYOUT_CHECK(GraphicViewPortOriginalSize, sizeof(GraphicViewPortClass) == 0x28);
LAYOUT_CHECK(GraphicBufferOriginalSize, sizeof(GraphicBufferClass) == 0xA4 && sizeof(DDSURFACEDESC) == 0x6C);
#endif
