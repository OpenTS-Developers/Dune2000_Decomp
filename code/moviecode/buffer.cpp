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

#ifndef BUFFER_H
#include "buffer.h"
#endif

// ADDRESS_UNRESOLVED
BufferClass::BufferClass(VOID *buffer, LONG size)
{
	Size			= size;

	if (buffer) {
		Buffer			= (BYTE *)buffer;
		Allocated		= FALSE;
	} else {
		Buffer			= new BYTE[Size];
		Allocated		= TRUE;
	}
}

// ADDRESS_UNRESOLVED
BufferClass::BufferClass(LONG size)
{
	Size				= size;
	Buffer			= new BYTE[Size];
	Allocated		= TRUE;
}

// 0x00402300
BufferClass::BufferClass(VOID)
{
	Buffer		= NULL;
	Size			= 0;
	Allocated	= FALSE;
}

// 0x00402310
BufferClass::~BufferClass(VOID)
{
	if (Allocated) {
		delete[] Buffer;
	}
}
