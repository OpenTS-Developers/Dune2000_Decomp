/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "loadsave.h"
#include "ai.h"
#include "display.h"
#include "error.h"
#include "file.h"
#include "globe.h"
#include "main.h"
#include "map.h"
#include "mission.h"
#include "moviecode/ddstuff.h"
#include "particle.h"
#include "setup.h"
#include "side.h"
#include "sound.h"
#include "uimanager.h"
#include "winmain.h"
#include "world.h"
#include "image.h"
#include "network.h"
#include "uiobject.h"
#include "unit.h"

#include <string.h>

#define kSaveFormatTag 0x28F

LAYOUT_CHECK(LoadSaveMissionTransferCheck, sizeof(TMissionSettings) == 0x50 && sizeof(TMissionCondition) * 48 == 0x540 &&
	sizeof(TMissionEvent) * 64 == 0x1200 && sizeof(CEnemyAI) * 8 == 0xEDC0);
LAYOUT_CHECK(LoadSavePoolCodecGeometryCheck, sizeof(TSide) == 0x26990 && sizeof(TObject) == 0x94 &&
	offsetof(TSide, objectArray) == 0x30 && sizeof(((TSide *)0)->objectArray) == 1000 * 0x94 &&
	offsetof(TObject, prev) == 0x80 && offsetof(TObject, next) == 0x7C && offsetof(TObject, index) == 0x8C &&
	sizeof(((TObject *)0)->index) == 2 && sizeof(void *) == 4);
LAYOUT_CHECK(LoadSaveResetByteGeometryCheck, offsetof(TSide, fBuildingBuildJob.specialOrderPending) == 0x2652D &&
	sizeof(((TSide *)0)->fBuildingBuildJob.specialOrderPending) == 1 && offsetof(TSide, fUnitBuildJobs) == 0x26530 &&
	offsetof(TSideBuildJob, specialOrderPending) == 0x11 && sizeof(((TSideBuildJob *)0)->specialOrderPending) == 1 &&
	sizeof(TSideBuildJob) == 0x14);

// 0x004414D0
bf SaveGame(const ch *filename, bf fullData, const ch *name, s4 unused)
{
	TSaveHeader header;
	ch loadingText[80];
	header.sideCount = gSidesToProcess;
	header.headerSize = sizeof(header);
	header.fullData = fullData;
	header.formatTag = kSaveFormatTag;
	strcpy(header.nameAndTail, name);

	FILE *file = FileOpen(filename, "wb", "");
	if (file != NULL) {
		/// #BUG After a successful open the game reports success even if a short write leaves an incomplete save.
		FileWrite(&header, sizeof(header), 1, file);
		FileWrite(&gMissionNumber, sizeof(gMissionNumber), 1, file);
		FileWrite(&gSideId, sizeof(gSideId), 1, file);
		FileWrite(&gGameType, sizeof(gGameType), 1, file);
		FileWrite(&gDifficultyLevel, sizeof(gDifficultyLevel), 1, file);
		FileWrite(gMissionCurrentMusicName, 1, sizeof(gMissionCurrentMusicName), file);
		FileWrite(&gScrollSize, sizeof(gScrollSize), 1, file);
		FileWrite(&gLimitedModelPct, sizeof(gLimitedModelPct), 1, file);
		FileWrite(&gSFXVolume, sizeof(gSFXVolume), 1, file);
		FileWrite(&gCDVolume, sizeof(gCDVolume), 1, file);
		if (fullData) {
			PointersToIndex();
			FileWrite(gSideArray, 1, gSidesToProcess * sizeof(TSide), file);
			IndexToPointers();
			FileWrite(&gGameMap, sizeof(gGameMap), 1, file);
			FileWrite(&gGameTicks, sizeof(gGameTicks), 1, file);
			FileWrite(&gTacticalData, sizeof(gTacticalData), 1, file);
			for (s4 i = 0; i < eSidebarButtonCount; i++) {
				FileWrite(&gSidebarButtons[i].state, sizeof(gSidebarButtons[i].state), 1, file);
			}
			FileWrite(&gViewportX, sizeof(gViewportX), 1, file);
			FileWrite(&gViewportY, sizeof(gViewportY), 1, file);
			FileWrite(&gMissionSettings, sizeof(gMissionSettings), 1, file);
			FileWrite(gMissionConditions, sizeof(gMissionConditions), 1, file);
			FileWrite(gMissionConditionEvents, sizeof(gMissionConditionEvents), 1, file);
			FileWrite(&gMissionConditionCount, sizeof(gMissionConditionCount), 1, file);
			FileWrite(&gMissionConditionEventCount, sizeof(gMissionConditionEventCount), 1, file);
			FileWrite(gDiplomacy, sizeof(gDiplomacy), 1, file);
			FileWrite(&gGameTicks, sizeof(gGameTicks), 1, file);
			FileWrite(gCrates, sizeof(gCrates), 1, file);
			FileWrite(gAIArray, sizeof(gAIArray), 1, file);
			FileWrite(&gSideId, sizeof(gSideId), 1, file);
			FileWrite(gSideHouseIDs, sizeof(gSideHouseIDs), 1, file);
			FileWrite(gMissionBloxFileName, sizeof(gMissionBloxFileName), 1, file);
			FileWrite(gMissionAttribFileName, sizeof(gMissionAttribFileName), 1, file);
			FileWrite(gMissionMap, sizeof(gMissionMap), 1, file);
			FileWrite(gSideColourIDs, sizeof(gSideColourIDs), 1, file);
			FileWrite(&gMaxNumberOfCrates, sizeof(gMaxNumberOfCrates), 1, file);
			FileWrite(&gMissionTimerTicks, sizeof(gMissionTimerTicks), 1, file);
			FileWrite(gMissionBriefingName, sizeof(gMissionBriefingName), 1, file);
			FileWrite(&gMessageData, sizeof(gMessageData), 1, file);
			FileWrite(&gNetWorms, sizeof(gNetWorms), 1, file);
			/// #BUG Loading text can overflow the 80-byte buffer. Short strings leave uninitialised bytes in the save.
			wsprintf(loadingText, "%s", GetTextString(GetTextID("Loading"), true));
			FileWrite(loadingText, sizeof(loadingText), 1, file);
		}
		FileClose(file);
		return true;
	}
	return false;
}

// 0x004418B0
bf LoadGame(const ch *filename, bf fullData)
{
	TSaveHeader header;
	ch loadBuffer[100];
	ch loadingText[80];
	ch previousBloxName[80];
	wsprintf(previousBloxName, "%s", gMissionBloxFileName);
	header.fullData = fullData;
	header.sideCount = gSidesToProcess;
	header.headerSize = sizeof(header);
	header.formatTag = kSaveFormatTag;
	strcpy(header.nameAndTail, "\0");
	bf badHeader = false;

	FILE *file = FileOpen(filename, "rb", "");
	if (file != NULL) {
		/// #BUG A bad header still loads all prefix state; read counts are ignored, so short input keeps old bytes.
		FileRead(&header, sizeof(header), 1, file);
		if (header.headerSize != sizeof(header)) {
			badHeader = true;
		}
		if (header.formatTag != kSaveFormatTag) {
			badHeader = true;
		}
		FileRead(&gMissionNumber, sizeof(gMissionNumber), 1, file);
		FileRead(&gSideId, sizeof(gSideId), 1, file);
		FileRead(&gGameType, sizeof(gGameType), 1, file);
		FileRead(&gDifficultyLevel, sizeof(gDifficultyLevel), 1, file);
		FileRead(gMissionCurrentMusicName, 1, sizeof(gMissionCurrentMusicName), file);
		FileRead(&gScrollSize, sizeof(gScrollSize), 1, file);
		FileRead(&gLimitedModelPct, sizeof(gLimitedModelPct), 1, file);
		FileRead(&gSFXVolume, sizeof(gSFXVolume), 1, file);
		FileRead(&gCDVolume, sizeof(gCDVolume), 1, file);
		/// #DECOMP The caller decides whether to load the full game, regardless of the flag in the save.
		if (fullData && !badHeader) {
			gSidesToProcess = header.sideCount;
			/// #BUG A save with more than eight sides can write past gSideArray.
			FileRead(gSideArray, 1, header.sideCount * sizeof(TSide), file);
			IndexToPointers();
			FileRead(&gGameMap, sizeof(gGameMap), 1, file);
			FileRead(&gGameTicks, sizeof(gGameTicks), 1, file);
			FileRead(&gTacticalData, sizeof(gTacticalData), 1, file);
			gTacticalData.previousSidebarMode = 0;
			gTacticalData.radarFade = 1;
			for (s4 i = 0; i < eSidebarButtonCount; i++) {
				FileRead(&gSidebarButtons[i].state, sizeof(gSidebarButtons[i].state), 1, file);
			}
			FileRead(&gViewportX, sizeof(gViewportX), 1, file);
			FileRead(&gViewportY, sizeof(gViewportY), 1, file);
			FileRead(&gMissionSettings, sizeof(gMissionSettings), 1, file);
			FileRead(gMissionConditions, sizeof(gMissionConditions), 1, file);
			FileRead(gMissionConditionEvents, sizeof(gMissionConditionEvents), 1, file);
			FileRead(&gMissionConditionCount, sizeof(gMissionConditionCount), 1, file);
			FileRead(&gMissionConditionEventCount, sizeof(gMissionConditionEventCount), 1, file);
			FileRead(gDiplomacy, sizeof(gDiplomacy), 1, file);
			FileRead(&gGameTicks, sizeof(gGameTicks), 1, file);
			FileRead(gCrates, sizeof(gCrates), 1, file);
			FileRead(gAIArray, sizeof(gAIArray), 1, file);
			FileRead(&gSideId, sizeof(gSideId), 1, file);
			FileRead(gSideHouseIDs, sizeof(gSideHouseIDs), 1, file);
			FileRead(gMissionBloxFileName, sizeof(gMissionBloxFileName), 1, file);
			FileRead(gMissionAttribFileName, sizeof(gMissionAttribFileName), 1, file);
			FileRead(gMissionMap, sizeof(gMissionMap), 1, file);
			FileRead(gSideColourIDs, sizeof(gSideColourIDs), 1, file);
			FileRead(&gMaxNumberOfCrates, sizeof(gMaxNumberOfCrates), 1, file);
			FileRead(&gMissionTimerTicks, sizeof(gMissionTimerTicks), 1, file);
			FileRead(gMissionBriefingName, sizeof(gMissionBriefingName), 1, file);
			FileRead(&gMessageData, sizeof(gMessageData), 1, file);
			FileRead(&gNetWorms, sizeof(gNetWorms), 1, file);
			wsprintf(loadingText, "%s", GetTextString(GetTextID("Loading"), true));
			FileRead(loadBuffer, sizeof(loadingText), 1, file);
			if (strcmp(loadBuffer, loadingText) != 0) {
				DebugFatal("LoadSave.cpp", "Game data invalid");
			}
		}
		FileClose(file);
		if (gSoundOn) {
			InitQueuedAudio();
			if (gMissionCurrentMusicName[0] == '\0') {
				CloseAudioStream();
			} else {
				sprintf(loadBuffer, "%s.aud", gMissionCurrentMusicName);
				OpenAudioStream(loadBuffer);
			}
		}
		if (!fullData) {
			return true;
		}
		LoadMapData(gMissionMap, false);
		if (gGameState == GameStateMainLoop) {
			for (s4 row = 0; row < (s4)ARRAY_SIZE(gCellRows); row++) {
				gCellRows[row] = row * gGameMap.width;
			}
			SetupRadarMap();
			SetupRadarColors();
			GenerateRadarMap();
			InitParticles();
			for (u1 side = 0; side < kMaxSides; side++) {
				TSide *player = GetSide(side);
				player->drawnPowerPercent = kDrawnPowerPercentUnset;
				player->fBuildingBuildJob.specialOrderPending = false;
				for (s4 i = 0; i < MAX_BUILDABLE_UNITS; i++) {
					player->fUnitBuildJobs[i].specialOrderPending = false;
				}
			}
			s4 y;
			s4 x;
			if (gBitsPerPixel == eImageBitDepthIndexed8) {
				u1 *source = gRadarUnshroudedMap->buffer;
				u1 *dest = gRadarRevealedMap->buffer;
				for (y = 0; y < gGameMap.height; y++) {
					for (x = 0; x < gGameMap.width; x++) {
						if (gGameMap.map[gCellRows[y] + x].shroudIndex == 0) {
							dest[gCellRows[y] + x] = source[gCellRows[y] + x];
						}
					}
				}
			} else {
				u2 *source = (u2 *)gRadarUnshroudedMap->buffer;
				u2 *dest = (u2 *)gRadarRevealedMap->buffer;
				for (y = 0; y < gGameMap.height; y++) {
					for (x = 0; x < gGameMap.width; x++) {
						if (gGameMap.map[gCellRows[y] + x].shroudIndex == 0) {
							dest[gCellRows[y] + x] = source[gCellRows[y] + x];
						}
					}
				}
			}
		}
		gWin = false;
		gLose = false;
		InitializeMissionSideState();
		ResetNetworkingVars();
		InitOrder();
		if (!badHeader) {
			return true;
		}
		return false;
	}
	return false;
}

/// #TODO Which object list used the saved head and tail at side offsets 0x28 and 0x2C?
// 0x00441F30
void IndexToPointers(void)
{
	for (u1 side = 0; side < gSidesToProcess; side++) {
		GetPointerFromIndex((void **)&gSideArray[side].freeObjectHead, side);
		GetPointerFromIndex((void **)&gSideArray[side].freeObjectTail, side);
		GetPointerFromIndex((void **)&gSideArray[side].unitHead, side);
		GetPointerFromIndex((void **)&gSideArray[side].unitTail, side);
		GetPointerFromIndex((void **)&gSideArray[side].buildingHead, side);
		GetPointerFromIndex((void **)&gSideArray[side].buildingTail, side);
		GetPointerFromIndex((void **)&gSideArray[side].bulletHead, side);
		GetPointerFromIndex((void **)&gSideArray[side].bulletTail, side);
		GetPointerFromIndex((void **)&gSideArray[side].explosionHead, side);
		GetPointerFromIndex((void **)&gSideArray[side].explosionTail, side);
		GetPointerFromIndex((void **)&gSideArray[side].auxiliaryObjectHead, side);
		GetPointerFromIndex((void **)&gSideArray[side].auxiliaryObjectTail, side);
		for (s4 i = 0; i < kMaxUnitsPerSide; i++) {
			GetPointerFromIndex((void **)&gSideArray[side].objectArray[i].prev, side);
			GetPointerFromIndex((void **)&gSideArray[side].objectArray[i].next, side);
		}
		TObject *object;
		for (object = gSideArray[side].freeObjectHead; object != NULL; object = object->next) {
			object->headLink = &gSideArray[side].freeObjectHead;
			object->tailLink = &gSideArray[side].freeObjectTail;
		}
		for (object = gSideArray[side].unitHead; object != NULL; object = object->next) {
			object->headLink = &gSideArray[side].unitHead;
			object->tailLink = &gSideArray[side].unitTail;
		}
		for (object = gSideArray[side].buildingHead; object != NULL; object = object->next) {
			object->headLink = &gSideArray[side].buildingHead;
			object->tailLink = &gSideArray[side].buildingTail;
		}
		for (object = gSideArray[side].bulletHead; object != NULL; object = object->next) {
			object->headLink = &gSideArray[side].bulletHead;
			object->tailLink = &gSideArray[side].bulletTail;
		}
		for (object = gSideArray[side].explosionHead; object != NULL; object = object->next) {
			object->headLink = &gSideArray[side].explosionHead;
			object->tailLink = &gSideArray[side].explosionTail;
		}
		for (object = gSideArray[side].auxiliaryObjectHead; object != NULL; object = object->next) {
			object->headLink = &gSideArray[side].auxiliaryObjectHead;
			object->tailLink = &gSideArray[side].auxiliaryObjectTail;
		}
	}
}

// 0x00442170
void PointersToIndex(void)
{
	for (u1 side = 0; side < gSidesToProcess; side++) {
		GetIndexFromPointer((void **)&gSideArray[side].freeObjectHead);
		GetIndexFromPointer((void **)&gSideArray[side].freeObjectTail);
		GetIndexFromPointer((void **)&gSideArray[side].unitHead);
		GetIndexFromPointer((void **)&gSideArray[side].unitTail);
		GetIndexFromPointer((void **)&gSideArray[side].buildingHead);
		GetIndexFromPointer((void **)&gSideArray[side].buildingTail);
		GetIndexFromPointer((void **)&gSideArray[side].bulletHead);
		GetIndexFromPointer((void **)&gSideArray[side].bulletTail);
		GetIndexFromPointer((void **)&gSideArray[side].explosionHead);
		GetIndexFromPointer((void **)&gSideArray[side].explosionTail);
		GetIndexFromPointer((void **)&gSideArray[side].auxiliaryObjectHead);
		GetIndexFromPointer((void **)&gSideArray[side].auxiliaryObjectTail);
		for (s4 i = 0; i < kMaxUnitsPerSide; i++) {
			GetIndexFromPointer((void **)&gSideArray[side].objectArray[i].prev);
			GetIndexFromPointer((void **)&gSideArray[side].objectArray[i].next);
		}
	}
}

// 0x004422A0
void GetIndexFromPointer(void **link)
{
	if (*link == NULL) {
		*link = (void *)kSavePointerNullIndex;
	} else {
		*link = (void *)((TObject *)*link)->index;
	}
}

// 0x004422C0
void GetPointerFromIndex(void **link, u1 side)
{
	if ((u4)*link == kSavePointerNullIndex) {
		*link = NULL;
	} else {
		*link = &gSideArray[side].objectArray[(u4)*link];
	}
}
