/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_WCHAT_H
#define DUNE_WCHAT_H

#include "../always.h"
#include "wolapi/wolapi.h"

#define kINetUserNameBytes 50
#define kINetPasswordBytes 50
#define kMaxChannelTypes 20
#define kChannelTypeNameBytes 100
#define kINetPlayerSlots 4
#define kINetAcceptanceSlots 8
#define kINetPlayerNameBytes 20
#define kINetLeaveAnswerTimeoutMs 10000
#define kTournamentPlayers 2

struct TImage;

enum eINetChannelViewLevel {
	eINetChannelViewNone = 0,
	eINetChannelViewLobby = 1,
	eINetChannelViewOfficialChat = 2,
	eINetChannelViewUserChat = 3,
	eINetChannelViewHostGame = 4,
	eINetChannelViewClientGame = 5
};

enum eViewingType {
	eViewingTop = 0,
	eViewingLobbies = 1,
	eViewingOfficialChatChannels = 2,
	eViewingUserChatChannels = 3,
	eViewingGameTypes = 4,
	eViewingDuneGameChannels = 5,
	eViewingOtherGameChannels = 6,
	eViewingChannel = 7
};

union TINetAcceptedStatus { u1 users[kINetAcceptanceSlots]; s4 userGroups[2]; };
LAYOUT_CHECK(INetAcceptedStatusViewCheck, sizeof(TINetAcceptedStatus) == 8 && sizeof(s4) == 4 &&
	offsetof(TINetAcceptedStatus, users) == 0 && offsetof(TINetAcceptedStatus, userGroups) == 0 &&
	sizeof(((TINetAcceptedStatus *)0)->users[0]) == 1 && sizeof(((TINetAcceptedStatus *)0)->userGroups[0]) == 4);

struct TINetPlayerState
{
	ch name[kINetPlayerNameBytes];
	s4 rank;
	u1 colour;
	u1 side;
	u1 handicap;
	u1 accepted;
	u4 ip;
	s4 pingHandle;
	bf pingComplete;
	bf pingResult;
};
LAYOUT_CHECK(INetPlayerStateSizeCheck, sizeof(TINetPlayerState) == 0x28 && offsetof(TINetPlayerState, name) == 0x00 &&
	offsetof(TINetPlayerState, rank) == 0x14 && offsetof(TINetPlayerState, colour) == 0x18 && offsetof(TINetPlayerState, side) == 0x19 &&
	offsetof(TINetPlayerState, handicap) == 0x1A && offsetof(TINetPlayerState, accepted) == 0x1B && offsetof(TINetPlayerState, ip) == 0x1C &&
	offsetof(TINetPlayerState, pingHandle) == 0x20 && offsetof(TINetPlayerState, pingComplete) == 0x24 &&
	offsetof(TINetPlayerState, pingResult) == 0x25);

union TINetServerPingCounter {
	u4 value;
	u1 lowByte;
};
LAYOUT_CHECK(INetServerPingCounterSizeCheck, sizeof(TINetServerPingCounter) == 4 &&
	offsetof(TINetServerPingCounter, value) == 0 && offsetof(TINetServerPingCounter, lowByte) == 0 &&
	sizeof(((TINetServerPingCounter *)0)->value) == 4 && sizeof(((TINetServerPingCounter *)0)->lowByte) == 1);

struct TINetNickRecord {
	bf enabled;
	bf mangled;
	ch nick[kINetUserNameBytes];
	ch password[kINetPasswordBytes];
};
LAYOUT_CHECK(INetNickRecordLayoutCheck, sizeof(TINetNickRecord) == 102 && offsetof(TINetNickRecord, nick) == 2 &&
	offsetof(TINetNickRecord, password) == 52);

extern TImage *gUIChannelTypeIcons[kMaxChannelTypes];
extern bf gInternetSettingsWritable;
extern s4 gGameEndState;
extern TImage *gUIIconWW;
extern TImage *gUIWOLIcon;
extern TImage *gUIIconSQ;
extern TImage *gUIIconOC;
extern TImage *gUIIconUC;
extern TImage *gUIIconUI;
extern TImage *gUIIconLI;
extern TImage *gUIIconPRV;
extern TImage *gUIIconOP;
extern TImage *gUIIconCL;
extern TImage *gUIIconAC;
extern TImage *gUIIconHO;
extern TImage *gUIIconCOP;
extern TImage *gUIIconMOP;
extern TImage *gUIIconTNG;
extern TImage *gUIIconTPG;
extern ch gGamePassword[kINetPasswordBytes];
extern bf gMainInternetTimeoutPending;
extern bf gDontDoReconnect;
extern bf gDontDoDisconnectInMain;
extern bf gMainLostServer;
extern bf gMainInternetResultsReady;
extern TImage *gUILatencyImage;
extern bf gLocalDrawOffered;
extern bf gRemoteDrawOffered;
extern u4 gMainGameStartTime;
extern u4 gGameEndTime;
extern bf gTournamentGame;
extern bf gInsideWOLCallback;
extern s4 gINetChannelViewLevel;
extern u4 gMyChannelUserCount;
extern User **gMyChannelUsers;
extern s4 *gMyChannelRanks;
extern Server gChatServer;
extern ch gLoginName[kINetUserNameBytes];
extern ch gPassword[kINetPasswordBytes];
extern ch gWOLLadderServerHost[100];
extern ch gWOLGameServerHost[100];
extern s4 gWOLLadderServerPort;
extern s4 gWOLGameServerPort;
extern Channel gLastINetChannel;
extern bf gINetOptionsRequest;
extern ch gPageUser[kINetUserNameBytes];
extern bf gUICommandDispatchActive;
extern bf gShowAllGames;
extern bf gINetScreenUpdateEnabled;
extern s4 gViewingType;
extern s4 gViewingTypeBackup;
extern bf gINetScreenRefreshPending;
extern bf gINetKickButtons;
extern bf gAutopingEnabled;
/// #TODO Which code, if any, consumes the flag set on an incoming in-game page?
extern bf gPageMessageActive;
extern s4 gChannelTypeCount;
extern ch gChannelNames[kMaxChannelTypes][kChannelTypeNameBytes];
extern s4 gINetViewRefreshReferenceTick;
extern ch gPageMessage[256];
extern ch gPageSendMessage[250];
extern Channel gINetFindUserChannel;
extern ch gLastMadeChannelName[100];
extern Channel **gLobbyChannels;
extern Channel **gGameChannels;
extern Channel gLastJoinedChannel;
extern s4 gChannelIndexes[kMaxChannelTypes];
extern s4 gLobbyChannelNumber;
extern s4 gSelectedChannelType;
extern TINetAcceptedStatus gINetAcceptedStatus;
extern u1 gINetAcceptedUserCount;
extern bf gDisconnectWOLOnLobbyClose;
extern u4 gLobbyChannelCount;
extern s4 gOfficialChatChannelCount;
extern u4 gUserChatChannelCount;
extern u4 gGameChannelCount;
extern bf gINetSetupForJoin;
extern bf gINetDownloadActive;
extern bf gINetAwaitingResponseSuppressed;
extern bf gINetLobbyRejoinPending;
extern bf gINetLobbyAutoJoinPending;
extern s4 gINetAwaitingResponse;
extern Channel **gChatChannels;
extern bf gINetCOMInitialized;
extern ch gLobbyDisplayName[100];
extern s4 gINetLocalPlayerRank;
extern bf gGotOfficialChatChannels;
extern bf gINetChannelListWaitEnabled;
extern TINetPlayerState gINetPlayerState[kINetPlayerSlots];
extern u1 gINetPlayerPingCounters[kINetPlayerSlots];
extern TINetServerPingCounter gINetServerPingCount;
extern bf gINetTournamentPingActive;
extern s4 gINetServerPingHandle;
extern bf gINetServerPingResult;
extern bf gINetServerPingComplete;
extern IChat *gpChat;
extern bf gINetConnectionError;
extern TINetNickRecord gINetNickRecords[2];
extern u1 gINetNickIndex;
extern bf gPasswordPlaintext;
extern s4 gINetDownloadEndState;
extern ch gINetDownloadFullPath[256];
extern s4 gINetOptionsRequestTick;
extern Channel **gOfficialChatChannels;
extern bf gAllowPageUser;
extern bf gAllowFindUser;
extern bf gMicrophone;
extern bf gShowLatency;
extern bf gLanguageFilter;
extern u4 gINetUpdateCount;
extern Update **gUpdates;
extern s4 gINetUpdateIndex;
extern bf gINetLadderListReceived;
extern bf gINetChannelListReceived;
extern s4 gINetGameID;
extern bf gINetMessageFromMentatBot;
extern bf gINetRequestConnectionWait;
extern bf gINetDisconnectMessageShown;
extern bf gINetChatSessionActive;
extern bf gINetDisconnectComplete;
extern bf gINetGameChannelCreated;
extern bf gPrivateGame;
extern bf gINetListUpdate;
extern ch gINetHostInfo[2000];
extern ch gINetGamePassword[kINetPasswordBytes];
extern s4 gINetMessageThrottleTick;
extern u1 gINetUnknown4F3CC0;
extern u1 gINetUnknown4F3CC8;
extern u4 gINetHostPingReferenceTick;
extern u1 gINetUnknown4F40CC;
extern u1 gINetUnknown4F40D0;
extern ch gHelpURL[200];
extern ch gINetIconURL[200];
extern ch gINetIconName[100];
extern ch gINetChannelURLs[kMaxChannelTypes][200];

LAYOUT_CHECK(WOLChannelLayoutCheck, sizeof(Channel) == 0x10C && offsetof(Channel, name) == 0x34 &&
	offsetof(Channel, flags) == 0x1C && offsetof(Channel, topic) == 0x45 && offsetof(Channel, location) == 0x96 &&
	offsetof(Channel, key) == 0xD7 && offsetof(Channel, exInfo) == 0xE0);

void debugprint(const ch *message);
void SetChatEvent(s4 eventIndex);
void SetupChat(void *instance);
void ShutDownChat(void);
bf ConnectToWestwoodChat(const ch *login, const ch *pass);
void DisconnectFromWestwoodChat(void);
void ProcessWOLAPIMessages(void);
void ShutdownNetUtilSink(s4);
bf SendLadderData(const ch *unusedReportName);
void JoinINetChannel(const ch *name);
void JoinPrivateGame(const ch *name);
void CreateGameChannel(const ch *name);
void CreateChatChannel(const ch *name);
void LeaveINetChannel(bf joinLobby);
void RefreshINetUserList(Channel *channel);
void RefreshINetUserList(const ch *name);
void RequestChatChannels(void);
void RequestGameChannels(void);
void SendINetMsgToAll(const ch *editName, const ch *listName, bf action);
bf UpdateChannelList(Channel *channels);
#if DUNE_PATCH <= 103
void UpdateUserList(User *users, s4 unknown);
#else
void UpdateUserList(User *users);
#endif
void RefreshINetChannelListBox(void);
void UpdateScreenUsers(void);
void ClearChannelAndUserLists(void);
void JumpToChannelScreen(const ch *name);
bf IsCurrentlyShown(const ch *name);
bf IsLastMenu(const ch *name);
void UpdateINetScreen(void);
void AddINetFindUserJoinButton(void);
void RemoveINetFindUserJoinButton(void);
void EnableINetNewChatButton(void);
void EnableINetStartGameButton(void);
void EnableINetBanButton(void);
void EnableINetKickButtons(void);
void EnableINetAcceptGameButton(void);
#if DUNE_PATCH <= 102
void EnableINetLeaveButton(void);
void DisableINetLeaveButton(void);
#endif
void EnableINetSquelchButton(void);
void DisableINetNewChatButton(void);
void DisableINetStartGameButton(void);
void DisableINetBanButton(void);
void DisableINetKickButtons(void);
void DisableINetAcceptGameButton(void);
void DisableINetSquelchButton(void);
void SetINetChannelListHeading(const ch *text);
void SetINetChannelListCountText(const ch *text);
void BackView(void);
void HomeView(void);
void RefreshINetLobbyList(bf showResponse, bf refreshChannel);
/// #TODO What did the unused second argument represent? All known callers pass 1.
void RefreshINetChannelList(s4 channelType, s4 unused);
void UpdateGameOptions(ch *options, User *user);
void SendGameOptions(const ch *options, User *user);
void RequestINetUserKick(void);
void RequestINetGameStart(void);
void RequestINetUserSquelch(void);
void RequestINetFindUser(void);
void RequestINetPageUser(void);
void OnFind(HRESULT result, Channel *channel);
void OnPageSend(HRESULT result);
void OnPaged(HRESULT result, User *user, const ch *text);
bf StartClientINetGame(const ch *name);
void StartHostINetGame(void);
bf IsINetUserSquelched(const ch *name);
void SetAllowFindUser(bf enabled);
void SetAllowPageUser(bf enabled);
void SetMicrophone(bf enabled);
void SetShowLatency(bf enabled);
void ReturnPageMessage(void);
bf IsIngameInternetGame(void);
void ViewHTML(const ch *name);
void LaunchDune2KLadder(void);
void LaunchChatHelp(void);
void LaunchGameBrowse(void);
void DownloadCancel(const ch *argument);
void DownloadAbort(void);
void DownloadFinished(void);
void DownloadStart(void);
void DownloadEnd(void);
void DownloadProgressUpdate(s4 bytesread, s4 totalsize, s4 timetaken, s4 timeleft);
void DeleteINetChannelUsers(void);
void JoinFindGame(void);
void DisplayInternetMessage(const ch *message, bf forceLobby);
void SetINetAwaitingResponse(s4 responseReason);
void CompleteINetAwaitingResponse(s4 responseReason);
void ShowINetAwaitingHost(void);
void CloseINetAwaitingHost(void);
void SetLangFilter(bf enabled);
void SetShowAllGames(bf enabled);
void ClearINetLobbyLists(void);
void ShowErrorMessage(const ch *message);
void BanUser(void);
void RemoveUserFromList(User *user);
void DeleteINetLists(void);
void LeaveINetChannelAndClearLists(void);
void InitINetCOMModule(void *instance);
bf IsINetUserActionView(void);
bf IsDuneLobbyChannel(Channel *channel);
void AddINetChannelUser(User *user);
void UpdateINetSideChecks(void);
ch *GetDuneLobbyDisplayName(ch *name);
s4 GetDuneLobbyNumber(ch *name);
void CreateNewChannel(void);
void StartRegisterProg(void);
bf TournamentGameHandler(void);
void ResetINetGameAcceptance(void);
ch *GenerateINetHostInfo(void);
void UpdateINetUserInfo(s4 rank, s4 wins, s4 losses, s4 points);

#endif
