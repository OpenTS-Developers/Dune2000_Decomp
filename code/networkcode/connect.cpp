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

#include "connect.h"
#include "../winmain.h"

#include	<stdio.h>

// 0x004078D0
WinsockInterfaceClass::WinsockInterfaceClass(void)
{
	WinsockInitialised = false;
	ASync = INVALID_HANDLE_VALUE;
	Socket = INVALID_SOCKET;
}

// 0x00407990
WinsockInterfaceClass::~WinsockInterfaceClass(void)
{
	Close();
}

// FORCED: stands in for a function the linker dropped
void Set_Socket_Timer(HWND window, UINT milliseconds)
{
	KillTimer(window, 1);
	SetTimer(window, 1, milliseconds, NULL);
}

// 0x004079F0
void WinsockInterfaceClass::Close(void)
{

	if (!WinsockInitialised) return;

	Stop_Listening();

	Close_Socket();

	WSACleanup();

	WinsockInitialised = false;
}

// 0x00407A20
void WinsockInterfaceClass::Close_Socket (void)
{
	if ( Socket != INVALID_SOCKET ) {
		closesocket (Socket);
		Socket = INVALID_SOCKET;
	}
}

// 0x00407A40
bool WinsockInterfaceClass::Start_Listening (void)
{
	int i = 10;
	while (i--) {
		if (WSAAsyncSelect ( Socket, MainWindow, Protocol_Event_Message(), FD_READ | FD_WRITE) != SOCKET_ERROR ) {
			return (true);
		}
//		WWDebugString ( "TS: Async select failed.\n" );
//		assert (false);
#if DUNE_PATCH == 103
		OutputDebugString ("Async select failed.\n");
#endif
		WSACancelAsyncRequest(ASync);
		ASync = INVALID_HANDLE_VALUE;
		Sleep (350);
	}

	return (false);
}

// 0x00407AB0
void WinsockInterfaceClass::Stop_Listening (void)
{
	if ( ASync != INVALID_HANDLE_VALUE ) {
		WSACancelAsyncRequest ( ASync );
		ASync = INVALID_HANDLE_VALUE;
	}
}

// 0x00407AD0
void WinsockInterfaceClass::Discard_In_Buffers (void)
{
	InBuffers.Clear();
}

// 0x00407AE0
void WinsockInterfaceClass::Discard_Out_Buffers (void)
{
	OutBuffers.Clear();
}

// 0x00407AF0
bool WinsockInterfaceClass::Init(void)
{
	short version;
	int 	rc;

	if (WinsockInitialised) return (true);

	char	*buffer = new char [sizeof (WSADATA) + 1024];
	WSADATA *winsock_info = (WSADATA*) (&buffer[0]);

	Socket =INVALID_SOCKET;
	ASync = INVALID_HANDLE_VALUE;
	Discard_In_Buffers();
	Discard_Out_Buffers();

	version = (WINSOCK_MINOR_VER << 8) | WINSOCK_MAJOR_VER;
#if DUNE_PATCH == 103
	char out[200];
	OutputDebugString ("About to call WSAStartup\n");
#endif
	rc = WSAStartup(version, winsock_info);
	if (rc != 0) {
		//char out[128];
		//sprintf (out, "TS: Winsock failed to initialise - error code %d.\n", GetLastError() );
		//OutputDebugString (out);
#if DUNE_PATCH == 103
		sprintf (out, "Winsock failed to initialise - error code %d.\n", WSAGetLastError());
		OutputDebugString (out);
#endif
		delete [] buffer;
		return (false);
	}

#if DUNE_PATCH == 103
	OutputDebugString ("Winsock initialised OK\n");
#endif
	if ((winsock_info->wVersion & 0x00ff) != (version & 0x00ff) ||
		(winsock_info->wVersion >> 8) != (version >> 8)) {
		//OutputDebugString ("TS: Winsock version is less than 1.1\n" );
#if DUNE_PATCH == 103
		OutputDebugString ("Winsock version is less than 1.1\n");
#endif
		delete [] buffer;
		return (false);
	}

#if DUNE_PATCH == 103
	sprintf (out, "Winsock version is %d.%d\n", winsock_info->wVersion & 0x00ff, winsock_info->wVersion >> 8);
	OutputDebugString (out);
#endif
	WinsockInitialised = true;

	delete [] buffer;
	return (true);
}

// 0x00407B80
int WinsockInterfaceClass::Read(void *buffer, int &buffer_len, void *address, int &address_len)
{
	address_len = address_len;

	WindowsMessageLoop();

	//if ( InBuffers.Count() == 0 ) return (0);

	int packetnum = 0;
	WinsockBufferType packet;
	buffer_len = 0;

	if (InBuffers.Pop(&packet)) {
//		assert ( buffer_len >= packet->BufferLen );
//		assert ( address_len >= sizeof (packet->Address) );

		memcpy ( buffer, packet.Buffer, packet.BufferLen );
		memcpy ( address, &packet.Address, sizeof (packet.Address) );

		buffer_len = packet.BufferLen;
	}

	return ( buffer_len );
}

// 0x00407BF0
void WinsockInterfaceClass::WriteTo(void *buffer, int buffer_len, void *address)
{
	WinsockBufferType packet;
#if DUNE_PATCH == 103
	char out[200];
	sprintf (out, "WriteTo: B: %x BL: %d\n", buffer, buffer_len);
	OutputDebugString (out);
	if (buffer_len > 200) OutputDebugString ("FAILED!!!\n");
#endif

	memcpy ( packet.Buffer, buffer, buffer_len );
	packet.BufferLen = buffer_len;
	packet.IsBroadcast = false;
	memcpy ( &packet.Address, address, sizeof (packet.Address) );

	OutBuffers.Push ( &packet );

	SendMessage ( MainWindow, Protocol_Event_Message(), 0, (LONG)FD_WRITE );

	WindowsMessageLoop();
}

// 0x00407C70
void WinsockInterfaceClass::Broadcast (void *buffer, int buffer_len)
{

	WinsockBufferType packet;

	memcpy ( packet.Buffer, buffer, buffer_len );
	packet.BufferLen = buffer_len;

	packet.IsBroadcast = true;

	OutBuffers.Push ( &packet );

	SendMessage ( MainWindow, Protocol_Event_Message(), 0, (LONG)FD_WRITE );

	WindowsMessageLoop();
}

// 0x00407CE0
void WinsockInterfaceClass::Clear_Socket_Error(SOCKET socket)
{
	unsigned long error_code;
	int length = 4;

	getsockopt (socket, SOL_SOCKET, SO_ERROR, (char*)&error_code, &length);
	error_code = 0;
	setsockopt (socket, SOL_SOCKET, SO_ERROR, (char*)&error_code, length);
}

// 0x00407D30
bool WinsockInterfaceClass::Set_Socket_Options ( void )
{
	// 0x004DB9B8
	static int		socket_transmit_buffer_size = SOCKET_BUFFER_SIZE;
	// 0x004DB9BC
	static int		socket_receive_buffer_size = SOCKET_BUFFER_SIZE;

	int err = setsockopt ( Socket, SOL_SOCKET, SO_RCVBUF, (char*)&socket_receive_buffer_size, 4);
#if DUNE_PATCH == 103
	if (err == SOCKET_ERROR) {
		char out[200];
		sprintf (out, "Failed to set socket option SO_RCVBUF - error code %d.\n", WSAGetLastError());
		OutputDebugString (out);
	} else {
		OutputDebugString ("Socket option SO_RCVBUF set OK\n");
	}
#endif
	#if 0
	if ( err == INVALID_SOCKET ) {
		char out[128];
		sprintf (out, "TS: Failed to set IPX socket option SO_RCVBUF - error code %d.\n", GetLastError() );
		OutputDebugString (out);
		assert ( err != INVALID_SOCKET );
	}
	#endif

	err = setsockopt ( Socket, SOL_SOCKET, SO_SNDBUF, (char*)&socket_transmit_buffer_size, 4);
#if DUNE_PATCH == 103
	if (err == SOCKET_ERROR) {
		char out[200];
		sprintf (out, "Failed to set socket option SO_SNDBUF - error code %d.\n", WSAGetLastError());
		OutputDebugString (out);
	} else {
		OutputDebugString ("Socket option SO_SNDBUF set OK\n");
	}
#endif
	#if 0
	if ( err == INVALID_SOCKET ) {
		char out[128];
		sprintf (out, "TS: Failed to set IPX socket option SO_SNDBUF - error code %d.\n", GetLastError() );
		OutputDebugString (out);
		assert ( err != INVALID_SOCKET );
	}
	#endif

	return ( true );
}

// 0x00407D70
bool WinsockInterfaceClass::Get_Host_Name(char *name, int len)
{
#if DUNE_PATCH == 103
	char out[200];
#endif
	int rc = gethostname(name, len);
	if (rc == SOCKET_ERROR) {
#if DUNE_PATCH == 103
		sprintf (out, "Error - WinsockInterface Unable to get host name. Error code %d\n", WSAGetLastError());
		OutputDebugString (out);
#endif
		return (false);
	}
#if DUNE_PATCH == 103
	sprintf (out, "WinsockInterface Host name is %s\n", name);
	OutputDebugString (out);
#endif
	return (true);
}

// 0x00407D90
UDPInterfaceClass::UDPInterfaceClass (void) : WinsockInterfaceClass()
{}

// 0x00407E30
UDPInterfaceClass::~UDPInterfaceClass (void)
{
	BroadcastAddresses.Clear();
	LocalAddresses.Clear();
	Close();
}

// 0x00407EC0
bool UDPInterfaceClass::Add_Broadcast_Address (void *address)
{
#if DUNE_PATCH == 103
	char out[200];
	sprintf (out, "Adding Address : %s\n", address);
	OutputDebugString (out);
#endif
	bool res = false;
	if (LocalAddresses.Exists((const char *)address)) {
		res = true;
#if DUNE_PATCH == 103
		OutputDebugString ("Ignoring:  LOCAL\n");
#endif
	} else {
		BroadcastAddresses.Add ((const char *)address);
	}
	return (res);
}

// 0x00407F00
void UDPInterfaceClass::Remove_Broadcast_Address(void *address)
{
	BroadcastAddresses.Remove((const char *)address);
}

// 0x00407F20
bool UDPInterfaceClass::Open_Socket ( SOCKET )
{
	LINGER ling;
	struct 	sockaddr_in addr;

	if ( !WinsockInitialised ) {
		if ( !Init()) return ( false );;
	}

#if DUNE_PATCH == 103
	OutputDebugString ("About to open a UDP socket\n");
#endif
	Socket = socket(AF_INET, SOCK_DGRAM, 0);
	if (Socket == INVALID_SOCKET) {
		return (false);
	}

	addr.sin_family = AF_INET;
	addr.sin_port = (unsigned short) htons ( (unsigned short) 1234);
	addr.sin_addr.s_addr = htonl (INADDR_ANY);

#if DUNE_PATCH == 103
	OutputDebugString ("About to bind the UDP socket\n");
#endif
	if ( bind (Socket, (LPSOCKADDR)&addr, sizeof(addr) ) == SOCKET_ERROR) {
		Close_Socket ();
		return (false);
	}

	char hostname[128];
#if DUNE_PATCH == 103
	char out[200];
	OutputDebugString ("About to query the host name\n");
	if (gethostname(hostname, 128)) {
		sprintf (out, "Host Name is %s\n", hostname);
		OutputDebugString (out);
	}
	OutputDebugString ("About to call gethostbyname\n");
#else
	gethostname(hostname, 128);
#endif
//	WWDebugString (hostname);
	struct hostent *host_info = gethostbyname ( hostname );

#if DUNE_PATCH == 103
	if (host_info == NULL) {
		sprintf (out, "gethostbyname failed! Error code %d\n", WSAGetLastError());
		OutputDebugString (out);
	}
#endif
	LocalAddresses.Clear();

	unsigned long **addresses = (unsigned long**) (host_info->h_addr_list);

	for ( ;; ) {
		if ( !*addresses ) break;

		unsigned long address = **addresses++;
		//address = ntohl (address);

#if DUNE_PATCH == 103
		sprintf (out, "Found local address: %d.%d.%d.%d\n", address & 0xff, (address & 0xff00) >> 8, (address & 0xff0000) >> 16, (address & 0xff000000) >> 24);
		OutputDebugString (out);
#endif
		//char temp[128];
		//sprintf (temp, "RA95: Found local address: %d.%d.%d.%d\n", address & 0xff, (address & 0xff00) >> 8, (address & 0xff0000) >> 16, (address & 0xff000000) >> 24);
		//OutputDebugString (temp);

		unsigned char *a = new unsigned char [4];
		* ((unsigned long*) a) = address;
		LocalAddresses.Add ((unsigned char)(address & 0xff), (unsigned char)((address & 0xff00) >> 8), (unsigned char)((address & 0xff0000) >> 16), (unsigned char)((address & 0xff000000) >> 24));
	}

	ling.l_onoff = 0;
	ling.l_linger = 0;
	setsockopt (Socket, SOL_SOCKET, SO_LINGER, (LPSTR)&ling, sizeof(ling));

	WinsockInterfaceClass::Set_Socket_Options();
#if DUNE_PATCH == 103
	OutputDebugString ("UDP Socket init complete\n");
#endif

	return (true);
}

// 0x00408060
void UDPInterfaceClass::Broadcast (void *buffer, int buffer_len)
{
	IPAddressType *addr = BroadcastAddresses.mAddresses;
	while (addr != NULL) {

		WinsockBufferType packet;

		memcpy ( packet.Buffer, buffer, buffer_len );
		packet.BufferLen = buffer_len;

		packet.IsBroadcast = true;

		memset (&packet.Address, 0, sizeof (packet.Address));
		memcpy (&packet.Address, addr->mAddress, 4);

		OutBuffers.Push ( &packet );

		SendMessage ( MainWindow, Protocol_Event_Message(), 0, (LONG)FD_WRITE );

		WindowsMessageLoop();
		addr = addr->mNext;
	}
}

// 0x00408110
long UDPInterfaceClass::Message_Handler(HWND, UINT message, UINT, LONG lParam)
{
	struct 	sockaddr_in addr;
	int	 	rc;
	int		addr_len;
	WinsockBufferType packet;

	if ( message != WM_UDPASYNCEVENT ) return (1);

	switch ( WSAGETSELECTEVENT(lParam) ) {

		case FD_READ:

			rc = WSAGETSELECTERROR(lParam);
			if (rc != 0) {
				Clear_Socket_Error (Socket);
				return (0);;
			}

			addr_len = sizeof(addr);
			rc = recvfrom ( Socket, (char*)ReceiveBuffer, sizeof (ReceiveBuffer), 0, (LPSOCKADDR)&addr, &addr_len);
			if (rc == SOCKET_ERROR) {
				Clear_Socket_Error (Socket);
				return (0);;
			}

			if ( rc ) {

				if (!LocalAddresses.Present(addr.sin_addr.s_addr)) {

					packet.BufferLen = rc;
					memcpy ( packet.Buffer, ReceiveBuffer, rc );
					memset ( &packet.Address, 0, sizeof (packet.Address) );
					memcpy ( &packet.Address, &addr.sin_addr.s_addr, 4 );
					InBuffers.Push (&packet);
				}
			}
			return (0);

		case FD_WRITE:

			rc = WSAGETSELECTERROR(lParam);
			if (rc != 0) {
#if DUNE_PATCH == 103
				OutputDebugString ("Message Handler: WRITE ERROR\n");
#endif
				Clear_Socket_Error (Socket);
				return (0);;
			}

			if ( OutBuffers.Count() == 0 ) return (0);
			int packetnum = 0;

//			packet = OutBuffers [ packetnum ];
			OutBuffers.Pop(&packet);

			addr.sin_family = AF_INET;
			addr.sin_port = (unsigned short) htons ((unsigned short)1234);
			memcpy (&addr.sin_addr.s_addr, &packet.Address, 4);

			rc = sendto ( Socket, (const char*) packet.Buffer, packet.BufferLen, 0, (LPSOCKADDR)&addr, sizeof (addr) );

			if (rc == SOCKET_ERROR){
#if DUNE_PATCH == 103
				OutputDebugString ("Message Handler: WRITE sendto ERROR\n");
#endif
				//if (WSAGetLastError() != WSAEWOULDBLOCK) {
				//	Clear_Socket_Error (Socket);
					OutBuffers.Prepend(&packet);
					return (0);
				//}
			}

//			OutBuffers.Delete ( packetnum );
//			delete packet;
			return(0);
	}

	return (0);
}
