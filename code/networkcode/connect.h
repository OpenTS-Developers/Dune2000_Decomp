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

#ifndef WSPROTO_H
#define WSPROTO_H

//#include	"_WSProto.h"
#include "../moviecode/packets.h"
#include "../moviecode/ipaddr.h"

#include	<winsock.h>

#define WINSOCK_MINOR_VER		1
#define WINSOCK_MAJOR_VER		1

#define kIPv4OctetMask 0xFF
#define kIPv4SecondOctetShift 8
#define kIPv4ThirdOctetShift 16
#define kIPv4FourthOctetShift 24

#define WS_RECEIVE_BUFFER_LEN	32768
#define SOCKET_BUFFER_SIZE		32768
//#define WS_RECEIVE_BUFFER_LEN	1024
//#define SOCKET_BUFFER_SIZE		1024*128

#define PLANET_WESTWOOD_HANDLE_MAX 20

#define WM_IPXASYNCEVENT		(WM_USER + 115)
#define WM_UDPASYNCEVENT		(WM_USER + 116)

typedef enum tProtocolEnum {
	PROTOCOL_NONE,
	PROTOCOL_IPX,
	PROTOCOL_UDP
} ProtocolEnum;

class WinsockInterfaceClass {

	public:

		WinsockInterfaceClass(void);
		virtual ~WinsockInterfaceClass(void);

		bool Init(void);
		void Close(void);


		virtual void Close_Socket(void);
		virtual int  Read(void *buffer, int &buffer_len, void *address, int &address_len);
		virtual void WriteTo (void *buffer, int buffer_len, void *address);
		virtual void Broadcast (void *buffer, int buffer_len);
		virtual void Discard_In_Buffers (void);
		virtual void Discard_Out_Buffers (void);
		virtual bool Start_Listening (void);
		virtual void Stop_Listening (void);
		virtual void Clear_Socket_Error(SOCKET socket);
		virtual bool Set_Socket_Options ( void );
		// ADDRESS_UNRESOLVED
		virtual bool Add_Broadcast_Address ( void * ) {return false;}
		//void Remove_Broadcast_Address ( void * ) {}

		// 0x00407940
		virtual ProtocolEnum Get_Protocol (void) {
			return (PROTOCOL_NONE);
		};

		// ADDRESS_UNRESOLVED
		virtual int Protocol_Event_Message (void) {
			return (0);
		};

		// ADDRESS_UNRESOLVED
		virtual bool Open_Socket ( SOCKET ) {
			return (false);
		};

		// ADDRESS_UNRESOLVED
		virtual long Message_Handler(HWND, UINT, UINT, LONG) {
			return (1);
		}

		virtual bool Get_Host_Name(char *name, int len);

		typedef enum ConnectStatusEnum {
			CONNECTED_OK = 0,
			NOT_CONNECTING,
			CONNECTING,
			UNABLE_TO_CONNECT_TO_SERVER,
			CONTACTING_SERVER,
			SERVER_ADDRESS_LOOKUP_FAILED,
			RESOLVING_HOST_ADDRESS,
			UNABLE_TO_ACCEPT_CLIENT,
			UNABLE_TO_CONNECT,
			CONNECTION_LOST
		} ConnectStatusEnum;

		// ADDRESS_UNRESOLVED
		inline ConnectStatusEnum Get_Connection_Status(void) {return (ConnectStatus);}

	protected:

		CPackets InBuffers;
		CPackets OutBuffers;

		bool 					WinsockInitialised;

		SOCKET				Socket;

		HANDLE				ASync;

		unsigned char		ReceiveBuffer[WS_RECEIVE_BUFFER_LEN];

		ConnectStatusEnum	ConnectStatus;
};

class UDPInterfaceClass : public WinsockInterfaceClass {

	public:

		UDPInterfaceClass (void);
		virtual ~UDPInterfaceClass(void);

		virtual long Message_Handler(HWND window, UINT message, UINT wParam, LONG lParam);
		virtual bool Open_Socket ( SOCKET socketnum );
		virtual bool Add_Broadcast_Address ( void *address );
		virtual void Broadcast (void *buffer, int buffer_len);

		// 0x00407DF0
		virtual ProtocolEnum Get_Protocol (void) {
			return (PROTOCOL_UDP);
		};

		// 0x00407E00
		virtual int Protocol_Event_Message (void) {
			return (WM_UDPASYNCEVENT);
		};

		virtual void Remove_Broadcast_Address ( void *address );

	private:

		CIPAddresses BroadcastAddresses;

		CIPAddresses LocalAddresses;
};


#endif
