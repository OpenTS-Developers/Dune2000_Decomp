/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ipaddr.h"

#include <cstdio>
#include <cstring>

// 0x00403B50
CIPAddresses::CIPAddresses(void)
{
	mAddresses = 0;
}

// 0x00402E80
CIPAddresses::~CIPAddresses(void)
{
	Clear();
}

// 0x00402E90
void CIPAddresses::Add(const char *address)
{
	int i[4];
	unsigned char b[4];

	sscanf(address, "%d.%d.%d.%d", &i[0], &i[1], &i[2], &i[3]);
	b[0] = i[0];
	b[1] = i[1];
	b[2] = i[2];
	b[3] = i[3];
	IPAddressType *p = new IPAddressType;
	p->mAddress[0] = b[0];
	p->mAddress[1] = b[1];
	p->mAddress[2] = b[2];
	p->mAddress[3] = b[3];
	p->mNext = mAddresses;
	mAddresses = p;
}

// 0x00402F10
void CIPAddresses::Add(unsigned char b1, unsigned char b2, unsigned char b3, unsigned char b4)
{
	IPAddressType *p = new IPAddressType;
	p->mAddress[0] = b1;
	p->mAddress[1] = b2;
	p->mAddress[2] = b3;
	p->mAddress[3] = b4;
	p->mNext = mAddresses;
	mAddresses = p;
}

// 0x00402F50
void CIPAddresses::Remove(const char *address)
{
	int i0;
	int i1;
	int i2;
	int i3;

	sscanf(address, "%d.%d.%d.%d", &i0, &i1, &i2, &i3);
	unsigned char b[4];
	b[0] = i0;
	b[1] = i1;
	b[2] = i2;
	b[3] = i3;

	IPAddressType *n;
	IPAddressType *p = mAddresses;
	IPAddressType *f = 0;
	while(p != 0) {
		if (p->mAddress[0] == b[0] && p->mAddress[1] == b[1] && p->mAddress[2] == b[2] && p->mAddress[3] == b[3]) {
			n = p;
			if (f == 0) {
				mAddresses = n->mNext;
			} else {
				f->mNext = n->mNext;
			}
			delete p;
			break;
		}
		f = p;
		p = p->mNext;
	}

}

// 0x00402FF0
bool CIPAddresses::Exists(const char *address)
{
	int i0;
	int i1;
	int i2;
	int i3;

	sscanf(address, "%d.%d.%d.%d", &i0, &i1, &i2, &i3);
	unsigned char b[4];
	b[0] = i0;
	b[1] = i1;
	b[2] = i2;
	b[3] = i3;

	IPAddressType *p = mAddresses;
	IPAddressType *f = 0;
	while(p != 0) {
		if (p->mAddress[0] == b[0] && p->mAddress[1] == b[1] && p->mAddress[2] == b[2] && p->mAddress[3] == b[3]) {
			return true;
		}
		p = p->mNext;
	}
	return false;
}

// 0x00403070
bool CIPAddresses::Present(unsigned long address)
{
	IPAddressType *p = mAddresses;

	while(p != 0) {
		if (memcmp(&address, p->mAddress, sizeof(address)) == 0) {
			return true;
		}
		p = p->mNext;
	}

	return false;
}

// 0x004030B0
void CIPAddresses::Clear(void)
{
	while (mAddresses != 0) {
		IPAddressType *i = mAddresses;
		mAddresses = i->mNext;
		delete i;
	}
}
