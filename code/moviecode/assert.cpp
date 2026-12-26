/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "assert.h"
#include "monochrm.h"

// 0x004F0600
unsigned gRuntimeAssertionCountLow = 0;
// 0x004F0604
unsigned gRuntimeAssertionCountHigh = 0;
// 0x004F0608
unsigned gFailedAssertionCount = 0;

// 0x00401A20
void Assert(unsigned condition, const char *file, unsigned line)
{
	unsigned previous = gRuntimeAssertionCountLow;
	++gRuntimeAssertionCountLow;
	if (gRuntimeAssertionCountLow < previous) {
		++gRuntimeAssertionCountHigh;
	}
	if (!condition) {
		// 0x004D9084
		Debug_Printf("Assertion error: %s, line %d\r\n", file, line);
		++gFailedAssertionCount;
	}
}

// 0x00401A70
void Print_Assert_Totals(void)
{
	// 0x004D90E0
	Debug_Printf("------------------------------------------------------------------------------\r\n");
	// 0x004D90A4
	Debug_Printf("Assertion failures: %d of %d:%d total runtime assertions.\r\n",
		gFailedAssertionCount, gRuntimeAssertionCountHigh, gRuntimeAssertionCountLow);
	// 0x004D90E0
	Debug_Printf("------------------------------------------------------------------------------\r\n");
}
