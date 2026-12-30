/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_WIGNET_H
#define DUNE_WIGNET_H

#include "always.h"
#include "lib/dplay.h"
#include "lib/dplobby.h"

#define kWignetMemberNameBytes 128
#define kWignetSessionNameBytes 1024

#if DUNE_PATCH > 102
class UDPInterfaceClass;
#endif

struct TWignetNetworkType {
	TWignetNetworkType *fNext;
	s4 fType;
};

struct TWignetSession {
	TWignetSession *fNext;
	GUID *fID;
	ch *fName;
};

struct TWignetMember {
	TWignetMember *fNext;
	DPID fID;
	ch *fName;
};

struct TWignetBufferNode {
	TWignetBufferNode *fNext;
	s4 fUnknown0004; // Never read or written; the game never adds a node.
	ch *fBuffer;
};

enum eWignetMessageType {
	WIGNET_SESSION_LOST = 10,
	WIGNET_MEMBER_REMOVED = 20,
#if DUNE_PATCH <= 102
	WIGNET_VERSION_ERROR = 30,
#endif
	WIGNET_TEMP_BUFFER_READY = 40,
	WIGNET_TEMP_PACKET = 50,
	WIGNET_HOST_CHANGED = 60,
	WIGNET_MEMBER_ADDED = 70,
	WIGNET_MEMBER_RENAMED = 80,
	WIGNET_SESSION_RENAMED = 90
};

struct TWignetNetMessage {
	DPID senderID;
	void *data;
};

struct TWignetTempPacketView {
	u1 unknown0000[10]; // sequence and type as in TWignetMessageHeader, then four bytes that are never read.
	u2 allocationSize;
	u2 copySize;
	ch payload[1];
};

enum eNetworkType {
	WIGNET_NONE = 0,
	WIGNET_MODEM = 1,
	WIGNET_INET = 2,
	WIGNET_SERIAL = 3,
	WIGNET_PIX = 4,
#if DUNE_PATCH > 102
	WIGNET_UDP = 5,
#endif
	WIGNET_COUNT = 5
};

class Wignet
{
public:
	// NO_OUT_OF_LINE_COUNTERPART
	inline const ch *GetMemberName(void) { return MemberNameBuffer; }

	Wignet(HINSTANCE instance, HWND window);
	~Wignet(void);

	void Init(HINSTANCE instance, HWND window);
	void SetMode(bf hostSession, s4 maxplayers, bf nonBlocking, bf migrateHost);
	bf SetSessionName(const ch *membername, const ch *sessionname, const ch *password);
	TWignetNetworkType *GetNetworkTypes(void);
	bf TestPort(const ch *port);
	bf GetModemName(void);
	void DestroySessionList(void);
	void DestroyMemberList(void);
	TWignetSession *GetSessionList(const ch *password);
	TWignetMember *GetMemberList(LPGUID guid);
	bf StartSession(void);
	bf JoinSession(void);
	bf SetNetworkType(eNetworkType type, const ch *address);
	bf JoinMember(void);
	bf SelectNetwork(void);
	void CloseSession(s4 close);
	bf ChangeMemberName(const ch *name, bf notifyPlayers);
	bf InitSession(void);
	void GetCOMErrStr(ch *buffer, s4 code);
	void GetDirectPlayErrStr(ch *buffer, s4 code);
	bf EnterSession(void);
	TWignetNetMessage *GetNetMessage(void);
	s4 SendNetMessage(void *address, void *messageBytes, s4 size, s4 sendFlags);
#if DUNE_PATCH <= 102
	s4 SendVersionError(DPID *from);
#endif
	bf StoreInTempBuffer(const TWignetTempPacketView *packet);
	s4 ShowFailMessage(s4 id, const ch *msg);
	s4 LoadFailString(s4 id, ch *buffer, s4 buflen);
#if DUNE_PATCH > 102
	void InitUDP(void);
	void AddMember(const ch *name, DPID id);
	void RemoveMember(DPID id);
#endif

public:
	bf fHostSession;
	bf fNonBlocking;
	bf fMigrateHost;
	bf fUnknown0003; // Init sets it to false; never read.
	ch fUnknown0004[20]; // Init sets the first character to 0; never used after that.
	ch SessionNameBuffer[kWignetSessionNameBytes];
	ch MemberNameBuffer[kWignetMemberNameBytes];
	ch PasswordBuffer[128];
	s4 NetworkMode;
	ch TempBuffer[1024];
	s4 MaxPlayers;
	DPID DPlayerID;
	s4 fUnknown0924; // Never read or written.
	IID *SessionGUID;
	bf fSessionGUIDBorrowed;
	s4 fUnknown0930; // SelectNetwork and CloseSession set it to 0; never read.
	HWND MainHWND;
	HINSTANCE ProgInstance;
	void (*FailMessageCallback)(const ch *);
	bf ShowFailMessages;
	ch FailMessageBuffer[1024];
	HRESULT DPResult;
	void (*PreEnumSessionsCallback)(void);
	bf SessionInited;
	s4 fStoredPacketAllocationBytes;
	ch *fStoredPacketBuffer;
	TWignetBufferNode *fBufferList;
	TWignetSession *SessionList;
	TWignetMember *MemberList;
	TWignetNetworkType *NetworkTypeList;
	ch ModemName[2048];
	DWORD dwComPort;
	DWORD dwBaudRate;
	DWORD dwStopBits;
	DWORD dwParity;
	DWORD dwFlowControl;
	LPDIRECTPLAY DirectPlayIa;
	LPDIRECTPLAY3A fDirectPlayIa;
	DPSESSIONDESC2 SessionDesc;
	LPDIRECTPLAYLOBBY DirectPlayLobbyIa;
	LPDIRECTPLAYLOBBY2 DirectPlayLobby2Ia;
#if DUNE_PATCH > 102
	UDPInterfaceClass *UDP;
#endif
};

#endif
