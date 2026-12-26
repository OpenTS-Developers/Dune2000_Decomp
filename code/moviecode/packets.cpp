/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "packets.h"

// 0x00403B50
CPackets::CPackets(void)
{
	mPackets = 0;
}

// 0x00403B60
CPackets::~CPackets(void)
{
	Clear();
}

// 0x00403B70
void CPackets::Push(WinsockBufferType *packet)
{
	WinsockBufferType *p = new WinsockBufferType;
	*p = *packet;
	p->Next = NULL;
	if (mPackets != NULL) {
		WinsockBufferType *cur = mPackets;
		while (cur->Next != NULL) {
			cur = cur->Next;
		}
		cur->Next = p;
	} else {
		mPackets = p;
	}
}

// 0x00403BD0
bool CPackets::Pop(WinsockBufferType *packet)
{
	if (mPackets == 0) {
		return false;
	}
	*packet = *mPackets;
	WinsockBufferType *p = mPackets;
	mPackets = mPackets->Next;
	delete p;
	return true;
}

// 0x00403C10
void CPackets::Clear(void)
{
	while (mPackets != 0) {
		WinsockBufferType *i = mPackets;
		mPackets = i->Next;
		delete i;
	}
}

// 0x00403C40
int CPackets::Count(void)
{
	WinsockBufferType *ptr = mPackets;
	int i = 0;
	while (ptr != 0) {
		ptr = ptr->Next;
		i++;
	}
	return i;
}

// 0x00403C60
void CPackets::Prepend(WinsockBufferType *packet)
{
	WinsockBufferType *p = new WinsockBufferType;
	*p = *packet;
	p->Next = mPackets;
	mPackets = p;
}