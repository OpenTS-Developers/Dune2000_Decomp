/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_FILE_H
#define DUNE_FILE_H

#include "always.h"

#include <stdio.h>

#define kResourcePathBytes 150

extern ch gRES_PATH[kResourcePathBytes];
extern ch gMOVIES_RES_PATH[kResourcePathBytes];
extern ch gMUSIC_RES_PATH[kResourcePathBytes];
extern ch gMISSIONS_FOR_ONE_PLAYER_RES_PATH[kResourcePathBytes];
extern ch gMAPS_RES_PATH[kResourcePathBytes];
extern s4 gFilesOpen;
extern s4 gPeakFilesOpen;
extern s4 gTotalFilesOpened;
extern bf gFileAllowNonCD;

void FileFatal(const ch *filename, bf omitFailurePrefix);
bf IsGameCDAvailable(bf allowRetries);
bf FileExistsOnCD(const ch *pathname);
void FileSetResPath(const ch *filename);
FILE *FileOpen(const ch *filename, const ch *mode, const ch *pathPrefix);
void FileClose(FILE *file);
u4 FileRead(void *buffer, u4 size, u4 count, FILE *file);
u4 FileWrite(void *buffer, u4 size, u4 count, FILE *file);
s4 FileSeek(FILE *file, s4 offset, s4 origin);
ch *FileGetString(ch *line, s4 maxChars, FILE *file);
bf FileGetNextLine(FILE *file, ch *line, u4 size);

#endif
