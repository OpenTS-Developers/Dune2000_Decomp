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

#line 15 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Movies.cpp"
#include "movies.h"

#include "../winmain.h"
#include "assert.h"
#include "bitblit.h"
#include "ddstuff.h"
#include "gbuffer.h"
#include "monochrm.h"
#include "option.h"
#include "scale.h"
#include "vqa.h"

#include <string.h>

// 0x004D92C4
int MovieDrawRateOverride = -1;
// 0x004D92C8
int MovieFrameRate = -1;
// 0x004D92CC
int MovieDrawRate = -1;
// 0x004D92D0
int MovieLoopEndFrame = -1;
// 0x004D92D4
int MovieLoopIterations = -1;
// 0x004F0EB8
VQAClass *MovieObject = NULL;
// 0x004F0EBC
GraphicBufferClass *MovieWorkingBuffer = NULL;
// 0x004F0EC0
int MovieLoopByFrames = FALSE;
// 0x004F0EC4
int MovieLoopId = 0;
// 0x004F0EC8
int MovieLoopStartFrame = 0;
// 0x004F0ECC
int MovieAlternatePlayback = FALSE;
// 0x004F0ED0
int MoviePlaybackMode = MOVIE_PLAY_ONCE;

// 0x00403450
long Audio_Handler_Dummy(void)
{
	return(1);
}

// 0x00403460
int Play_VQA(const char *filename)
{
	int flags = 0;

	if (Get_Option(OPTION_PLAY_FROM_MIXFILE)) {
		flags |= VQACF_PLAY_FROM_MIXFILE;
	}
	if (MoviePlaybackMode == MOVIE_PLAY_LOOPED) {
		flags |= VQACF_USE_LOOPS;
		if (MovieAlternatePlayback) {
			flags |= VQACF_CACHE_LOOPS;
		}
	}

	int frame_rate = MovieDrawRateOverride;
	int draw_rate;
	if (frame_rate == -1) {
		frame_rate = MovieFrameRate;
		draw_rate = MovieDrawRate;
	} else {
		draw_rate = frame_rate;
	}

#line 171 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Movies.cpp"
	assert(MovieObject == NULL);
#line 87 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Movies.cpp"
	MovieObject = new VQAClass(
		filename,
		flags,
		Movie_Lock_Surface,
		Movie_Unlock_Surface,
		Movie_Blit_To_Screen,
		Movie_Get_Surface_Pitch,
		frame_rate,
		draw_rate);
	if (!MovieObject) {
		MessageBox(MainWindow, "Failed to create VQAClass object", "Oh no!", MB_ICONEXCLAMATION);
		return(FALSE);
	}

	if (flags & VQACF_PLAY_FROM_MIXFILE) {
		int errval = MovieObject->Cache_VQA(CACHE_REST_OF_FILE);
		if (errval != CACHE_NO_ERROR && errval != CACHE_EOF) {
			delete MovieObject;
			MovieObject = NULL;
			MessageBox(MainWindow, "Failed to cache movie", "Oh no!", MB_ICONEXCLAMATION);
			return(FALSE);
		}
		Debug_Printf("Movie cached.\r\n");
	}

	if (!MovieObject->Open_And_Load_Buffers()) {
		MessageBox(MainWindow, "Failed to open the movie", "Oh no!", MB_ICONEXCLAMATION);
		delete MovieObject;
		MovieObject = NULL;
		return(FALSE);
	}

	int width;
	int height;
	int color_mode;
	Select_Video_System_Resolution(MovieObject->Get_VQA_Width(), MovieObject->Get_VQA_Height(), MovieObject->Get_Desired_Color_Mode(), &width, &height, &color_mode);
	if (color_mode == 4) {
		color_mode = 1;
	}
	height = gScreenHeight;
	Setup_Video_System(width, height, color_mode);
	if (color_mode == 1 || color_mode == 4) {
		MovieObject->Set_Primary_Color_Mode(GetPrimaryColorMode());
	}

	if (Get_Option(OPTION_SCALE_320X200_TO_640X400) || Get_Option(OPTION_SOFTWARE_BUFFER)) {
		MovieWorkingBuffer = VQASoftwareBuffer;
	} else if (Get_Option(OPTION_NO_BUFFER)) {
		MovieWorkingBuffer = VQAVisibleBuffer;
	} else {
		MovieWorkingBuffer = VQAVideoBuffer;
	}
	MovieObject->Set_Draw_Buffer(NULL, width, height, 0, 0);

	unsigned int bytes_to_clear = width * height;
	if (color_mode == 1 || color_mode == 4) {
		bytes_to_clear *= 2;
	}
	MovieWorkingBuffer->Lock();
	memset((void *)MovieWorkingBuffer->Get_Offset(), 0, bytes_to_clear);
	MovieWorkingBuffer->Unlock();

	int start_frame = 0;
	int iterations = 0;
	int end_frame = PLAY_LAST_FRAME;
	if (Get_Option(OPTION_USE_LOOPS)) {
		start_frame = MovieLoopStartFrame;
		if (MovieLoopEndFrame >= 0) {
			end_frame = MovieLoopEndFrame;
		}
		iterations = MovieLoopIterations;
		if (MoviePlaybackMode == MOVIE_PLAY_LOOPED) {
			if (MovieLoopByFrames == FALSE) {
				MovieObject->Set_Loop(MovieLoopId, iterations);
			} else {
				MovieObject->Set_Loop(start_frame, end_frame, iterations);
			}
		}
	}

	do {
		if (MoviePlaybackMode == MOVIE_PLAY_SEEK || start_frame) {
			MovieObject->Seek_To_Frame(start_frame);
		}
		int return_code = MovieObject->Play_VQA(end_frame);
		if (MoviePlaybackMode == MOVIE_PLAY_LOOPED) {
			iterations = 0;
		}
		MovieObject->Reset_VQA();
		if (return_code == VQA_PLAY_USER_BREAK) {
			iterations = 0;
		} else if (iterations > 0) {
			iterations--;
		}
	} while (iterations != 0);

	MovieObject->Close_And_Free_VQA();
	delete MovieObject;
	MovieObject = NULL;

	Reset_Video_System();

	return(TRUE);
}

// 0x00403870
void *Movie_Lock_Surface(void)
{
	MovieWorkingBuffer->Lock();
	return((void *)MovieWorkingBuffer->Get_Offset());
}

// 0x00403890
int Movie_Get_Surface_Pitch(void)
{
	return(MovieWorkingBuffer->Get_Pitch());
}

// 0x004038A0
int Movie_Unlock_Surface(void)
{
	return(MovieWorkingBuffer->Unlock());
}

// 0x004038B0
void Movie_Blit_To_Screen(void)
{
	if (Get_Option(OPTION_SCALE_320X200_TO_640X400)) {
		MovieWorkingBuffer->Scale(*VQAVisibleBuffer, 0, 0, 0, 0, 320, 200, 640, 400, FALSE, NULL);
	} else if (!Get_Option(OPTION_NO_BUFFER)) {
		MovieWorkingBuffer->Blit(*VQAVisibleBuffer);
	}
}
