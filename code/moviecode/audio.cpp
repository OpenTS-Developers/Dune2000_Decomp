/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "audio.h"
#include "monochrm.h"

#include <stdio.h>

// 0x004F060C
LPDIRECTSOUND Direct_Sound_Object = 0;
// 0x004F0610
LPDIRECTSOUNDBUFFER DDSoundBuffer = 0;
// 0x004F0614 Never referenced.
unsigned int gAudioUnknown004F0614 = 0;
// 0x004F0618 Never referenced.
unsigned int gAudioUnknown004F0618 = 0;

// 0x00401AB0
int Audio_Init(HWND window)
{
	char text[200];

	if (DirectSoundCreate(NULL, &Direct_Sound_Object, NULL) != DS_OK) {
		/// #BUG Prints the object pointer instead of the HRESULT.
		// 0x004D91AC
		sprintf(text, "Failed to create Direct_Sound_Object : %ld", Direct_Sound_Object);
		// 0x004D9198
		MessageBox(window, text, "Audio_Init Error", MB_OK);
		return 0;
	}

	if (Direct_Sound_Object->SetCooperativeLevel(window, DSSCL_EXCLUSIVE) != DS_OK) {
		// 0x004D9160
		Debug_Printf("!! Failure to obtain exclusive use of sound card !!\r\n");
		Direct_Sound_Object->Release();
		Direct_Sound_Object = NULL;
		return 0;
	}

	WAVEFORMATEX wave;
	DSBUFFERDESC desc;
	memset(&desc, 0, sizeof(desc));
	memset(&wave, 0, sizeof(wave));
	desc.dwSize = sizeof(desc);
	desc.dwFlags = DSBCAPS_PRIMARYBUFFER;
	wave.wFormatTag = WAVE_FORMAT_PCM;
	wave.nChannels = 1;
	wave.nSamplesPerSec = 22050;
	wave.wBitsPerSample = 16;
	wave.nBlockAlign = 2;
	wave.nAvgBytesPerSec = 44100;
	if (Direct_Sound_Object->CreateSoundBuffer(&desc, &DDSoundBuffer, NULL) < 0) {
		/// #BUG Direct_Sound_Object is not released on this failure.
		// 0x004D9134
		Debug_Printf("Failure to create primary sound buffer.\r\n");
		return 0;
	}
	DDSoundBuffer->SetFormat(&wave);
	return 1;
}

// 0x00401C00
void Audio_Uninit(void)
{
	if (DDSoundBuffer) {
		DDSoundBuffer->Stop();
		DDSoundBuffer->Release();
		DDSoundBuffer = NULL;
	}
	if (Direct_Sound_Object) {
		Direct_Sound_Object->Release();
		Direct_Sound_Object = NULL;
	}
}
