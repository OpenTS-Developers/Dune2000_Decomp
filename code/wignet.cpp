/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include <comdef.h>
#include <initguid.h>
#include "wignet.h"
#include "error.h"
#if DUNE_PATCH > 102
#include "networkcode/connect.h"
#endif
#include "network.h"
#include "resource.h"
#include "winmain.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windowsx.h>

#if DUNE_PATCH <= 102
#define kWignetVersion 0xC8
#endif
/// #BUG sequence is left uninitialized, but AcceptNewMessage reads it.
struct TWignetMessageHeader {
	DWORD sequence;
	WORD packetType;
#if DUNE_PATCH <= 102
	u1 unknown0006; // Not set by SendVersionError.
	u1 version;
#endif
};

struct TWignetMemberMessage {
	TWignetMessageHeader header;
	DPID id;
};

struct TWignetMemberNameMessage {
	TWignetMessageHeader header;
	DPID id;
	ch name[kWignetMemberNameBytes];
};

struct TWignetSessionNameMessage {
	TWignetMessageHeader header;
	ch name[kWignetSessionNameBytes];
};

enum eWignetPlayerEnumerationFlag {
	WIGNETPLAYERFLAGS_UNKNOWN00000001 = 0x00000001
};

BOOL CALLBACK WignetEnumModemNameCallback(REFGUID dataType, DWORD dataSize, LPCVOID data, LPVOID context);
BOOL CALLBACK CollectSessionCallback(LPCDPSESSIONDESC2 lpSessionDesc, LPDWORD lpdwTimeOut, DWORD dwFlags, LPVOID lpContext);
BOOL CALLBACK FindSessionByNameCallback(LPCDPSESSIONDESC2 lpSessionDesc, LPDWORD lpdwTimeOut, DWORD dwFlags, LPVOID lpContext);
BOOL CALLBACK EnumPlayersCallback(DPID dpId, DWORD dwPlayerType, LPCDPNAME lpName, DWORD dwFlags, LPVOID lpContext);
BOOL CALLBACK WignetSelectNetworkDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK WignetSessionDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

#define kLastComPort 4
#define kWignetReceiveChunkBytes 2047

#if DUNE_PATCH <= 102
LAYOUT_CHECK(WignetSizeCheck, sizeof(Wignet) == 0x15DC && offsetof(TWignetMessageHeader, version) == 7);
#else
LAYOUT_CHECK(WignetSizeCheck, sizeof(Wignet) == 0x15E0 && offsetof(Wignet, UDP) == 0x15DC);
#endif
LAYOUT_CHECK(WignetModeLayoutCheck, offsetof(Wignet, fHostSession) == 0x00 &&
	offsetof(Wignet, fNonBlocking) == 0x01 && offsetof(Wignet, fMigrateHost) == 0x02 && offsetof(Wignet, fUnknown0003) == 0x03 &&
	offsetof(Wignet, fUnknown0004) == 0x04 && offsetof(Wignet, MaxPlayers) == 0x91C && offsetof(Wignet, fUnknown0924) == 0x924 &&
	offsetof(Wignet, fUnknown0930) == 0x930 && sizeof(((Wignet *)0)->fNonBlocking) == 1 && sizeof(((Wignet *)0)->fMigrateHost) == 1);
LAYOUT_CHECK(WignetListLayoutCheck, sizeof(TWignetNetworkType) == 8 && offsetof(TWignetNetworkType, fType) == 4 && sizeof(TWignetSession) == 12 &&
	offsetof(TWignetSession, fID) == 4 && offsetof(TWignetSession, fName) == 8 && sizeof(TWignetMember) == 12 && offsetof(TWignetMember, fID) == 4 &&
	offsetof(TWignetMember, fName) == 8 && sizeof(TWignetBufferNode) == 12 && offsetof(TWignetBufferNode, fUnknown0004) == 4 &&
	offsetof(TWignetBufferNode, fBuffer) == 8);
LAYOUT_CHECK(WignetTempPacketLayoutCheck, offsetof(TWignetTempPacketView, allocationSize) == 0x0A &&
	offsetof(TWignetTempPacketView, copySize) == 0x0C && offsetof(TWignetTempPacketView, payload) == 0x0E &&
	sizeof(((TWignetTempPacketView *)0)->allocationSize) == 2 && sizeof(((TWignetTempPacketView *)0)->copySize) == 2);
LAYOUT_CHECK(WignetMessageHeaderSize, sizeof(TWignetMessageHeader) == 8);
LAYOUT_CHECK(WignetMessageTypeOffset, offsetof(TWignetMessageHeader, packetType) == 4);
LAYOUT_CHECK(WignetMemberMessageSize, sizeof(TWignetMemberMessage) == 12);
LAYOUT_CHECK(WignetMemberNameMessageSize, sizeof(TWignetMemberNameMessage) == 140);
LAYOUT_CHECK(WignetMemberNameOffset, offsetof(TWignetMemberNameMessage, name) == 12);
LAYOUT_CHECK(WignetSessionNameMessageSize, sizeof(TWignetSessionNameMessage) == 1032);
LAYOUT_CHECK(WignetSessionNameOffset, offsetof(TWignetSessionNameMessage, name) == 8);
LAYOUT_CHECK(WignetNetMessageSize, sizeof(TWignetNetMessage) == 8);
LAYOUT_CHECK(WignetNetMessageDataOffset, offsetof(TWignetNetMessage, data) == 4);
LAYOUT_CHECK(WignetCreatedNameOffset, offsetof(DPMSG_CREATEPLAYERORGROUP, dpnName) + offsetof(DPNAME, lpszLongNameA) == 0x24);
LAYOUT_CHECK(WignetRenamedNameOffset, offsetof(DPMSG_SETPLAYERORGROUPNAME, dpnName) + offsetof(DPNAME, lpszLongNameA) == 0x18);
LAYOUT_CHECK(WignetSessionDescNameOffset, offsetof(DPMSG_SETSESSIONDESC, dpDesc) + offsetof(DPSESSIONDESC2, lpszSessionNameA) == 0x34);

// 0x004D72D8
extern "C" const GUID DPCHAT_GUID = {0x31ADB741, 0x187A, 0x11D1, {0xA0, 0xD0, 0x00, 0x60, 0x97, 0xAA, 0x16, 0xC0}};

#if DUNE_PATCH > 102
// 0x0049FB90
void DPIDToString(DPID id, ch *buffer)
{
	sprintf(buffer, "%d.%d.%d.%d", id & kIPv4OctetMask, (id >> kIPv4SecondOctetShift) & kIPv4OctetMask,
		(id >> kIPv4ThirdOctetShift) & kIPv4OctetMask, (id >> kIPv4FourthOctetShift) & kIPv4OctetMask);
}
#endif

// 0x0049FBC0
Wignet::Wignet(HINSTANCE instance, HWND window)
{
	Init(instance, window);
}

// 0x0049FBE0
void Wignet::Init(HINSTANCE instance, HWND window)
{
	DebugLog("Wignet:  Initialise\n", 0);

	ShowFailMessages = true;

	fMigrateHost = true;

	PreEnumSessionsCallback = NULL;

	FailMessageCallback = NULL;
	FailMessageBuffer[0] = 0;

	DPResult = DP_OK;

	SessionInited = false;
	fHostSession = false;
	fNonBlocking = false;
	MaxPlayers = 0;

	fUnknown0003 = false;

	fUnknown0004[0] = 0;

	fDirectPlayIa = NULL;
#if DUNE_PATCH > 102
	UDP = NULL;
#endif

	SessionNameBuffer[0] = 0;
	SessionGUID = NULL;
	fSessionGUIDBorrowed = false;

	MemberNameBuffer[0] = 0;

	DPlayerID = 0;
	NetworkMode = WIGNET_NONE;

	ProgInstance = instance;
	MainHWND = window;

	fStoredPacketAllocationBytes = 0;
	fStoredPacketBuffer = NULL;

	fBufferList = NULL;
	SessionList = NULL;
	MemberList = NULL;
	NetworkTypeList = NULL;

	DirectPlayLobbyIa = NULL;
	DirectPlayLobby2Ia = NULL;

	DPResult = DirectPlayLobbyCreate(0, &DirectPlayLobbyIa, 0, 0, 0);
	DPResult = DirectPlayLobbyIa->QueryInterface(IID_IDirectPlayLobby2A, (LPVOID *) &DirectPlayLobby2Ia);
	DirectPlayLobbyIa->Release();
	DirectPlayLobbyIa = NULL;

	DebugLog("Wignet:  Initialise Done\n", 0);
}

// 0x0049FCF0
Wignet::~Wignet(void)
{
	DebugLog("Wignet:  Destructor\n", 0);
	CloseSession(true);
	if (DirectPlayLobby2Ia != NULL) {
		DirectPlayLobby2Ia->Release();
		DirectPlayLobby2Ia = NULL;
	}

	if (fStoredPacketBuffer != NULL) {
		delete [] fStoredPacketBuffer;
		fStoredPacketBuffer = NULL;
		fStoredPacketAllocationBytes = 0;
	}

	while (fBufferList != NULL) {
		TWignetBufferNode *next = fBufferList->fNext;
		if (fBufferList->fBuffer != NULL) {
			delete [] fBufferList->fBuffer;
		}
		delete fBufferList;
		fBufferList = next;
	}

	DestroySessionList();
	DestroyMemberList();

	while (NetworkTypeList != NULL) {
		TWignetNetworkType *next = NetworkTypeList->fNext;
		delete NetworkTypeList;
		NetworkTypeList = next;
	}

	DebugLog("Wignet:  Destructor DONE\n", 0);
}

// 0x0049FDE0
void Wignet::SetMode(bf hostSession, s4 maxplayers, bf nonBlocking, bf migrateHost)
{
	DebugLog("Wignet:  Set Mode\n", 0);
	fHostSession = hostSession;
	MaxPlayers = maxplayers;
	fNonBlocking = nonBlocking;
	fMigrateHost = migrateHost;
	DebugLog("Wignet:  Set Mode DONE\n", 0);
}

// NO_OUT_OF_LINE_COUNTERPART
/// #BUG At length >= size, the temporary cut writes to the source and strcpy puts the terminator one byte past the destination.
static inline void CopyTruncated(ch *buffer, const ch *string, s4 size)
{
	if (strlen(string) < size) {
		strcpy(buffer, string);
	} else {
		ch savedCharacter = string[size];
		((ch *)string)[size] = 0;
		strcpy(buffer, string);
		((ch *)string)[size] = savedCharacter;
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void SetSessionPassword(ch *buffer, s4 size, const ch *password)
{
	buffer[0] = 0;
	if (password != NULL) {
		CopyTruncated(buffer, password, size);
	}
}

// 0x0049FE30
bf Wignet::SetSessionName(const ch *membername, const ch *sessionname, const ch *password)
{
	DebugLog("SetSessionName\n", 0);
	SessionNameBuffer[0] = 0;
	if (sessionname != NULL) {
		/// #BUG A session name of 1024 characters or more overruns SessionNameBuffer.
		strcpy(SessionNameBuffer, sessionname);
	}
	MemberNameBuffer[0] = 0;
	if (membername != NULL) {
		CopyTruncated(MemberNameBuffer, membername, sizeof(MemberNameBuffer));
	}

	SetSessionPassword(PasswordBuffer, sizeof(PasswordBuffer), password);

	bf result = fHostSession ? StartSession() : JoinSession();

	DebugLog("SetSessionName DONE\n", 0);
	return result;
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void AddNetworkType(Wignet *wignet, eNetworkType networkType)
{
	TWignetNetworkType *type = new TWignetNetworkType;
	type->fType = networkType;
	type->fNext = wignet->NetworkTypeList;
	wignet->NetworkTypeList = type;
}

// 0x0049FFA0
TWignetNetworkType *Wignet::GetNetworkTypes(void)
{
	DebugLog("GetNetworkTypes", 0);
	if (NetworkTypeList != NULL) {
		return NetworkTypeList;
	}
	if (fDirectPlayIa != NULL) {
		DebugLog("GetNetworkTypes:  DirectPlay Not NULL:  RET", 0);
		return NULL;
	}

	if (GetModemName()) {
		AddNetworkType(this, WIGNET_MODEM);
	}

	GUID provider = DPSPGUID_IPX;
	DPResult = DirectPlayCreate(&provider, &DirectPlayIa, NULL);
	if (DPResult != DP_OK) {
		DebugLog("Failed Initial IPX query", 0);
	} else {
		DPResult = DirectPlayIa->QueryInterface(IID_IDirectPlay3A, (LPVOID *)&fDirectPlayIa);
		if (DPResult != DP_OK) {
			DebugLog("Failed IPX query", 0);
			DirectPlayIa->Release();
			DirectPlayIa = NULL;
		} else {
			DirectPlayIa->Release();
			DirectPlayIa = NULL;
			fDirectPlayIa->Release();
			fDirectPlayIa = NULL;
			AddNetworkType(this, WIGNET_PIX);
		}
	}

	provider = DPSPGUID_TCPIP;
	DPResult = DirectPlayCreate(&provider, &DirectPlayIa, NULL);
	if (DPResult == DP_OK) {
		DPResult = DirectPlayIa->QueryInterface(IID_IDirectPlay3A, (LPVOID *)&fDirectPlayIa);
		if (DPResult != DP_OK) {
			DirectPlayIa->Release();
			DirectPlayIa = NULL;
		} else {
			DirectPlayIa->Release();
			DirectPlayIa = NULL;
			fDirectPlayIa->Release();
			fDirectPlayIa = NULL;
			AddNetworkType(this, WIGNET_INET);
		}
	}

	if (TestPort("1") || TestPort("2") || TestPort("3") || TestPort("4")) {
		AddNetworkType(this, WIGNET_SERIAL);
	}
	DebugLog("GetNetworkTypes DONE", 0);
	return NetworkTypeList;
}

// 0x004A0200
bf Wignet::TestPort(const ch *port)
{
	ch name[] = "COMn";

	name[3] = port[0];

	HANDLE handle = CreateFile(name, GENERIC_READ | GENERIC_WRITE, 0, 0, OPEN_EXISTING, 0, 0);
	bf res;
	if (handle == INVALID_HANDLE_VALUE) {
		res = false;
	} else {
		res = true;
		CloseHandle(handle);
	}
	return res;
}

// 0x004A0260
bf Wignet::GetModemName(void)
{
	if (fDirectPlayIa != NULL) {
		return false;
	}

	GUID provider = DPSPGUID_MODEM;
	DPResult = DirectPlayCreate(&provider, &DirectPlayIa, NULL);
	if (DPResult != DP_OK) {
		return false;
	}
	DPResult = DirectPlayIa->QueryInterface(IID_IDirectPlay3A, (LPVOID *)&fDirectPlayIa);
	if (DPResult != DP_OK) {
		DirectPlayIa->Release();
		DirectPlayIa = NULL;
		return false;
	}
	DirectPlayIa->Release();
	DirectPlayIa = NULL;

	DWORD size;
	/// #BUG Neither the first result nor the allocation is checked.
	fDirectPlayIa->GetPlayerAddress(0, NULL, &size);
	LPVOID address = GlobalAllocPtr(GHND, size);
	DPResult = fDirectPlayIa->GetPlayerAddress(0, address, &size);
	if (DPResult != DP_OK) {
		if (address != NULL) {
			GlobalFreePtr(address);
		}
		fDirectPlayIa->Release();
		fDirectPlayIa = NULL;
		return false;
	}

	ModemName[0] = 0;
	DPResult = DirectPlayLobby2Ia->EnumAddress(WignetEnumModemNameCallback, address, size, NULL);
	if (DPResult != DP_OK) {
		if (address != NULL) {
			GlobalFreePtr(address);
		}
		fDirectPlayIa->Release();
		fDirectPlayIa = NULL;
		return false;
	}
	if (address != NULL) {
		GlobalFreePtr(address);
	}
	fDirectPlayIa->Release();
	fDirectPlayIa = NULL;
	if (ModemName[0] != 0) {
		return true;
	}
	return false;
}

// 0x004A0430
void Wignet::DestroySessionList(void)
{
	while (SessionList != NULL) {
		TWignetSession *next = SessionList->fNext;
		if (SessionList->fName != NULL) {
			delete [] SessionList->fName;
		}
		if (SessionList->fID != NULL) {
			GlobalFreePtr(SessionList->fID);
			SessionList->fID = NULL;
		}
		delete SessionList;
		SessionList = next;
	}
}

// 0x004A04C0
void Wignet::DestroyMemberList(void)
{
	while (MemberList != NULL) {
		TWignetMember *next = MemberList->fNext;
		if (MemberList->fName != NULL) {
			delete [] MemberList->fName;
		}
		delete MemberList;
		MemberList = next;
	}
}

// 0x004A0510
TWignetSession *Wignet::GetSessionList(const ch *password)
{
	DebugLog("GetSessionList", 0);

	SetSessionPassword(PasswordBuffer, sizeof(PasswordBuffer), password);

	if (!fNonBlocking) {
		DestroySessionList();
	}

	if (fDirectPlayIa == NULL && !SetNetworkType(WIGNET_NONE, NULL)) {
		return NULL;
	}

	ZeroMemory(&SessionDesc, sizeof(SessionDesc));
	SessionDesc.dwSize = sizeof(SessionDesc);
	SessionDesc.guidApplication = DPCHAT_GUID;

	if (PasswordBuffer[0] != 0) {
		SessionDesc.lpszPasswordA = PasswordBuffer;
	}

	DPResult = fDirectPlayIa->EnumSessions(&SessionDesc, 0, CollectSessionCallback, MainHWND, DPENUMSESSIONS_AVAILABLE | DPENUMSESSIONS_RETURNSTATUS);

	while (DPResult == DPERR_CONNECTING) {
		if (fNonBlocking) {
			return NULL;
		}
		if (PreEnumSessionsCallback != NULL) {
			PreEnumSessionsCallback();
		}
		Sleep(1);
		DPResult = fDirectPlayIa->EnumSessions(&SessionDesc, 0, CollectSessionCallback, MainHWND, DPENUMSESSIONS_AVAILABLE | DPENUMSESSIONS_RETURNSTATUS);
	}

	DebugLog("GetSessionList DONE", 0);
	return SessionList;

}

// 0x004A06C0
BOOL CALLBACK CollectSessionCallback(LPCDPSESSIONDESC2 lpSessionDesc, LPDWORD lpdwTimeOut, DWORD dwFlags, LPVOID lpContext)
{
	LPGUID			lpGuid;

	if (dwFlags & DPESC_TIMEDOUT) {
		if (gWigNet->NetworkMode != WIGNET_MODEM || gWigNet->SessionList != NULL) {
			return (FALSE);
		}
	} else {

		TWignetSession *session = new TWignetSession;

		/// #TODO Why does session enumeration allocate 24 bytes beyond the name length when it only copies the terminated name?
		session->fName = new ch[strlen(lpSessionDesc->lpszSessionNameA) + 24];
		strcpy(session->fName, lpSessionDesc->lpszSessionNameA);

		lpGuid = (LPGUID) GlobalAllocPtr( GHND, sizeof(GUID) );

		/// #BUG If the GUID allocation fails, session enumeration writes through NULL.
		*lpGuid = lpSessionDesc->guidInstance;
		session->fID = lpGuid;

		session->fNext = gWigNet->SessionList;
		gWigNet->SessionList = session;
	}

	return (TRUE);
}

// 0x004A07A0
TWignetMember *Wignet::GetMemberList(LPGUID guid)
{
#if DUNE_PATCH > 102
	if (NetworkMode != WIGNET_UDP) {
#endif
		DebugLog("GetMemberList", 0);
		if (fDirectPlayIa == NULL) {
			DebugLog("Failed Get Member List because DirectPlayIa is NULL\n", 0);
			return NULL;
		}
		DestroyMemberList();
		DPResult = gWigNet->fDirectPlayIa->EnumPlayers(guid, EnumPlayersCallback, 0, guid != NULL ? DPENUMPLAYERS_SESSION : DPENUMPLAYERS_ALL);
		if (DPResult != DP_OK) {
			DebugLog("Failed Get Member List because Enum Players Returned an Error Code\n", 0);
		}
		DebugLog("GetMemberList DONE", 0);
#if DUNE_PATCH > 102
	}
#endif

	return MemberList;
}

// 0x004A0850
BOOL CALLBACK EnumPlayersCallback(DPID dpId, DWORD dwPlayerType, LPCDPNAME lpName, DWORD dwFlags, LPVOID lpContext)
{
	/// #TODO Which EnumPlayers callback flag stops enumeration at bit 0? The DirectPlay 5 player flags omit this bit.
	if (dwFlags & WIGNETPLAYERFLAGS_UNKNOWN00000001) {
		return (FALSE);
	}

	TWignetMember *member = new TWignetMember;
	/// #TODO Why does player enumeration add 24 bytes to the name length when AddMember adds only the terminator?
	member->fName = new ch[strlen(lpName->lpszLongNameA)+24];
	strcpy(member->fName, lpName->lpszLongNameA);
	member->fID = dpId;
	member->fNext = gWigNet->MemberList;
	gWigNet->MemberList = member;
	return (TRUE);
}

// 0x004A08E0
bf Wignet::StartSession(void)
{
	DebugLog("Start Session\n", 0);
	if (fDirectPlayIa == NULL) {
		DebugLog("Start Session:  DirectPlay is NULL Failure Imminent\n", 0);
		if (!SetNetworkType(WIGNET_NONE, NULL)) {
			CloseSession(true);
			return false;
		}
	}

	if (!InitSession()) {
		DebugLog("Start Session:  Failed Initiate Session.  Failed.\n", 0);
		if (fNonBlocking && DPResult == DPERR_CONNECTING) {
			return false;
		}
		CloseSession(true);
		return false;
	}

	if (!JoinMember()) {
		DebugLog("Start Session:  Join Member Failed\n", 0);
		CloseSession(true);
		return false;
	}

	DebugLog("Start Session DONE\n", 0);
	return true;
}

// 0x004A0990
bf Wignet::JoinSession(void)
{
	DebugLog("Join Session\n", 0);
	if (fDirectPlayIa == NULL) {
		DebugLog("Join Session: DPlay is NULL:  Failure Imminent\n", 0);
		if (!SetNetworkType(WIGNET_NONE, NULL)) {
			CloseSession(true);
			return false;
		}
	}

	if (!EnterSession()) {
		DebugLog("JoinSession: Enter Session Failed\n", 0);
		CloseSession(true);
		return false;
	}

	if (!JoinMember()) {
		DebugLog("JoinSession: Join Member Failed\n", 0);
		CloseSession(true);
		return false;
	}

	DebugLog("JoinSession: DONE\n", 0);
	return true;
}

// 0x004A0A30
bf Wignet::SetNetworkType(eNetworkType type, const ch *address)
{
	ch error[200];
	ch message[1024];
	ch connection[4096];
	GUID provider;
	DPCOMPOUNDADDRESSELEMENT elements[3];
	DWORD elementCount;

	DebugLog("SetNetworkType\n", 0);
	if (fDirectPlayIa != NULL) {
		DebugLog("SetNetworkType:  DirectPlay Exists.  Destroying DirectPlay\n", 0);
		CloseSession(true);
	}
	TempBuffer[0] = 0;
	if (type == WIGNET_NONE) {
		if (!SelectNetwork()) {
			return false;
		}
	} else {
		NetworkMode = type;
		if (address != NULL) {
			strcpy(TempBuffer, address);
		}
	}

	switch (NetworkMode) {
		case WIGNET_MODEM: provider = DPSPGUID_MODEM; break;
		case WIGNET_INET: provider = DPSPGUID_TCPIP; break;
		case WIGNET_PIX: provider = DPSPGUID_IPX; break;
		case WIGNET_SERIAL: provider = DPSPGUID_SERIAL; break;
		default: return false;
	}
	DebugLog("SetNetworkType:  Create DP:  A\n", 0);
	DPResult = DirectPlayCreate(&provider, &DirectPlayIa, NULL);
	if (DPResult != DP_OK) {
		GetDirectPlayErrStr(error, DPResult);
		wsprintf(message, "Direct Play Create failed (SetNetwork)...\r\r %s", error);
		DebugLog(message, 0);
		ShowFailMessage(0, message);
		return false;
	}
	DebugLog("SetNetworkType:  Query DP:  A\n", 0);
	DPResult = DirectPlayIa->QueryInterface(IID_IDirectPlay3A, (LPVOID *)&fDirectPlayIa);
	if (DPResult != DP_OK) {
		GetDirectPlayErrStr(error, DPResult);
		wsprintf(message, "Direct Play Query Interface failed (SetNetwork)...\r\r %s", error);
		DebugLog(message, 0);
		ShowFailMessage(0, message);
		return false;
	}
	DirectPlayIa->Release();
	DirectPlayIa = NULL;

	switch (NetworkMode) {
		case WIGNET_MODEM: {
			elements[0].guidDataType = DPAID_ServiceProvider;
			elements[0].lpData = (LPVOID)&DPSPGUID_MODEM;
			elements[0].dwDataSize = sizeof(GUID);
			DWORD size;
			fDirectPlayIa->GetPlayerAddress(0, NULL, &size);
			LPVOID playerAddress = GlobalAllocPtr(GHND, size);
			DPResult = fDirectPlayIa->GetPlayerAddress(0, playerAddress, &size);
			if (DPResult != DP_OK) {
				if (playerAddress != NULL) {
					GlobalFreePtr(playerAddress);
				}
				GetDirectPlayErrStr(error, DPResult);
				wsprintf(message, "Modem selection failed (not available)...\r\r %s", error);
				ShowFailMessage(0, message);
				return false;
			}
			ModemName[0] = 0;
			DPResult = DirectPlayLobby2Ia->EnumAddress(WignetEnumModemNameCallback, playerAddress, size, NULL);
			if (DPResult != DP_OK) {
				if (playerAddress != NULL) {
					GlobalFreePtr(playerAddress);
				}
				GetDirectPlayErrStr(error, DPResult);
				wsprintf(message, "Modem selection failed (not extractable)...\r\r %s", error);
				ShowFailMessage(0, message);
				return false;
			}
			if (playerAddress != NULL) {
				GlobalFreePtr(playerAddress);
			}
			elements[1].guidDataType = DPAID_Modem;
			elements[1].lpData = ModemName;
			elements[1].dwDataSize = strlen(ModemName) + 1;
			elements[2].guidDataType = DPAID_Phone;
			elements[2].lpData = TempBuffer;
			elements[2].dwDataSize = strlen(TempBuffer) + 1;
			elementCount = 3;
			break;
		}
		case WIGNET_PIX:
			elements[0].guidDataType = DPAID_ServiceProvider;
			elements[0].dwDataSize = sizeof(GUID);
			elements[0].lpData = (LPVOID)&DPSPGUID_IPX;
			elementCount = 1;
			break;
		case WIGNET_INET:
			elements[0].guidDataType = DPAID_ServiceProvider;
			elements[0].dwDataSize = sizeof(GUID);
			elements[0].lpData = (LPVOID)&DPSPGUID_TCPIP;
			elements[1].guidDataType = DPAID_INet;
			elements[1].lpData = TempBuffer;
			elements[1].dwDataSize = strlen(TempBuffer) + 1;
			elementCount = 2;
			break;
		case WIGNET_SERIAL:
			elements[0].guidDataType = DPAID_ServiceProvider;
			elements[0].dwDataSize = sizeof(GUID);
			elements[0].lpData = (LPVOID)&DPSPGUID_SERIAL;
			elementCount = 1;
			if (strlen(TempBuffer) != 0) {
				elements[1].guidDataType = DPAID_ComPort;
				ZeroMemory(&dwComPort, sizeof(DPCOMPORTADDRESS));
				dwComPort = atoi(TempBuffer);
				if (dwComPort < 1 || dwComPort > kLastComPort) {
					dwComPort = 0;
				}
				dwBaudRate = CBR_38400;
				dwStopBits = ONESTOPBIT;
				dwParity = NOPARITY;
				dwFlowControl = DPCPA_RTSFLOW;
				elements[1].lpData = &dwComPort;
				elements[1].dwDataSize = sizeof(DPCOMPORTADDRESS);
				elementCount = 2;
			}
			break;
		default:
			CloseSession(true);
			return false;
	}

	DWORD addressSize = sizeof(connection);
	DebugLog("SetNetworkType:  Create Compond Address\n", 0);
	DPResult = DirectPlayLobby2Ia->CreateCompoundAddress(elements, elementCount, connection, &addressSize);
	if (DPResult != DP_OK) {
		GetDirectPlayErrStr(error, DPResult);
		wsprintf(message, "Failed to create Direct Play address\r\rDirect Play code: %s", error);
		DebugLog(message, 0);
		ShowFailMessage(0, message);
		CloseSession(true);
		return false;
	}
	DebugLog("SetNetworkType Release A", 0);
	fDirectPlayIa->Release();
	fDirectPlayIa = NULL;
	DebugLog("SetNetworkType:  CoCreateInstance DP:  A\n", 0);
	DPResult = CoCreateInstance(CLSID_DirectPlay, NULL, CLSCTX_INPROC_SERVER, IID_IDirectPlay3A, (LPVOID *)&fDirectPlayIa);
	if (DPResult != DP_OK) {
		DebugLog("SetNetworkType Failed CoCreateInstance", 0);
		provider = GUID_NULL;
		DPResult = DirectPlayCreate(&provider, &DirectPlayIa, NULL);
		if (DPResult != DP_OK) {
			GetDirectPlayErrStr(error, DPResult);
			wsprintf(message, "Direct Play final Create failed (SetNetwork)...\r\r %s", error);
			DebugLog(message, 0);
			ShowFailMessage(0, message);
			return false;
		}
		DPResult = DirectPlayIa->QueryInterface(IID_IDirectPlay3A, (LPVOID *)&fDirectPlayIa);
		if (DPResult != DP_OK) {
			GetDirectPlayErrStr(error, DPResult);
			wsprintf(message, "Direct Play final Query Interface failed (SetNetwork)...\r\r %s", error);
			DebugLog(message, 0);
			ShowFailMessage(0, message);
			return false;
		}
		DirectPlayIa->Release();
		DirectPlayIa = NULL;
	}
	DebugLog("SetNetworkType:  Init Connection\n", 0);
	DPResult = fDirectPlayIa->InitializeConnection(connection, 0);
	if (DPResult != DP_OK) {
		GetDirectPlayErrStr(error, DPResult);
		wsprintf(message, "Direct Play Initialise Connection FAILED\r\rDirect Play code: %s", error);
		DebugLog(message, 0);
		ShowFailMessage(0, message);
		CloseSession(true);
		return false;
	}
	DebugLog("SetNetworkType: DONE\n", 0);
	return true;
}

// 0x004A1290
BOOL CALLBACK WignetEnumModemNameCallback(REFGUID dataType, DWORD dataSize, LPCVOID data, LPVOID context)
{
	if (memcmp(&dataType, &DPAID_Modem, sizeof(GUID)) || !lstrlen((LPCSTR)data)) {
		return TRUE;
	}
	strcpy(gWigNet->ModemName, (LPCSTR)data);
	return FALSE;
}

// 0x004A12F0
bf Wignet::JoinMember(void)
{
	DebugLog("Join Member\n", 0);
	if (fDirectPlayIa == NULL) {
		DebugLog("JoinMember:  DP is NULL.  Failed\n", 0);
		return false;
	}
	DPNAME dpName;
	//ZeroMemory(&dpName, sizeof(DPNAME));
	dpName.dwSize = sizeof(DPNAME);
	dpName.dwFlags = 0;
	dpName.lpszLongNameA = MemberNameBuffer;
	dpName.lpszShortNameA = "";

	DebugLog("Join Member: Create Player\n", 0);
	DPResult = fDirectPlayIa->CreatePlayer(&DPlayerID, &dpName, 0, NULL, 0, 0);
	if (DPResult != DP_OK) {
		ch buffer[200];
		ch failbuf[300];
		gWigNet->GetDirectPlayErrStr(buffer, DPResult);
		wsprintf(failbuf, "Failed to join member %s to session\r\rDirect Play error code %s", MemberNameBuffer, buffer);
		ShowFailMessage(0, failbuf);
		return false;
	}

	DebugLog("Join Member DONE\n", 0);
	return true;
}

// 0x004A13F0
bf Wignet::SelectNetwork(void)
{
	DebugFatal("SelectNetwork()", "Network type is invalid WIGNET_NONE (value 0). Should be %d ", gNetNetworkType);
	NetworkMode = WIGNET_NONE;
	TempBuffer[0] = 0;
	fUnknown0930 = 0;
	s4 result = DialogBoxParam(NULL, MAKEINTRESOURCE(IDD_NET_SEL_DIALOG), MainHWND, (DLGPROC)WignetSelectNetworkDialogProc, 0);
	return result != 0;
}

// 0x004A1450
void Wignet::CloseSession(s4 close)
{
	DebugLog("CloseSession\n", 0);
#if DUNE_PATCH > 102
	if (NetworkMode == WIGNET_UDP) {
		if (UDP != NULL) {
			delete UDP;
			UDP = NULL;
		}
	}
#endif

	if (SessionGUID != NULL && !fSessionGUIDBorrowed) {
		DebugLog("Close Session:   GlobalFree\n", 0);
		GlobalFreePtr(SessionGUID);
	}
	fSessionGUIDBorrowed = false;
	SessionGUID = NULL;

	if (fDirectPlayIa != NULL) {
		if (close) {
			ch buffer[100];
			DebugLog("Killing Session and DirectPlayIa", 0);
			fDirectPlayIa->Close();
#if DUNE_PATCH <= 102
			sprintf(buffer, "fDirectPlayIa->Release() value is %ld\n", fDirectPlayIa->Release());
			OutputDebugString(buffer);
#endif
			DebugLog(buffer, 0);
			fDirectPlayIa = NULL;
		}
	}

	DestroySessionList();
	DestroyMemberList();
	SessionNameBuffer[0] = 0;
	MemberNameBuffer[0] = 0;
	NetworkMode = WIGNET_NONE;
	TempBuffer[0] = 0;
	MaxPlayers = 0;
	fUnknown0930 = 0;
	SessionInited = false;
	DebugLog("CloseSession DONE\n", 0);
}

// 0x004A1570
bf Wignet::ChangeMemberName(const ch *name, bf notifyPlayers)
{
	if (!SessionInited) {
		return false;
	}

	DPNAME playerName;
	playerName.lpszLongNameA = MemberNameBuffer;
	strcpy(MemberNameBuffer, name);
	playerName.dwSize = sizeof(playerName);
	playerName.dwFlags = 0;
	playerName.lpszShortNameA = NULL;
	s4 flags;
	if (notifyPlayers != 0) {
		flags = DPSET_GUARANTEED;
	} else {
		flags = DPSET_LOCAL;
	}
	DPResult = fDirectPlayIa->SetPlayerName(DPlayerID, &playerName, flags);
	if (DPResult != DP_OK) {
		ch error[256];
		ch message[256];
		GetDirectPlayErrStr(error, DPResult);
		strcpy(message, "Failed to change member name - ");
		strcat(message, error);
		ShowFailMessage(0, message);
		return false;
	}
	return true;
}

// 0x004A16A0
bf Wignet::InitSession(void)
{
	DebugLog("Initiate Session\n", 0);
	if (fDirectPlayIa == NULL) {
		DebugLog("Initiate Session: DP is NULL> Failed\n", 0);
		return false;
	}

	DWORD flags = fMigrateHost ? DPSESSION_MIGRATEHOST | DPSESSION_KEEPALIVE : DPSESSION_KEEPALIVE;
	ZeroMemory(&SessionDesc, sizeof(SessionDesc));
	SessionDesc.dwSize = sizeof(SessionDesc);
	SessionDesc.dwFlags = flags;
	SessionDesc.guidApplication = DPCHAT_GUID;
	SessionDesc.dwMaxPlayers = MaxPlayers;
	SessionDesc.lpszSessionNameA = SessionNameBuffer;
	if (PasswordBuffer[0] != 0) {
		SessionDesc.lpszPasswordA = PasswordBuffer;
	}
	DebugLog("Initiate Session:  Session Open\n", 0);
	DPResult = fDirectPlayIa->Open(&SessionDesc, DPOPEN_CREATE | DPOPEN_RETURNSTATUS);
	while (DPResult == DPERR_CONNECTING && !fNonBlocking) {
		Sleep(1);
		DPResult = fDirectPlayIa->Open(&SessionDesc, DPOPEN_CREATE | DPOPEN_RETURNSTATUS);
	}
	if (DPResult != DP_OK) {
		if (DPResult == DPERR_USERCANCEL) {
			return false;
		}
		ch error[200];
		GetDirectPlayErrStr(error, DPResult);
		ch message[300] = "Failed to Open new session - ";
		strcat(message, error);
		DebugLog(message, 0);
		ShowFailMessage(0, message);
		return false;
	}
	SessionInited = true;
	DebugLog("Initiate Session DONE\n", 0);
	return true;
}

	#define ERR_CASE(x) case x: strcpy(buffer, #x); break;
	#define ERR_CASE_MSG(x, m) case x: strcpy(buffer, #x m); break;
	#define ERR_CASE_MSG_(x, m) case x: strcpy(buffer, m); break;

// 0x004A1890
void Wignet::GetCOMErrStr(ch *buffer, s4 code)
{
	switch (code) {
		ERR_CASE_MSG(E_OUTOFMEMORY, " - Out of memory.");
		ERR_CASE_MSG_(REGDB_E_CLASSNOTREG, "REGDB_E_CLASS_NOTREG - class not registered.");
		ERR_CASE_MSG(E_INVALIDARG, " - One or more arguments are invalid.");
		ERR_CASE_MSG(S_OK, " - instance of specified class successfully created.");
		ERR_CASE_MSG_(CLASS_E_NOAGGREGATION, "CLASS_E_NO_AGGREGATION - class cannot be created as part of an aggregate.");
		ERR_CASE_MSG(E_UNEXPECTED, " - An unexpected error occurred.");

		default: wsprintf(buffer, "Unknown CoCreateInstance error code - %d", code); break;
	};
}

// 0x004A1950
void Wignet::GetDirectPlayErrStr(ch *buffer, s4 code)
{
	switch (code) {
		ERR_CASE(DP_OK);
		ERR_CASE(DPERR_ALREADYINITIALIZED);
		ERR_CASE(DPERR_ACCESSDENIED);
		ERR_CASE(DPERR_ACTIVEPLAYERS);
		ERR_CASE(DPERR_BUFFERTOOSMALL);
		ERR_CASE_MSG(DPERR_CANTADDPLAYER, " ");
		ERR_CASE(DPERR_CANTCREATEGROUP);
		ERR_CASE(DPERR_CANTCREATEPLAYER);
		ERR_CASE(DPERR_CANTCREATESESSION);
		ERR_CASE(DPERR_CAPSNOTAVAILABLEYET);
		ERR_CASE_MSG(DPERR_EXCEPTION, " ");
		ERR_CASE(DPERR_GENERIC);
		ERR_CASE(DPERR_INVALIDFLAGS);
		ERR_CASE(DPERR_INVALIDOBJECT);
		/// #DECOMP DPERR_INVALIDPARAM is omitted; it has the same value as DPERR_INVALIDPARAMS.
		ERR_CASE(DPERR_INVALIDPARAMS);
		ERR_CASE(DPERR_INVALIDPLAYER);
		ERR_CASE(DPERR_INVALIDGROUP);
		ERR_CASE(DPERR_NOCAPS);
		ERR_CASE(DPERR_NOCONNECTION);
		/// #DECOMP DPERR_NOMEMORY is omitted; it has the same value as DPERR_OUTOFMEMORY.
		ERR_CASE(DPERR_OUTOFMEMORY);
		ERR_CASE(DPERR_NOMESSAGES);
		ERR_CASE(DPERR_NONAMESERVERFOUND);
		ERR_CASE(DPERR_NOPLAYERS);
		ERR_CASE(DPERR_NOSESSIONS);
		//DPERR_PENDING
		ERR_CASE_MSG(DPERR_SENDTOOBIG, " ");
		ERR_CASE(DPERR_TIMEOUT);
		ERR_CASE(DPERR_UNAVAILABLE);
		ERR_CASE(DPERR_UNSUPPORTED);
		//DPERR_BUSY
		ERR_CASE(DPERR_USERCANCEL);
		ERR_CASE(DPERR_NOINTERFACE);
		//DPERR_CANNOTCREATESERVER
		ERR_CASE(DPERR_PLAYERLOST);
		ERR_CASE(DPERR_SESSIONLOST);
		//DPERR_UNINITIALIZED
		//DPERR_NONEWPLAYERS
		//DPERR_INVALIDPASSWORD
		//DPERR_CONNECTING

		//DPERR_CONNECTIONLOST
		//DPERR_UNKNOWNMESSAGE
		//DPERR_CANCELFAILED
		//DPERR_INVALIDPRIORITY
		//DPERR_NOTHANDLED
		//DPERR_CANCELLED
		//DPERR_ABORTED

		ERR_CASE(DPERR_BUFFERTOOLARGE);
		ERR_CASE_MSG(DPERR_CANTCREATEPROCESS, " ");
		ERR_CASE_MSG(DPERR_APPNOTSTARTED, " ");
		ERR_CASE(DPERR_INVALIDINTERFACE);
		//DPERR_NOSERVICEPROVIDER
		ERR_CASE_MSG(DPERR_UNKNOWNAPPLICATION, " ");
		ERR_CASE(DPERR_NOTLOBBIED);
		//DPERR_SERVICEPROVIDERLOADED
		//DPERR_ALREADYREGISTERED
		//DPERR_NOTREGISTERED

		//DPERR_AUTHENTICATIONFAILED
		//DPERR_CANTLOADSSPI
		//DPERR_ENCRYPTIONFAILED
		//DPERR_SIGNFAILED
		//DPERR_CANTLOADSECURITYPACKAGE
		//DPERR_ENCRYPTIONNOTSUPPORTED
		//DPERR_CANTLOADCAPI
		//DPERR_NOTLOGGEDIN
		//DPERR_LOGONDENIED

		ERR_CASE(CLASS_E_NOAGGREGATION);

		default: wsprintf(buffer, "Unknown Error Code - %d", code); break;
	};
}

// 0x004A1C90
bf Wignet::EnterSession(void)
{
	s4 attempts = 10;
	DebugLog("EnterSession\n", 0);
	while (true) {
		if (attempts-- == 0) {
			break;
		}
		ZeroMemory(&SessionDesc, sizeof(SessionDesc));
		SessionDesc.dwSize = sizeof(SessionDesc);
		SessionDesc.guidApplication = DPCHAT_GUID;
		if (PasswordBuffer[0] != 0) {
			SessionDesc.lpszPasswordA = PasswordBuffer;
		}

		if (strlen(SessionNameBuffer) != 0) {
			if (fDirectPlayIa == NULL) {
				DebugLog("DirectPlayIa NULL in EnterSession\n", 0);
				return false;
			}
			if (!fNonBlocking) {
				if (SessionGUID != NULL && !fSessionGUIDBorrowed) {
					GlobalFreePtr(SessionGUID);
				}
				fSessionGUIDBorrowed = false;
				SessionGUID = NULL;
			}
			if (SessionGUID == NULL) {
				DebugLog("Enumerating\n", 0);
				DPResult = fDirectPlayIa->EnumSessions(&SessionDesc, 0, FindSessionByNameCallback, NULL,
					DPENUMSESSIONS_AVAILABLE | DPENUMSESSIONS_RETURNSTATUS);
				while (DPResult == DPERR_CONNECTING) {
					if (fNonBlocking) {
						return false;
					}
					if (PreEnumSessionsCallback != NULL) {
						PreEnumSessionsCallback();
					}
					Sleep(1);
					DPResult = fDirectPlayIa->EnumSessions(&SessionDesc, 0, FindSessionByNameCallback, NULL,
						DPENUMSESSIONS_AVAILABLE | DPENUMSESSIONS_RETURNSTATUS);
				}
				if (SessionGUID == NULL) {
					DebugLog("Failed to Find Session\n", 0);
					continue;
				}
			}
		} else {
			/// #BUG Every nonzero dialog result, including -1, counts as success.
			if (!DialogBoxParam(NULL, MAKEINTRESOURCE(IDD_NET_PICK_GAME_SESSION_DIALOG), MainHWND, (DLGPROC)WignetSessionDialogProc, 0)) {
				return false;
			}
		}

		/// #BUG A failed session dialog can leave SessionGUID null and the join still dereferences it.
		SessionDesc.guidInstance = *SessionGUID;
		DPResult = fDirectPlayIa->Open(&SessionDesc, DPOPEN_JOIN | DPOPEN_RETURNSTATUS);
		while (DPResult == DPERR_CONNECTING) {
			if (fNonBlocking) {
				return false;
			}
			Sleep(100);
			DPResult = fDirectPlayIa->Open(&SessionDesc, DPOPEN_JOIN | DPOPEN_RETURNSTATUS);
		}
		if (DPResult == DP_OK) {
			DebugLog("EnterSession DONE\n", 0);
			SessionInited = true;
			return true;
		}
		if (DPResult == DPERR_USERCANCEL) {
			return false;
		}
		ch error[200];
		GetDirectPlayErrStr(error, DPResult);
		ch message[300] = "Failed to join session\r\rDirect Play error: ";
		strcat(message, error);
		ShowFailMessage(STR_HOST_GAME_UNAVAILABLE, message);
	}
	return false;
}

// 0x004A1FA0
BOOL CALLBACK FindSessionByNameCallback(LPCDPSESSIONDESC2 lpSessionDesc, LPDWORD lpdwTimeOut, DWORD dwFlags, LPVOID lpContext)
{
	LPGUID			lpGuid;

	if (dwFlags & DPESC_TIMEDOUT) {
		return (gWigNet->NetworkMode == WIGNET_MODEM);
	}

	if (strcmp(lpSessionDesc->lpszSessionNameA, gWigNet->SessionNameBuffer) == 0) {

		lpGuid = (LPGUID) GlobalAllocPtr( GHND, sizeof(GUID) );

		if (lpGuid != NULL) {
			*lpGuid = lpSessionDesc->guidInstance;
			gWigNet->SessionGUID = lpGuid;
		}
		return (FALSE);
	}
	return (TRUE);
}

// 0x004A2050
TWignetNetMessage *Wignet::GetNetMessage(void)
{
	DWORD receiveSize;

#if DUNE_PATCH > 102
	if (NetworkMode == WIGNET_UDP) {
		DWORD address[50];
		s4 size = kWignetReceiveChunkBytes;
		s4 addressSize = sizeof(address) - 1;
		void *data = HeapAlloc(GetProcessHeap(), 0, kWignetReceiveChunkBytes);
		size = kWignetReceiveChunkBytes;
		addressSize = sizeof(address) - 1;
		while (UDP->Read(data, size, address, addressSize)) {
			TWignetNetMessage *message = (TWignetNetMessage *)HeapAlloc(GetProcessHeap(), 0, sizeof(TWignetNetMessage));
			message->senderID = address[0];
			message->data = data;
			bf found = false;
			for (TWignetMember *member = MemberList; member != NULL; member = member->fNext) {
				if (member->fID == message->senderID) {
					found = true;
				}
			}
			if (found) {
				return message;
			}
			HeapFree(GetProcessHeap(), 0, message);
			size = kWignetReceiveChunkBytes;
			addressSize = sizeof(address) - 1;
		}
		HeapFree(GetProcessHeap(), 0, data);
		return NULL;
	}
#endif
	if (fDirectPlayIa == NULL) {
		DebugLog("GetNetMessage DP is NULL\n", 0);
		return NULL;
	}

	ch *failure = (ch *)HeapAlloc(GetProcessHeap(), 0, kWignetReceiveChunkBytes);
	ch *error = (ch *)HeapAlloc(GetProcessHeap(), 0, 1024);
	DPID *to = &DPlayerID;
	for (;;) {
		receiveSize = kWignetReceiveChunkBytes;
		DPID *from = (DPID *)HeapAlloc(GetProcessHeap(), 0, sizeof(DPID));
		void *data = HeapAlloc(GetProcessHeap(), 0, receiveSize);
		DPResult = fDirectPlayIa->Receive(from, to, DPRECEIVE_ALL, data, &receiveSize);
		while (DPResult == DPERR_BUFFERTOOSMALL) {
			HeapFree(GetProcessHeap(), 0, data);
			receiveSize += kWignetReceiveChunkBytes;
			data = HeapAlloc(GetProcessHeap(), 0, receiveSize);
			DPResult = fDirectPlayIa->Receive(from, to, DPRECEIVE_ALL, data, &receiveSize);
		}
		if (DPResult != DP_OK) {
			HeapFree(GetProcessHeap(), 0, data);
			HeapFree(GetProcessHeap(), 0, from);
			if (DPResult == DPERR_NOMESSAGES) {
				HeapFree(GetProcessHeap(), 0, failure);
				HeapFree(GetProcessHeap(), 0, error);
				return NULL;
			}
			GetDirectPlayErrStr(error, DPResult);
			wsprintf(failure, "Network Receive failed (GetNetMessage)\r\rDirect Play code: %s", error);
			ShowFailMessage(0, failure);
			HeapFree(GetProcessHeap(), 0, failure);
			HeapFree(GetProcessHeap(), 0, error);
			return NULL;
		}
		if (*from != DPID_SYSMSG) {
#if DUNE_PATCH <= 102
			if (((TWignetMessageHeader *)data)->version != kWignetVersion) {
				ShowFailMessage(0, "Version check failed on Network Message");
				SendVersionError(from);
				HeapFree(GetProcessHeap(), 0, data);
				HeapFree(GetProcessHeap(), 0, from);
				continue;
			}
#endif
			if (((TWignetMessageHeader *)data)->packetType == WIGNET_TEMP_PACKET) {
				if (StoreInTempBuffer((const TWignetTempPacketView *)data)) {
					TWignetMessageHeader *ready = (TWignetMessageHeader *)HeapAlloc(GetProcessHeap(), 0, sizeof(TWignetMessageHeader));
					ready->packetType = WIGNET_TEMP_BUFFER_READY;
#if DUNE_PATCH <= 102
					ready->version = kWignetVersion;
#endif
					TWignetNetMessage *message = (TWignetNetMessage *)HeapAlloc(GetProcessHeap(), 0, sizeof(TWignetNetMessage));
					message->senderID = 0;
					message->data = ready;
					HeapFree(GetProcessHeap(), 0, data);
					HeapFree(GetProcessHeap(), 0, from);
					HeapFree(GetProcessHeap(), 0, failure);
					HeapFree(GetProcessHeap(), 0, error);
					return message;
				}
				HeapFree(GetProcessHeap(), 0, data);
				HeapFree(GetProcessHeap(), 0, from);
				continue;
			}
			TWignetNetMessage *message = (TWignetNetMessage *)HeapAlloc(GetProcessHeap(), 0, sizeof(TWignetNetMessage));
			message->senderID = *from;
			message->data = data;
			HeapFree(GetProcessHeap(), 0, from);
			HeapFree(GetProcessHeap(), 0, failure);
			HeapFree(GetProcessHeap(), 0, error);
			return message;
		}

		void *event = NULL;
		switch (((DPMSG_GENERIC *)data)->dwType) {
			case DPSYS_DESTROYPLAYERORGROUP: {
				TWignetMemberMessage *removed = (TWignetMemberMessage *)HeapAlloc(GetProcessHeap(), 0, sizeof(TWignetMemberMessage));
				removed->header.packetType = WIGNET_MEMBER_REMOVED;
#if DUNE_PATCH <= 102
				removed->header.version = kWignetVersion;
#endif
				removed->id = ((DPMSG_DESTROYPLAYERORGROUP *)data)->dpId;
				event = removed;
				break;
			}
			case DPSYS_CREATEPLAYERORGROUP: {
				DPMSG_CREATEPLAYERORGROUP *create = (DPMSG_CREATEPLAYERORGROUP *)data;
				TWignetMemberNameMessage *added = (TWignetMemberNameMessage *)HeapAlloc(GetProcessHeap(), 0, sizeof(TWignetMemberNameMessage));
				added->header.packetType = WIGNET_MEMBER_ADDED;
#if DUNE_PATCH <= 102
				added->header.version = kWignetVersion;
#endif
				added->id = create->dpId;
				added->name[0] = 0;
				if (strlen(create->dpnName.lpszLongNameA) < sizeof(added->name)) {
					strcpy(added->name, create->dpnName.lpszLongNameA);
				} else {
					ch saved = create->dpnName.lpszLongNameA[sizeof(added->name)];
					create->dpnName.lpszLongNameA[sizeof(added->name)] = 0;
					strcpy(added->name, create->dpnName.lpszLongNameA);
					create->dpnName.lpszLongNameA[sizeof(added->name)] = saved;
				}
				event = added;
				break;
			}
			case DPSYS_SESSIONLOST: {
				CloseSession(true);
				event = HeapAlloc(GetProcessHeap(), 0, sizeof(TWignetMessageHeader));
				((TWignetMessageHeader *)event)->packetType = WIGNET_SESSION_LOST;
				break;
			}
			case DPSYS_SETPLAYERORGROUPNAME: {
				DPMSG_SETPLAYERORGROUPNAME *change = (DPMSG_SETPLAYERORGROUPNAME *)data;
				TWignetMemberNameMessage *renamed = (TWignetMemberNameMessage *)HeapAlloc(GetProcessHeap(), 0, sizeof(TWignetMemberNameMessage));
				renamed->header.packetType = WIGNET_MEMBER_RENAMED;
#if DUNE_PATCH <= 102
				renamed->header.version = kWignetVersion;
#endif
				renamed->id = change->dpId;
				renamed->name[0] = 0;
				if (strlen(change->dpnName.lpszLongNameA) < sizeof(renamed->name)) {
					strcpy(renamed->name, change->dpnName.lpszLongNameA);
				} else {
					ch saved = change->dpnName.lpszLongNameA[sizeof(renamed->name)];
					change->dpnName.lpszLongNameA[sizeof(renamed->name)] = 0;
					strcpy(renamed->name, change->dpnName.lpszLongNameA);
					change->dpnName.lpszLongNameA[sizeof(renamed->name)] = saved;
				}
				event = renamed;
				break;
			}
			case DPSYS_SETSESSIONDESC: {
				DPMSG_SETSESSIONDESC *changed = (DPMSG_SETSESSIONDESC *)data;
				if (strcmp(changed->dpDesc.lpszSessionNameA, SessionNameBuffer) != 0) {
					TWignetSessionNameMessage *renamed = (TWignetSessionNameMessage *)HeapAlloc(GetProcessHeap(), 0, sizeof(TWignetSessionNameMessage));
					renamed->header.packetType = WIGNET_SESSION_RENAMED;
#if DUNE_PATCH <= 102
					renamed->header.version = kWignetVersion;
#endif
					strcpy(renamed->name, changed->dpDesc.lpszSessionNameA);
					strcpy(SessionNameBuffer, changed->dpDesc.lpszSessionNameA);
					event = renamed;
				}
				break;
			}
			case DPSYS_HOST: {
				event = HeapAlloc(GetProcessHeap(), 0, sizeof(TWignetMessageHeader));
				((TWignetMessageHeader *)event)->packetType = WIGNET_HOST_CHANGED;
#if DUNE_PATCH <= 102
				((TWignetMessageHeader *)event)->version = kWignetVersion;
#endif
				break;
			}
		}
		if (event != NULL) {
			TWignetNetMessage *message = (TWignetNetMessage *)HeapAlloc(GetProcessHeap(), 0, sizeof(TWignetNetMessage));
			message->senderID = 0;
			message->data = event;
			if (data != NULL) {
				HeapFree(GetProcessHeap(), 0, data);
			}
			HeapFree(GetProcessHeap(), 0, from);
			HeapFree(GetProcessHeap(), 0, failure);
			HeapFree(GetProcessHeap(), 0, error);
			return message;
		}
		if (data != NULL) {
			HeapFree(GetProcessHeap(), 0, data);
		}
		HeapFree(GetProcessHeap(), 0, from);
	}
}

// 0x004A2710
s4 Wignet::SendNetMessage(void *address, void *messageBytes, s4 size, s4 sendFlags)
{
	ch buffer[256];

#if DUNE_PATCH > 102
	if (NetworkMode == WIGNET_UDP) {
		if (address == NULL) {
			UDP->Broadcast(messageBytes, size);
		} else {
			UDP->WriteTo(messageBytes, size, &address);
		}
		return 0;
	}
#endif

	if (fDirectPlayIa == NULL) {
		DebugLog("SendNetMessage DP is NULL>  Failed\n", 0);
		return 0;
	}

#if DUNE_PATCH <= 102
	((TWignetMessageHeader *)messageBytes)->version = kWignetVersion;
#endif
	if (address == NULL) {
		address = (void *)DPID_ALLPLAYERS;
	}

	DPResult = fDirectPlayIa->Send(DPlayerID, (DPID)address, sendFlags, messageBytes, size);
	if (DPResult != DP_OK) {
		GetDirectPlayErrStr(buffer, DPResult);
		ShowFailMessage(STR_NETWORK_SEND_ERROR, buffer);
	}
	/// #DECOMP The caller gets zero even when DirectPlay reports a send failure.
	return 0;
}

#if DUNE_PATCH <= 102
// 1.02: 0x0049F580
s4 Wignet::SendVersionError(DPID *from)
{
	TWignetMessageHeader reply;
	if (from != NULL && fDirectPlayIa != NULL) {
		reply.packetType = WIGNET_VERSION_ERROR;
		reply.version = kWignetVersion;
		SendNetMessage((void *)*from, &reply, sizeof(reply), 1);
	}
	return 0;
}
#endif
// 0x004A2810
bf Wignet::StoreInTempBuffer(const TWignetTempPacketView *packet)
{
	if (fStoredPacketBuffer != NULL) {
		delete [] fStoredPacketBuffer;
		fStoredPacketAllocationBytes = 0;
	}
	fStoredPacketBuffer = new ch[packet->allocationSize];
	/// #BUG A failed allocation or an oversized copy can corrupt memory while receiving a temporary packet.
	memcpy(fStoredPacketBuffer, packet->payload, packet->copySize);
	fStoredPacketAllocationBytes = packet->allocationSize;
	return true;
}

// 0x004A2880
s4 Wignet::ShowFailMessage(s4 id, const ch *msg)
{
	ch caption[512] = "";
	ch text[512] = "";
	if (id != 0) {
		LoadFailString(id, text, sizeof(text));
	}
	if (msg != NULL) {
		if (id != 0) {
			strcat(text, "\r\r");
		}
		strcat(text, msg);
	}
	LoadFailString(STR_NETWORK, caption, sizeof(caption));
	strcpy(FailMessageBuffer, text);
	if (FailMessageCallback != NULL) {
		FailMessageCallback(text);
		return 0;
	}
	if (ShowFailMessages) {
		return MessageBox(MainHWND, text, caption, MB_TOPMOST);
	}
	return 0;
}

// 0x004A29F0
s4 Wignet::LoadFailString(s4 id, ch *buffer, s4 buflen)
{
	return LoadString(ProgInstance, id, buffer, buflen);
}

// 0x004A2A10
BOOL CALLBACK WignetSelectNetworkDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message) {
	case WM_INITDIALOG:
		SendDlgItemMessage(dialog, IDC_IPX_LAN_RADIO, BM_SETCHECK, BST_CHECKED, 0);
		SendDlgItemMessage(dialog, IDC_TCP_IP_RADIO, BM_SETCHECK, BST_UNCHECKED, 0);
		SendDlgItemMessage(dialog, IDC_MODEM_TO_MODEM_RADIO, BM_SETCHECK, BST_UNCHECKED, 0);
		SendDlgItemMessage(dialog, IDC_SERIAL_RADIO, BM_SETCHECK, BST_UNCHECKED, 0);
		return FALSE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			if (SendDlgItemMessage(dialog, IDC_IPX_LAN_RADIO, BM_GETCHECK, 0, 0) == BST_CHECKED) {
				gWigNet->NetworkMode = WIGNET_PIX;
				EndDialog(dialog, 1);
				return TRUE;
			}
			if (SendDlgItemMessage(dialog, IDC_TCP_IP_RADIO, BM_GETCHECK, 0, 0) == BST_CHECKED) {
				gWigNet->NetworkMode = WIGNET_INET;
				EndDialog(dialog, 1);
				return TRUE;
			}
			if (SendDlgItemMessage(dialog, IDC_MODEM_TO_MODEM_RADIO, BM_GETCHECK, 0, 0) == BST_CHECKED) {
				gWigNet->NetworkMode = WIGNET_MODEM;
				EndDialog(dialog, 1);
				return TRUE;
			}
			if (SendDlgItemMessage(dialog, IDC_SERIAL_RADIO, BM_GETCHECK, 0, 0) == BST_CHECKED) {
				gWigNet->NetworkMode = WIGNET_SERIAL;
			}
			/// #BUG OK is accepted with no control checked, leaving NetworkMode unchanged.
			EndDialog(dialog, 1);
			return TRUE;
		case IDCANCEL:
			EndDialog(dialog, 0);
			return TRUE;
		}
	}
	return FALSE;
}

static inline void FillSessionList(HWND dialog)
{
	TWignetSession *session = gWigNet->GetSessionList(NULL);
	while (session == NULL && gWigNet->DPResult == DPERR_CONNECTING) {
		Sleep(1);
		session = gWigNet->GetSessionList(NULL);
	}
	while (session != NULL) {
		LRESULT index = SendDlgItemMessage(dialog, IDC_SESSION_LIST, LB_ADDSTRING, 0, (LPARAM)session->fName);
		SendDlgItemMessage(dialog, IDC_SESSION_LIST, LB_SETITEMDATA, index, (LPARAM)session->fID);
		session = session->fNext;
	}
}

// 0x004A2BA0
BOOL CALLBACK WignetSessionDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	LRESULT index;

	switch (message) {
	case WM_COMMAND:
		switch (HIWORD(wParam)) {
		case LBN_DBLCLK:
			if (SendDlgItemMessage(dialog, IDC_SESSION_LIST, LB_GETCOUNT, 0, 0) != 0) {
				index = SendDlgItemMessage(dialog, IDC_SESSION_LIST, LB_GETCURSEL, 0, 0);
			} else {
				index = LB_ERR;
			}
			if (index != LB_ERR) {
				SendDlgItemMessage(dialog, IDC_SESSION_LIST, LB_GETTEXT, index, (LPARAM)gWigNet->SessionNameBuffer);
				gWigNet->SessionGUID = (LPGUID)SendDlgItemMessage(dialog, IDC_SESSION_LIST, LB_GETITEMDATA, index, 0);
				gWigNet->fSessionGUIDBorrowed = true;
				EndDialog(dialog, 1);
			}
			return TRUE;
		}
		switch (LOWORD(wParam)) {
		case IDC_REFRESH_BUTTON:
			gWigNet->DestroySessionList();
			SendDlgItemMessage(dialog, IDC_SESSION_LIST, LB_RESETCONTENT, 0, 0);
			FillSessionList(dialog);
			return TRUE;
		case IDCANCEL:
			gWigNet->SessionGUID = NULL;
			gWigNet->fSessionGUIDBorrowed = false;
			EndDialog(dialog, 0);
			return TRUE;
		case IDOK:
			if (SendDlgItemMessage(dialog, IDC_SESSION_LIST, LB_GETCOUNT, 0, 0) != 0) {
				index = SendDlgItemMessage(dialog, IDC_SESSION_LIST, LB_GETCURSEL, 0, 0);
			} else {
				index = LB_ERR;
			}
			if (index != LB_ERR) {
				gWigNet->SessionGUID = (LPGUID)SendDlgItemMessage(dialog, IDC_SESSION_LIST, LB_GETITEMDATA, index,
					(LPARAM)gWigNet->SessionNameBuffer);
				SendDlgItemMessage(dialog, IDC_SESSION_LIST, LB_GETTEXT, index, (LPARAM)gWigNet->SessionNameBuffer);
				gWigNet->fSessionGUIDBorrowed = true;
				EndDialog(dialog, 1);
			} else {
				gWigNet->SessionNameBuffer[0] = 0;
				gWigNet->SessionGUID = NULL;
				gWigNet->fSessionGUIDBorrowed = false;
				EndDialog(dialog, 0);
			}
			return TRUE;
		}
		break;
	case WM_INITDIALOG:
		if (gWigNet->SessionGUID != NULL && !gWigNet->fSessionGUIDBorrowed) {
			GlobalFreePtr(gWigNet->SessionGUID);
		}
		gWigNet->fSessionGUIDBorrowed = false;
		gWigNet->SessionGUID = NULL;
		gWigNet->DestroySessionList();
		FillSessionList(dialog);
		SendDlgItemMessage(dialog, IDC_SESSION_LIST, LB_SETCURSEL, 0, 0);
		SetFocus(GetDlgItem(dialog, IDC_SESSION_LIST));
		break;
	}
	return FALSE;
}

#if DUNE_PATCH > 102
// 0x004A2F20
void Wignet::InitUDP(void)
{
	delete UDP;
	UDP = new UDPInterfaceClass;

	if (UDP->Init()) {
		UDP->Open_Socket(0);
		UDP->Start_Listening();
		UDP->Discard_In_Buffers();
		UDP->Discard_Out_Buffers();
	}
	NetworkMode = WIGNET_UDP;
	MemberList = NULL;
}

// 0x004A2FE0
void Wignet::AddMember(const ch *name, DPID id)
{
	ch buffer[100];

	TWignetMember *member = new TWignetMember;
	member->fName = new ch[strlen(name)+1];
	strcpy(member->fName, name);
	member->fID = id;
	member->fNext = MemberList;
	MemberList = member;
	DPIDToString(id, buffer);
	if (UDP->Add_Broadcast_Address(buffer)) {
		DPlayerID = id;
	}
}

// 0x004A3080
void Wignet::RemoveMember(DPID id)
{
	ch buffer[100];

	if (NetworkMode == WIGNET_UDP) {
		if (UDP) {
			DPIDToString(id, buffer);
			UDP->Remove_Broadcast_Address(buffer);
			TWignetMember *list = MemberList;
			TWignetMember *previous = NULL;

			while (list != NULL) {
				if (list->fID == id) {
					if (previous == NULL) {
						MemberList = list->fNext;
						if (list->fName != NULL) {
							delete [] list->fName;
						}
					} else {
						previous->fNext = list->fNext;
						if (list->fName != NULL) {
							delete [] list->fName;
						}
					}
					delete list;
					return;
				}
				previous = list;
				list = list->fNext;
			}
		}
	}
}
#endif

// 0x00797E50 Never referenced.
u1 gWignetUnknown00797E50[24] = {0};
