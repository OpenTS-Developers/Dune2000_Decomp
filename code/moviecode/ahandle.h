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

#include "vqaplay.h"

#include <dsound.h>
#include <windows.h>

typedef long (__cdecl *AHANDLE_FILL_CALLBACK)(struct _VQAHandleP *vqap);
typedef long (__cdecl *AHANDLE_DONE_CALLBACK)(struct _VQAHandleP *vqap, unsigned long buffer);

struct AhandleInitParams
{
	unsigned short SampleRate;
	unsigned char Channels;
	unsigned char BitsPerSample;
	unsigned long Flags;
	AHANDLE_FILL_CALLBACK FillCallback;
	AHANDLE_DONE_CALLBACK DoneCallback;
};

#define AHANDLEF_IS_PAUSED (1 << 0)

struct Ahandle {

	enum {
		MAX_HANDLES = 1,
		MAX_BUFFERS = 2,
	};

	BOOL Used;
	unsigned int Volume;
	unsigned short SampleRate;
	unsigned char Channels;
	unsigned char BitsPerSample;
	char Reserved1[8];
	unsigned long LastPlaybackPosition;
	unsigned long LastTimerTick;
	unsigned long TickCount;
	unsigned long InitFlags;
	unsigned long Flags;
	char Reserved2[20];
	int AudioBufReadIndex;
	int AudioBufWriteIndex;
	BOOL AudioBufInUse[MAX_BUFFERS];
	void * AudioBuf[MAX_BUFFERS];
	unsigned long AudioBufSize[MAX_BUFFERS];
	UINT TimerHandle;
	DSBUFFERDESC BufferDesc;
	WAVEFORMATEX DsBuffFormat;
	LPDIRECTSOUNDBUFFER SecondaryBufferPtr;
	unsigned long SecondaryBufferSize;
	unsigned long ChunksMovedToAudioBuffer;
	unsigned long LastChunkPosition;
	unsigned long EndLastAudioChunk;
	CRITICAL_SECTION CriticalSection;
	LONG SuspendAudioCallback;
};

unsigned long __cdecl Simple_Timer_Callback_Audio_Handler(VQAHandle *vqa);
unsigned long __cdecl Timer_Callback_Audio_Handler(VQAHandle *vqa);

long __cdecl Lock_Audio_Handler(void);
long __cdecl Unlock_Audio_Handler(void);
long __cdecl Stream_Audio_Handler(VQAHandle *vqa, long action, void *buffer, long nbytes);

#include "../layoutcheck.h"
LAYOUT_CHECK(AhandleOriginalSize, sizeof(Ahandle) == 0xB8);
