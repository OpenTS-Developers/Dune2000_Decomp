/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "error.h"
#include "memory.h"
#include "mission.h"
#include "network.h"
#include "sound.h"
#include "winmain.h"
#include "main.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 0x00512D78
ch gWarningTitleBuffer[kWarningBufferBytes] = {0};
// 0x00513098
ch gWarningMessageBuffer[kWarningBufferBytes] = {0};
// 0x005133B8
ch gFileErrorBuffer[200] = {0};
// 0x00513480
u4 gDirectDrawFlags = 0;

// 0x00513484
bf gDebugWarningVisible = false;

// 0x0042B590
void DebugFatal(const ch *title, const ch *format, ...)
{
	ch ticks[100];
	ch message[400];
	va_list args;
	va_start(args, format);
	/// #BUG Long diagnostic text or the appended tick count can overflow the message buffer.
	vsprintf(message, format, args);
	va_end(args);
	sprintf(ticks, " [ gGameTicks = %d ]", gGameTicks);
	if (gDirectDrawFlags & PRIMARYSURFACEFLAGS_INITIALIZED) {
		PrimarySurfaceDeinit();
	}
	if (gSoundOn) {
		SoundDeinit();
	}
	MemoryDeinit();
	strcat(message, ticks);
	OutputDebugString(message);
	OutputDebugString("\n");
	MessageBox(NULL, message, title, MB_OK);
	if (gFullscreen) {
		exit(EXIT_FAILURE);
	} else {
		abort();
	}
}

// FORCED: stands in for a function the linker dropped
void FreeReceivedMessage(TModelReceivedMessage *message)
{
	HeapFree(GetProcessHeap(), 0, message);
}

// 0x0042B670
void DebugWarning(const ch *title, const ch *format, ...)
{
	ch ticks[100];
	ch message[400];
	va_list args;
	va_start(args, format);
	/// #BUG Long diagnostic text or the appended tick count can overflow the message buffer.
	vsprintf(message, format, args);
	va_end(args);
	sprintf(ticks, " [ gGameTicks = %d ]", gGameTicks);
	strcat(message, ticks);
	OutputDebugString(message);
	OutputDebugString("\n");
	if (gMissionVariables.showWarnings) {
		wsprintf(gWarningTitleBuffer, "WARNING!");
		wsprintf(gWarningMessageBuffer, "%s", message);
		gDebugWarningVisible = true;
	}
}

// 0x0042B730
void FileFatal(const ch *filename, bf omitFailurePrefix)
{
	if ((gDirectDrawFlags & PRIMARYSURFACEFLAGS_INITIALIZED) != 0)
		PrimarySurfaceDeinit();
	if (gSoundOn)
		SoundDeinit();
	MemoryDeinit();

	if (omitFailurePrefix)
		sprintf(gFileErrorBuffer, "%s", filename);
	else
		sprintf(gFileErrorBuffer, "%s%s", GetFailureMessage(eFailureMessageFilePrefix), filename);
	MessageBox(NULL, gFileErrorBuffer, GetFailureMessage(eFailureMessageFileTitle), MB_OK);
	if (gFullscreen)
		exit(EXIT_FAILURE);
	else
		abort();
}
