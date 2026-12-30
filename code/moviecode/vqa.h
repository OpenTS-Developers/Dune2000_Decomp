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

#ifndef DUNE_VQA_H
#define DUNE_VQA_H

#include <windows.h>
#include "wnd_File.h"
#include "vqaplay.h"
#include "palette.h"
#include "../layoutcheck.h"

typedef void * (*VQA_SURF_LOCK_CALLBACK) (void);
typedef BOOL (*VQA_SURF_UNLOCK_CALLBACK) (void);
typedef void (*VQA_SURF_DRAW_CALLBACK) (void);
typedef int (*VQA_SURF_PITCH_CALLBACK) (void);

#define PLAY_LAST_FRAME			-1

#define CACHE_REST_OF_FILE		0

#define CACHE_NO_ERROR			-1
#define CACHE_EOF				-2
#define CACHE_FAILED_MEM_ALLOC	-3
#define CACHE_OPEN_FILE_ERROR	-4
#define CACHE_READ_ERROR		-5

#define VQA_PLAY_NO_ERROR		0
#define VQA_PLAY_USER_BREAK		1

#define VIDEO_SYSTEM_PALETTED_8		0
#define VIDEO_SYSTEM_HIGH_COLOR_16	1
#define VIDEO_SYSTEM_TRUE_COLOR_24	2

enum {
	VQACF_PLAY_FROM_MIXFILE = 1 << 0,
	VQACF_USE_LOOPS = 1 << 1,
	VQACF_CACHE_LOOPS = 1 << 2,
};

struct VQACacheHeader {
	long			file_size;
	long			file_offset;
	long			file_buffer_pos;
	unsigned char	*file_buffer;
};

class VQAClass
{
	private:
		VQA_SURF_PITCH_CALLBACK SurfacePitchCallback;
		StandardFileClass FileHandle;
		BOOL IsFileOpen;
		char Filename[MAX_PATH];
		VQAConfig Config;
		VQAHandle * Handle;
		char Palette[SIZE_OF_PALETTE * 3];
		int CurrentFrame;
		int TotalFrames;
		int DesiredColorMode;
		int PrimaryColorMode;
		BOOL IsOpen;
		int Width;
		int Height;
		int DrawBufferWidth;
		int DrawBufferHeight;
		BOOL HasPaletteChanged;
		int Flags;
		VQACacheHeader Cache;
		VQA_SURF_LOCK_CALLBACK SurfaceLockCallback;
		VQA_SURF_UNLOCK_CALLBACK SurfaceUnlockCallback;
		VQA_SURF_DRAW_CALLBACK SurfaceDrawCallback;
		int Event3Frame;
		BOOL IsPaused;

	public:
		VQAClass(char const * filename, int flags, VQA_SURF_LOCK_CALLBACK surface_lock, VQA_SURF_UNLOCK_CALLBACK surface_unlock, VQA_SURF_DRAW_CALLBACK surface_draw, VQA_SURF_PITCH_CALLBACK surface_pitch, int frame_rate, int draw_rate);
		~VQAClass (void);

		BOOL Open_And_Load_Buffers(void);
		BOOL Set_Loop(int loop_id, int iterations);
		BOOL Set_Loop(int start, int end, int iterations);
		void Seek_To_Frame(int frame);
		int Play_VQA(int last_frame_to_play);
		void Close_And_Free_VQA(void);
		void Reset_VQA(void);
#if DUNE_PATCH <= 103
		BOOL Set_Draw_Buffer(void * buffer, int buffer_width, int buffer_height, int x_offset, int y_offset);
#else
		bool Set_Draw_Buffer(void * buffer, int buffer_width, int buffer_height, int x_offset, int y_offset);
#endif
		long Cache_VQA(unsigned long bytes_to_cache);

		int Get_Desired_Color_Mode(void);
		void Set_Primary_Color_Mode(int mode);

		int Get_VQA_Width(void);
		int Get_VQA_Height(void);

		void Handle_Palette_Event(void *buffer);
		void Handle_Codebook_Event(void *buf, unsigned int num);
		void *Handle_Lock_Event(void);
		BOOL Handle_Unlock_Event(void);

		void Set_DirectDraw_Palette(void);

		long CCFileHandler(long action, void * buffer, long nbytes);
		long CacheHandler(long action, void * buffer, long nbytes);
};
LAYOUT_CHECK(VQAClassSizeCheck, sizeof(VQAClass) == 0x620);

void Select_Video_System_Resolution(int movie_width, int movie_height, int movie_mode, int *width, int *height, int *mode);
void Get_Video_System_Resolution(int *width, int *height, int *mode);
void Setup_Video_System(int width, int height, int mode);
void Reset_Video_System(void);

class GraphicBufferClass;
extern GraphicBufferClass *VQASoftwareBuffer;
extern GraphicBufferClass *VQASecondSoftwareBuffer;
extern GraphicBufferClass *VQAVideoBuffer;
extern GraphicBufferClass *VQAVisibleBuffer;
extern "C" {
extern unsigned short *HicolorTable;
}
extern int VQAGraphWidth;
extern int VQAGraphHeight;
extern int VQAGraphMode;

#endif
