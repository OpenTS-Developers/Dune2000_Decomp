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

// VC5 11.00 #import "1998_08_20_api_1001_d2k.dll"
//     raw_interfaces_only, named_guids, rename_namespace("WOL")
// Raw COM declarations. Keep the game's const-qualified string and record spellings
// where the typelib importer erases them.
#ifndef __WOLAPI_h__
#define __WOLAPI_h__

#ifndef __REQUIRED_RPCNDR_H_VERSION__
#define __REQUIRED_RPCNDR_H_VERSION__ 440
#endif

#include <rpc.h>
#include <rpcndr.h>
#ifndef COM_NO_WINDOWS_H
#include <windows.h>
#include <ole2.h>
#endif
#include <oaidl.h>
#include <ocidl.h>

EXTERN_C const IID IID_IRTPatcher;

EXTERN_C const IID IID_IRTPatcherEvent;

EXTERN_C const IID IID_IChat;

EXTERN_C const IID IID_IChatEvent;

EXTERN_C const IID IID_IDownload;

EXTERN_C const IID IID_IDownloadEvent;

EXTERN_C const IID IID_INetUtil;

EXTERN_C const IID IID_INetUtilEvent;

EXTERN_C const IID IID_IChat2;

EXTERN_C const IID IID_IChat2Event;

EXTERN_C const IID LIBID_WOLAPILib;

EXTERN_C const CLSID CLSID_RTPatcher;

EXTERN_C const CLSID CLSID_Chat;

EXTERN_C const CLSID CLSID_Download;

EXTERN_C const CLSID CLSID_NetUtil;

EXTERN_C const CLSID CLSID_Chat2;

#pragma pack(push, 8)

// The game exposes these record types in global C++ signatures.
struct Server
{
    int gametype;
    int chattype;
    int timezone;
    float longitude;
    float lattitude;
    struct Server * next;
    unsigned char name[71];
    unsigned char connlabel[5];
    unsigned char conndata[128];
    unsigned char login[10];
    unsigned char password[10];
};

struct Channel
{
    int type;
    unsigned int minUsers;
    unsigned int maxUsers;
    unsigned int currentUsers;
    unsigned int official;
    unsigned int tournament;
    unsigned int ingame;
    unsigned int flags;
    unsigned long reserved;
    unsigned long ipaddr;
    int latency;
    int hidden;
    struct Channel * next;
    unsigned char name[17];
    unsigned char topic[81];
    unsigned char location[65];
    unsigned char key[9];
    unsigned char exInfo[41];
};

struct User
{
    unsigned int flags;
    int group;
    unsigned long reserved;
    unsigned long reserved2;
    unsigned long reserved3;
    unsigned long reserved4;
    unsigned long ipaddr;
    unsigned long squad_icon;
    struct User * next;
    unsigned char name[10];
    unsigned char squadname[41];
};

struct Update
{
    unsigned long SKU;
    unsigned long version;
    int required;
    struct Update * next;
    unsigned char Server[65];
    unsigned char patchpath[256];
    unsigned char patchfile[33];
    unsigned char login[33];
    unsigned char password[65];
    unsigned char localpath[256];
};

struct Ladder
{
    unsigned int SKU;
    unsigned int team_no;
    unsigned int wins;
    unsigned int losses;
    unsigned int points;
    unsigned int kills;
    unsigned int rank;
    unsigned int rung;
    unsigned int disconnects;
    unsigned int team_rung;
    unsigned int provisional;
    unsigned int last_game_date;
    unsigned int win_streak;
    unsigned int reserved1;
    unsigned int reserved2;
    struct Ladder * next;
    unsigned char login_name[40];
};

namespace WOL {

using ::User;
using ::Update;
using ::Ladder;

//
// Forward references and typedefs
//

struct /* coclass */ RTPatcher;
struct __declspec(uuid("925cdede-71b9-11d1-b1c5-006097176556"))
/* interface */ IRTPatcher;
struct __declspec(uuid("925cdee3-71b9-11d1-b1c5-006097176556"))
/* interface */ IRTPatcherEvent;
struct /* coclass */ Chat;
struct __declspec(uuid("4dd3baf4-7579-11d1-b1c6-006097176556"))
/* interface */ IChat;
struct __declspec(uuid("4dd3baf6-7579-11d1-b1c6-006097176556"))
/* interface */ IChatEvent;
struct /* coclass */ Download;
struct __declspec(uuid("0bf5fceb-9f03-11d1-9dc7-006097c54321"))
/* dual interface */ IDownload;
struct __declspec(uuid("6869e99d-9fb4-11d1-9dc8-006097c54321"))
/* interface */ IDownloadEvent;
struct /* coclass */ NetUtil;
struct __declspec(uuid("b832b0aa-a7d3-11d1-97c3-00609706fa0c"))
/* interface */ INetUtil;
struct __declspec(uuid("b832b0ac-a7d3-11d1-97c3-00609706fa0c"))
/* interface */ INetUtilEvent;
struct /* coclass */ Chat2;
struct __declspec(uuid("8b938190-ef3f-11d1-9808-00609706fa0c"))
/* interface */ IChat2;
struct __declspec(uuid("8b938192-ef3f-11d1-9808-00609706fa0c"))
/* interface */ IChat2Event;

//
// Type library items
//

struct __declspec(uuid("925cdedf-71b9-11d1-b1c5-006097176556"))
RTPatcher;
    // [ default ] interface IRTPatcher
    // [ default, source ] interface IRTPatcherEvent

struct __declspec(uuid("925cdede-71b9-11d1-b1c5-006097176556"))
IRTPatcher : IUnknown
{
    //
    // Raw methods provided by interface
    //

    virtual HRESULT __stdcall ApplyPatch (
        LPCSTR destpath,
        LPCSTR filename ) = 0;
    virtual HRESULT __stdcall PumpMessages ( ) = 0;
};

struct __declspec(uuid("925cdee3-71b9-11d1-b1c5-006097176556"))
IRTPatcherEvent : IUnknown
{
    //
    // Raw methods provided by interface
    //

    virtual HRESULT __stdcall OnProgress (
        LPCSTR filename,
        int progress ) = 0;
    virtual HRESULT __stdcall OnTermination (
        long success ) = 0;
};

struct __declspec(uuid("4dd3baf5-7579-11d1-b1c6-006097176556"))
Chat;
    // [ default ] interface IChat
    // [ default, source ] interface IChatEvent

struct __declspec(uuid("4dd3baf4-7579-11d1-b1c6-006097176556"))
IChat : IUnknown
{
    //
    // Raw methods provided by interface
    //

    virtual HRESULT __stdcall PumpMessages ( ) = 0;
    virtual HRESULT __stdcall RequestServerList (
        unsigned long SKU,
        unsigned long current_version,
        LPCSTR loginname,
        LPCSTR password,
        int timeout ) = 0;
    virtual HRESULT __stdcall RequestConnection (
        ::Server * Server,
        int timeout,
        int domangle ) = 0;
    virtual HRESULT __stdcall RequestChannelList (
        int channelType,
        int autoping ) = 0;
    virtual HRESULT __stdcall RequestChannelCreate (
        ::Channel * Channel ) = 0;
    virtual HRESULT __stdcall RequestChannelJoin (
        ::Channel * Channel ) = 0;
    virtual HRESULT __stdcall RequestChannelLeave ( ) = 0;
    virtual HRESULT __stdcall RequestUserList ( ) = 0;
    virtual HRESULT __stdcall RequestPublicMessage (
        LPCSTR message ) = 0;
    virtual HRESULT __stdcall RequestPrivateMessage (
        ::User * users,
        LPCSTR message ) = 0;
    virtual HRESULT __stdcall RequestLogout ( ) = 0;
    virtual HRESULT __stdcall RequestPrivateGameOptions (
        ::User * users,
        LPCSTR options ) = 0;
    virtual HRESULT __stdcall RequestPublicGameOptions (
        LPCSTR options ) = 0;
    virtual HRESULT __stdcall RequestPublicAction (
        LPCSTR action ) = 0;
    virtual HRESULT __stdcall RequestPrivateAction (
        ::User * users,
        LPCSTR action ) = 0;
    virtual HRESULT __stdcall RequestGameStart (
        ::User * users ) = 0;
    virtual HRESULT __stdcall RequestChannelTopic (
        LPCSTR topic ) = 0;
    virtual HRESULT __stdcall GetVersion (
        unsigned long * version ) = 0;
    virtual HRESULT __stdcall RequestUserKick (
        ::User * User ) = 0;
    virtual HRESULT __stdcall RequestUserIP (
        ::User * User ) = 0;
    virtual HRESULT __stdcall GetGametypeInfo (
        unsigned int gtype,
        int icon_size,
        unsigned char * * bitmap,
        int * bmp_bytes,
        LPCSTR * name,
        LPCSTR * URL ) = 0;
    virtual HRESULT __stdcall RequestFind (
        ::User * User ) = 0;
    virtual HRESULT __stdcall RequestPage (
        ::User * User,
        LPCSTR message ) = 0;
    virtual HRESULT __stdcall SetFindPage (
        int findOn,
        int pageOn ) = 0;
    virtual HRESULT __stdcall SetSquelch (
        ::User * User,
        int squelch ) = 0;
    virtual HRESULT __stdcall GetSquelch (
        ::User * User ) = 0;
    virtual HRESULT __stdcall SetChannelFilter (
        int channelType ) = 0;
    virtual HRESULT __stdcall RequestGameEnd ( ) = 0;
    virtual HRESULT __stdcall SetLangFilter (
        int onoff ) = 0;
    virtual HRESULT __stdcall RequestChannelBan (
        LPCSTR name,
        int ban ) = 0;
    virtual HRESULT __stdcall GetGametypeList (
        LPCSTR * list ) = 0;
    virtual HRESULT __stdcall GetHelpURL (
        LPCSTR * URL ) = 0;
    virtual HRESULT __stdcall SetProductSKU (
        unsigned long SKU ) = 0;
    virtual HRESULT __stdcall GetNick (
        int num,
        LPCSTR * nick,
        LPCSTR * pass ) = 0;
    virtual HRESULT __stdcall SetNick (
        int num,
        LPCSTR nick,
        LPCSTR pass,
        int domangle ) = 0;
    virtual HRESULT __stdcall GetLobbyCount (
        int * count ) = 0;
    virtual HRESULT __stdcall RequestRawMessage (
        LPCSTR ircmsg ) = 0;
    virtual HRESULT __stdcall GetAttributeValue (
        LPCSTR attrib,
        LPCSTR * value ) = 0;
    virtual HRESULT __stdcall SetAttributeValue (
        LPCSTR attrib,
        LPCSTR value ) = 0;
    virtual HRESULT __stdcall SetChannelExInfo (
        LPCSTR info ) = 0;
    virtual HRESULT __stdcall StopAutoping ( ) = 0;
};

struct __declspec(uuid("4dd3baf6-7579-11d1-b1c6-006097176556"))
IChatEvent : IUnknown
{
    //
    // Raw methods provided by interface
    //

    virtual HRESULT __stdcall OnServerList (
        HRESULT res,
        ::Server * servers ) = 0;
    virtual HRESULT __stdcall OnUpdateList (
        HRESULT res,
        ::Update * updates ) = 0;
    virtual HRESULT __stdcall OnServerError (
        HRESULT res,
        LPCSTR ircmsg ) = 0;
    virtual HRESULT __stdcall OnConnection (
        HRESULT res,
        LPCSTR motd ) = 0;
    virtual HRESULT __stdcall OnMessageOfTheDay (
        HRESULT res,
        LPCSTR motd ) = 0;
    virtual HRESULT __stdcall OnChannelList (
        HRESULT res,
        ::Channel * channels ) = 0;
    virtual HRESULT __stdcall OnChannelCreate (
        HRESULT res,
        ::Channel * Channel ) = 0;
    virtual HRESULT __stdcall OnChannelJoin (
        HRESULT res,
        ::Channel * Channel,
        ::User * User ) = 0;
    virtual HRESULT __stdcall OnChannelLeave (
        HRESULT res,
        ::Channel * Channel,
        ::User * User ) = 0;
    virtual HRESULT __stdcall OnChannelTopic (
        HRESULT res,
        ::Channel * Channel,
        LPCSTR topic ) = 0;
    virtual HRESULT __stdcall OnPrivateAction (
        HRESULT res,
        ::User * User,
        LPCSTR action ) = 0;
    virtual HRESULT __stdcall OnPublicAction (
        HRESULT res,
        ::Channel * Channel,
        ::User * User,
        LPCSTR action ) = 0;
    virtual HRESULT __stdcall OnUserList (
        HRESULT res,
        ::Channel * Channel,
        ::User * users ) = 0;
    virtual HRESULT __stdcall OnPublicMessage (
        HRESULT res,
        ::Channel * Channel,
        ::User * User,
        LPCSTR message ) = 0;
    virtual HRESULT __stdcall OnPrivateMessage (
        HRESULT res,
        ::User * User,
        LPCSTR message ) = 0;
    virtual HRESULT __stdcall OnSystemMessage (
        HRESULT res,
        LPCSTR message ) = 0;
    virtual HRESULT __stdcall OnNetStatus (
        HRESULT res ) = 0;
    virtual HRESULT __stdcall OnLogout (
        HRESULT status,
        ::User * User ) = 0;
    virtual HRESULT __stdcall OnPrivateGameOptions (
        HRESULT res,
        ::User * User,
        LPCSTR options ) = 0;
    virtual HRESULT __stdcall OnPublicGameOptions (
        HRESULT res,
        ::Channel * Channel,
        ::User * User,
        LPCSTR options ) = 0;
    virtual HRESULT __stdcall OnGameStart (
        HRESULT res,
        ::Channel * Channel,
        ::User * users,
        int gameid ) = 0;
    virtual HRESULT __stdcall OnUserKick (
        HRESULT res,
        ::Channel * Channel,
        ::User * kicked,
        ::User * kicker ) = 0;
    virtual HRESULT __stdcall OnUserIP (
        HRESULT res,
        ::User * User ) = 0;
    virtual HRESULT __stdcall OnFind (
        HRESULT res,
        ::Channel * chan ) = 0;
    virtual HRESULT __stdcall OnPageSend (
        HRESULT res ) = 0;
    virtual HRESULT __stdcall OnPaged (
        HRESULT res,
        ::User * User,
        LPCSTR message ) = 0;
    virtual HRESULT __stdcall OnServerBannedYou (
        HRESULT res,
        long bannedTill ) = 0;
    virtual HRESULT __stdcall OnUserFlags (
        HRESULT res,
        LPCSTR name,
        unsigned int flags,
        unsigned int mask ) = 0;
    virtual HRESULT __stdcall OnChannelBan (
        HRESULT res,
        LPCSTR name,
        int banned ) = 0;
};

struct __declspec(uuid("bf6ea206-9e55-11d1-9dc6-006097c54321"))
Download;
    // [ default ] interface IDownload
    // [ default, source ] interface IDownloadEvent

struct __declspec(uuid("0bf5fceb-9f03-11d1-9dc7-006097c54321"))
IDownload : IUnknown
{
    //
    // Raw methods provided by interface
    //

    virtual HRESULT __stdcall DownloadFile (
        LPCSTR Server,
        LPCSTR login,
        LPCSTR password,
        LPCSTR file,
        LPCSTR localfile,
        LPCSTR regkey ) = 0;
    virtual HRESULT __stdcall Abort ( ) = 0;
    virtual HRESULT __stdcall PumpMessages ( ) = 0;
};

struct __declspec(uuid("6869e99d-9fb4-11d1-9dc8-006097c54321"))
IDownloadEvent : IUnknown
{
    //
    // Raw methods provided by interface
    //

    virtual HRESULT __stdcall OnEnd ( ) = 0;
    virtual HRESULT __stdcall OnError (
        int error ) = 0;
    virtual HRESULT __stdcall OnProgressUpdate (
        int bytesread,
        int totalsize,
        int timetaken,
        int timeleft ) = 0;
    virtual HRESULT __stdcall OnQueryResume ( ) = 0;
    virtual HRESULT __stdcall OnStatusUpdate (
        int status ) = 0;
};

struct __declspec(uuid("b832b0ab-a7d3-11d1-97c3-00609706fa0c"))
NetUtil;
    // [ default ] interface INetUtil
    // [ default, source ] interface INetUtilEvent

struct __declspec(uuid("b832b0aa-a7d3-11d1-97c3-00609706fa0c"))
INetUtil : IUnknown
{
    //
    // Raw methods provided by interface
    //

    virtual HRESULT __stdcall RequestGameresSend (
        LPCSTR host,
        int port,
        unsigned char * data,
        int length ) = 0;
    virtual HRESULT __stdcall RequestLadderSearch (
        LPCSTR host,
        int port,
        LPCSTR key,
        unsigned long SKU,
        int team,
        int cond,
        int sort,
        int number,
        int leading ) = 0;
    virtual HRESULT __stdcall RequestLadderList (
        LPCSTR host,
        int port,
        LPCSTR keys,
        unsigned long SKU,
        int team,
        int cond,
        int sort ) = 0;
    virtual HRESULT __stdcall RequestPing (
        LPCSTR host,
        int timeout,
        int * handle ) = 0;
    virtual HRESULT __stdcall PumpMessages ( ) = 0;
    virtual HRESULT __stdcall GetAvgPing (
        unsigned long ip,
        int * avg ) = 0;
};

struct __declspec(uuid("b832b0ac-a7d3-11d1-97c3-00609706fa0c"))
INetUtilEvent : IUnknown
{
    //
    // Raw methods provided by interface
    //

    virtual HRESULT __stdcall OnPing (
        HRESULT res,
        int time,
        unsigned long ip,
        int handle ) = 0;
    virtual HRESULT __stdcall OnLadderList (
        HRESULT res,
        ::Ladder * list,
        int totalCount,
        long timeStamp,
        int keyRung ) = 0;
    virtual HRESULT __stdcall OnGameresSent (
        HRESULT res ) = 0;
};

struct __declspec(uuid("8b938191-ef3f-11d1-9808-00609706fa0c"))
Chat2;
    // [ default ] interface IChat2
    // [ default, source ] interface IChat2Event

struct __declspec(uuid("8b938190-ef3f-11d1-9808-00609706fa0c"))
IChat2 : IUnknown
{
    //
    // Raw methods provided by interface
    //

    virtual HRESULT __stdcall PumpMessages ( ) = 0;
    virtual HRESULT __stdcall RequestConnection (
        ::Server * Server,
        int timeout ) = 0;
    virtual HRESULT __stdcall RequestMessage (
        unsigned long who,
        LPCSTR message ) = 0;
    virtual HRESULT __stdcall GetTypeFromGID (
        unsigned long id,
        enum GTYPE_ * type ) = 0;
    virtual HRESULT __stdcall RequestChannelList ( ) = 0;
    virtual HRESULT __stdcall RequestChannelJoin (
        LPCSTR name ) = 0;
    virtual HRESULT __stdcall RequestChannelLeave (
        ::Channel * chan ) = 0;
    virtual HRESULT __stdcall RequestUserList (
        ::Channel * chan ) = 0;
    virtual HRESULT __stdcall RequestLogout ( ) = 0;
    virtual HRESULT __stdcall RequestChannelCreate (
        ::Channel * chan ) = 0;
    virtual HRESULT __stdcall RequestRawCmd (
        LPCSTR cmd ) = 0;
};

enum GTYPE_
{
    Server = 0,
    Channel = 1,
    CLIENT = 2
};

struct __declspec(uuid("8b938192-ef3f-11d1-9808-00609706fa0c"))
IChat2Event : IUnknown
{
    //
    // Raw methods provided by interface
    //

    virtual HRESULT __stdcall OnNetStatus (
        HRESULT res ) = 0;
    virtual HRESULT __stdcall OnMessage (
        HRESULT res,
        ::User * User,
        LPCSTR message ) = 0;
    virtual HRESULT __stdcall OnChannelList (
        HRESULT res,
        ::Channel * list ) = 0;
    virtual HRESULT __stdcall OnChannelJoin (
        HRESULT res,
        ::Channel * chan,
        ::User * User ) = 0;
    virtual HRESULT __stdcall OnLogin (
        HRESULT res ) = 0;
    virtual HRESULT __stdcall OnUserList (
        HRESULT res,
        ::Channel * chan,
        ::User * users ) = 0;
    virtual HRESULT __stdcall OnChannelLeave (
        HRESULT res,
        ::Channel * chan,
        ::User * User ) = 0;
    virtual HRESULT __stdcall OnChannelCreate (
        HRESULT res,
        ::Channel * chan ) = 0;
    virtual HRESULT __stdcall OnUnknownLine (
        HRESULT res,
        LPCSTR line ) = 0;
};

} // namespace WOL

#pragma pack(pop)

// The three client pointers have existing global C++ linkage. These tags
// inherit the imported COM vtables without adding any slots or data.
struct IChat : WOL::IChat {};
struct IDownload : WOL::IDownload {};
struct INetUtil : WOL::INetUtil {};

using WOL::IChatEvent;
using WOL::IDownloadEvent;
using WOL::INetUtilEvent;

#endif
