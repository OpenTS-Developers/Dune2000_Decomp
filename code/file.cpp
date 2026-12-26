/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "file.h"
#include "error.h"
#include "memory.h"
#include "sound.h"
#include "uimanager.h"
#include "winmain.h"
#include "uiobject.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 0x00513488
ch gRES_PATH[kResourcePathBytes] = {0};
// 0x00513520
ch gMOVIES_RES_PATH[kResourcePathBytes] = {0};
// 0x005135B8
ch gMUSIC_RES_PATH[kResourcePathBytes] = {0};
// 0x00513650
ch gMISSIONS_FOR_ONE_PLAYER_RES_PATH[kResourcePathBytes] = {0};
// 0x005136E8
ch gMAPS_RES_PATH[kResourcePathBytes] = {0};

// 0x00513780
s4 gFilesOpen = 0;
// 0x00513784
s4 gPeakFilesOpen = 0;
// 0x00513788
s4 gTotalFilesOpened = 0;
// 0x0051378C
bf gFileAllowNonCD = false;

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

// 0x0042B7D0
bf IsGameCDAvailable(bf allowRetries)
{
	if (gSpawnCheckEnabled && gSpawnedGame)
		return false;
	return CheckCD(allowRetries);
}

// 0x0042B800
bf FileExistsOnCD(const ch *pathname)
{
	ch drive[200];
	WIN32_FIND_DATA findData;
	bf isCD = false;
	strcpy(drive, pathname);
	if (strchr(drive, ':') == drive + 1) {
		drive[2] = '\0';
		if (GetDriveType(drive) == DRIVE_CDROM)
			isCD = true;
	} else if (GetDriveType(NULL) == DRIVE_CDROM)
		isCD = true;

	gCDState = false;
	if (!isCD && !gFileAllowNonCD)
		return false;

	bf exists = true;
	HANDLE find = FindFirstFile(pathname, &findData);
	if (find == INVALID_HANDLE_VALUE)
		exists = false;
	if (exists)
		FindClose(find);
	gCDState = exists;
	return exists;
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void StripNewline(ch *line)
{
	ch *newline = strchr(line, '\n');
	if (newline != NULL)
        *newline = '\0';
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void ReadResPath(FILE *file, ch *path, u4 size, const ch *message)
{
	if (!FileGetNextLine(file, path, size))
		DebugFatal("GAME_SET_RES_PATH", message);
	StripNewline(path);
}

// 0x0042B8D0
void FileSetResPath(const ch *filename)
{
	FILE *file = FileOpen(filename, "rt", NULL);
	if (file != NULL) {
		ReadResPath(file, gRES_PATH, sizeof(gRES_PATH), "Cannot read res path for gRES_PATH");
		if (!FileGetNextLine(file, gMOVIES_RES_PATH, sizeof(gMOVIES_RES_PATH)))
			strcpy(gMOVIES_RES_PATH, gRES_PATH);
		StripNewline(gMOVIES_RES_PATH);
		ReadResPath(file, gMUSIC_RES_PATH, sizeof(gMUSIC_RES_PATH), "Cannot read res path for gMUSIC_RES_PATH");
		ReadResPath(file, gMISSIONS_FOR_ONE_PLAYER_RES_PATH, sizeof(gMISSIONS_FOR_ONE_PLAYER_RES_PATH), "Cannot read res path for gMISSIONS_FOR_ONE_PLAYER_RES_PATH");
		ReadResPath(file, gMAPS_RES_PATH, sizeof(gMAPS_RES_PATH), "Cannot read res path for gMAPS_RES_PATH");
		FileClose(file);
	}
}

// 0x0042BA50
FILE *FileOpen(const ch *filename, const ch *mode, const ch *pathPrefix)
{
	ch pathname[kResourcePathBytes];
	/// #BUG Either prefix can overflow pathname when the filename brings the total to 150 bytes or more.
	if (pathPrefix == NULL)
		sprintf(pathname, "%s%s", gRES_PATH, filename);
	else
		sprintf(pathname, "%s%s", pathPrefix, filename);

	if (pathPrefix != NULL && strncmp(pathPrefix, gMOVIES_RES_PATH, strlen(gMOVIES_RES_PATH)) == 0 && !FileExistsOnCD(filename) && !CheckForCD(NULL, true))
		return NULL;

	FILE *file = fopen(pathname, mode);
	if (file != NULL) {
		gFilesOpen++;
		gTotalFilesOpened++;
	}
	if (gFilesOpen > gPeakFilesOpen)
		gPeakFilesOpen = gFilesOpen;
	return file;
}

// 0x0042BB40
void FileClose(FILE *file)
{
	if (fclose(file) == 0)
		gFilesOpen--;
}

// 0x0042BB60
u4 FileRead(void *buffer, u4 size, u4 count, FILE *file)
{
	return fread(buffer, size, count, file);
}

// 0x0042BB80
u4 FileWrite(void *buffer, u4 size, u4 count, FILE *file)
{
	return fwrite(buffer, size, count, file);
}

// 0x0042BBA0
s4 FileSeek(FILE *file, s4 offset, s4 origin)
{
	return fseek(file, offset, origin);
}

// 0x0042BBC0
ch *FileGetString(ch *line, s4 maxChars, FILE *file)
{
	return fgets(line, maxChars, file);
}

// 0x0042BBE0
bf FileGetNextLine(FILE *file, ch *line, u4 size)
{
	bf ok = true;
	for (;;) {
		if (FileGetString(line, size, file) == NULL) {
			ok = false;
			break;
		}
		u4 length = strlen(line);
		/// #BUG A line that fills the buffer stops loading even when its last character is the newline.
		if (length == size - 1)
			DebugFatal("GetNextLine", "Very long line");
		if ((line[0] != '/' || line[1] != '/') && line[0] != '\n')
			break;
	}
	return ok;
}
