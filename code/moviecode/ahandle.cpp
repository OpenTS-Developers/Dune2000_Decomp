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

#line 15 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Ahandle.cpp"
#include "ahandle.h"

//#include "dsaudio.h"
#include "audio.h"
#include "assert.h"
//#include "dbgprint.h"
#include "gametime.h"
#include "vqaplayp.h"

// 0x004F0540
AHANDLE_FILL_CALLBACK _AhandleFillCallback = NULL;
// 0x004F0544
AHANDLE_DONE_CALLBACK _AhandleDoneCallback = NULL;

// 0x004F0548
Ahandle _handles[Ahandle::MAX_HANDLES] = {0};

long __cdecl Open_Audio_Handler(VQAHandleP *vqap, AhandleInitParams *params, long);
long __cdecl Close_Audio_Handler(VQAHandleP *vqap);
long __cdecl Start_Audio_Handler(VQAHandleP *vqap);
long __cdecl Stop_Audio_Handler(VQAHandleP *vqap);
long __cdecl Play_Audio_Handler(VQAHandleP *vqap);
long __cdecl Pause_Audio_Handler(VQAHandleP *vqap);
long __cdecl Load_Audio_Handler(VQAHandleP *vqap, void *buffer, long nbytes);
void CALLBACK AudioCallback(UINT uTimerID, UINT, DWORD dwUser, DWORD, DWORD);
static unsigned long Get_Playback_Position(VQAHandle *vqa, Ahandle *handle, VQAConfig *config);

static BOOL Move_HMI_Audio_Block_To_Direct_Sound_Buffer(VQAHandleP *vqap);

// 0x00401000
unsigned long __cdecl Timer_Callback_Audio_Handler(VQAHandle *vqa)
{
	VQAHandleP    *vqap = (VQAHandleP *)vqa;
	VQAConfig     *config = &vqap->Config;
	Ahandle       *handle = &_handles[vqap->AudioHandleIndex];
	unsigned long d;
	unsigned long r;
	unsigned long t;

	if (handle->Flags & AHANDLEF_IS_PAUSED) {
//		DebugString("Ahandle: Paused %ld\n", handle->TickCount);
		return(handle->TickCount);
	}

	t = Simple_Timer_Callback_Audio_Handler(NULL);

	d = Get_Playback_Position(vqa, handle, config);

	if (d > 0 && d <= handle->LastPlaybackPosition) {
		if (t != handle->LastTimerTick) {
			d = (t - handle->LastTimerTick);
			handle->LastTimerTick = t;
			handle->TickCount += d;
			return(handle->TickCount);
		}
	} else {
		r = (VQA_TIMETICKS * (d / (vqap->Channels * (vqap->BitsPerSample >> 3))) / vqap->SampleRate);
		handle->LastPlaybackPosition = d;
		handle->LastTimerTick = t;
		handle->TickCount = r;
		return(handle->TickCount);
	}
	return(handle->TickCount);
}

// 0x004010B0
unsigned long Get_Playback_Position(VQAHandle *vqa, Ahandle *audio, VQAConfig *config)
{
	VQAHandleP *vqap = (VQAHandleP *)vqa;

#line 344 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Ahandle.cpp"
	assert(vqap != NULL);
	assert(audio != NULL);
	assert(config != NULL);

	unsigned long s = audio->SecondaryBufferSize;
	assert(s > 0);
#line 93 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Ahandle.cpp"

	unsigned long dma_diff;
	unsigned long totalbytes;
	DWORD				play_cursor;
	DWORD				write_cursor;

	EnterCriticalSection(&audio->CriticalSection);

	long r = vqap->RepeatedBuffers;
	long l = audio->LastChunkPosition;
	long m = audio->ChunksMovedToAudioBuffer;

	totalbytes = config->HMIBufSize * m;

	if (audio->SecondaryBufferPtr &&
		audio->SecondaryBufferPtr->GetCurrentPosition (&play_cursor, &write_cursor) == S_OK) {
		if (l) {
			totalbytes += play_cursor;
		} else {
			if (play_cursor >= (s / 2)) {
				totalbytes += play_cursor - (s / 2);
			} else {
				if (totalbytes > 0) {
					totalbytes += play_cursor + (s / 2);
				}
			}
		}
	}

	LeaveCriticalSection(&audio->CriticalSection);

	dma_diff = totalbytes - config->HMIBufSize * r;
	if (dma_diff > totalbytes) {
		dma_diff = 0;
	}
	return(dma_diff);
}

// 0x004011D0
long __cdecl Stream_Audio_Handler(VQAHandle *vqa, long action, void *buffer, long nbytes)
{
	VQAHandleP *vqap = (VQAHandleP *)vqa;
	VQAConfig *config = &vqap->Config;

	long error;// = VQAERR_NONE;

	switch (action) {

		case VQAAUDIO_INIT:
			config->TimerCallback = Simple_Timer_Callback_Audio_Handler;
			config->RefreshRate = VQA_TIMETICKS;
			error = VQAERR_NONE;
			break;

		case VQAAUDIO_OPEN:
			error = Open_Audio_Handler((VQAHandleP *)vqa, (AhandleInitParams *)buffer, nbytes);
			break;

		case VQAAUDIO_CLOSE:
			error = Close_Audio_Handler((VQAHandleP *)vqa);
			break;

		case VQAAUDIO_START:
			error = Start_Audio_Handler((VQAHandleP *)vqa);
			break;

		case VQAAUDIO_LOAD:
			error = Load_Audio_Handler((VQAHandleP *)vqa, buffer, nbytes);
			break;

		case VQAAUDIO_PAUSE:
			error = Pause_Audio_Handler((VQAHandleP *)vqa);
			break;

		case VQAAUDIO_PLAY:
			error = Play_Audio_Handler((VQAHandleP *)vqa);
			break;

		case VQAAUDIO_STOP:
			error = Stop_Audio_Handler((VQAHandleP *)vqa);
			break;
	}

	return(error);
}

// 0x00401280
long __cdecl Open_Audio_Handler(VQAHandleP *vqap, AhandleInitParams *params, long param_size)
{
//	DebugString("Opening VQ audio handler\n");
//	DebugString("Current thread ID is %08x\n", GetCurrentThreadId());

	int index = 0;
	while (index < Ahandle::MAX_HANDLES) {
		if (!_handles[index].Used) {
			break;
		}
		index++;
	}

	if (index != Ahandle::MAX_HANDLES && param_size == sizeof(AhandleInitParams)) {

		VQAConfig *config = &vqap->Config;

		vqap->AudioHandleIndex = index;

		Ahandle *handle = &_handles[index];
		memset(handle, 0, sizeof(*handle));
		handle->Used = TRUE;
		handle->Volume = config->Volume;

		InitializeCriticalSection(&handle->CriticalSection);

		if (config->AudioRate != -1) {
			handle->SampleRate = config->AudioRate;
		} else {
			if (config->FrameRate != vqap->FrameRate) {
				handle->SampleRate = params->SampleRate * (unsigned)config->FrameRate / vqap->FrameRate;
			} else {
				handle->SampleRate = params->SampleRate;
			}
		}

		handle->Channels = params->Channels;
		handle->BitsPerSample = params->BitsPerSample;
		handle->InitFlags = params->Flags;
		_AhandleFillCallback = params->FillCallback;
		_AhandleDoneCallback = params->DoneCallback;

//		DebugString("Calling timeBeginPeriod\n");
		if (timeBeginPeriod(1000/VQA_TIMETICKS) != TIMERR_NOCANDO) {
//			DebugString("Creating VQ audio timer thread\n");
			handle->TimerHandle = timeSetEvent ( 1000/VQA_TIMETICKS , 1 , AudioCallback , (DWORD)vqap , TIME_PERIODIC);
//			DebugString("VQ audio handler opened OK\n");
			if (handle->TimerHandle != 0) {
				return(VQAERR_NONE);
			}
			return(VQAERR_AUDIO);
		}
	}
	return(VQAERR_AUDIO);
}

// 0x00401390
long __cdecl Close_Audio_Handler(VQAHandleP *vqap)
{
//	DebugString("Closing VQ audio handler\n");

	Ahandle *handle = &_handles[vqap->AudioHandleIndex];

	//if (handle->Used == 1) {

		if (handle->SecondaryBufferPtr != NULL) {
//			DebugString("Stop_Audio_Handler\n");
			Stop_Audio_Handler(vqap);
		}

//		DebugString("Calling timeKillEvent\n");
		timeKillEvent(handle->TimerHandle);
		handle->TimerHandle = 0;

//		DebugString("Calling timeEndPeriod\n");
		timeEndPeriod(1000/VQA_TIMETICKS);

		handle->Used = FALSE;

//		DebugString("Deleting the critical section object\n");
		DeleteCriticalSection(&handle->CriticalSection);
	//}

//	DebugString("VQ audio handler closed OK\n");
	return(VQAERR_NONE);
}

// 0x004013F0
long __cdecl Start_Audio_Handler(VQAHandleP *vqap)
{
	VQAConfig *config = &vqap->Config;
	Ahandle *audio = &_handles[vqap->AudioHandleIndex];

	if (audio->Flags & AHANDLEF_IS_PAUSED) {
		audio->Flags &= ~AHANDLEF_IS_PAUSED;
		if (audio->SecondaryBufferPtr != NULL) {
			audio->SecondaryBufferPtr->Play(0, 0, DSBPLAY_LOOPING);
			return(VQAERR_NONE);
		}
	}

	EnterCriticalSection(&audio->CriticalSection);

#line 722 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Ahandle.cpp"
	assert(audio->SecondaryBufferPtr == NULL);
#line 286 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Ahandle.cpp"

	if (audio->SecondaryBufferPtr != NULL){
		audio->SecondaryBufferPtr->Stop();
		audio->SecondaryBufferPtr->Release();
		audio->SecondaryBufferPtr = NULL;
	}

	audio->SecondaryBufferSize = config->HMIBufSize*2;

	memset (&audio->BufferDesc , 0 , sizeof(DSBUFFERDESC));
	audio->BufferDesc.dwSize				= sizeof(DSBUFFERDESC);
	audio->BufferDesc.dwFlags				= DSBCAPS_CTRLVOLUME|DSBCAPS_CTRLPAN|DSBCAPS_CTRLFREQUENCY;
	audio->BufferDesc.dwBufferBytes		= audio->SecondaryBufferSize;
	audio->BufferDesc.lpwfxFormat 		= (LPWAVEFORMATEX) &audio->DsBuffFormat;
	memset (&audio->DsBuffFormat , 0 , sizeof(WAVEFORMATEX));
	audio->DsBuffFormat.wFormatTag		= WAVE_FORMAT_PCM;
	audio->DsBuffFormat.nSamplesPerSec	= audio->SampleRate;
	audio->DsBuffFormat.nChannels			= audio->Channels;
	audio->DsBuffFormat.wBitsPerSample	= audio->BitsPerSample;
	audio->DsBuffFormat.nBlockAlign		= (short) ((audio->DsBuffFormat.wBitsPerSample/8) * audio->DsBuffFormat.nChannels);
	audio->DsBuffFormat.nAvgBytesPerSec	= audio->DsBuffFormat.nSamplesPerSec * audio->DsBuffFormat.nBlockAlign;

	Direct_Sound_Object->CreateSoundBuffer (&audio->BufferDesc , &audio->SecondaryBufferPtr , NULL);

	if (audio->SecondaryBufferPtr == NULL) {
		LeaveCriticalSection(&audio->CriticalSection);
		return(VQAERR_AUDIO);
	}

	_AhandleFillCallback(vqap);
	_AhandleFillCallback(vqap);
	audio->AudioBufWriteIndex = 0;
	audio->EndLastAudioChunk = 0;
	audio->ChunksMovedToAudioBuffer = 0;
	audio->SecondaryBufferPtr->SetCurrentPosition (0);

	HRESULT return_code = audio->SecondaryBufferPtr->Play(0, 0, DSBPLAY_LOOPING);
	if (return_code != DS_OK){
		LeaveCriticalSection(&audio->CriticalSection);
		return(VQAERR_AUDIO);
	}

	LeaveCriticalSection(&audio->CriticalSection);
	return(return_code == DS_OK ? VQAERR_NONE : VQAERR_AUDIO);
}

// 0x004015B0
long __cdecl Load_Audio_Handler(VQAHandleP *vqap, void *buffer, long nbytes)
{
	Ahandle *handle = &_handles[vqap->AudioHandleIndex];

	if (buffer != NULL && nbytes != 0) {
		//EnterCriticalSection(&handle->CriticalSection);
		int readindex = handle->AudioBufReadIndex;
		if (handle->AudioBufInUse[readindex] == TRUE) {
			//LeaveCriticalSection(&handle->CriticalSection);
			return(VQAERR_AUDIO);
		}
		handle->AudioBuf[readindex] = buffer;
		handle->AudioBufSize[readindex] = nbytes;
		handle->AudioBufInUse[readindex] = TRUE;
		Move_HMI_Audio_Block_To_Direct_Sound_Buffer(vqap);
		int index = readindex + 1;
		if (index >= Ahandle::MAX_BUFFERS) {
			index = 0;
		}
		handle->AudioBufReadIndex = index;
		//LeaveCriticalSection(&handle->CriticalSection);
		return(VQAERR_NONE);
	}
	return(VQAERR_AUDIO);
}

// 0x00401620
long __cdecl Pause_Audio_Handler(VQAHandleP *vqap)
{
	Ahandle *handle = &_handles[vqap->AudioHandleIndex];

	EnterCriticalSection(&handle->CriticalSection);

	if (handle->Used && handle->SecondaryBufferPtr != NULL) {
		handle->SecondaryBufferPtr->Stop();
	}
	handle->Flags |= AHANDLEF_IS_PAUSED;

	LeaveCriticalSection(&handle->CriticalSection);

	return(VQAERR_NONE);
}

// 0x00401670
long __cdecl Play_Audio_Handler(VQAHandleP *vqap)
{
	Ahandle *handle = &_handles[vqap->AudioHandleIndex];

	long rc;
	if (!handle->Used || handle->SecondaryBufferPtr == NULL) {
		return(VQAERR_AUDIO);
	}

	//EnterCriticalSection(&handle->CriticalSection);

	rc = handle->SecondaryBufferPtr->Play(0, 0, DSBPLAY_LOOPING);
	if (rc == S_OK) {
		//rc = VQAERR_NONE;
	} else {
		rc = VQAERR_AUDIO;
	}
	//LeaveCriticalSection(&handle->CriticalSection);

	return(rc);
}

// 0x004016C0
long __cdecl Stop_Audio_Handler(VQAHandleP *vqap)
{
	Ahandle *handle = &_handles[vqap->AudioHandleIndex];

	if (handle->SecondaryBufferPtr != NULL) {

		EnterCriticalSection(&handle->CriticalSection);

		if (handle->SecondaryBufferPtr != NULL) {
			handle->SecondaryBufferPtr->Stop();
			handle->SecondaryBufferPtr->Release();
			handle->SecondaryBufferPtr = NULL;
		}

		handle->AudioBufReadIndex = 0;
		handle->AudioBufWriteIndex = 0;
		for (int i = 0; i < Ahandle::MAX_BUFFERS; i++) {
			handle->AudioBufInUse[i] = FALSE;
		}

		LeaveCriticalSection(&handle->CriticalSection);
	}
	return(VQAERR_NONE);
}

// 0x00401740
void CALLBACK AudioCallback ( UINT uTimerID, UINT, DWORD dwUser, DWORD, DWORD )
{
	Ahandle  	*audio;
	DWORD			play_cursor;
	DWORD			write_cursor;
	HRESULT		return_code;
	BOOL			buffer_stopped = FALSE;
	DWORD			status;

	VQAHandleP *vqap = (VQAHandleP *)dwUser;

	audio = &_handles[vqap->AudioHandleIndex];

	if (InterlockedIncrement(&audio->SuspendAudioCallback) != 1 || (audio->Flags & AHANDLEF_IS_PAUSED)) {
		InterlockedDecrement(&audio->SuspendAudioCallback);
		return;
	}

	EnterCriticalSection(&audio->CriticalSection);

	if (!audio->SecondaryBufferPtr || audio->TimerHandle != uTimerID)  {
		LeaveCriticalSection(&audio->CriticalSection);
		InterlockedDecrement(&audio->SuspendAudioCallback);
		return;
	}

	return_code = audio->SecondaryBufferPtr->GetStatus(&status);
	if (!(status & DSBSTATUS_PLAYING) && !(status & DSBSTATUS_LOOPING)) {
		LeaveCriticalSection(&audio->CriticalSection);
		InterlockedDecrement(&audio->SuspendAudioCallback);
		return;
	}

	return_code = audio->SecondaryBufferPtr->GetCurrentPosition (&play_cursor , &write_cursor);

	BOOL write_more = FALSE;

	if (return_code == DSERR_BUFFERLOST) {
		audio->SecondaryBufferPtr->Restore();
		audio->SecondaryBufferPtr->Stop();
		buffer_stopped = TRUE;
		audio->SecondaryBufferPtr->SetCurrentPosition (0);
		audio->LastChunkPosition = 0;
		audio->EndLastAudioChunk = 0;
		write_more = TRUE;
	}

	if (play_cursor < audio->EndLastAudioChunk){
		write_more = TRUE;
	}else{
		if ((play_cursor >= audio->SecondaryBufferSize / 2) && audio->EndLastAudioChunk==0){
			write_more = TRUE;
		}
	}

	if (write_more){
		_AhandleDoneCallback(vqap, (unsigned long)audio->AudioBuf[audio->AudioBufWriteIndex]);
		int lastindex = audio->AudioBufWriteIndex;
		int index = lastindex + 1;
		audio->ChunksMovedToAudioBuffer++;
		if (index >= Ahandle::MAX_BUFFERS) {
			index = 0;
		}
		audio->AudioBufInUse[lastindex] = FALSE;
		_AhandleFillCallback(vqap);

		if (audio->AudioBufInUse[index]) {
			audio->AudioBufWriteIndex = index;
		}

		if (buffer_stopped){
			audio->SecondaryBufferPtr->Play(0,0,DSBPLAY_LOOPING);
		}
	}
	LeaveCriticalSection(&audio->CriticalSection);
	InterlockedDecrement(&audio->SuspendAudioCallback);
}

// 0x004018E0
BOOL Move_HMI_Audio_Block_To_Direct_Sound_Buffer(VQAHandleP *vqap)
{
	Ahandle  	*audio;

	LPVOID		play_buffer_ptr1;
	LPVOID		play_buffer_ptr2;
	DWORD			lock_length1;
	DWORD			lock_length2;
	unsigned		next_fill_pos;
	HRESULT		return_code;

	audio = &_handles[vqap->AudioHandleIndex];
	VQAConfig *config = &vqap->Config;

	if (audio->SecondaryBufferPtr == NULL) {
		return(FALSE);
	}

	next_fill_pos = audio->EndLastAudioChunk;

	return_code= audio->SecondaryBufferPtr->Lock ((DWORD)next_fill_pos,
																	(DWORD)config->HMIBufSize,
																	&play_buffer_ptr1,
																	&lock_length1,
																	&play_buffer_ptr2,
																	&lock_length2,
																	0 );

	if (return_code!=DS_OK) return(FALSE);

	int index = audio->AudioBufReadIndex;

	#if 0
	if (audio->AudioBufSize[index] > lock_length1) {
		DebugString("ShorT!");
	}
	#endif

	if (audio->AudioBufSize[index] > lock_length1) {

		memcpy((char*)play_buffer_ptr1, audio->AudioBuf[index], lock_length1);

		if (audio->AudioBufSize[index] - lock_length1 > lock_length2) {
			memcpy(play_buffer_ptr2, audio->AudioBuf[index], lock_length2);
		} else {
			memcpy(play_buffer_ptr2, audio->AudioBuf[index], audio->AudioBufSize[index] - lock_length1);
		}

	} else {
		memcpy(play_buffer_ptr1, audio->AudioBuf[index], audio->AudioBufSize[index]);
	}

	audio->SecondaryBufferPtr->Unlock(play_buffer_ptr1,
												lock_length1,
												play_buffer_ptr2,
												lock_length2);

	audio->LastChunkPosition = next_fill_pos;
	audio->EndLastAudioChunk = next_fill_pos + audio->AudioBufSize[index];
	if (audio->EndLastAudioChunk >= audio->SecondaryBufferSize) {
		audio->EndLastAudioChunk = 0;
	}

	return(TRUE);
}

// 0x00401A10
unsigned long __cdecl Simple_Timer_Callback_Audio_Handler(VQAHandle *vqa)
{
	return(Get_Game_Time_50());
}

// ADDRESS_UNRESOLVED
long __cdecl Lock_Audio_Handler(void)
{
	return(1);
}

// ADDRESS_UNRESOLVED
long __cdecl Unlock_Audio_Handler(void)
{
	return(1);
}
