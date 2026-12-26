/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_LOADSAVE_H
#define DUNE_LOADSAVE_H

#include "always.h"

struct TSaveHeader {
	u4 headerSize;
	bf fullData;
	u4 formatTag;
	u1 sideCount;
	ch nameAndTail[0xD8 - 0x0D];
};
LAYOUT_CHECK(SaveHeaderSizeCheck, sizeof(TSaveHeader) == 0xD8);
LAYOUT_CHECK(SaveHeaderFlagOffsetCheck, offsetof(TSaveHeader, fullData) == 4);
LAYOUT_CHECK(SaveHeaderFormatOffsetCheck, offsetof(TSaveHeader, formatTag) == 8);
LAYOUT_CHECK(SaveHeaderSideOffsetCheck, offsetof(TSaveHeader, sideCount) == 12);
LAYOUT_CHECK(SaveHeaderNameOffsetCheck, offsetof(TSaveHeader, nameAndTail) == 13);

/// #BUG Loaded indices are not validated.
#define kSavePointerNullIndex 0x10000
#define kFullSaveDiskBytes 0x190000
#define kShortSaveDiskBytes 0x200

/// #BUG The name is copied with an unbounded strcpy; padding and unused name bytes are left uninitialized.
bf SaveGame(const ch *filename, bf fullData, const ch *name, s4 unused);
bf LoadGame(const ch *filename, bf fullData);
void IndexToPointers(void);
void PointersToIndex(void);
void GetIndexFromPointer(void **link);
void GetPointerFromIndex(void **link, u1 side);

#endif
