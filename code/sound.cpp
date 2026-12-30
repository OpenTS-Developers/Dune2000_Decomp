/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "sound.h"
#include "coordinates.h"
#include "error.h"
#include "file.h"
#include "map.h"
#include "memory.h"
#include "side.h"
#include "uimanager.h"
#include "winmain.h"
#include "main.h"
#include "setup.h"
#include "uiobject.h"
#include "world.h"

#include <stdlib.h>
#include <string.h>

enum eSoundPlaybackMode {
	eSoundPlaybackReplaceAny = 0,
	eSoundPlaybackIdleChannelOnly = 1,
	eSoundPlaybackReplaceQuieter = 2
};

enum eSampleCacheLookupMode {
	eSampleCacheLoadIfMissing = 0,
	eSampleCacheExistingOnly = 1
};

#define kSampleBufferBytes 65536

#define kAUDChunkMarker 0xDEAF
#define kAUDChunkHeaderBytes 8
#define kAUDFileHeaderBytes 12
#define kAudioBlockShift 15
#define kAudioBlockBytes (1 << kAudioBlockShift)
#define kSamplePlaybackRate 22050
#define kSoundOutputChannels 2
#define kSoundSampleBits 16
#define kSoundOutputBlockAlign (kSoundOutputChannels * (kSoundSampleBits / 8))
#define kSoundOutputBytesPerSecond (kSamplePlaybackRate * kSoundOutputBlockAlign)
#define kDecodedAudioChannels 1
#define kSamplePanCenter 64
#define kSamplePanSpan (kSamplePanCenter * 2)
#define kInitialSampleVolume 64
#define kDefaultSoundVolume 100
#define kSpatialSoundMinimumPan 16
#define kSpatialSoundNearVolume 50
#define kSpatialSoundMinimumVolume 5
#define kSpatialSoundAttenuatedVolume 35
#define kAILNoReadyBuffer (-1)

// 0x00795580
u4 gAudioQueueTail[kAudioPriorityCount] = {0};
// 0x00795588
s4 gAudioQueueArray[kAudioQueueLength][kAudioPriorityCount] = {0};
// 0x007955B0
u4 gAudioQueueHead[kAudioPriorityCount] = {0};
// 0x007955B8
_SOS_COMPRESS_INFO gQueuedAudioCodecState = {0};
// 0x007955F8
u4 gQueuedAudioBlockBytes[kQueuedAudioBufferCount] = {0};
// 0x00795600
bf gMusicAdvancePending = false;
// 0x00795604
bf gRepeatTrack = false;
// 0x00795608
ISampleManager *gSampleMgr = NULL;
// 0x0079560C Cleared in ISampleManager::Init; never read.
s4 gSoundUnknown0079560C = 0;
// 0x00795610
bf gSampleManagerInitDone = false;
// 0x00795614 Never referenced.
u4 gSoundUnknown00795614 = 0;
// 0x00795618
void *gQueuedAudioFileBuffer = NULL;
// 0x0079561C
u4 gQueuedAudioFileBytes = 0;
// 0x00795620
u4 gQueuedAudioFileOffset = 0;
// 0x00795624
u4 gQueuedAudioBufferIndex = 0;

// 0x004E5FBC
s4 gCurrentCDTrack = 1;
// 0x004E5FC0 Never referenced.
s4 gSoundUnknown004E5FC0 = 1;
// 0x004E5FC4
s4 gSFXVolume = kDefaultSoundVolume;
// 0x004E5FC8
s4 gCDVolume = kDefaultSoundVolume;

// 0x00795628
void *gQueuedAudioOutputBuffer = NULL;
// 0x0079562C
bf gQueuedSoundActive = false;
// 0x00795630
bf gQueuedAudioUsesSamplePlayback = false;
// 0x00795634
TSoundEffectRecord *gSoundEffects = NULL;
// 0x00795638
FILE *gSoundEffectFile = NULL;

// NO_OUT_OF_LINE_COUNTERPART
static inline void OpenSoundEffectFile(void)
{
	ch filename[260];
	sprintf(filename, "GAMESFX\\%s", "sound.rs");
	gSoundEffectFile = FileOpen(filename, "rb", gRES_PATH);
	if (gSoundEffectFile == NULL) {
		DebugFatal("WAVRes", "Could not find sound.rs\n");
	}
}

// 0x0046EB60
void LoadSoundEffects(void)
{
	if (gSoundEffects == NULL) {
		OpenSoundEffectFile();
		u4 size;
		fread(&size, 1, sizeof(size), gSoundEffectFile);
		ch *directory = (ch *)MemoryAlloc(size, NULL);
		fread(directory, 1, size, gSoundEffectFile);
		ch *entry = directory;
		while (entry != directory + size) {
			TSoundEffectRecord *effect = new TSoundEffectRecord;
			effect->name = (ch *)MemoryAlloc(strlen(entry) + 1, NULL);
			strcpy(effect->name, entry);
			/// #BUG Strips four extension characters blindly and leaks the directory buffer.
			effect->name[strlen(effect->name) - 4] = '\0';
			entry += strlen(entry) + 1;
			effect->fileOffset = *(s4 *)entry;
			entry += sizeof(effect->fileOffset);
			effect->size = *(u4 *)entry;
			entry += sizeof(effect->size);
			effect->next = gSoundEffects;
			gSoundEffects = effect;
		}
	}
}

// 0x0046ECC0
TSoundEffectRecord *FindSoundEffectByFilename(const ch *filename)
{
	for (TSoundEffectRecord *effect = gSoundEffects; effect != NULL; effect = effect->next) {
		if (strcmpi(effect->name, filename) == 0) {
			return effect;
		}
	}
	return NULL;
}

// 0x0046ED00
u4 LoadSoundEffect(TSoundEffectRecord *effect, void *buffer)
{
	if (gSoundEffectFile == NULL) {
		OpenSoundEffectFile();
	}
	fseek(gSoundEffectFile, effect->fileOffset, SEEK_SET);
	return fread(buffer, 1, effect->size, gSoundEffectFile);
}

// 0x0046EDA0
void ISampleManager::Init(s4 channelCount, s4 unused)
{
	PCMWAVEFORMAT format;
	ch output[200];
	fStreamOutputBuffer = NULL;
	fStreamFile = NULL;
	fStreamSample = NULL;
	fDriver = NULL;
	memset(&format, 0, sizeof(format));
	TChannel *state = fChannels;
	s4 result = 0;
	gSoundUnknown0079560C = 0;
	format.wf.wFormatTag = WAVE_FORMAT_PCM;
	format.wf.nChannels = kSoundOutputChannels;
	format.wf.nSamplesPerSec = kSamplePlaybackRate;
	format.wf.nAvgBytesPerSec = kSoundOutputBytesPerSecond;
	format.wf.nBlockAlign = kSoundOutputBlockAlign;
	format.wBitsPerSample = kSoundSampleBits;
	UINT deviceCount = waveOutGetNumDevs();
	if (deviceCount == 0) {
		sprintf(output, "ISampleManager() : No wave playing devices detected");
		OutputDebugString(output);
		fDriver = NULL;
	} else {
		result = AIL_waveOutOpen(&fDriver, NULL, 0, &format.wf);
	}
	if (result != 0) {
		sprintf(output, "ISampleManager() error: \n%s", AIL_last_error());
		OutputDebugString(output);
		AllocSampleCache();
		return;
	}
	/// #BUG The no-device path still marks initialization done and allocates handles from a null driver.
	gSampleManagerInitDone = true;
	for (s2 channel = 0; channel < kChannelCount; channel++) {
		HSAMPLE sample = AIL_allocate_sample_handle(fDriver);
		state->sample = sample;
		state->sampleId = -1;
		state->cacheIndex = -1;
		AIL_init_sample(sample);
		InitSampleChannel(channel, kSamplePanCenter, kInitialSampleVolume, 0, kSamplePlaybackRate, 0, 0);
		state++;
	}
	AllocSampleCache();
}

// 0x0046EEE0
void ISampleManager::AllocSampleCache(void)
{
	for (s4 i = 0; i < kSampleCacheCount; i++) {
		fSampleCache[i].sampleId = -1;
		fSampleCache[i].buffer = MemoryAlloc(kSampleBufferBytes, "Allocate fSampleCache");
		fSampleCache[i].ticks = 0;
	}
	gQueuedAudioFileBuffer = MemoryAlloc(kSampleBufferBytes, NULL);
	gQueuedAudioOutputBuffer = MemoryAlloc(kSampleBufferBytes, NULL);
}

// 0x0046EF40
void ISampleManager::FreeSampleCache(void)
{
	for (s4 i = 0; i < kSampleCacheCount; i++) {
		fSampleCache[i].sampleId = -1;
		fSampleCache[i].ticks = 0;
		MemoryFree(fSampleCache[i].buffer);
		fSampleCache[i].buffer = NULL;
	}
	/// #BUG The freed global pointers are left dangling.
	MemoryFree(gQueuedAudioFileBuffer);
	MemoryFree(gQueuedAudioOutputBuffer);
}

// 0x0046EF90
bf ISampleManager::LoadSampleCache(s4 sampleId, u4 cacheIndex)
{
	ch filename[200];
	if (cacheIndex >= kSampleCacheCount) {
		return false;
	}
	if (!gSampleManagerInitDone) {
		return false;
	}
	LoadSoundEffects();
	TSoundEffectRecord *effect = FindSoundEffectByFilename(GetSampleFile(sampleId));
	if (effect == NULL) {
		return false;
	}
	if (effect->size >= kSampleBufferBytes) {
		/// #BUG Passes the uninitialized filename buffer to the diagnostic.
		DebugFatal("LoadSampleCache", "Sample %s size %d > %d", filename, effect->size, kSampleBufferBytes);
		return false;
	}
	/// #BUG A short read is ignored and the entry is still marked loaded.
	LoadSoundEffect(effect, fSampleCache[cacheIndex].buffer);
	fSampleCache[cacheIndex].sampleId = sampleId;
	fSampleCache[cacheIndex].ticks = gGameTicks;
	return true;
}

// 0x0046F080
s4 ISampleManager::HandleCache(s4 sampleId, s4 lookupMode)
{
	for (u4 i = 0; i < kSampleCacheCount; i++) {
		if (sampleId == fSampleCache[i].sampleId) {
			return i;
		}
	}
	if (lookupMode == eSampleCacheExistingOnly) {
		return -1;
	}
	for (u4 freeIndex = 0; freeIndex < kSampleCacheCount; freeIndex++) {
		if (fSampleCache[freeIndex].sampleId < 0) {
			if (LoadSampleCache(sampleId, freeIndex)) {
				return freeIndex;
			}
			return -1;
		}
	}
	for (u4 channel = 0; channel < kChannelCount; channel++) {
		if (AIL_sample_status(fChannels[channel].sample) & SMP_PLAYING) {
			s4 cacheIndex = fChannels[channel].cacheIndex;
			if (cacheIndex < 0 || cacheIndex >= kSampleCacheCount) {
				return -1;
			}
			fSampleCache[cacheIndex].ticks = gGameTicks;
		}
	}
	u4 oldestTicks = gGameTicks;
	s4 oldestIndex = -1;
	for (u4 cache = 0; cache < kSampleCacheCount; cache++) {
		if (fSampleCache[cache].ticks < oldestTicks) {
			oldestTicks = fSampleCache[cache].ticks;
			oldestIndex = cache;
		}
	}
	if (oldestIndex >= 0 && LoadSampleCache(sampleId, oldestIndex)) {
		return oldestIndex;
	}
	return -1;
}

// 0x0046F170
void ISampleManager::PlaySample(HSAMPLE sample, s2 channel, s4 sampleId, u2 loopCount, s4 pan, s4 volume)
{
	if (fDriver != NULL) {
		AIL_stop_sample(sample);
		AIL_end_sample(sample);
		AIL_init_sample(sample);
		s4 cacheIndex = HandleCache(sampleId, eSampleCacheLoadIfMissing);
		/// #BUG A negative channel passes the upper bound and writes before the channel array.
		if (cacheIndex >= 0 && cacheIndex < kSampleCacheCount &&
			channel < kChannelCount) {
			fChannels[channel].sampleId = sampleId;
			fChannels[channel].cacheIndex = cacheIndex;
			AIL_set_sample_file(sample, fSampleCache[cacheIndex].buffer, 0);
			InitSample(channel, sample, pan, volume);
			AIL_set_sample_loop_count(sample, loopCount);
			AIL_start_sample(sample);
		}
	}
}

// 0x0046F210
s2 ISampleManager::PlaySound(s4 sampleId, s4 pan, u4 volume, u4 firstChannel, u4 lastChannel, s4 playbackMode)
{
	if (fDriver == NULL) {
		return -1;
	}
#if DUNE_PATCH <= 102
	s4 quietestChannel = -1;
#else
	s2 quietestChannel = -1;
#endif
	u1 quietestVolume = 255;
	if (lastChannel < firstChannel) {
		lastChannel = firstChannel;
	}
	if (firstChannel >= kChannelCount || lastChannel >= kChannelCount) {
		return -1;
	}
#if DUNE_PATCH <= 102
	for (u4 channel = firstChannel; channel <= lastChannel; channel++) {
#else
	for (s2 channel = firstChannel; channel <= (s2)lastChannel; channel++) {
#endif
		HSAMPLE sample = fChannels[channel].sample;
		if (!(AIL_sample_status(sample) & SMP_PLAYING)) {
			PlaySample(sample, channel, sampleId, 1, pan, volume);
			return channel;
		}
		if (AIL_sample_volume(sample) < quietestVolume) {
			quietestVolume = AIL_sample_volume(sample);
			quietestChannel = channel;
		}
	}
	if (playbackMode != eSoundPlaybackIdleChannelOnly && quietestChannel >= 0 && (quietestVolume < volume || playbackMode == eSoundPlaybackReplaceAny)) {
		PlaySample(fChannels[quietestChannel].sample, quietestChannel, sampleId, 1, pan, volume);
		return quietestChannel;
	}
	return -1;
}

// 0x0046F330
void ISampleManager::InitSample(s2 channel, HSAMPLE sample, s4 pan, s4 volume)
{
	if (channel < kChannelCount && channel >= 0) {
		TChannel *state = &fChannels[channel];
		InitSampleChannel(channel, pan, volume, 0, kSamplePlaybackRate, 0, 0);
		AIL_set_sample_position(sample, state->position);
		AIL_set_sample_pan(sample, state->pan);
		AIL_set_sample_volume(sample, state->volume);
	}
}

// 0x0046F390
void ISampleManager::InitSampleChannel(s2 channel, s4 pan, s4 volume, s4 position, s4 playbackRate, s4 unknown0010, s4 unknown0014)
{
	if (channel < kChannelCount && channel >= 0) {
		TChannel *state = &fChannels[channel];
		state->position = position;
		state->pan = pan;
		state->playbackRate = playbackRate;
		state->unknown0010 = unknown0010;
		state->unknown0014 = unknown0014;
		state->volume = volume;
	}
}

// 0x0046F3E0
void ISampleManager::Deinit(void)
{
	if (fDriver != NULL) {
		EndSamples();
		FreeSampleCache();
	}
}

// 0x0046F400
void ISampleManager::EndSamples(void)
{
	if (fDriver != NULL) {
		for (u2 channel = 0; channel < kChannelCount; channel++) {
			EndSample(channel);
		}
	}
}

// 0x0046F420
void ISampleManager::EndSample(s2 channel)
{
	if (channel >= 0 && channel < kChannelCount && fDriver != NULL) {
		AIL_end_sample(fChannels[channel].sample);
	}
}

// 0x0046F450
void SoundInit(void)
{
	AIL_startup();
	AIL_set_preference(8, 1);
	AIL_set_preference(0, 8);
	AIL_set_preference(1, 127);
	gSampleMgr = new ISampleManager;
	/// #BUG No allocation check, and no gSoundOn gate.
	gSampleMgr->Init(kChannelCount, 0);
}

// 0x0046F490
void SoundDeinit(void)
{
	if (gSampleMgr != NULL) {
		gSampleMgr->Deinit();
		gSampleMgr->CloseStream();
		if (gSampleMgr != NULL) {
			delete gSampleMgr;
		}
		gSampleMgr = NULL;
	}
	AIL_shutdown();
	if (gSoundEffectFile != NULL) {
		FileClose(gSoundEffectFile);
		gSoundEffectFile = NULL;
	}
}

// 0x0046F4F0
bf IsSoundPlaying(s4 sampleId)
{
	if (!gSoundOn) {
		return false;
	}
	for (u4 channel = 0; channel < kChannelCount; channel++) {
		if ((AIL_sample_status(gSampleMgr->fChannels[channel].sample) & SMP_PLAYING) && sampleId == gSampleMgr->fChannels[channel].sampleId) {
			return true;
		}
	}
	return false;
}

// 0x0046F540
void PlaySoundAt(s4 sampleId, u1 x, u1 y)
{
	if (gSoundOn && sampleId >= 0) {
		s4 halfWidth = gViewportWidth / 2 / kMapTilePixels;
		s4 halfHeight = gViewportHeight / 2 / kMapTilePixels;
		s4 mapWidth = gGameMap.width;
		s4 centerX = halfWidth + gViewportX / kMapTilePixels;
		s4 centerY = halfHeight + gViewportY / kMapTilePixels;
		u4 distanceX = abs(centerX - x);
		u4 distanceY = abs(centerY - y);
		u4 pan = kSamplePanCenter;
		if ((us4)distanceX > halfWidth) {
			pan = kSamplePanCenter - distanceX * kSamplePanCenter / mapWidth;
			if (pan < kSpatialSoundMinimumPan) {
				pan = kSpatialSoundMinimumPan;
			}
			if (x > (u4)centerX) {
				pan = kSamplePanSpan - pan;
			}
		}
		u4 volume = kSpatialSoundNearVolume;
		us4 distance = max(distanceX, distanceY);
		if ((us4)distanceX > halfWidth || (us4)distanceY > halfHeight) {
			if (distance >= mapWidth) {
				volume = kSpatialSoundMinimumVolume;
			} else {
				volume = kSpatialSoundAttenuatedVolume - kSpatialSoundAttenuatedVolume * (u4)distance / mapWidth;
				if (volume < kSpatialSoundMinimumVolume) {
					volume = kSpatialSoundMinimumVolume;
				}
			}
		}
		gSampleMgr->PlaySound(sampleId, pan, gSFXVolume * volume / 100, 1, kChannelCount - 1, eSoundPlaybackReplaceQuieter);
	}
}

// 0x0046F6A0
void AudioQueueInit(void)
{
	for (u4 priority = 0; priority < kAudioPriorityCount; priority++) {
		gAudioQueueHead[priority] = 0;
		gAudioQueueTail[priority] = 0;
	}
}

// 0x0046F6C0
bf AudioQueueIsEmpty(u4 priority)
{
#if DUNE_PATCH <= 102
	if (priority >= kAudioPriorityCount) {
		DebugFatal("Sound", "Error with SFX priority %d", priority);
	}
#endif
	return gAudioQueueHead[priority] == gAudioQueueTail[priority];
}

// 0x0046F6E0
bf AreAudioQueuesEmpty(void)
{
	for (u4 priority = 0; priority < kAudioPriorityCount; priority++) {
		if (!AudioQueueIsEmpty(priority)) {
			return false;
		}
	}
	return true;
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void CheckAudioQueuePriority(u4 priority)
{
	if (priority >= kAudioPriorityCount) {
		DebugFatal("Sound", "Error with SFX priority %d", priority);
	}
}

// 0x0046F700
bf AudioQueueIsQueued(s4 sampleId, u4 priority)
{
	CheckAudioQueuePriority(priority);
	/// #BUG The diagnostic does not stop the unchecked accesses that follow.
	u4 head = gAudioQueueHead[priority];
	while (head != gAudioQueueTail[priority]) {
		if (sampleId == gAudioQueueArray[head][priority]) {
			return true;
		}
		head = (head + 1) % kAudioQueueLength;
	}
	return false;
}

// 0x0046F770
bf AudioQueuePush(s4 sampleId, u4 priority)
{
	CheckAudioQueuePriority(priority);
	if ((gAudioQueueTail[priority] + 1) % kAudioQueueLength == gAudioQueueHead[priority]) {
		return false;
	}
	gAudioQueueArray[gAudioQueueTail[priority]][priority] = sampleId;
	gAudioQueueTail[priority] = (gAudioQueueTail[priority] + 1) % kAudioQueueLength;
	return true;
}

// 0x0046F7D0
s4 AudioQueuePop(s4 *sampleId)
{
	for (s4 priority = kAudioPriorityCount - 1; priority >= 0; priority--) {
		if (!AudioQueueIsEmpty(priority)) {
			*sampleId = gAudioQueueArray[gAudioQueueHead[priority]][priority];
			gAudioQueueHead[priority] = (gAudioQueueHead[priority] + 1) % kAudioQueueLength;
			return 1;
		}
	}
	return 0;
}

// 0x0046F820
void QueueSound(s4 sampleId, u1 queueMode, u4 minIntervalTicks, u4 priority)
{
	if (!gSoundOn) {
		return;
	}
	if (minIntervalTicks != 0) {
		TSampleTableEntry *entry = gSampleTable[sampleId];
		if (entry->rateLimitTick != 0 && entry->rateLimitTick + minIntervalTicks > gGameTicks) {
			return;
		}
		entry->rateLimitTick = gGameTicks;
	}
	if (queueMode == eQueuedSoundRequireEmptyQueue) {
		if (!AreAudioQueuesEmpty()) {
			return;
		}
		if (AIL_sample_status(gSampleMgr->fChannels[0].sample) & SMP_PLAYING) {
			if (sampleId == GetSampleID("S_MONEYTICK")) {
				return;
			}
			if (gSampleMgr->fChannels[0].sampleId == GetSampleID("S_MONEYTICK")) {
				return;
			}
		}
		AudioQueuePush(sampleId, priority);
		return;
	}
	if ((AIL_sample_status(gSampleMgr->fChannels[0].sample) & SMP_PLAYING) && gSampleMgr->fChannels[0].sampleId == sampleId) {
		return;
	}
	if (!AudioQueueIsQueued(sampleId, priority)) {
		AudioQueuePush(sampleId, priority);
	}
}

// 0x0046F900
void QueueHouseSound(s4 atreidesSample, s4 ordosSample, s4 harkonnenSample, u1 queueMode, u4 minIntervalTicks, u4 priority)
{
	switch (gSideHouseIDs[gSideId]) {
	case eSideHouseAtreides:
		QueueSound(atreidesSample, queueMode, minIntervalTicks, priority);
		break;
	case eSideHouseHarkonnen:
		QueueSound(harkonnenSample, queueMode, minIntervalTicks, priority);
		break;
	case eSideHouseOrdos:
		QueueSound(ordosSample, queueMode, minIntervalTicks, priority);
		break;
	}
}

// 0x0046F980
void InitQueuedAudio(void)
{
	AudioQueueInit();
	gQueuedAudioBufferIndex = 0;
	gQueuedSoundActive = false;
}

// 0x0046F9A0
u4 DecodeQueuedAudioBlock(void)
{
	ch *source = (ch *)gQueuedAudioFileBuffer + gQueuedAudioFileOffset;
	bf done = false;
	u4 total = 0;
	ch *destination = (ch *)gQueuedAudioOutputBuffer + gQueuedAudioBufferIndex * kAudioBlockBytes;
	while (!done) {
		if (gQueuedAudioFileOffset < gQueuedAudioFileBytes) {
			u2 *header = (u2 *)source;
			u4 *marker = (u4 *)(source + 4);
			gQueuedAudioFileOffset += kAUDChunkHeaderBytes;
			source += kAUDChunkHeaderBytes;
			if (*marker != kAUDChunkMarker) {
				return total;
			}
			u4 fileBytes = header[0];
			u4 decodedBytes = header[1];
			if (fileBytes == decodedBytes) {
				memcpy(destination, source, decodedBytes);
			} else {
				gQueuedAudioCodecState.lpSource = source;
				gQueuedAudioCodecState.lpDest = destination;
				sosCODECDecompressData(&gQueuedAudioCodecState, decodedBytes);
			}
			gQueuedAudioFileOffset += fileBytes;
			source += fileBytes;
			destination += decodedBytes;
			total += decodedBytes;
			if (total == kAudioBlockBytes) {
				done = true;
			}
		} else {
			done = true;
		}
	}
	return total;
}

// 0x0046FAA0
void SoundLoop(void)
{
	if (!gSoundOn) {
		return;
	}
	HSAMPLE sample = gSampleMgr->fChannels[0].sample;
	if (!AreAudioQueuesEmpty() && !gQueuedSoundActive) {
		s4 sampleId;
		AudioQueuePop(&sampleId);
		AIL_init_sample(sample);
		ch filename[260];
		sprintf(filename, "GameSFX\\%s.WAV", GetSampleFile(sampleId));
		ch *extension = strchr(filename, '.');
		extension++;
		*extension++ = 'A';
		*extension++ = 'U';
		*extension = 'D';
		FILE *file = FileOpen(filename, "rb", gRES_PATH);
		gQueuedAudioUsesSamplePlayback = false;
		gQueuedSoundActive = true;
		if (file == NULL) {
			if (gGameState == GameStateMainLoop) {
				gSampleMgr->PlaySound(sampleId, kSamplePanCenter, gSFXVolume, 0, 0, eSoundPlaybackReplaceAny);
			} else {
				gSampleMgr->PlaySound(sampleId, kSamplePanCenter, kDefaultSoundVolume, 0, 0, eSoundPlaybackReplaceAny);
			}
			gQueuedAudioUsesSamplePlayback = true;
		} else {
			gQueuedAudioFileBytes = FileRead(gQueuedAudioFileBuffer, 1, kSampleBufferBytes, file);
			gQueuedAudioFileOffset = kAUDFileHeaderBytes;
			FileClose(file);
			gSampleMgr->fChannels[0].sampleId = sampleId;
			AIL_set_sample_type(sample, DIG_F_MONO_16, 1);
			AIL_set_sample_playback_rate(sample, kSamplePlaybackRate);
			if (gGameState == GameStateMainLoop) {
				AIL_set_sample_volume(sample, gSFXVolume);
			} else {
				AIL_set_sample_volume(sample, kDefaultSoundVolume);
			}
			gQueuedAudioCodecState.wChannels = kDecodedAudioChannels;
			gQueuedAudioCodecState.wBitSize = kSoundSampleBits;
			sosCODECInitStream(&gQueuedAudioCodecState);
		}
	}
	if (gQueuedSoundActive && !gQueuedAudioUsesSamplePlayback) {
		s4 readyBuffer = AIL_sample_buffer_ready(sample);
		if (readyBuffer != kAILNoReadyBuffer) {
			gQueuedAudioBlockBytes[gQueuedAudioBufferIndex] = DecodeQueuedAudioBlock();
			AIL_load_sample_buffer(sample, readyBuffer, (ch *)gQueuedAudioOutputBuffer + gQueuedAudioBufferIndex * kAudioBlockBytes, gQueuedAudioBlockBytes[gQueuedAudioBufferIndex]);
			gQueuedAudioBufferIndex = (gQueuedAudioBufferIndex - 1) & 1;
		}
		if (!(AIL_sample_status(sample) & SMP_PLAYING)) {
			gQueuedSoundActive = false;
		}
	} else if (gQueuedSoundActive && gQueuedAudioUsesSamplePlayback && !(AIL_sample_status(sample) & SMP_PLAYING)) {
		gQueuedSoundActive = false;
	}
}

// 0x0046FCC0
u4 ISampleManager::DecodeStreamBlock(FILE *file, ch *readBuffer, ch *output, u4 outputSize)
{
	bf done = false;
	u4 total = 0;
	memset(output, 0, outputSize);
	while (!done) {
		u4 bytesRead = FileRead(readBuffer, 1, kAUDChunkHeaderBytes, file);
		if (bytesRead != 0) {
			if (*(u4 *)(readBuffer + 4) != kAUDChunkMarker) {
				return total;
			}
			u4 fileBytes = *(u2 *)readBuffer;
			u4 decodedBytes = *(u2 *)(readBuffer + 2);
			if (fileBytes == decodedBytes) {
				FileRead(output, 1, decodedBytes, file);
			} else {
				FileRead(readBuffer, 1, fileBytes, file);
				fStreamCodecState.lpSource = readBuffer;
				fStreamCodecState.lpDest = output;
				sosCODECDecompressData(&fStreamCodecState, decodedBytes);
			}
			total += decodedBytes;
			output += decodedBytes;
			if (total == outputSize) {
				done = true;
			}
		} else {
			done = true;
		}
	}
	return total;
}

// 0x0046FD90
bf ISampleManager::OpenStream(const ch *filename)
{
	if (!gSoundOn) return false;
	if (fDriver == NULL) return false;

	FILE *file = FileOpen(filename, "rb", gMUSIC_RES_PATH);
	if (file == NULL) return false;
	if (fStreamOutputBuffer == NULL) {
		fStreamOutputBuffer = (ch *)MemoryAlloc(kStreamBlockCount * kAudioBlockBytes, NULL);
		fStreamReadBuffer = (ch *)MemoryAlloc(8192, NULL);
		fStreamSample = AIL_allocate_sample_handle(fDriver);
	}
	if (fStreamSample != NULL) {
		AIL_init_sample(fStreamSample);
		AIL_set_sample_type(fStreamSample, DIG_F_MONO_16, 1);
		AIL_set_sample_playback_rate(fStreamSample, kSamplePlaybackRate);
		AIL_set_sample_position(fStreamSample, 0);
		AIL_set_sample_pan(fStreamSample, kSamplePanCenter);
		AIL_set_sample_volume(fStreamSample, kInitialSampleVolume);
		AIL_minimum_sample_buffer_size(fDriver, kSamplePlaybackRate, DIG_F_MONO_16);
	}
	if (fStreamFile != NULL) FileClose(fStreamFile);
	fStreamFile = file;
	fStreamBufferIndex = 0;
	FileRead(fStreamOutputBuffer, 1, kAUDFileHeaderBytes, file);
	fStreamCodecState.wChannels = kDecodedAudioChannels;
	fStreamCodecState.wBitSize = kSoundSampleBits;
	sosCODECInitStream(&fStreamCodecState);
	for (u4 block = 0; block < kStreamBlockCount; block++) {
		fStreamBlockBytes[block] = DecodeStreamBlock(fStreamFile, fStreamReadBuffer, fStreamOutputBuffer + block * kAudioBlockBytes, kAudioBlockBytes);
	}
	return true;
}

// 0x0046FF30
void ISampleManager::StreamLoop(void)
{
	if (gSoundOn && fDriver != NULL && fStreamSample != NULL && fStreamFile != NULL) {
		s4 readyBuffer = AIL_sample_buffer_ready(fStreamSample);
		if (readyBuffer != kAILNoReadyBuffer) {
			AIL_load_sample_buffer(fStreamSample, readyBuffer, fStreamOutputBuffer + fStreamBufferIndex * kAudioBlockBytes, kAudioBlockBytes);
			fStreamBlockBytes[fStreamBufferIndex] = DecodeStreamBlock(fStreamFile, fStreamReadBuffer,
				fStreamOutputBuffer + fStreamBufferIndex * kAudioBlockBytes, kAudioBlockBytes);
			if (fStreamBlockBytes[fStreamBufferIndex] == 0) {
				/// #BUG Retries from the header boundary even if the retry also returns zero.
				FileSeek(fStreamFile, kAUDFileHeaderBytes, SEEK_SET);
				fStreamBlockBytes[fStreamBufferIndex] = DecodeStreamBlock(fStreamFile, fStreamReadBuffer,
					fStreamOutputBuffer + fStreamBufferIndex * kAudioBlockBytes, kAudioBlockBytes);
				if (gGameState == GameStateMainLoop && gGameType == GameTypeCampaign && gGameLoopActive) {
					gMusicAdvancePending = true;
				}
			}
			fStreamBufferIndex = (fStreamBufferIndex + 1) % kStreamBlockCount;
		}
	}
}

// 0x00470070
void ISampleManager::CloseStream(void)
{
	if (gSoundOn && fDriver != NULL && fStreamFile != NULL) {
		FileClose(fStreamFile);
		fStreamFile = NULL;
		AIL_end_sample(fStreamSample);
	}
}

// 0x004700B0
void ISampleManager::SetStreamVolume(s4 volume)
{
	if (gSoundOn && fDriver != NULL && fStreamFile != NULL) {
		AIL_set_sample_volume(fStreamSample, volume);
	}
}

// 0x004700E0
void OpenAudioStream(const ch *filename)
{
#if DUNE_PATCH <= 102
	if (gGameState == GameStateMainLoop && gGameType != GameTypeCampaign) return;
#endif
	if (gSampleMgr != NULL) {
		if ((!gSpawnedGame || gMusicFound) && (gMusicFound || FileExistsOnCD(filename) || CheckForCD(NULL, true))) {
			if (gSampleMgr->OpenStream(filename)) {
				if (gGameState == GameStateMainLoop) {
					gSampleMgr->SetStreamVolume(gCDVolume);
				} else {
					gSampleMgr->SetStreamVolume(kDefaultSoundVolume);
				}
			} else {
				gMissionCurrentMusicName[0] = '\0';
			}
		}
	}
}

// 0x00470170
void CloseAudioStream(void)
{
	if (gSoundOn && gSampleMgr != NULL) {
		gSampleMgr->CloseStream();
	}
}
