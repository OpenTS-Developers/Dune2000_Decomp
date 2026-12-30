/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_NETWORK_H
#define DUNE_NETWORK_H

#include "always.h"

#define kOrderChatBytes 128
#define kModelPulseScheduleLength 100
#define kModelSyncRecordCount 150
#define kMaxOrderIndices 64

#if DUNE_PATCH <= 102
struct TModelRateReportPacket
{
	u4 sequence;
	u2 packetType;
	u4 frameRate;
};
LAYOUT_CHECK(ModelRateReportCheck, sizeof(TModelRateReportPacket) == 12 && offsetof(TModelRateReportPacket, frameRate) == 8);
#endif

struct TModelOrderData
{
	u4 sequence;
	u2 packetType;

	u4 timing;
	u4 orderID;
	u4 senderID;
	u4 state;
#if DUNE_PATCH > 102
	u2 indexCount;
	u2 parameter1A;
	u2 parameter1C;
	u2 parameter1E;
	u2 targetIndex;
#else
	u2 parameter1A;
	u2 parameter1C;
	u2 parameter1E;
	u2 targetIndex;
	u2 indexCount;
#endif
	u1 targetSide;
	u1 type;
	u1 side;

	union {
		s2 indices[kMaxOrderIndices];
		ch chatText[kOrderChatBytes];
	};

};
LAYOUT_CHECK(ModelOrderDataSizeCheck, sizeof(TModelOrderData) == 0xA8);
LAYOUT_CHECK(ModelOrderParameter04Check, offsetof(TModelOrderData, packetType) == 4 && sizeof(((TModelOrderData *)0)->packetType) == 2);
LAYOUT_CHECK(ModelOrderTimingCheck, offsetof(TModelOrderData, timing) == 8);
LAYOUT_CHECK(ModelOrderStateCheck, offsetof(TModelOrderData, state) == 0x14);
LAYOUT_CHECK(ModelOrderSenderCheck, offsetof(TModelOrderData, senderID) == 0x10 && sizeof(((TModelOrderData *)0)->senderID) == 4);
#if DUNE_PATCH > 102
LAYOUT_CHECK(ModelOrderParameter1ACheck, offsetof(TModelOrderData, parameter1A) == 0x1A && sizeof(((TModelOrderData *)0)->parameter1A) == 2);
LAYOUT_CHECK(ModelOrderCountCheck, offsetof(TModelOrderData, indexCount) == 0x18);
LAYOUT_CHECK(ModelOrderParametersCheck, offsetof(TModelOrderData, parameter1C) == 0x1C && offsetof(TModelOrderData, parameter1E) == 0x1E);
#else
LAYOUT_CHECK(ModelOrderParameter1ACheck, offsetof(TModelOrderData, parameter1A) == 0x18);
LAYOUT_CHECK(ModelOrderParametersCheck, offsetof(TModelOrderData, parameter1C) == 0x1A && offsetof(TModelOrderData, parameter1E) == 0x1C);
LAYOUT_CHECK(ModelOrderCountCheck, offsetof(TModelOrderData, indexCount) == 0x20);
#endif
LAYOUT_CHECK(ModelOrderTypeCheck, offsetof(TModelOrderData, type) == 0x23);
LAYOUT_CHECK(ModelOrderSideCheck, offsetof(TModelOrderData, side) == 0x24);
#if DUNE_PATCH <= 102
LAYOUT_CHECK(ModelOrderTargetCheck, offsetof(TModelOrderData, targetIndex) == 0x1E && offsetof(TModelOrderData, targetSide) == 0x22);
#else
LAYOUT_CHECK(ModelOrderTargetCheck, offsetof(TModelOrderData, targetIndex) == 0x20 && offsetof(TModelOrderData, targetSide) == 0x22);
#endif
LAYOUT_CHECK(ModelOrderIndicesCheck, offsetof(TModelOrderData, indices) == 0x26 && sizeof(((TModelOrderData *)0)->indices) == 0x80);
LAYOUT_CHECK(ModelOrderIdCheck, offsetof(TModelOrderData, orderID) == 0x0C);
LAYOUT_CHECK(ModelOrderWidthsCheck, sizeof(((TModelOrderData *)0)->timing) == 4 && sizeof(((TModelOrderData *)0)->orderID) == 4 &&
	sizeof(((TModelOrderData *)0)->state) == 4 && sizeof(((TModelOrderData *)0)->indexCount) == 2 &&
	sizeof(((TModelOrderData *)0)->parameter1C) == 2 && sizeof(((TModelOrderData *)0)->parameter1E) == 2 &&
	sizeof(((TModelOrderData *)0)->targetIndex) == 2 && sizeof(((TModelOrderData *)0)->targetSide) == 1 &&
	sizeof(((TModelOrderData *)0)->type) == 1 && sizeof(((TModelOrderData *)0)->side) == 1);
LAYOUT_CHECK(ModelOrderSequenceCheck, offsetof(TModelOrderData, sequence) == 0 && sizeof(((TModelOrderData *)0)->sequence) == 4);
LAYOUT_CHECK(ModelChatTextCheck, offsetof(TModelOrderData, chatText) == 0x26 && sizeof(((TModelOrderData *)0)->chatText) == 0x80);

enum eModelQueueOrderType
{
	eModelQueueOrderEmpty = 0,
	eModelQueueOrderPlayerReady = 7,
	eModelQueueOrderIgnoredReceive8 = 8,
	eModelQueueOrderQuit = 9,
	eModelQueueOrderQuitReply = 10,
	eModelQueueOrderPercentage = 11,
	eModelQueueOrderPulseReply = 13,
	eModelQueueOrderNetworkSpeed = 17,
	eModelQueueOrderChat = 18,
	eModelQueueOrderSync = 12,
	eModelQueueOrderRateReport = 14,
	eModelQueueOrderUnknown15 = 15,
	eModelQueueOrderLaterTiming = 16,
};

#define kModelFirstGameplayOrder 19
#define kModelFirstRetainedMiscOrder 9
/// What a quit order does to the side of the player who left.
#define kModelQuitAITakeover 0
#define kModelQuitDestroySide 1
#define kModelQuitKeepSide 255
#define kModelSyncOrderIDMask 0x1FFFFFFF
#define kModelSyncSideShift 29
#define kModelSyncSideMask 7
#define kModelSyncTimingMask 0x7FFFFFFF
#define SYNCTIMINGFLAGS_HASSTATE 0x80000000

struct TModelOrderQueueNode
{
	TModelOrderData order;
	TModelOrderQueueNode *next;
};
LAYOUT_CHECK(ModelOrderNodeSizeCheck, sizeof(TModelOrderQueueNode) == 0xAC && offsetof(TModelOrderQueueNode, next) == 0xA8);
LAYOUT_CHECK(ModelOrderNodePrefixCheck, offsetof(TModelOrderQueueNode, order) == 0 && sizeof(((TModelOrderQueueNode *)0)->next) == 4);

struct TModelReceivedMessage
{
	u4 senderID;
	TModelOrderData *packet;
};
LAYOUT_CHECK(ModelReceivedMessageOffsetsCheck, offsetof(TModelReceivedMessage, senderID) == 0 &&
	offsetof(TModelReceivedMessage, packet) == 4 && sizeof(((TModelReceivedMessage *)0)->senderID) == 4);
LAYOUT_CHECK(ModelReceivedMessageSizeCheck, sizeof(TModelReceivedMessage) == 8);

enum eModelGameplayOrderType
{
	eModelGameplayOrderMove = 0x13,
	eModelGameplayOrderAttackUnit = 0x14,
	eModelGameplayOrderAttackBuilding = 0x15,
	eModelGameplayOrderAttackTile = 0x16,
	eModelGameplayOrderDock = 0x17,
	eModelGameplayOrderGuard = 0x18,
	eModelGameplayOrderScatter = 0x19,
	eModelGameplayOrderRetreat = 0x1A,
	esUnitAlly = 0x1B,
	eModelGameplayOrderStopUnit = 0x1C,
	eModelGameplayOrderStopBuilding = 0x1D,
	eModelGameplayOrderBuildingAttackUnit = 0x1E,
	eModelGameplayOrderBuildingAttackBuilding = 0x1F,
	eModelGameplayOrderPrimary = 0x20,
	eModelGameplayOrderUnitRepair = 0x21,
	eModelGameplayOrderBuildingRepair = 0x22,
	eModelGameplayOrderBuildingSell = 0x23,
	eModelGameplayOrderBuildingPick = 0x24,
	eModelGameplayOrderBuildingCancel = 0x25,
	eModelGameplayOrderBuildingPlace = 0x26,
	eModelGameplayOrderUnitPick = 0x27,
	eModelGameplayOrderUnitCancel = 0x28,
	eModelGameplayOrderStarportPick = 0x29,
	eModelGameplayOrderStarportUnpick = 0x2A,
	eModelGameplayOrderStarportPurchase = 0x2B,
	eModelGameplayOrderStarportCancel = 0x2C,
	eModelGameplayOrderUpgradePick = 0x2D,
	eModelGameplayOrderUpgradeCancel = 0x2E,
	eModelGameplayOrderDeploy = 0x2F,
	eModelGameplayOrderSuper = 0x30,
	eModelGameplayOrderSurrender = 0x31,
	eModelGameplayOrderTakeover = 0x32,
	eModelGameplayOrderDrawOffer = 0x33,
	eModelGameplayOrderDrawAccept = 0x34
};

struct TModelPulseRecord
{ u4 totalRoundTripMs; u4 sampleCount; };
LAYOUT_CHECK(ModelPulseRecordCheck, sizeof(TModelPulseRecord) == 8 && offsetof(TModelPulseRecord, totalRoundTripMs) == 0 &&
	offsetof(TModelPulseRecord, sampleCount) == 4);

struct TModelSyncRecord
{ s4 ticks; u4 checksum; u4 latencyTicks; };
LAYOUT_CHECK(ModelSyncRecordSizeCheck, sizeof(TModelSyncRecord) == 12);
LAYOUT_CHECK(ModelSyncRecordOffsetsCheck, offsetof(TModelSyncRecord, ticks) == 0 && offsetof(TModelSyncRecord, checksum) == 4 &&
	offsetof(TModelSyncRecord, latencyTicks) == 8);

struct TModelMessageNode
{ TModelReceivedMessage *message; TModelMessageNode *next; };
LAYOUT_CHECK(ModelMessageNodeSizeCheck, sizeof(TModelMessageNode) == 8 && offsetof(TModelMessageNode, next) == 4);

struct TModelStoredPacket
{
	TModelOrderData packetStorage;
	s4 size;
	u4 peerID;
	u4 lastSentTimeMs;
	TModelStoredPacket *next;
};
LAYOUT_CHECK(ModelStoredPacketOffsetsCheck, offsetof(TModelStoredPacket, peerID) == 0xAC && offsetof(TModelStoredPacket, next) == 0xB4);
LAYOUT_CHECK(ModelStoredPacketSizeCheck, sizeof(TModelStoredPacket) == 0xB8 && offsetof(TModelStoredPacket, size) == 0xA8 &&
	offsetof(TModelStoredPacket, lastSentTimeMs) == 0xB0);

struct TModelSendMember
{
	u4 peerID;
	u4 sequence;
	TModelSendMember *next;
	bf removed;

};
LAYOUT_CHECK(ModelSendMemberOffsetsCheck, offsetof(TModelSendMember, next) == 8 && offsetof(TModelSendMember, removed) == 12);
LAYOUT_CHECK(ModelSendMemberSizeCheck, sizeof(TModelSendMember) == 16 && offsetof(TModelSendMember, sequence) == 4);

struct TModelPendingSequence
{ u4 sequence; TModelPendingSequence *next; };
LAYOUT_CHECK(ModelPendingSequenceCheck, sizeof(TModelPendingSequence) == 8 && offsetof(TModelPendingSequence, sequence) == 0 &&
	offsetof(TModelPendingSequence, next) == 4);

struct TModelReceiveMember
{
	u4 peerID;
	u4 nextSequence;
	TModelReceiveMember *next;
	TModelPendingSequence *pending;
	bf removed;

};
LAYOUT_CHECK(ModelReceiveMemberSizeCheck, sizeof(TModelReceiveMember) == 20 && offsetof(TModelReceiveMember, pending) == 12 &&
	offsetof(TModelReceiveMember, removed) == 16);
LAYOUT_CHECK(ModelNetworkMemberPrefixCheck, offsetof(TModelSendMember, peerID) == 0 &&
	offsetof(TModelReceiveMember, peerID) == 0 && offsetof(TModelReceiveMember, nextSequence) == 4 &&
	offsetof(TModelReceiveMember, next) == 8 && sizeof(((TModelReceiveMember *)0)->removed) == 1 &&
	sizeof(((TModelSendMember *)0)->removed) == 1);

/// #TODO What does packet 1004 report? Queue type 15 is deduplicated by side and state, then discarded.
enum eModelPacketType {
	eModelPacketOrder = 1000,
	eModelPacketAck = 1001,
	eModelPacketSync = 1002,
	eModelPacketRateReport = 1003,
	eModelPacketUnknown1004 = 1004,
	eModelPacketPulseReply = 1005,
	eModelPacketLaterTiming = 1006,
	eModelPacketNetworkSpeed = 1007
};
LAYOUT_CHECK(ModelOrderDomainCheck, esUnitAlly == 27 && kModelFirstGameplayOrder == 19 && eModelPacketOrder == 1000);

struct TMainOrderState {
	u4 confirmedTiming;
#if DUNE_PATCH <= 102
	u4 reportedFrameRate;
	u4 reportedRoundTripMs;
#else
	s4 reportedFrameRate;
	s4 reportedRoundTripMs;
#endif
	TModelOrderQueueNode *orders;
	u4 playerID;
	u4 unknown0014; // InitOrder sets it to 2000; never read.
	u4 lastContiguousOrderID;
	u4 nextOrderIDToProcess;
	u4 lastProcessedOrderID;
	u4 *pendingOrderIDs;
	u4 pendingOrderSlotCount;
	u4 lastHeardTick;
	u4 quitTiming;
	u1 houseId;
	u1 colourId;
	u1 handicap;
	bf playerActive;
	bf networkParticipant;
	bf pulseReceived;
	bf quitPending;
};
LAYOUT_CHECK(MainPendingOrderIDsLayoutCheck, offsetof(TMainOrderState, pendingOrderIDs) == 0x24 && sizeof(((TMainOrderState *)0)->pendingOrderIDs) == 4 &&
	sizeof(*((TMainOrderState *)0)->pendingOrderIDs) == 4 && offsetof(TMainOrderState, pendingOrderSlotCount) == 0x28 && sizeof(((TMainOrderState *)0)->pendingOrderSlotCount) == 4);
LAYOUT_CHECK(MainOrderStateSizeCheck, sizeof(TMainOrderState) == 0x3C);
LAYOUT_CHECK(MainOrderStateOffsetsCheck, offsetof(TMainOrderState, playerID) == 0x10 && offsetof(TMainOrderState, orders) == 0x0C &&
	offsetof(TMainOrderState, quitTiming) == 0x30 && offsetof(TMainOrderState, houseId) == 0x34 &&
	offsetof(TMainOrderState, colourId) == 0x35 && sizeof(((TMainOrderState *)0)->colourId) == 1 &&
	offsetof(TMainOrderState, handicap) == 0x36 &&
	offsetof(TMainOrderState, playerActive) == 0x37 &&
	offsetof(TMainOrderState, networkParticipant) == 0x38 && offsetof(TMainOrderState, quitPending) == 0x3A);

enum eNetWormDensity {
	eNetWormOff = 0, eNetWormLow = 1, eNetWormMedium = 2, eNetWormHigh = 3
};

enum ePlayerHandicap {
	ePlayerHandicapEasy = 0, ePlayerHandicapNormal = 1, ePlayerHandicapHard = 2
};

extern u4 gMiscOrderCapacity;
extern TModelOrderData *gMiscQueue;
extern s4 gGameTicksLatency;
extern u1 gNetAIPlayers;
extern u2 gMyCurrentFrameRate;
extern u2 gLimitedModelPct;
extern u1 gModelPulseSchedule[kModelPulseScheduleLength];
extern u2 gModelPulseIndex;
extern bf gModelPulseReady;
extern u2 gLimitedModelRate;
extern s4 gModelStallRatePenalty;
extern s4 gModelAIProcessingCount;
extern u4 gModelLastPulseTiming[8];
extern bf gModelFrameRateReportsReceived[8];
extern TModelPulseRecord gModelPulseRecords[8];
extern TModelSyncRecord gModelSyncRecords[kModelSyncRecordCount];
extern s4 gModelSyncLostAtTick;
extern bf gModelWriteLog;
extern struct _iobuf *gModelLogFile;
extern u4 gModelSentBytes;
extern bf gModelInSend;
extern TModelMessageNode *gModelMessageQueue;
extern TModelStoredPacket *gModelStoredPackets;
extern TModelSendMember *gModelSendMembers;
extern TModelReceiveMember *gModelReceiveMembers;
extern u4 gModelReceiveMemberCount;
extern u4 gModelBadOrderCount;
extern bf gModelQuittingStatesReady;
extern bf gModelUseDirectPlayForInternet;
extern u1 gModelQuittingStates[8];
extern s4 gModelConfiguredLatency;
extern s4 gModelSecondFrigValue;
extern float gModelNetworkScale;
extern bf gModelFrameRateUpdateReady;
extern u4 gModelLastSentBytes;
extern u4 gModelTimerAccountingSeconds;
extern bf gModelNightmareFail;
extern bf gModelNetworkErrorSeen;
extern u1 gModelUnknown006B9650[204];
extern u4 gModelLastLatencyChangeTiming;
extern u4 gModelNetTiming;
extern s4 gModelLastLatencyAdjustment;
extern u4 gModelSyncOrderCountdown;
extern bf gModelLatencyOutOfSync;
extern u4 gModelSyncLatency;
extern u2 gModelTicksPerSecond;
extern u2 gModelTicksThisSecond;
extern u2 gModelFramesThisSecond;
extern u4 gModelUnknown006B9870;
extern u4 gModelAccumulatedFrameCount;
extern u4 gModelFrameRateSampleCount;
extern bf gModelTimerAccountingEnabled;
extern u1 gModelUnknown006B9884;
extern bf gModelLatencyChangePending;
extern u4 gModelUnknown006B9898;
extern u4 gModelUnknown006B989C;
extern u4 gModelInitialConnectTimeoutMs;
extern u4 gModelStallCheckThreshold;
extern u4 gModelResendDelayMs;
extern u4 gModelReconnectTimeoutSeconds;
extern u4 gModelMinimumPulseDelayMs;
extern u4 gModelMaximumPulseDelayMs;
extern u4 gModelStallCheckCount;
extern bf gModelReconnectTimerActive;
extern u4 gModelReconnectElapsedSeconds;
extern bf gModelStallQuitHandled;
extern u4 gModelUnknown006B98B0;
extern u4 gModelUnknown006B98F0;
extern u4 gModelResendScanCount;
extern u4 gModelResentPackets;
extern bf gModelForceFrameRateCheck;
extern bf gModelHasStalled;
extern u1 gModelStallType;
extern bf gModelPrintAckAck;
extern s4 gModelOrderCount;
extern s4 gModelReconnectSide;
extern u4 gModelUnknown006B9824;
extern u1 gNetUnitCount;
extern u1 gNetTechLevel;
extern u2 gNetStartingCredits;
extern s2 gNetNetworkType;
extern TMainOrderState gOrderQueue[8];
extern ch gNetPlayerName[];
extern ch gNetSessionName[100];
extern ch gNetMessageString[200];
extern ch gNetRejectPlayerName[100];
extern bf gNetCrates;
extern u1 gNetWorms;
extern u1 gNetPlayerSide;
extern u1 gNetPlayerColour;
extern u1 gNetPlayerHandicap;
extern u1 gSpawnLocationIndex;
extern bf gPlaybackGame;

void ResetQuittingState(void);
bf HandleQuittingState(void);
void UpdateOrderQueueTiming(s4 latencyDifference);
bf ShouldSkipOrder(TModelOrderData *order);
bf CoalesceTimingOrder(TModelOrderData *order);
void DestroyOrderQueue(s4 side);
void ResetNetworkingVars(void);
void InitNetVars(void);
u4 GetRandomSeed(void);
void InitNetSync(void);
void CheckNetSync(s4 ticks, u4 checksum, u4 latencyTicks);
u4 GetNetTicks(void);
void NetLog(const ch *text);
#if DUNE_PATCH <= 102
s4 SendPacketAcknowledgment(u4 recipientID, u4 sequence);
#else
s4 SendPacketAcknowledgment(u4 recipientID, u4 sequence, TModelReceiveMember *unused);
#endif
void AddToNetMessageQueue(TModelReceivedMessage *message);
void RemoveStoredPacketsForPeer(u4 peerID);
void RemoveNetworkMember(u4 peerID);
void AcceptNewMessage(TModelReceivedMessage *message);
bf CheckDPError(u4 peerID);
void StoreNetPacket(void *packetBytes, s4 size, TModelSendMember *member);
void SendNetPacket(u4 recipientID, void *packetBytes, s4 size, bf store);
void RemoveStoredPacket(u4 peerID, u4 sequence);
#if DUNE_PATCH <= 102
void HandleNetMessages(void);
#else
bf HandleNetMessages(void);
#endif
TModelReceivedMessage *RemoveFromNetMessageQueue(void);
void SetMyCurrentFrameRate(s2 rate);
void SetLimitedModelPct(u2 pct);
void UpdateModelPulseSchedule(void);
u1 GetModelPulse(void);
void InitNet(void);
void SetLimitedModelRate(u2 rate);
void StoreOverflowMiscOrder(TModelOrderData *order);
void AddOrderQueueEntry(TModelOrderData *order);
void HandleOrderQueue(TModelOrderData *order);
void BroadcastOrderPacket(TModelOrderData *order);
void SendOrderPacketTo(TModelOrderData *order, u4 recipientID);
void SubmitModelOrder(TModelOrderData *order);
/// #BUG realloc failure is not checked.
void HandleReceivedOrderID(TModelOrderData *order);
/// #TODO What type and purpose did the second argument of the folded two-argument DebugLog have?
void DebugLog(const ch *string, s4 unusedArgument);
void FlushDebugLog();
void PlayRecordedOrders();
/// #TODO What were the declared types of the seed and side arguments before folding?
void StartRecording(u4 seed, u4 side);
void StopRecording();
void StopPlayback();
void FreeRecordedOrders();
void GetNetworkOrders(void);
bf IsSessionHost(void);
void CompleteNetPulseState(void);
void UpdateGameSpeed(void);
void ProcessPulseSignal(void);
void ProcessMiscOrderQueue(void);
void ProcessOrderQueue(s4 side);
void DoOrders(void);
void ModelNetworkError(const ch *text);
u4 GetNetPulseDelay(void);
void SendFrameRateReport(s4 frameRate);

#endif
