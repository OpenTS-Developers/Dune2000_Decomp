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

#line 15 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Vqa.cpp"
#include "vqa.h"

#include "../winmain.h"
#include "clear.h"
#include "ddstuff.h"
#include "gametime.h"
#include "gbuffer.h"
#include "monochrm.h"
#include "option.h"
#include "palette.h"
#include "unvqtblc.h"

#include "ahandle.h"

#include "vqaplayp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// #TODO What indexes this unreferenced table of 128 binary values?
/// #DECOMP The leading zero stays; the shortened initializer does not match.
// 0x004DB710 128 values of 0 and 1; never referenced.
int gVQAUnknown004DB710[128] = {
	0,	0,	0,	0,	0,	0,
	0,	0,	0,	0,	0,	0,
	0,	0,	0,	0,	0,	0,
	0,	1,	0,	0,	0,	0,
	0,	1,	0,	0,	0,	0,
	0,	0,	0,	1,	0,	1,
	0,	0,	0,	0,	0,	1,
	0,	1,	0,	0,	0,	0,
	0,	1,	0,	1,	1,	0,
	0,	0,	0,	1,	0,	1,
	0,	0,	1,	0,	0,	1,
	0,	1,	1,	0,	1,	0,
	0,	1,	0,	1,	1,	0,
	1,	0,	0,	1,	0,	1,
	1,	1,	1,	0,	0,	1,
	0,	1,	1,	0,	1,	1,
	0,	1,	0,	1,	1,	1,
	1,	1,	0,	1,	0,	1,
	1,	1,	1,	1,	0,	1,
	1,	1,	1,	1,	1,	1,
	1,	1,	0,	1,	1,	1,
	1,	1
};

// 0x004F0EEC
int VQAGraphWidth = 0;
// 0x004F0EF0
int VQAGraphHeight = 0;
// 0x004F0EF4
int VQAGraphMode = VIDEO_SYSTEM_PALETTED_8;

long __cdecl VQACCFileHandler(VQAHandle * vqa, long action, void * buffer, long nbytes);
long VQACacheHandler(VQAHandle * vqa, long action, void * buffer, long nbytes);
long __cdecl VQAEventHandler(VQAHandle * vqa, long action, void * buffer, long nbytes);
long __cdecl VQAMemoryHandler(VQAHandle * vqa, long action, void * buffer, long nbytes);

/// #DECOMP Stands in for code before Play_VQA that the linker dropped: runtime calls.
void * FORCE_REFERENCES_VQA(void * a)
{
	free(a);
	return(malloc(1));
}

// 0x00405FA0
void Setup_Video_System(int width, int height, int mode)
{
	switch (mode) {

		case VIDEO_SYSTEM_TRUE_COLOR_24:
			Set_Video_Mode(width, height, 24);
			VQASoftwareBuffer = new GraphicBufferClass(width * 3, height, (void *)NULL);
			VQASecondSoftwareBuffer = new GraphicBufferClass(width * 3, height, (void *)NULL);
			VQAVisibleBuffer = new GraphicBufferClass(width, height, (GBC_Enum)(GBC_VISIBLE | GBC_VIDEOMEM));
			VQAVideoBuffer = new GraphicBufferClass(width, height, GBC_VIDEOMEM);
			VQAGraphWidth = width;
			VQAGraphHeight = height;
			VQAGraphMode = VIDEO_SYSTEM_TRUE_COLOR_24;
			break;

		case VIDEO_SYSTEM_HIGH_COLOR_16:
			Set_Video_Mode(width, height, 16);
			VQASoftwareBuffer = new GraphicBufferClass(width * 2, height, (void *)NULL);
			VQASecondSoftwareBuffer = new GraphicBufferClass(width * 2, height, (void *)NULL);
			VQAVisibleBuffer = new GraphicBufferClass(width, height, (GBC_Enum)(GBC_VISIBLE | GBC_VIDEOMEM));
			VQAVideoBuffer = new GraphicBufferClass(width, height, GBC_VIDEOMEM);
			VQAGraphWidth = width;
			VQAGraphHeight = height;
			VQAGraphMode = VIDEO_SYSTEM_HIGH_COLOR_16;
			break;

		default:
			Set_Video_Mode(width, height, 8);
			VQASoftwareBuffer = new GraphicBufferClass(width, height, (void *)NULL);
			VQASecondSoftwareBuffer = new GraphicBufferClass(width, height, (void *)NULL);
			VQAVisibleBuffer = new GraphicBufferClass(width, height, (GBC_Enum)(GBC_VISIBLE | GBC_VIDEOMEM));
			VQAVideoBuffer = new GraphicBufferClass(width, height, GBC_VIDEOMEM);
			VQAGraphWidth = width;
			VQAGraphHeight = height;
			VQAGraphMode = VIDEO_SYSTEM_PALETTED_8;
			break;

	}

	VQASoftwareBuffer->Clear();
	VQASecondSoftwareBuffer->Clear();
}

// 0x004063C0
void Reset_Video_System(void)
{
	delete VQAVideoBuffer;
	VQAVideoBuffer = NULL;
	delete VQAVisibleBuffer;
	VQAVisibleBuffer = NULL;
	delete VQASecondSoftwareBuffer;
	VQASecondSoftwareBuffer = NULL;
	delete VQASoftwareBuffer;
	VQASoftwareBuffer = NULL;

	Reset_Video_Mode();

	VQAGraphWidth = 0;
	VQAGraphHeight = 0;
	VQAGraphMode = VIDEO_SYSTEM_PALETTED_8;
}

// 0x00406460
void Select_Video_System_Resolution(int movie_width, int movie_height, int movie_mode, int *width, int *height, int *mode)
{
	*mode = movie_mode;

	if (!Get_Option(OPTION_AUTOMATIC_RESOLUTION)) {
		if (Get_Option(OPTION_SCALE_320X200_TO_640X400)) {
			*width = 640;
			*height = 400;
			return;
		}
		if (Get_Option(OPTION_RESOLUTION_640X400)) {
			*width = 640;
			*height = 400;
			return;
		}
		if (Get_Option(OPTION_RESOLUTION_640X480)) {
			*width = 640;
			*height = 480;
			return;
		}
	}

	if (movie_mode != VIDEO_SYSTEM_PALETTED_8) {
		*width = 640;
		*height = 480;
		return;
	}

	if (movie_width <= 320 && movie_height <= 200) {
		*width = 640;
		*height = 400;
		return;
	}
	if (movie_width <= 640 && movie_height <= 400) {
		*width = 640;
		*height = 400;
		return;
	}
	if (movie_width <= 640 && movie_height <= 480) {
		*width = 640;
		*height = 480;
		return;
	}
	if (movie_width <= 800 && movie_height <= 600) {
		*width = 800;
		*height = 600;
		return;
	}
	if (movie_width <= 1024 && movie_height <= 768) {
		*width = 1024;
		*height = 768;
		return;
	}

	*width = 640;
	*height = 480;
}

// 0x004065B0
void Get_Video_System_Resolution(int *width, int *height, int *mode)
{
	*width = VQAGraphWidth;
	*height = VQAGraphHeight;
	*mode = VQAGraphMode;
}

// 0x004065E0
VQAClass::VQAClass(char const * filename, int flags, VQA_SURF_LOCK_CALLBACK surface_lock, VQA_SURF_UNLOCK_CALLBACK surface_unlock, VQA_SURF_DRAW_CALLBACK surface_draw, VQA_SURF_PITCH_CALLBACK surface_pitch, int frame_rate, int draw_rate)
{
	unsigned char buffer;

	VQA_DefaultConfig(&Config);

	Flags = flags;

	Config.Owner = this;

	/// #BUG Config.ImageBuf gets the address of a constructor local.
	Config.ImageBuf = &buffer;

	Config.DrawFlags = VQACFGF_TOPLEFT;

	if (!Get_Option(OPTION_NO_BUFFER)) {
		Config.DrawFlags |= VQACFGF_BUFFER;
	}

	if (!Get_Option(OPTION_ALLOW_FRAME_SKIP)) {
		Config.DrawFlags |= VQACFGF_NOSKIP;
	}

	if (Get_Option(OPTION_HALF_SIZE)) {
		Config.DrawFlags |= VQACFGF_HALFSIZE;
	}

	if (Get_Option(OPTION_NO_TRANSPARENCY)) {
		Config.DrawFlags |= VQACFGF_NOTRANS;
	}

	Config.OptionFlags |= VQAOPTF_PALOFF;

	if (Flags & VQACF_USE_LOOPS) {
		Config.OptionFlags |= VQAOPTF_LOOPS;
		if (Flags & VQACF_CACHE_LOOPS) {
			Config.OptionFlags |= VQAOPTF_LOOPCACHE;
		}
	} else {
		Config.OptionFlags &= ~VQAOPTF_LOOPS;
	}

	if (Get_Option(OPTION_MONO_DISPLAY)) {
		Config.OptionFlags |= VQAOPTF_MONO;
	} else {
		Config.OptionFlags &= ~VQAOPTF_MONO;
	}

	if (!Get_Option(OPTION_NO_AUDIO)) {
		Config.OptionFlags |= VQAOPTF_AUDIO;
	} else {
		Config.OptionFlags &= ~VQAOPTF_AUDIO;
	}

	Config.ImageWidth = -1;
	Config.ImageHeight = -1;
	Config.X1 = 0;
	Config.Y1 = 0;

	Config.DrawerCallback = NULL;

	Config.FrameRate = frame_rate;

	Config.DrawRate = draw_rate;

	if (Get_Option(OPTION_NO_AUDIO)) {
		Config.NumFrameBufs = 1;
	} else {
		Config.NumFrameBufs = 14;
		Config.OptionFlags |= VQAOPTF_WAITFILL;
	}

	Config.NumCBBufs = -1;

	if (Flags & VQACF_PLAY_FROM_MIXFILE) {
		Config.StreamHandler = VQACacheHandler;
	} else {
		Config.StreamHandler = VQACCFileHandler;
	}

	Config.MemoryHandler = VQAMemoryHandler;
	Config.EventHandler = VQAEventHandler;

	if (Get_Option(OPTION_SIMPLE_TIMER_CALLBACK)) {
		Config.TimerCallback = Simple_Timer_Callback_Audio_Handler;
	} else {
		Config.TimerCallback = Timer_Callback_Audio_Handler;
	}
	Config.RefreshRate = 60;

	Config.AudioHandler = Stream_Audio_Handler;
	Config.HMIBufSize = 8192;

	CurrentFrame = 0;

	Event3Frame = 0;

	TotalFrames = 0;

	strcpy(Filename, filename);

	Width = 0;
	Height = 0;
	DrawBufferWidth = 0;
	DrawBufferHeight = 0;
	PrimaryColorMode = COLORMODE_INVALID;
	HasPaletteChanged = FALSE;
	SurfaceLockCallback = surface_lock;
	SurfaceUnlockCallback = surface_unlock;
	SurfaceDrawCallback = surface_draw;
	SurfacePitchCallback = surface_pitch;
	IsFileOpen = FALSE;

	IsOpen = FALSE;

	IsPaused = FALSE;
}

// 0x004068C0
VQAClass::~VQAClass(void)
{
#line 277 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Vqa.cpp"
	assert(IsFileOpen == FALSE);
#line 337 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Vqa.cpp"
}

// 0x00406930
long VQAClass::Cache_VQA(unsigned long bytes_to_cache)
{
	if (!IsFileOpen) {
		IsFileOpen = FileHandle.Open(Filename, MODE_READ_ONLY);
#line 301 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Vqa.cpp"
		assert(IsFileOpen);
#line 347 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Vqa.cpp"
		if (!IsFileOpen) {
			return(CACHE_OPEN_FILE_ERROR);
		}

		Cache.file_size = FileHandle.Query_Size();
		Cache.file_buffer_pos = 0;
		Cache.file_offset = 0;
		Cache.file_buffer = (unsigned char *)VQAMemoryHandler(Handle, VQAMEM_ALLOC, NULL, Cache.file_size);
		if (!Cache.file_buffer) {
			FileHandle.Close();
			IsFileOpen = FALSE;
			return(CACHE_FAILED_MEM_ALLOC);
		}
	}

	if (bytes_to_cache == CACHE_REST_OF_FILE) {
		bytes_to_cache = Cache.file_size - Cache.file_offset;
	} else {
#if DUNE_PATCH <= 102
		if (Cache.file_offset + bytes_to_cache > Cache.file_size) {
#else
		if ((int)(Cache.file_offset + bytes_to_cache) > Cache.file_size) {
#endif
			bytes_to_cache = Cache.file_size - Cache.file_offset;
		}
	}

	if ((unsigned long)FileHandle.Read(Cache.file_buffer + Cache.file_offset, bytes_to_cache) != bytes_to_cache) {
		FileHandle.Close();
		IsFileOpen = FALSE;
		Cache.file_buffer_pos = 0;
		Cache.file_offset = 0;
		return(CACHE_READ_ERROR);
	}

	Cache.file_offset += bytes_to_cache;
	if (Cache.file_offset >= Cache.file_size) {
		FileHandle.Close();
		IsFileOpen = FALSE;
		return(CACHE_EOF);
	}
	return(CACHE_NO_ERROR);
}

// 0x00406A90
long VQAClass::CacheHandler(long action, void * buffer, long nbytes)
{
	long rc = 0;

	switch (action) {

		case VQACMD_INIT:
		case VQACMD_CLEANUP:
		case VQACMD_OPEN:
		case VQACMD_CLOSE:
			return(0);

		case VQACMD_READ:
			if (nbytes + Cache.file_buffer_pos <= Cache.file_size) {
				memcpy(buffer, Cache.file_buffer + Cache.file_buffer_pos, nbytes);
				Cache.file_buffer_pos += nbytes;
				rc = 0;
				break;
			}
			rc = 1;
			break;

		case VQACMD_WRITE:
			rc = 1;
			break;

		case VQACMD_SEEK:
			switch ((int)buffer) {
				case SEEK_SET:
					Cache.file_buffer_pos = nbytes;
					return(0);

				case SEEK_CUR:
					Cache.file_buffer_pos += nbytes;
					return(0);

				case SEEK_END:
					Cache.file_buffer_pos = Cache.file_size - nbytes - 1;
					return(0);
			}

		default:
			rc = 1;
			break;
	}

	return(rc);
}

// 0x00406B80
void VQAClass::Handle_Palette_Event(void *buffer)
{
	memcpy(Palette, buffer, sizeof(Palette));
	HasPaletteChanged = TRUE;
}

// 0x00406BB0
void VQAClass::Set_DirectDraw_Palette(void)
{
	VQA_Set_DD_Palette(Palette);
}

// 0x00406BC0
BOOL VQAClass::Open_And_Load_Buffers(void)
{
	if (VQA_Open(Filename, &Config, &Handle) != VQAERR_NONE) {
		IsOpen = FALSE;
		return(FALSE);
	}

	VQAHandleP *vqap = (VQAHandleP *)Handle;
	TotalFrames = vqap->NumFrames;
	DesiredColorMode = (unsigned short) vqap->ColorMode;
	Width = vqap->ImageWidth;
	Height = vqap->ImageHeight;

	IsOpen = TRUE;

	return(TRUE);
}

// 0x00406C40
BOOL VQAClass::Set_Loop(int loop_id, int iterations)
{
	if (iterations < 0) {
		iterations = INFINITE_LOOP;
	}
	long rc = VQA_SetLoop(Handle, loop_id, iterations, VQALOOP_JUMP);
	if (rc == VQAERR_NONE) {
		return(TRUE);
	}
	return(FALSE);
}

// 0x00406C70
BOOL VQAClass::Set_Loop(int start, int end, int iterations)
{
	if (start < 0 || start >= TotalFrames) {
		start = 0;
	}
	if (end < 0 || end >= TotalFrames) {
		end = TotalFrames - 1;
	}
	if (iterations < 0) {
		iterations = INFINITE_LOOP;
	}
	long rc = VQA_SetLoop_Internal(Handle, start, end, iterations, VQALOOP_NORMAL);
	if (rc == VQAERR_NONE) {
		return(TRUE);
	}
	return(FALSE);
}

// 0x00406CD0
void VQAClass::Seek_To_Frame(int frame)
{
	if (frame == CurrentFrame) {
		return;
	}

	if (VQA_SeekFrame(Handle, frame, SEEK_SET) != VQAERR_SEEK) {
		CurrentFrame = frame;
	}
}

// 0x00406D10
int VQAClass::Play_VQA(int last_frame_to_play)
{
	BOOL brokeout = FALSE;
	/// #BUG Uninitialized unless color mode 1 or 4 initializes the table.
	BOOL table_initialized;
	long blockw;
	long blockh;
	long cmode;

	if (last_frame_to_play < 0 || last_frame_to_play >= TotalFrames) {
		last_frame_to_play = TotalFrames - 1;
	}
	VQA_SetStop(Handle, last_frame_to_play);

	if (PrimaryColorMode != COLORMODE_INVALID) {
		VQA_GetBlockInfo(Handle, blockw, blockh, cmode);
#line 663 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Vqa.cpp"
		assert(cmode == 1 || cmode == 4);
#line 537 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Vqa.cpp"
		if (cmode == 1) {
			Hicolor_Init_Table(PrimaryColorMode);
			table_initialized = TRUE;
			if (Get_Option(OPTION_ALTERNATE_UNVQ)) {
				VQA_SetUnVQ(Handle, ASM_UnVQ1_4x2_Table, UnVQ2_4x2_Table);
			} else {
				VQA_SetUnVQ(Handle, ASM_UnVQ1_4x4_Table, UnVQ2_4x4_Table);
			}
		} else if (cmode == 4) {
			Hicolor_Init_Table(PrimaryColorMode);
			table_initialized = TRUE;
			if (Get_Option(OPTION_ALTERNATE_UNVQ)) {
				VQA_SetUnVQ(Handle, UnVQ1_4x4_Table, UnVQ1_4x2_Table);
			}
		}
	}

	unsigned long start_time = Get_Game_Time();

	long errval = 0;

	while (
		(errval >= 0 || errval == VQAERR_NOT_TIME || errval == VQAERR_NOBUFFER || errval == VQAERR_SLEEPING || errval == VQAERR_NONE) &&
		!brokeout) {

		WindowsMessageLoop();

		if (GameInFocus && !IsPaused) {

			int pitch = SurfacePitchCallback();
			VQA_Set_DrawBuffer(Handle, NULL, (pitch + DrawBufferWidth) / 2, DrawBufferHeight, 0, gDrawingOffsetY);

			errval = VQA_Play(Handle, VQAMODE_WALK, 0);

			if (errval >= 0) {

				if (HasPaletteChanged) {
					Set_DirectDraw_Palette();
					HasPaletteChanged = FALSE;
				}

				SurfaceDrawCallback();

				if (Get_Option(OPTION_SHOW_FRAME_NUMBER)) {
					HDC dc = GetWindowDC(MainWindow);
					int width;
					int height;
					int mode;
					Get_Video_System_Resolution(&width, &height, &mode);
					char frame_string[8];
					sprintf(frame_string, "%5d", CurrentFrame);
					TextOut(dc, 0, 0, frame_string, strlen(frame_string));
					TextOut(dc, width / 2, height / 2, frame_string, strlen(frame_string));
					ReleaseDC(MainWindow, dc);
				}

				CurrentFrame = errval;
				CurrentFrame++;
			}

			if (gKeyPressPending[VK_ESCAPE]) {
				gKeyPressPending[VK_ESCAPE] = false;
				brokeout = TRUE;
				gPlaybackKeySignal = 0;
			}
		}
	}

	unsigned long end_time = Get_Game_Time();
	float frames_per_sec;
	if ((end_time - start_time) <= 0.0) {
		frames_per_sec = 0.0;
	} else {
		frames_per_sec = ((VQAHandleP *)Handle)->DrawnFrames / ((end_time - start_time) / 1000.0);
	}
	/// #TODO Which calculation used the unreferenced 0.001f constant?
	// 0x004BE000
	static const float unknown004BE000 = 0.001f;
	/// #TODO Which calculation used the unreferenced 90.0f constant?
	// 0x004BE004
	static const float unknown004BE004 = 90.0f;
	Debug_Printf("Frames drawn=%d. Frames/sec=%03.02f. Frames skipped = %d\r\n", ((VQAHandleP *)Handle)->DrawnFrames, frames_per_sec, ((VQAHandleP *)Handle)->SkippedFrames);

	if (table_initialized) {
		Hicolor_Clear_Table();
	}

	if (brokeout) {
		return(VQA_PLAY_USER_BREAK);
	}
	return(VQA_PLAY_NO_ERROR);
}

// 0x00407040
void VQAClass::Close_And_Free_VQA(void)
{
	if (IsOpen) {
		VQA_Close(Handle);
	}
	if ((Flags & VQACF_PLAY_FROM_MIXFILE) && Cache.file_buffer) {
		VQAMemoryHandler(Handle, VQAMEM_FREE, Cache.file_buffer, 0);
	}
}

// 0x00407090
void VQAClass::Reset_VQA(void)
{
	VQA_Reset(Handle);
}

// 0x004070A0
int VQAClass::Get_Desired_Color_Mode(void)
{
	return(DesiredColorMode);
}

// 0x004070B0
#if DUNE_PATCH <= 103
BOOL VQAClass::Set_Draw_Buffer(void * buffer, int buffer_width, int buffer_height, int x_offset, int y_offset)
#else
bool VQAClass::Set_Draw_Buffer(void * buffer, int buffer_width, int buffer_height, int x_offset, int y_offset)
#endif
{
	if (buffer_width == -1) {
		buffer_width = DrawBufferWidth;
	} else {
		DrawBufferWidth = buffer_width;
	}
	if (buffer_height == -1) {
		buffer_height = DrawBufferHeight;
	} else {
		DrawBufferHeight = buffer_height;
	}
	if (x_offset == -1) {
		x_offset = 0;
	}
	if (y_offset == -1) {
		y_offset = 0;
	}

#if DUNE_PATCH <= 103
	if (buffer != NULL) {
		long rc = VQA_Set_DrawBuffer(Handle, (unsigned char *)buffer, buffer_width, buffer_height, x_offset, y_offset);
#line 999 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Vqa.cpp"
		assert(rc == VQAERR_NONE);
#line 683 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Vqa.cpp"
		if (rc != VQAERR_NONE) return(FALSE);
	}
	return(TRUE);
#else
	long rc = VQA_Set_DrawBuffer(Handle, (unsigned char *)buffer, buffer_width, buffer_height, x_offset, y_offset);
#line 999 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Vqa.cpp"
	assert(rc == VQAERR_NONE);
#line 691 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Vqa.cpp"
	return(VQAERR_NONE == rc);
#endif
}

// 0x00407140
void VQAClass::Set_Primary_Color_Mode(int mode)
{
	PrimaryColorMode = mode;
}

// 0x00407150
void VQAClass::Handle_Codebook_Event(void *buf, unsigned int num)
{
	if (PrimaryColorMode != COLORMODE_INVALID) {
		Hicolor_Translate((unsigned short *)buf, num >> 1);
	}
	Event3Frame = CurrentFrame;
}

// 0x00407180
int VQAClass::Get_VQA_Width(void)
{
	return(Width);
}

// 0x00407190
int VQAClass::Get_VQA_Height(void)
{
	return(Height);
}

// 0x004071A0
void *VQAClass::Handle_Lock_Event(void)
{
	return(SurfaceLockCallback());
}

// 0x004071B0
BOOL VQAClass::Handle_Unlock_Event(void)
{
	return(SurfaceUnlockCallback());
}

// 0x004071C0
long VQAClass::CCFileHandler(long action, void * buffer, long nbytes)
{
	long error = 0;
	unsigned char tmp;

	switch (action) {

		case VQACMD_INIT:
			error = 0;
			break;

		case VQACMD_OPEN:
			IsFileOpen = FileHandle.Open((char *)buffer, MODE_READ_ONLY);
#line 1114 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Vqa.cpp"
			assert(IsFileOpen);
#line 751 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Vqa.cpp"
			error = (IsFileOpen == FALSE);
			break;

		case VQACMD_READ:
#line 1131 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Vqa.cpp"
			assert(nbytes > 0);
#line 758 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Vqa.cpp"
			if (FileHandle.Read(buffer, nbytes) != nbytes) {
				error = 1;
			} else {
				error = 0;
			}
			break;

		case VQACMD_WRITE:
			error = 1;
			break;

		case VQACMD_SEEK:
			error = (FileHandle.Seek(nbytes, (int)buffer) == 0);
			break;

		case VQACMD_SEEKPEEK:

			if (nbytes > 0) {
				error = (FileHandle.Seek(nbytes - sizeof(tmp), (int)buffer) == 0);
				if (error == 0) {
					error = (FileHandle.Read(&tmp, sizeof(tmp)) != sizeof(tmp));
				}
			} else {
				error = (FileHandle.Seek(nbytes, (int)buffer) == 0);
				if (error == 0) {
					error = (FileHandle.Read(&tmp, sizeof(tmp)) != sizeof(tmp));
				}
				if (error == 0) {
					error = (FileHandle.Seek(-((int)sizeof(tmp)), SEEK_CUR) == 0);
				}
			}
			break;

		case VQACMD_SIZE:
			*((int *)buffer) = FileHandle.Query_Size();
			error = 0;
			break;

		case VQACMD_CLOSE:
			FileHandle.Close();
			IsFileOpen = FALSE;
			error = 0;
			break;

		case VQACMD_CLEANUP:
			error = 0;
			break;

		default:
			error = (int)buffer;
			break;
	}

	return(error);
}

// 0x00407360
long __cdecl VQACCFileHandler(VQAHandle * vqa, long action, void * buffer, long nbytes)
{
	VQAHandleP *vqap = (VQAHandleP *)vqa;
	VQAConfig *config = &vqap->Config;
	VQAClass *_this = config->Owner;

	return(_this->CCFileHandler(action, buffer, nbytes));
}

// 0x00407380
long VQACacheHandler(VQAHandle * vqa, long action, void * buffer, long nbytes)
{
	VQAHandleP *vqap = (VQAHandleP *)vqa;
	VQAConfig *config = &vqap->Config;
	VQAClass *_this = config->Owner;

	return(_this->CacheHandler(action, buffer, nbytes));
}

// 0x004073A0
long __cdecl VQAMemoryHandler(VQAHandle * vqa, long action, void * buffer, long nbytes)
{
	long error = 0;

	switch (action) {

		case VQAMEM_ALLOC:
			error = (int)malloc(nbytes);
			break;

		case VQAMEM_FREE:
			free(buffer);
			error = 0;
			break;

		case VQAMEM_LOCK:
		case VQAMEM_UNLOCK:
			error = (int)buffer;
			break;

		default:
			error = 0;
			break;

		case VQAMEM_QUERYSIZE:
			*((int *)buffer) = -1;
			error = 0;
			break;

	}
	return(error);
}

// 0x00407400
long __cdecl VQAEventHandler(VQAHandle * vqa, long action, void * buffer, long nbytes)
{
	VQAHandleP *vqap = (VQAHandleP *)vqa;
	VQAConfig *config = &vqap->Config;
	VQAClass *_this = config->Owner;

	long error = 0;

	switch (action) {

		case VQAEVENT_PALETTE:
			VQA_ScalePalette((unsigned char *)buffer);
			_this->Handle_Palette_Event(buffer);
			error = 0;
			break;

		case VQAEVENT_CODEBOOK:
			_this->Handle_Codebook_Event(buffer, nbytes);
			error = 0;
			break;

		case VQAEVENT_LOCK:
			error = (int)_this->Handle_Lock_Event();
			break;

		case VQAEVENT_UNLOCK:
			_this->Handle_Unlock_Event();
			error = 0;
			break;

		default:
			error = 0;
			break;
	}

	return(error);
}

#if DUNE_PATCH <= 103
// 1.03: 0x00407040
long TestVBIBit(void)
{
	return(0);
}
#endif
