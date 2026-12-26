/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "model.h"
#include "main.h"
#include "order.h"
#include "ai.h"
#include "display.h"
#include "side.h"
#include "winmain.h"
#include "uimanager.h"
#include "networkcode/wonline.h"
#include "sound.h"
#include "wignet.h"
#include "world.h"
#include "uiobject.h"

#include <math.h>
#include <new.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define kNetPlayerNameBytes 100
#define kDefaultGameTicksLatency 40
#define kDefaultModelResendDelayMs 1000
#define kResendScanStopCount 16
#define kMiscOrderGrowth 10
#define kOrderFixedPacketBytes 0x28
#define kOrderIndexBytes 2

/// #BUG Sends eight bytes; the tail +06..+07 is transmitted uninitialized.
struct TModelAckPacket
{ u4 sequence; u2 packetType; };
LAYOUT_CHECK(ModelAckPacketSizeCheck, sizeof(TModelAckPacket) == 8 && offsetof(TModelAckPacket, packetType) == 4);

struct TModelPacketPrefix
{
	u4 sequence;
	u2 packetType;

};
LAYOUT_CHECK(ModelWirePrefixCheck, sizeof(TModelPacketPrefix) == 8 && offsetof(TModelPacketPrefix, sequence) == 0 &&
	offsetof(TModelPacketPrefix, packetType) == 4 && sizeof(((TModelPacketPrefix *)0)->packetType) == 2);

struct TModelSyncPacket
{
	u4 sequence;
	u2 packetType;
	u2 checksum;
	u4 timing;
	u4 orderID;
	u4 state;
};
LAYOUT_CHECK(ModelSyncPacketCheck, sizeof(TModelSyncPacket) == 20 && offsetof(TModelSyncPacket, state) == 16);
LAYOUT_CHECK(ModelSyncWireOffsetsCheck, offsetof(TModelSyncPacket, sequence) == 0 && offsetof(TModelSyncPacket, packetType) == 4 &&
	offsetof(TModelSyncPacket, checksum) == 6 && offsetof(TModelSyncPacket, timing) == 8 &&
	offsetof(TModelSyncPacket, orderID) == 12 && sizeof(((TModelSyncPacket *)0)->checksum) == 2 &&
	sizeof(((TModelSyncPacket *)0)->state) == 4);

struct TModelNetworkSpeedPacket
{
	u4 sequence;
	u2 packetType;
	u2 resendDelayMs;
	u4 timing;
	u4 orderID;
	u2 latencyTicks;
	u2 side;
	u2 newFrameRate;

};
LAYOUT_CHECK(ModelRatePacketCheck, sizeof(TModelNetworkSpeedPacket) == 24 && offsetof(TModelNetworkSpeedPacket, latencyTicks) == 16 &&
	offsetof(TModelNetworkSpeedPacket, side) == 18 && offsetof(TModelNetworkSpeedPacket, newFrameRate) == 20);
LAYOUT_CHECK(ModelRateWireOffsetsCheck, offsetof(TModelNetworkSpeedPacket, sequence) == 0 && offsetof(TModelNetworkSpeedPacket, packetType) == 4 &&
	offsetof(TModelNetworkSpeedPacket, resendDelayMs) == 6 && offsetof(TModelNetworkSpeedPacket, timing) == 8 &&
	offsetof(TModelNetworkSpeedPacket, orderID) == 12 && sizeof(((TModelNetworkSpeedPacket *)0)->latencyTicks) == 2 &&
	sizeof(((TModelNetworkSpeedPacket *)0)->side) == 2 && sizeof(((TModelNetworkSpeedPacket *)0)->newFrameRate) == 2);

struct TModelShortPacket
{
	u4 sequence;
	u2 packetType;
	u2 side;
	u4 timing;
};
LAYOUT_CHECK(ModelShortPacketCheck, sizeof(TModelShortPacket) == 12 && offsetof(TModelShortPacket, side) == 6 &&
	offsetof(TModelShortPacket, timing) == 8);
LAYOUT_CHECK(ModelShortWirePrefixCheck, offsetof(TModelShortPacket, sequence) == 0 && offsetof(TModelShortPacket, packetType) == 4 &&
	sizeof(((TModelShortPacket *)0)->packetType) == 2 && sizeof(((TModelShortPacket *)0)->side) == 2);

struct TModelRateReportPacket
{
	u4 sequence;
	u2 packetType;
	u2 side;
	u2 frameRate;
	u2 roundTripMs;
};
LAYOUT_CHECK(ModelLatencyPacketCheck, sizeof(TModelRateReportPacket) == 12 && offsetof(TModelRateReportPacket, frameRate) == 8 &&
	offsetof(TModelRateReportPacket, roundTripMs) == 10);
LAYOUT_CHECK(ModelLatencyWirePrefixCheck, offsetof(TModelRateReportPacket, sequence) == 0 && offsetof(TModelRateReportPacket, packetType) == 4 &&
	offsetof(TModelRateReportPacket, side) == 6 && sizeof(((TModelRateReportPacket *)0)->packetType) == 2 &&
	sizeof(((TModelRateReportPacket *)0)->side) == 2 && sizeof(((TModelRateReportPacket *)0)->frameRate) == 2 &&
	sizeof(((TModelRateReportPacket *)0)->roundTripMs) == 2);

// 0x006B8AD0
u4 gModelLastPulseTiming[kMaxSides] = {0};

// 0x006B8AF0
TModelSyncRecord gModelSyncRecords[kModelSyncRecordCount] = {0};

// 0x006B91F8
TMainOrderState gOrderQueue[kMaxSides] = {0};

// 0x006B93D8
u4 gModelReconnectElapsedSeconds = 0;

// 0x006B93DC
u4 gModelLastSentBytes = 0;

// 0x006B93E0
u1 gModelQuittingStates[kMaxSides] = {0};

// 0x006B93E8
u4 gModelStallCheckThreshold = 0;

// 0x006B93EC Never referenced.
u4 gModelUnknown006B93EC = 0;

// 0x006B93F0
s4 gModelReconnectSide = 0;

// 0x006B93F8
ch gNetPlayerName[kNetPlayerNameBytes] = {0};

// 0x006B945C
bf gModelNetworkErrorSeen = false;

// 0x006B9460
u4 gModelReconnectTimeoutSeconds = 0;

// 0x006B9468
ch gNetSessionName[100] = {0};

// 0x006B94D0
TModelPulseRecord gModelPulseRecords[kMaxSides] = {0};

// 0x006B9510
s4 gModelLastLatencyAdjustment = 0;

// 0x006B9514
u4 gModelLastLatencyChangeTiming = 0;

// 0x006B9518
ch gNetMessageString[200] = {0};

// 0x006B95E0
u1 gModelPulseSchedule[kModelPulseScheduleLength] = {0};

// 0x006B9644
u4 gModelInitialConnectTimeoutMs = 0;

// 0x006B9648
bf gModelFrameRateReportsReceived[kMaxSides] = {0};

// 0x006B9650 Only the last byte is used: InitNetVars clears it.
u1 gModelUnknown006B9650[204] = {0};

// 0x006B9720 Never referenced.
u1 gModelUnknown006B9720[128] = {0};

// 0x006B97A0
u4 gModelStallCheckCount = 0;

// 0x006B97A8
ch gNetRejectPlayerName[kNetPlayerNameBytes] = {0};

// 0x006B980C Never referenced.
u4 gModelUnknown006B980C = 0;

// 0x006B9810
u4 gModelNetTiming = 0;

// 0x006B9814
u4 gModelTimerAccountingSeconds = 0;

// 0x006B9818
u4 gModelSyncLatency = 0;

// 0x006B981C Never referenced.
u4 gModelUnknown006B981C = 0;

// 0x006B9820
TModelOrderData *gMiscQueue = 0;

// 0x006B9824 Cleared when the reconnect timer starts; never read.
u4 gModelUnknown006B9824 = 0;

// 0x006B9828
bf gModelNightmareFail = false;

// 0x006B982C
u4 gModelSentBytes = 0;

// 0x006B9830
u4 gModelSyncOrderCountdown = 0;

// 0x006B9834
bf gNetCrates = false;

// 0x006B9838
u1 gNetWorms = 0;

// 0x006B983C Never referenced.
u4 gModelUnknown006B983C = 0;

// 0x006B9840
u1 gNetPlayerSide = 0;

// 0x006B9844
u1 gNetPlayerColour = 0;

// 0x006B9848
u1 gNetPlayerHandicap = 0;

// 0x006B984C
u1 gSpawnLocationIndex = 0;

// 0x006B9850
bf gModelHasStalled = false;

// 0x006B9854
u1 gModelStallType = 0;

// 0x006B9858
u2 gModelTicksPerSecond = 0;

// 0x006B985C
u2 gModelTicksThisSecond = 0;

// 0x006B9860
u2 gModelFramesThisSecond = 0;

// 0x006B9864
u2 gLimitedModelRate = 0;

// 0x006B9868
u2 gModelPulseIndex = 0;

// 0x006B986C
bf gModelPulseReady = false;

// 0x006B9870 Cleared in InitNetVars; never read.
u4 gModelUnknown006B9870 = 0;

// 0x006B9874
bf gModelFrameRateUpdateReady = false;

// 0x006B9878
u4 gModelAccumulatedFrameCount = 0;

// 0x006B987C
u4 gModelFrameRateSampleCount = 0;

// 0x006B9880
bf gModelTimerAccountingEnabled = false;

// 0x006B9884 Cleared in InitNetVars; never read.
u1 gModelUnknown006B9884 = 0;

// 0x006B9888
s4 gModelStallRatePenalty = 0;

// 0x006B988C
bf gModelLatencyChangePending = false;

// 0x006B9890
bf gModelLatencyOutOfSync = false;

// 0x006B9894
s4 gModelAIProcessingCount = 0;

// 0x006B9898 Cleared in InitNetVars; never read.
u4 gModelUnknown006B9898 = 0;

// 0x006B989C Cleared in InitNetVars; never read.
u4 gModelUnknown006B989C = 0;

// 0x006B98A0
bf gModelReconnectTimerActive = false;

// 0x006B98A4
bf gModelStallQuitHandled = false;

// 0x006B98A8 Never referenced.
u4 gModelUnknown006B98A8 = 0;

// 0x006B98AC
bf gModelWriteLog = false;

// 0x006B98B0 Cleared in InitNetVars; never read.
u4 gModelUnknown006B98B0 = 0;

// 0x006B98B4 Never referenced.
u4 gModelUnknown006B98B4 = 0;

// 0x006B98B8
bf gModelInSend = false;

// 0x006B98BC
u4 gModelResentPackets = 0;

// 0x006B98C0 Never referenced.
u4 gModelUnknown006B98C0 = 0;

// 0x006B98C4
u4 gModelBadOrderCount = 0;

// 0x006B98C8
bf gModelQuittingStatesReady = false;

// 0x006B98CC
bf gModelUseDirectPlayForInternet = false;

// 0x006B98D0
bf gModelForceFrameRateCheck = false;

// 0x006B98D4 Never referenced.
u4 gModelUnknown006B98D4 = 0;

// 0x006B98D8
bf gModelPrintAckAck = false;

// 0x006B98DC
TModelSendMember *gModelSendMembers = 0;

// 0x006B98E0
TModelReceiveMember *gModelReceiveMembers = 0;

// 0x006B98E4
TModelMessageNode *gModelMessageQueue = 0;

// 0x006B98E8 Never referenced.
u4 gModelUnknown006B98E8 = 0;

// 0x006B98EC
TModelStoredPacket *gModelStoredPackets = 0;

// 0x006B98F0 Cleared in InitNetVars; never read.
u4 gModelUnknown006B98F0 = 0;

// 0x006B98F4 Never referenced.
u4 gModelUnknown006B98F4 = 0;

// 0x006B98F8 Never referenced.
u4 gModelUnknown006B98F8 = 0;

// 0x006B98FC
bf gPlaybackGame = false;

// 0x006B9900
struct _iobuf *gModelLogFile = 0;

// 0x006B9904 Never referenced.
u4 gModelUnknown006B9904 = 0;

// 0x006B9908 Never referenced.
u4 gModelUnknown006B9908 = 0;

// 0x006B990C Never referenced.
u4 gModelUnknown006B990C = 0;

// 0x006B9910
u4 gModelReceiveMemberCount = 0;

// 0x006B9914
u4 gModelResendScanCount = 0;

// 0x006B9918
s4 gModelOrderCount = 0;

// 0x004E3AE4
u4 gMiscOrderCapacity = 200;
// 0x004E3AE8
s4 gGameTicksLatency = kDefaultGameTicksLatency;
// 0x004E3AEC
u4 gModelMinimumPulseDelayMs = 100;
// 0x004E3AF0
u4 gModelMaximumPulseDelayMs = 100;
// 0x004E3AF4
float gModelNetworkScale = 1.0f;
// 0x004E3AF8 Never referenced.
float gModelUnknown004E3AF8 = 1.0f;
// 0x004E3AFC Never referenced.
float gModelUnknown004E3AFC = 2.5f;
// 0x004E3B00
u1 gNetUnitCount = 1;
// 0x004E3B04
u1 gNetTechLevel = 1;
// 0x004E3B08
u2 gNetStartingCredits = 2500;
// 0x004E3B0C
u1 gNetAIPlayers = 1;
// 0x004E3B10
s2 gNetNetworkType = 4;
// 0x004E3B14
u2 gMyCurrentFrameRate = 100;
// 0x004E3B18
u2 gLimitedModelPct = 75;
// 0x004E3B1C
u4 gModelResendDelayMs = kDefaultModelResendDelayMs;
// 0x004E3B20 Second value of frig.txt; never read.
s4 gModelSecondFrigValue = 15;
// 0x004E3B24
s4 gModelConfiguredLatency = 2;
// 0x004E3B28 Never referenced.
s4 gModelUnknown004E3B28 = 1;
// 0x004E3B2C
s4 gModelSyncLostAtTick = -1;

// 0x0045A4B0
void ResetQuittingState(void)
{
	gModelQuittingStatesReady = true;
	memset(gModelQuittingStates, 0, sizeof(gModelQuittingStates));
}

// 0x0045A4D0
bf HandleQuittingState(void)
{
	bf waiting = false;
	if (gModelNightmareFail) return false;
	if (gGameType == GameTypeInternet && gModelUseDirectPlayForInternet) {
		for (u4 i = 0; i < kMaxSides; i++) {
			if (i != gSideId && gOrderQueue[i].playerActive && !gModelQuittingStates[i]) waiting = true;
		}
		return waiting;
	}
	if (gModelStoredPackets) return true;
	return false;
}

// 0x0045A540
void UpdateOrderQueueTiming(s4 latencyDifference)
{
	u4 timing = gModelNetTiming;
	for (u4 i = 0; i < kMaxSides; i++) {
		if (gOrderQueue[i].playerActive) {
			for (TModelOrderQueueNode *node = gOrderQueue[i].orders; node; node = node->next) {
				if (node->order.timing < timing) {
					node->order.timing = timing;
					timing = gModelNetTiming;
				}
			}
		}
	}
	u4 remaining = gMiscOrderCapacity;
	for (TModelOrderData *order = gMiscQueue; remaining-- != 0; order++) {
		if ((order->type == eModelQueueOrderQuit || order->type == eModelQueueOrderNetworkSpeed) && order->timing < timing) {
			order->timing = timing;
			timing = gModelNetTiming;
		}
	}
}

// 0x0045A5C0
bf ShouldSkipOrder(TModelOrderData *order)
{
	return false;
}

// 0x0045A5D0
bf CoalesceTimingOrder(TModelOrderData *order)
{
	u1 type = order->type;
	if (type != eModelQueueOrderSync && type != eModelQueueOrderLaterTiming && type != eModelQueueOrderUnknown15) {
		return false;
	}
	u4 remaining = gMiscOrderCapacity;
	for (TModelOrderData *entry = gMiscQueue; remaining-- != 0; entry++) {
		if (entry->type == type && entry->side == order->side) {
			if (entry->type == eModelQueueOrderSync && entry->timing == order->timing && entry->orderID == order->orderID) {
				return true;
			}
			if (entry->type == eModelQueueOrderUnknown15 && entry->state == order->state) {
				return true;
			}
			if (entry->type == eModelQueueOrderLaterTiming) {
				if (order->timing > entry->timing) entry->timing = order->timing;
				return true;
			}
		}
	}
	return false;
}

// 0x0045A670
void DestroyOrderQueue(s4 side)
{
	TModelOrderQueueNode *node;
	while (gOrderQueue[side].orders) {
		node = gOrderQueue[side].orders;
		gOrderQueue[side].orders = node->next;
		delete node;
	}
}

// 0x0045A6B0
void ResetNetworkingVars(void)
{
	for (u4 side = 0; side < kMaxSides; side++) DestroyOrderQueue(side);
	for (u4 i = 0; i < gMiscOrderCapacity; i++) gMiscQueue[i].type = eModelQueueOrderEmpty;
	TModelSendMember *first = gModelSendMembers;
	while (first) {
		TModelSendMember *old = first;
		first = first->next;
		delete old;
	}
	gModelSendMembers = 0;
	TModelReceiveMember *parent = gModelReceiveMembers;
	while (parent) {
		TModelPendingSequence *child = parent->pending;
		while (child) {
			TModelPendingSequence *old = child;
			child = child->next;
			delete old;
		}
		TModelReceiveMember *old = parent;
		parent = parent->next;
		delete old;
	}
	gModelReceiveMembers = 0;
	TModelStoredPacket *stored = gModelStoredPackets;
	while (stored) {
		TModelStoredPacket *old = stored;
		stored = stored->next;
		delete old;
	}
	gModelStoredPackets = 0;
	TModelMessageNode *message = gModelMessageQueue;
	while (message) {
		TModelMessageNode *old = message;
		message = message->next;
		delete old;
	}
	gModelMessageQueue = 0;
}

// 0x0045A7A0
void InitNetVars(void)
{
	gModelFrameRateUpdateReady = false;
	gModelLastSentBytes = 0;
	gModelTimerAccountingSeconds = 0;
	gModelSentBytes = 0;
	gModelNightmareFail = false;
	gModelQuittingStatesReady = false;
	gModelBadOrderCount = 0;
	TModelPulseRecord *record = gModelPulseRecords;
	memset(gModelLastPulseTiming, 0, sizeof(gModelLastPulseTiming));
	memset(gModelFrameRateReportsReceived, 0, sizeof(gModelFrameRateReportsReceived));
	for (; record < &gModelPulseRecords[kMaxSides]; record++) {
		record->sampleCount = 0;
		record->totalRoundTripMs = 0;
	}
	FILE *file = fopen("frig.txt", "r");
	if (file) {
		s4 value;
		/// #BUG At EOF the first read can set an uninitialised latency and the second can reuse the first value.
		if (fscanf(file, " %d ", &value)) gModelConfiguredLatency = value;
		if (fscanf(file, " %d ", &value)) gModelSecondFrigValue = value;
		fclose(file);
	}
	if (!gMiscQueue) gMiscQueue = (TModelOrderData *)malloc(gMiscOrderCapacity * sizeof(TModelOrderData));
	gModelNetworkErrorSeen = false;
	gModelUnknown006B9650[203] = 0;
	gModelLastLatencyChangeTiming = 0;
	gModelNetTiming = 0;
	gModelLastLatencyAdjustment = -1;
	gModelSyncOrderCountdown = 0;
	gModelSyncRandomValue = 0;
	gModelLatencyOutOfSync = false;
	gModelSyncLatency = 0;
	gModelTicksPerSecond = 0;
	gModelTicksThisSecond = 0;
	gMyCurrentFrameRate = 100;
	gModelFramesThisSecond = 0;
	gLimitedModelRate = 60;
	gModelPulseIndex = 0;
	gModelPulseReady = false;
	gModelUnknown006B9870 = 0;
	gModelAccumulatedFrameCount = 0;
	gModelFrameRateSampleCount = 0;
	gModelTimerAccountingEnabled = false;
	gModelUnknown006B9884 = 0;
	gModelStallRatePenalty = 0;
	gModelLatencyChangePending = false;
	gModelAIProcessingCount = 0;
	gModelUnknown006B9898 = 0;
	gModelUnknown006B989C = 0;
	gModelInitialConnectTimeoutMs = 60000;
	switch (gGameType) {
	case GameTypeNetwork: gModelNetworkScale = 2.0f; break;
	case GameTypeSerial: gModelNetworkScale = 2.0f; break;
	case GameTypeInternet: gModelNetworkScale = 2.1f; break;
	case GameTypeModem: gModelNetworkScale = 1.8f; break;
	default: gModelNetworkScale = 2.0f; break;
	}
	switch (gGameType) {
	case GameTypeNetwork:
	case GameTypeSerial:
		gModelStallCheckThreshold = 180;
		gGameTicksLatency = kDefaultGameTicksLatency;
		gModelResendDelayMs = 300;
		gModelReconnectTimeoutSeconds = 6;
		gModelMinimumPulseDelayMs = 150;
		gModelMaximumPulseDelayMs = 1500;
		break;
	case GameTypeModem:
	case GameTypeInternet:
		gGameTicksLatency = 75;
		gModelStallCheckThreshold = 300;
		gModelResendDelayMs = kDefaultModelResendDelayMs;
		gModelReconnectTimeoutSeconds = 30;
		gModelMinimumPulseDelayMs = 300;
		gModelMaximumPulseDelayMs = 1500;
		break;
	default:
		gGameTicksLatency = gModelConfiguredLatency;
		gModelStallCheckThreshold = 10;
		gModelResendDelayMs = kDefaultModelResendDelayMs;
		gModelMinimumPulseDelayMs = 100;
		gModelReconnectTimeoutSeconds = 10;
		gModelMaximumPulseDelayMs = 1000;
		break;
	}
	gModelStallCheckCount = 0;
	gModelReconnectTimerActive = false;
	gModelReconnectElapsedSeconds = 0;
	gModelStallQuitHandled = false;
	gModelUnknown006B98B0 = 0;
	gModelUnknown006B98F0 = 0;
}

// 0x0045AA80
u4 GetRandomSeed(void)
{
	return 0;
}

// 0x0045AA90
void InitNetSync(void)
{
	for (u4 i = 0; i < ARRAY_SIZE(gModelSyncRecords); i++) gModelSyncRecords[i].ticks = -1;
	gModelSyncLostAtTick = -1;
}

// 0x0045AAB0
void CheckNetSync(s4 ticks, u4 checksum, u4 latencyTicks)
{
	if (gModelSyncLostAtTick != -1) return;
	u4 i;
	for (i = 0; i < ARRAY_SIZE(gModelSyncRecords); i++) {
		if (gModelSyncRecords[i].ticks != ticks) continue;
		if (gModelSyncRecords[i].checksum == checksum) return;
		gModelSyncLostAtTick = ticks;
		if (gGameEndState == eMainGameEndUnset) {
			gGameEndState = eMainGameEndOutOfSync;
			gGameEndTime = GetTickCount();
			QueueMessage(GetTextString(GetTextID("ModelOutOfSync"), true), -1);
		}
	}
	for (i = 0; i < ARRAY_SIZE(gModelSyncRecords); i++) {
		if (gModelSyncRecords[i].ticks == -1) {
			gModelSyncRecords[i].ticks = ticks;
			gModelSyncRecords[i].latencyTicks = latencyTicks;
			gModelSyncRecords[i].checksum = checksum;
			return;
		}
	}
	u4 slot = 0;
	s4 oldest = gModelSyncRecords[0].ticks;
	for (i = 1; i < ARRAY_SIZE(gModelSyncRecords); i++) {
		if (gModelSyncRecords[i].ticks < oldest) {
			oldest = gModelSyncRecords[i].ticks;
			slot = i;
		}
	}
	gModelSyncRecords[slot].ticks = ticks;
	gModelSyncRecords[slot].latencyTicks = latencyTicks;
	gModelSyncRecords[slot].checksum = checksum;
}

// 0x0045ABA0
u4 GetNetTicks(void)
{
	return GetTickCount();
}

/// #BUG Percent signs in the message are interpreted as format directives in the network log.
// 0x0045ABB0
void NetLog(const ch *text)
{
	if (!gModelWriteLog) return;
	if (!gModelLogFile) {
		gModelLogFile = fopen("network.log", "w");
	} else {
		gModelLogFile = fopen("network.log", "a+");
	}
	if (gModelLogFile) {
		setvbuf(gModelLogFile, 0, _IONBF, 0);
		fprintf(gModelLogFile, text);
		fflush(gModelLogFile);
		fclose(gModelLogFile);
	}
	OutputDebugStringA(text);
}

// 0x0045AC30
s4 SendPacketAcknowledgment(u4 recipientID, u4 sequence, TModelReceiveMember *unused)
{
	TModelAckPacket packet;
	gModelSentBytes += sizeof(packet);
	packet.packetType = eModelPacketAck;
	packet.sequence = sequence;
	gModelInSend = true;
	s4 result = gWigNet->SendNetMessage((void *)recipientID, &packet, sizeof(packet), 0);
	gModelInSend = false;
	return result;
}

// 0x0045AC80
void AddToNetMessageQueue(TModelReceivedMessage *message)
{
	TModelMessageNode *node = new TModelMessageNode;
	node->next = 0;
	node->message = message;
	TModelMessageNode *tail = gModelMessageQueue;

	if (tail) {
		while (tail->next) tail = tail->next;
	}
	if (!tail) {
		gModelMessageQueue = node;
	} else {
		tail->next = node;
	}
}

// 0x0045ACC0
void RemoveStoredPacketsForPeer(u4 peerID)
{
	TModelStoredPacket *node = gModelStoredPackets;
	TModelStoredPacket *previous = 0;
	while (node) {
		if (node->peerID == peerID) {
			if (!previous) {
				gModelStoredPackets = node->next;
				delete node;
				node = gModelStoredPackets;
			} else {
				previous->next = node->next;
				delete node;
				node = previous->next;
			}
		} else {
			previous = node;
			node = node->next;
		}
	}
}

// 0x0045AD30
void RemoveNetworkMember(u4 peerID)
{
	RemoveStoredPacketsForPeer(peerID);
	for (TModelSendMember *node = gModelSendMembers; node; node = node->next) {
		if (node->peerID == peerID) node->removed = true;
	}
	for (TModelReceiveMember *receiver = gModelReceiveMembers; receiver; receiver = receiver->next) {
		if (receiver->peerID == peerID) receiver->removed = true;
	}
	gWigNet->RemoveMember(peerID);
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void FreeNetMessage(TModelReceivedMessage *message)
{
	HeapFree(GetProcessHeap(), 0, message->packet);
	HeapFree(GetProcessHeap(), 0, message);
}

// 0x0045AD80
void AcceptNewMessage(TModelReceivedMessage *message)
{
	TModelOrderData *packet = message->packet;
	u4 senderID = message->senderID;
	if (!packet->sequence) {
		if (packet->packetType != eModelPacketSync && gGameType != GameTypeInternet) gModelBadOrderCount++;
		if (gModelQuittingStatesReady && packet->packetType == eModelPacketOrder && message->packet->type == eModelQueueOrderQuitReply) {
			gModelQuittingStates[message->packet->side] = 1;
			FreeNetMessage(message);
			return;
		}
		AddToNetMessageQueue(message);
		return;
	}
	u2 type = packet->packetType;
	if (type == eModelPacketAck) {
		OutputDebugStringA("Got ACK in AcceptNewMessage\n");
		FreeNetMessage(message);
		return;
	}
	if (type != eModelPacketNetworkSpeed && type != eModelPacketOrder && type != eModelPacketRateReport && type != eModelPacketUnknown1004) {
		AddToNetMessageQueue(message);
		return;
	}
	if (type == eModelPacketOrder) {
		if (gModelQuittingStatesReady && packet->type == eModelQueueOrderQuitReply) {
			gModelQuittingStates[packet->side] = 1;
			FreeNetMessage(message);
			return;
		}
		/// #BUG An excessive count can still reach ProcessOrder and make it read past the 64 indices.
		if (packet->indexCount > kMaxOrderIndices) gModelBadOrderCount++;
	}
	bf found = false;
	TModelReceiveMember *member;
	for (member = gModelReceiveMembers; member; member = member->next) {
		if (member->peerID == senderID) {
			found = true;
			break;
		}
	}
	if (!found) {
		member = new TModelReceiveMember;
		member->peerID = senderID;
		member->nextSequence = 1;
		member->next = gModelReceiveMembers;
		member->pending = 0;
		member->removed = false;
		gModelReceiveMembers = member;
		gModelReceiveMemberCount++;
	}
	SendPacketAcknowledgment(senderID, packet->sequence, member);
	u4 sequence = packet->sequence;
	if (member->nextSequence > sequence) {
		FreeNetMessage(message);
		return;
	}
	if (sequence == member->nextSequence) {
		AddToNetMessageQueue(message);
		u4 next = ++member->nextSequence;
		bf removed;
		do {
			removed = false;
			for (TModelPendingSequence *pending = member->pending; pending; pending = pending->next) {
				if (pending->sequence == next) {
					member->pending = pending->next;
					delete pending;
					next = ++member->nextSequence;
					removed = true;
					break;
				}
			}
		} while (removed);
		return;
	}
	TModelPendingSequence *pending;
	for (pending = member->pending; pending; pending = pending->next) {
		if (pending->sequence == sequence) {
			FreeNetMessage(message);
			break;
		}
	}
	if (pending) return;
	AddToNetMessageQueue(message);
	pending = new TModelPendingSequence;
	pending->sequence = packet->sequence;
	pending->next = member->pending;
	member->pending = pending;
}

// 0x0045AFB0
bf CheckDPError(u4 peerID)
{
	bf result = false;
	switch (gWigNet->DPResult) {
		case DPERR_INVALIDPARAM:
			RemoveStoredPacketsForPeer(peerID);
			result = true;
			break;
		case DPERR_INVALIDPLAYER:
			RemoveStoredPacketsForPeer(peerID);
			result = true;
			break;
		case DPERR_BUSY:
			RemoveStoredPacketsForPeer(peerID);
			result = true;
			break;
		case DPERR_NOTLOGGEDIN:
			RemoveStoredPacketsForPeer(peerID);
			result = true;
			break;
	}
	return result;
}

// 0x0045B020
void StoreNetPacket(void *packetBytes, s4 size, TModelSendMember *member)
{
	TModelStoredPacket *packet = new TModelStoredPacket;
	/// #BUG Copying a full order reads past the 24-byte speed packet and the 12-byte frame rate report.
	memcpy(&packet->packetStorage, packetBytes, sizeof(TModelOrderData));
	packet->size = size;
	packet->peerID = member->peerID;
	packet->lastSentTimeMs = GetNetTicks();
	packet->next = 0;
	TModelStoredPacket *tail = gModelStoredPackets;
	if (tail) {
		while (tail->next) tail = tail->next;
		tail->next = packet;
	} else {
		gModelStoredPackets = packet;
	}
}

// 0x0045B0A0
void SendNetPacket(u4 recipientID, void *packetBytes, s4 size, bf store)
{
	if (gModelNightmareFail) return;
	TModelPacketPrefix *packet = (TModelPacketPrefix *)packetBytes;
	if (gModelUseDirectPlayForInternet && gGameType == GameTypeInternet) {
		gModelInSend = true;
		packet->sequence = 0;
		gWigNet->SendNetMessage((void *)recipientID, packetBytes, size, 1);
		CheckDPError(0);
		gModelInSend = false;
		return;
	}
	if (!recipientID && !store) {
		gModelInSend = true;
		packet->sequence = 0;
		if (gGameType == GameTypeInternet) {
			gModelSentBytes += size;
			gWigNet->SendNetMessage(0, packetBytes, size, 1);
		} else {
			gModelSentBytes += size;
		}
		/// #BUG Internet sync packets are sent a second time here.
		gWigNet->SendNetMessage(0, packetBytes, size, 0);
		gModelInSend = false;
		return;
	}
	if (!recipientID) {
		TWignetMember *members = gWigNet->GetMemberList(0);
		if (members) {
			for (TWignetMember *player = members; player; player = player->fNext) {
				u4 id = player->fID;
				if (id != gWigNet->DPlayerID) {
					TModelSendMember *head = gModelSendMembers;
					bf found = false;
					TModelSendMember *member;
					for (member = head; member; member = member->next) {
						if (member->peerID == id) {
							found = true;
							break;
						}
					}
					if (!found) {
						member = new TModelSendMember;
						member->peerID = id;
						member->sequence = 0;
						member->next = gModelSendMembers;
						member->removed = false;
						gModelSendMembers = member;
					}
					if (!member->removed) {
						if (store) packet->sequence = ++member->sequence;
						else packet->sequence = 0;
						gModelInSend = true;
						gModelSentBytes += size;
						gWigNet->SendNetMessage((void *)member->peerID, packetBytes, size, 0);
						gModelInSend = false;
						if (store) StoreNetPacket(packetBytes, size, member);
						CheckDPError(member->peerID);
					}
				}
			}
		}
	} else {
		bf found = false;
		TModelSendMember *member;
		for (member = gModelSendMembers; member; member = member->next) {
			if (member->peerID == recipientID) {
				found = true;
				break;
			}
		}
		if (!found) {
			member = new TModelSendMember;
			member->peerID = recipientID;
			member->sequence = 0;
			member->next = gModelSendMembers;
			member->removed = false;
			gModelSendMembers = member;
		}
		if (!member->removed) {
			if (store) packet->sequence = ++member->sequence;
			else packet->sequence = 0;
			gModelInSend = true;
			gModelSentBytes += size;
			gWigNet->SendNetMessage((void *)member->peerID, packetBytes, size, 0);
			gModelInSend = false;
			if (store) StoreNetPacket(packetBytes, size, member);
			CheckDPError(member->peerID);
		}
	}
}

// 0x0045B330
void RemoveStoredPacket(u4 peerID, u4 sequence)
{
	TModelStoredPacket *previous = 0;
	for (TModelStoredPacket *packet = gModelStoredPackets; packet; packet = packet->next) {
		if (packet->peerID == peerID && packet->packetStorage.sequence == sequence) {
			if (!previous) gModelStoredPackets = packet->next;
			else previous->next = packet->next;
			delete packet;
			return;
		}
		previous = packet;
	}
}

// 0x0045B390
bf HandleNetMessages(void)
{
	GetNetTicks();
	TModelReceivedMessage *message = (TModelReceivedMessage *)gWigNet->GetNetMessage();
	GetNetTicks();
	while (message) {
		if (message->packet->packetType == eModelPacketAck) {
			RemoveStoredPacket(message->senderID, message->packet->sequence);
			FreeNetMessage(message);
		} else {
			AcceptNewMessage(message);
		}
		GetNetTicks();
		message = (TModelReceivedMessage *)gWigNet->GetNetMessage();
		GetNetTicks();
	}
	double delay = gModelResendDelayMs;
	TModelStoredPacket *packet = gModelStoredPackets;
	gModelResendScanCount = 0;
	u4 ticks = GetNetTicks();
	while (packet) {
		/// #BUG Every scan starts at the head, so packets beyond the first fifteen have to wait for earlier entries to leave.
		if (++gModelResendScanCount == kResendScanStopCount) return true;
		double elapsed = ticks - (double)packet->lastSentTimeMs;
		if (elapsed < 0.0 || elapsed > delay) {
			gModelInSend = true;
			gModelResentPackets++;
			gModelSentBytes += packet->size;
			gWigNet->SendNetMessage((void *)packet->peerID, packet, packet->size, 0);
			gModelInSend = false;
			packet->lastSentTimeMs = ticks;
		}
		packet = packet->next;
	}
	return false;
}

// 0x0045B510
TModelReceivedMessage *RemoveFromNetMessageQueue(void)
{
	u4 attempts = 0;
	if (gGameType == GameTypeInternet) {
		while (attempts < 3) {
			if (!HandleNetMessages()) break;
			attempts++;
			Sleep(100);
		}
	} else {
		HandleNetMessages();
	}
	TModelMessageNode *node = gModelMessageQueue;
	if (node) {
		TModelReceivedMessage *message = node->message;
		gModelMessageQueue = node->next;
		delete node;
		return message;
	}
	return 0;
}

// 0x0045B570
void SetMyCurrentFrameRate(s2 rate)
{
	if (rate && (u2)rate != gMyCurrentFrameRate) {
		gMyCurrentFrameRate = rate;
		UpdateModelPulseSchedule();
	}
}

/// #BUG Other packet bytes are not initialized.
// 0x0045B590
void SetLimitedModelPct(u2 pct)
{
	if (pct != gLimitedModelPct) {
		gLimitedModelPct = pct;
		if (pct > 100) gLimitedModelPct = 100;
		TModelOrderData order;
		order.timing = gGameTicks + gGameTicksLatency;
		order.type = eModelQueueOrderPercentage;
		order.state = gLimitedModelPct;
		order.indexCount = 0;
		AddOrderQueueEntry(&order);
		if (gIsNetworkGame) BroadcastOrderPacket(&order);
	}
}

// 0x0045B610
void UpdateModelPulseSchedule(void)
{
	float step = 0.0f;
	gModelAIProcessingCount = 0;
	if (gLimitedModelRate) {
		if (gLimitedModelPct <= 7) step = 8;
		else if (gLimitedModelPct <= 23) step = 10;
		else if (gLimitedModelPct <= 39) step = 12;
		else if (gLimitedModelPct <= 59) step = 15;
		else if (gLimitedModelPct <= 78) step = 20;
		else if (gLimitedModelPct <= 94) step = 25;
		else step = gLimitedModelRate;
		if (step > gLimitedModelRate) step = gLimitedModelRate;
		step -= gModelStallRatePenalty;
		gModelAIProcessingCount = step;
		if (gModelAIProcessingCount < 0) gModelAIProcessingCount = 0;
		if (step <= 0.0f) step = 0.0f;
		else {
			float frameRate = gMyCurrentFrameRate;
			step = frameRate / step;
		}
	}
	memset(gModelPulseSchedule, 0, sizeof(gModelPulseSchedule));
	if (step <= 0.0f) {
		if (!gForceModelProcessing) return;
		step = 1.0f;
	}
	if (step < 1.0f) step = 1.0f;
	float position = 0.0f;
	u2 index = 0;
	do {
		position += step;
		gModelPulseSchedule[index] = 1;
		index = position;
	} while (index < kModelPulseScheduleLength);
	gModelPulseIndex = 0;
}

// 0x0045B790
u1 GetModelPulse(void)
{
	if (gModelPulseIndex >= kModelPulseScheduleLength) {
		if (gIsNetworkGame && !gModelPulseReady) {
			return 0;
		}
		gModelPulseReady = false;
		gModelPulseIndex = 1;
		return gModelPulseSchedule[0];
	}
	return gModelPulseSchedule[gModelPulseIndex++];
}

// 0x0045B7E0
void InitNet(void)
{
	InitNetVars();
	InitNetSync();
	gModelReceiveMembers = 0;
	gModelSendMembers = 0;
	gModelStoredPackets = 0;
	for (u4 i = 0; i < gMiscOrderCapacity; i++) gMiscQueue[i].type = eModelQueueOrderEmpty;
}

// 0x0045B830
void SetLimitedModelRate(u2 rate)
{
}

/// #BUG Allocation failure is not checked.
// 0x0045B840
void StoreOverflowMiscOrder(TModelOrderData *order)
{
	u4 latestTiming[kMaxSides];
	memset(latestTiming, 0, sizeof(latestTiming));
	s4 replacement = -1;
	s4 index = 0;
	u4 priority = 1000;
	u4 remaining = gMiscOrderCapacity;
	for (TModelOrderData *entry = gMiscQueue; remaining-- != 0; entry++) {
		u1 type = entry->type;
		if (type < kModelFirstRetainedMiscOrder) {
			priority = 0;
			replacement = index;
		} else if (type == eModelQueueOrderSync) {
			if (latestTiming[entry->side] < entry->timing) {
				latestTiming[entry->side] = entry->timing;
			} else if (!entry->state) {
				if (priority > 1) {
					priority = 1;
					replacement = index;
				}
			} else if (priority > 2) {
				priority = 2;
				replacement = index;
			}
		} else if (type == eModelQueueOrderRateReport && order->side == entry->side && order->type == eModelQueueOrderRateReport &&
			entry->timing >= order->timing) {
			entry->timing = order->timing;
			return;
		}
		index++;
	}
	if (replacement != -1) {
		memcpy(&gMiscQueue[replacement], order, sizeof(TModelOrderData));
	} else {
		gMiscQueue = (TModelOrderData *)realloc(gMiscQueue, sizeof(TModelOrderData) * (gMiscOrderCapacity + kMiscOrderGrowth));
		for (u4 i = 0; i < kMiscOrderGrowth; i++) {
			gMiscQueue[gMiscOrderCapacity + i].type = eModelQueueOrderEmpty;
		}
		memcpy(&gMiscQueue[gMiscOrderCapacity], order, sizeof(TModelOrderData));
		gMiscOrderCapacity += kMiscOrderGrowth;
	}
}

// 0x0045B830
void ReportFullOrderQueue(void)
{
}

// 0x0045B9B0
void AddOrderQueueEntry(TModelOrderData *order)
{
	TModelOrderData *entry = gMiscQueue;
	u4 side = gIsNetworkGame ? order->side : 0;
	if (ShouldSkipOrder(order)) return;
	if (CoalesceTimingOrder(order)) return;
	if (order->type >= kModelFirstGameplayOrder) {
		order->timing = gGameTicks + gGameTicksLatency;
		TModelOrderQueueNode *node = new TModelOrderQueueNode;
		node->next = 0;
		memcpy(&node->order, order, sizeof(TModelOrderData));
		if (!gOrderQueue[side].orders) {
			gOrderQueue[side].orders = node;
			return;
		}
		TModelOrderQueueNode *current = gOrderQueue[side].orders;
		TModelOrderQueueNode *previous = current;
		while (current->next && current->order.timing < order->timing) {
			previous = current;
			current = current->next;
		}
		if (current->order.timing > order->timing) {
			if (previous == current) {
				node->next = gOrderQueue[side].orders;
				gOrderQueue[side].orders = node;
				return;
			}
			node->next = current;
			previous->next = node;
		} else if (current->order.timing == order->timing) {
			while (current && current->order.timing == order->timing && current->order.orderID < order->orderID) {
				previous = current;
				current = current->next;
			}
			if (previous == current) {
				node->next = gOrderQueue[side].orders;
				gOrderQueue[side].orders = node;
				return;
			}
			node->next = current;
			previous->next = node;
		} else if (!current->next) {
			current->next = node;
		}
		return;
	}
	u4 remaining = gMiscOrderCapacity;
	for (; remaining-- != 0; entry++) {
		if (entry->type == eModelQueueOrderEmpty) {
			memcpy(entry, order, sizeof(TModelOrderData));
			return;
		}
	}
	ReportFullOrderQueue();
	StoreOverflowMiscOrder(order);
}

// 0x0045BB50
void HandleOrderQueue(TModelOrderData *order)
{
	if (order->type == eModelQueueOrderPlayerReady || order->type == eModelQueueOrderIgnoredReceive8) return;
	if (CoalesceTimingOrder(order)) return;
	if (order->type >= kModelFirstGameplayOrder) {
		u4 side = order->side;
		TModelOrderQueueNode *node = new TModelOrderQueueNode;
		node->next = 0;
		memcpy(&node->order, order, sizeof(TModelOrderData));
		if (!gOrderQueue[side].orders) {
			gOrderQueue[side].orders = node;
			return;
		}
		TModelOrderQueueNode *current = gOrderQueue[side].orders;
		TModelOrderQueueNode *previous = current;
		while (current->next && current->order.timing < order->timing) {
			previous = current;
			current = current->next;
		}
		if (current->order.timing > order->timing) {
			if (previous == current) {
				node->next = gOrderQueue[side].orders;
				gOrderQueue[side].orders = node;
				return;
			}
			node->next = current;
			previous->next = node;
		} else if (current->order.timing == order->timing) {
			while (current && current->order.timing == order->timing && current->order.orderID < order->orderID) {
				previous = current;
				current = current->next;
			}
			if (previous == current) {
				node->next = gOrderQueue[side].orders;
				gOrderQueue[side].orders = node;
				return;
			}
			node->next = current;
			previous->next = node;
		} else if (!current->next) {
			current->next = node;
		}
		return;
	}
	u4 remaining = gMiscOrderCapacity;
	for (TModelOrderData *entry = gMiscQueue; remaining-- != 0; entry++) {
		if (entry->type == eModelQueueOrderEmpty) {
			memcpy(entry, order, sizeof(TModelOrderData));
			return;
		}
	}
	ReportFullOrderQueue();
	StoreOverflowMiscOrder(order);
}
// 0x0045BCC0
void BroadcastOrderPacket(TModelOrderData *order)
{
	u1 type = order->type;
	if (type >= kModelFirstGameplayOrder && gAIArray[order->side].fIsAI) return;
	if (!type) return;
	if (type == eModelQueueOrderSync) {
		TModelSyncPacket packet;
		packet.timing = order->timing;
		packet.packetType = eModelPacketSync;
		packet.orderID = (order->orderID & kModelSyncOrderIDMask) | (order->side << kModelSyncSideShift);
		packet.checksum = order->parameter1A;
		s4 size = offsetof(TModelSyncPacket, state);
		if (order->state) {
			packet.state = order->state;
			size = sizeof(packet);
			packet.timing |= SYNCTIMINGFLAGS_HASSTATE;
		}
		SendNetPacket(0, &packet, size, false);
	} else if (type == eModelQueueOrderNetworkSpeed) {
		TModelNetworkSpeedPacket packet;
		packet.timing = order->timing;
		packet.orderID = order->orderID;
		packet.side = order->side;
		packet.latencyTicks = order->state;
		packet.packetType = eModelPacketNetworkSpeed;
		packet.resendDelayMs = order->parameter1A;
		packet.newFrameRate = order->parameter1C;
		SendNetPacket(0, &packet, sizeof(packet), true);
	} else {
		if (type >= kModelFirstGameplayOrder) {
			order->timing = gGameTicks + gGameTicksLatency;
		}
		order->packetType = eModelPacketOrder;
		/// #BUG Both send paths include two extra bytes that the caller may have left uninitialised.
		SendNetPacket(0, order, kOrderIndexBytes * order->indexCount + kOrderFixedPacketBytes, true);
	}
}

// 0x0045BE00
void SendOrderPacketTo(TModelOrderData *order, u4 recipientID)
{
	u1 type = order->type;
	if (type >= kModelFirstGameplayOrder && gAIArray[order->side].fIsAI) return;
	if (!type || ShouldSkipOrder(order)) return;
	if (order->type == eModelQueueOrderPulseReply) {
		TModelShortPacket packet;
		packet.timing = order->timing;
		packet.packetType = eModelPacketPulseReply;
		packet.side = order->side;
		SendNetPacket(recipientID, &packet, sizeof(packet), false);
	} else if (order->type == eModelQueueOrderLaterTiming) {
		TModelShortPacket packet;
		packet.timing = order->timing;
		packet.packetType = eModelPacketLaterTiming;
		packet.side = order->side;
		SendNetPacket(recipientID, &packet, sizeof(packet), false);
	} else {
		if (order->type >= kModelFirstGameplayOrder) order->timing = gGameTicksLatency + gGameTicks;
		order->packetType = eModelPacketOrder;
		SendNetPacket(recipientID, order, kOrderIndexBytes * order->indexCount + kOrderFixedPacketBytes, true);
	}
}

// 0x0045BF00
void SubmitModelOrder(TModelOrderData *order)
{
	gModelOrderCount++;
	order->orderID = 0;
	if (gIsNetworkGame) {
		u1 type = order->type;
		if (!(type >= kModelFirstGameplayOrder && gAIArray[order->side].fIsAI) &&
			(type >= kModelFirstGameplayOrder || type == eModelQueueOrderNetworkSpeed || type == eModelQueueOrderQuit)) {
			order->orderID = ++gOrderQueue[gSideId].lastContiguousOrderID;
		}
	} else {
		order->orderID = ++gOrderQueue[0].lastContiguousOrderID;
	}
	if (gIsNetworkGame) BroadcastOrderPacket(order);
	AddOrderQueueEntry(order);
}

// 0x0045BFA0
void HandleReceivedOrderID(TModelOrderData *order)
{
	if (gOrderQueue[order->side].lastContiguousOrderID + 1 == order->orderID) {
		bf found;
		do {
			found = false;
			gOrderQueue[order->side].lastContiguousOrderID++;
			for (u4 index = 0; !found && index < gOrderQueue[order->side].pendingOrderSlotCount; index++) {
				if (gOrderQueue[order->side].lastContiguousOrderID + 1 == gOrderQueue[order->side].pendingOrderIDs[index]) {
					gOrderQueue[order->side].pendingOrderIDs[index] = 0;
					found = true;
				}
			}
		} while (found);
	} else if (gOrderQueue[order->side].lastContiguousOrderID + 1 < order->orderID) {
		bf found = false;
		for (u4 index = 0; !found && index < gOrderQueue[order->side].pendingOrderSlotCount; index++) {
			if (gOrderQueue[order->side].pendingOrderIDs[index] == 0) {
				gOrderQueue[order->side].pendingOrderIDs[index] = order->orderID;
				found = true;
			}
		}
		if (!found) {
			gOrderQueue[order->side].pendingOrderIDs = (u4 *)realloc(gOrderQueue[order->side].pendingOrderIDs,
				(gOrderQueue[order->side].pendingOrderSlotCount + 1) * sizeof(u4));
			gOrderQueue[order->side].pendingOrderIDs[gOrderQueue[order->side].pendingOrderSlotCount] = order->orderID;
			gOrderQueue[order->side].pendingOrderSlotCount++;
		}
	}
}

// 0x0045B830
void DebugLog(const ch *string, s4 unusedArgument)
{
}

// 0x0045B830
void FlushDebugLog()
{
}

// 0x0045B830
void PlayRecordedOrders(void)
{
}

// 0x0045B830
void StartRecording(u4 seed, u4 side)
{
}

// 0x0045B830
void StopRecording(void)
{
}

// 0x0045B830
void StopPlayback(void)
{
}

// 0x0045B830
void FreeRecordedOrders(void)
{
}

// 0x0045B830
void StartNetworkOrders(void)
{
}

// 0x0045B830
void ReportSessionLost(void)
{
}

// 0x0045C0E0
void GetNetworkOrders(void)
{
	bf finished = false;
	if (!gIsNetworkGame) return;
	StartNetworkOrders();
	do {
		TModelReceivedMessage *message = RemoveFromNetMessageQueue();
		if (message) {
			TModelOrderData speedOrder, syncOrder, rateReportOrder, timingStateOrder, pulseOrder, laterOrder;
			TModelOrderData *receivedOrder = message->packet;
			bf inactive = false;
			if (receivedOrder->packetType == eModelPacketOrder) {
				if (receivedOrder->type == eModelQueueOrderQuit || receivedOrder->type >= kModelFirstGameplayOrder) {
					/// #BUG An invalid side in a received order can read and write past gOrderQueue.
					if (!gOrderQueue[receivedOrder->side].playerActive) inactive = true;
					gOrderQueue[receivedOrder->side].lastHeardTick = gGameTicks;
					if (receivedOrder->timing < gModelNetTiming) receivedOrder->timing = gModelNetTiming;
				}
				if (!inactive && receivedOrder->type < 0x35) {
					if (receivedOrder->type != eModelQueueOrderQuit) receivedOrder->senderID = message->senderID;
					if (receivedOrder->type >= kModelFirstGameplayOrder || receivedOrder->type == eModelQueueOrderQuit) HandleReceivedOrderID(receivedOrder);
					HandleOrderQueue(receivedOrder);
				} else {
					gModelBadOrderCount++;
				}
			} else if (receivedOrder->packetType == eModelPacketPulseReply) {
				TModelShortPacket *packet = (TModelShortPacket *)receivedOrder;
				pulseOrder.timing = packet->timing;
				pulseOrder.side = packet->side;
				pulseOrder.type = eModelQueueOrderPulseReply;
				HandleOrderQueue(&pulseOrder);
			} else if (receivedOrder->packetType == eModelPacketNetworkSpeed) {
				TModelNetworkSpeedPacket *packet = (TModelNetworkSpeedPacket *)receivedOrder;
				speedOrder.timing = packet->timing;
				speedOrder.orderID = packet->orderID;
				speedOrder.side = packet->side;
				speedOrder.state = packet->latencyTicks;
				speedOrder.type = eModelQueueOrderNetworkSpeed;
				speedOrder.parameter1A = packet->resendDelayMs;
				speedOrder.parameter1C = packet->newFrameRate;
				bf senderInactive = false;
				if (!gOrderQueue[speedOrder.side].playerActive) senderInactive = true;
				gOrderQueue[speedOrder.side].lastHeardTick = gGameTicks;
				if (speedOrder.timing < gModelNetTiming) speedOrder.timing = gModelNetTiming;
				if (!senderInactive) {
					HandleReceivedOrderID(&speedOrder);
					HandleOrderQueue(&speedOrder);
				}
			} else if (receivedOrder->packetType == eModelPacketLaterTiming) {
				TModelShortPacket *packet = (TModelShortPacket *)receivedOrder;
				laterOrder.timing = packet->timing;
				laterOrder.side = packet->side;
				laterOrder.type = eModelQueueOrderLaterTiming;
				HandleOrderQueue(&laterOrder);
			} else if (receivedOrder->packetType == eModelPacketSync) {
				TModelSyncPacket *packet = (TModelSyncPacket *)receivedOrder;
				syncOrder.type = eModelQueueOrderSync;
				syncOrder.timing = packet->timing & kModelSyncTimingMask;
				syncOrder.orderID = packet->orderID & kModelSyncOrderIDMask;
				syncOrder.parameter1A = packet->checksum;
				syncOrder.side = (packet->orderID >> kModelSyncSideShift) & kModelSyncSideMask;
				syncOrder.senderID = message->senderID;
				if (packet->timing & SYNCTIMINGFLAGS_HASSTATE)
					syncOrder.state = packet->state;
				else
					syncOrder.state = 0;
				HandleOrderQueue(&syncOrder);
			} else if (receivedOrder->packetType == eModelPacketRateReport) {
				TModelRateReportPacket *packet = (TModelRateReportPacket *)receivedOrder;
				rateReportOrder.type = eModelQueueOrderRateReport;
				rateReportOrder.timing = packet->frameRate;
				rateReportOrder.senderID = message->senderID;
				rateReportOrder.state = packet->roundTripMs;
				rateReportOrder.side = packet->side;
				HandleOrderQueue(&rateReportOrder);
			} else if (receivedOrder->packetType == eModelPacketUnknown1004) {
				TModelSyncPacket *packet = (TModelSyncPacket *)receivedOrder;
				timingStateOrder.type = eModelQueueOrderUnknown15;
				timingStateOrder.timing = packet->timing;
				timingStateOrder.state = packet->orderID;
				timingStateOrder.senderID = message->senderID;
				timingStateOrder.side = 0;
				HandleOrderQueue(&timingStateOrder);
			} else if (receivedOrder->packetType == WIGNET_SESSION_LOST) {
				ReportSessionLost();
				RefreshNetworkUI();
			} else if (receivedOrder->packetType == WIGNET_MEMBER_REMOVED || receivedOrder->packetType == 30) {
				RefreshNetworkUI();
			} else if (receivedOrder->packetType == WIGNET_HOST_CHANGED) {
				DebugLog("I Have Become the Host!!!!\n", 0);
				RefreshNetworkUI();
			} else if (receivedOrder->packetType == WIGNET_MEMBER_ADDED) {
				RefreshNetworkUI();
			}
			FreeNetMessage(message);
		} else {
			finished = true;
		}
	} while (!finished);
}

// 0x0045C430
bf IsSessionHost(void)
{
	return gWigNet->fHostSession;
}

// 0x0045C440
void CompleteNetPulseState(void)
{
	for (u4 i = 0; i < kMaxSides; i++) {
		if (gOrderQueue[i].playerActive && !gModelFrameRateReportsReceived[i]) return;
	}
	gModelFrameRateUpdateReady = true;
	memset(gModelFrameRateReportsReceived, 0, sizeof(gModelFrameRateReportsReceived));
}

// 0x0045C480
void UpdateGameSpeed(void)
{
	s4 lowestFrameRate = -1;
	s4 activePlayerCount = 0;
	s4 largestDelay = -1;
	gModelFrameRateUpdateReady = false;
	if (!gIsNetworkGame) {
		gLimitedModelRate = gMyCurrentFrameRate;
		gGameTicksLatency = gModelConfiguredLatency;
		UpdateModelPulseSchedule();
		return;
	}
	if (!gWigNet->fHostSession) return;
	if (!gOrderQueue[gSideId].playerActive) return;
	for (u4 i = 0; i < gTotalPlayers; i++) {
		if (gOrderQueue[i].playerActive) {
			activePlayerCount++;
			if (lowestFrameRate == -1) lowestFrameRate = gOrderQueue[i].reportedFrameRate;
			else if (gOrderQueue[i].reportedFrameRate < lowestFrameRate) lowestFrameRate = gOrderQueue[i].reportedFrameRate;
			if (largestDelay == -1) largestDelay = gOrderQueue[i].reportedRoundTripMs;
			else if (gOrderQueue[i].reportedRoundTripMs > largestDelay) largestDelay = gOrderQueue[i].reportedRoundTripMs;
		}
	}
	if (lowestFrameRate == -1) return;
	if (lowestFrameRate < 8) lowestFrameRate = 8;
	s4 minimumDelay;
	if (activePlayerCount == 1) {
		largestDelay = gModelConfiguredLatency;
		minimumDelay = 100;
		gModelMinimumPulseDelayMs = 100;
	} else {
		minimumDelay = gModelMinimumPulseDelayMs;
	}
	s4 newFrameRate = 0;
	s4 currentRate = gLimitedModelRate;
	if (lowestFrameRate != currentRate || gModelForceFrameRateCheck) {
		if (lowestFrameRate < currentRate) newFrameRate = lowestFrameRate;
		else if (abs(lowestFrameRate - currentRate) > 3) newFrameRate = currentRate + 3;
	}
	u4 newLatencyTicks = 0;
	u4 resendDelay = gModelResendDelayMs;
	s4 oldLatency = gGameTicksLatency;
	if (!gModelLatencyChangePending && !gOrderQueue[gSideId].quitPending) {
		largestDelay >>= 1;
		if (largestDelay < minimumDelay) largestDelay = minimumDelay;
		if (largestDelay > (s4)gModelMaximumPulseDelayMs) largestDelay = gModelMaximumPulseDelayMs;
		resendDelay = largestDelay * 2;
		u4 rate;
		if (gLimitedModelPct <= 7) rate = 8;
		else if (gLimitedModelPct <= 23) rate = 10;
		else if (gLimitedModelPct <= 39) rate = 12;
		else if (gLimitedModelPct <= 59) rate = 15;
		else if (gLimitedModelPct <= 78) rate = 20;
		else if (gLimitedModelPct <= 94) rate = 25;
		else rate = currentRate;
		if (rate > currentRate) rate = currentRate;
		s4 scaled = (rate * largestDelay) / 1000 + 1;
		s4 boundedLatencyTicks = scaled * gModelNetworkScale;
		if (boundedLatencyTicks != oldLatency) {
			s4 candidate = boundedLatencyTicks;
			if (boundedLatencyTicks < oldLatency) {
				boundedLatencyTicks = oldLatency * 72U / 100;
				if (boundedLatencyTicks < candidate) boundedLatencyTicks = candidate;
			} else if (boundedLatencyTicks > oldLatency) {
				boundedLatencyTicks = oldLatency * 100U / 72;
				if (boundedLatencyTicks > candidate) boundedLatencyTicks = candidate;
			}
			if (boundedLatencyTicks != oldLatency) {
				newLatencyTicks = boundedLatencyTicks;
				gModelLatencyChangePending = true;
			}
		}
	}
	TModelOrderData order;
	if (newLatencyTicks < oldLatency) order.timing = gGameTicks + oldLatency;
	else order.timing = gGameTicks + newLatencyTicks;
	order.parameter1A = resendDelay;
	order.state = newLatencyTicks;
	order.parameter1C = newFrameRate;
	order.side = gSideId;
	order.type = eModelQueueOrderNetworkSpeed;
	order.packetType = eModelPacketOrder;
	order.indexCount = 0;
	order.senderID = gWigNet->DPlayerID;
	SubmitModelOrder(&order);
}

// 0x0045C740
void ProcessPulseSignal(void)
{
	s4 oldest = -1;
	s4 percentage = -1;
	TModelOrderData quit;
	u4 remaining = gMiscOrderCapacity;
	TModelOrderData *order;
	for (order = gMiscQueue; remaining-- != 0; order++) {
		u1 type = order->type;
		if (type == eModelQueueOrderSync) {
			gOrderQueue[order->side].lastHeardTick = gGameTicks;
			if (gOrderQueue[order->side].playerActive && !gOrderQueue[order->side].quitPending) {
				u4 orderID = order->orderID;
				gOrderQueue[order->side].pulseReceived = true;
				gModelLastPulseTiming[order->side] = order->timing;
				if (orderID <= gOrderQueue[order->side].lastContiguousOrderID && order->timing > gOrderQueue[order->side].confirmedTiming) {
					gOrderQueue[order->side].confirmedTiming = order->timing;
				}
				CheckNetSync(order->timing, order->parameter1A, 0);
				if (order->state) {
					TModelOrderData reply;
					reply.timing = order->state;
					reply.side = gSideId;
					reply.type = eModelQueueOrderPulseReply;
					reply.indexCount = 0;
					SendOrderPacketTo(&reply, order->senderID);
				}
			}
			order->type = eModelQueueOrderEmpty;
		} else if (type == eModelQueueOrderPulseReply) {
			gOrderQueue[order->side].lastHeardTick = gGameTicks;
			u4 roundTripMs = GetNetTicks() - order->timing;
			gModelPulseRecords[order->side].sampleCount++;
			gModelPulseRecords[order->side].totalRoundTripMs += roundTripMs;
			order->type = eModelQueueOrderEmpty;
		} else if (type == eModelQueueOrderQuit) {
			if (!gOrderQueue[order->parameter1A].quitPending) {
				TModelOrderData reply;
				reply.type = eModelQueueOrderQuitReply;
				reply.indexCount = 0;
				reply.side = gSideId;
				reply.state = order->parameter1A;
				SendOrderPacketTo(&reply, order->senderID);
				gOrderQueue[order->parameter1A].quitPending = true;
				gOrderQueue[order->parameter1A].quitTiming = order->timing;
				if (gModelStallCheckCount) {
					gModelStallQuitHandled = true;
					gModelReconnectTimerActive = false;
					gModelStallCheckCount = 0;
					gModelReconnectElapsedSeconds = 0;
				}
			}
		} else if (type == eModelQueueOrderPercentage) {
			if (order->timing <= gGameTicks) {
				percentage = order->state;
				order->type = eModelQueueOrderEmpty;
			}
		} else if (type == eModelQueueOrderRateReport) {
			if (gWigNet->fHostSession) {
				gOrderQueue[order->side].reportedFrameRate = order->timing;
				gOrderQueue[order->side].reportedRoundTripMs = order->state;
				gOrderQueue[order->side].lastHeardTick = gGameTicks;
				gModelFrameRateReportsReceived[order->side] = true;
				CompleteNetPulseState();
			}
			order->type = eModelQueueOrderEmpty;
		} else if (type == eModelQueueOrderChat) {
			QueueSound(GetSampleID("S_CHATMSG"), eQueuedSoundRequireEmptyQueue, 0, 0);
			ch *text = order->chatText;
			ch *token = strchr(text, '\xAC');
			if (token) {
				strcpy((ch *)&quit, GetTextString(GetTextID(token + 1), true));
				strtok(text, "\xAC");
				strcat(text, (ch *)&quit);
				strcpy(gModelChatMessageBuffer, text);
			} else {
				strcpy(gModelChatMessageBuffer, text);
			}
			s4 colour = -1;
			gModelChatMessageTicks = 1000;
			for (u1 i = 0; i < gTotalPlayers; i++) {
				if (order->senderID == gOrderQueue[i].playerID) colour = gOrderQueue[i].colourId;
			}
			QueueMessage(gModelChatMessageBuffer, colour);
			order->type = eModelQueueOrderEmpty;
		} else if (type != eModelQueueOrderNetworkSpeed) {
			order->type = eModelQueueOrderEmpty;
		}
	}
	if (percentage != -1) {
		gLimitedModelPct = percentage;
		UpdateModelPulseSchedule();
	}
	s4 slowSide = -1;
	for (s4 side = 0; side < gTotalPlayers; side++) {
		if (side != gSideId && gOrderQueue[side].playerActive && gOrderQueue[side].quitPending != true) {
			if (oldest == -1) {
				oldest = gOrderQueue[side].confirmedTiming;
				slowSide = side;
			} else if ((s4)gOrderQueue[side].confirmedTiming < oldest) {
				oldest = gOrderQueue[side].confirmedTiming;
				slowSide = side;
			}
		}
	}
	gModelHasStalled = false;
	if (oldest != -1) {
		if ((u4)gGameTicks > oldest + gGameTicksLatency - 2) {
			gModelHasStalled = true;
			if (gModelLastPulseTiming[slowSide] == oldest) {
				gModelStallType = 1;
			} else {
				gModelStallType = 0;
			}
			if (!gModelStallRatePenalty) {
				gModelStallCheckCount = 0;
				gModelStallRatePenalty = 200;
				UpdateModelPulseSchedule();
			} else {
				gModelStallCheckCount++;
			}
		} else if (gModelStallRatePenalty) {
			gModelStallCheckCount = 0;
			gModelStallRatePenalty = 0;
			gModelReconnectTimerActive = false;
			gModelReconnectElapsedSeconds = 0;
			UpdateModelPulseSchedule();
		}
		if (gModelStallCheckCount <= gModelStallCheckThreshold) return;
		if (!gModelReconnectTimerActive) {
			gModelReconnectSide = slowSide;
			gModelReconnectTimerActive = true;
			gModelReconnectElapsedSeconds = 0;
			gModelStallQuitHandled = false;
			gModelUnknown006B9824 = 0;
			return;
		}
		if (gModelReconnectSide != slowSide) {
			gModelStallCheckCount = 0;
			gModelStallRatePenalty = 0;
			gModelReconnectTimerActive = false;
			gModelReconnectElapsedSeconds = 0;
		}
		if (gModelReconnectElapsedSeconds <= gModelReconnectTimeoutSeconds || gModelStallQuitHandled) return;
		quit.timing = gGameTicks + gGameTicksLatency;
		quit.side = gSideId;
		quit.parameter1A = slowSide;
		quit.type = eModelQueueOrderQuit;
		quit.indexCount = 0;
		gHasLeftGame = 0;
		quit.state = kModelQuitDestroySide;
		quit.senderID = gOrderQueue[slowSide].playerID;
		SubmitModelOrder(&quit);
		gModelStallQuitHandled = true;
		gModelReconnectTimerActive = false;
		gModelReconnectElapsedSeconds = 0;
		QueueMessage(GetTextString(GetTextID("LostOnePlayer"), true), -1);
		if (gGameType == GameTypeInternet && gTournamentGame && gGameEndState == eMainGameEndUnset) {
			gGameEndState = eMainGameEndConnectionLost;
			gGameEndTime = GetTickCount();
		}
	} else {
		gModelStallRatePenalty = 0;
		gModelReconnectTimerActive = false;
		gModelStallCheckCount = 0;
	}
}

// 0x0045CDA0
void ProcessMiscOrderQueue(void)
{
	u4 latency = 0;
	u4 remaining = gMiscOrderCapacity;
	for (TModelOrderData *order = gMiscQueue; remaining-- != 0; order++) {
		if (order->type == eModelQueueOrderQuit) {
			if (order->timing == gGameTicks && order->orderID == gOrderQueue[order->side].nextOrderIDToProcess) {
				order->type = eModelQueueOrderEmpty;
				if (gOrderQueue[order->side].playerActive) {
					if (gIsNetworkGame) RemoveNetworkMember(order->senderID);
					gOrderQueue[order->parameter1A].playerActive = false;
					gOrderQueue[order->side].nextOrderIDToProcess++;
					gOrderQueue[order->parameter1A].quitPending = false;
					if (order->state != kModelQuitKeepSide) {
						if (order->state != kModelQuitAITakeover) {
							TSide *owner = GetSide(order->parameter1A);
							if (owner) owner->BlowupAllSurrender();
						} else {
							TSide *owner = GetSide(order->parameter1A);
							if (owner) owner->LetAITakeOver();
						}
					}
					if (gGameType == GameTypeInternet && gGameEndState == eMainGameEndUnset) {
						gGameEndState = eMainGameEndOpponentSurrender;
						gGameEndTime = GetTickCount();
					}
					if (order->senderID == gLastDirectPlayPlayerID) {
						bf first = true;
						gLastDirectPlayPlayerID = 0;
						for (u4 i = 0; i < gSideId; i++) {
							if (gOrderQueue[i].playerActive) first = false;
						}
						if (first) {
							gWigNet->SetMode(true, gTotalPlayers, false, true);
							for (u4 side = 0; side < kMaxSides; side++) gOrderQueue[side].reportedRoundTripMs = gGameTicksLatency;
							gModelForceFrameRateCheck = false;
						}
					}
				}
			}
		} else if (order->type == eModelQueueOrderNetworkSpeed) {
			bf active = true;
			if (!gLastDirectPlayPlayerID && !gWigNet->fHostSession) {
				for (u4 i = 0; i < gTotalPlayers; i++) {
					if (gOrderQueue[i].playerID == order->senderID && gOrderQueue[i].playerActive) {
						gOrderQueue[i].lastHeardTick = gGameTicks;
						gLastDirectPlayPlayerID = order->senderID;
					}
				}
			}
			if (!gOrderQueue[order->side].playerActive) active = false;
			if (!active) {
				order->type = eModelQueueOrderEmpty;
			} else if (order->timing == gGameTicks && gOrderQueue[order->side].nextOrderIDToProcess == order->orderID) {
				gOrderQueue[order->side].lastProcessedOrderID = order->orderID;
				gOrderQueue[order->side].nextOrderIDToProcess++;
				if (order->parameter1C) {
					gLimitedModelRate = order->parameter1C;
					UpdateModelPulseSchedule();
				}
				gModelResendDelayMs = order->parameter1A;
				if (order->state && order->state > latency) {
					latency = order->state;
					gModelLastLatencyChangeTiming = order->timing;
					if (latency > gGameTicksLatency)
						gModelNetTiming = order->timing + latency;
					else
						gModelNetTiming = order->timing + gGameTicksLatency;
				}
				order->type = eModelQueueOrderEmpty;
			} else if (order->timing < gGameTicks) {
				order->type = eModelQueueOrderEmpty;
				if (!gOrderQueue[order->side].quitPending) {
					gOrderQueue[order->side].lastProcessedOrderID = order->orderID;
					gOrderQueue[order->side].nextOrderIDToProcess++;
					gModelLatencyOutOfSync = true;
					if (order->timing >= gModelLastLatencyChangeTiming) {
						if (order->state > gGameTicksLatency) {
							latency = order->state;
							gModelLastLatencyChangeTiming = order->timing;
							gModelNetTiming = order->timing + latency;
						}
					}
				}
				order->type = eModelQueueOrderEmpty;
			}
		}
		if (order->type >= kModelFirstGameplayOrder) NetLog("ERROR: Non-system order on misc queue!\n");
	}
	if (latency) {
		s4 difference = latency - gGameTicksLatency;
		gModelLatencyChangePending = false;
		UpdateOrderQueueTiming(difference);
		gModelLastLatencyAdjustment = difference;
		gGameTicksLatency = latency;
	}
}

// 0x0045D120
void ProcessOrderQueue(s4 side)
{
	TModelOrderQueueNode *node;
	TModelOrderData *order;
	TModelOrderQueueNode *previous;
	bf done = false;
	bf ai = false;
	if (gAIArray[side].fIsAI) ai = true;
	while (!done) {
		node = gOrderQueue[side].orders;
		previous = 0;
		for (;;) {
			if (!node) return;
			order = &node->order;
			if (ai || node->order.orderID == gOrderQueue[side].nextOrderIDToProcess) break;
			previous = node;
			node = node->next;
		}
		if (order->timing != gGameTicks) break;
		if (!ai) gOrderQueue[side].nextOrderIDToProcess++;
		ProcessOrder(order);
		if (!ai) {
			gOrderQueue[side].lastProcessedOrderID = order->orderID;
			ProcessMiscOrderQueue();
		}
		if (!previous) {
			previous = node->next;
			delete node;
			gOrderQueue[side].orders = previous;
		} else {
			previous->next = node->next;
			delete node;
		}
	}
	if (node->order.timing < gGameTicks && gIsNetworkGame) {
		ch buffer[200];
		sprintf(buffer, "ProcessOrderQueue()\n Model Out Of Sync %d %d", node->order.timing, gGameTicks);
		ModelNetworkError(buffer);
	}
}

// 0x0045D230
void DoOrders(void)
{
	UpdateOrderQueueTiming(0);
	ProcessMiscOrderQueue();
	if (gIsNetworkGame) {
		for (s4 side = 0; side < gTotalPlayers + gNetAIPlayers; side++) {
			if (gOrderQueue[side].playerActive || gAIArray[side].fIsAI) ProcessOrderQueue(side);
		}
	} else {
		ProcessOrderQueue(0);
	}
}

// 0x0045B830
void ReportNetworkError(void)
{
}

// 0x0045D2C0
void ModelNetworkError(const ch *text)
{
	if (gModelInSend) return;
	if (!gModelNetworkErrorSeen) {
		ReportNetworkError();
		gModelNetworkErrorSeen = true;
	}
	strcpy(gWigNetError, text);
	if (!gUIMgr->FindMenu("WIGNET_ERROR")) {
		gUIMgr->QueueMenu(eUICommandJumpToMenu, "WIGNET_ERROR", 0);
		gUIMgr->DoPendingMenu();
		gUIMgr->SetReplacementMode(eUIReplacementActive);
	}
}

/// #BUG Returns the last eligible quotient, not the maximum; with no eligible record the result is uninitialized.
// 0x0045D350
u4 GetNetPulseDelay(void)
{
	u4 result;
	u4 maximum = 0;
	for (u4 i = 0; i < kMaxSides; i++) {
		if (gOrderQueue[i].playerActive && gModelPulseRecords[i].sampleCount) {
			result = gModelPulseRecords[i].totalRoundTripMs / gModelPulseRecords[i].sampleCount;
			if (result > maximum) maximum = result;
		}
	}
	return result;
}

// 0x0045D390
void SendFrameRateReport(s4 frameRate)
{
	if (!gWigNet->fHostSession) {
		TModelRateReportPacket packet;
		packet.frameRate = frameRate;
		packet.roundTripMs = GetNetPulseDelay();
		packet.side = gSideId;
		packet.packetType = eModelPacketRateReport;
		SendNetPacket(gLastDirectPlayPlayerID, &packet, sizeof(packet), true);
	} else {
		gOrderQueue[gSideId].reportedFrameRate = frameRate;
		gOrderQueue[gSideId].reportedRoundTripMs = GetNetPulseDelay();
		gModelFrameRateReportsReceived[gSideId] = true;
		CompleteNetPulseState();
	}
	for (u4 i = 0; i < kMaxSides; i++) {
		gModelPulseRecords[i].sampleCount = 0;
		gModelPulseRecords[i].totalRoundTripMs = 0;
	}
}
