/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

typedef struct tWinsockBufferType {
	unsigned int		Address;
	int					BufferLen;
	bool					IsBroadcast;
	unsigned char		Buffer[1024];
	tWinsockBufferType	*Next;
} WinsockBufferType;

class CPackets
{
public:
	CPackets(void);
	~CPackets(void);

	void Push(WinsockBufferType *packet);
	bool Pop(WinsockBufferType *packet);
	void Clear(void);
	int Count(void);
	void Prepend(WinsockBufferType *packet);

private:
	WinsockBufferType *mPackets;
};

#include <stddef.h>
#include "../layoutcheck.h"
LAYOUT_CHECK(WinsockBufferOriginalSize, sizeof(WinsockBufferType) == 0x410);
LAYOUT_CHECK(WinsockBufferOriginalAddress, offsetof(WinsockBufferType, Address) == 0x00);
LAYOUT_CHECK(WinsockBufferOriginalLength, offsetof(WinsockBufferType, BufferLen) == 0x04);
LAYOUT_CHECK(WinsockBufferOriginalBroadcast, offsetof(WinsockBufferType, IsBroadcast) == 0x08 && sizeof(((WinsockBufferType *)0)->IsBroadcast) == 1);
LAYOUT_CHECK(WinsockBufferOriginalPayload, offsetof(WinsockBufferType, Buffer) == 0x09 && sizeof(((WinsockBufferType *)0)->Buffer) == 0x400);
LAYOUT_CHECK(WinsockBufferOriginalLink, offsetof(WinsockBufferType, Next) == 0x40C);
LAYOUT_CHECK(CPacketsOriginalSize, sizeof(CPackets) == 0x04);
