/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_SOUND_H
#define DUNE_SOUND_H

#include "always.h"
#include "moviecode/soscodec.h"

#include <mmsystem.h>
#include <stdio.h>
#include "../sdk/mss.h"

#ifdef PlaySound
#undef PlaySound
#endif

struct TDuneSampleManagerLayoutChecks;
struct TImage;

#define kChannelCount 6
#define kSampleCacheCount 16
#define kQueuedAudioBufferCount 2
#define kStreamBlockCount 3
#define kAudioPriorityCount 2
#define kAudioQueueLength 5

enum eQueuedSoundMode {
	eQueuedSoundRequireEmptyQueue = 0,
	eQueuedSoundAvoidDuplicates = 1
};

struct TSoundEffectRecord {
	ch *name;
	s4 fileOffset;
	u4 size;
	TSoundEffectRecord *next;
};
LAYOUT_CHECK(SoundEffectRecordSizeCheck, sizeof(TSoundEffectRecord) == 0x10);
LAYOUT_CHECK(SoundEffectNameOffsetCheck, offsetof(TSoundEffectRecord, name) == 0x00);
LAYOUT_CHECK(SoundEffectFileOffsetCheck, offsetof(TSoundEffectRecord, fileOffset) == 0x04);
LAYOUT_CHECK(SoundEffectSizeOffsetCheck, offsetof(TSoundEffectRecord, size) == 0x08);
LAYOUT_CHECK(SoundEffectNextOffsetCheck, offsetof(TSoundEffectRecord, next) == 0x0C);
LAYOUT_CHECK(SoundEffectFileOffsetWidthCheck, sizeof(((TSoundEffectRecord *)0)->fileOffset) == 4);
LAYOUT_CHECK(SoundEffectSizeWidthCheck, sizeof(((TSoundEffectRecord *)0)->size) == 4);

// The samples of one message for Atreides, Ordos and Harkonnen.
#define HOUSE_SAMPLES(name) GetSampleID("S_" name), GetSampleID("O_" name), GetSampleID("H_" name)

class ISampleManager
{
public:
	void Init(s4 channelCount, s4 unused);
	void AllocSampleCache(void);
	void FreeSampleCache(void);
	bf LoadSampleCache(s4 sampleId, u4 cacheIndex);
	s4 HandleCache(s4 sampleId, s4 lookupMode);
	void PlaySample(HSAMPLE sample, s2 channel, s4 sampleId, u2 loopCount, s4 pan, s4 volume);
	s2 PlaySound(s4 sampleId, s4 pan, u4 volume, u4 firstChannel, u4 lastChannel, s4 playbackMode);
	void InitSample(s2 channel, HSAMPLE sample, s4 pan, s4 volume);
	void InitSampleChannel(s2 channel, s4 pan, s4 volume, s4 position, s4 playbackRate, s4 unknown0010, s4 unknown0014);
	void Deinit(void);
	void EndSamples(void);
	void EndSample(s2 channel);
	u4 DecodeStreamBlock(FILE *file, ch *readBuffer, ch *output, u4 outputSize);
	bf OpenStream(const ch *filename);
	void StreamLoop(void);
	void CloseStream(void);
	void SetStreamVolume(s4 volume);
private:
	friend void SoundLoop(void);
	friend struct TDuneSampleManagerLayoutChecks;
	friend void QueueSound(s4 sampleId, u1 queueMode, u4 minIntervalTicks, u4 priority);
	friend bf IsSoundPlaying(s4 sampleId);
	friend void DebugPrintOnScreen(TImage *image);
	struct TChannel {
		HSAMPLE sample;
		s4 position;
		s4 pan;
		s4 playbackRate;
		s4 unknown0010; // Always set to 0; never read.
		s4 unknown0014; // Always set to 0; never read.
		s4 volume;
		s4 sampleId;
		s4 cacheIndex;
	};
	struct TSampleCache {
		s4 sampleId;
		void *buffer;
		u4 ticks;
	};
	LAYOUT_CHECK(ChannelSizeCheck, sizeof(TChannel) == 0x24);
	LAYOUT_CHECK(CacheSizeCheck, sizeof(TSampleCache) == 0x0C);

	HDIGDRIVER fDriver;
	TChannel fChannels[kChannelCount];
	TSampleCache fSampleCache[kSampleCacheCount];
	u1 fUnknown019C[4]; // Never read or written.
	ch *fStreamOutputBuffer;
	/// #BUG No chunk-size guard on the read buffer.
	ch *fStreamReadBuffer;
	u4 fStreamBufferIndex;
	FILE *fStreamFile;
	HSAMPLE fStreamSample;
	u4 fStreamBlockBytes[kStreamBlockCount];
	_SOS_COMPRESS_INFO fStreamCodecState;
};
LAYOUT_CHECK(DuneSampleManagerSizeCheck, sizeof(ISampleManager) == 0x1FC);

struct TDuneSampleManagerLayoutChecks {
	LAYOUT_CHECK(DriverOffsetCheck, offsetof(ISampleManager, fDriver) == 0x000);
	LAYOUT_CHECK(ChannelsOffsetCheck, offsetof(ISampleManager, fChannels) == 0x004);
	LAYOUT_CHECK(ChannelsExtentCheck, sizeof(((ISampleManager *)0)->fChannels) == 0xD8);
	LAYOUT_CHECK(CacheOffsetCheck, offsetof(ISampleManager, fSampleCache) == 0x0DC);
	LAYOUT_CHECK(CacheExtentCheck, sizeof(((ISampleManager *)0)->fSampleCache) == 0xC0);
	LAYOUT_CHECK(UnknownOffsetCheck, offsetof(ISampleManager, fUnknown019C) == 0x19C);
	LAYOUT_CHECK(OutputBufferOffsetCheck, offsetof(ISampleManager, fStreamOutputBuffer) == 0x1A0);
	LAYOUT_CHECK(ChannelSampleOffsetCheck, offsetof(ISampleManager::TChannel, sample) == 0x00);
	LAYOUT_CHECK(ChannelPositionOffsetCheck, offsetof(ISampleManager::TChannel, position) == 0x04);
	LAYOUT_CHECK(ChannelPanOffsetCheck, offsetof(ISampleManager::TChannel, pan) == 0x08);
	LAYOUT_CHECK(ChannelRateOffsetCheck, offsetof(ISampleManager::TChannel, playbackRate) == 0x0C);
	LAYOUT_CHECK(ChannelUnknown10OffsetCheck, offsetof(ISampleManager::TChannel, unknown0010) == 0x10);
	LAYOUT_CHECK(ChannelUnknown14OffsetCheck, offsetof(ISampleManager::TChannel, unknown0014) == 0x14);
	LAYOUT_CHECK(ChannelVolumeOffsetCheck, offsetof(ISampleManager::TChannel, volume) == 0x18);
	LAYOUT_CHECK(ChannelSampleIdOffsetCheck, offsetof(ISampleManager::TChannel, sampleId) == 0x1C);
	LAYOUT_CHECK(ChannelCacheIndexOffsetCheck, offsetof(ISampleManager::TChannel, cacheIndex) == 0x20);
	LAYOUT_CHECK(ChannelPositionWidthCheck, sizeof(((ISampleManager::TChannel *)0)->position) == 4);
	LAYOUT_CHECK(ChannelVolumeWidthCheck, sizeof(((ISampleManager::TChannel *)0)->volume) == 4);
	LAYOUT_CHECK(CacheSampleIdOffsetCheck, offsetof(ISampleManager::TSampleCache, sampleId) == 0x00);
	LAYOUT_CHECK(CacheBufferOffsetCheck, offsetof(ISampleManager::TSampleCache, buffer) == 0x04);
	LAYOUT_CHECK(CacheTicksOffsetCheck, offsetof(ISampleManager::TSampleCache, ticks) == 0x08);
	LAYOUT_CHECK(CacheTicksWidthCheck, sizeof(((ISampleManager::TSampleCache *)0)->ticks) == 4);
	LAYOUT_CHECK(NarrowChannelWidthCheck, sizeof(s2) == 2);
	LAYOUT_CHECK(NarrowLoopCountWidthCheck, sizeof(u2) == 2);
	LAYOUT_CHECK(QueueModeWidthCheck, sizeof(u1) == 1);
	LAYOUT_CHECK(ReadBufferOffsetCheck, offsetof(ISampleManager, fStreamReadBuffer) == 0x1A4);
	LAYOUT_CHECK(BufferIndexOffsetCheck, offsetof(ISampleManager, fStreamBufferIndex) == 0x1A8);
	LAYOUT_CHECK(FileOffsetCheck, offsetof(ISampleManager, fStreamFile) == 0x1AC);
	LAYOUT_CHECK(SampleOffsetCheck, offsetof(ISampleManager, fStreamSample) == 0x1B0);
	LAYOUT_CHECK(BlockBytesOffsetCheck, offsetof(ISampleManager, fStreamBlockBytes) == 0x1B4);
	LAYOUT_CHECK(CodecStateOffsetCheck, offsetof(ISampleManager, fStreamCodecState) == 0x1C0);
};

extern u4 gAudioQueueTail[kAudioPriorityCount];
extern s4 gAudioQueueArray[kAudioQueueLength][kAudioPriorityCount];
extern u4 gAudioQueueHead[kAudioPriorityCount];
extern bf gMusicAdvancePending;
extern u4 gQueuedAudioBufferIndex;
extern bf gQueuedSoundActive;
extern bf gQueuedAudioUsesSamplePlayback;
extern TSoundEffectRecord *gSoundEffects;
/// #TODO What state does sample manager initialisation clear at 0x0079560C?
extern s4 gSoundUnknown0079560C;
extern bf gSampleManagerInitDone;
extern s4 gCurrentCDTrack;
extern s4 gSFXVolume;
extern s4 gCDVolume;
extern _SOS_COMPRESS_INFO gQueuedAudioCodecState;
extern u4 gQueuedAudioBlockBytes[kQueuedAudioBufferCount];
extern u4 gQueuedAudioFileBytes;
extern void *gQueuedAudioFileBuffer;
extern ISampleManager *gSampleMgr;
extern FILE *gSoundEffectFile;
extern u4 gQueuedAudioFileOffset;
extern void *gQueuedAudioOutputBuffer;
extern bf gRepeatTrack;

void LoadSoundEffects(void);
TSoundEffectRecord *FindSoundEffectByFilename(const ch *filename);
u4 LoadSoundEffect(TSoundEffectRecord *effect, void *buffer);
void SoundInit(void);
void SoundDeinit(void);
bf IsSoundPlaying(s4 sampleId);
void PlaySoundAt(s4 sampleId, u1 x, u1 y);
void AudioQueueInit(void);
bf AudioQueueIsEmpty(u4 priority);
bf AreAudioQueuesEmpty(void);
bf AudioQueueIsQueued(s4 sampleId, u4 priority);
bf AudioQueuePush(s4 sampleId, u4 priority);
s4 AudioQueuePop(s4 *sampleId);
void QueueSound(s4 sampleId, u1 queueMode, u4 minIntervalTicks, u4 priority);
void QueueHouseSound(s4 atreidesSample, s4 ordosSample, s4 harkonnenSample, u1 queueMode, u4 minIntervalTicks, u4 priority);
void InitQueuedAudio(void);
u4 DecodeQueuedAudioBlock(void);
void SoundLoop(void);
void OpenAudioStream(const ch *filename);
void CloseAudioStream(void);

#endif
