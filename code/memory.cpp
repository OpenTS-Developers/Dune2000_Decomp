/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "memory.h"
#include "error.h"
#include "winmain.h"

#include <string.h>

#define kMaxMallocs 25000

// 0x006B63B0
HANDLE gHeap = NULL;
// 0x006B63B4
u4 gMallocIndex = 0;
// 0x006B63B8
s4 gMallocCount = 0;
// 0x006B63BC
s4 gPeakMallocCount = 0;
// 0x006B63C0
u4 gTotalAllocated = 0;
// 0x006B63C4
u4 gPeakTotalAllocated = 0;

struct TMemoryRecord {
	ch name[50];
	bf used;
	s4 size;
	void *ptr;
};
LAYOUT_CHECK(MemoryRecordLayoutCheck, sizeof(TMemoryRecord) == 0x3C && offsetof(TMemoryRecord, name) == 0 &&
	sizeof(((TMemoryRecord *)0)->name) == 0x32 && offsetof(TMemoryRecord, used) == 0x32 && sizeof(((TMemoryRecord *)0)->used) == 1 &&
	offsetof(TMemoryRecord, size) == 0x34 && sizeof(((TMemoryRecord *)0)->size) == 4 &&
	offsetof(TMemoryRecord, ptr) == 0x38 && sizeof(((TMemoryRecord *)0)->ptr) == 4);

// 0x00548050
TMemoryRecord gMallocs[kMaxMallocs];

// 0x0044F490
void MemoryInit(void)
{
	gHeap = GetProcessHeap();

	if (gDebugMemory) {
		for (u4 i = 0; i < kMaxMallocs; i++) {
			gMallocs[i].used = false;
			gMallocs[i].size = 0;
			gMallocs[i].ptr = NULL;
		}
		gMallocIndex = 0;
	}
}

// 0x0044F4D0
void *MemoryAlloc(s4 size, const ch *name)
{
	ch msg[80];

	if (!gDebugMemory) {
		return HeapAlloc(gHeap, 0, size);
	}

	gMallocCount++;
	if (gMallocCount > gPeakMallocCount) {
		gPeakMallocCount = gMallocCount;
	}

	if (gMallocCount > kMaxMallocs) {
		DebugFatal("Memory.cpp", "Too many mallocs - increase kMaxMallocs");
	}

	while (gMallocs[gMallocIndex].used == true) {
		gMallocIndex = (gMallocIndex + 1) % kMaxMallocs;
	}

	void *ptr = HeapAlloc(gHeap, 0, size);
	if (ptr == NULL) {
		wsprintf(msg, "malloc( %d ) returned a NULL pointer", size);
		DebugFatal("Memory.cpp", msg);
	}

	if (name != NULL) {
		strncpy(gMallocs[gMallocIndex].name, name, sizeof(gMallocs[gMallocIndex].name) - 1);
	} else {
		strncpy(gMallocs[gMallocIndex].name, "NONE", sizeof(gMallocs[gMallocIndex].name) - 1);
	}

	gMallocs[gMallocIndex].used = true;
	gMallocs[gMallocIndex].size = size;
	gMallocs[gMallocIndex].ptr = ptr;
	gTotalAllocated += size;
	if (gTotalAllocated > gPeakTotalAllocated) {
		gPeakTotalAllocated = gTotalAllocated;
	}

	return ptr;
}

// 0x0044F630
void MemoryFree(void *ptr)
{
	if (!gDebugMemory) {
		HeapFree(gHeap, 0, ptr);
		return;
	}

	u4 i = 0;
	bf found = false;

	while (!found) {
		if (gMallocs[i].used == true && gMallocs[i].ptr == ptr) {
			found = true;
		} else {
			i++;
			if (i > kMaxMallocs) {
				/// #BUG If the pointer is absent, the scan can read slot 25000 and the error message can use the name at slot 25001.
				DebugFatal("Memory.cpp", "Can't find malloc to free [%s]", gMallocs[i].name);
			}
		}
	}

	if (i < kMaxMallocs) {
		gTotalAllocated -= gMallocs[i].size;
		gMallocs[i].used = false;
		gMallocCount--;
		HeapFree(gHeap, 0, ptr);
	}
}

// 0x0044F6F0
void MemoryDeinit(void)
{
	ch msg[100];

	if (gDebugMemory) {
		for (u4 i = 0; i < kMaxMallocs; i++) {
			if (gMallocs[i].used == true) {
				wsprintf(msg, "Freeing memory: %s (%d)\n", gMallocs[i].name, gMallocs[i].size);
				OutputDebugString(msg);
				HeapFree(gHeap, 0, gMallocs[i].ptr);
				gMallocCount--;
			}
		}
	}
}
