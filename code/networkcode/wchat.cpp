/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include <windows.h>
#include <atlbase.h>
#include <stdio.h>
#include <stdlib.h>
extern CComModule _Module;
#include <atlcom.h>
/// #DECOMP The order of the headers and the last group affect the match.
#include "connect.h"
#include "../display.h"
#include "../error.h"
#include "../file.h"
#include "../graphlib.h"
#include "../image.h"
#include "../interface.h"
#include "../main.h"
#include "../memory.h"
#include "../mission.h"
#include "../network.h"
#include "packet.h"
#include "../side.h"
#include "../uimanager.h"
#include "../uiobject.h"
#include "../wignet.h"
#include "wchat.h"
#include "../winmain.h"
#include "../world.h"

#include <ctype.h>
#include <math.h>
#include <memory.h>
#include <new>
#include <string.h>
#include <time.h>

enum eINetChatEvent {
	eINetChatEventServerListReady = 0,
	eINetChatEventSessionReady = 1,
	eINetChatEventError = 2,
	eINetChatEventDisconnected = 3
};

enum eINetResponseReason {
	eINetResponseUnspecified = 0,
	eINetResponseListRefresh = 1,
	eINetResponseChatCreation = 2,
	eINetResponseChannelJoin = 3,
	eINetResponseBrowseOrLeave = 4,
	eINetResponseGameCreation = 5,
	eINetResponseGameJoin = 6,
	eINetResponseGameStart = 7
};

enum eINetDownloadEndState {
	eINetDownloadError = -1,
	eINetDownloadPending = 0,
	eINetDownloadEnded = 1
};

#define kINetChatBufferBytes 2000
#define kINetHostPingLeadMs 5000
#define kLadderSendPollCount 150
#define kLadderSendPollMs 100
#define kFirstChannelTypeEntry 3
#define kINetSessionTimeoutMs 60000
#define kINetTournamentPingAttempts 5
#if DUNE_PATCH <= 102
#define kINetHostInfoVersion 1
#elif DUNE_PATCH == 103
#define kINetHostInfoVersion 2
#else
#define kINetHostInfoVersion 3
#endif
#define kINetChatLineBreak 0xAC
#define kWOLLadderReportPacketId 99
#if DUNE_PATCH <= 102
#define kINetClientVersion 0x00010000
#elif DUNE_PATCH == 103
#define kINetClientVersion 0x00010001
#else
#define kINetClientVersion 0x00010006
#endif
#define kINetMinimumLibraryVersion 950
#define kINetGameTypeIconSize 16
#define kINetLoginRequestTimeout 50
#define kINetPingFailed (-1)
#define kDuneLobbyNamesPerGroup 35
#define kINetChatEventCount 4
#define kINetColourNone 9
#define kINetRankUnknown (-1)
#define kDuneLobbyNamePrefix "Lob_14_"
#define kDuneLobbyNamePrefixLength 7
#define kDuneLobbyFullUserCount 51
#define kINetChatChannelMaxUsers 1000
#define kINetServerListTimeoutMs 40000
#define kINetViewRefreshIntervalMs 120000
#define kINetHostInfoIntervalMs 5000
#define kINetMessageThrottleMs 750
#define kINetPingTimeoutMs 1000
#define kINetPingWaitMs 5000
#define kINetProgramStartTimeoutMs 5000

enum eWOLChannelType {
	eWOLChannelChat = 0,
	eWOLChannelLobby = 13,
	eWOLChannelDuneGame = 14
};

enum eINetChannelListRequest {
	eINetChannelListTop = 13,
	eINetChannelListOfficialChat = 1998,
	eINetChannelListDuneLobbies = 9999
};

LAYOUT_CHECK(WOLCommandLayoutCheck, offsetof(CUIObject, fCommands) == 0x1C &&
	sizeof(CUIObject::TCommand) == 0xBC && offsetof(CUIObject, fCommandCount) == 0x774);

LAYOUT_CHECK(INetPlayerStateOffsetsCheck, offsetof(TINetPlayerState, handicap) == 0x1A &&
	sizeof(((TINetPlayerState *)0)->handicap) == 1 && offsetof(TINetPlayerState, ip) == 0x1C && offsetof(TINetPlayerState, pingHandle) == 0x20 &&
	offsetof(TINetPlayerState, pingComplete) == 0x24 && offsetof(TINetPlayerState, pingResult) == 0x25 &&
	offsetof(TINetPlayerState, name) == 0x00 && offsetof(TMainOrderState, networkParticipant) == 0x38);

#include "initguid.h"
#define IID_DEFINED
#include "wolapi/wolapi_i.c"
#include "wolapi/chatdefs.h"
#include "wolapi/downloaddefs.h"
#include "wolapi/wolapi.h"

LAYOUT_CHECK(WOLCallbackRecordLayoutCheck, sizeof(Update) == 0x2D4 && offsetof(Update, required) == 0x08 &&
	offsetof(Update, Server) == 0x10 && offsetof(Update, patchpath) == 0x51 && offsetof(Update, patchfile) == 0x151 &&
	offsetof(Update, login) == 0x172 && offsetof(Update, password) == 0x193 && offsetof(Update, localpath) == 0x1D4 &&
	offsetof(Update, next) == 0x0C && offsetof(User, flags) == 0x00 && offsetof(User, ipaddr) == 0x18 &&
	sizeof(User) == 0x58 && offsetof(User, next) == 0x20 && offsetof(User, name) == 0x24 && offsetof(Ladder, wins) == 0x08 &&
	offsetof(Ladder, losses) == 0x0C && offsetof(Ladder, points) == 0x10 && offsetof(Ladder, rung) == 0x1C &&
	offsetof(Ladder, next) == 0x3C && offsetof(Ladder, login_name) == 0x40);

class CChatEventSink;
class CNetUtilEventSink;
class CDownloadEventSink;

// 0x004F0F20
Server gChatServer;
// 0x004F1018
ch gLoginName[kINetUserNameBytes];
#if DUNE_PATCH > 102
// 0x004F1050
ch gINetGamePassword[kINetPasswordBytes];
#endif
// 0x004F1088 Filled with 0xFF in ConnectToWestwoodChat; never read.
u1 gINetUnknown4F1088[32];
// 0x004F10A8
TINetNickRecord gINetNickRecords[2];
// 0x004F1178
ch gINetIconURL[200];
// 0x004F1240
ch gPageMessage[256];
// 0x004F1340
ch gINetDownloadFullPath[256];
// 0x004F1440
ch gPassword[kINetPasswordBytes];
// 0x004F1478
ch gHelpURL[200];
// 0x004F1540
s4 gChannelIndexes[kMaxChannelTypes];
// 0x004F1590
ch gChannelNames[kMaxChannelTypes][kChannelTypeNameBytes];
// 0x004F1D60
ch gPageUser[kINetUserNameBytes];
// 0x004F1D98
ch gLobbyDisplayName[100];
// 0x004F1E00
TImage *gUIChannelTypeIcons[kMaxChannelTypes];
// 0x004F1E50
ch gPageSendMessage[250];
extern HANDLE gEventHandles[kINetChatEventCount];
extern DWORD g_dwChatAdvise;
extern DWORD g_dwNetUtilAdvise;
extern DWORD g_dwDownloadAdvise;
extern struct INetUtil * gpNetUtil;
extern struct IDownload * gpDownload;

// 0x004DB9C0
bf gINetRequestConnectionWait = true;
// 0x004DB9C4
bf gINetChannelListWaitEnabled = true;
// 0x004DB9C8
bf gInternetSettingsWritable = true;
// 0x004DB9CC
bf gDisconnectWOLOnLobbyClose = true;
// 0x004DB9D0
s4 gINetLocalPlayerRank = kINetRankUnknown;
// 0x004DB9D4
bf gAllowFindUser = true;
// 0x004DB9D8
bf gAllowPageUser = true;
// 0x004DB9DC
bf gINetLobbyAutoJoinPending = true;
// 0x004DB9E0
s4 gGameEndState = eMainGameEndUnset;
// 0x004DB9E4
TINetServerPingCounter gINetServerPingCount = { kINetTournamentPingAttempts };
// 0x004DB9E8
u1 gINetNickIndex = 1;
// 0x004DB9EC
bf gPasswordPlaintext = true;

bf SetupNetUtilSink(void);

static inline void EmptyList(CListBox *list)
{
	list->Clear();
	list->HandleEntrySelection(0, false);
}

static inline void ClearList(CListBox *list)
{
	if (list != NULL) {
		EmptyList(list);
	}
}

static inline void ResetINetPlayers(void)
{
	for (u1 i = 0; i < kINetPlayerSlots; i++) {
		gINetPlayerState[i].name[0] = 0;
		gINetPlayerState[i].colour = kINetColourNone;
		gINetPlayerState[i].side = eSideHouseAtreides;
		gINetPlayerState[i].handicap = ePlayerHandicapNormal;
		gINetPlayerState[i].rank = kINetRankUnknown;
		gINetPlayerState[i].ip = 0;
	}
}

static inline void InitChannel(Channel *channel, s4 type, u4 flags)
{
	channel->type = type;
	channel->topic[0] = 0;
	channel->location[0] = 0;
	channel->minUsers = 0;
	channel->maxUsers = 0;
	channel->official = 0;
	channel->reserved = 0;
	channel->hidden = 0;
	channel->exInfo[0] = 0;
	channel->tournament = 0;
	channel->flags = flags;
	channel->currentUsers = 0;
	channel->ingame = 0;
	channel->ipaddr = 0;
	channel->latency = 0;
	channel->next = NULL;
}

static inline void InitUsedColours(bf *used)
{
	memset(used, 0, kPlayerColourCount);
	used[kReservedPlayerColour1] = true;
	used[kReservedPlayerColour2] = true;
}

static inline void ReportConnectionError(const ch *menu)
{
	gINetConnectionError = true;
	gUIMgr->QueueMenu(eUICommandJumpToMenu, menu, NULL);
	gUIMgr->DoPendingMenu();
	SetChatEvent(eINetChatEventError);
}

static inline void AddGameChannels(CListBox *list)
{
	for (u4 i = 0; i < gGameChannelCount; i++) {
		if (gGameChannels[i]->tournament) list->AddEntry((const ch *)gGameChannels[i]->name, GetColourID("White"), 0);
		else list->AddEntry((const ch *)gGameChannels[i]->name, 0, 0);
	}
}

static inline void GetLowerText(CEditBox *edit, ch *text)
{
	text[0] = 0;
	strcpy(text, edit->GetfText());
	for (u1 i = 0; i < strlen(text); i++) text[i] = tolower(text[i]);
}

static inline void ShowINetText(const ch *id, ch *message)
{
	sprintf(message, GetTextString(GetTextID(id), true));
	DisplayInternetMessage(message, false);
}

static inline void SetUserColour(CListBox *list, User *user, u1 colour)
{
	for (u2 i = 0; i < list->GetfEntryCount(); i++) {
		ch name[kINetPlayerNameBytes];
		strcpy(name, (const ch *)user->name);
		if (!strnicmp(list->GetEntryString(i), name, strlen(name))) {
			ch number[4];
			sprintf(number, " %d", colour);
			list->ModifyEntryColour(i, GetColourID(GetPlayerColour(number)));
			gINetPlayerState[i].colour = colour;
		}
	}
}

static inline void LeaveINetGame(void)
{
	LeaveINetChannel(true);
	gUIMgr->QueueMenu(eUICommandBackToAndJumpTo, "INETLOBBY", "AWAITING_RESPONSE");
}

static inline void ShowChannelCount(s4 count)
{
	ch buffer[12];
	sprintf(buffer, "%d", count);
	SetINetChannelListCountText(buffer);
}

static inline void DisableHostButtons(void)
{
	DisableINetBanButton();
	DisableINetKickButtons();
}

#if DUNE_PATCH > 102
// 0x00408930
void debugprint(const ch *message)
{
	OutputDebugString(message);
	OutputDebugString("\n");
}
#endif

// ADDRESS_UNRESOLVED
void debugprintf(const ch *format, ...)
{
	ch message[1024];
	va_list arguments;

	va_start(arguments, format);
	vsprintf(message, format, arguments);
	va_end(arguments);
	OutputDebugString(message);
}

// 0x004F1F50
CComModule _Module;

class CChatEventSink :
	public CComObjectRoot,
	public IChatEvent
{
public:
	// ADDRESS_UNRESOLVED
	CChatEventSink() {}

BEGIN_COM_MAP(CChatEventSink)
	COM_INTERFACE_ENTRY(IChatEvent)
END_COM_MAP()

	STDMETHOD(OnServerBannedYou)(HRESULT r,time_t timeTill);
	STDMETHOD(OnChannelBan)(HRESULT /*r*/,LPCSTR name, s4 banned);
	STDMETHOD(OnUserFlags)(HRESULT /*r*/, LPCSTR name, u4 flags, u4 mask);
	STDMETHOD(OnPaged)(HRESULT r, struct User * user,LPCSTR text);
	STDMETHOD(OnPageSend)(HRESULT r);
	STDMETHOD(OnFind)(HRESULT r, Channel *chan);
	STDMETHOD(OnServerList)(HRESULT hres, Server* servers);
	STDMETHOD(OnUpdateList)(HRESULT r, Update * updates);
	STDMETHOD(OnLogout)(HRESULT r, User * user);
	STDMETHOD(OnServerError)(HRESULT /*r*/, LPCSTR msg);
	STDMETHOD(OnConnection)(HRESULT r, const ch * motd);
	STDMETHOD(OnMessageOfTheDay)(HRESULT r,const ch *motd);
	STDMETHOD(OnChannelCreate)(HRESULT r, struct Channel * channel);
	STDMETHOD(OnChannelJoin)(HRESULT r, Channel *channel, User *user);
	STDMETHOD(OnChannelLeave)(HRESULT r, struct Channel *channel, struct User *user);
	STDMETHOD(OnUserList)(HRESULT r, struct Channel * channel, struct User * pUser);
	STDMETHOD(OnGameStart)(HRESULT /*r*/, struct Channel * channel, struct User * users, s4 gameid );
	STDMETHOD(OnPublicGameOptions)(HRESULT r, struct Channel * /*channel*/, struct User *user, const ch *options);
	STDMETHOD(OnPrivateGameOptions)(HRESULT r, struct User *user, const ch *options);
	STDMETHOD(OnPublicMessage)(HRESULT r, struct Channel * /*channel*/,struct User * user, const ch * text);
	STDMETHOD(OnPrivateMessage)(HRESULT r, struct User * user,const ch * text);
	STDMETHOD(OnSystemMessage)(HRESULT r, const ch * text);
	STDMETHOD(OnNetStatus)(HRESULT status);
	STDMETHOD(OnChannelList)(HRESULT r, Channel* channels);
	STDMETHOD(OnPrivateAction)(HRESULT r, struct User * user,const ch * action);
	STDMETHOD(OnPublicAction)(HRESULT r, struct Channel * /*channel*/, struct User * user,const ch * action);
	STDMETHOD(OnChannelTopic)(HRESULT /*r*/, struct Channel * /*channel*/, const ch * /*topic*/);
	STDMETHOD(OnUserIP)(HRESULT r, User * /*user*/);
	STDMETHOD(OnUserKick)(HRESULT r, struct Channel *channel, User *kicked, User *kicker);

};

static inline void SetInsideWOLCallback(bf inside) { gInsideWOLCallback = inside; }

static inline void JoinLobby(Channel *lobby)
{
	gpChat->RequestChannelJoin(lobby);
#if DUNE_PATCH > 102
	debugprint("Joining lobby");
#endif
#if DUNE_PATCH <= 102
	RefreshINetChannelList(eWOLChannelDuneGame, 1);
	gAutopingEnabled = true;
#else
	gAutopingEnabled = true;
	RefreshINetChannelList(eWOLChannelDuneGame, 1);
#endif
}

static inline void ReturnToLobby(void)
{
	JoinLobby(gLobbyChannels[gLobbyChannelNumber]);
	SetINetAwaitingResponse(eINetResponseChannelJoin);
}

// 0x00408970
STDMETHODIMP CChatEventSink::OnServerBannedYou(HRESULT r,time_t timeTill)
{
	ch message[600];
	if (!gDisconnectingWOL) {
		SetInsideWOLCallback(true);
		if (r == S_OK) {
			sprintf(message, "%s %s", GetTextString(GetTextID("ServerBannedYou"), true), ctime(&timeTill));
			DisplayInternetMessage(message, false);
			SetChatEvent(eINetChatEventError);
			gUIMgr->QueueMenu(eUICommandJumpToMenu, "SERVER_BAN", NULL);
		}
		SetInsideWOLCallback(false);
	}
	return S_OK;
}

// 0x00408A20
STDMETHODIMP CChatEventSink::OnChannelBan(HRESULT /*r*/,LPCSTR name, s4 banned)
{
	ch message[600];
	if (gDisconnectingWOL) {
		return S_OK;
	}
	bf localUser = false;
	SetInsideWOLCallback(true);
	if (gINetChannelViewLevel != eINetChannelViewHostGame) {
		if (strcmpi(gLoginName, name) == 0) {
			localUser = true;
		}
	}
	if (banned) {
		if (localUser) {
			sprintf(message, GetTextString(GetTextID("YouBeenBanned"), true));
			DisplayInternetMessage(message, true);
			gLastINetChannel.name[0] = 0;
		}
	} else if (localUser) {
		ShowINetText("YouBeenUnBanned", message);
	}
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x00408B20
STDMETHODIMP CChatEventSink::OnUserFlags(HRESULT /*r*/, LPCSTR name, u4 flags, u4 mask)
{
	if (gDisconnectingWOL) {
		return S_OK;
	}
	bf found = false;
	for (u4 i = 0; i < gMyChannelUserCount; i++) {
		if (strcmpi(name, (const ch *)gMyChannelUsers[i]->name) == 0) {
			gMyChannelUsers[i]->flags = (mask & gMyChannelUsers[i]->flags) | flags;
			found = true;
		}
	}
	if (found) {
		UpdateScreenUsers();
	}
	return S_OK;
}

// 0x00408BA0
STDMETHODIMP CChatEventSink::OnPaged(HRESULT r, struct User * user,LPCSTR text)
{
	if (gDisconnectingWOL) return S_OK;
	SetInsideWOLCallback(true);
	if (r != S_OK) ShowErrorMessage("");
	::OnPaged(r, user, text);
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x00408BF0
STDMETHODIMP CChatEventSink::OnPageSend(HRESULT r)
{
	if (!gDisconnectingWOL) {
		SetInsideWOLCallback(true);
		::OnPageSend(r);
		SetInsideWOLCallback(false);
	}
	return S_OK;
}

// 0x00408C20
STDMETHODIMP CChatEventSink::OnFind(HRESULT r, Channel *chan)
{
	ch message[100];
	if (gDisconnectingWOL) return S_OK;
	SetInsideWOLCallback(true);
	if (chan) {
		sprintf(message, "User channel found : %s\n", chan->name);
#if DUNE_PATCH <= 102
		OutputDebugString(message);
		if (chan->flags & CHAN_MODE_PRIVATE) {
			sprintf(message, "flag PRIVATE\n");
			OutputDebugString(message);
		}
		if (chan->flags & CHAN_MODE_SECRET) {
			sprintf(message, "flag SECRET\n");
			OutputDebugString(message);
		}
		if (chan->flags & CHAN_MODE_MODERATED) {
			sprintf(message, "flag MODERATED\n");
			OutputDebugString(message);
		}
		if (chan->flags & CHAN_MODE_TOPICLIMIT) {
			sprintf(message, "flag TOPICLIMIT\n");
			OutputDebugString(message);
		}
		if (chan->flags & CHAN_MODE_INVITEONLY) {
			sprintf(message, "flag INVITEONLY\n");
			OutputDebugString(message);
		}
		if (chan->flags & CHAN_MODE_NOPRIVMSGS) {
			sprintf(message, "flag NOPRIVMSGS\n");
			OutputDebugString(message);
		}
		if (chan->flags & CHAN_MODE_KEY) {
			sprintf(message, "flag KEY\n");
			OutputDebugString(message);
		}
		if (chan->flags & CHAN_MODE_BAN) {
			sprintf(message, "flag BAN\n");
			OutputDebugString(message);
		}
		if (chan->flags & CHAN_MODE_LIMIT) {
			sprintf(message, "flag LIMIT\n");
			OutputDebugString(message);
		}
	}
	::OnFind(r, chan);
#else
		debugprint(message);
	}
	::OnFind(r, chan);
#endif
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x00408C90
STDMETHODIMP CChatEventSink::OnServerList(HRESULT hres, Server* servers)
{
	ch ladderConnection[600];
	ch gameConnection[600];
	SetInsideWOLCallback(true);
	switch(hres) {
	case CHAT_E_TIMEOUT:
		ShowErrorMessage("OnServerList: CHAT_E_TIMOUT");
		break;
	case CHAT_E_MUSTPATCH:
		ShowErrorMessage("OnServerList: CHAT_E_MUSTPATCH");
		break;
	}
	for (Server *server = servers; server != NULL; server = server->next) {
		if (strcmp((const ch *)server->connlabel, "LAD") == 0) {
			strcpy(ladderConnection, (const ch *)server->conndata);
			u1 separators = 0;
			ch *cursor = ladderConnection;
			while (separators != 2) {
				if (*cursor == ';') {
					separators++;
				}
				if (separators == 2) {
					gWOLLadderServerPort = atoi(cursor + 1);
					*cursor = 0;
				}
				cursor++;
			}
			cursor = ladderConnection;
			while (*cursor != ';') {
				cursor++;
				if (*cursor == ';') strcpy(gWOLLadderServerHost, cursor + 1);
			}
		} else if (strcmp((const ch *)server->connlabel, "GAM") == 0) {
			strcpy(gameConnection, (const ch *)server->conndata);
			u1 separators = 0;
			ch *cursor = gameConnection;
			while (separators != 2) {
				if (*cursor == ';') {
					separators++;
				}
				if (separators == 2) {
					gWOLGameServerPort = atoi(cursor + 1);
					*cursor = 0;
				}
				cursor++;
			}
			cursor = gameConnection;
			while (*cursor != ';') {
				cursor++;
				if (*cursor == ';') strcpy(gWOLGameServerHost, cursor + 1);
			}
		} else if (strcmp((const ch *)server->connlabel, "IRC") == 0) {
			gChatServer = *server;
		}
	}
	/// #BUG Unbounded copies; the ';' scan above can overread.
	strcpy((ch *)gChatServer.login, gLoginName);
	strcpy((ch *)gChatServer.password, gPassword);
	if (hres != S_OK) {
		SetChatEvent(eINetChatEventError);
	} else {
		SetChatEvent(eINetChatEventServerListReady);
	}
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x00408F50
STDMETHODIMP CChatEventSink::OnUpdateList(HRESULT r, Update * updates)
{
	if (!gDisconnectingWOL) {
		s4 count = 0;
		SetInsideWOLCallback(true);
		if (updates && r == S_OK) {
			bf required;
			for (Update *update = updates; update; update = update->next) count++;
			if (updates->required == 1) required = true;
			else required = false;
			for (u4 i = 0; i < gINetUpdateCount; i++) delete gUpdates[i];
			if (gUpdates) MemoryFree(gUpdates);
			gUpdates = NULL;
			gINetUpdateIndex = 0;
			gINetUpdateCount = 0;
			gINetDownloadActive = true;
			if (count > 0) {
				gUpdates = (Update **)MemoryAlloc(count * sizeof(Update *), "OnUpdateList() : gUpdates");
				while (updates) {
					gUpdates[gINetUpdateCount] = new Update;
					*gUpdates[gINetUpdateCount] = *updates;
					gINetUpdateCount++;
					updates = updates->next;
				}
			}
			if (count > 0 && !gUIMgr->FindMenu("UPGRADE_NEEDED") && !gUIMgr->FindMenu("UPGRADE_AVAILABLE")) {
				if (required) gUIMgr->QueueMenu(eUICommandJumpToMenu, "UPGRADE_NEEDED", NULL);
				else gUIMgr->QueueMenu(eUICommandJumpToMenu, "UPGRADE_AVAILABLE", NULL);
				gUIMgr->DoPendingMenu();
			}
			SetInsideWOLCallback(false);
			return S_OK;
		}
		SetInsideWOLCallback(false);
	}
	return S_OK;
}

// 0x004090C0
STDMETHODIMP CChatEventSink::OnLogout(HRESULT r, User * user)
{
	SetInsideWOLCallback(true);
	if (user->flags & CHAT_USER_MYSELF) {
		SetChatEvent(eINetChatEventDisconnected);
	} else if (gViewingType == eViewingChannel) {
		RemoveUserFromList(user);
	}
	if (user->flags & CHAT_USER_CHANNELOWNER) {
		ClearINetLobbyLists();
		if (gUIMgr->FindMenu("CLIENTINETGAME") || gUIMgr->FindMenu("HOSTINETGAME")) {
			gUIMgr->QueueMenu(eUICommandBackTo, "INETLOBBY", NULL);
		}
	}
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x00409150
STDMETHODIMP CChatEventSink::OnConnection(HRESULT r, const ch * motd)
{
	ch *copy;
	CListBox *list;
	ch *token;
	u4 i;
	ch output[kINetChatBufferBytes];
	ch lines[3000];
	SetInsideWOLCallback(true);
	switch (r) {
	case CHAT_E_BADPASS:
		ReportConnectionError("BADPASSWORD");
		break;
	case CHAT_E_NICKINUSE:
		ReportConnectionError("PASSWORDINUSE");
		break;
	case CHAT_E_TIMEOUT:
		ReportConnectionError("TIMEOUT");
		break;
	case CHAT_E_BANNED:
		ReportConnectionError("SERVER_BAN");
		break;
	case S_OK:
		gUIMgr->QueueMenu(eUICommandBackTo, "INETLOBBY", NULL);
		gUIMgr->DoPendingMenu();
		SetINetAwaitingResponse(eINetResponseListRefresh);
		copy = strdup(motd);
		/// #BUG A long message of the day can overrun lines here or the smaller lobby output buffer below.
		strcpy(lines, copy);
		free(copy);
		token = strtok(lines, "\r\n");
		while (token) {
			token = strtok(NULL, "\r\n");
		}
		SetChatEvent(eINetChatEventSessionReady);
		if (gUIMgr->FindMenu("INETLOBBY")) {
			list = gUIMgr->FindListBox("responseList", gUIMgr->FindMenu("INETLOBBY"));
			if (list) {
				strcpy(output, motd);
				for (i = 0; i < strlen(output); i++) {
					if (output[i] == '\r') output[i] = ' ';
					else if (output[i] == '\n') output[i] = kINetChatLineBreak;
				}
				list->SetEntry(output, 0, 0);
				list->SetFirstVisible(list->GetfEntryCount());
			}
		}
		break;
	}
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x00409480
STDMETHODIMP CChatEventSink::OnMessageOfTheDay(HRESULT r,const ch *motd)
{
	ch output[kINetChatBufferBytes];
	if (gDisconnectingWOL) return S_OK;
	SetInsideWOLCallback(true);
	ch *copy = strdup(motd);
	while (strtok(copy, "\r\n")) {
		copy = NULL;
	}
	/// #BUG Each message leaks the duplicate. Copying 2000 characters or more into the lobby output also overruns it.
	SetChatEvent(eINetChatEventSessionReady);
	if (gUIMgr->FindMenu("INETLOBBY")) {
		CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
		CListBox *list = gUIMgr->FindListBox("responseList", menu);
		if (list) {
			strcpy(output, motd);
			for (u4 i = 0; i < strlen(output); i++) {
				if (output[i] == '\r') output[i] = ' ';
				else if (output[i] == '\n') output[i] = kINetChatLineBreak;
			}
			list->SetEntry(output, 0, 0);
			list->SetFirstVisible(list->GetfEntryCount());
		}
	}
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x004096B0
STDMETHODIMP CChatEventSink::OnChannelCreate(HRESULT r, struct Channel * channel)
{
#if DUNE_PATCH > 102
	ch message[200];
#endif
	if (gDisconnectingWOL) return S_OK;
#if DUNE_PATCH > 102
	gINetGameChannelCreated = false;
	if (channel) sprintf(message, "Created channel %s", channel->name);
	else sprintf(message, "Created channel NULL");
	debugprint(message);
#endif
	SetInsideWOLCallback(true);
	s4 responseReason = eINetResponseChatCreation;
	if (!channel) {
		SetInsideWOLCallback(false);
		return S_OK;
	}
	if (r == S_OK) {
		if (channel->type == eWOLChannelDuneGame) {
#if DUNE_PATCH > 102
			if (gINetChannelViewLevel == eINetChannelViewHostGame || gUIMgr->FindMenu("HOSTINETGAME")) {
				debugprint("Error, already in a game channel");
				/// #BUG Returns without SetInsideWOLCallback(0).
				return S_OK;
			}
#endif
			responseReason = eINetResponseGameCreation;
			gpChat->StopAutoping();
			gINetChannelViewLevel = eINetChannelViewHostGame;
			gViewingTypeBackup = gViewingType = eViewingChannel;
#if DUNE_PATCH > 102
			if (!gUIMgr->FindMenu("HOSTINETGAME")) {
#endif
				ClearINetLobbyLists();
				gUIMgr->QueueMenu(eUICommandBackToAndJumpTo, "INETLOBBY", "HOSTINETGAME");
				gMyChannelUserCount = 1;
				gMyChannelUsers = (User **)MemoryAlloc(4, "OnChannelCreate(..) : gMyChannelUsers");
				gMyChannelUsers[0] = new User;
				strcpy((ch *)gMyChannelUsers[0]->name, gLoginName);
				gMyChannelUsers[0]->flags = CHAT_USER_MYSELF | CHAT_USER_CHANNELOWNER;
				gMyChannelUsers[0]->group = 0;
				gMyChannelUsers[0]->reserved = 0;
				gMyChannelUsers[0]->reserved2 = 0;
				gMyChannelUsers[0]->reserved3 = 0;
				gMyChannelUsers[0]->reserved4 = 0;
				gMyChannelUsers[0]->ipaddr = 0;
				gMyChannelUsers[0]->next = NULL;
				gMyChannelRanks = (s4 *)MemoryAlloc(4 * gMyChannelUserCount, "OnChannelCreatet(..) : gMyChannelRanks");
				gMyChannelRanks[0] = gINetLocalPlayerRank;
				ResetINetPlayers();
				strcpy(gINetPlayerState[0].name, gLoginName);
				gINetPlayerState[0].colour = gNetPlayerColour;
				gINetPlayerState[0].side = gNetPlayerSide;
				gINetPlayerState[0].handicap = gNetPlayerHandicap;
				gINetPlayerState[0].rank = gINetLocalPlayerRank;
				gINetPlayerState[0].ip = 0;
#if DUNE_PATCH > 102
			}
#endif
		} else {
			gINetKickButtons = true;
			gINetChannelViewLevel = eINetChannelViewUserChat;
			gViewingTypeBackup = gViewingType = eViewingChannel;
			EnableINetBanButton();
			EnableINetKickButtons();
		}
		strcpy(gLastMadeChannelName, (const ch *)channel->name);
		gINetScreenRefreshPending = true;
		gLastINetChannel = *channel;
	} else {
		switch (r) {
		case CHAT_E_STATUSERROR:
			ShowErrorMessage("OnChannelCreate: CHAT_E_STATUSERROR");
			break;
		case CHAT_E_CHANNELEXISTS:
			ShowErrorMessage("OnChannelCreate: CHAT_E_CHANNELEXISTS");
			break;
		}
	}
	CompleteINetAwaitingResponse(responseReason);
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x00409A00
STDMETHODIMP CChatEventSink::OnChannelJoin(HRESULT r, Channel *channel, User *user)
{
#if DUNE_PATCH > 102
	ch debugMessage[200];
#endif
	ch message[600];
	if (!gDisconnectingWOL) {
#if DUNE_PATCH > 102
		if (channel) sprintf(debugMessage, "Joined channel %s", channel->name);
		else {
			sprintf(debugMessage, "Joined channel NULL");
			debugprint("Joined the game channel NULL");
			if (gINetGameChannelCreated) {
				gINetGameChannelCreated = false;
				DisplayInternetMessage(GetTextString(GetTextID("FailedToCreateGame"), true), true);
				DeleteINetChannelUsers();
				UpdateScreenUsers();
				LeaveINetChannel(true);
				gUIMgr->QueueMenu(eUICommandBackTo, "INETLOBBY", NULL);
				SetInsideWOLCallback(false);
				return S_OK;
			}
		}
		debugprint(debugMessage);
#endif
		SetInsideWOLCallback(true);
		gINetUnknown4F3CC0 = 0;
		if (r == CHAT_E_CHANNELFULL) {
			ShowINetText("GameIsFull", message);
			gUIMgr->QueueMenu(eUICommandBackTo, "INETLOBBY", NULL);
			gUIMgr->DoPendingMenu();
#if DUNE_PATCH > 102
			gpChat->RequestChannelLeave();
#endif
			ReturnToLobby();
		} else if (channel && r == S_OK) {
#if DUNE_PATCH <= 102
			gLastINetChannel = *channel;
#endif
			if (channel->type == eWOLChannelDuneGame) {
				gINetScreenRefreshPending = true;
				ResetINetGameAcceptance();
			}
			if ((user->flags & CHAT_USER_MYSELF)) {
				gINetKickButtons = false;
				if (channel->type == eWOLChannelDuneGame) CompleteINetAwaitingResponse(eINetResponseGameJoin);
				else CompleteINetAwaitingResponse(eINetResponseChannelJoin);
				if (channel->type != eWOLChannelLobby && !IsDuneLobbyChannel(channel)) {
					if (channel->type == eWOLChannelDuneGame) {
#if DUNE_PATCH > 102
						if (gINetGameChannelCreated) {
							debugprint("Joined the game channel instead of Creating it");
							DisplayInternetMessage(GetTextString(GetTextID("FailedToCreateGame"), true), true);
							DeleteINetChannelUsers();
							UpdateScreenUsers();
							LeaveINetChannel(true);
							SetInsideWOLCallback(false);
							gUIMgr->QueueMenu(eUICommandBackTo, "INETLOBBY", NULL);
							return S_OK;
						}
#endif
						gNetPlayerColour = kINetColourNone;
						SendGameOptions("GUEST_INFO", NULL);
						gpChat->StopAutoping();
						gTournamentGame = channel->tournament == 1;
						gINetChannelViewLevel = eINetChannelViewClientGame;
						if (!IsCurrentlyShown("AWAITING_RESPONSE") || gINetDownloadActive) {
							ClearINetLobbyLists();
							if (channel->flags & CHAN_MODE_KEY) gUIMgr->QueueMenu(eUICommandBackToAndJumpTo, "INETLOBBY", "CLIENTINETGAME");
							else gUIMgr->QueueMenu(eUICommandJumpToMenu, "CLIENTINETGAME", NULL);
						} else {
							ClearINetLobbyLists();
							gUIMgr->QueueMenu(eUICommandBackToAndJumpTo, "INETLOBBY", "CLIENTINETGAME");
						}
						gINetHostPingReferenceTick = GetTickCount() + kINetHostPingLeadMs;
					} else {
						sprintf(message, GetTextString(GetTextID("UserJoinedChannel"), true), user->name);
						DisplayInternetMessage(message, false);
						gINetChannelViewLevel = channel->official == 1 ? eINetChannelViewOfficialChat : eINetChannelViewUserChat;
						CTextBox *text = gUIMgr->FindTextBox("inchannel", gUIMgr->FindMenu("INETLOBBY"));
						if (text) text->SetfText(GetTextString(GetTextID("InChannel"), true));
					}
				} else {
#if DUNE_PATCH <= 102
					gViewingTypeBackup = gViewingType = eViewingChannel;
					gINetChannelViewLevel = eINetChannelViewLobby;
					strcpy(gLastMadeChannelName, (const ch *)channel->name);
					gINetScreenRefreshPending = true;
#else
					gINetMessageFromMentatBot = false;
#endif
					ch *name = (ch *)channel->name;
					if (!strnicmp(kDuneLobbyNamePrefix, name, kDuneLobbyNamePrefixLength)) sprintf(message, GetTextString(GetTextID("YouJoinedChannel"), true), GetDuneLobbyDisplayName(name));
					else sprintf(message, GetTextString(GetTextID("YouJoinedChannel"), true), name);
					DisplayInternetMessage(message, false);
					CTextBox *text = gUIMgr->FindTextBox("inchannel", gUIMgr->FindMenu("INETLOBBY"));
					if (text) text->SetfText(GetTextString(GetTextID("InChannel"), true));
#if DUNE_PATCH > 102
					gViewingTypeBackup = gViewingType = eViewingChannel;
					gINetChannelViewLevel = eINetChannelViewLobby;
					strcpy(gLastMadeChannelName, (const ch *)channel->name);
					gINetScreenRefreshPending = true;
#endif
				}
				gViewingTypeBackup = gViewingType = eViewingChannel;
				strcpy(gLastMadeChannelName, (const ch *)channel->name);
				gINetScreenRefreshPending = true;
			} else {
				RefreshINetUserList(channel);
				if (channel->type == eWOLChannelDuneGame) {
					sprintf(message, GetTextString(GetTextID("PlayerJoinedGame"), true), user->name);
					DisplayInternetMessage(message, false);
#if DUNE_PATCH <= 102
				} else {
					sprintf(message, GetTextString(GetTextID("UserJoinedChannel"), true), user->name);
					DisplayInternetMessage(message, false);
					if (channel->type == eWOLChannelLobby || IsDuneLobbyChannel(channel)) RefreshINetLobbyList(false, true);
				}
#else
				} else if (channel->type == eWOLChannelLobby || IsDuneLobbyChannel(channel)) RefreshINetLobbyList(false, true);
#endif
			}
#if DUNE_PATCH > 102
			gLastINetChannel = *channel;
#endif
			if (channel->type == eWOLChannelDuneGame) {
				if (gINetChannelViewLevel == eINetChannelViewHostGame) {
					gLastINetChannel = *channel;
					AddINetChannelUser(user);
					ResetINetGameAcceptance();
					SendGameOptions("HOST_INFO", NULL);
					DisableINetStartGameButton();
				} else EnableINetAcceptGameButton();
			}
		} else {
			if (r == CHAT_E_CHANNELDOESNOTEXIST) {
				DisplayInternetMessage(GetTextString(GetTextID("ChannelNotExist"), true), false);
			} else if (r == CHAT_E_BANNED) {
				DisplayInternetMessage(GetTextString(GetTextID("BannedFromChannel"), true), false);
			} else if (r == CHAT_E_BADCHANNELPASSWORD) {
				DisplayInternetMessage(GetTextString(GetTextID("WrongChannelPassword"), true), false);
#if DUNE_PATCH > 102
				gLastINetChannel.name[0] = 0;
				gINetChannelViewLevel = eINetChannelViewNone;
				gViewingTypeBackup = gViewingType = eViewingLobbies;
				gINetLobbyRejoinPending = true;
				RefreshINetChannelList(eWOLChannelChat, 1);
				gUIMgr->QueueMenu(eUICommandBackTo, "INETLOBBY", NULL);
				SetInsideWOLCallback(false);
				return S_OK;
#endif
			} else {
				DisplayInternetMessage(GetTextString(GetTextID("JoinChannelFailed"), true), false);
			}
			if (gINetChannelViewLevel == eINetChannelViewLobby) {
#if DUNE_PATCH > 102
				gpChat->RequestChannelLeave();
#endif
				ReturnToLobby();
			} else {
				gViewingTypeBackup = gViewingType = eViewingTop;
				gINetChannelViewLevel = eINetChannelViewNone;
				DeleteINetChannelUsers();
				UpdateScreenUsers();
				RefreshINetLobbyList(true, true);
				CompleteINetAwaitingResponse(eINetResponseChannelJoin);
			}
		}
		SetInsideWOLCallback(false);
	}
	return S_OK;
}

// 0x0040A1C0
STDMETHODIMP CChatEventSink::OnChannelLeave(HRESULT r, struct Channel *channel, struct User *user)
{
	ch message[600];
	if (!gDisconnectingWOL) {
		SetInsideWOLCallback(true);
		if (gGameState == GameStateBriefing && channel) {
			gLastINetChannel = *channel;
			if (channel->type == eWOLChannelDuneGame) gINetScreenRefreshPending = true;
			if (user->flags & CHAT_USER_CHANNELOWNER) {
				if (gUIMgr->FindMenu("CLIENTINETGAME") || gUIMgr->FindMenu("HOSTINETGAME")) {
					ClearINetLobbyLists();
					gUIMgr->QueueMenu(eUICommandBackToAndJumpTo, "INETLOBBY", "AWAITING_RESPONSE");
					LeaveINetChannel(true);
					gDoLeaveCheck = false;
					gLeaveCheckStartTick = 0;
					DisplayInternetMessage(GetTextString(GetTextID("NoHostInGame"), true), true);
				} else if (gViewingType == eViewingChannel) {
					RemoveUserFromList(user);
				}
			} else if (gViewingType == eViewingChannel) {
				RefreshINetUserList(&gLastINetChannel);
			}
			if (user->flags & CHAT_USER_MYSELF) {
#if DUNE_PATCH > 102
				gLastINetChannel.name[0] = 0;
#endif
				CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
				CTextBox *text = gUIMgr->FindTextBox("inchannel", menu);
				if (text) text->SetfText("");
				CompleteINetAwaitingResponse(eINetResponseBrowseOrLeave);
#if DUNE_PATCH > 102
				if (gUIMgr->FindMenu("CLIENTINETGAME") || gUIMgr->FindMenu("HOSTINETGAME")) {
					gUIMgr->QueueMenu(eUICommandBackToAndJumpTo, "INETLOBBY", NULL);
				}
#endif
			} else {
				RemoveUserFromList(user);
				RefreshINetLobbyList(false, false);
				if (channel->type == eWOLChannelDuneGame) {
					sprintf(message, GetTextString(GetTextID("PlayerLeftGame"), true), user->name);
					DisplayInternetMessage(message, false);
					SetInsideWOLCallback(false);
					return S_OK;
#if DUNE_PATCH > 102
				} else if (channel->type != eWOLChannelChat && channel->type != eWOLChannelLobby) {
					IsDuneLobbyChannel(channel);
#else
				} else if (channel->type == eWOLChannelChat || channel->type == eWOLChannelLobby || IsDuneLobbyChannel(channel)) {
					sprintf(message, GetTextString(GetTextID("UserLeftChannel"), true), user->name);
					DisplayInternetMessage(message, false);
#endif
				}
			}
		}
		SetInsideWOLCallback(false);
	}
	return S_OK;
}

// 0x0040A450
STDMETHODIMP CChatEventSink::OnUserList(HRESULT r, struct Channel * channel, struct User * pUser)
{
	if (!gDisconnectingWOL) {
		SetInsideWOLCallback(true);
		if (gViewingTypeBackup == eViewingGameTypes || gViewingTypeBackup == eViewingTop ||
			gViewingTypeBackup == eViewingLobbies) {
			gViewingType = gViewingTypeBackup;
#if DUNE_PATCH <= 102
		} else if (r != CHAT_E_STATUSERROR && r == S_OK) {
#else
		} else if (r != CHAT_E_STATUSERROR && r == S_OK && channel && pUser) {
#endif
			gViewingType = gViewingTypeBackup;
#if DUNE_PATCH <= 103
			UpdateUserList(pUser, 0);
#else
			UpdateUserList(pUser);
#endif
			gINetScreenRefreshPending = true;
		}
		SetInsideWOLCallback(false);
	}
	return S_OK;
}

// 0x0040A4D0
STDMETHODIMP CChatEventSink::OnGameStart(HRESULT /*r*/, struct Channel * channel, struct User * users, s4 gameid )
{
	ch hostName[kINetPlayerNameBytes];
	ch address[52];
	if (!gDisconnectingWOL) {
		SetInsideWOLCallback(true);
		if (channel) {
			gLobbyChannelNumber = channel->reserved;
			gMainInternetResultsReady = true;
		}
		gINetGameID = gameid;
		gInternetSettingsWritable = false;
		CompleteINetAwaitingResponse(eINetResponseGameStart);
		if (gNetMap[0]) {
			address[0] = 0;
			u1 count = 0;
			while (users) {
				gINetPlayerState[count].ip = users->ipaddr;
				if (users->flags & CHAT_USER_CHANNELOWNER) {
					u4 ip = users->ipaddr;
					sprintf(address, "%d.%d.%d.%d", ip & kIPv4OctetMask, (ip >> kIPv4SecondOctetShift) & kIPv4OctetMask, (ip >> kIPv4ThirdOctetShift) & kIPv4OctetMask, ip >> kIPv4FourthOctetShift);
					strcpy(hostName, (const ch *)users->name);
				}
				count++;
				users = users->next;
			}
			strcpy(gNetIPAddress, address);
			if (count >= 2) {
				for (u1 i = 0; i < kINetPlayerSlots; i++) {
					gINetPlayerPingCounters[i] = kINetTournamentPingAttempts;
					gINetPlayerState[i].pingResult = true;
					gINetPlayerState[i].pingComplete = true;
				}
				gTotalPlayers = count;
				if (gINetChannelViewLevel == eINetChannelViewHostGame) {
					gDisconnectWOLOnLobbyClose = false;
					StartHostINetGame();
					SetInsideWOLCallback(false);
					return S_OK;
				}
				if (gINetChannelViewLevel == eINetChannelViewClientGame) {
					gTournamentGame = channel->tournament == 1;
					gDisconnectWOLOnLobbyClose = false;
					if (!StartClientINetGame(hostName)) {
						gGameState = GameStateBriefing;
						gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "MAINMENU", NULL);
						gUIMgr->DoPendingMenu();
					}
				}
			}
			SetInsideWOLCallback(false);
		}
	}
	return S_OK;
}

// 0x0040A6B0
STDMETHODIMP CChatEventSink::OnPublicGameOptions(HRESULT r, struct Channel * /*channel*/, struct User *user, const ch *options)
{
	if (!gDisconnectingWOL) {
		SetInsideWOLCallback(true);
		if (r == S_OK) {
			/// #BUG The parser writes to the const SDK buffer in place.
			UpdateGameOptions((ch *)options, user);
		}
		SetInsideWOLCallback(false);
	}
	return S_OK;
}

// 0x0040A6F0
STDMETHODIMP CChatEventSink::OnPrivateGameOptions(HRESULT r, struct User *user, const ch *options)
{
	if (!gDisconnectingWOL) {
		SetInsideWOLCallback(true);
		if (r == S_OK) {
			/// #BUG The parser writes to the const SDK buffer in place.
			UpdateGameOptions((ch *)options, user);
		}
		SetInsideWOLCallback(false);
	}
	return S_OK;
}

// 0x0040A730
STDMETHODIMP CChatEventSink::OnPublicMessage(HRESULT r, struct Channel * /*channel*/,struct User * user, const ch * text)
{
	CInterface *menu;
	CListBox *list;
	u4 i;
	ch colourName[20];
	ch message[kINetChatBufferBytes];
	ch gameMessage[600];
	ch output[kINetChatBufferBytes];
	if (gDisconnectingWOL) return S_OK;
	SetInsideWOLCallback(true);
	if (!gUIMgr->FindMenu("HOSTINETGAME") && !gUIMgr->FindMenu("CLIENTINETGAME")) {
		if (gUIMgr->FindMenu("INETLOBBY")) {
			list = gUIMgr->FindListBox("responseList", gUIMgr->FindMenu("INETLOBBY"));
			if (list && !IsINetUserSquelched((const ch *)user->name)) {
				strcpy(message, text);
				for (i = 0; i < strlen(message); i++) {
					if (message[i] == '\r') message[i] = ' ';
					else if (message[i] == '\n') message[i] = kINetChatLineBreak;
				}
				sprintf(output, "%s : %s", user->name, message);
				list->SetEntry(output, 0, 0);
				if (!list->GetfDragging()) list->SetFirstVisible(list->GetfEntryCount());
			}
		}
	} else {
		menu = gUIMgr->FindMenu("HOSTINETGAME");
		if (!menu) menu = gUIMgr->FindMenu("CLIENTINETGAME");
		list = gUIMgr->FindListBox("responseList", menu);
		if (list && !IsINetUserSquelched((const ch *)user->name)) {
			strcpy(message, text);
			for (i = 0; i < strlen(message); i++) {
				if (message[i] == '\r') message[i] = ' ';
				else if (message[i] == '\n') message[i] = kINetChatLineBreak;
			}
			ch firstCharacter[2];
			firstCharacter[0] = message[0];
			firstCharacter[1] = 0;
			sprintf(colourName, "NetColour%d", atoi(firstCharacter));
			sprintf(gameMessage, "%s : %s", user->name, message + 1);
			list->SetEntry(gameMessage, GetColourID(colourName), 0);
			list->SetFirstVisible(list->fEntryCount);
		}
	}
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x0040ABB0
STDMETHODIMP CChatEventSink::OnPrivateMessage(HRESULT r, struct User * user,const ch * text)
{
	CInterface *menu;
	u4 i;
	ch colourName[20];
	ch message[kINetChatBufferBytes];
	ch output[kINetChatBufferBytes];
	if (gDisconnectingWOL) return S_OK;
	SetInsideWOLCallback(true);
	if (!gUIMgr->FindMenu("HOSTINETGAME") && !gUIMgr->FindMenu("CLIENTINETGAME")) {
		if (gUIMgr->FindMenu("INETLOBBY")) {
			CListBox *list = gUIMgr->FindListBox("responseList", gUIMgr->FindMenu("INETLOBBY"));
			if (list) {
#if DUNE_PATCH > 102
				if (!strcmp("MentatBot", (const ch *)user->name)) gINetMessageFromMentatBot = true;
#endif
				if (!IsINetUserSquelched((const ch *)user->name)) {
					strcpy(message, text);
					for (i = 0; i < strlen(message); i++) {
						if (message[i] == '\r') message[i] = ' ';
						else if (message[i] == '\n') message[i] = kINetChatLineBreak;
					}
					sprintf(output, "%s : <%s> %s", user->name, GetTextString(GetTextID("Private"), true), message);
					list->SetEntry(output, GetColourID("PrivateWOLColour"), 0);
					if (!list->GetfDragging()) list->SetFirstVisible(list->GetfEntryCount());
				}
			}
		}
	} else {
		CListBox *list;
		ch firstCharacter[2];
		menu = gUIMgr->FindMenu("HOSTINETGAME");
		if (!menu) menu = gUIMgr->FindMenu("CLIENTINETGAME");
		list = gUIMgr->FindListBox("responseList", menu);
		if (list && !IsINetUserSquelched((const ch *)user->name)) {
			strcpy(message, text);
			for (i = 0; i < strlen(message); i++) {
				if (message[i] == '\r') message[i] = ' ';
				else if (message[i] == '\n') message[i] = kINetChatLineBreak;
			}
			firstCharacter[0] = message[0];
			firstCharacter[1] = 0;
			sprintf(colourName, "NetColour%d", atoi(firstCharacter));
			sprintf(output, "%s : <%s> %s", user->name, GetTextString(GetTextID("Private"), true), message + 1);
			list->SetEntry(output, GetColourID(colourName), 0);
			list->SetFirstVisible(list->fEntryCount);
		}
	}
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x0040B0D0
STDMETHODIMP CChatEventSink::OnSystemMessage(HRESULT r, const ch * text)
{
	return S_OK;
}

// 0x0040B0D0
STDMETHODIMP CChatEventSink::OnServerError(HRESULT /*r*/, LPCSTR msg)
{
	return S_OK;
}

// 0x0040B0E0
STDMETHODIMP CChatEventSink::OnNetStatus(HRESULT status)
{
	SetInsideWOLCallback(true);
	if (status != S_OK) {
		switch (status) {
		case CHAT_E_CON_NETDOWN:
			SetChatEvent(eINetChatEventError);
			break;
		case CHAT_E_CON_LOOKUP_FAILED:
			SetChatEvent(eINetChatEventError);
			break;
		case CHAT_E_CON_ERROR:
			SetChatEvent(eINetChatEventError);
			break;
		case CHAT_S_CON_CONNECTING:
			strcpy(gLastUIError, "CHAT_S_CON_CONNECTING");
			break;
		case CHAT_S_CON_DISCONNECTED:
			if (!gINetRequestConnectionWait) {
				SetInsideWOLCallback(false);
				return S_OK;
			}
			if (gGameLoopActive) {
				if (!gINetDisconnectMessageShown) {
					QueueMessage(GetTextString(GetTextID("DisconnectInGame"), true), -1);
					gINetDisconnectMessageShown = true;
				}
				SetInsideWOLCallback(false);
				return S_OK;
			}
		case CHAT_E_TIMEOUT:
			if (!gINetDownloadActive) {
				strcpy(gLastUIError, "CHAT_S_CON_DISCONNECTED");
				if (!gGameLoopActive) {
					SetChatEvent(eINetChatEventDisconnected);
				}
				if (!gINetChatSessionActive) {
					gINetDisconnectComplete = true;
				} else {
					if (gGameLoopActive) {
						if (!gINetDisconnectMessageShown) {
							QueueMessage(GetTextString(GetTextID("DisconnectInGame"), true), -1);
							gINetDisconnectMessageShown = true;
						}
						gGameEndState = eMainGameEndOnlineServerDisconnected;
						gGameEndTime = GetTickCount();
					} else if (gGameState == GameStateBriefing && !gINetConnectionError) {
						if (gUIMgr->FindMenu("INETLOBBY") && !gUIMgr->FindMenu("LOST_ONLINE"))
							gUIMgr->QueueMenu(eUICommandJumpToMenu, "LOST_ONLINE", NULL);
					}
				}
			}
			break;
		case CHAT_S_CON_DISCONNECTING:
			strcpy(gLastUIError, "CHAT_S_CON_DISCONNECTING");
			break;
		case CHAT_S_CON_CONNECTED:
			strcpy(gLastUIError, "CHAT_S_CON_CONNECTED");
			break;
		}
	}
	if (status == CHAT_S_CON_DISCONNECTED) {
		SetChatEvent(eINetChatEventDisconnected);
		SetChatEvent(eINetChatEventError);
	}
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x0040B340
STDMETHODIMP CChatEventSink::OnChannelList(HRESULT r, Channel* channels)
{
	if (!gDisconnectingWOL) {
		SetInsideWOLCallback(true);
		gINetChannelListReceived = true;
		if (gINetLadderListReceived) CompleteINetAwaitingResponse(eINetResponseListRefresh);
		if (gViewingTypeBackup == eViewingGameTypes) {
			gViewingType = eViewingGameTypes;
			SetInsideWOLCallback(false);
			return S_OK;
		}
		gViewingType = gViewingTypeBackup;
		UpdateChannelList(channels);
		SetInsideWOLCallback(false);
	}
	return S_OK;
}

// 0x0040B3B0
STDMETHODIMP CChatEventSink::OnPrivateAction(HRESULT r, struct User * user,const ch * action)
{
	CInterface *menu;
	CListBox *list;
	u4 i;
	ch colourName[20];
	ch message[kINetChatBufferBytes];
	ch output[kINetChatBufferBytes];
	if (gDisconnectingWOL) return S_OK;
	SetInsideWOLCallback(true);
	if (!gUIMgr->FindMenu("HOSTINETGAME") && !gUIMgr->FindMenu("CLIENTINETGAME")) {
		if (gUIMgr->FindMenu("INETLOBBY")) {
			list = gUIMgr->FindListBox("responseList", gUIMgr->FindMenu("INETLOBBY"));
			if (list && !IsINetUserSquelched((const ch *)user->name)) {
				strcpy(message, action);
				for (i = 0; i < strlen(message); i++) {
					if (message[i] == '\r') message[i] = ' ';
					else if (message[i] == '\n') message[i] = kINetChatLineBreak;
				}
				sprintf(output, "%s%s", user->name, message);
				list->SetEntry(output, GetColourID("ActionColour2"), 0);
				if (!list->GetfDragging()) list->SetFirstVisible(list->GetfEntryCount());
			}
		}
	} else {
		menu = gUIMgr->FindMenu("HOSTINETGAME");
		if (!menu) menu = gUIMgr->FindMenu("CLIENTINETGAME");
		list = gUIMgr->FindListBox("responseList", menu);
		if (list && !IsINetUserSquelched((const ch *)user->name)) {
			strcpy(message, action);
			for (i = 0; i < strlen(message); i++) {
				if (message[i] == '\r') message[i] = ' ';
				else if (message[i] == '\n') message[i] = kINetChatLineBreak;
			}
			sprintf(colourName, "ActionColour2");
			sprintf(output, "%s %s", user->name, message + 1);
			list->SetEntry(output, GetColourID(colourName), 0);
			list->SetFirstVisible(list->fEntryCount);
		}
	}
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x0040B860
STDMETHODIMP CChatEventSink::OnPublicAction(HRESULT r, struct Channel * /*channel*/, struct User * user,const ch * action)
{
	CInterface *menu;
	CListBox *list;
	u4 i;
	ch colourName[20];
	ch message[kINetChatBufferBytes];
	ch gameMessage[600];
	ch output[kINetChatBufferBytes];
	if (gDisconnectingWOL) return S_OK;
	SetInsideWOLCallback(true);
	if (!gUIMgr->FindMenu("HOSTINETGAME") && !gUIMgr->FindMenu("CLIENTINETGAME")) {
		if (gUIMgr->FindMenu("INETLOBBY")) {
			list = gUIMgr->FindListBox("responseList", gUIMgr->FindMenu("INETLOBBY"));
			if (list && !IsINetUserSquelched((const ch *)user->name)) {
				strcpy(message, action);
				for (i = 0; i < strlen(message); i++) {
					if (message[i] == '\r') message[i] = ' ';
					else if (message[i] == '\n') message[i] = kINetChatLineBreak;
				}
				sprintf(output, "%s%s", user->name, message);
				sprintf(colourName, "ActionColour");
				list->SetEntry(output, GetColourID(colourName), 0);
				if (!list->GetfDragging()) list->SetFirstVisible(list->GetfEntryCount());
			}
		}
	} else {
		menu = gUIMgr->FindMenu("HOSTINETGAME");
		if (!menu) menu = gUIMgr->FindMenu("CLIENTINETGAME");
		list = gUIMgr->FindListBox("responseList", menu);
		if (list && !IsINetUserSquelched((const ch *)user->name)) {
			strcpy(message, action);
			for (i = 0; i < strlen(message); i++) {
				if (message[i] == '\r') message[i] = ' ';
				else if (message[i] == '\n') message[i] = kINetChatLineBreak;
			}
			sprintf(colourName, "ActionColour");
			sprintf(gameMessage, "%s %s", user->name, message + 1);
			list->SetEntry(gameMessage, GetColourID(colourName), 0);
			list->SetFirstVisible(list->fEntryCount);
		}
	}
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x0040BC90
STDMETHODIMP CChatEventSink::OnChannelTopic(HRESULT /*r*/, struct Channel * /*channel*/, const ch * /*topic*/)
{
	return S_OK;
}

// 0x0040BCA0
STDMETHODIMP CChatEventSink::OnUserIP(HRESULT r, User * /*user*/)
{
	SetInsideWOLCallback(true);
	if (r == CHAT_E_NONESUCH) {
		ShowErrorMessage("OnUserIP: CHAT_E_NONESUCH");
	}
	if (r == S_OK) {
		SetInsideWOLCallback(false);
		return S_OK;
	}
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x0040BCD0
STDMETHODIMP CChatEventSink::OnUserKick(HRESULT r, struct Channel *channel, User *kicked, User *kicker)
{
#if DUNE_PATCH > 102
	ch *name;
	ch channelName[52];
#endif
	ch message[600];
	if (!gDisconnectingWOL) {
		SetInsideWOLCallback(true);
		if (r >= S_OK) {
			if (kicked->flags & CHAT_USER_MYSELF) {
#if DUNE_PATCH > 102
				name = (ch *)channel->name;
				if (!strnicmp(kDuneLobbyNamePrefix, name, kDuneLobbyNamePrefixLength)) {
					strcpy(channelName, GetDuneLobbyDisplayName(name));
				} else {
					strcpy(channelName, name);
				}
				sprintf(message, GetTextString(GetTextID("YouWereKicked"), true), channelName, kicker->name);
#else
				sprintf(message, GetTextString(GetTextID("YouWereKicked"), true), channel->name, kicker->name);
#endif
				DisplayInternetMessage(message, true);
				gLastINetChannel.name[0] = 0;
				gINetScreenRefreshPending = true;
				if (!gUIMgr->FindMenu("CLIENTINETGAME") && !gUIMgr->FindMenu("HOSTINETGAME")) {
					BackView();
				} else {
					ClearINetLobbyLists();
					gUIMgr->QueueMenu(eUICommandBackToAndJumpTo, "INETLOBBY", "AWAITING_RESPONSE");
					LeaveINetChannel(true);
				}
				SetInsideWOLCallback(false);
				return S_OK;
			} else {
#if DUNE_PATCH > 102
				name = (ch *)channel->name;
				if (!strnicmp(kDuneLobbyNamePrefix, name, kDuneLobbyNamePrefixLength)) {
					strcpy(channelName, GetDuneLobbyDisplayName(name));
				} else {
					strcpy(channelName, name);
				}
				sprintf(message, GetTextString(GetTextID("UserWasKicked"), true), kicked->name,
					channelName, kicker->name);
#else
				sprintf(message, GetTextString(GetTextID("UserWasKicked"), true), kicked->name, channel->name, kicker->name);
#endif
				DisplayInternetMessage(message, false);
				if (gViewingType == eViewingChannel) RemoveUserFromList(kicked);
#if DUNE_PATCH > 102
				ResetINetGameAcceptance();
#endif
			}
		}
		SetInsideWOLCallback(false);
	}
	return S_OK;
}

class CNetUtilEventSink :
	public CComObjectRoot,
	public INetUtilEvent
{
public:
	// ADDRESS_UNRESOLVED
	CNetUtilEventSink() {}

BEGIN_COM_MAP(CNetUtilEventSink)
	COM_INTERFACE_ENTRY(INetUtilEvent)
END_COM_MAP()

	STDMETHOD(OnGameresSent)(HRESULT /*res*/);
	STDMETHOD(OnLadderList)(HRESULT res, Ladder *list, s4 /*totalCount*/, long /*timeStamp*/, s4 keyRung);
	STDMETHOD(OnPing)(HRESULT /*res*/, s4 time, unsigned long /*ip*/, s4 handle);
};

class CDownloadEventSink :
	public CComObjectRoot,
	public IDownloadEvent
{
public:
	// ADDRESS_UNRESOLVED
	CDownloadEventSink() {}

BEGIN_COM_MAP(CDownloadEventSink)
	COM_INTERFACE_ENTRY(IDownloadEvent)
END_COM_MAP()

	STDMETHOD(OnEnd)();
	STDMETHOD(OnError)( s4 error );
	STDMETHOD(OnProgressUpdate)( s4 bytesread, s4 totalsize, s4 timetaken, s4 timeleft );
	STDMETHOD(OnStatusUpdate)( s4 status );
	STDMETHOD(OnQueryResume)();
};

extern CComObject<CChatEventSink>* gpChatSink;
// 0x004F1F4C
CComObject<CDownloadEventSink>* gpDownloadSink;
extern CComObject<CNetUtilEventSink>* gpNetUtilSink;

// 0x0040BEE0
STDMETHODIMP CNetUtilEventSink::OnLadderList(HRESULT res, Ladder *list, s4 /*totalCount*/, long /*timeStamp*/, s4 keyRung)
{
	SetInsideWOLCallback(true);
	if (gINetLadderListReceived) {
		for (Ladder *item = list; item; item = item->next) {
			if (strlen((const ch *)item->login_name)) {
				for (u4 index = 0; index < gMyChannelUserCount; index++) {
					if (!strcmpi((const ch *)gMyChannelUsers[index]->name, (const ch *)item->login_name)) {
						if (gINetChannelViewLevel == eINetChannelViewHostGame || gINetChannelViewLevel == eINetChannelViewClientGame) {
							gINetPlayerState[index].rank = item->rung;
#if DUNE_PATCH > 102
							if (item->rung == -1) gINetPlayerState[index].rank = 0;
#endif
						}
						gMyChannelRanks[index] = item->rung;
#if DUNE_PATCH > 102
						if (item->rung == -1) gMyChannelRanks[index] = 0;
#endif
						if (!strcmpi(gLoginName, (const ch *)item->login_name))
							UpdateINetUserInfo(item->rung, item->wins, item->losses, item->points);
						break;
					}
				}
			}
		}
		UpdateScreenUsers();
	} else {
		s4 wins = 0, losses = 0, points = 0;
		bf found = false;
		for (Ladder *item = list; item; item = item->next) {
			if (!strcmpi(gLoginName, (const ch *)item->login_name)) {
				found = true;
				gINetLocalPlayerRank = item->rung;
				wins = item->wins;
				losses = item->losses;
				points = item->points;
			}
		}
		gINetLadderListReceived = true;
		if (gINetChannelListReceived) CompleteINetAwaitingResponse(eINetResponseListRefresh);
		if (found) UpdateINetUserInfo(gINetLocalPlayerRank, wins, losses, points);
	}
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x0040C080
STDMETHODIMP CNetUtilEventSink::OnPing(HRESULT /*res*/, s4 time, unsigned long /*ip*/, s4 handle)
{
	if (gINetTournamentPingActive) {
		if (gINetServerPingHandle == handle) {
			if (time == kINetPingFailed) {
				gINetServerPingResult = false;
				if (gINetServerPingCount.lowByte > 0) {
					gINetServerPingComplete = true;
					gINetServerPingCount.lowByte--;
				}
			} else {
				gINetServerPingResult = true;
			}
			gINetServerPingComplete = true;
		} else {
			for (u1 index = 0; index < gTotalPlayers; index++) {
				if (gINetPlayerState[index].pingHandle == handle) {
					if (time == kINetPingFailed && gOrderQueue[index].playerActive) {
						gINetPlayerState[index].pingResult = false;
						if (gINetPlayerPingCounters[index] > 0) {
							gINetPlayerPingCounters[index]--;
						}
					} else {
						gINetPlayerState[index].pingResult = true;
					}
					gINetPlayerState[index].pingComplete = true;
				}
			}
		}
	} else {
		return S_OK;
	}
	return S_OK;
}

// 0x0040C150
STDMETHODIMP CDownloadEventSink::OnEnd()
{
	SetInsideWOLCallback(true);
	gINetDownloadEndState = eINetDownloadEnded;
	DownloadEnd();
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x0040C170
STDMETHODIMP CDownloadEventSink::OnError( s4 error )
{
	Sleep(1000);
	gINetDownloadEndState = eINetDownloadError;
	switch (error) {
	case DOWNLOADEVENT_NOSUCHSERVER: ShowErrorMessage("OnError: NOSUCHSERVER"); break;
	case DOWNLOADEVENT_COULDNOTCONNECT: ShowErrorMessage("OnError: COULDNOTCONNECT"); break;
	case DOWNLOADEVENT_LOGINFAILED: ShowErrorMessage("OnError: LOGINFAILED"); break;
	case DOWNLOADEVENT_NOSUCHFILE: ShowErrorMessage("OnError: NOSUCHFILE"); break;
	case DOWNLOADEVENT_LOCALFILEOPENFAILED: ShowErrorMessage("OnError: LOCALFILEOPENFAILED"); break;
	case DOWNLOADEVENT_TCPERROR: ShowErrorMessage("OnError: TCPERROR"); break;
	case DOWNLOADEVENT_DISCONNECTERROR: ShowErrorMessage("OnError: DISCONNECT ERROR"); break;
	default: ShowErrorMessage("OnError: UNKNOWN ERROR"); break;
	}
	return S_OK;
}

// 0x0040C250
STDMETHODIMP CDownloadEventSink::OnProgressUpdate( s4 bytesread, s4 totalsize, s4 timetaken, s4 timeleft )
{
	SetInsideWOLCallback(true);
	DownloadProgressUpdate(bytesread, totalsize, timetaken, timeleft);
	SetInsideWOLCallback(false);
	return S_OK;
}

// 0x0040C280
STDMETHODIMP CDownloadEventSink::OnStatusUpdate( s4 status )
{
	return S_OK;
}

// 0x0040C280
STDMETHODIMP CNetUtilEventSink::OnGameresSent(HRESULT /*res*/)
{
	return S_OK;
}

// 0x0040C290
STDMETHODIMP CDownloadEventSink::OnQueryResume()
{
	return DOWNLOADEVENT_RESUME;
}

// 0x0040C2A0
void SetChatEvent(s4 eventIndex)
{
	if (eventIndex >= eINetChatEventServerListReady && eventIndex <= eINetChatEventDisconnected) {
		SetEvent(gEventHandles[eventIndex]);
	} else {
		DebugFatal("SetChatEvent", "Unknown event type %d", eventIndex);
	}
}

// 0x0040C2D0
void SetupChat( HINSTANCE hInstance )
{
	if (gpChat == NULL) {
		InitINetCOMModule(hInstance);
		HRESULT hRes = CoCreateInstance(CLSID_Chat, NULL, CLSCTX_INPROC_SERVER, IID_IChat, (void**)&gpChat);
		if (hRes != S_OK) {
			if (gWigNet != NULL) {
				ch error[600];
				gWigNet->GetCOMErrStr(error, hRes);
				DebugFatal("SetupChat", "gpChat is NULL. CoCreateInstance failed\n%s", error);
#if DUNE_PATCH <= 102
			} else {
				OutputDebugString("SetupChat : gpChat is NULL. CoCreateInstance failed.\ngWigNet is NULL");
#endif
			}
		}
		CComObject<CChatEventSink>::CreateInstance(&gpChatSink);
		AtlAdvise(gpChat, gpChatSink->GetUnknown(), IID_IChatEvent, &g_dwChatAdvise);
	}
}

// 0x0040C380
void ShutDownChat(void)
{
	if (gpChat) {
		AtlUnadvise(gpChat, IID_IChatEvent, g_dwChatAdvise);
		gpChat->Release();
		gpChat = NULL;
	}
}

// 0x0040C3C0
void SetupNetDownloadSink(void)
{
	if (gpDownload == NULL) {
		CoCreateInstance(CLSID_Download, NULL, CLSCTX_INPROC_SERVER, IID_IDownload, (void**)&gpDownload);
		CComObject<CDownloadEventSink>::CreateInstance(&gpDownloadSink);
		AtlAdvise(gpDownload, gpDownloadSink->GetUnknown(), IID_IDownloadEvent, &g_dwDownloadAdvise);
	}
}

// 0x0040C420
void ShutdownNetDownloadSink(void)
{
	if (gpDownload != NULL) {
		AtlUnadvise(gpDownload, IID_IDownloadEvent, g_dwDownloadAdvise);
		gpDownload->Release();
		gpDownload = NULL;
	}
}

// 0x0040C460
bf ConnectToWestwoodChat(const ch *login, const ch *pass)
{
	ch iconName[40];
	ch fileName[600];
	ch iconPath[600];
	ch buffer[600];
	ch gametypes[600];
	ch key[13];
#if DUNE_PATCH > 102
	gINetGamePassword[0] = 0;
#endif
	gMainInternetTimeoutPending = false;
	gINetOptionsRequestTick = GetTickCount();
	gINetMessageThrottleTick = GetTickCount();
	gINetOptionsRequest = false;
	gINetAwaitingResponseSuppressed = false;
	gINetTournamentPingActive = false;
	strcpy(gPageUser, "");
	gINetDisconnectMessageShown = false;
	gDisconnectingWOL = false;
	gINetConnectionError = false;
	strcpy(gPageMessage, "");
	gDoLeaveCheck = false;
	gLeaveCheckStartTick = 0;
	gViewingType = gViewingTypeBackup = eViewingTop;
	strcpy(gPageSendMessage, "");
	gINetChannelViewLevel = eINetChannelViewNone;
	gINetChannelListWaitEnabled = true;
	gINetUnknown4F3CC8 = 0;
	gGotOfficialChatChannels = false;
	gInternetSettingsWritable = true;
	gMainTimeoutClosed = false;
	gINetAwaitingResponse = eINetResponseUnspecified;
	gPageMessageActive = false;
	gDisconnectWOLOnLobbyClose = true;
	gINetLobbyAutoJoinPending = true;
	gINetChatSessionActive = true;
	gINetKickButtons = false;
	gINetLocalPlayerRank = kINetRankUnknown;
	memset(gINetUnknown4F1088, 0xFF, sizeof(gINetUnknown4F1088));
	sprintf(buffer, "UI_gfx\\%s", "lat");
	gUILatencyImage = CreateImageFromFile(buffer, 0);
	gINetDisconnectComplete = false;
	gINetChannelViewLevel = eINetChannelViewNone;
	gLastMadeChannelName[1] = 0;
	gINetScreenRefreshPending = false;
	gTournamentGame = false;
	gPrivateGame = false;
	gGamePassword[1] = 0;
	ResetINetPlayers();
	gLastINetChannel.name[0] = 0;
	gINetUpdateCount = 0;
	gINetUpdateIndex = 0;
	gINetDownloadActive = false;
	gUpdates = NULL;
	gLobbyChannelCount = 0;
	gLobbyChannels = NULL;
	gOfficialChatChannelCount = 0;
	gOfficialChatChannels = NULL;
	gUserChatChannelCount = 0;
	gChatChannels = NULL;
	gGameChannelCount = 0;
	gGameChannels = NULL;
	gMyChannelUserCount = 0;
	gMyChannelUsers = NULL;
	gMyChannelRanks = NULL;
	gINetUnknown4F40CC = 0;
	gINetUnknown4F40D0 = 0;
	strcpy(gLoginName, login);
	strcpy(gPassword, pass);
	SetupChat(ProgramInstance);
	memset(gChannelIndexes, 0, sizeof(gChannelIndexes));
	memset(gUIChannelTypeIcons, 0, sizeof(gUIChannelTypeIcons));
	gChannelTypeCount = 0;
	u1 *bitmap = NULL;
	s4 bitmapSize = 0;
	const ch *displayName = NULL;
	const ch *url = NULL;
	gHelpURL[0] = 0;
	const ch *helpURL = gHelpURL;
	if (gpChat->GetHelpURL(&helpURL)) DebugFatal("CWC", "E_FAIL to GetHelpURL");
	strcpy(gHelpURL, helpURL);
	const ch *typeList = NULL;
	if (gpChat->GetGametypeList(&typeList)) DebugFatal("CWC", "E_FAIL to GetGametypeList");
	else {
		strcpy(gametypes, typeList);
		gChannelTypeCount = 0;
		for (ch *type = strtok(gametypes, ","); type; type = strtok(NULL, ",")) {
			s4 gameType = atoi(type);
			if (!gpChat->GetGametypeInfo(gameType, kINetGameTypeIconSize, &bitmap, &bitmapSize, &displayName, &url)) {
				if (gameType == eWOLChannelDuneGame) {
					strcpy(gINetIconURL, url);
					strcpy(gINetIconName, displayName);
					sprintf(iconPath, "UI_gfx\\%s", "icon_d2.bmp");
					FILE *file = FileOpen(iconPath, "wb", 0);
					if (file) {
						fwrite(bitmap, 1, bitmapSize, file);
						FileClose(file);
						if (gUIWOLIcon) {
							FreeTImage(gUIWOLIcon);
							gUIWOLIcon = NULL;
						}
						sprintf(iconPath, "UI_gfx\\%s", "icon_d2");
						gUIWOLIcon = CreateImageFromFile(iconPath, 0);
					} else DebugFatal("ConnectToWestwoodChat()", "Failed to open file %s", iconPath);
				} else {
					/// #BUG A twenty-first non-Dune game type overruns the channel tables. Long names and URLs can also overrun a row.
					strcpy(gINetChannelURLs[gChannelTypeCount], url);
					strcpy(gChannelNames[gChannelTypeCount], displayName);
					gChannelIndexes[gChannelTypeCount] = gameType;
					sprintf(iconName, "gicon%d.bmp", gameType);
					sprintf(fileName, "UI_gfx\\%s", iconName);
					FILE *file = FileOpen(fileName, "wb", 0);
					if (file) {
						fwrite(bitmap, 1, bitmapSize, file);
						FileClose(file);
						if (gUIChannelTypeIcons[gChannelTypeCount]) {
							FreeTImage(gUIChannelTypeIcons[gChannelTypeCount]);
							gUIChannelTypeIcons[gChannelTypeCount] = NULL;
						}
						sprintf(iconName, "gicon%d", gChannelIndexes[gChannelTypeCount]);
						sprintf(fileName, "UI_gfx\\%s", iconName);
						gUIChannelTypeIcons[gChannelTypeCount] = CreateImageFromFile(fileName, 0);
					} else DebugFatal("ConnectToWestwoodChat()", "Failed to open file %s", fileName);
					sprintf(iconName, "gicon%d", gChannelIndexes[gChannelTypeCount]);
					sprintf(fileName, "UI_gfx\\%s", iconName);
					/// #BUG Loading the same icon again loses the first image.
					gUIChannelTypeIcons[gChannelTypeCount] = CreateImageFromFile(fileName, 0);
					gChannelTypeCount++;
				}
			} else {
				DebugFatal("ConnectToWestwoodChat()", "Failed to retrieve the Dune2K Icon");
			}
		}
	}
	unsigned long version;
	gpChat->GetVersion(&version);
	if (version < kINetMinimumLibraryVersion) {
		gINetScreenUpdateEnabled = false;
		return false;
	}
	for (u4 event = 0; event < kINetChatEventCount; event++) gEventHandles[event] = CreateEvent(NULL, false, false, NULL);
	gINetRequestConnectionWait = false;
#ifdef DUNE_US
	gpChat->RequestServerList(0xE00, kINetClientVersion, gLoginName, gPassword, kINetLoginRequestTimeout);
#else
	gpChat->RequestServerList(atol(GetTextString(GetTextID("DUNE2000_GAME_SKU"), true)), kINetClientVersion, gLoginName, gPassword, kINetLoginRequestTimeout);
#endif
	DWORD start = GetTickCount();
	s4 timedOut = 0;
	DWORD result;
	while ((result = WaitForMultipleObjects(kINetChatEventCount, gEventHandles, false, 0)) == WAIT_TIMEOUT) {
		gpChat->PumpMessages();
		if (abs(start - GetTickCount()) > kINetServerListTimeoutMs) timedOut = 1;
		if (gINetDownloadActive) return true;
	}
	if (result != (WAIT_OBJECT_0 + eINetChatEventError) && !timedOut) {
		ResetEvent(gEventHandles[eINetChatEventError]);
		gINetRequestConnectionWait = true;
		gpChat->RequestConnection(&gChatServer, kINetLoginRequestTimeout, gPasswordPlaintext == false);
		while ((result = WaitForMultipleObjects(kINetChatEventCount, gEventHandles, false, 5)) == WAIT_TIMEOUT) gpChat->PumpMessages();
		if (result == (WAIT_OBJECT_0 + eINetChatEventError)) {
			gINetScreenUpdateEnabled = false;
			if (!gINetDownloadActive && !gINetConnectionError) gUIMgr->QueueMenu(eUICommandJumpToMenu, "NO_ISP_DETECTED", NULL);
			return false;
		}
		RefreshINetChannelList(eINetChannelListTop, 1);
		gINetScreenUpdateEnabled = true;
		gINetLadderListReceived = false;
		gINetChannelListReceived = false;
		SetupNetUtilSink();
		strcpy(key, gLoginName);
		gpNetUtil->RequestLadderSearch(gWOLLadderServerHost, gWOLLadderServerPort, _strlwr(key),
#ifdef DUNE_US
			0xE00, -1, 0, 0, 1, 0);
#else
			atol(GetTextString(GetTextID("DUNE2000_GAME_SKU"), true)), -1, 0, 0, 1, 0);
#endif
		gpChat->SetFindPage(gAllowFindUser, gAllowPageUser);
		gpChat->SetLangFilter(gLanguageFilter);
		return true;
	}
	gINetScreenUpdateEnabled = false;
	if (!gINetDownloadActive && !gINetConnectionError) gUIMgr->QueueMenu(eUICommandJumpToMenu, "NO_ISP_DETECTED", NULL);
	return false;
}

// 0x0040CDE0
void DisconnectFromWestwoodChat(void)
{
	if (gNetPlayerColour > kPlayerColourCount - 1) gNetPlayerColour = 0;
	gDontDoReconnect = false;
	gDisconnectingWOL = true;
	gDisconnectWOLOnLobbyClose = true;
	gDontDoDisconnectInMain = false;
	gINetLobbyAutoJoinPending = false;
	gINetChatSessionActive = false;
	if (gINetScreenUpdateEnabled) {
		FreeTImage(gUILatencyImage);
		gUILatencyImage = NULL;
		for (u1 i = 0; i < kMaxChannelTypes; i++) {
			if (gUIChannelTypeIcons[i]) {
				gChannelIndexes[i] = 0;
				FreeTImage(gUIChannelTypeIcons[i]);
				gUIChannelTypeIcons[i] = NULL;
			}
		}
		DebugLog("Clearing ChannelAndUserLists.\n", 0);
		FlushDebugLog();
		ClearChannelAndUserLists();
		if (gGameEndState != eMainGameEndOnlineServerDisconnected) {
			DebugLog("ChannelLeave.\n", 0);
			FlushDebugLog();
			gpChat->RequestChannelLeave();
			Sleep(1000);
			gpChat->PumpMessages();
			DebugLog("RequestingLogout.\n", 0);
			FlushDebugLog();
			gpChat->RequestLogout();
			while (!gINetDisconnectComplete) {
				gpChat->PumpMessages();
				Sleep(50);
			}
			gINetDisconnectComplete = false;
			while (WaitForMultipleObjects(kINetChatEventCount, gEventHandles, false, 0) == WAIT_TIMEOUT) {
				gpChat->PumpMessages();
				Sleep(50);
			}
			ResetEvent(gEventHandles[eINetChatEventDisconnected]);
		}
		DebugLog("ShutDownChat.\n", 0);
		FlushDebugLog();
		ShutDownChat();
	}
	for (u4 i = 0; i < kINetChatEventCount; i++) CloseHandle(gEventHandles[i]);
	gINetScreenUpdateEnabled = false;
	DebugLog("DisconnectFromLadderServer.\n", 0);
	FlushDebugLog();
	ShutdownNetUtilSink(0);
	DebugLog("Disconnect Finished.\n", 0);
	FlushDebugLog();
}

// 0x0040CFC0
void ProcessWOLAPIMessages(void)
{
#if DUNE_PATCH > 102
	if (gUIMgr && gUIMgr->fInputBlocked) return;
#endif
	if (gpChat) {
		if (!gInsideWOLCallback) {
			gpChat->PumpMessages();
		} else {
			DebugFatal("ProcessWOLAPIMessages()", "Am inside Chat OnCallBack function!!");
		}
		if (gGameState == GameStateBriefing && !gINetDownloadActive) {
			if (gViewingType == eViewingTop && IsCurrentlyShown("INETLOBBY")) {
				CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
				CListBox *list = gUIMgr->FindListBox("WOLlist", menu);
				if (list && !list->GetfEntryCount()) RefreshINetLobbyList(false, true);
#if DUNE_PATCH > 102
			} else if (gViewingType == eViewingOfficialChatChannels && IsCurrentlyShown("INETLOBBY")) {
				CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
				CListBox *list = gUIMgr->FindListBox("WOLlist", menu);
				if (list && list->GetfEntryCount() <= 1) RefreshINetLobbyList(false, true);
#endif
			}
			if (gViewingType == gViewingTypeBackup && abs(GetTickCount() - gINetViewRefreshReferenceTick) > kINetViewRefreshIntervalMs) {
				gINetViewRefreshReferenceTick = GetTickCount();
				if (gINetChannelViewLevel != eINetChannelViewClientGame && gINetChannelViewLevel != eINetChannelViewHostGame) {
					gINetChannelListWaitEnabled = false;
					if (gViewingType == eViewingOfficialChatChannels) gGotOfficialChatChannels = false;
					RefreshINetLobbyList(false, true);
					gINetChannelListWaitEnabled = true;
				}
			}
			if (gDoLeaveCheck && abs(GetTickCount() - gLeaveCheckStartTick) > kINetLeaveAnswerTimeoutMs) {
				if (gUIMgr->FindMenu("INETLOBBY")) {
					gDoLeaveCheck = false;
					gLeaveCheckStartTick = 0;
					LeaveINetGame();
				}
			}
			if (gINetChannelViewLevel == eINetChannelViewHostGame && gINetOptionsRequest &&
				abs(GetTickCount() - gINetOptionsRequestTick) > kINetHostInfoIntervalMs) {
				gINetOptionsRequest = false;
				gINetOptionsRequestTick = GetTickCount();
				gpChat->RequestPublicGameOptions(GenerateINetHostInfo());
			}
		}
	}
	if (gpDownload) {
		if (!gInsideWOLCallback) gpDownload->PumpMessages();
		else DebugFatal("ProcessWOLAPIMessages()", "Am inside Download OnCallBack function!!");
	}
	if (gpNetUtil) {
		if (!gInsideWOLCallback) gpNetUtil->PumpMessages();
		else DebugFatal("ProcessWOLAPIMessages()", "Am inside NetUtil OnCallBack function!!");
	}
}

// NO_OUT_OF_LINE_COUNTERPART
void FORCE_STRING_POS_WCHAT(ch *a)
{
	strcpy(a, "Scores");
}

// 0x0040D230
bf SetupNetUtilSink(void)
{
	if (gpNetUtil == NULL) {
		CoCreateInstance(CLSID_NetUtil, NULL, CLSCTX_INPROC_SERVER, IID_INetUtil, (void**)&gpNetUtil);
		CComObject<CNetUtilEventSink>::CreateInstance(&gpNetUtilSink);
		AtlAdvise(gpNetUtil, gpNetUtilSink->GetUnknown(), IID_INetUtilEvent, &g_dwNetUtilAdvise);
	}
	return true;
}

// 0x0040D290
void ShutdownNetUtilSink(s4)
{
	if (gpNetUtil != NULL) {
		AtlUnadvise(gpNetUtil, IID_INetUtilEvent, g_dwNetUtilAdvise);
		gpNetUtil->Release();
		gpNetUtil = NULL;
	}
}

// 0x0040D2D0
bf SendLadderData(const ch *unusedReportName)
{
	PacketClass packet(kWOLLadderReportPacketId);
	ch playerField[6];
	ch house[20];
	ch addressField[20];
	ch endStatus[100];
	ch mapKey[52];
	ch map[100];
	ch settings[100];
	ch ping[200];
	ch address[200];
	ch player[2000];
	ch score[1000];
	u1 index;
	packet.Add_Field("GMID", (long)gINetGameID);
	packet.Add_Field("TRNY", gTournamentGame);
	bf sideFix = true;
	if (!gSideId) sideFix = false;
	packet.Add_Field(new FieldClass("SDFX", sideFix));
	for (u1 addressIndex = 0; addressIndex < gTotalPlayers; addressIndex++) {
		u4 ip = gINetPlayerState[addressIndex].ip;
		sprintf(address, "%d.%d.%d.%d", ip & kIPv4OctetMask, (ip >> kIPv4SecondOctetShift) & kIPv4OctetMask, (ip >> kIPv4ThirdOctetShift) & kIPv4OctetMask, ip >> kIPv4FourthOctetShift);
		sprintf(addressField, "IPA%d", addressIndex);
		packet.Add_Field(addressField, address);
	}
	player[0] = 0;
	for (index = 0; index < gTotalPlayers; index++) {
		sprintf(playerField, "PL_%d", index);
		switch (gOrderQueue[index].houseId) {
		case eScoreHouseAtreides:
			strcpy(house, GetTextString(GetTextID("Atreides"), true));
			break;
		case eScoreHouseHarkonnen:
			strcpy(house, GetTextString(GetTextID("Harkonnen"), true));
			break;
		case eScoreHouseOrdos:
			strcpy(house, GetTextString(GetTextID("Ordos"), true));
			break;
		}
		sprintf(player, "%s/%s/%d/%d", gScorePlayerNames[index], house, gOrderQueue[index].colourId, gOrderQueue[index].handicap);
		if (gTournamentGame) {
#if DUNE_PATCH <= 102
			bf connected = gINetPlayerPingCounters[index] == kINetTournamentPingAttempts;
			if (connected) {
#else
			if (gINetPlayerPingCounters[index] == kINetTournamentPingAttempts && gGameEndState != eMainGameEndConnectionLost) {
#endif
				strcat(player, "/CONNECTION_ALIVE");
			} else {
				strcat(player, "/CONNECTION_LOST");
				sprintf(ping, " %d/5 SUCCESSFUL PINGS %d/5 SUCCESSFUL SERVER PINGS",
					gINetPlayerPingCounters[index], gINetServerPingCount.lowByte);
				strcat(player, ping);
			}
		}
#if DUNE_PATCH > 102
		u1 flags = gPlayerCheatReportFlags[index];
		if (flags) {
			strcat(player, "/CHEATED");
			if (flags & CHEATREPORTFLAGS_SHROUDOFF) strcat(player, ":SHROUD_OFF");
			if (flags & CHEATREPORTFLAGS_INSTANTBUILD) strcat(player, ":INSTANT_BUILD");
			if (flags & CHEATREPORTFLAGS_FREECASH) strcat(player, ":FREE_CASH");
		}
#endif
		packet.Add_Field(playerField, player);
	}
	sprintf(settings, "Worms %d Crates %d Credits %d Techlevel %d", gNetWorms, gNetCrates, gNetStartingCredits, gNetTechLevel);
	packet.Add_Field("GSET", settings);
	sprintf(mapKey, "map_%s", gNetMap);
	sprintf(map, "MAP:%s", GetTextString(GetTextID(mapKey), true));
	packet.Add_Field("GMAP", map);
#if DUNE_PATCH > 102
	if (gLocalDrawOffered && gRemoteDrawOffered) gGameEndState = eMainGameEndDraw;
#endif
	switch (gGameEndState) {
	case eMainGameEndNormally:
		sprintf(endStatus, "END_STATUS : ENDED NORMALLY");
		break;
	case eMainGameEndLocalSurrender:
		sprintf(endStatus, "END_STATUS : I SURRENDERED");
		break;
	case eMainGameEndOpponentSurrender:
		sprintf(endStatus, "END_STATUS : OPPONENT SURRENDERED");
		break;
	case eMainGameEndOutOfSync:
		sprintf(endStatus, "END_STATUS : OUT OF SYNC");
		break;
	case eMainGameEndConnectionLost:
		sprintf(endStatus, "END_STATUS : CONNECTION LOST");
		break;
	case eMainGameEndOnlineServerDisconnected:
	case eMainGameEndWash:
		sprintf(endStatus, "END_STATUS : WASH GAME");
		break;
#if DUNE_PATCH > 102
	case eMainGameEndDraw:
		sprintf(endStatus, "END_STATUS : DRAW GAME");
		break;
#endif
	case eMainGameEndUnset:
		sprintf(endStatus, "END_STATUS : UNKNOWN END STATE");
		DebugFatal("SendLadderData", "Unknown game end state");
		break;
	}
	packet.Add_Field("GEND", endStatus);
	FillScorescreenData();
	score[0] = 0;
	for (index = 0; index < gTotalPlayers; index++) {
		sprintf(playerField, "SCR%d", index);
		u1 place = gDeadOrder[index] == 0xFF;
		if (!gTournamentGame) {
			place = 0;
			for (u4 other = 0; other < gTotalPlayers; other++) {
				if (other != index && gDeadOrder[other] > gDeadOrder[index]) place++;
			}
#if DUNE_PATCH > 102
		} else {
			place = gBuildingsExist[index] || gUnitsExist[index];
			u1 last;
			if (gDeadOrder[index] == 0xFF) last = 1;
			else last = 0;
			if (last != place) {
				debugprint("Warning - Finishing place does not match up\ngDeadOrder[n]!=gBuildingsExist[n] and gUnitsExist[n]");
			}
#endif
		}
		sprintf(score, "%d/%d/%d/%d/%d/%d/%d/%d", place, gScoreData[index].buildingsBuilt, gScoreData[index].buildingsLost,
			gScoreData[index].buildingsDestroyed, gScoreData[index].unitsBuilt, gScoreData[index].unitsLost,
			gScoreData[index].unitsKilled, gScoreData[index].harvested);
		packet.Add_Field(playerField, score);
	}
	unsigned long seconds = abs(gGameEndTime - gMainGameStartTime) / 1000;
	packet.Add_Field("TIME", seconds);
	s4 packetSize;
	ch *ladderPacket = packet.Create_Comms_Packet(packetSize);
	if (gpNetUtil->RequestGameresSend(gWOLGameServerHost, gWOLGameServerPort, (u1 *)ladderPacket, packetSize) != S_OK) {
		ShowErrorMessage("SendLadderData: NETUTIL_E_ERROR");
	}
	/// #BUG Create_Comms_Packet allocates an array, but this uses scalar delete.
	delete ladderPacket;
	for (s4 i = 0; i < kLadderSendPollCount; i++) {
		Sleep(kLadderSendPollMs);
		gpNetUtil->PumpMessages();
	}
	return true;
}

// 0x0040DC20
void JoinINetChannel(const ch *name)
{
	bf noSelection = true;
	ch number[12];
	ch message[600];
	CListBox *list = gUIMgr->FindListBox(name, NULL);
	if (list && list->GetfSelectedEntry() > 1 && gViewingType == eViewingTop) {
		switch (list->GetfSelectedEntry()) {
		case 2:
			strcpy(gLastMadeChannelName, "O_CHAT");
			gViewingTypeBackup = eViewingOfficialChatChannels;
#if DUNE_PATCH <= 102
			RefreshINetChannelList(eINetChannelListOfficialChat, 1);
			gAutopingEnabled = false;
#else
			gAutopingEnabled = false;
			RefreshINetChannelList(eINetChannelListOfficialChat, 1);
#endif
			noSelection = false;
			break;
		case 3:
			strcpy(gLastMadeChannelName, "CHAT");
#if DUNE_PATCH <= 102
			RefreshINetChannelList(eWOLChannelChat, 1);
			gViewingTypeBackup = eViewingUserChatChannels;
			gAutopingEnabled = false;
#else
			gAutopingEnabled = false;
			RefreshINetChannelList(eWOLChannelChat, 1);
			gViewingTypeBackup = eViewingUserChatChannels;
#endif
			SetINetAwaitingResponse(eINetResponseListRefresh);
			noSelection = false;
			break;
		case 4:
			SetINetChannelListHeading(GetTextString(GetTextID("GameTypes"), true));
			itoa(gChannelTypeCount + 1, number, 10);
			SetINetChannelListCountText(number);
			EmptyList(list);
			gUIMgr->EnterText(list, "BackALevel");
			gUIMgr->EnterText(list, "Dune2000Lobbies");
			for (s4 i = 0; i < gChannelTypeCount; i++) list->AddEntry(gChannelNames[i], 0, 0);
			gAutopingEnabled = false;
			gViewingType = gViewingTypeBackup = eViewingGameTypes;
			noSelection = false;
			break;
		}
	}
	if (list && list->GetfSelectedEntry() > 1) {
		if (gViewingType == eViewingLobbies) {
			strcpy(gLastMadeChannelName, list->GetEntryString(list->GetfSelectedEntry() - 2));
			gpChat->RequestChannelLeave();
#if DUNE_PATCH <= 102
			gpChat->RequestChannelJoin(gLobbyChannels[list->GetfSelectedEntry() - 2]);
			RefreshINetChannelList(eWOLChannelDuneGame, 1);
			DisableHostButtons();
			gAutopingEnabled = false;
#else
			JoinLobby(gLobbyChannels[list->GetfSelectedEntry() - 2]);
			DisableHostButtons();
#endif
			gLobbyChannelNumber = GetDuneLobbyNumber((ch *)gLobbyChannels[list->GetfSelectedEntry() - 2]->name);
			SetINetAwaitingResponse(eINetResponseChannelJoin);
			noSelection = false;
		} else if (gViewingType == eViewingUserChatChannels || gViewingType == eViewingOfficialChatChannels) {
			Channel channel;
			gpChat->RequestChannelLeave();
#if DUNE_PATCH > 102
			InitChannel(&channel, eWOLChannelChat, 0);
			channel.key[0] = 0;
#endif
			strcpy((ch *)channel.name, list->GetEntryString(list->GetfSelectedEntry() - 1));
			gpChat->RequestChannelJoin(&channel);
#if DUNE_PATCH > 102
			debugprint("Joining chat channel");
#endif
			DisableHostButtons();
			gAutopingEnabled = false;
			SetINetAwaitingResponse(eINetResponseChannelJoin);
			noSelection = false;
		} else if (gViewingType == eViewingDuneGameChannels) {
			if (gSpawnedGame) {
				gUIMgr->QueueMenu(eUICommandJumpToMenu, "CD_REQUIRED", NULL);
			} else {
				u2 entry = list->GetfSelectedEntry();
				if ((s4)gGameChannelCount >= entry - 1) {
					Channel *selected = gGameChannels[entry - 2];
					if (gGameChannels[list->GetfSelectedEntry() - 2]->currentUsers == selected->maxUsers) {
						ShowINetText("GameIsFull", message);
					} else if (selected->flags & CHAN_MODE_KEY) {
						gLastJoinedChannel = *selected;
						gUIMgr->QueueMenu(eUICommandJumpToMenu, "JOINGAME", NULL);
					} else {
						gpChat->RequestChannelLeave();
						gAutopingEnabled = false;
						DisableHostButtons();
						gpChat->RequestChannelJoin(gGameChannels[list->GetfSelectedEntry() - 2]);
#if DUNE_PATCH > 102
						debugprint("Joining game channel");
#endif
						SetINetAwaitingResponse(eINetResponseGameJoin);
						list->Clear();
					}
				}
				noSelection = false;
			}
		} else if (gViewingType == eViewingOtherGameChannels) {
			gUIMgr->QueueMenu(eUICommandJumpToMenu, "LAUNCH_GAME", NULL);
			noSelection = false;
		} else if (gViewingType == eViewingGameTypes) {
			if (list->GetfSelectedEntry() == 2) {
				gViewingTypeBackup = eViewingLobbies;
#if DUNE_PATCH <= 102
				RefreshINetChannelList(eINetChannelListDuneLobbies, 1);
				gAutopingEnabled = false;
#else
				gAutopingEnabled = false;
				RefreshINetChannelList(eINetChannelListDuneLobbies, 1);
#endif
				SetINetAwaitingResponse(eINetResponseListRefresh);
			} else if (list->GetfSelectedEntry() - 2 <= gChannelTypeCount) {
				s4 type = list->GetfSelectedEntry() - kFirstChannelTypeEntry;
				RefreshINetChannelList(gChannelIndexes[type], 1);
				gSelectedChannelType = type;
				gViewingTypeBackup = eViewingOtherGameChannels;
				SetINetAwaitingResponse(eINetResponseListRefresh);
			}
			noSelection = false;
		} else if (gViewingType == eViewingChannel) {
			if (gINetChannelViewLevel) {
				if (gSpawnedGame) {
					gUIMgr->QueueMenu(eUICommandJumpToMenu, "CD_REQUIRED", NULL);
				} else {
					Channel *selected = gGameChannels[list->GetfSelectedEntry() - 2];
					if (selected->currentUsers == selected->maxUsers) {
						ShowINetText("GameIsFull", message);
					} else if (selected->flags & CHAN_MODE_KEY) {
						gpChat->RequestChannelLeave();
						gAutopingEnabled = false;
						gLastJoinedChannel = *selected;
						gUIMgr->QueueMenu(eUICommandJumpToMenu, "JOINGAME", NULL);
					} else {
						gpChat->RequestChannelLeave();
						gINetChannelViewLevel = eINetChannelViewNone;
						gpChat->RequestChannelJoin(selected);
						SetINetAwaitingResponse(eINetResponseGameJoin);
#if DUNE_PATCH > 102
						debugprint("Joining game channel");
#endif
						DisableHostButtons();
						list->Clear();
					}
				}
			}
			noSelection = false;
		}
	}
	if (noSelection) {
		ShowINetText("NoChannelSelected", message);
	}
}

// 0x0040E290
void JoinPrivateGame(const ch *name)
{
#if DUNE_PATCH <= 102
	gpChat->RequestChannelLeave();
#endif
	if (gINetSetupForJoin) {
		Channel channel;
		ch key[100];
		gINetSetupForJoin = false;
		CEditBox *edit = gUIMgr->FindEditBox(name, NULL);
		if (!strlen(edit->GetfText())) return;
#if DUNE_PATCH > 102
		gpChat->RequestChannelLeave();
#endif
		GetLowerText(edit, key);
		InitChannel(&channel, eWOLChannelDuneGame, CHAN_MODE_KEY);
		strcpy((ch *)channel.name, (const ch *)gINetFindUserChannel.name);
		strcpy((ch *)channel.key, key);
		gpChat->RequestChannelJoin(&channel);
	} else {
		Channel channel;
		ch key[100];
		CEditBox *edit = gUIMgr->FindEditBox(name, NULL);
		if (!strlen(edit->GetfText())) return;
#if DUNE_PATCH > 102
		gpChat->RequestChannelLeave();
#endif
		GetLowerText(edit, key);
		InitChannel(&channel, eWOLChannelDuneGame, CHAN_MODE_KEY);
		strcpy((ch *)channel.name, (const ch *)gLastJoinedChannel.name);
		strcpy((ch *)channel.key, key);
		gpChat->RequestChannelJoin(&channel);
	}
#if DUNE_PATCH > 102
	debugprint("Joining game channel");
#endif
	SetINetAwaitingResponse(eINetResponseGameJoin);
}

// 0x0040E5B0
void CreateGameChannel(const ch *name)
{
	CEditBox *edit;
	Channel channel;
	ch key[100];
#if DUNE_PATCH > 102
	if (gPrivateGame) {
		edit = gUIMgr->FindEditBox(name, NULL);
		if (!edit || !strlen(edit->GetfText())) return;
	}
#endif
	bf valid = true;
	gpChat->RequestChannelLeave();
#if DUNE_PATCH <= 102
	gpChat->RequestChannelLeave();
#endif
	channel.maxUsers = gMaxPlayers;
	gINetChannelViewLevel = eINetChannelViewNone;
	gAutopingEnabled = false;
	channel.type = eWOLChannelDuneGame;
	channel.topic[0] = 0;
	channel.location[0] = 0;
	channel.minUsers = 2;
	channel.official = 1;
	channel.hidden = 0;
	channel.exInfo[0] = 0;
	channel.flags = 0;
	channel.reserved = gLobbyChannelNumber;
	if (gTournamentGame) {
		gNetUnitCount = kDefaultNetUnitCount;
		gNetTechLevel = kDefaultNetTechLevel;
		gNetStartingCredits = kDefaultNetStartingCredits;
		gNetAIPlayers = 0;
		gNetCrates = false;
		gNetWorms = eNetWormOff;
		gNetPlayerHandicap = ePlayerHandicapNormal;
		channel.tournament = 1;
		channel.maxUsers = kTournamentPlayers;
	} else {
		channel.tournament = 0;
	}
	if (gPrivateGame) {
		channel.flags = CHAN_MODE_KEY;
		sprintf((ch *)channel.name, "%s's_%s", gLoginName, GetTextString(GetTextID("Game"), true));
		edit = gUIMgr->FindEditBox(name, NULL);
		if (edit && strlen(edit->GetfText())) {
			GetLowerText(edit, key);
			strcpy((ch *)channel.key, key);
			valid = true;
#if DUNE_PATCH > 102
			strcpy(gINetGamePassword, key);
#endif
		} else {
			valid = false;
		}
	} else {
		channel.key[0] = 0;
		sprintf((ch *)channel.name, "%s's_%s", gLoginName, GetTextString(GetTextID("Game"), true));
#if DUNE_PATCH > 102
		gINetGamePassword[0] = 0;
#endif
	}
	if (valid) {
#if DUNE_PATCH > 102
		if (!strnicmp((const ch *)channel.name, kDuneLobbyNamePrefix, kDuneLobbyNamePrefixLength)) debugprint("Illegal name for game channel");
		gpChat->StopAutoping();
#endif
		gpChat->RequestChannelCreate(&channel);
#if DUNE_PATCH > 102
		ch text[200];
		sprintf(text, "Creating game channel %s", channel.name);
		debugprint(text);
#endif
		SetINetAwaitingResponse(eINetResponseGameCreation);
#if DUNE_PATCH > 102
		gINetGameChannelCreated = true;
#endif
	}
}

// 0x0040E8D0
void CreateChatChannel(const ch *name)
{
	Channel channel;
	CEditBox *edit = gUIMgr->FindEditBox(name, NULL);
	if (!edit || !strlen(edit->GetfText())) return;
	gpChat->RequestChannelLeave();
	strcpy((ch *)channel.name, edit->GetfText());
	channel.type = eWOLChannelChat;
	channel.topic[0] = 0;
	channel.location[0] = 0;
	channel.key[0] = 0;
	channel.minUsers = 2;
	channel.maxUsers = kINetChatChannelMaxUsers;
	channel.hidden = 0;
	channel.exInfo[0] = 0;
#if DUNE_PATCH > 102
	if (!strnicmp((const ch *)channel.name, kDuneLobbyNamePrefix, kDuneLobbyNamePrefixLength)) debugprint("Illegal name for chat channel");
#endif
	/// #DECOMP The chat channel request leaves tournament and flags uninitialised.
	gpChat->RequestChannelCreate(&channel);
#if DUNE_PATCH > 102
	debugprint("Creating chat channel");
#endif
	gUIMgr->QueueMenu(eUICommandBackMenu, "", NULL);
	SetINetAwaitingResponse(eINetResponseChatCreation);
}

// 0x0040E9E0
void LeaveINetChannel(bf joinLobby)
{
	if (!gpChat) return;
	gINetKickButtons = false;
	if (gGameState != GameStateBriefing) {
		gpChat->RequestChannelLeave();
		return;
	}
	LeaveINetChannelAndClearLists();
	gINetChannelViewLevel = eINetChannelViewNone;
	ResetINetPlayers();
	DisableHostButtons();
	gINetScreenRefreshPending = true;
	if (gUIMgr->FindMenu("INETLOBBY")) {
		CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
		CListBox *list = gUIMgr->FindListBox("WOLlist", menu);
		ClearList(list);
		list = gUIMgr->FindListBox("userWOLlist", menu);
		ClearList(list);
	}
	if (joinLobby) {
		ReturnToLobby();
	} else {
		gViewingTypeBackup = gViewingType = eViewingTop;
		RefreshINetChannelList(eINetChannelListTop, 1);
	}
}

// 0x0040EB30
void RefreshINetUserList(const ch *name)
{
	if (gUIMgr->FindMenu("INETLOBBY")) {
		CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
		CListBox *list = gUIMgr->FindListBox(name, menu);
		if (list && list->GetfSelectedEntry() > 0) {
			Channel channel;
			strcpy((ch *)channel.name, list->GetEntryString(list->GetfSelectedEntry() - 1));
			RefreshINetUserList(&channel);
			return;
		}
		if (list && list->GetfEntryCount() > 0) {
			Channel channel;
			strcpy((ch *)channel.name, list->GetEntryString(0));
			RefreshINetUserList(&channel);
		}
	}
}

// 0x0040EC20
void RequestChatChannels(void)
{
	RefreshINetChannelList(eWOLChannelChat, 1);
}

// 0x0040EC30
void RequestGameChannels(void)
{
	RefreshINetChannelList(eWOLChannelDuneGame, 1);
}

// 0x0040EC40
void SendINetMsgToAll(const ch *editName, const ch *listName, bf action)
{
	if (abs(gINetMessageThrottleTick - GetTickCount()) < kINetMessageThrottleMs) return;
	gINetMessageThrottleTick = GetTickCount();
	CEditBox *edit = gUIMgr->FindEditBox(editName, NULL);
	if (!edit) return;
	if (!strlen(edit->GetfText())) return;
	CListBox *users = NULL;
	CInterface *menu = gUIMgr->FindMenu("HOSTINETGAME");
	if (!menu) menu = gUIMgr->FindMenu("CLIENTINETGAME");
	if (menu) {
		users = gUIMgr->FindListBox("playerList", menu);
	} else {
		menu = gUIMgr->FindMenu("INETLOBBY");
		if (menu) users = gUIMgr->FindListBox("userWOLlist", menu);
	}
	CListBox *list = gUIMgr->FindListBox(listName, menu);
	if (!list) return;
	ch colour[20];
	ch buffer[600];
	User user;
	if (gViewingType == eViewingChannel) {
		if (users && users->GetfMultiSelect()) {
			user.next = NULL;
			bf sent = false;
			if (!strcmp(menu->GetfMenuName(), "INETLOBBY")) {
				if (action) sprintf(buffer, " %s", edit->GetfText());
				else sprintf(buffer, "%s", edit->GetfText());
			} else if (action) {
				sprintf(buffer, " %s", edit->GetfText());
			} else {
				sprintf(buffer, "%d%s", gNetPlayerColour, edit->GetfText());
			}
			for (u2 i = 0; i < users->GetfEntryCount(); i++) {
				if (users->GetEntrySelected(i)) {
					strcpy((ch *)user.name, users->GetEntryString(i));
					if (action) gpChat->RequestPrivateAction(&user, buffer);
					else gpChat->RequestPrivateMessage(&user, buffer);
					sent = true;
				}
			}
			if (sent) {
				for (i = 0; i < users->GetfEntryCount(); i++) {
					if (!users->GetEntrySelected(i)) {
						if (!strcmp(users->GetEntryString(i), gLoginName)) {
							strcpy((ch *)user.name, users->GetEntryString(i));
							if (action) gpChat->RequestPrivateAction(&user, buffer);
							else gpChat->RequestPrivateMessage(&user, buffer);
						}
					}
				}
			}
			if (!sent) {
				if (action) {
					gpChat->RequestPublicAction(buffer);
					strcpy(colour, "ActionColour");
				} else {
					gpChat->RequestPublicMessage(buffer);
					sprintf(colour, "NetColour%d", gNetPlayerColour);
				}
				if (action) sprintf(buffer, "%s %s", gLoginName, edit->GetfText());
				else sprintf(buffer, "%s : %s", gLoginName, edit->GetfText());
				if (!strcmp(menu->GetfMenuName(), "INETLOBBY")) {
					if (action) list->SetEntry(buffer, GetColourID(colour), 0);
					else list->SetEntry(buffer, 0, 0);
				} else list->SetEntry(buffer, GetColourID(colour), 0);
				list->SetFirstVisible(list->GetfEntryCount());
			}
		}
	} else {
		if (!strcmp(menu->GetfMenuName(), "INETLOBBY")) {
			if (action) sprintf(buffer, " %s", edit->GetfText());
			else sprintf(buffer, "%s", edit->GetfText());
		} else if (action) {
			sprintf(buffer, " %s", edit->GetfText());
		} else {
			sprintf(buffer, "%d%s", gNetPlayerColour, edit->GetfText());
		}
		if (action) gpChat->RequestPublicAction(buffer);
		else gpChat->RequestPublicMessage(buffer);
		if (action) {
			sprintf(buffer, "%s %s", gLoginName, edit->GetfText());
			strcpy(colour, "ActionColour");
		} else {
			sprintf(buffer, "%s : %s", gLoginName, edit->GetfText());
			sprintf(colour, "NetColour%d", gNetPlayerColour);
		}
		if (!strcmp(menu->GetfMenuName(), "INETLOBBY")) {
			if (action) list->SetEntry(buffer, GetColourID(colour), 0);
			else list->SetEntry(buffer, 0, 0);
		} else list->SetEntry(buffer, GetColourID(colour), 0);
		list->SetFirstVisible(list->GetfEntryCount());
	}
	edit->SetText("");
}

// 0x0040F460
bf UpdateChannelList(Channel *channels)
{
	u4 i;
	ch prefix[20];
	Channel *channel;
	if (channels) {
		u4 count = 0;
		Channel *list = channels;
		while (channels) {
			channels = channels->next;
			count++;
		}
		if (gViewingTypeBackup == eViewingLobbies && !list->type) {
			channel = list;
			for (i = 0; i < gLobbyChannelCount; i++) delete gLobbyChannels[i];
			if (gLobbyChannels) MemoryFree(gLobbyChannels);
			gLobbyChannels = NULL;
			sprintf(prefix, "Lob_%d_", eWOLChannelDuneGame);
			gLobbyChannelCount = 0;
			if (count > 0) {
				/// #BUG Only one pointer fits. The second matching lobby writes past the allocation.
				gLobbyChannels = (Channel **)MemoryAlloc(4, "UpdateChannelList() : gLobbyChannels");
				while (channel) {
					if (!strnicmp((const ch *)channel->name, prefix, strlen(prefix))) {
						gLobbyChannels[gLobbyChannelCount] = new Channel;
						*gLobbyChannels[gLobbyChannelCount] = *channel;
						strcpy((ch *)gLobbyChannels[gLobbyChannelCount]->topic, GetDuneLobbyDisplayName((ch *)gLobbyChannels[gLobbyChannelCount]->name));
						strcpy((ch *)gLobbyChannels[gLobbyChannelCount]->key, "zot0blat");
						gLobbyChannelCount++;
					}
					channel = channel->next;
				}
			}
			RefreshINetChannelListBox();
			if (gINetLobbyAutoJoinPending) {
				if (gMainInternetResultsReady) {
					ReturnToLobby();
					gMainInternetResultsReady = false;
					gINetLobbyAutoJoinPending = false;
					return true;
				}
				u4 best = 0;
				bf joined = false;
				u4 minimum = 1000;
				for (u4 i = 0; i < gLobbyChannelCount; i++) {
					if (!strnicmp((const ch *)gLobbyChannels[i]->name, kDuneLobbyNamePrefix, kDuneLobbyNamePrefixLength)) {
						u4 users = gLobbyChannels[i]->currentUsers;
						if (minimum > users) {
							minimum = users;
							best = i;
						}
						if (users < kDuneLobbyFullUserCount) {
							JoinLobby(gLobbyChannels[i]);
							gLobbyChannelNumber = GetDuneLobbyNumber((ch *)gLobbyChannels[i]->name);
							SetINetAwaitingResponse(eINetResponseChannelJoin);
							joined = true;
							break;
						}
					}
				}
				if (!joined) {
					JoinLobby(gLobbyChannels[best]);
					gLobbyChannelNumber = GetDuneLobbyNumber((ch *)gLobbyChannels[best]->name);
					SetINetAwaitingResponse(eINetResponseChannelJoin);
				}
				gINetLobbyAutoJoinPending = false;
				return true;
			}
			if (gINetLobbyRejoinPending) {
				ReturnToLobby();
				gINetLobbyRejoinPending = false;
				return true;
			}
		} else if (!list->type) {
			channel = list;
			for (i = 0; i < gUserChatChannelCount; i++) delete gChatChannels[i];
			if (gChatChannels) MemoryFree(gChatChannels);
			gChatChannels = NULL;
			gUserChatChannelCount = 0;
			if (!gGotOfficialChatChannels) {
				for (i = 0; i < gOfficialChatChannelCount; i++) delete gOfficialChatChannels[i];
				if (gOfficialChatChannels) MemoryFree(gOfficialChatChannels);
				gOfficialChatChannels = NULL;
				gOfficialChatChannelCount = 0;
			}
			sprintf(prefix, "Lob_%d_", eWOLChannelDuneGame);
			if (count > 0) {
				gChatChannels = (Channel **)MemoryAlloc(4 * count, "UpdateChannelList() : gChatChannels");
				if (!gGotOfficialChatChannels) gOfficialChatChannels = (Channel **)MemoryAlloc(4 * count, "UpdateChannelList() : gOfficialChatChannels");
				while (channel) {
					if (strnicmp((const ch *)channel->name, prefix, strlen(prefix))) {
						if (!gGotOfficialChatChannels && channel->official == 1) {
							gOfficialChatChannels[gOfficialChatChannelCount] = new Channel;
							*gOfficialChatChannels[gOfficialChatChannelCount] = *channel;
							gOfficialChatChannelCount++;
						} else if (!channel->official && gViewingTypeBackup == eViewingUserChatChannels) {
							gChatChannels[gUserChatChannelCount] = new Channel;
							*gChatChannels[gUserChatChannelCount] = *channel;
							gUserChatChannelCount++;
						}
					}
					channel = channel->next;
				}
			}
			gGotOfficialChatChannels = true;
			RefreshINetChannelListBox();
			return true;
		} else if (list->type == eWOLChannelLobby || IsDuneLobbyChannel(list)) {
			channel = list;
			for (i = 0; i < gLobbyChannelCount; i++) delete gLobbyChannels[i];
			if (gLobbyChannels) MemoryFree(gLobbyChannels);
			gLobbyChannels = NULL;
			sprintf(prefix, "Lob_%d_", eWOLChannelDuneGame);
			gLobbyChannelCount = 0;
			if (count > 0) {
				/// #BUG Only one pointer fits. The second matching lobby writes past the allocation.
				gLobbyChannels = (Channel **)MemoryAlloc(4, "UpdateChannelList() : gLobbyChannels");
				while (channel) {
					if (!strnicmp((const ch *)channel->name, prefix, strlen(prefix))) {
						gLobbyChannels[gLobbyChannelCount] = new Channel;
						*gLobbyChannels[gLobbyChannelCount] = *channel;
						gLobbyChannelCount++;
					}
					channel = channel->next;
				}
			}
			RefreshINetChannelListBox();
			if (gINetLobbyAutoJoinPending) {
				if (gMainInternetResultsReady) {
					ReturnToLobby();
					gMainInternetResultsReady = false;
					gINetLobbyAutoJoinPending = false;
					return false;
				}
				u4 best = 0;
				bf joined = false;
				u4 minimum = 1000;
				for (u4 i = 0; i < gLobbyChannelCount; i++) {
					if (!strnicmp((const ch *)gLobbyChannels[i]->name, kDuneLobbyNamePrefix, kDuneLobbyNamePrefixLength)) {
						u4 users = gLobbyChannels[i]->currentUsers;
						if (minimum > users) {
							minimum = users;
							best = i;
						}
						if (users < kDuneLobbyFullUserCount) {
							JoinLobby(gLobbyChannels[i]);
							gLobbyChannelNumber = GetDuneLobbyNumber((ch *)gLobbyChannels[i]->name);
							SetINetAwaitingResponse(eINetResponseChannelJoin);
							joined = true;
							break;
						}
					}
				}
				if (!joined) {
					JoinLobby(gLobbyChannels[best]);
					gLobbyChannelNumber = GetDuneLobbyNumber((ch *)gLobbyChannels[best]->name);
					SetINetAwaitingResponse(eINetResponseChannelJoin);
				}
				gINetLobbyAutoJoinPending = false;
			}
			return false;
		} else {
			bf requestLobbies = false;
			channel = list;
			for (i = 0; i < gGameChannelCount; i++) delete gGameChannels[i];
			if (gGameChannels) MemoryFree(gGameChannels);
			gGameChannels = NULL;
			gGameChannelCount = 0;
			if (count > 0) {
				gGameChannels = (Channel **)MemoryAlloc(4 * count, "UpdateChannelList() : gGameChannels");
				while (channel) {
#if DUNE_PATCH <= 102
					ch message[100];
					sprintf(message, "Game channel %s\n", channel->name);
					OutputDebugString(message);
					if (channel->flags & CHAN_MODE_PRIVATE) {
						sprintf(message, "flag PRIVATE\n");
						OutputDebugString(message);
					}
					if (channel->flags & CHAN_MODE_SECRET) {
						sprintf(message, "flag SECRET\n");
						OutputDebugString(message);
					}
					if (channel->flags & CHAN_MODE_MODERATED) {
						sprintf(message, "flag MODERATED\n");
						OutputDebugString(message);
					}
					if (channel->flags & CHAN_MODE_TOPICLIMIT) {
						sprintf(message, "flag TOPICLIMIT\n");
						OutputDebugString(message);
					}
					if (channel->flags & CHAN_MODE_INVITEONLY) {
						sprintf(message, "flag INVITEONLY\n");
						OutputDebugString(message);
					}
					if (channel->flags & CHAN_MODE_NOPRIVMSGS) {
						sprintf(message, "flag NOPRIVMSGS\n");
						OutputDebugString(message);
					}
					if (channel->flags & CHAN_MODE_KEY) {
						sprintf(message, "flag KEY\n");
						OutputDebugString(message);
					}
					if (channel->flags & CHAN_MODE_BAN) {
						sprintf(message, "flag BAN\n");
						OutputDebugString(message);
					}
					if (channel->flags & CHAN_MODE_LIMIT) {
						sprintf(message, "flag LIMIT\n");
						OutputDebugString(message);
					}
#endif
					if (!channel->maxUsers) requestLobbies = true;
#if DUNE_PATCH <= 102
					if (gShowAllGames || !gAutopingEnabled || channel->reserved == gLobbyChannelNumber) {
#else
					if ((gShowAllGames && gAutopingEnabled) || (gAutopingEnabled && channel->reserved == gLobbyChannelNumber) ||
						gViewingType == eViewingOtherGameChannels) {
#endif
						if (strnicmp(gLoginName, (const ch *)channel->name, strlen(gLoginName))) {
							gGameChannels[gGameChannelCount] = new Channel;
							*gGameChannels[gGameChannelCount] = *channel;
							gGameChannelCount++;
						}
					}
					channel = channel->next;
				}
			}
			RefreshINetChannelListBox();
			if (requestLobbies) RefreshINetLobbyList(false, true);
		}
		return true;
	}
	for (i = 0; i < gUserChatChannelCount; i++) delete gChatChannels[i];
	if (gChatChannels) MemoryFree(gChatChannels);
	gChatChannels = NULL;
	gUserChatChannelCount = 0;
	for (i = 0; i < gGameChannelCount; i++) delete gGameChannels[i];
	if (gGameChannels) MemoryFree(gGameChannels);
	gGameChannels = NULL;
	gGameChannelCount = 0;
	RefreshINetChannelListBox();
	return false;
}

// 0x0040FE50
#if DUNE_PATCH <= 103
void UpdateUserList(User *users, s4 unknown)
#else
void UpdateUserList(User *users)
#endif
{
	u1 defaulted[kINetPlayerSlots];
	TINetPlayerState saved[kINetPlayerSlots];
	ch rankKeys[5000];
	memset(defaulted, 0, sizeof(defaulted));
	if (users) {
		for (u1 player = 0; player < kINetPlayerSlots; player++) {
			strcpy(saved[player].name, gINetPlayerState[player].name);
			saved[player].colour = gINetPlayerState[player].colour;
			saved[player].side = gINetPlayerState[player].side;
			saved[player].handicap = gINetPlayerState[player].handicap;
			saved[player].rank = gINetPlayerState[player].rank;
			gINetPlayerState[player].name[0] = 0;
			gINetPlayerState[player].colour = kINetColourNone;
			gINetPlayerState[player].side = eSideHouseAtreides;
			gINetPlayerState[player].handicap = ePlayerHandicapNormal;
			gINetPlayerState[player].rank = kINetRankUnknown;
		}
		User *first = users;
		u4 count = 0;
		while (users) {
			if (strnicmp((const ch *)users->name, "dunebot", 7)) count++;
			users = users->next;
		}
		users = first;
		if (!strcmp(gLastMadeChannelName, (const ch *)gLastINetChannel.name)) {
			if (!count) {
				for (u4 i = 0; i < gMyChannelUserCount; i++) delete gMyChannelUsers[i];
				if (gMyChannelUsers) {
					MemoryFree(gMyChannelRanks);
					MemoryFree(gMyChannelUsers);
				}
				gMyChannelUsers = NULL;
				gMyChannelRanks = NULL;
			}
			u4 oldCount = gMyChannelUserCount;
			gMyChannelUserCount = 0;
			if (count > 0) {
				User **newUsers = (User **)MemoryAlloc(4 * count, "UpdateUserList(..) : tMyChannelUsers");
				s4 *newRanks = (s4 *)MemoryAlloc(4 * count, "UpdateUserList(..) : tMyChannelRanks");
				for (u2 rank = 0; rank < count; rank++) newRanks[rank] = kINetRankUnknown;
				while (users) {
					if (strnicmp((const ch *)users->name, "dunebot", 7)) {
#if DUNE_PATCH <= 102
						if (gINetChannelViewLevel == eINetChannelViewHostGame || gINetChannelViewLevel == eINetChannelViewClientGame) {
#else
						if (gMyChannelUserCount < kINetPlayerSlots && (gINetChannelViewLevel == eINetChannelViewHostGame || gINetChannelViewLevel == eINetChannelViewClientGame)) {
#endif
							strcpy(gINetPlayerState[gMyChannelUserCount].name, (const ch *)users->name);
							if (users->flags & CHAT_USER_MYSELF) {
								gINetPlayerState[gMyChannelUserCount].colour = gNetPlayerColour;
								gINetPlayerState[gMyChannelUserCount].side = gNetPlayerSide;
								gINetPlayerState[gMyChannelUserCount].handicap = gNetPlayerHandicap;
								gINetPlayerState[gMyChannelUserCount].rank = gINetLocalPlayerRank;
							} else {
								bf found = false;
								for (u4 previous = 0; previous < ARRAY_SIZE(saved); previous++) {
									if (!strcmp(gINetPlayerState[gMyChannelUserCount].name, saved[previous].name)) {
										gINetPlayerState[gMyChannelUserCount].colour = saved[previous].colour;
										gINetPlayerState[gMyChannelUserCount].side = saved[previous].side;
										gINetPlayerState[gMyChannelUserCount].handicap = saved[previous].handicap;
										found = true;
										gINetPlayerState[gMyChannelUserCount].rank = saved[previous].rank;
									}
								}
								if (!found) {
									gINetPlayerState[gMyChannelUserCount].colour = kINetColourNone;
									gINetPlayerState[gMyChannelUserCount].side = eSideHouseAtreides;
									gINetPlayerState[gMyChannelUserCount].handicap = ePlayerHandicapNormal;
									defaulted[gMyChannelUserCount] = 1;
									gINetPlayerState[gMyChannelUserCount].rank = kINetRankUnknown;
								}
							}
						}
						newUsers[gMyChannelUserCount] = new User;
						*newUsers[gMyChannelUserCount] = *users;
						newUsers[gMyChannelUserCount]->next = NULL;
						newRanks[gMyChannelUserCount] = kINetRankUnknown;
						for (u2 old = 0; old < oldCount; old++) {
							if (!strcmpi((const ch *)newUsers[gMyChannelUserCount]->name, (const ch *)gMyChannelUsers[old]->name)) {
								newRanks[gMyChannelUserCount] = gMyChannelRanks[old];
#if DUNE_PATCH <= 102
								if ((gMyChannelUserCount < kINetPlayerSlots && gINetChannelViewLevel == eINetChannelViewHostGame) || gINetChannelViewLevel == eINetChannelViewClientGame)
#else
								if (gMyChannelUserCount < kINetPlayerSlots && (gINetChannelViewLevel == eINetChannelViewHostGame || gINetChannelViewLevel == eINetChannelViewClientGame))
#endif
									gINetPlayerState[gMyChannelUserCount].rank = gMyChannelRanks[old];
								break;
							}
						}
						gMyChannelUserCount++;
					}
					users = users->next;
				}
				if (gMyChannelUsers) {
					MemoryFree(gMyChannelUsers);
					MemoryFree(gMyChannelRanks);
				}
				gMyChannelUsers = newUsers;
				gMyChannelRanks = newRanks;
				if (gINetChannelViewLevel != eINetChannelViewHostGame && gINetChannelViewLevel != eINetChannelViewClientGame) {
					User temporary;
					u4 first;
					u4 next;
					s4 rank;
					for (first = 0; first < gMyChannelUserCount; first++) {
						for (next = first; next < gMyChannelUserCount; next++) {
							if (gMyChannelUsers[next]->flags & CHAT_USER_CHANNELOWNER) {
								temporary = *gMyChannelUsers[first];
								rank = gMyChannelRanks[first];
								*gMyChannelUsers[first] = *gMyChannelUsers[next];
								gMyChannelRanks[first] = gMyChannelRanks[next];
								*gMyChannelUsers[next] = temporary;
								gMyChannelRanks[next] = rank;
							}
						}
					}
					for (first = 0; first < gMyChannelUserCount; first++) {
						for (next = first; next < gMyChannelUserCount; next++) {
							bf sameOwner;
							if (((gMyChannelUsers[first]->flags & CHAT_USER_CHANNELOWNER) && (gMyChannelUsers[next]->flags & CHAT_USER_CHANNELOWNER)) ||
								(!(gMyChannelUsers[first]->flags & CHAT_USER_CHANNELOWNER) && !(gMyChannelUsers[next]->flags & CHAT_USER_CHANNELOWNER))) {
								sameOwner = true;
							} else {
								sameOwner = false;
							}
							if (strcmpi((const ch *)gMyChannelUsers[first]->name, (const ch *)gMyChannelUsers[next]->name) > 0 && sameOwner) {
								temporary = *gMyChannelUsers[first];
								rank = gMyChannelRanks[first];
								*gMyChannelUsers[first] = *gMyChannelUsers[next];
								gMyChannelRanks[first] = gMyChannelRanks[next];
								*gMyChannelUsers[next] = temporary;
								gMyChannelRanks[next] = rank;
							}
						}
					}
				}
#if DUNE_PATCH <= 103
				for (u1 link = 1; link < gMyChannelUserCount; link++) gMyChannelUsers[link - 1]->next = gMyChannelUsers[link];
#else
				for (u4 link = 1; link < gMyChannelUserCount; link++) gMyChannelUsers[link - 1]->next = gMyChannelUsers[link];
#endif
			}
		}
	}
#if DUNE_PATCH <= 102
	if (gINetChannelViewLevel == eINetChannelViewHostGame) {
#else
	if (gINetChannelViewLevel == eINetChannelViewHostGame && gMyChannelUserCount <= kINetPlayerSlots) {
#endif
		for (u1 player = 0; player < gMyChannelUserCount; player++) {
			bf used[kPlayerColourCount];
			InitUsedColours(used);
			u1 previous;
			for (previous = 0; previous < player; previous++) {
				if (gINetPlayerState[previous].colour != kINetColourNone) used[gINetPlayerState[previous].colour] = true;
			}
#if DUNE_PATCH <= 102
			if (used[gINetPlayerState[player].colour] || gINetPlayerState[previous].colour == kINetColourNone) {
#else
			if (gINetPlayerState[previous].colour == kINetColourNone || used[gINetPlayerState[player].colour]) {
				bf allUsed = true;
				for (u1 colour = 0; colour < kPlayerColourCount; colour++) if (!used[colour]) allUsed = false;
				if (allUsed) gINetPlayerState[player].colour = 0;
				else {
#endif
					u1 colour = rand() % kPlayerColourCount;
					while (used[colour]) colour = rand() % kPlayerColourCount;
					gINetPlayerState[player].colour = colour;
#if DUNE_PATCH > 102
				}
#endif
			}
		}
	}
#if DUNE_PATCH <= 103
	{
#else
	if (gINetChannelViewLevel == eINetChannelViewLobby || gINetChannelViewLevel == eINetChannelViewClientGame || gINetChannelViewLevel == eINetChannelViewHostGame) {
#endif
		rankKeys[0] = 0;
		ch count = 0;
		for (u4 i = 0; i < gMyChannelUserCount; i++) {
#if DUNE_PATCH > 102
			if (gMyChannelRanks[i] == kINetRankUnknown) {
#endif
				strcat(rankKeys, (const ch *)gMyChannelUsers[i]->name);
				strcat(rankKeys, ":");
				if (++count == 25) {
					gpNetUtil->RequestLadderList(gWOLLadderServerHost, gWOLLadderServerPort, rankKeys,
#ifdef DUNE_US
						0xE00, -1, 0, 0);
#else
						atol(GetTextString(GetTextID("DUNE2000_GAME_SKU"), true)), -1, 0, 0);
#endif
					rankKeys[0] = 0;
					count = 0;
				}
#if DUNE_PATCH > 102
			}
#endif
		}
		if (count) gpNetUtil->RequestLadderList(gWOLLadderServerHost, gWOLLadderServerPort, rankKeys,
#ifdef DUNE_US
			0xE00, -1, 0, 0);
#else
			atol(GetTextString(GetTextID("DUNE2000_GAME_SKU"), true)), -1, 0, 0);
#endif
	}
	UpdateScreenUsers();
	if (gINetChannelViewLevel == eINetChannelViewHostGame || gINetChannelViewLevel == eINetChannelViewClientGame) {
		bf hostPresent = false;
		for (u4 i = 0; i < gMyChannelUserCount; i++) if (gMyChannelUsers[i]->flags & CHAT_USER_CHANNELOWNER) hostPresent = true;
		if (!hostPresent) {
			LeaveINetGame();
			gDoLeaveCheck = false;
			gLeaveCheckStartTick = 0;
			DisplayInternetMessage(GetTextString(GetTextID("NoHostInGame"), true), true);
			return;
		}
		if (gINetChannelViewLevel == eINetChannelViewHostGame) SendGameOptions("HOST_INFO", NULL);
	}
}

// 0x00410810
void RefreshINetChannelListBox(void)
{
	if (!gUIMgr->FindMenu("INETLOBBY")) return;
	gINetListUpdate = true;
	gINetScreenRefreshPending = true;
	CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
	CListBox *list = gUIMgr->FindListBox("WOLlist", menu);
	if (!list) return;
	s4 savedFirst = list->GetfFirstVisible();
	u4 i;
	EmptyList(list);
	if (gViewingType == eViewingTop) {
		gUIMgr->EnterText(list, "ExitOnline");
		gUIMgr->EnterText(list, "OfficialChatChannels");
		gUIMgr->EnterText(list, "UserChatChannels");
		gUIMgr->EnterText(list, "GameChannels");
		ShowChannelCount(4);
	} else if (gViewingType == eViewingLobbies) {
		if (gViewingTypeBackup == eViewingLobbies) {
			SetINetChannelListHeading(GetTextString(GetTextID("Dune2000Lobbies"), true));
			gUIMgr->EnterText(list, "BackALevel");
			for (i = 0; i < gLobbyChannelCount; i++) list->AddEntry((const ch *)gLobbyChannels[i]->topic, 0, 0);
			ShowChannelCount(gLobbyChannelCount);
		}
	} else if (gViewingType == eViewingUserChatChannels) {
		if (gViewingTypeBackup == eViewingUserChatChannels) {
			gUIMgr->EnterText(list, "BackALevel");
			for (i = 0; i < gUserChatChannelCount; i++) list->AddEntry((const ch *)gChatChannels[i]->name, 0, 0);
			ShowChannelCount(gUserChatChannelCount);
		}
	} else if (gViewingType == eViewingOfficialChatChannels) {
		if (gViewingTypeBackup == eViewingOfficialChatChannels) {
			gUIMgr->EnterText(list, "BackALevel");
			for (i = 0; i < (u4)gOfficialChatChannelCount; i++) list->AddEntry((const ch *)gOfficialChatChannels[i]->name, 0, 0);
			ShowChannelCount(gOfficialChatChannelCount);
		}
	} else if (gViewingType == eViewingDuneGameChannels && gViewingTypeBackup == eViewingDuneGameChannels) {
		gUIMgr->EnterText(list, "BackALevel");
		AddGameChannels(list);
	} else if (gViewingType == eViewingOtherGameChannels && gViewingTypeBackup == eViewingOtherGameChannels) {
		gUIMgr->EnterText(list, "BackALevel");
		AddGameChannels(list);
	} else if (gViewingType == eViewingChannel && gViewingTypeBackup == eViewingChannel) {
		gUIMgr->EnterText(list, "BackALevel");
		if (gINetChannelViewLevel == eINetChannelViewLobby) {
			AddGameChannels(list);
		}
	} else if (gViewingType == eViewingGameTypes && gViewingTypeBackup == eViewingGameTypes) {
		SetINetChannelListHeading(GetTextString(GetTextID("GameTypes"), true));
		ch buffer[12];
		itoa(gChannelTypeCount + 1, buffer, 10);
		SetINetChannelListCountText(buffer);
		EmptyList(list);
		gUIMgr->EnterText(list, "BackALevel");
		gUIMgr->EnterText(list, "Dune2000Lobbies");
		for (s4 i = 0; i < gChannelTypeCount; i++) list->AddEntry(gChannelNames[i], 0, 0);
	}
	list->SetFirstVisible(savedFirst);
}

static inline u4 GetMaxINetAIPlayers(void)
{
	return kMaxGamePlayers - gMyChannelUserCount;
}

static inline const ch *GetChannelUserName(u4 index)
{
	return (const ch *)gMyChannelUsers[index]->name;
}

// 0x00410DB0
void UpdateScreenUsers(void)
{
	CValueBar *bar;
	CListBox *list = NULL;
	CInterface *menu;
	if (gUIMgr->FindMenu("HOSTINETGAME") != NULL) {
		menu = gUIMgr->FindMenu("HOSTINETGAME");
		list = gUIMgr->FindListBox("playerList", menu);
	} else if (gUIMgr->FindMenu("CLIENTINETGAME") != NULL) {
		menu = gUIMgr->FindMenu("CLIENTINETGAME");
		list = gUIMgr->FindListBox("playerList", menu);
	}
	bf lobby = false;
	if (list == NULL && gUIMgr->FindMenu("INETLOBBY") != NULL) {
		lobby = true;
		gINetListUpdate = true;
		gINetScreenRefreshPending = true;
		menu = gUIMgr->FindMenu("INETLOBBY");
		list = gUIMgr->FindListBox("userWOLlist", menu);
		if (gViewingType != eViewingTop) {
			menu = gUIMgr->FindMenu("INETLOBBY");
			CListBox *channels = gUIMgr->FindListBox("WOLlist", menu);
			if (channels != NULL) {
				s4 savedFirst = channels->GetfFirstVisible();
				EmptyList(channels);
				gUIMgr->EnterText(channels, "BackALevel");
				if ((gViewingType == eViewingDuneGameChannels || gViewingType == eViewingOtherGameChannels ||
					gViewingType == eViewingChannel && gINetChannelViewLevel == eINetChannelViewLobby) && gViewingType == gViewingTypeBackup) {
					AddGameChannels(channels);
				}
				channels->SetFirstVisible(savedFirst);
			}
		}
	}
	bf *selected = NULL;
	if (gMyChannelUserCount != 0) {
		selected = (bf *)MemoryAlloc(gMyChannelUserCount, "UpdateScreenUsers() : selected");
		memset(selected, 0, gMyChannelUserCount);
	}
	/// #BUG Leaks selected; so does the return below.
	if (list == NULL) return;
	for (u2 i = 0; i < gMyChannelUserCount; i++) {
		for (u2 j = 0; j < list->GetfEntryCount(); j++) {
			if (!strcmpi(GetChannelUserName(i), list->GetEntryString(j))) {
				if (list->GetfMultiSelect()) {
					if (list->GetEntrySelected(j)) selected[i] = true;
				} else if (list->GetfSelectedEntry() == j) {
					selected[i] = true;
				}
			}
		}
	}
	s4 savedFirst = list->GetfFirstVisible();
	EmptyList(list);
	if (gINetChannelViewLevel == eINetChannelViewNone) return;
	if (gLastINetChannel.name[0]) {
		ch name[100];
		ch myColour[4];
		ch playerColour[4];
		for (u4 i = 0; i < gMyChannelUserCount; i++) {
			strcpy(name, GetChannelUserName(i));
			if ((gMyChannelUsers[i]->flags & CHAT_USER_MYSELF) && !lobby) {
				sprintf(myColour, " %d", gNetPlayerColour);
				list->AddEntry(name, GetColourID(GetPlayerColour(myColour)), gNetPlayerSide);
			} else if (!lobby) {
				sprintf(playerColour, " %d", gINetPlayerState[i].colour);
				list->AddEntry(name, GetColourID(GetPlayerColour(playerColour)), gINetPlayerState[i].side);
			} else {
				list->AddEntry(name, 0, 0);
			}
		}
	}
	for (u2 entry = 0; entry < gMyChannelUserCount; entry++) {
		if (selected[entry]) {
			if (list->GetfMultiSelect()) list->SetEntrySelected(entry, true);
			else list->HandleEntrySelection(entry, false);
		}
	}
	if (selected != NULL) MemoryFree(selected);
	if (gINetChannelViewLevel == eINetChannelViewHostGame && !gTournamentGame) {
		menu = gUIMgr->FindMenu("HOSTINETGAME");
		bar = gUIMgr->FindValueBar("aiBar", menu);
		if (bar != NULL) {
			if (bar->GetfValue() > GetMaxINetAIPlayers()) bar->UpdateValueBar(GetMaxINetAIPlayers());
			bar->SetUpperLimit(GetMaxINetAIPlayers());
			if (gNetAIPlayers > GetMaxINetAIPlayers()) {
				gNetAIPlayers = GetMaxINetAIPlayers();
				ResetINetGameAcceptance();
				SendGameOptions("HOST_INFO", NULL);
			}
		}
	}
	list->SetFirstVisible(savedFirst);
}

// 0x00411580
void ClearChannelAndUserLists(void)
{
	for (u4 i = 0; i < gINetUpdateCount; i++) delete gUpdates[i];
	if (gUpdates) MemoryFree(gUpdates);
	gUpdates = NULL;
	gINetUpdateCount = 0;
	gINetUpdateIndex = 0;
	for (i = 0; i < gLobbyChannelCount; i++) delete gLobbyChannels[i];
	if (gLobbyChannels) MemoryFree(gLobbyChannels);
	gLobbyChannels = NULL;
	gLobbyChannelCount = 0;
	for (i = 0; i < gUserChatChannelCount; i++) delete gChatChannels[i];
	if (gChatChannels) MemoryFree(gChatChannels);
	gChatChannels = NULL;
	gUserChatChannelCount = 0;
	for (i = 0; i < gOfficialChatChannelCount; i++) delete gOfficialChatChannels[i];
	if (gOfficialChatChannels) MemoryFree(gOfficialChatChannels);
	gOfficialChatChannels = NULL;
	gOfficialChatChannelCount = 0;
	for (i = 0; i < gGameChannelCount; i++) delete gGameChannels[i];
	if (gGameChannels) MemoryFree(gGameChannels);
	gGameChannels = NULL;
	gGameChannelCount = 0;
	for (i = 0; i < gMyChannelUserCount; i++) delete gMyChannelUsers[i];
	if (gMyChannelUsers) {
		MemoryFree(gMyChannelRanks);
		MemoryFree(gMyChannelUsers);
	}
	gMyChannelUsers = NULL;
	gMyChannelRanks = NULL;
	gMyChannelUserCount = 0;
}

// 0x00411750
void JumpToChannelScreen(const ch *name)
{
	CListBox *list = gUIMgr->FindListBox(name, NULL);
	ch count[12];
	ch message[600];
	if (list == NULL) {
		return;
	}
	list->SetfRedrawPending(list->NeedsRedrawEachTime());
	if (gViewingType == eViewingTop) {
		switch (list->GetfSelectedEntry()) {
		case 0:
			break;
		case 1:
			BackView();
			break;
		case 2:
			gViewingTypeBackup = eViewingOfficialChatChannels;
			strcpy(gLastMadeChannelName, "O_CHAT");
#if DUNE_PATCH <= 102
			RefreshINetChannelList(eINetChannelListOfficialChat, 1);
			gAutopingEnabled = false;
#else
			gAutopingEnabled = false;
			RefreshINetChannelList(eINetChannelListOfficialChat, 1);
#endif
			break;
		case 3:
#if DUNE_PATCH <= 102
			strcpy(gLastMadeChannelName, "CHAT");
			RefreshINetChannelList(eWOLChannelChat, 1);
			gViewingTypeBackup = eViewingUserChatChannels;
			gAutopingEnabled = false;
#else
			gAutopingEnabled = false;
			strcpy(gLastMadeChannelName, "CHAT");
			RefreshINetChannelList(eWOLChannelChat, 1);
			gViewingTypeBackup = eViewingUserChatChannels;
#endif
			SetINetAwaitingResponse(eINetResponseListRefresh);
			break;
		case 4:
			SetINetChannelListHeading(GetTextString(GetTextID("GameTypes"), true));
			itoa(gChannelTypeCount + 1, count, 10);
			SetINetChannelListCountText(count);
			EmptyList(list);
			gUIMgr->EnterText(list, "BackALevel");
			gUIMgr->EnterText(list, "Dune2000Lobbies");
			for (s4 index = 0; index < gChannelTypeCount; index++) {
				list->AddEntry(gChannelNames[index], 0, 0);
			}
			gAutopingEnabled = false;
			gViewingType = gViewingTypeBackup = eViewingGameTypes;
			break;
		}
		return;
	}
	if (gViewingType == eViewingLobbies) {
		gAutopingEnabled = false;
		if (list->GetfSelectedEntry() == 1) {
			BackView();
		} else if (list->GetfSelectedEntry() > 1) {
			strcpy(gLastMadeChannelName, list->GetEntryString(list->GetfSelectedEntry() - 2));
			gpChat->RequestChannelLeave();
			JoinLobby(gLobbyChannels[list->GetfSelectedEntry() - 2]);
			gLobbyChannelNumber = GetDuneLobbyNumber((ch *)gLobbyChannels[list->GetfSelectedEntry() - 2]->name);
			SetINetAwaitingResponse(eINetResponseChannelJoin);
			DisableHostButtons();
		}
		return;
	}
	if (gViewingType == eViewingUserChatChannels || gViewingType == eViewingOfficialChatChannels) {
		gAutopingEnabled = false;
		if (list->GetfSelectedEntry() == 1) {
			BackView();
		} else if (list->GetfSelectedEntry() > 1) {
			strcpy(gLastMadeChannelName, list->GetEntryString(list->GetfSelectedEntry() - 1));
			Channel chatChannel;
#if DUNE_PATCH > 102
			InitChannel(&chatChannel, eWOLChannelChat, 0);
			chatChannel.key[0] = 0;
#endif
			strcpy((ch *)chatChannel.name, gLastMadeChannelName);
#if DUNE_PATCH <= 102
			chatChannel.type = eWOLChannelChat;
#endif
			gpChat->RequestChannelLeave();
			gpChat->RequestChannelJoin(&chatChannel);
#if DUNE_PATCH > 102
			debugprint("Joining chat channel");
#endif
			SetINetAwaitingResponse(eINetResponseChannelJoin);
			DisableHostButtons();
		}
		return;
	}
	if (gViewingType == eViewingOtherGameChannels) {
		gAutopingEnabled = false;
		if (list->GetfSelectedEntry() == 1) {
			BackView();
		} else if (list->GetfSelectedEntry() > 1) {
			gUIMgr->QueueMenu(eUICommandJumpToMenu, "LAUNCH_GAME", NULL);
		}
		return;
	}
	if (gViewingType == eViewingDuneGameChannels) {
		gAutopingEnabled = false;
		if (list->GetfSelectedEntry() == 1) {
			BackView();
			return;
		}
		if (list->GetfSelectedEntry() <= 1) {
			return;
		}
		if (gSpawnedGame) {
			gUIMgr->QueueMenu(eUICommandJumpToMenu, "CD_REQUIRED", NULL);
			return;
		}
		Channel *channel = gGameChannels[list->GetfSelectedEntry() - 2];
		if (channel->currentUsers == channel->maxUsers) {
			ShowINetText("GameIsFull", message);
			return;
		}
		if (channel->flags & CHAN_MODE_KEY) {
			gpChat->RequestChannelLeave();
			gINetChannelViewLevel = eINetChannelViewNone;
			gLastJoinedChannel = *channel;
			DisableHostButtons();
			gUIMgr->QueueMenu(eUICommandJumpToMenu, "JOINGAME", NULL);
		} else {
			gpChat->RequestChannelLeave();
			gINetChannelViewLevel = eINetChannelViewNone;
			gpChat->RequestChannelJoin(channel);
#if DUNE_PATCH > 102
			debugprint("Joining game channel");
#endif
			SetINetAwaitingResponse(eINetResponseGameJoin);
			DisableHostButtons();
		}
		return;
	}
	if (gViewingType == eViewingChannel) {
		if (list->GetfSelectedEntry() == 1) {
			BackView();
			return;
		}
		if (list->GetfSelectedEntry() <= 1 || gINetChannelViewLevel == eINetChannelViewNone) {
			return;
		}
		if (gSpawnedGame) {
			gUIMgr->QueueMenu(eUICommandJumpToMenu, "CD_REQUIRED", NULL);
			return;
		}
		Channel *channel = gGameChannels[list->GetfSelectedEntry() - 2];
		strcpy(gLastMadeChannelName, (ch *)channel->name);
		if (channel->currentUsers == channel->maxUsers) {
			ShowINetText("GameIsFull", message);
			return;
		}
		if (channel->flags & CHAN_MODE_KEY) {
			gLastJoinedChannel = *channel;
			gUIMgr->QueueMenu(eUICommandJumpToMenu, "JOINGAME", NULL);
		} else {
			gpChat->RequestChannelLeave();
			gpChat->RequestChannelJoin(channel);
#if DUNE_PATCH > 102
			debugprint("Joining game channel");
#endif
			SetINetAwaitingResponse(eINetResponseGameJoin);
			DisableHostButtons();
			list->Clear();
		}
		return;
	}
	if (gViewingType == eViewingGameTypes) {
		if (list->GetfSelectedEntry() == 1) {
			BackView();
		} else if (list->GetfSelectedEntry() == 2) {
			gViewingTypeBackup = eViewingLobbies;
#if DUNE_PATCH <= 102
			RefreshINetChannelList(eINetChannelListDuneLobbies, 1);
			gAutopingEnabled = false;
#else
			gAutopingEnabled = false;
			RefreshINetChannelList(eINetChannelListDuneLobbies, 1);
#endif
			SetINetAwaitingResponse(eINetResponseListRefresh);
		} else {
			if (list->GetfSelectedEntry() - 2 > gChannelTypeCount) return;
			/// #BUG With no selection, index -3 reads the channel type from four bytes near the end of gHelpURL.
			RefreshINetChannelList(gChannelIndexes[list->GetfSelectedEntry() - kFirstChannelTypeEntry], 1);
			gSelectedChannelType = list->GetfSelectedEntry() - kFirstChannelTypeEntry;
			gViewingTypeBackup = eViewingOtherGameChannels;
			SetINetAwaitingResponse(eINetResponseListRefresh);
		}
	}
}

// 0x00411E70
bf IsCurrentlyShown(const ch *name)
{
	CInterface *menu = gUIMgr->fMenus[gUIMgr->fCurrentMenu];
	if (menu != NULL && strcmp(menu->GetfMenuName(), name) == 0) {
		return true;
	}
	return false;
}

// 0x00411ED0
bf IsLastMenu(const ch *name)
{
	if (gLastINetInterface != NULL && strcmp(gLastINetInterface->GetfMenuName(), name) == 0) {
		return true;
	}
	return false;
}

#if DUNE_PATCH > 102
// 0x0045B830
void EnableINetLeaveButton(void)
{
}

// 0x0045B830
void DisableINetLeaveButton(void)
{
}
#endif

// 0x00411F20
void UpdateINetScreen(void)
{
	ch buffer[100];
	if (!gINetScreenRefreshPending) {
		return;
	}
	if (gUIMgr->FindMenu("HOSTINETGAME")) {
		CInterface *menu = gUIMgr->FindMenu("HOSTINETGAME");
		CListBox *list = gUIMgr->FindListBox("playerList", menu);
		if (list) {
			if (!list->GetfEntryCount()) {
				RefreshINetUserList(&gLastINetChannel);
			}
			if (list->GetfEntryCount() >= 2) {
				EnableINetKickButtons();
			} else {
				DisableINetStartGameButton();
				DisableINetKickButtons();
			}
		}
	} else if (gUIMgr->FindMenu("CLIENTINETGAME")) {
		CInterface *menu = gUIMgr->FindMenu("CLIENTINETGAME");
		CListBox *list = gUIMgr->FindListBox("playerList", menu);
		if (list && !list->GetfEntryCount()) {
			RefreshINetUserList(&gLastINetChannel);
		}
	} else {
		if (!gUIMgr->FindMenu("INETLOBBY")) {
			return;
		}
		if (gINetChannelViewLevel) {
			EnableINetLeaveButton();
			EnableINetSquelchButton();
		} else {
			DisableINetLeaveButton();
			DisableINetSquelchButton();
		}
		switch (gViewingType) {
		case eViewingTop:
			DisableHostButtons();
			DisableINetNewChatButton();
			SetINetChannelListHeading(GetTextString(GetTextID("SuperChannels"), true));
			itoa(3, buffer, 10);
			SetINetChannelListCountText(buffer);
			break;
		case eViewingLobbies:
			DisableHostButtons();
			DisableINetNewChatButton();
			SetINetChannelListHeading(GetTextString(GetTextID("Dune2000Lobbies"), true));
			itoa(gLobbyChannelCount, buffer, 10);
			SetINetChannelListCountText(buffer);
			break;
		case eViewingOfficialChatChannels:
			DisableHostButtons();
			DisableINetNewChatButton();
			SetINetChannelListHeading(GetTextString(GetTextID("OfficialChatChannels"), true));
			itoa(gOfficialChatChannelCount, buffer, 10);
			SetINetChannelListCountText(buffer);
			break;
		case eViewingUserChatChannels:
			DisableHostButtons();
			EnableINetNewChatButton();
			SetINetChannelListHeading(GetTextString(GetTextID("UserChatChannels"), true));
			itoa(gUserChatChannelCount, buffer, 10);
			SetINetChannelListCountText(buffer);
			break;
		case eViewingOtherGameChannels:
			DisableHostButtons();
			DisableINetNewChatButton();
			SetINetChannelListHeading(gChannelNames[gSelectedChannelType]);
			itoa(gGameChannelCount, buffer, 10);
			SetINetChannelListCountText(buffer);
			break;
		case eViewingDuneGameChannels:
			DisableHostButtons();
			DisableINetNewChatButton();
			SetINetChannelListHeading(GetTextString(GetTextID("GameChannels"), true));
			itoa(gGameChannelCount, buffer, 10);
			SetINetChannelListCountText(buffer);
			break;
		case eViewingGameTypes:
			if (gViewingTypeBackup != gViewingType) {
				break;
			}
			DisableHostButtons();
			DisableINetNewChatButton();
			SetINetChannelListHeading(GetTextString(GetTextID("GameTypes"), true));
			itoa(gChannelTypeCount + 1, buffer, 10);
			SetINetChannelListCountText(buffer);
			break;
		case eViewingChannel:
			DisableINetNewChatButton();
			if (!strnicmp((const ch *)gLastINetChannel.name, kDuneLobbyNamePrefix, kDuneLobbyNamePrefixLength)) {
				for (u4 i = 0; i < gLobbyChannelCount; i++) {
					if (!strcmpi((const ch *)gLastINetChannel.name, (const ch *)gLobbyChannels[i]->name)) {
						SetINetChannelListHeading((const ch *)gLobbyChannels[i]->topic);
					}
				}
			} else {
				SetINetChannelListHeading((const ch *)gLastINetChannel.name);
				if (gINetKickButtons) {
					EnableINetKickButtons();
				} else {
					DisableINetKickButtons();
				}
			}
			itoa(gMyChannelUserCount, buffer, 10);
			SetINetChannelListCountText(buffer);
			break;
		default:
			DebugFatal("UpdateINetScreen()", "Unknown gViewingType %d", gViewingType);
			break;
		}
	}
	gINetScreenRefreshPending = false;
}

// 0x00412330
void AddINetFindUserJoinButton(void)
{
	if (gGameState == GameStateMainLoop) {
		return;
	}
	s4 x = 350;
	s4 y = 150;
	SIZE size;
	size.cx = 80;
	size.cy = 20;
	CInterface *menu = gUIMgr->FindMenu("PAGE_FIND_USER");
	CButton *button = gUIMgr->FindButton("fj", menu);
	if (button != NULL) {
		x = button->GetfXPos();
		y = button->GetfYPos();
		size.cx = button->GetfWidth();
		size.cy = button->GetfHeight();
		gUIMgr->RemoveObject(button);
	}
	if (menu != NULL) {
		button = menu->AddButton("fj", x, y, size.cx, size.cy, GetTextID("JoinGameChannel"),
			GetColourID("Red"), GetColourID("Red"), GetColourID("Red"), GetColourID("Red"),
			GetColourID("ButtonUpColour"), GetColourID("ButtonDownColour"), "but8_up", "but8_dn", 0);
		button->AddCommand(eUICommandJoinFindGame, "", "", "");
	}
}

// 0x00412520
void RemoveINetFindUserJoinButton(void)
{
	if (gGameState == GameStateMainLoop) {
		return;
	}
	CInterface *menu = gUIMgr->FindMenu("PAGE_FIND_USER");
	CButton *button = gUIMgr->FindButton("fj", menu);
	if (button != NULL) {
		gUIMgr->RemoveObject(button);
	}
	if (menu != NULL) {
		menu->FlagToRedraw();
	}
}

// 0x00412570
void EnableINetNewChatButton(void)
{
	if (gGameState == GameStateMainLoop) {
		return;
	}
	CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
	CButton *button = gUIMgr->FindButton("new", menu);
	if (button != NULL) {
		button->ChangefUpImage("new_up");
		button->ChangefDownImage("new_dn");
		button->ClearCommands();
		button->AddCommand(eUICommandJumpToMenu, "NEWCHAT", "", "");
	}
}

#if DUNE_PATCH <= 102
// 1.02: 0x00410F50
void EnableINetLeaveButton(void)
{
	if (gGameState == GameStateMainLoop) {
		return;
	}
	CInterface *menu = gUIMgr->FindMenu("HOSTINETGAME");
	if (menu == NULL) {
		menu = gUIMgr->FindMenu("CLIENTINETGAME");
	}
	if (menu == NULL) {
		menu = gUIMgr->FindMenu("INETLOBBY");
	}
	CButton *button = gUIMgr->FindButton("leave", menu);
	if (button != NULL) {
		button->ChangefUpImage("leav_up");
		button->ChangefDownImage("leav_dn");
		button->ClearCommands();
		button->AddCommand(eUICommandBackView, "", "", "");
	}
}
#endif
// 0x004126C0
void EnableINetStartGameButton(void)
{
	if (gGameState == GameStateMainLoop) {
		return;
	}
	gINetAcceptedUserCount = 0;
	CInterface *menu = gUIMgr->FindMenu("HOSTINETGAME");
	CListBox *list = gUIMgr->FindListBox("playerList", menu);
	if (list != NULL) {
		list->SetfRedrawPending(1);
	}
	CButton *button = gUIMgr->FindButton("startGame", menu);
	if (button != NULL) {
		button->ChangefUpImage("rbut4_up");
		button->ChangefDownImage("rbut4_dn");
		button->SetFontColours(GetColourID("JRubberText"), GetColourID("JRubberTextDn"));
		button->ClearCommands();
		button->AddCommand(eUICommandRequestGameStart, "", "", "");
	}
}

// 0x00412850
void EnableINetBanButton(void)
{
	if (gGameState == GameStateMainLoop) {
		return;
	}
	CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
	CButton *button = gUIMgr->FindButton("ban", menu);
	if (button != NULL) {
		button->ChangefUpImage("ban_up");
		button->ChangefDownImage("ban_dn");
		button->ClearCommands();
		button->AddCommand(eUICommandBanUser, "", "", "");
	}
}

// 0x004129A0
void EnableINetKickButtons(void)
{
	if (gGameState == GameStateMainLoop) {
		return;
	}
	CInterface *menu = gUIMgr->FindMenu("HOSTINETGAME");
	if (menu == NULL) {
		menu = gUIMgr->FindMenu("INETLOBBY");
	}
	CButton *button = gUIMgr->FindButton("kick", menu);
	if (button != NULL) {
		button->ChangefUpImage("kick_up");
		button->ChangefDownImage("kick_dn");
		button->ClearCommands();
		button->AddCommand(eUICommandRequestUserKick, "", "", "");
	}
	button = gUIMgr->FindButton("WOLkick", menu);
	if (button != NULL) {
		button->ChangefUpImage("rBut4_up");
		button->ChangefDownImage("rBut4_dn");
		button->SetFontColours(GetColourID("JRubberText"), GetColourID("JRubberTextDn"));
		button->ClearCommands();
		button->AddCommand(eUICommandRequestUserKick, "", "", "");
	}
}

// 0x00412C50
void EnableINetAcceptGameButton(void)
{
	if (gGameState == GameStateMainLoop) {
		return;
	}
	gINetAcceptedUserCount = 0;
	memset(&gINetAcceptedStatus, 0, sizeof(gINetAcceptedStatus));
	CInterface *menu = gUIMgr->FindMenu("CLIENTINETGAME");
	CListBox *list = gUIMgr->FindListBox("playerList", menu);
	if (list != NULL) {
		list->SetfRedrawPending(1);
	}
	CButton *button = gUIMgr->FindButton("acceptGame", menu);
	if (button != NULL) {
		button->ChangefUpImage("rbut4_up");
		button->ChangefDownImage("rbut4_dn");
		button->SetFontColours(GetColourID("JRubberText"), GetColourID("JRubberTextDn"));
		button->ClearCommands();
		button->AddCommand(eUICommandSendGameOptions, "ACCEPT", "", "");
	}
}

// 0x00412DF0
void EnableINetSquelchButton(void)
{
	if (gGameState == GameStateMainLoop) {
		return;
	}
	CInterface *menu = gUIMgr->FindMenu("HOSTINETGAME");
	if (menu == NULL) {
		menu = gUIMgr->FindMenu("CLIENTINETGAME");
	}
	if (menu == NULL) {
		menu = gUIMgr->FindMenu("INETLOBBY");
	}
	CButton *button = gUIMgr->FindButton("squelch", menu);
	if (button != NULL) {
		button->ChangefUpImage("sque_up");
		button->ChangefDownImage("sque_dn");
		button->ClearCommands();
		button->AddCommand(eUICommandRequestUserSquelch, "", "", "");
	}
}

// 0x00412F60
void DisableINetNewChatButton(void)
{
	if (gGameState == GameStateMainLoop) {
		return;
	}
	CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
	CButton *button = gUIMgr->FindButton("new", menu);
	if (button != NULL) {
		button->ChangefUpImage("new_dis");
		button->ChangefDownImage("new_dis");
		button->ClearCommands();
	}
}

#if DUNE_PATCH <= 102
// 1.02: 0x004119F0
void DisableINetLeaveButton(void)
{
	if (gGameState == GameStateMainLoop) {
		return;
	}
	CInterface *menu = gUIMgr->FindMenu("HOSTINETGAME");
	if (menu == NULL) {
		menu = gUIMgr->FindMenu("CLIENTINETGAME");
	}
	if (menu == NULL) {
		menu = gUIMgr->FindMenu("INETLOBBY");
	}
	CButton *button = gUIMgr->FindButton("leave", menu);
	if (button != NULL) {
		button->ChangefUpImage("leav_dis");
		button->ChangefDownImage("leav_dis");
		button->ClearCommands();
	}
}
#endif
// 0x00412FF0
void DisableINetStartGameButton(void)
{
	if (gGameState == GameStateMainLoop) {
		return;
	}
	gINetAcceptedUserCount = 0;
	memset(&gINetAcceptedStatus, 0, sizeof(gINetAcceptedStatus));
	CInterface *menu = gUIMgr->FindMenu("HOSTINETGAME");
	CListBox *list = gUIMgr->FindListBox("playerList", menu);
	if (list != NULL) {
		list->SetfRedrawPending(1);
	}
	CButton *button = gUIMgr->FindButton("startGame", menu);
	if (button != NULL) {
		button->ChangefUpImage("rb4_dis");
		button->ChangefDownImage("rb4_dis");
		button->SetFontColours(GetColourID("JRubberTextDn"), GetColourID("JRubberTextDn"));
		button->ClearCommands();
		button->AddCommand(eUICommandDisplayNetMessage, "CannotStartGame", "", "");
	}
}

// 0x00413190
void DisableINetBanButton(void)
{
	if (gGameState == GameStateMainLoop) {
		return;
	}
	CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
	CButton *button = gUIMgr->FindButton("ban", menu);
	if (button != NULL) {
		button->ChangefUpImage("ban_dis");
		button->ChangefDownImage("ban_dis");
		button->ClearCommands();
	}
}

// 0x00413220
void DisableINetKickButtons(void)
{
	if (gGameState == GameStateMainLoop) {
		return;
	}
	CInterface *menu = gUIMgr->FindMenu("HOSTINETGAME");
	if (menu == NULL) {
		menu = gUIMgr->FindMenu("INETLOBBY");
	}
	CButton *button = gUIMgr->FindButton("kick", menu);
	if (button != NULL) {
		button->ChangefUpImage("kick_dis");
		button->ChangefDownImage("kick_dis");
		button->ClearCommands();
	}
	button = gUIMgr->FindButton("WOLkick", menu);
	if (button != NULL) {
		button->ChangefUpImage("rb4_dis");
		button->ChangefDownImage("rb4_dis");
		button->ClearCommands();
	}
}

// 0x00413330
void DisableINetAcceptGameButton(void)
{
	if (gGameState == GameStateMainLoop) {
		return;
	}
	CInterface *menu = gUIMgr->FindMenu("CLIENTINETGAME");
	CButton *button = gUIMgr->FindButton("acceptGame", menu);
	if (button != NULL) {
		button->ChangefUpImage("rb4_dis");
		button->ChangefDownImage("rb4_dis");
		button->SetFontColours(GetColourID("JRubberTextDn"), GetColourID("JRubberTextDn"));
		button->ClearCommands();
	}
}

// 0x004133E0
void DisableINetSquelchButton(void)
{
	if (gGameState == GameStateMainLoop) {
		return;
	}
	CInterface *menu = gUIMgr->FindMenu("HOSTINETGAME");
	if (menu == NULL) {
		menu = gUIMgr->FindMenu("CLIENTINETGAME");
	}
	if (menu == NULL) {
		menu = gUIMgr->FindMenu("INETLOBBY");
	}
	CButton *button = NULL;
	if (menu != NULL) {
		button = gUIMgr->FindButton("squelch", menu);
	}
	if (button != NULL) {
		button->ChangefUpImage("sque_dis");
		button->ChangefDownImage("sque_dis");
		button->ClearCommands();
	}
}

// 0x004134A0
void SetINetChannelListHeading(const ch *text)
{
	CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
	CTextBox *textBox = gUIMgr->FindTextBox("c_list", menu);
	if (textBox != NULL) textBox->SetText(text);
}

// 0x00413510
void SetINetChannelListCountText(const ch *text)
{
	CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
	CTextBox *textBox = gUIMgr->FindTextBox("c_members", menu);
	if (textBox != NULL) textBox->SetText(text);
}

// 0x00413580
void BackView(void)
{
	CInterface *menu;
	CListBox *list;
	ch buffer[12];

	gINetKickButtons = false;
	LeaveINetChannelAndClearLists();
	DisableHostButtons();
	if (gUIMgr->FindMenu("INETLOBBY")) {
		menu = gUIMgr->FindMenu("INETLOBBY");
		list = gUIMgr->FindListBox("userWOLlist", menu);
		ClearList(list);
	}
	switch (gViewingType) {
	case eViewingChannel:
		if (gUIMgr->FindMenu("INETLOBBY")) {
			menu = gUIMgr->FindMenu("INETLOBBY");
			list = gUIMgr->FindListBox("WOLlist", menu);
			ClearList(list);
			list = gUIMgr->FindListBox("userWOLlist", menu);
			ClearList(list);
		}
		if (gINetChannelViewLevel == eINetChannelViewLobby) {
			gViewingType = eViewingGameTypes;
			gViewingTypeBackup = eViewingLobbies;
#if DUNE_PATCH <= 102
			RefreshINetChannelList(eINetChannelListDuneLobbies, 1);
			gAutopingEnabled = false;
#else
			gAutopingEnabled = false;
			RefreshINetChannelList(eINetChannelListDuneLobbies, 1);
#endif
			SetINetAwaitingResponse(eINetResponseListRefresh);
		} else if (gINetChannelViewLevel != eINetChannelViewUserChat && gINetChannelViewLevel != eINetChannelViewOfficialChat) {
			if (gINetChannelViewLevel == eINetChannelViewHostGame || gINetChannelViewLevel == eINetChannelViewClientGame) {
				gViewingTypeBackup = gViewingType = eViewingDuneGameChannels;
				RefreshINetChannelList(eWOLChannelDuneGame, 1);
				SetINetAwaitingResponse(eINetResponseBrowseOrLeave);
			}
		} else if (gINetChannelViewLevel == eINetChannelViewOfficialChat) {
			gViewingTypeBackup = eViewingOfficialChatChannels;
			RefreshINetChannelList(eINetChannelListOfficialChat, 1);
		} else {
			gViewingTypeBackup = gViewingType = eViewingUserChatChannels;
			RefreshINetChannelList(eWOLChannelChat, 1);
			SetINetAwaitingResponse(eINetResponseBrowseOrLeave);
		}
		break;
	case eViewingLobbies:
	case eViewingDuneGameChannels:
	case eViewingOtherGameChannels:
		gViewingTypeBackup = gViewingType = eViewingGameTypes;
		if (gUIMgr->FindMenu("INETLOBBY")) {
			menu = gUIMgr->FindMenu("INETLOBBY");
			list = gUIMgr->FindListBox("WOLlist", menu);
			SetINetChannelListHeading(GetTextString(GetTextID("GameTypes"), true));
			itoa(gChannelTypeCount + 1, buffer, 10);
			SetINetChannelListCountText(buffer);
			if (list) {
				EmptyList(list);
				gUIMgr->EnterText(list, "BackALevel");
				gUIMgr->EnterText(list, "Dune2000Lobbies");
				for (s4 index = 0; index < gChannelTypeCount; index++) {
					list->AddEntry(gChannelNames[index], 0, 0);
				}
				gAutopingEnabled = false;
			}
			list = gUIMgr->FindListBox("userWOLlist", menu);
			ClearList(list);
		}
		break;
	case eViewingOfficialChatChannels:
	case eViewingUserChatChannels:
	case eViewingGameTypes:
		gViewingTypeBackup = gViewingType = eViewingTop;
		if (gUIMgr->FindMenu("INETLOBBY")) {
			menu = gUIMgr->FindMenu("INETLOBBY");
			SetINetChannelListHeading(GetTextString(GetTextID("GameTypes"), true));
			itoa(gChannelTypeCount + 1, buffer, 10);
			SetINetChannelListCountText(buffer);
			list = gUIMgr->FindListBox("WOLlist", menu);
			ClearList(list);
			list = gUIMgr->FindListBox("userWOLlist", menu);
			ClearList(list);
		}
		RefreshINetChannelList(eINetChannelListTop, 1);
		break;
	case eViewingTop:
		gUIMgr->QueueMenu(eUICommandJumpToMenu, "QUIT_ONLINE", NULL);
		if (gUIMgr->FindMenu("INETLOBBY")) {
			menu = gUIMgr->FindMenu("INETLOBBY");
			list = gUIMgr->FindListBox("userWOLlist", menu);
			ClearList(list);
		}
		break;
	}
	gINetChannelViewLevel = eINetChannelViewNone;
	gINetScreenRefreshPending = true;
	RefreshINetLobbyList(false, true);
	gINetViewRefreshReferenceTick = GetTickCount();
}

// 0x004139E0
void HomeView(void)
{
	switch (gINetChannelViewLevel) {
	case eINetChannelViewOfficialChat:
	case eINetChannelViewUserChat:
		if (gViewingType != eViewingChannel) {
			gViewingTypeBackup = gViewingType = eViewingChannel;
			RefreshINetUserList(&gLastINetChannel);
		}
		break;
	case eINetChannelViewHostGame:
	case eINetChannelViewClientGame:
		if (gViewingType != eViewingChannel) {
			gViewingTypeBackup = gViewingType = eViewingChannel;
			RefreshINetUserList(&gLastINetChannel);
		}
		break;
	case eINetChannelViewNone:
	case eINetChannelViewLobby:
		break;
	default:
		break;
	}
}

// 0x00413A50
void RefreshINetLobbyList(bf showResponse, bf refreshChannel)
{
	switch (gViewingType) {
	case eViewingTop:
		RefreshINetChannelList(eINetChannelListTop, 1);
		break;
	case eViewingOfficialChatChannels:
		RefreshINetChannelList(eINetChannelListOfficialChat, 1);
		break;
	case eViewingUserChatChannels:
		RefreshINetChannelList(eWOLChannelChat, 1);
		if (showResponse) {
			SetINetAwaitingResponse(eINetResponseUnspecified);
		}
		break;
	case eViewingOtherGameChannels:
		RefreshINetChannelList(gChannelIndexes[gSelectedChannelType], 1);
		if (showResponse) {
			SetINetAwaitingResponse(eINetResponseUnspecified);
		}
		break;
	case eViewingDuneGameChannels:
		RefreshINetChannelList(eWOLChannelDuneGame, 1);
		if (showResponse) {
			SetINetAwaitingResponse(eINetResponseUnspecified);
		}
		break;
	case eViewingChannel:
#if DUNE_PATCH <= 102
		RefreshINetUserList(&gLastINetChannel);
		if (refreshChannel) RefreshINetChannelList(eWOLChannelDuneGame, 1);
		if (showResponse) SetINetAwaitingResponse(eINetResponseUnspecified);
#else
		if (refreshChannel && (gAutopingEnabled || gViewingType == eViewingOtherGameChannels)) {
			RefreshINetChannelList(eWOLChannelDuneGame, 1);
			if (showResponse) {
				SetINetAwaitingResponse(eINetResponseUnspecified);
			}
		}
#endif
		break;
	}
}

// 0x00413B50
void RefreshINetChannelList(s4 channelType, s4 /*unused*/)
{
	ch buffer[12];
	if (channelType == eINetChannelListDuneLobbies) {
#if DUNE_PATCH <= 102
		gpChat->RequestChannelList(eWOLChannelChat, 0);
		gAutopingEnabled = false;
#else
		gAutopingEnabled = false;
		gpChat->RequestChannelList(eWOLChannelChat, 0);
#endif
		if (gINetChannelListWaitEnabled) {
			SetINetAwaitingResponse(eINetResponseListRefresh);
		}
	} else if (channelType == eINetChannelListTop) {
		CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
		CListBox *list = gUIMgr->FindListBox("WOLlist", menu);
		if (list == NULL) {
			return;
		}
		EmptyList(list);
		gUIMgr->EnterText(list, "ExitOnline");
		gUIMgr->EnterText(list, "OfficialChatChannels");
		gUIMgr->EnterText(list, "UserChatChannels");
		gUIMgr->EnterText(list, "GameChannels");
		if (gINetLobbyAutoJoinPending) {
			gViewingTypeBackup = eViewingLobbies;
#if DUNE_PATCH <= 102
			gpChat->RequestChannelList(eWOLChannelChat, 0);
			gAutopingEnabled = false;
#else
			gAutopingEnabled = false;
			gpChat->RequestChannelList(eWOLChannelChat, 0);
#endif
			if (gINetChannelListWaitEnabled) {
				SetINetAwaitingResponse(eINetResponseListRefresh);
			}
#if DUNE_PATCH <= 102
			gAutopingEnabled = false;
#endif
			SetINetAwaitingResponse(eINetResponseListRefresh);
		}
	} else if (channelType == eWOLChannelDuneGame) {
#if DUNE_PATCH <= 102
		gpChat->RequestChannelList(channelType, 1);
#else
		if (gAutopingEnabled) {
			gpChat->RequestChannelList(channelType, 1);
		} else {
			gpChat->RequestChannelList(eWOLChannelDuneGame, 0);
		}
#endif
	} else if (channelType == eINetChannelListOfficialChat) {
		if (!gGotOfficialChatChannels) {
			gViewingTypeBackup = eViewingOfficialChatChannels;
			gpChat->RequestChannelList(eWOLChannelChat, 0);
			gAutopingEnabled = false;
			if (gINetChannelListWaitEnabled) {
				SetINetAwaitingResponse(eINetResponseListRefresh);
			}
		} else {
			gViewingTypeBackup = gViewingType = eViewingOfficialChatChannels;
			RefreshINetChannelListBox();
			sprintf(buffer, "%d", gOfficialChatChannelCount);
			SetINetChannelListCountText(buffer);
		}
	} else {
		gpChat->RequestChannelList(channelType, 0);
	}
#if DUNE_PATCH <= 102
	if (channelType != eWOLChannelDuneGame) {
#else
	if (channelType != eWOLChannelDuneGame || !gAutopingEnabled) {
#endif
		gpChat->StopAutoping();
	}
}

// 0x00413D50
void RefreshINetUserList(struct Channel *channel)
{
	gpChat->RequestUserList();
}

// 0x00413D60
void UpdateGameOptions(ch *options, User *user)
{
	ch message[100];
	ch reply[600];
	if (!strnicmp(options, "GUEST_INFO", 10)) {
		if (gINetChannelViewLevel != eINetChannelViewClientGame) {
			ch name[kINetPlayerNameBytes];
			GetStringFromLine(options, 1, name);
			u1 side = GetIntFromLine(options, 2);
			GetIntFromLine(options, 3);
			s4 rank = GetIntFromLine(options, 4);
			bf found = false;
			for (u1 i = 0; i < ARRAY_SIZE(gINetPlayerState); i++) {
				if (!strcmpi(gINetPlayerState[i].name, name)) {
					gINetPlayerState[i].side = side;
					gINetPlayerState[i].rank = rank;
					found = true;
				}
			}
			if (!found) {
				for (u1 i = 0; i < ARRAY_SIZE(gINetPlayerState); i++) {
					/// #BUG Fills every empty slot, not only the first.
					if (!strlen(gINetPlayerState[i].name)) {
						strcpy(gINetPlayerState[i].name, name);
						gINetPlayerState[i].side = side;
						gINetPlayerState[i].handicap = ePlayerHandicapNormal;
						gINetPlayerState[i].rank = rank;
						gINetPlayerState[i].accepted = 0;
					}
				}
			}
			gUIMgr->RefreshObjects(1);
			UpdateScreenUsers();
			SendGameOptions("HOST_INFO", NULL);
		}
		return;
	}
	if (!strnicmp(options, "HOST_INFO", 9)) {
		if (gINetChannelViewLevel == eINetChannelViewHostGame) return;
		CloseINetAwaitingHost();
		if (GetIntFromLine(options, 1) != kINetHostInfoVersion) {
			LeaveINetGame();
			DisplayInternetMessage(GetTextString(GetTextID("WrongNetworkVersion"), true), true);
		}
		gNetUnitCount = GetIntFromLine(options, 2);
		gNetTechLevel = GetIntFromLine(options, 3);
		gNetStartingCredits = GetIntFromLine(options, 4);
		gNetAIPlayers = GetIntFromLine(options, 5);
		gNetCrates = GetIntFromLine(options, 6);
		HandleCrateToggle();
		gNetWorms = GetIntFromLine(options, 7);
		HandleWormToggle();
		GetStringFromLine(options, 8, gNetMap);
		SetNetworkMap(gNetMap);
		u1 accepted = 0;
		u1 count = GetIntFromLine(options, 9);
		u1 token = 10;
		for (u1 player = 0; player < count; player++) {
			ch name[kINetPlayerNameBytes];
			GetStringFromLine(options, token++, name);
			u1 side = GetIntFromLine(options, token++);
			u1 colour = GetIntFromLine(options, token++);
			u1 handicap = GetIntFromLine(options, token++);
			s4 rank = GetIntFromLine(options, token++);
			u1 ready = GetIntFromLine(options, token++);
			if (!strcmpi(gLoginName, name)) {
				gNetPlayerColour = colour;
				gNetPlayerHandicap = handicap;
				gNetPlayerSide = side;
				UpdateINetSideChecks();
				UpdateNetPlayerColourCheckboxes();
			}
			bf found = false;
			for (u1 i = 0; i < ARRAY_SIZE(gINetPlayerState); i++) {
				if (!strcmpi(gINetPlayerState[i].name, name)) {
					gINetPlayerState[i].side = side;
					gINetPlayerState[i].colour = colour;
					gINetPlayerState[i].handicap = handicap;
					gINetPlayerState[i].rank = rank;
					gINetPlayerState[i].accepted = ready;
					if (ready) accepted++;
					found = true;
				}
			}
			if (!found) {
				for (u1 i = 0; i < ARRAY_SIZE(gINetPlayerState); i++) {
					/// #BUG Fills every empty slot, not only the first.
					if (!strlen(gINetPlayerState[i].name)) {
						strcpy(gINetPlayerState[i].name, name);
						if (!strcmpi(gLoginName, name)) gINetPlayerState[i].side = gNetPlayerSide;
						else gINetPlayerState[i].side = side;
						gINetPlayerState[i].colour = colour;
						gINetPlayerState[i].handicap = handicap;
						gINetPlayerState[i].rank = rank;
						gINetPlayerState[i].accepted = ready;
					}
				}
			}
		}
		gUIMgr->RefreshObjects(1);
		UpdateScreenUsers();
		CListBox *list = gUIMgr->FindListBox("playerList", gUIMgr->FindMenu("CLIENTINETGAME"));
		if (!list) list = gUIMgr->FindListBox("playerList", gUIMgr->FindMenu("HOSTINETGAME"));
		if (list) list->SetfRedrawPending(1);
		CTextBox *text = gUIMgr->FindTextBox("chosenMap", gUIMgr->FindMenu("CLIENTINETGAME"));
		if (text) text->SetfText(gNetMapDesc);
		gUIMgr->RefreshObjects(1);
		if (accepted + 1 < (u1)gMyChannelUserCount) {
			if (gINetChannelViewLevel == eINetChannelViewHostGame) {
				DisableINetStartGameButton();
				return;
			}
			if (gINetChannelViewLevel == eINetChannelViewClientGame) EnableINetAcceptGameButton();
			return;
		}
		if (gINetChannelViewLevel == eINetChannelViewHostGame) EnableINetStartGameButton();
		else if (gINetChannelViewLevel == eINetChannelViewClientGame) DisableINetAcceptGameButton();
		return;
	}
	if (!strnicmp(options, "WANT_HOUSE", 10)) {
		if (gGameRequest) return;
		u1 side = GetIntFromLine(options, 1);
		if (side != eSideHouseAtreides && side != eSideHouseHarkonnen && side != eSideHouseOrdos) DebugFatal("SortIncomingGameOptions()", "gNetPlayerSide received out of range %d", side);
		CListBox *list = gUIMgr->FindListBox("playerList", gUIMgr->FindMenu("HOSTINETGAME"));
		if (!list) list = gUIMgr->FindListBox("playerList", gUIMgr->FindMenu("CLIENTINETGAME"));
		if (list) {
			bf found = false;
			for (u2 i = 0; i < list->GetfEntryCount(); i++) {
				ch name[kINetPlayerNameBytes];
				strcpy(name, (const ch *)user->name);
				if (!strnicmp(list->GetEntryString(i), name, strlen(name))) {
					list->ModifyEntryData(i, side);
					found = true;
					gINetPlayerState[i].side = side;
				}
			}
			if (!found) {
				for (u1 player = 0; player < ARRAY_SIZE(gINetPlayerState); player++) {
					if (!strlen(gINetPlayerState[player].name)) {
						bf used[kPlayerColourCount];
						strcpy(gINetPlayerState[player].name, (const ch *)user->name);
						gINetPlayerState[player].side = side;
						gINetPlayerState[player].colour = kINetColourNone;
						gINetPlayerState[player].handicap = ePlayerHandicapNormal;
						gINetPlayerState[player].rank = kINetRankUnknown;
						InitUsedColours(used);
						for (u1 i = 0; i < gMyChannelUserCount; i++) {
							/// #BUG Only the new player's colour is checked, so another player's colour can be assigned again.
							if (i != player && gINetPlayerState[player].colour != kINetColourNone) used[gINetPlayerState[player].colour] = true;
						}
						u1 colour = rand() % kPlayerColourCount;
						while (used[colour]) colour = rand() % kPlayerColourCount;
						gINetPlayerState[player].colour = colour;
						break;
					}
				}
			}
		}
		if (gINetChannelViewLevel == eINetChannelViewHostGame) {
			ResetINetGameAcceptance();
			SendGameOptions("HOST_INFO", NULL);
			DisableINetStartGameButton();
			return;
		}
		if (gINetChannelViewLevel == eINetChannelViewClientGame) EnableINetAcceptGameButton();
		return;
	}
	if (!strnicmp(options, "HOST_PING", 9)) {
		gINetHostPingReferenceTick = GetTickCount();
		return;
	}
	if (!strnicmp(options, "CAN_QUIT", 8)) {
		if ((u1)GetIntFromLine(options, 1) == 1) {
			LeaveINetGame();
		} else CloseINetAwaitingHost();
		gDoLeaveCheck = false;
		gLeaveCheckStartTick = 0;
	} else if (!strnicmp(options, "WANT_TO_QUIT", 12)) {
		if (gINetChannelViewLevel == eINetChannelViewHostGame) {
			strcpy(message, "CAN_QUIT");
			if (!gGameRequest) {
				strcat(message, " 1");
				DisableINetStartGameButton();
			} else {
				strcat(message, " 0");
			}
			gpChat->RequestPrivateGameOptions(user, message);
			gUIMgr->RefreshObjects(1);
		}
	} else if (!strnicmp(options, "BROADCAST_MY_COLOUR", 19)) {
		u1 colour = GetIntFromLine(options, 1);
		CListBox *list = gUIMgr->FindListBox("playerList", NULL);
		if (list) {
			SetUserColour(list, user, colour);
		}
	} else if (!strnicmp(options, "COLOUR", 6)) {
		u1 colour = GetIntFromLine(options, 1);
		if (gINetChannelViewLevel == eINetChannelViewHostGame) {
			bf used[kPlayerColourCount];
			InitUsedColours(used);
			s4 firstColour = GetColourID("NetColour0");
			CListBox *list = gUIMgr->FindListBox("playerList", NULL);
			if (list) {
				for (u2 i = 0; i < list->GetfEntryCount(); i++) {
					s4 entryColour = list->GetEntryColour(i);
					if (strcmp(list->GetEntryString(i), (const ch *)user->name) && (u4)(entryColour - firstColour) <= kPlayerColourCount - 1) {
						used[entryColour - firstColour] = true;
						list->SetfRedrawPending(1);
					}
				}
			}
			if (used[colour]) {
				for (u1 candidate = 0; candidate < kPlayerColourCount; candidate++) {
					if (!used[candidate]) {
						colour = candidate;
						break;
					}
				}
			}
			if (list) {
				SetUserColour(list, user, colour);
			}
			ch number[12];
			strcpy(reply, "GIVEN_COLOUR ");
			itoa(colour, number, 10);
			strcat(reply, number);
			gpChat->RequestPrivateGameOptions(user, reply);
		} else {
			CListBox *list = gUIMgr->FindListBox("playerList", NULL);
			if (list) {
				SetUserColour(list, user, colour);
			}
		}
	} else if (!strnicmp(options, "WANT_COLOUR", 11)) {
		u1 colour = GetIntFromLine(options, 1);
		bf used[kPlayerColourCount];
		InitUsedColours(used);
		s4 firstColour = GetColourID("NetColour0");
		CListBox *list = gUIMgr->FindListBox("playerList", NULL);
		if (list) {
			for (u2 i = 0; i < list->GetfEntryCount(); i++) {
				used[list->GetEntryColour(i) - firstColour] = true;
				list->SetfRedrawPending(1);
			}
		}
		if (used[colour]) for (colour = rand() % kPlayerColourCount; used[colour]; colour = rand() % kPlayerColourCount) {}
		if (list) {
			SetUserColour(list, user, colour);
		}
		SendGameOptions("HOST_INFO", NULL);
	} else if (!strnicmp(options, "GIVEN_COLOUR", 12)) {
		u1 colour = GetIntFromLine(options, 1);
		bf unchanged = false;
		if (gNetPlayerColour == colour) unchanged = true;
		CListBox *list = gUIMgr->FindListBox("playerList", NULL);
		if (list) {
			for (u2 i = 0; i < list->GetfEntryCount(); i++) {
				if (!strnicmp(list->GetEntryString(i), gLoginName, strlen(gLoginName))) {
					ch number[4];
					sprintf(number, " %d", colour);
					list->ModifyEntryColour(i, GetColourID(GetPlayerColour(number)));
					gNetPlayerColour = colour;
					gINetPlayerState[i].colour = colour;
					UpdateNetPlayerColourCheckboxes();
					list->SetfRedrawPending(1);
					if (!unchanged) SendGameOptions("BROADCAST_MY_COLOUR", NULL);
				}
			}
		}
	} else if (!strnicmp(options, "HANDICAP", 8)) {
		GetIntFromLine(options, 1);
		CListBox *list = gUIMgr->FindListBox("playerList", NULL);
		if (list) {
			for (u2 i = 0; i < list->GetfEntryCount(); i++) {
				ch name[kINetPlayerNameBytes];
				strcpy(name, (const ch *)user->name);
				if (!strnicmp(list->GetEntryString(i), name, strlen(name))) {
					gINetPlayerState[i].handicap = GetIntFromLine(options, 1);
					list->SetfRedrawPending(1);
					if (gINetChannelViewLevel == eINetChannelViewClientGame) EnableINetAcceptGameButton();
				}
			}
		}
	} else if (!strnicmp(options, "HOUSE", 5)) {
		u1 side = GetIntFromLine(options, 1);
		if (side != eSideHouseAtreides && side != eSideHouseHarkonnen && side != eSideHouseOrdos) DebugFatal("SortIncomingGameOptions()", "gNetPlayerSide received out of range %d", side);
		CListBox *list = gUIMgr->FindListBox("playerList", gUIMgr->FindMenu("CLIENTINETGAME"));
		if (!list) list = gUIMgr->FindListBox("playerList", gUIMgr->FindMenu("HOSTINETGAME"));
		if (list) {
			bf found = false;
			for (u2 i = 0; i < list->GetfEntryCount(); i++) {
				ch name[kINetPlayerNameBytes];
				strcpy(name, (const ch *)user->name);
				if (!strnicmp(list->GetEntryString(i), name, strlen(name))) {
					list->ModifyEntryData(i, side);
					found = true;
					gINetPlayerState[i].side = side;
				}
			}
			if (!found) {
				for (u1 player = 0; player < ARRAY_SIZE(gINetPlayerState); player++) {
					if (!strlen(gINetPlayerState[player].name)) {
						bf used[kPlayerColourCount];
						strcpy(gINetPlayerState[player].name, (const ch *)user->name);
						gINetPlayerState[player].side = side;
						gINetPlayerState[player].colour = kINetColourNone;
						gINetPlayerState[player].handicap = ePlayerHandicapNormal;
						gINetPlayerState[player].rank = kINetRankUnknown;
						InitUsedColours(used);
						for (u1 i = 0; i < gMyChannelUserCount; i++) {
							/// #BUG Only the new player's colour is checked, so another player's colour can be assigned again.
							if (i != player && gINetPlayerState[player].colour != kINetColourNone) used[gINetPlayerState[player].colour] = true;
						}
						u1 colour = rand() % kPlayerColourCount;
						while (used[colour]) colour = rand() % kPlayerColourCount;
						gINetPlayerState[player].colour = colour;
						break;
					}
				}
			}
		}
		if (gINetChannelViewLevel == eINetChannelViewHostGame) {
			SendGameOptions("HOST_INFO", NULL);
			DisableINetStartGameButton();
			return;
		}
		if (gINetChannelViewLevel == eINetChannelViewClientGame) EnableINetAcceptGameButton();
	} else if (!strnicmp(options, "HAVE_ACCEPTED_USERS", 19)) {
		for (u1 i = 0; i < kINetAcceptanceSlots; i++) gINetAcceptedStatus.users[i] = GetIntFromLine(options, i + 1);
		gUIMgr->RefreshObjects(1);
		CListBox *list = gUIMgr->FindListBox("playerList", gUIMgr->FindMenu("CLIENTINETGAME"));
		if (list) list->SetfRedrawPending(1);
	} else if (!strnicmp(options, "ACCEPT_OK", 9)) {
		if (gINetChannelViewLevel == eINetChannelViewClientGame) {
			CloseINetAwaitingHost();
			CListBox *list = gUIMgr->FindListBox("playerList", gUIMgr->FindMenu("CLIENTINETGAME"));
			if (list) {
				for (u2 i = 0; i < list->GetfEntryCount(); i++)
					if (!strnicmp(list->GetEntryString(i), gLoginName, strlen(gLoginName))) gINetAcceptedStatus.users[i] = 1;
				list->SetfRedrawPending(1);
			}
			DisableINetAcceptGameButton();
		}
	} else if (!strnicmp(options, "ACCEPT_NOT_OK", 13)) {
		if (gINetChannelViewLevel == eINetChannelViewClientGame) {
			CloseINetAwaitingHost();
			gNetUnitCount = GetIntFromLine(options, 1);
			gNetTechLevel = GetIntFromLine(options, 2);
			gNetStartingCredits = GetIntFromLine(options, 3);
			gNetAIPlayers = GetIntFromLine(options, 4);
			gNetCrates = GetIntFromLine(options, 5);
			HandleCrateToggle();
			gNetWorms = GetIntFromLine(options, 6);
			HandleWormToggle();
			GetStringFromLine(options, 7, gNetMap);
			SetNetworkMap(gNetMap);
			gUIMgr->RefreshObjects(1);
			EnableINetAcceptGameButton();
		}
	} else if (!strnicmp(options, "ACCEPT", 6) && gINetChannelViewLevel == eINetChannelViewHostGame) {
		ch buffer[20];
		bf matches = true;
		if (GetIntFromLine(options, 1) != gNetUnitCount) matches = false;
		else if (GetIntFromLine(options, 2) != gNetTechLevel) matches = false;
		else if (GetIntFromLine(options, 3) != gNetStartingCredits) matches = false;
		else if (GetIntFromLine(options, 4) != gNetAIPlayers) matches = false;
		else if (GetIntFromLine(options, 5) != gNetCrates) matches = false;
		else if (GetIntFromLine(options, 6) != gNetWorms) matches = false;
		else {
			GetStringFromLine(options, 7, buffer);
			if (strcmpi(gNetMap, buffer)) matches = false;
			SetNetworkMap(gNetMap);
		}
		if (matches) {
			CListBox *list = gUIMgr->FindListBox("playerList", gUIMgr->FindMenu("HOSTINETGAME"));
			if (list) {
				for (u2 i = 0; i < list->GetfEntryCount(); i++) {
					ch name[kINetPlayerNameBytes];
					strcpy(name, (const ch *)user->name);
					if (!strnicmp(list->GetEntryString(i), name, strlen(name))) gINetAcceptedStatus.users[i] = 1;
				}
			}
			gINetAcceptedUserCount = 0;
			for (u1 byteIndex = 0; byteIndex < kINetAcceptanceSlots; byteIndex++) if (gINetAcceptedStatus.users[byteIndex]) gINetAcceptedUserCount++;
			/// #BUG list can be NULL here.
			if (gINetAcceptedUserCount == gMyChannelUserCount - 1) {
				EnableINetStartGameButton();
				list->SetfRedrawPending(1);
			}
			gpChat->RequestPrivateGameOptions(user, GenerateINetHostInfo());
			strcpy(message, "ACCEPT_OK");
			gpChat->RequestPrivateGameOptions(user, message);
			strcpy(message, "HAVE_ACCEPTED_USERS ");
			for (u1 i = 0; i < kINetAcceptanceSlots; i++) {
				itoa(gINetAcceptedStatus.users[i], buffer, 10);
				strcat(message, buffer);
				if (i != 7) strcat(message, " ");
			}
			gpChat->RequestPublicGameOptions(message);
			if (list) list->SetfRedrawPending(1);
		} else {
			ch number[12];
			strcpy(reply, "ACCEPT_NOT_OK ");
			itoa(gNetUnitCount, number, 10);
			strcat(reply, number);
			strcat(reply, " ");
			itoa(gNetTechLevel, number, 10);
			strcat(reply, number);
			strcat(reply, " ");
			itoa(gNetStartingCredits, number, 10);
			strcat(reply, number);
			strcat(reply, " ");
			itoa(gNetAIPlayers, number, 10);
			strcat(reply, number);
			strcat(reply, " ");
			itoa(gNetCrates, number, 10);
			strcat(reply, number);
			strcat(reply, " ");
			itoa(gNetWorms, number, 10);
			strcat(reply, number);
			strcat(reply, " ");
			strcat(reply, gNetMap);
			gpChat->RequestPrivateGameOptions(user, GenerateINetHostInfo());
			gpChat->RequestPrivateGameOptions(user, reply);
		}
	}
}

// 0x00415B80
void SendGameOptions(const ch *options, User *user)
{
	ch buffer[600];
	sprintf(buffer, "%s ", options);
	if (!strnicmp(buffer, "GUEST_INFO", 10)) {
		ch number[12];
		strcat(buffer, gLoginName);
		strcat(buffer, " ");
		itoa(gNetPlayerSide, number, 10);
		strcat(buffer, number);
		strcat(buffer, " ");
		itoa(gNetPlayerColour, number, 10);
		strcat(buffer, number);
		strcat(buffer, " ");
		itoa(gINetLocalPlayerRank, number, 10);
		strcat(buffer, number);
		strcat(buffer, " ");
		if (!user) return;
		if (!(user->flags & CHAT_USER_CHANNELOWNER)) return;
		gpChat->RequestPrivateGameOptions(user, buffer);
		return;
	} else if (!strnicmp(buffer, "HOST_INFO", 9)) {
		gINetOptionsRequest = true;
		return;
	} else if (!strnicmp(buffer, "WANT_HOUSE", 10)) {
		ch number[12];
		bf waiting = true;
		/// #BUG WANT_HOUSE ends at index 9. Testing index 11 misses the underscore at 10 and can show the wait screen.
		if (buffer[11] == '_') waiting = false;
		if (waiting) {
			ShowINetAwaitingHost();
		}
		itoa(gNetPlayerSide, number, 10);
		strcat(buffer, number);
		for (u1 index = 0; index < gMyChannelUserCount; index++) {
			User *recipient = gMyChannelUsers[index];
			if (recipient && (recipient->flags & CHAT_USER_CHANNELOWNER)) {
				gpChat->RequestPrivateGameOptions(recipient, buffer);
			}
		}
		return;
	} else if (!strnicmp(buffer, "HOST_PING", 9)) {
		gpChat->RequestPublicGameOptions(buffer);
		return;
	} else if (!strnicmp(buffer, "HANDICAP", 8)) {
		ch number[12];
		itoa(gNetPlayerHandicap, number, 10);
		strcat(buffer, number);
		if (user) {
			gpChat->RequestPrivateGameOptions(user, buffer);
			DisableINetStartGameButton();
			return;
		}
		gpChat->RequestPublicGameOptions(buffer);
		DisableINetStartGameButton();
		return;
	} else if (!strnicmp(buffer, "COLOUR", 6)) {
		ch number[12];
		itoa(gNetPlayerColour, number, 10);
		strcat(buffer, number);
		if (gINetChannelViewLevel == eINetChannelViewHostGame) {
			gINetOptionsRequest = true;
			return;
		}
		if (user) {
			gpChat->RequestPrivateGameOptions(user, buffer);
			return;
		}
		gpChat->RequestPublicGameOptions(buffer);
		return;
	} else if (!strnicmp(buffer, "WANT_TO_QUIT", 12)) {
		ShowINetAwaitingHost();
		if (user) {
			gpChat->RequestPrivateGameOptions(user, buffer);
		} else {
			gpChat->RequestPublicGameOptions(buffer);
		}
		gDoLeaveCheck = true;
		gLeaveCheckStartTick = GetTickCount();
		return;
	} else if (!strnicmp(buffer, "WANT_COLOUR", 11)) {
		ch number[12];
		bf waiting = true;
		if (buffer[11] == '_') waiting = false;
		if (waiting) {
			ShowINetAwaitingHost();
		}
		itoa(gNetPlayerColour, number, 10);
		strcat(buffer, number);
		for (u1 index = 0; index < gMyChannelUserCount; index++) {
			User *recipient = gMyChannelUsers[index];
			if (recipient && !(recipient->flags & CHAT_USER_MYSELF) && (recipient->flags & CHAT_USER_CHANNELOWNER)) {
				gpChat->RequestPrivateGameOptions(recipient, buffer);
			}
		}
		return;
	} else if (!strnicmp(buffer, "COLOUR", 6)) {
		/// #BUG Earlier tests already handle COLOUR and HANDICAP, so neither of the duplicate handlers can run.
		ch number[12];
		itoa(gNetPlayerColour, number, 10);
		strcat(buffer, number);
		if (user) {
			gpChat->RequestPrivateGameOptions(user, buffer);
			return;
		}
		gpChat->RequestPublicGameOptions(buffer);
		return;
	} else if (!strnicmp(buffer, "BROADCAST_MY_COLOUR", 19)) {
		ch number[12];
		itoa(gNetPlayerColour, number, 10);
		strcat(buffer, number);
		if (user) {
			gpChat->RequestPrivateGameOptions(user, buffer);
		} else {
			gpChat->RequestPublicGameOptions(buffer);
		}
		return;
	} else if (!strnicmp(buffer, "HANDICAP", 8)) {
		ch number[12];
		itoa(gNetPlayerHandicap, number, 10);
		strcat(buffer, number);
		if (user) {
			gpChat->RequestPrivateGameOptions(user, buffer);
			DisableINetStartGameButton();
			return;
		}
		gpChat->RequestPublicGameOptions(buffer);
		DisableINetStartGameButton();
		return;
	} else if (!strnicmp(buffer, "HOUSE", 5)) {
		ch number[12];
		bf waiting = true;
		if (buffer[5] == '_') waiting = false;
		itoa(gNetPlayerSide, number, 10);
		strcat(buffer, number);
		if (gNetPlayerSide != eSideHouseAtreides && gNetPlayerSide != eSideHouseHarkonnen && gNetPlayerSide != eSideHouseOrdos) {
			DebugFatal("SortIncomingGameOptions()", "gNetPlayerSide being sent out of range %d", gNetPlayerSide);
		}
		if (gINetChannelViewLevel == eINetChannelViewHostGame) {
			gINetOptionsRequest = true;
			return;
		}
		if (user) {
			gpChat->RequestPrivateGameOptions(user, buffer);
		} else {
			gpChat->RequestPublicGameOptions(buffer);
		}
		if (gINetChannelViewLevel == eINetChannelViewHostGame) {
			DisableINetStartGameButton();
			return;
		}
		if (gINetChannelViewLevel == eINetChannelViewClientGame) {
			if (waiting) {
				ShowINetAwaitingHost();
			}
			EnableINetAcceptGameButton();
		}
		return;
	} else if (!strnicmp(buffer, "ACCEPT", 6)) {
		ch number[12];
		if (gINetChannelViewLevel != eINetChannelViewClientGame) {
			return;
		}
		ShowINetAwaitingHost();
		itoa(gNetUnitCount, number, 10);
		strcat(buffer, number);
		strcat(buffer, " ");
		itoa(gNetTechLevel, number, 10);
		strcat(buffer, number);
		strcat(buffer, " ");
		itoa(gNetStartingCredits, number, 10);
		strcat(buffer, number);
		strcat(buffer, " ");
		itoa(gNetAIPlayers, number, 10);
		strcat(buffer, number);
		strcat(buffer, " ");
		itoa(gNetCrates, number, 10);
		strcat(buffer, number);
		strcat(buffer, " ");
		itoa(gNetWorms, number, 10);
		strcat(buffer, number);
		strcat(buffer, " ");
		strcat(buffer, gNetMap);
		DisableINetAcceptGameButton();
		if (user) {
			gpChat->RequestPrivateGameOptions(user, buffer);
			return;
		}
		gpChat->RequestPublicGameOptions(buffer);
		return;
	} else {
		DebugFatal("SendGameOptionsPublic()", "Invalid Game options type [%s]", options);
	}
}

// 0x00416720
void RequestINetUserKick(void)
{
	ch message[600];
	bf selected = false;
	CInterface *menu = gUIMgr->FindMenu("HOSTINETGAME");
	CListBox *list = NULL;
	if (!menu) menu = gUIMgr->FindMenu("INETLOBBY");
	else list = gUIMgr->FindListBox("playerList", menu);
	if (!list && menu) list = gUIMgr->FindListBox("userWOLlist", menu);

	if (list && list->GetfMultiSelect()) {
		for (u2 index = 0; index < list->GetfEntryCount(); index++) {
			if (list->GetEntrySelected(index)) {
				selected = true;
				if (strnicmp(gLoginName, list->GetEntryString(index), strlen(gLoginName))) {
					gpChat->RequestUserKick(gMyChannelUsers[index]);
				} else {
					ShowINetText("CantKickYourself", message);
				}
			}
		}
	} else if (list && list->GetfSelectedEntry() > 0) {
		selected = true;
		if (strnicmp(gLoginName, list->GetEntryString(list->GetfSelectedEntry() - 1), strlen(gLoginName))) {
			gpChat->RequestUserKick(gMyChannelUsers[list->GetfSelectedEntry() - 1]);
		} else {
			ShowINetText("CantKickYourself", message);
		}
	}

	if (!selected) DisplayInternetMessage(GetTextString(GetTextID("KickMessage"), true), false);
}

// 0x00416940
void RequestINetGameStart(void)
{
	CListBox *list = gUIMgr->FindListBox("playerList", NULL);
	if (list && list->GetfEntryCount() >= 2) {
		gGameRequest = true;
		gpChat->RequestGameStart(gMyChannelUsers[0]);
		gInternetSettingsWritable = false;
		gUIMgr->Back(eUICommandJumpToMenu, "AWAITING_RESPONSE", NULL);
	}
}

// 0x004169A0
void RequestINetUserSquelch(void)
{
	ch message[600];
	u2 index;
	CListBox *list = gUIMgr->FindListBox("playerList", NULL);
	bf selected = false;
	bf botMessageShown = false;
	if (list && list->GetfMultiSelect()) {
		for (index = 0; index < list->GetfEntryCount(); index++) {
			if (list->GetEntrySelected(index)) {
				selected = true;
				if (strnicmp(gLoginName, list->GetEntryString(index), strlen(gLoginName))) {
					if (IsINetUserActionView() && (gMyChannelUsers[index]->flags & CHAT_USER_CHANNELOWNER)) {
						if (!botMessageShown) {
							ShowINetText("CantSquelchBots", message);
							botMessageShown = true;
						}
					} else {
						bf squelched = gpChat->GetSquelch(gMyChannelUsers[index]) == 0;
						gpChat->SetSquelch(gMyChannelUsers[index], !squelched);
						list->SetfRedrawPending(1);
					}
				} else {
					ShowINetText("CantSquelchYourself", message);
				}
			}
		}
	} else if (list && list->GetfSelectedEntry() > 0) {
		if (strnicmp(gLoginName, list->GetEntryString(list->GetfSelectedEntry() - 1), strlen(gLoginName))) {
			selected = true;
			if (IsINetUserActionView() && (gMyChannelUsers[list->GetfSelectedEntry() - 1]->flags & CHAT_USER_CHANNELOWNER)) {
				ShowINetText("CantSquelchBots", message);
			} else {
				bf squelched = gpChat->GetSquelch(gMyChannelUsers[list->GetfSelectedEntry() - 1]) == 0;
				gpChat->SetSquelch(gMyChannelUsers[list->GetfSelectedEntry() - 1], !squelched);
				list->SetfRedrawPending(1);
			}
		} else {
			ShowINetText("CantSquelchYourself", message);
		}
	} else if (gUIMgr->FindMenu("INETLOBBY") && gINetChannelViewLevel != eINetChannelViewNone && gViewingType == eViewingChannel) {
		list = gUIMgr->FindListBox("userWOLlist", gUIMgr->FindMenu("INETLOBBY"));
		if (list && list->GetfMultiSelect()) {
			for (index = 0; index < list->GetfEntryCount(); index++) {
				if (list->GetEntrySelected(index)) {
					selected = true;
					if (strnicmp(gLoginName, list->GetEntryString(index), strlen(gLoginName))) {
						if (IsINetUserActionView() && (gMyChannelUsers[index]->flags & CHAT_USER_CHANNELOWNER)) {
							if (!botMessageShown) {
								ShowINetText("CantSquelchBots", message);
								botMessageShown = true;
							}
						} else {
							bf squelched = gpChat->GetSquelch(gMyChannelUsers[index]) == 0;
							gpChat->SetSquelch(gMyChannelUsers[index], !squelched);
							list->SetfRedrawPending(1);
						}
					} else {
						ShowINetText("CantSquelchYourself", message);
					}
				}
			}
		} else if (list && list->GetfSelectedEntry() > 0) {
			selected = true;
			if (strnicmp(gLoginName, list->GetEntryString(list->GetfSelectedEntry() - 1), strlen(gLoginName))) {
				if (IsINetUserActionView() && (gMyChannelUsers[list->GetfSelectedEntry() - 1]->flags & CHAT_USER_CHANNELOWNER)) {
					ShowINetText("CantSquelchBots", message);
				} else {
					bf squelched = gpChat->GetSquelch(gMyChannelUsers[list->GetfSelectedEntry() - 1]) == 0;
					gpChat->SetSquelch(gMyChannelUsers[list->GetfSelectedEntry() - 1], !squelched);
					list->SetfRedrawPending(1);
				}
			} else {
				ShowINetText("CantSquelchYourself", message);
			}
		}
	}
	if (!selected) {
		ShowINetText("SquelchMessage", message);
	}
}

// 0x00416E70
void RequestINetFindUser(void)
{
	User recipient;
	CEditBox *editBox = gUIMgr->FindEditBox("userName", NULL);
	if (editBox && strlen(editBox->GetfText())) {
		strcpy((ch *)recipient.name, editBox->GetfText());
		gpChat->RequestFind(&recipient);
	}
}

// 0x00416EE0
void RequestINetPageUser(void)
{
	User recipient;
	CEditBox *name = gUIMgr->FindEditBox("userName", NULL);
	if (name && strlen(name->GetfText())) {
		CEditBox *message = gUIMgr->FindEditBox("message", NULL);
		if (message && strlen(message->GetfText())) {
			strcpy((ch *)recipient.name, name->GetfText());
			gpChat->RequestPage(&recipient, message->GetfText());
		}
	}
}

// 0x00416F80
void OnFind(HRESULT result, Channel *channel)
{
	ch nameText[100];
	ch buffer[500];
	bf inGame;
	CListBox *list = gUIMgr->FindListBox("output", NULL);
	if (!gUIMgr->FindMenu("HOSTINETGAME") && !gUIMgr->FindMenu("CLIENTINETGAME")) {
		inGame = false;
	} else {
		inGame = true;
	}
	if (!list) {
		return;
	}
	bf anotherGameLobby = false;
	bf lobbyUser = false;
	bf localUser = false;
	switch (result) {
	case S_OK:
	{
		if (channel == NULL || channel->type != eWOLChannelDuneGame || inGame) {
			gINetFindUserChannel.name[0] = 0;
			RemoveINetFindUserJoinButton();
		} else if (strnicmp(gLoginName, (const ch *)channel->name, strlen(gLoginName)) != 0) {
			gINetFindUserChannel = *channel;
			AddINetFindUserJoinButton();
		} else {
			gINetFindUserChannel.name[0] = 0;
			RemoveINetFindUserJoinButton();
			localUser = true;
		}
		/// #BUG channel can be NULL here.
		ch *name = (ch *)channel->name;
		strtok(name, "\r\n");
		strcpy(nameText, name);
		if (strnicmp("Lob_", name, 4) == 0 && (channel->flags & CHAN_MODE_PRIVATE) != 0 && (channel->flags & CHAN_MODE_KEY) != 0) {
			lobbyUser = true;
			if (strnicmp(kDuneLobbyNamePrefix, name, kDuneLobbyNamePrefixLength) == 0) {
				anotherGameLobby = false;
				strcpy(nameText, GetDuneLobbyDisplayName(name));
			} else {
				anotherGameLobby = true;
			}
		}
		if (anotherGameLobby) {
			strcpy(buffer, GetTextString(GetTextID("AnotherGameLobby"), true));
		} else if (lobbyUser) {
			sprintf(buffer, "%s %s", GetTextString(GetTextID("UserInLobby"), true), nameText);
		} else if (!localUser) {
			sprintf(buffer, "%s %s", GetTextString(GetTextID("UserInChannel"), true), nameText);
		} else {
#if DUNE_PATCH <= 102
			list->SetEntry(GetTextString(GetTextID("UserNotChannel"), true), 0, 0);
#else
			sprintf(buffer, "%s", GetTextString(GetTextID("UserNotChannel"), true));
#endif
		}
		list->SetEntry(buffer, 0, 0);
		list->SetFirstVisible(list->GetfEntryCount());
		break;
	}
	case CHAT_S_FIND_NOTHERE:
		gINetFindUserChannel.name[0] = 0;
		RemoveINetFindUserJoinButton();
		list->SetEntry(GetTextString(GetTextID("UserNotFound"), true), 0, 0);
		list->SetFirstVisible(list->GetfEntryCount());
		break;
	default:
		gINetFindUserChannel.name[0] = 0;
		RemoveINetFindUserJoinButton();
		break;
	case CHAT_S_FIND_OFF:
		gINetFindUserChannel.name[0] = 0;
		RemoveINetFindUserJoinButton();
		list->SetEntry(GetTextString(GetTextID("UserFindHide"), true), 0, 0);
		list->SetFirstVisible(list->GetfEntryCount());
		break;
	case CHAT_S_FIND_NOCHAN:
		gINetFindUserChannel.name[0] = 0;
		RemoveINetFindUserJoinButton();
		list->SetEntry(GetTextString(GetTextID("UserNotChannel"), true), 0, 0);
		list->SetFirstVisible(list->GetfEntryCount());
		break;
	}
}

// 0x00417610
void OnPageSend(HRESULT result)
{
	if (gGameState == GameStateMainLoop && gGameLoopActive) {
		switch (result) {
		case S_OK:
			QueueMessage(GetTextString(GetTextID("PageSuccess"), true), -1);
			return;
		case CHAT_S_PAGE_NOTHERE:
			QueueMessage(GetTextString(GetTextID("UserNotFound"), true), -1);
			return;
		case CHAT_S_PAGE_OFF:
			QueueMessage(GetTextString(GetTextID("UserPageHide"), true), -1);
			return;
		}
		return;
	}
	CListBox *list = gUIMgr->FindListBox("output", NULL);
	if (!list) return;
	switch (result) {
	case S_OK:
		list->SetEntry(GetTextString(GetTextID("PageSuccess"), true), 0, 0);
		list->SetFirstVisible(list->GetfEntryCount());
		return;
	case CHAT_S_PAGE_NOTHERE:
		list->SetEntry(GetTextString(GetTextID("UserNotFound"), true), 0, 0);
		list->SetFirstVisible(list->GetfEntryCount());
		return;
	case CHAT_S_PAGE_OFF:
		list->SetEntry(GetTextString(GetTextID("UserPageHide"), true), 0, 0);
		list->SetFirstVisible(list->GetfEntryCount());
		return;
	}
}

// 0x00417950
void OnPaged(HRESULT result, User *user, const ch *text)
{
	ch buffer[600];

	if (result != S_OK) return;
	if (gGameState == GameStateMainLoop) {
		if (gGameLoopActive) {
			strcpy(gPageUser, (const ch *)user->name);
			strcpy(gSendingPageToPlayer, (const ch *)user->name);
			strcat(gSendingPageToPlayer, " : ");
			sprintf(gPageMessage, "%s : <%s> %s", user->name, GetTextString(GetTextID("Paged"), true), text);
			strcpy(gPageSendMessage, "");
			gPageMessageActive = true;
			QueueMessage(gPageMessage, -1);
		}
		return;
	}
	CInterface *menu = gUIMgr->FindMenu("HOSTINETGAME");
	if (!menu) menu = gUIMgr->FindMenu("CLIENTINETGAME");
	if (!menu) menu = gUIMgr->FindMenu("INETLOBBY");
	if (!menu) return;
	CListBox *list = gUIMgr->FindListBox("responseList", menu);
	if (!list) return;
	sprintf(buffer, "%s : <%s> %s", user->name, GetTextString(GetTextID("Paged"), true), text);
	list->SetEntry(buffer, 0, 0);
	if (list->GetfDragging()) return;
	list->SetFirstVisible(list->GetfEntryCount());
}

// 0x00417C40
bf StartClientINetGame(const ch *hostName)
{
	ch sessionName[52];
	switch (gNetNetworkType) {
	case WIGNET_INET: {
		gUIMgr->QueueMenu(eUICommandJumpToMenu, "LOADING", NULL);
		CallBack(false);
		gIsNetworkGame = true;
		gGameState = GameStateMainLoop;
		gpChat->RequestChannelLeave();
#if DUNE_PATCH > 102
		if (!gModelUseDirectPlayForInternet) {
			gWigNet->SetMode(false, 4, true, false);
			gWigNet->InitUDP();
			for (u4 player = 0; player < gTotalPlayers; player++) {
				gWigNet->AddMember(gINetPlayerState[player].name, gINetPlayerState[player].ip);
			}
		} else {
#endif
			gWigNet->CloseSession(0);
			gWigNet->SetMode(false, 4, true, false);
			gUIMgr->SetNetworkType();
			sprintf(sessionName, "%s's Game", hostName);
			DWORD started = GetTickCount();
			gWigNet->DestroySessionList();
			bf found = false;
			while (!found) {
				TWignetSession *session = gWigNet->GetSessionList(NULL);
				while (session) {
					if (!strcmp(session->fName, sessionName)) {
						found = true;
						session = NULL;
					} else {
						session = session->fNext;
					}
				}
				if (abs(started - GetTickCount()) > kINetSessionTimeoutMs) {
					gUIMgr->QueueMenu(eUICommandJumpToMenu, "NO_FIND_GAME", NULL);
					gUIMgr->DoPendingMenu();
					while (gUIMgr->FindMenu("NO_FIND_GAME")) CallBack(false);
					return false;
				}
			}
			if (found) gWigNet->SetSessionName(gLoginName, sessionName, NULL);
#if DUNE_PATCH > 102
		}
#endif
		break;
	}
	}
	gUIMgr->LoadMission(gNetMap);
	return true;
}

// 0x00417E50
void StartHostINetGame(void)
{
	ch sessionName[200];
	if (gTotalPlayers < 2 || !gNetMap[0]) return;
	switch (gNetNetworkType) {
	default:
		DebugFatal("StartHostINetGame()", "Not setup as Internet");
		break;
	case WIGNET_INET: {
		gGameState = GameStateMainLoop;
		gIsNetworkGame = true;
		gpChat->RequestChannelLeave();
#if DUNE_PATCH > 102
		if (!gModelUseDirectPlayForInternet) {
			gWigNet->SetMode(true, 4, false, true);
			gWigNet->InitUDP();
			for (u4 i = 0; i < gTotalPlayers; i++) {
				gWigNet->AddMember(gINetPlayerState[i].name, gINetPlayerState[i].ip);
			}
		} else {
#endif
			sprintf(sessionName, "%s's Game", gLoginName);
			gWigNet->CloseSession(0);
			gWigNet->SetMode(true, 4, false, true);
			gUIMgr->SetNetworkType();
			gWigNet->SetSessionName(gLoginName, sessionName, NULL);
#if DUNE_PATCH > 102
		}
#endif
	}
	}
	gUIMgr->LoadMission(gNetMap);
}

// 0x00417F80
bf IsINetUserSquelched(const ch *name)
{
	for (u4 i = 0; i < gMyChannelUserCount; i++) {
		if (strcmp((const ch *)gMyChannelUsers[i]->name, name) == 0) {
			if (gpChat->GetSquelch(gMyChannelUsers[i]) == 0) {
				return true;
			} else {
				return false;
			}
		}
	}
	return true;
}

// 0x00418010
void SetAllowFindUser(bf enabled)
{
	gAllowFindUser = enabled;
	gpChat->SetFindPage(enabled, gAllowPageUser);
	CTextBox *textBox = gUIMgr->FindTextBox("allowfind", NULL);
	if (textBox == NULL) {
		return;
	}
	if (gAllowFindUser) {
		textBox->SetfText(GetTextString(GetTextID("FindOnState"), true));
	} else textBox->SetfText(GetTextString(GetTextID("FindOffState"), true));
}

// 0x00418140
void SetAllowPageUser(bf enabled)
{
	gAllowPageUser = enabled;
	gpChat->SetFindPage(gAllowFindUser, enabled);
	CTextBox *textBox = gUIMgr->FindTextBox("allowpage", NULL);
	if (textBox == NULL) {
		return;
	}
	if (gAllowPageUser) {
		textBox->SetfText(GetTextString(GetTextID("PageOnState"), true));
	} else textBox->SetfText(GetTextString(GetTextID("PageOffState"), true));
}

// 0x00418270
void SetMicrophone(bf enabled)
{
	gMicrophone = enabled;
	CTextBox *textBox = gUIMgr->FindTextBox("micText", NULL);
	if (textBox != NULL) {
		if (gMicrophone) {
			textBox->SetfText(GetTextString(GetTextID("MicOnState"), true));
		} else textBox->SetfText(GetTextString(GetTextID("MicOffState"), true));
	}
}

// 0x00418380
void SetShowLatency(bf enabled)
{
	gShowLatency = enabled;
	if (gViewingTypeBackup == eViewingDuneGameChannels) {
		RefreshINetChannelList(eWOLChannelDuneGame, 1);
	} else if (gViewingTypeBackup == eViewingOtherGameChannels) {
		RefreshINetChannelList(gChannelIndexes[gSelectedChannelType], 1);
	}
}

// 0x004183C0
void ReturnPageMessage(void)
{
	User recipient;
	CEditBox *editBox = gUIMgr->FindEditBox("pageEdit", NULL);
	if (editBox != NULL && strlen(editBox->GetfText()) != 0) {
		/// #DECOMP The page recipient is identified by name. Other fields are uninitialised.
		strcpy((ch *)recipient.name, gPageUser);
		gpChat->RequestPage(&recipient, gPageSendMessage);
		strcpy(gPageSendMessage, "");
		strcpy(gPageMessage, "");
	}
}

// 0x00418480
bf IsIngameInternetGame(void)
{
	return gGameState == GameStateMainLoop && gGameType == GameTypeInternet;
}

// NO_OUT_OF_LINE_COUNTERPART
void FORCE_STRING_PAGE_INGAME(ch *a)
{
	strcpy(a, "PAGE_INGAME");
}

// 0x004184A0
void ViewHTML(const ch *name)
{
#if DUNE_PATCH > 102
	ch tempname[MAX_PATH + 10];
#endif
	ch exe[MAX_PATH + 1];
	ch commandLine[MAX_PATH + 10];
	STARTUPINFO si;
	PROCESS_INFORMATION pi;

#if DUNE_PATCH > 102
	sprintf(tempname, "%sDune2000.htm", gRES_PATH);
	if ((u4)FindExecutable(tempname, NULL, exe) > 32) {
#else
	if ((u4)FindExecutable("data\\Dune2000.htm", NULL, exe) > 32) {
#endif
		sprintf(commandLine, "[open] %s", name);
		ZeroMemory(&si, sizeof(si));
		si.cb = sizeof(si);
		if (CreateProcess(exe, commandLine, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
			HANDLE process = pi.hProcess;
			if (process) {
				bf done = false;
#if DUNE_PATCH <= 102
				OutputDebugString("Got process.\n");
#endif
				gpChat->PumpMessages();
				WaitForInputIdle(process, kINetProgramStartTimeoutMs);
#if DUNE_PATCH <= 102
				OutputDebugString("Waiting....\n");
#endif
				while (!done) {
					WindowsMessageLoop();
					gpChat->PumpMessages();
					Sleep(500);
					DWORD active;
					GetExitCodeProcess(process, &active);
#if DUNE_PATCH <= 102
					if (active != STILL_ACTIVE) {
						OutputDebugString("Process Done\n");
						done = true;
					}
#else
					if (active != STILL_ACTIVE) done = true;
#endif
#if DUNE_PATCH <= 102
					if (GetTopWindow(NULL) == MainWindow) {
						OutputDebugString("Dune2000 Top\n");
						done = true;
					}
#else
					if (GetTopWindow(NULL) == MainWindow) done = true;
#endif
					WindowsMessageLoop();
				}
#if DUNE_PATCH <= 102
				OutputDebugString("Shutting Down\n");
#endif
				WindowsMessageLoop();
				if (GetTopWindow(NULL) != MainWindow) {
#if DUNE_PATCH <= 102
					OutputDebugString("Pushing To Front.......\n");
#endif
					WindowsMessageLoop();
					SetForegroundWindow(MainWindow);
					ShowWindow(MainWindow, SW_RESTORE);
					WindowsMessageLoop();
				}
			}
			return;
		}
	}
	gUIMgr->QueueMenu(eUICommandBackToAndJumpTo, "INETLOBBY", "NO_BROWSER");
}

// 0x00418630
void LaunchDune2KLadder(void)
{
	ViewHTML(GetTextString(GetTextID("Dune2000LadderURL"), true));
}

// 0x00418660
void LaunchChatHelp(void)
{
	ViewHTML(GetTextString(GetTextID("OnlineHelpURL"), true));
}

// 0x00418690
void LaunchGameBrowse(void)
{
	ViewHTML(gINetChannelURLs[gSelectedChannelType]);
}

// 0x004186B0
void DownloadCancel(const ch *argument)
{
	ShutdownNetDownloadSink();
	gUIMgr->QueueMenu(eUICommandBackToAndJumpTo, "MAINMENU", "MULTIPLAYERTYPE");
}

// 0x004186D0
void DownloadAbort(void)
{
	ShutdownNetDownloadSink();
	gGameState = GameStateQuit;
}

// 0x004186D0
void DownloadFinished(void)
{
	ShutdownNetDownloadSink();
	gGameState = GameStateQuit;
}

// 0x004186E0
void DownloadStart(void)
{
	gINetDownloadActive = true;
	SetupNetDownloadSink();
	gINetUpdateIndex = 0;
	sprintf(gINetDownloadFullPath, "%s\\%s", gUpdates[0]->patchpath, gUpdates[0]->patchfile);
	CreateDirectoryA((const ch *)gUpdates[gINetUpdateIndex]->localpath, NULL);
	HRESULT result = gpDownload->DownloadFile((const ch *)gUpdates[gINetUpdateIndex]->Server,
		(const ch *)gUpdates[gINetUpdateIndex]->login, (const ch *)gUpdates[gINetUpdateIndex]->password,
#ifdef DUNE_US
		gINetDownloadFullPath, (const ch *)gUpdates[gINetUpdateIndex]->patchfile, "SOFTWARE\\Westwood\\Dune2000");
#else
		gINetDownloadFullPath, (const ch *)gUpdates[gINetUpdateIndex]->patchfile, "SOFTWARE\\Westwood\\Dune 2000");
#endif
	if (result != S_OK) {
		if (result == DOWNLOAD_STATUSERROR) ShowErrorMessage("DownloadFile call : DOWNLOAD_STATUSERROR");
		else if (result == DOWNLOAD_PARAMERROR) ShowErrorMessage("DownloadFile call : DOWNLOAD_PARAMERROR");
		else ShowErrorMessage("DownloadFile call : Unknown Error");
	}
	gINetDownloadEndState = eINetDownloadPending;
	gUIMgr->QueueMenu(eUICommandBackMenuAndJumpTo, "DOWNLOAD", NULL);
}

// 0x004187D0
void DownloadEnd(void)
{
	ch buffer[600];
	sprintf(buffer, "%s\\%s", gUpdates[gINetUpdateIndex]->localpath, gUpdates[gINetUpdateIndex]->patchfile);
	DeleteFileA(buffer);
	MoveFileA((const ch *)gUpdates[gINetUpdateIndex]->patchfile, buffer);
	if ((gINetUpdateIndex + 1) < gINetUpdateCount) {
		gINetUpdateIndex++;
#ifndef DUNE_US
		CreateDirectoryA((const ch *)gUpdates[gINetUpdateIndex]->localpath, NULL);
#endif
		/// #BUG Requests the path of the first file again; DownloadStart sets it only once.
		gpDownload->DownloadFile((const ch *)gUpdates[gINetUpdateIndex]->Server,
			(const ch *)gUpdates[gINetUpdateIndex]->login, (const ch *)gUpdates[gINetUpdateIndex]->password,
#ifdef DUNE_US
			gINetDownloadFullPath, (const ch *)gUpdates[gINetUpdateIndex]->patchfile, "SOFTWARE\\Westwood\\Wchat");
#else
			gINetDownloadFullPath, (const ch *)gUpdates[gINetUpdateIndex]->patchfile, "SOFTWARE\\Westwood\\Dune 2000");
#endif
	} else {
		gUIMgr->QueueMenu(eUICommandJumpToMenu, "DOWNLOAD_FINISHED", NULL);
	}
}

// NO_OUT_OF_LINE_COUNTERPART
void FORCE_STRINGS_FOR_DOWNLOAD_PROGRESS(ch *a)
{
	strcpy(a, "bytes");
	strcpy(a, "timeLeft");
}

// 0x004188C0
void DownloadProgressUpdate(s4 bytesread, s4 totalsize, s4 timetaken, s4 timeleft)
{
	ch buffer[600];
	if (IsCurrentlyShown("DOWNLOAD")) {
		CGroupBox *bar = gUIMgr->FindGroupBox("bar", NULL);
		if (bar) {
			bar->SetfWidth(220 * bytesread / totalsize);
			bar->SetfRedrawPending(1);
		}
		bar = gUIMgr->FindGroupBox("backbar", NULL);
		if (bar) bar->SetfRedrawPending(1);
		CTextBox *text = gUIMgr->FindTextBox("downloading", NULL);
		sprintf(buffer, "%s %d %s %d", GetTextString(GetTextID("Downloadingfile"), true), gINetUpdateIndex + 1,
			GetTextString(GetTextID("Of"), true), gINetUpdateCount);
		if (text) text->SetText(buffer);
		text = gUIMgr->FindTextBox("bytes", NULL);
		sprintf(buffer, "%s %d/%d", GetTextString(GetTextID("Bytes"), true), bytesread, totalsize);
		if (text) text->SetText(buffer);
		text = gUIMgr->FindTextBox("timeLeft", NULL);
		sprintf(buffer, "%s %d %s", GetTextString(GetTextID("TimeLeft"), true), timeleft,
			GetTextString(GetTextID("SecondsRemaining"), true));
		if (text) text->SetText(buffer);
	}
}

// 0x00418AF0
void DeleteINetChannelUsers(void)
{
	for (u4 i = 0; i < gMyChannelUserCount; i++) {
		delete gMyChannelUsers[i];
	}
	if (gMyChannelUsers) {
		MemoryFree(gMyChannelRanks);
		MemoryFree(gMyChannelUsers);
	}
	gMyChannelUsers = NULL;
	gMyChannelRanks = NULL;
	gMyChannelUserCount = 0;
}

// 0x00418B60
void JoinFindGame(void)
{
	if (gINetFindUserChannel.name[0]) {
		if (gINetFindUserChannel.flags & CHAN_MODE_KEY) {
			gINetSetupForJoin = true;
			gpChat->RequestChannelLeave();
			gUIMgr->QueueMenu(eUICommandBackToAndJumpTo, "INETLOBBY", "JOINGAME");
			DisableHostButtons();
		} else {
			gpChat->RequestChannelLeave();
			gpChat->RequestChannelJoin(&gINetFindUserChannel);
#if DUNE_PATCH > 102
			debugprint("Joining find game channel");
#endif
			SetINetAwaitingResponse(eINetResponseGameJoin);
			DisableHostButtons();
		}
	}
}

// 0x00418BF0
void DisplayInternetMessage(const ch *message, bf forceLobby)
{
	CListBox *list;

	if (gUIMgr->FindMenu("HOSTINETGAME") && !forceLobby) {
		list = gUIMgr->FindListBox("responseList", gUIMgr->FindMenu("HOSTINETGAME"));
	} else if (gUIMgr->FindMenu("CLIENTINETGAME") && !forceLobby) {
		list = gUIMgr->FindListBox("responseList", gUIMgr->FindMenu("CLIENTINETGAME"));
	} else if (gUIMgr->FindMenu("INETLOBBY")) {
		list = gUIMgr->FindListBox("responseList", gUIMgr->FindMenu("INETLOBBY"));
	} else {
		return;
	}
	if (!list) return;
	list->SetEntry(message, 0, 0);
	if (list->GetfDragging()) return;
	list->SetFirstVisible(list->GetfEntryCount());
}

// 0x00418DC0
void SetINetAwaitingResponse(s4 responseReason)
{
	gINetAwaitingResponse = responseReason;
	if (!gUICommandDispatchActive && gGameState == GameStateBriefing && !gINetDownloadActive && !gINetAwaitingResponseSuppressed &&
		!gUIMgr->FindMenu("HOSTINETGAME") && !gUIMgr->FindMenu("CLIENTINETGAME") && !gUIMgr->FindMenu("AWAITING_RESPONSE")) {
		gUIMgr->Back(eUICommandJumpToMenu, "AWAITING_RESPONSE", NULL);
	}
}

// 0x00418E40
void CompleteINetAwaitingResponse(s4 responseReason)
{
	if (!gINetLobbyRejoinPending && !gINetLobbyAutoJoinPending && IsCurrentlyShown("AWAITING_RESPONSE")) {
		if ((gINetAwaitingResponse != eINetResponseGameCreation && gINetAwaitingResponse != eINetResponseGameJoin) || gINetAwaitingResponse == responseReason) {
			gUIMgr->Back(eUICommandBackMenu, "", NULL);
			gINetAwaitingResponse = eINetResponseUnspecified;
		}
	}
}

// 0x00418EA0
void ShowINetAwaitingHost(void)
{
	if (gUIMgr->FindMenu("AWAITING_HOST") == NULL) {
		gUIMgr->Back(eUICommandJumpToMenu, "AWAITING_HOST", NULL);
	}
}

// 0x00418ED0
void CloseINetAwaitingHost(void)
{
	if (IsCurrentlyShown("AWAITING_HOST")) {
		gUIMgr->Back(eUICommandBackMenu, "", NULL);
	}
}

// 0x00418F00
void SetLangFilter(bf enabled)
{
	if (gLanguageFilter == enabled) {
		return;
	}
	gLanguageFilter = enabled;
	if (gpChat->SetLangFilter(enabled) != S_OK) {
		ShowErrorMessage("SetLangFilter: ERROR");
		return;
	}
	CTextBox *textBox = gUIMgr->FindTextBox("langText", NULL);
	if (textBox != NULL) {
		if (gLanguageFilter) {
			textBox->SetfText(GetTextString(GetTextID("LangOnState"), true));
		} else textBox->SetfText(GetTextString(GetTextID("LangOffState"), true));
	}
}

// 0x00419040
void SetShowAllGames(bf enabled)
{
	if (gShowAllGames == enabled) {
		return;
	}
	gShowAllGames = enabled;
	RefreshINetLobbyList(false, true);
	CTextBox *textBox = gUIMgr->FindTextBox("showText", NULL);
	if (textBox != NULL) {
		if (gShowAllGames) {
			textBox->SetfText(GetTextString(GetTextID("ShowOnState"), true));
		} else textBox->SetfText(GetTextString(GetTextID("ShowOffState"), true));
	}
}

// 0x00419160
void ClearINetLobbyLists(void)
{
	CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
	CListBox *list = gUIMgr->FindListBox("WOLlist", menu);
	ClearList(list);
	menu = gUIMgr->FindMenu("INETLOBBY");
	list = gUIMgr->FindListBox("userWOLlist", menu);
	ClearList(list);
	DeleteINetLists();
}

// 0x004191E0
void ShowErrorMessage(const ch *message)
{
	if (!gUICommandDispatchActive) {
		strcpy(gLastUIError, message);
		gUIMgr->QueueMenu(eUICommandJumpToMenu, "ERROR_MESSAGE", NULL);
	}
}

// 0x00419230
void BanUser(void)
{
	ch buffer[600];
	bf selected = false;
	CListBox *list = NULL;
	if (gUIMgr->FindMenu("HOSTINETGAME")) {
		CInterface *menu = gUIMgr->FindMenu("HOSTINETGAME");
		list = gUIMgr->FindListBox("playerList", menu);
	} else if (gUIMgr->FindMenu("INETLOBBY")) {
		CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
		list = gUIMgr->FindListBox("userWOLlist", menu);
	}
	if (list && list->GetfMultiSelect()) {
		for (u2 index = 0; index < list->GetfEntryCount(); index++) {
			if (list->GetEntrySelected(index)) {
				selected = true;
				if (strncmp(gLoginName, list->GetEntryString(index), strlen(gLoginName)) != 0) {
					sprintf(buffer, GetTextString(GetTextID("YouBannedUser"), true), gMyChannelUsers[index]->name);
					DisplayInternetMessage(buffer, false);
					gpChat->RequestChannelBan((const ch *)gMyChannelUsers[index]->name, 1);
					gpChat->RequestUserKick(gMyChannelUsers[index]);
				} else {
					sprintf(buffer, GetTextString(GetTextID("CantBanYourself"), true));
					DisplayInternetMessage(buffer, false);
				}
			}
		}
	} else if (list && list->GetfSelectedEntry() > 0) {
		selected = true;
		if (strncmp(gLoginName, list->GetEntryString(list->GetfSelectedEntry() - 1), strlen(gLoginName)) != 0) {
			sprintf(buffer, GetTextString(GetTextID("YouBannedUser"), true), gMyChannelUsers[list->GetfSelectedEntry() - 1]->name);
			DisplayInternetMessage(buffer, false);
			gpChat->RequestChannelBan((const ch *)gMyChannelUsers[list->GetfSelectedEntry() - 1]->name, 1);
			gpChat->RequestUserKick(gMyChannelUsers[list->GetfSelectedEntry() - 1]);
		} else {
			sprintf(buffer, GetTextString(GetTextID("CantBanYourself"), true));
			DisplayInternetMessage(buffer, false);
		}
	}
	if (!selected) {
		DisplayInternetMessage(GetTextString(GetTextID("BanMessage"), true), false);
	}
}

// 0x00419530
void RemoveUserFromList(User *user)
{
	if (user == NULL || (user->flags & CHAT_USER_MYSELF) != 0) {
		return;
	}
	if (gINetChannelViewLevel == eINetChannelViewHostGame || gINetChannelViewLevel == eINetChannelViewClientGame) {
		RefreshINetUserList(&gLastINetChannel);
		return;
	}
	for (u4 i = 0; i < gMyChannelUserCount; i++) {
		if (strcmpi((const ch *)user->name, (const ch *)gMyChannelUsers[i]->name) == 0) {
			/// #DECOMP Each array has three spare bytes after removing one player.
			User **users = (User **)MemoryAlloc(gMyChannelUserCount * sizeof(User *) - 1, "RemoveUserFromList(..) : tMyChannelUsers");
			s4 *ranks = (s4 *)MemoryAlloc(gMyChannelUserCount * sizeof(s4) - 1, "RemoveUserFromList(..) : tMyChannelRanks");
			u2 retained = 0;
			for (u2 link = 0; link < gMyChannelUserCount - 1; link++) {
				ranks[link] = kINetRankUnknown;
			}
			for (u2 index = 0; index < gMyChannelUserCount; index++) {
				if (strcmpi((const ch *)user->name, (const ch *)gMyChannelUsers[index]->name) != 0) {
					users[retained] = new User;
					*users[retained] = *gMyChannelUsers[index];
					users[retained]->next = NULL;
					ranks[retained] = gMyChannelRanks[index];
					retained++;
				}
			}
			for (i = 0; i < gMyChannelUserCount; i++) {
				delete gMyChannelUsers[i];
			}
			if (gMyChannelUsers != NULL) {
				MemoryFree(gMyChannelUsers);
				MemoryFree(gMyChannelRanks);
			}
			gMyChannelUsers = users;
			gMyChannelRanks = ranks;
			gMyChannelUserCount = retained;
			for (link = 1; link < gMyChannelUserCount; link++) {
				gMyChannelUsers[link - 1]->next = gMyChannelUsers[link];
			}
			/// #BUG Removing the last player dereferences the pointer before the empty list.
			gMyChannelUsers[gMyChannelUserCount - 1]->next = NULL;
			UpdateScreenUsers();
			return;
		}
	}
}

// NO_OUT_OF_LINE_COUNTERPART
void FORCE_STRINGS_FOR_WCHAT_UNKNOWN(ch *destination)
{
	strcpy(destination, "%d %s");
	strcpy(destination, "timeleft");
}

// 0x00419770
void DeleteINetLists(void)
{
	for (u2 i = 0; i < gUserChatChannelCount; i++) {
		delete gChatChannels[i];
	}
	if (gChatChannels != NULL) {
		MemoryFree(gChatChannels);
	}
	gChatChannels = NULL;
	gUserChatChannelCount = 0;
	for (i = 0; i < gGameChannelCount; i++) {
		delete gGameChannels[i];
	}
	if (gGameChannels != NULL) {
		MemoryFree(gGameChannels);
	}
	gGameChannels = NULL;
	gGameChannelCount = 0;
	for (u4 userIndex = 0; userIndex < gMyChannelUserCount; userIndex++) {
		delete gMyChannelUsers[userIndex];
	}
	if (gMyChannelUsers != NULL) {
		MemoryFree(gMyChannelRanks);
		MemoryFree(gMyChannelUsers);
	}
	gMyChannelUsers = NULL;
	gMyChannelRanks = NULL;
	gMyChannelUserCount = 0;
}

// 0x00419880
void LeaveINetChannelAndClearLists(void)
{
	gpChat->RequestChannelLeave();
	DisableHostButtons();
	DeleteINetLists();
	UpdateScreenUsers();
	RefreshINetChannelListBox();
}

// 0x004198B0
void InitINetCOMModule(void *instance)
{
	if (!gINetCOMInitialized) {
		gINetCOMInitialized = true;
		_Module.Init(NULL, instance);
	}
}

// 0x004198F0
bf IsINetUserActionView(void)
{
	switch (gINetChannelViewLevel) {
	case eINetChannelViewNone:
	case eINetChannelViewUserChat:
	case eINetChannelViewHostGame:
	case eINetChannelViewClientGame:
		return false;
	case eINetChannelViewLobby:
	case eINetChannelViewOfficialChat:
	default:
		return true;
	}
}

// 0x00419920
bf IsDuneLobbyChannel(Channel *channel)
{
	if (strnicmp(kDuneLobbyNamePrefix, (const ch *)channel->name, kDuneLobbyNamePrefixLength) == 0) {
		return true;
	}
	return false;
}

// 0x00419940
void AddINetChannelUser(User *user)
{
	bf used[kPlayerColourCount];
	if (gINetChannelViewLevel != eINetChannelViewHostGame && gINetChannelViewLevel != eINetChannelViewClientGame) return;
	bf present = false;
	InitUsedColours(used);
	const ch *name = (const ch *)user->name;
	for (u1 index = 0; index < kINetPlayerSlots; index++) {
		if (strlen(gINetPlayerState[index].name)) used[gINetPlayerState[index].colour] = true;
		if (!strcmpi(gINetPlayerState[index].name, name)) present = true;
	}
	if (present) return;
	for (u1 slot = 0; slot < kINetPlayerSlots; slot++) {
		if (!strlen(gINetPlayerState[slot].name)) {
			strcpy(gINetPlayerState[slot].name, name);
			gINetPlayerState[slot].side = rand() % 3;
			gINetPlayerState[slot].handicap = ePlayerHandicapNormal;
			gINetPlayerState[slot].rank = kINetRankUnknown;
			gINetPlayerState[slot].colour = rand() % kPlayerColourCount;
			while (used[gINetPlayerState[slot].colour]) gINetPlayerState[slot].colour = rand() % kPlayerColourCount;
			return;
		}
	}
}

// 0x00419AB0
void UpdateINetSideChecks(void)
{
	CInterface *menu = gUIMgr->FindMenu("HOSTINETGAME");
	if (!menu) menu = gUIMgr->FindMenu("CLIENTINETGAME");
	if (!menu) return;
	CCheckBox *atreides = gUIMgr->FindCheckBox("atreidesCheck", menu);
	CCheckBox *harkonnen = gUIMgr->FindCheckBox("harkonnenCheck", menu);
	CCheckBox *ordos = gUIMgr->FindCheckBox("ordosCheck", menu);
	switch (gNetPlayerSide) {
	case eSideHouseAtreides:
		atreides->SetfCheckedState(1);
		harkonnen->SetfCheckedState(0);
		ordos->SetfCheckedState(0);
		break;
	case eSideHouseHarkonnen:
		atreides->SetfCheckedState(0);
		harkonnen->SetfCheckedState(1);
		ordos->SetfCheckedState(0);
		break;
	case eSideHouseOrdos:
		atreides->SetfCheckedState(0);
		harkonnen->SetfCheckedState(0);
		ordos->SetfCheckedState(1);
		break;
	}
}

// 0x00419C00
ch *GetDuneLobbyDisplayName(ch *name)
{
	if (strnicmp(kDuneLobbyNamePrefix, name, kDuneLobbyNamePrefixLength) == 0) {
		s4 number = GetDuneLobbyNumber(name);
		s4 group = number / kDuneLobbyNamesPerGroup;
		sprintf(gLobbyDisplayName, kDuneLobbyNamePrefix "%d", number % kDuneLobbyNamesPerGroup);
		strcpy(gLobbyDisplayName, GetTextString(GetTextID(gLobbyDisplayName), true));
		if (group > 0) {
			sprintf(gLobbyDisplayName, "%s_%d", gLobbyDisplayName, group + 1);
		}
		return gLobbyDisplayName;
	}
	return NULL;
}

// 0x00419CC0
s4 GetDuneLobbyNumber(ch *name)
{
	if (strnicmp(kDuneLobbyNamePrefix, name, kDuneLobbyNamePrefixLength) == 0) {
		return atol(name + kDuneLobbyNamePrefixLength);
	}
	return 0;
}

// 0x00419CF0
void CreateNewChannel(void)
{
#if DUNE_PATCH > 102
	if (gAutopingEnabled && gViewingType == eViewingChannel &&
		gViewingTypeBackup == eViewingChannel && gINetChannelViewLevel == eINetChannelViewNone) {
		DisplayInternetMessage(GetTextString(GetTextID("HaveToBeInLobby"), true), false);
		return;
	}
#endif
	switch (gViewingType) {
	case eViewingTop:
	case eViewingOfficialChatChannels:
	case eViewingUserChatChannels:
		gUIMgr->QueueMenu(eUICommandJumpToMenu, "NEWCHAT", NULL);
		return;
	case eViewingLobbies:
	case eViewingGameTypes:
	case eViewingDuneGameChannels:
	case eViewingOtherGameChannels:
		break;
	case eViewingChannel:
		switch (gINetChannelViewLevel) {
		case eINetChannelViewNone: case eINetChannelViewOfficialChat: case eINetChannelViewUserChat:
			gUIMgr->QueueMenu(eUICommandJumpToMenu, "NEWCHAT", NULL);
			break;
		case eINetChannelViewLobby:
			if (gSpawnCheckEnabled && gSpawnedGame && !IsGameCDAvailable(false)) gUIMgr->QueueMenu(eUICommandJumpToMenu, "CD_REQUIRED", NULL);
			else gUIMgr->QueueMenu(eUICommandJumpToMenu, "HOSTGAME", NULL);
			break;
		}
		return;
	default:
		return;
	}
	DisplayInternetMessage(GetTextString(GetTextID("HaveToBeInLobby"), true), false);
}

// 0x00419DF0
void StartRegisterProg(void)
{
	SetupNetUtilSink();
	gINetTournamentPingActive = true;
	gINetServerPingResult = false;
	gINetServerPingComplete = false;
	s4 handle;
	gpNetUtil->RequestPing("irc.westwood.com", kINetPingTimeoutMs, &handle);
	gINetServerPingHandle = handle;
	DWORD started = GetTickCount();
	while (!gINetServerPingComplete) {
		gpNetUtil->PumpMessages();
		if (abs(started - GetTickCount()) > kINetPingWaitMs) {
			gINetServerPingComplete = true;
			gINetServerPingResult = false;
		}
	}
	gINetTournamentPingActive = false;
	ShutdownNetUtilSink(1);
	if (!gINetServerPingResult) {
		gUIMgr->QueueMenu(eUICommandJumpToMenu, "NO_INTERNET", NULL);
	} else {
		ch path[MAX_PATH + 1] = "";
		DWORD bytes = MAX_PATH;
		HKEY key;
		if (!RegOpenKey(HKEY_LOCAL_MACHINE, "SOFTWARE\\Westwood\\Register", &key)) {
			RegQueryValueEx(key, "InstallPath", NULL, NULL, (BYTE *)path, &bytes);
			RegCloseKey(key);
		}
		STARTUPINFO startup;
		PROCESS_INFORMATION process;
		memset(&startup, 0, sizeof(startup));
		startup.cb = sizeof(startup);
		if (CreateProcess(path, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process)) {
			HANDLE processHandle = process.hProcess;
			if (processHandle) {
				bf done = false;
#if DUNE_PATCH <= 102
				OutputDebugString("Got process.\n");
#endif
				WaitForInputIdle(processHandle, kINetProgramStartTimeoutMs);
#if DUNE_PATCH <= 102
				OutputDebugString("Waiting....\n");
#endif
				while (!done) {
					WindowsMessageLoop();
					Sleep(500);
					DWORD exitCode;
					GetExitCodeProcess(processHandle, &exitCode);
#if DUNE_PATCH <= 102
					if (exitCode != STILL_ACTIVE) {
						OutputDebugString("Process Done\n");
						done = true;
					}
#else
					if (exitCode != STILL_ACTIVE) done = true;
#endif
#if DUNE_PATCH <= 102
					if (GetTopWindow(NULL) == MainWindow) {
						OutputDebugString("Dune2000 Top\n");
						done = true;
					}
#else
					if (GetTopWindow(NULL) == MainWindow) done = true;
#endif
					WindowsMessageLoop();
				}
#if DUNE_PATCH <= 102
				OutputDebugString("Shutting Down\n");
#endif
				WindowsMessageLoop();
				if (GetTopWindow(NULL) != MainWindow) {
#if DUNE_PATCH <= 102
					OutputDebugString("Pushing To Front.......\n");
#endif
					WindowsMessageLoop();
					SetForegroundWindow(MainWindow);
					ShowWindow(MainWindow, SW_RESTORE);
					WindowsMessageLoop();
				}
			}
		} else {
			gUIMgr->QueueMenu(eUICommandJumpToMenu, "NO_REGISTRY", NULL);
		}
	}
}

// 0x0041A020
bf TournamentGameHandler(void)
{
	bf pending;
	u1 player;
	ch host[200];
	if (!gTournamentGame) {
		return true;
	}
	gINetTournamentPingActive = true;
	for (player = 0; player < gTotalPlayers; player++) gINetPlayerPingCounters[player] = kINetTournamentPingAttempts;
	s4 handle = 0;
	gINetServerPingCount.lowByte = kINetTournamentPingAttempts;
	for (s4 rounds = 0; rounds < kINetTournamentPingAttempts; rounds++) {
		gINetServerPingResult = false;
		gINetServerPingComplete = false;
		gpNetUtil->RequestPing(gWOLGameServerHost, kINetPingTimeoutMs, &handle);
		gINetServerPingHandle = handle;
		for (u1 pingPlayer = 0; pingPlayer < gTotalPlayers; pingPlayer++) {
			if (strcmpi(gLoginName, gINetPlayerState[pingPlayer].name) != 0) {
				u4 address = gINetPlayerState[pingPlayer].ip;
				sprintf(host, "%d.%d.%d.%d", address & kIPv4OctetMask, (address >> kIPv4SecondOctetShift) & kIPv4OctetMask, (address >> kIPv4ThirdOctetShift) & kIPv4OctetMask, address >> kIPv4FourthOctetShift);
				gpNetUtil->RequestPing(host, kINetPingTimeoutMs, &handle);
				gINetPlayerState[pingPlayer].pingComplete = false;
				gINetPlayerState[pingPlayer].pingHandle = handle;
			} else {
				gINetPlayerState[pingPlayer].pingResult = true;
				gINetPlayerState[pingPlayer].pingComplete = true;
			}
		}
		DWORD started = GetTickCount();
		do {
			gpChat->PumpMessages();
			gpNetUtil->PumpMessages();
			pending = false;
			for (player = 0; player < gTotalPlayers; player++) {
				if (!gINetPlayerState[player].pingComplete) {
					pending = true;
				}
			}
			if (!gINetServerPingComplete) {
				pending = true;
			}
			if (pending && abs(started - GetTickCount()) > kINetPingWaitMs) {
				pending = false;
			}
		} while (pending);
		for (player = 0; player < gTotalPlayers; player++) {
			gINetPlayerState[player].pingHandle = 0;
		}
		Sleep(2000);
		gINetServerPingHandle = 0;
	}
	gINetTournamentPingActive = false;
	return gINetServerPingResult;
}

// 0x0041A240
void ResetINetGameAcceptance(void)
{
	for (u1 i = 0; i < ARRAY_SIZE(gINetPlayerState); i++) {
		gINetPlayerState[i].accepted = 0;
		gINetAcceptedStatus.users[i] = 0;
	}
	if (gINetChannelViewLevel == eINetChannelViewClientGame) EnableINetAcceptGameButton();
	else if (gINetChannelViewLevel == eINetChannelViewHostGame) DisableINetStartGameButton();
}

// 0x0041A280
ch *GenerateINetHostInfo(void)
{
	ch buffer[12];
	strcpy(gINetHostInfo, "HOST_INFO ");
	sprintf(buffer, "%d ", kINetHostInfoVersion);
	strcat(gINetHostInfo, buffer);
	itoa(gNetUnitCount, buffer, 10);
	strcat(gINetHostInfo, buffer);
	strcat(gINetHostInfo, " ");
	itoa(gNetTechLevel, buffer, 10);
	strcat(gINetHostInfo, buffer);
	strcat(gINetHostInfo, " ");
	itoa(gNetStartingCredits, buffer, 10);
	strcat(gINetHostInfo, buffer);
	strcat(gINetHostInfo, " ");
	itoa(gNetAIPlayers, buffer, 10);
	strcat(gINetHostInfo, buffer);
	strcat(gINetHostInfo, " ");
	itoa(gNetCrates, buffer, 10);
	strcat(gINetHostInfo, buffer);
	strcat(gINetHostInfo, " ");
	itoa(gNetWorms, buffer, 10);
	strcat(gINetHostInfo, buffer);
	strcat(gINetHostInfo, " ");
	strcat(gINetHostInfo, gNetMap);
	strcat(gINetHostInfo, " ");
	u1 count = 0;
	for (u1 i = 0; i < ARRAY_SIZE(gINetPlayerState); i++) if (strlen(gINetPlayerState[i].name)) count++;
	itoa(count, buffer, 10);
	strcat(gINetHostInfo, buffer);
	strcat(gINetHostInfo, " ");
	for (u1 player = 0; player < ARRAY_SIZE(gINetPlayerState); player++) {
		if (strlen(gINetPlayerState[player].name)) {
			strcat(gINetHostInfo, gINetPlayerState[player].name);
			strcat(gINetHostInfo, " ");
			itoa(gINetPlayerState[player].side, buffer, 10);
			strcat(gINetHostInfo, buffer);
			strcat(gINetHostInfo, " ");
			itoa(gINetPlayerState[player].colour, buffer, 10);
			strcat(gINetHostInfo, buffer);
			strcat(gINetHostInfo, " ");
			itoa(gINetPlayerState[player].handicap, buffer, 10);
			strcat(gINetHostInfo, buffer);
			strcat(gINetHostInfo, " ");
			itoa(gINetPlayerState[player].rank, buffer, 10);
			strcat(gINetHostInfo, buffer);
			strcat(gINetHostInfo, " ");
			itoa(gINetAcceptedStatus.users[player], buffer, 10);
			strcat(gINetHostInfo, buffer);
			strcat(gINetHostInfo, " ");
		}
	}
	return gINetHostInfo;
}

// 0x0041A930
void UpdateINetUserInfo(s4 rank, s4 wins, s4 losses, s4 points)
{
	gINetLocalPlayerRank = rank;
	CInterface *menu = gUIMgr->FindMenu("INETLOBBY");
	CTextBox *text = gUIMgr->FindTextBox("userinfo", menu);
	if (text == NULL) {
		return;
	}
	ch formattedText[200];
	ch uninitializedText[200];
#if DUNE_PATCH <= 102
	if (gINetLocalPlayerRank != kINetRankUnknown) {
#else
	if (gINetLocalPlayerRank >= 1) {
#endif
		sprintf(formattedText, "%s : %s %d.  %s %d.  %s %d.  %s %d.", gLoginName, GetTextString(GetTextID("Ranked"), true), gINetLocalPlayerRank,
			GetTextString(GetTextID("GamesWon"), true), wins, GetTextString(GetTextID("GamesLost"), true), losses,
			GetTextString(GetTextID("Points"), true), points);
#if DUNE_PATCH > 102
		menu = gUIMgr->FindMenu("INETLOBBY");
		CTextBox *list = gUIMgr->FindTextBox("userWOLlist", menu);
		if (list != NULL) {
			list->SetfRedrawPending(1);
		}
#endif
	} else {
		sprintf(formattedText, "%s : %s.", gLoginName, GetTextString(GetTextID("NotRanked"), true));
	}
	/// #BUG Compares and copies an uninitialized array.
	text->SetfText(uninitializedText);
}

// 0x004F1FB8
ch gWOLLadderServerHost[100] = {0};
// 0x004F201C
s4 gINetUnknown004F201C = 0;
// 0x004F2020
TImage *gUIIconWW = 0;
// 0x004F2024
TImage *gUIWOLIcon = 0;
// 0x004F2028
TImage *gUIIconSQ = 0;
// 0x004F202C
TImage *gUIIconOC = 0;
// 0x004F2030
TImage *gUIIconUC = 0;
// 0x004F2034
TImage *gUIIconUI = 0;
// 0x004F2038
TImage *gUIIconLI = 0;
// 0x004F203C
TImage *gUIIconPRV = 0;
// 0x004F2040
TImage *gUIIconOP = 0;
// 0x004F2044
TImage *gUIIconCL = 0;
// 0x004F2048
TImage *gUIIconAC = 0;
// 0x004F204C
TImage *gUIIconHO = 0;
// 0x004F2050
TImage *gUIIconCOP = 0;
// 0x004F2054
TImage *gUIIconMOP = 0;
// 0x004F2058
TImage *gUIIconTNG = 0;
// 0x004F205C
TImage *gUIIconTPG = 0;
// 0x004F2060
ch gINetIconName[100] = {0};
// 0x004F20C8
ch gINetHostInfo[2000] = {0};
// 0x004F2898
TINetPlayerState gINetPlayerState[kINetPlayerSlots] = {0};
// 0x004F2938 Never referenced.
u1 gWChatUnknown004F2938[128] = {0};
// 0x004F29B8
ch gLastMadeChannelName[100] = {0};
// 0x004F2A20
ch gINetChannelURLs[kMaxChannelTypes][200] = {0};
// 0x004F39C0
HANDLE gEventHandles[kINetChatEventCount] = {0};
// 0x004F39D0
u1 gINetPlayerPingCounters[kINetPlayerSlots] = {0};
// 0x004F39D8 Never referenced.
u1 gWChatUnknown004F39D8[256] = {0};
// 0x004F3AD8
ch gWOLGameServerHost[100] = {0};
// 0x004F3B3C
CComObject<CChatEventSink>* gpChatSink = 0;
// 0x004F3B40
ch gGamePassword[kINetPasswordBytes] = {0};
// 0x004F3B74
CComObject<CNetUtilEventSink>* gpNetUtilSink = 0;
// 0x004F3B78 Never referenced.
u1 gWChatUnknown004F3B78[256] = {0};
// 0x004F3C78
TINetAcceptedStatus gINetAcceptedStatus = {0};
#if DUNE_PATCH > 102
// 0x004F3C80
bf gINetMessageFromMentatBot = false;
// 0x004F3C84
bf gINetGameChannelCreated = false;
#endif
// 0x004F3C88
bf gMainInternetTimeoutPending = false;
// 0x004F3C8C
bf gINetOptionsRequest = false;
// 0x004F3C90
s4 gINetOptionsRequestTick = 0;
// 0x004F3C94
s4 gINetMessageThrottleTick = 0;
// 0x004F3C98
bf gINetAwaitingResponseSuppressed = false;
// 0x004F3C9C
bf gINetTournamentPingActive = false;
// 0x004F3CA0
bf gDontDoReconnect = false;
// 0x004F3CA4
bf gDontDoDisconnectInMain = false;
// 0x004F3CA8
bf gINetDisconnectMessageShown = false;
// 0x004F3CAC
bf gInsideWOLCallback = false;
// 0x004F3CB0
bf gMainLostServer = false;
// 0x004F3CB4
bf gINetLobbyRejoinPending = false;
// 0x004F3CB8
u4 gINetHostPingReferenceTick = 0;
// 0x004F3CBC
bf gINetConnectionError = false;
// 0x004F3CC0 Cleared in OnChannelJoin; never read.
u1 gINetUnknown4F3CC0 = 0;
// 0x004F3CC4
bf gMainInternetResultsReady = false;
// 0x004F3CC8 Cleared in ConnectToWestwoodChat; never read.
u1 gINetUnknown4F3CC8 = 0;
// 0x004F3CCC
bf gGotOfficialChatChannels = false;
// 0x004F3CD0
bf gUICommandDispatchActive = false;
// 0x004F3CD4
s4 gLobbyChannelNumber = 0;
// 0x004F3CD8
bf gAutopingEnabled = false;
// 0x004F3CDC
bf gPageMessageActive = false;
// 0x004F3CE0
bf gShowLatency = false;
// 0x004F3CE4
bf gINetLadderListReceived = false;
// 0x004F3CE8
bf gINetChannelListReceived = false;
// 0x004F3CEC
u1 gINetAcceptedUserCount = 0;
// 0x004F3CF0
bf gMicrophone = false;
// 0x004F3CF4
TImage *gUILatencyImage = 0;
// 0x004F3CF8
s4 gChannelTypeCount = 0;
// 0x004F3CFC
s4 gSelectedChannelType = 0;
// 0x004F3D00
bf gLanguageFilter = false;
// 0x004F3D04
bf gShowAllGames = false;
// 0x004F3D08
bf gINetChatSessionActive = false;
// 0x004F3D0C
bf gINetDisconnectComplete = false;
// 0x004F3D10
s4 gINetChannelViewLevel = 0;
// 0x004F3D14
s4 gViewingType = 0;
// 0x004F3D18
s4 gViewingTypeBackup = 0;
// 0x004F3D1C
bf gINetScreenRefreshPending = false;
// 0x004F3D20
bf gINetKickButtons = false;
#if DUNE_PATCH > 102
// 0x004F3D24
bf gLocalDrawOffered = false;
// 0x004F3D28
bf gRemoteDrawOffered = false;
#endif
// 0x004F3D2C Never referenced.
u4 gWChatUnknown004F3D2C = 0;
// 0x004F3D30
u4 gMainGameStartTime = 0;
// 0x004F3D34
u4 gGameEndTime = 0;
// 0x004F3D38
s4 gINetGameID = 0;
// 0x004F3D3C
bf gTournamentGame = false;
// 0x004F3D40
bf gPrivateGame = false;
// 0x004F3D44
bf gINetListUpdate = false;
// 0x004F3D48
bf gINetScreenUpdateEnabled = false;
// 0x004F3D4C
bf gINetCOMInitialized = false;
// 0x004F3D50
s4 gWOLLadderServerPort = 0;
// 0x004F3D54
s4 gWOLGameServerPort = 0;
// 0x004F3D58
Channel gLastINetChannel = {0};
// 0x004F3E68
Channel gINetFindUserChannel = {0};
// 0x004F3F74
bf gINetSetupForJoin = false;
// 0x004F3F78
Channel gLastJoinedChannel = {0};
// 0x004F4084
u4 gINetUpdateCount = 0;
// 0x004F4088
Update **gUpdates = 0;
// 0x004F408C
s4 gINetUpdateIndex = 0;
// 0x004F4090
bf gINetDownloadActive = false;
// 0x004F4094
u4 gLobbyChannelCount = 0;
// 0x004F4098
Channel **gLobbyChannels = 0;
// 0x004F409C
s4 gOfficialChatChannelCount = 0;
// 0x004F40A0
Channel **gOfficialChatChannels = 0;
// 0x004F40A4
u4 gUserChatChannelCount = 0;
// 0x004F40A8
Channel **gChatChannels = 0;
// 0x004F40AC
u4 gGameChannelCount = 0;
// 0x004F40B0
Channel **gGameChannels = 0;
// 0x004F40B4
u4 gMyChannelUserCount = 0;
// 0x004F40B8
User **gMyChannelUsers = 0;
// 0x004F40BC
s4 *gMyChannelRanks = 0;
// 0x004F40C0
s4 gINetServerPingHandle = 0;
// 0x004F40C4
bf gINetServerPingResult = false;
// 0x004F40C8
bf gINetServerPingComplete = false;
// 0x004F40CC Cleared in ConnectToWestwoodChat; never read.
u1 gINetUnknown4F40CC = 0;
// 0x004F40D0 Cleared in ConnectToWestwoodChat; never read.
u1 gINetUnknown4F40D0 = 0;
// 0x004F40D4
s4 gINetAwaitingResponse = 0;
// 0x004F40D8
DWORD g_dwChatAdvise = 0;
// 0x004F40DC
DWORD g_dwNetUtilAdvise = 0;
// 0x004F40E0
DWORD g_dwDownloadAdvise = 0;
// 0x004F40E4
struct IChat * gpChat = 0;
// 0x004F40E8
struct INetUtil * gpNetUtil = 0;
// 0x004F40EC
struct IDownload * gpDownload = 0;
// 0x004F40F0
s4 gINetDownloadEndState = 0;
// 0x004F40F8 Never referenced.
u1 gWChatUnknown004F40F8[28] = {0};
// 0x004F4114
s4 gINetViewRefreshReferenceTick = 0;
