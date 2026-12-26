/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

typedef struct tIPAddressType {
	unsigned char mAddress[4];
	tIPAddressType	*mNext;
} IPAddressType;

class CIPAddresses
{
public:
	CIPAddresses(void);
	~CIPAddresses(void);

	void Add(const char *address);
	void Add(unsigned char b1, unsigned char b2, unsigned char b3, unsigned char b4);
	void Remove(const char *address);
	bool Exists(const char *address);
	bool Present(unsigned long address);
	void Clear(void);
	int Count(void);
	void Append(IPAddressType *address);

//private:
	IPAddressType *mAddresses;
};

#include <stddef.h>
#include "../layoutcheck.h"
LAYOUT_CHECK(IPAddressOriginalSize, sizeof(IPAddressType) == 0x08);
LAYOUT_CHECK(IPAddressOriginalOctets, offsetof(IPAddressType, mAddress) == 0x00 && sizeof(((IPAddressType *)0)->mAddress) == 4);
LAYOUT_CHECK(IPAddressOriginalLink, offsetof(IPAddressType, mNext) == 0x04);
LAYOUT_CHECK(CIPAddressesOriginalSize, sizeof(CIPAddresses) == 0x04);
