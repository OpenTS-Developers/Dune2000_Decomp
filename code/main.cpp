/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#line 11 "C:\\MsDev\\Projects\\July2000\\code\\main.cpp"
#include <malloc.h>
#include <math.h>
#include <memory.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "file.h"
#include "winmain.h"
#include "ai.h"
#include "coordinates.h"
#include "image.h"
#include "display.h"
#include "unit.h"
#include "error.h"
#include "globe.h"
#include "graphlib.h"
#include "interface.h"
#include "main.h"
#include "networkcode/wchat.h"
#include "side.h"
#include "loadsave.h"
#include "network.h"
#include "wignet.h"
#include "map.h"
#include "model.h"
#include "mission.h"
#include "moviecode/ddstuff.h"
#include "particle.h"
#include "setup.h"
#include "uiobject.h"
#include "sound.h"
#include "uimanager.h"
#include "world.h"
#include "lib/dplay.h"
#include "memory.h"

enum eTooltipSidebarMode {
	eTooltipSidebarNormal = 1,
	eTooltipSidebarUnitOffers = 2,
	eTooltipSidebarUpgrades = 3
};

#define kConnectionPlayerSlots 8

enum eMainConnectionPacketType {
	eMainConnectionPacketPlayer = 1,
	eMainConnectionPacketCISML = 2,
	eMainConnectionPacketPlayerCount = 2,
	eMainConnectionPacketSideInfo = 3,
	eMainConnectionPacketGameOptions = 4,
	eMainConnectionPacketStart = 5,
	eMainConnectionPacketSideAssignment = 6
};

#define kSyncOrdersPerSecond 8
#define kRadiansPerTurn 6.283185308
#define kSidebarButtonDrawnStateUnset 3

// 0x004DFAF4
bf gGameCDCheck = true;
// 0x004DFAF8
bf gBriefingLanguageReady = true;
// 0x004DFAFC
u1 gNextConnectedSide = 1;
// 0x004DFB00 Never referenced.
s4 gMainUnknown004DFB00 = 1;
// 0x004DFB04
bf gShroudEnabled = true;
// 0x004DFB08
s4 gGameState = GameStateBriefing;
// 0x004DFB0C
u4 gMainPulseTimestampDelay = 10;
// 0x004DFB10 Never referenced.
s4 gMainUnknown004DFB10 = 1;
LAYOUT_CHECK(MainBackingWidthsCheck, sizeof(gGameTicks) == 4 && sizeof(gGameType) == 4 && sizeof(gIsNetworkGame) == 1);

LAYOUT_CHECK(MainTooltipRawViewsCheck, offsetof(TUnitTemplateAttributes, logicalGroup) == 0x01 &&
	offsetof(TBuildingTemplateAttributes, shroudRadius) == 0x0E && offsetof(TBuildingTemplateAttributes, techLevels) == 0x10 &&
	offsetof(TSide, pendingUnitCounts) == 0x24268 && offsetof(TSide, starportPrices) == 0x24448 && sizeof(((TSide *)0)->starportPrices) == 60 * 4 &&
	offsetof(TSide, starportTypes) == 0x262A8 && offsetof(TSide, baseAreaMinY) == 0x262E8 &&
	offsetof(TDisplayTacticalData, sidebarMode) == 0 && offsetof(TDisplayTacticalData, buildingScroll) == 0x10 &&
	offsetof(TDisplayTacticalData, unitScroll) == 0x14);

LAYOUT_CHECK(MainCursorOverrideOffsetCheck, offsetof(CUIManager, fReplacementMode) == 0x110 &&
	sizeof(((CUIManager *)0)->fReplacementMode) == 4);

LAYOUT_CHECK(MainBuildConsumersLayoutCheck, offsetof(TSide, fBuildingBuildJob.itemType) == 0x2651C &&
	offsetof(TSide, fUnitBuildJobs) == 0x26530 && sizeof(((TSide *)0)->fUnitBuildJobs) == 10 * sizeof(TSideBuildJob) &&
	offsetof(TSide, fUpgradeBuildJob) == 0x265F8 && sizeof(TSideBuildJob) == 0x14 &&
	offsetof(TSide, fPreviousBuildingIconCount) == 0x260B8 && offsetof(TSide, fPreviousUnitIconCount) == 0x261B0 &&
	offsetof(TDisplayTacticalData, lowMoneyWarningLatched) == 0x50 && offsetof(TUnitTemplateAttributes, productionRate) == 0x20 &&
	sizeof(TBuildingTemplateAttributes) == 0x10C && offsetof(TUnit, aiGroup) == 0x28 && sizeof(((TUnit *)0)->aiGroup) == 1);

LAYOUT_CHECK(MainEconomyOwnerLayoutCheck, offsetof(TBuildingTemplateAttributes, costs) == 0x1C &&
	sizeof(((TBuildingTemplateAttributes *)0)->costs) == 0x10 && offsetof(TBuildingTemplateAttributes, productionRates) == 0x2C &&
	sizeof(((TBuildingTemplateAttributes *)0)->productionRates) == 0x10 && offsetof(TBuildingTemplateAttributes, techLevels) == 0x10 &&
	sizeof(((TBuildingTemplateAttributes *)0)->techLevels) == 4 && sizeof(((TUnitTemplateAttributes *)0)->productionRate) == 4 &&
	offsetof(TBuildingTemplateAttributes, entryOrBarrelOffsetX) == 0x60 && offsetof(TBuildingTemplateAttributes, exitOffsetY) == 0x63);

#if DUNE_PATCH > 102
// 0x00442310
s4 CompareGuid(const void *left, const void *right)
{
	const u1 *leftBytes = (const u1 *)left;
	const u1 *rightBytes = (const u1 *)right;

	for (u4 i = 0; i < sizeof(GUID); i++) {
		u1 leftValue = *leftBytes;
		u1 rightValue = *rightBytes;
		if (leftValue < rightValue) {
			return -1;
		}
		if (leftValue > rightValue) {
			return 1;
		}
		leftBytes++;
		rightBytes++;
	}
	return 0;
}

// 0x00442350
BOOL CALLBACK EnumMatchingDirectPlaySessions(LPCDPSESSIONDESC2 lpThisSD, LPDWORD lpdwTimeOut, DWORD dwFlags, LPVOID lpContext)
{
	if (lpThisSD == NULL) {
		return FALSE;
	}
	if (strcmp(lpThisSD->lpszSessionNameA, (const ch *)lpContext) == 0) {
		const GUID *instance = &lpThisSD->guidInstance;
		gDirectPlayEnumCount++;
		if (CompareGuid(gDirectPlayCurrentGuid, instance) != 0 && CompareGuid(instance, &gDirectPlayFoundGuid) == -1) {
			gDirectPlayFoundGuid = *instance;
		}
	}
	return TRUE;
}

/// #BUG A failed call that leaves its output untouched can make the game use an uninitialised DirectPlay pointer.
// 0x00442400
bf CreateDirectPlay(const ch *sessionName, LPGUID currentGuid, LPGUID foundGuid)
{
	GUID provider = DPSPGUID_IPX;
	LPDIRECTPLAY directPlay;
	LPDIRECTPLAY3A directPlay3;
	DPSESSIONDESC2 sessionDesc;

	gDirectPlayCurrentGuid = currentGuid;
	DirectPlayCreate(&provider, &directPlay, NULL);
	if (directPlay == NULL) {
		return false;
	}
	directPlay->QueryInterface(IID_IDirectPlay3A, (LPVOID *)&directPlay3);
	if (directPlay3 == NULL) {
		directPlay->Release();
		return false;
	}
	memset(&sessionDesc, 0, sizeof(sessionDesc));
	sessionDesc.dwSize = sizeof(sessionDesc);
	sessionDesc.guidApplication = GUID_NULL;
	gDirectPlayEnumCount = 0;
	directPlay3->EnumSessions(&sessionDesc, kDirectPlaySessionEnumerationTimeoutMs, EnumMatchingDirectPlaySessions, (LPVOID)sessionName, DPENUMSESSIONS_ALL);
	directPlay3->Release();
	directPlay->Release();
	bf found;
	if (CompareGuid(&gDirectPlayFoundGuid, currentGuid) == 0) {
		found = false;
	} else {
		found = true;
		*foundGuid = gDirectPlayFoundGuid;
	}
	return found;
}
#endif

// 0x0045B830
void OpenDebugLog(void)
{
}

// 0x0045B830
void CloseDebugLog(void)
{
}

// 0x0045B830
void DebugLog(const ch *string)
{
}

// 0x00442540
void InitInput(void)
{
	gMouseRightHeld = 0;
	gMouseRightPressPending = 0;
	gMouseRightReleasePending = 0;
	gMouseLeftHeld = 0;
	gMouseLeftPressPending = 0;
	gMouseLeftReleasePending = 0;
	memset(gKeyPressPending, 0, sizeof(gKeyPressPending));
	memset(gKeysHeld, 0, sizeof(gKeysHeld));
	WindowsMessageLoop();
}
// 0x00442580
void BriefingLoop(void)
{
	if (gBitsPerPixel == eImageBitDepthIndexed8) {
		gBitsPerPixel = eImageBitDepthRGB16;
		gUIMgr->ResetDDraw();
		gBitsPerPixelChanged = true;
	}
	gUIMgr->CreateBackImages();
	SetMouseCursor(eCursorDefault);
	if (gBackBuf == NULL) {
		gBackBuf = CreateTImage(gScreenClipWidth, gScreenClipHeight, gBitsPerPixel, "BACKBUF");
	}
	ClearTImage(gBackBuf, 0, 0);
	InitInput();
	strcpy(gMissionBriefingName, "test.mis");
	strcpy(gMissionMap, "test.map");
	strcpy(gBriefingLoadingMenu, "LOADING");
	if (!gBriefingLanguageReady) {
		gBriefingLanguageReady = true;
		gUIMgr->ReplaceWithOne("LANGUAGE", gBackBuf);
	} else if (gJumpToWOLLogin) {
		gJumpToWOLLogin = false;
		gUIMgr->ReplaceWithOne("MAINMENU", gBackBuf);
		gUIMgr->BackToAndJumpTo("MULTIPLAYERTYPE");
		gNetNetworkType = WIGNET_INET;
		CreateWigNet();
		gUIMgr->BackToAndJumpTo("INETLOGON");
		gUIMgr->RedrawMenu(gBackBuf);
	} else if (gUIMgr->fPendingCommand == eUICommandNone) {
		if (gUIFirstTime) {
			gUIMgr->ReplaceWithOne("MVE_INTRO1", gBackBuf);
			gUIFirstTime = false;
		} else {
			gUIMgr->ReplaceWithOne("MVE_INTRO3", gBackBuf);
		}
	} else {
		gUIMgr->DoPendingMenu();
	}
	BlitMouse(gBackBuf, GetMouseState());
	while (gGameState == GameStateBriefing) {
		CallBack(true);
	}
	if (gSoundOn && gSampleMgr != NULL) {
		gSampleMgr->CloseStream();
	}
	gMissionCurrentMusicName[0] = 0;
	RECT rect;
	rect.left = 0;
	rect.top = 180;
	rect.right = 100;
	rect.bottom = 220;
	GL_CenterRect(gBackBuf, &rect);
	if (gGameState == GameStateMainLoop) {
		gUIMgr->QuitAndJumpToMenu();
		gGameState = GameStateBriefing;
		gUIMgr->ReplaceWithOne(gBriefingLoadingMenu, gBackBuf);
		gUIMgr->DoUI(gBackBuf, true);
		while (gUIMgr->fInputBlocked) {
			gUIMgr->DoUI(gBackBuf, true);
			if (gFullscreen && gUseBackbuffer) {
				BlitDirectDrawSurface(gBackBufferSurface, gDrawingOffsetY, gBackBuf, 0);
				HRESULT result = PrimaryVideoSurface->Flip(NULL, DDFLIP_WAIT);
				if (result != DD_OK) {
					PrimaryVideoSurface->Restore();
				}
			} else {
				BlitDirectDrawSurface(PrimaryVideoSurface, gDrawingOffsetY, gBackBuf, 0);
			}
		}
		gUIMgr->QuitAndJumpToMenu();
		gGameState = GameStateMainLoop;
	} else {
		ClearTImage(gBackBuf, 0, 0);
	}
	BlitDirectDrawSurface(PrimaryVideoSurface, gDrawingOffsetY, gBackBuf, 0);
	FreeTImage(gBackBuf);
	gBackBuf = NULL;
}

// 0x0045B830
void FreePaletteColors(void)
{
}

// 0x00442910
bf IsBuildingWithBehaviorBuilt(u1 side, u1 behavior)
{
	TSide *player = GetSide(side);
	for (TObject *buildingObject = player->buildingHead; buildingObject != NULL; buildingObject = buildingObject->next) {
		if (gBuildingTemplateAttributes[buildingObject->building.type].behavior == behavior) {
			return true;
		}
	}
	return false;
}

// 0x00442960
u4 GetProductionRateModifier(u1 side)
{
	u1 modifier;
	if (gIsNetworkGame) {
		modifier = gOrderQueue[side].handicap;
	} else {
		modifier = side == gSideId ? gDifficultyLevel : ePlayerHandicapNormal;
	}
	if (modifier == ePlayerHandicapEasy) {
		return 125;
	}
	if (modifier == ePlayerHandicapNormal) {
		return 100;
	}
	return 75;
}

// 0x004429B0
u4 GetCostModifier(u1 side)
{
	u1 modifier;
	if (gIsNetworkGame) {
		modifier = gOrderQueue[side].handicap;
	} else {
		modifier = side == gSideId ? gDifficultyLevel : ePlayerHandicapNormal;
	}
	if (modifier == ePlayerHandicapEasy) {
		return 75;
	}
	if (modifier == ePlayerHandicapNormal) {
		return 100;
	}
	return 125;
}

// 0x00442A00
u4 GetUnitProductionRate(u1 type, u1 side)
{
	TSide *player = GetSide(side);
	TObject *buildingObject = player->buildingHead;
	u4 rate = 0;
	u1 behavior = gUnitTemplateAttributes[type].behavior;
	if (behavior == eUnitBehaviorOrnithopter || behavior == eUnitBehaviorSaboteur || behavior == eUnitBehaviorFremen) {
		rate = 100;
	} else if (behavior == eUnitBehaviorDeathHand) {
		if (player->powerPercent >= 100) {
			rate = 100;
		}
	} else {
		u1 prerequisite = gUnitTemplateAttributes[type].firstPrerequisite;
		u1 alternate = prerequisite;
		if (prerequisite == gTemplateGroupIDs.atreidesHighTech) {
			alternate = gTemplateGroupIDs.highTech;
		}
		TBuilding *building;
		u1 group;
		while (buildingObject != NULL) {
			building = &buildingObject->building;
			group = gBuildingTemplateAttributes[building->type].logicalGroup;
			if (group == prerequisite || group == alternate) {
				if (rate == 0) {
					rate = 100;
				} else if (rate == 100) {
					rate = 150;
				} else if (rate == 150) {
					rate = 200;
				}
			}
			buildingObject = buildingObject->next;
		}
		if (player->powerPercent < 10) {
			rate >>= 3;
		} else if (player->powerPercent < 50) {
			rate >>= 2;
		} else if (player->powerPercent < 100) {
			rate >>= 1;
		}
	}
	return rate * GetProductionRateModifier(side) / 100U;
}

// 0x00442B10
u4 GetBuildingProductionRate(u4 side)
{
	TSide *player = GetSide(side);
	TObject *buildingObject = player->buildingHead;
	u4 rate = 0;
	while (buildingObject != NULL) {
		TBuilding *building = &buildingObject->building;
		if (gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorConstruction) {
			if (rate == 0) {
				rate = 100;
			} else if (rate == 100) {
				rate = 150;
			} else if (rate == 150) {
				rate = 200;
			}
		}
		buildingObject = buildingObject->next;
	}
	if (player->powerPercent < 10) {
		rate >>= 3;
	} else if (player->powerPercent < 50) {
		rate >>= 2;
	} else if (player->powerPercent < 100) {
		rate >>= 1;
	}
	return rate * GetProductionRateModifier(side) / 100U;
}

// 0x00442BB0
u4 GetUnitCost(s4 type, u1 side)
{
	return gUnitTemplateAttributes[type].cost * GetCostModifier(side) / 100U;
}

// 0x00442BE0
u4 GetBuildingCost(s4 type, s4 costIndex, u1 side)
{
	return gBuildingTemplateAttributes[type].costs[costIndex] * GetCostModifier(side) / 100U;
}

// 0x00442C20
TBuilding *FindUnitArrivalBuilding(u1 type, u1 side, u1 *entryX, u1 *entryY,
		u1 *exitX, u1 *exitY, bf checkEntry)
{
	TSide *player = GetSide(side);
	u2 primary = kNoPoolIndex;
	if (gUnitTemplateAttributes[type].firstPrerequisite == gTemplateGroupIDs.lightFactory) {
		primary = player->primaryLightFactory;
	} else if (gUnitTemplateAttributes[type].firstPrerequisite == gTemplateGroupIDs.heavyFactory) {
		primary = player->primaryHeavyFactory;
	} else if (gUnitTemplateAttributes[type].firstPrerequisite == gTemplateGroupIDs.highTech || gUnitTemplateAttributes[type].firstPrerequisite == gTemplateGroupIDs.atreidesHighTech) {
		primary = player->primaryHighTech;
		if (primary == kNoPoolIndex) {
			primary = player->primaryAtHighTech;
		}
	} else if (gUnitTemplateAttributes[type].firstPrerequisite == gTemplateGroupIDs.wor) {
		primary = player->primaryWor;
	} else if (gUnitTemplateAttributes[type].firstPrerequisite == gTemplateGroupIDs.barracks) {
		primary = player->primaryBarracks;
	} else if (gUnitTemplateAttributes[type].firstPrerequisite == gTemplateGroupIDs.atreidesPalace) {
		primary = player->fPrimaryAtreidesPalace;
		if (primary == kNoPoolIndex) {
			primary = player->fPrimaryHarkonnenPalace;
			if (primary == kNoPoolIndex) {
				primary = player->fPrimaryOrdosPalace;
			}
		}
	} else if (gUnitTemplateAttributes[type].firstPrerequisite == gTemplateGroupIDs.harkonnenPalace) {
		primary = player->fPrimaryHarkonnenPalace;
		if (primary == kNoPoolIndex) {
			primary = player->fPrimaryAtreidesPalace;
			if (primary == kNoPoolIndex) {
				primary = player->fPrimaryOrdosPalace;
			}
		}
	} else if (gUnitTemplateAttributes[type].firstPrerequisite == gTemplateGroupIDs.ordosPalace) {
		primary = player->fPrimaryOrdosPalace;
		if (primary == kNoPoolIndex) {
			primary = player->fPrimaryHarkonnenPalace;
			if (primary == kNoPoolIndex) {
				primary = player->fPrimaryAtreidesPalace;
			}
		}
	} else {
		DebugFatal("Main.CPP", "Unit expects to arrive from unknown building type");
	}
	if (primary == kNoPoolIndex) {
		return NULL;
	}
	POINT tile;
	TBuilding *arrival;
	TBuilding *building;
	if (gBuildingTemplateAttributes[player->objectArray[primary].building.type].houseMask & gUnitTemplateAttributes[type].firstHouseMask) {
		arrival = &player->objectArray[primary].building;
		tile.x = POSITION_TO_TILE(arrival->x);
		tile.y = (arrival->y / kPositionOnePixel - gBuildingTemplateAttributes[arrival->type].artHeight) / kMapTilePixels;
		*entryX = tile.x + gBuildingTemplateAttributes[arrival->type].entryOrBarrelOffsetX;
		*entryY = tile.y + gBuildingTemplateAttributes[arrival->type].entryOrBarrelOffsetY;
		*exitX = tile.x + gBuildingTemplateAttributes[arrival->type].exitOffsetX;
		*exitY = tile.y + gBuildingTemplateAttributes[arrival->type].exitOffsetY;
		if (!checkEntry || !(gGameMap.map[gCellRows[*entryY] + *entryX].flags & CFLAGS_ARRIVALBLOCKEDMASK)) {
			return arrival;
		}
	}
	for (TObject *buildingObject = player->buildingHead; buildingObject != NULL; buildingObject = buildingObject->next) {
		building = &buildingObject->building;
		if (gBuildingTemplateAttributes[building->type].logicalGroup == gUnitTemplateAttributes[type].firstPrerequisite &&
			(gBuildingTemplateAttributes[building->type].houseMask & gUnitTemplateAttributes[type].firstHouseMask)) {
			arrival = &player->objectArray[buildingObject->index].building;
			tile.x = POSITION_TO_TILE(arrival->x);
			tile.y = (arrival->y / kPositionOnePixel - gBuildingTemplateAttributes[arrival->type].artHeight) / kMapTilePixels;
			*entryX = tile.x + gBuildingTemplateAttributes[arrival->type].entryOrBarrelOffsetX;
			*entryY = tile.y + gBuildingTemplateAttributes[arrival->type].entryOrBarrelOffsetY;
			*exitX = tile.x + gBuildingTemplateAttributes[arrival->type].exitOffsetX;
			*exitY = tile.y + gBuildingTemplateAttributes[arrival->type].exitOffsetY;
			if (!checkEntry || !(gGameMap.map[gCellRows[*entryY] + *entryX].flags & CFLAGS_ARRIVALBLOCKEDMASK)) {
				return arrival;
			}
		}
	}
	return NULL;
}

// 0x00443040
bf HandleSidebarButton(s4 index, bf pressedDown)
{
	if (gSidebarButtons[index].state == eSidebarButtonReady) {
		/// #BUG A missing ready image is dereferenced before the mouse position is checked.
		TImage *image = gSidebarButtons[index].images[gSidebarButtons[index].state];
		u1 *mask = image->buffer;
		s4 maskWidth = image->width;
		us4 x = gSidebarButtons[index].x;
		if (gMousePos.x >= x && gMousePos.x < x + gSidebarButtons[index].images[eSidebarButtonDisabled]->width
			&& gMousePos.y >= gSidebarButtons[index].y && gMousePos.y < gSidebarButtons[index].images[eSidebarButtonDisabled]->height + gSidebarButtons[index].y
			&& mask[(gMousePos.y - gSidebarButtons[index].y) * maskWidth + gMousePos.x - gSidebarButtons[index].x] != 0) {
			if (pressedDown) {
				gSidebarButtons[index].state = eSidebarButtonPressed;
			}
			return true;
		}
	}
	return false;
}

// 0x004430D0
bf CanUnitBeBuilt(u1 side, u1 type, bf special)
{
	TSide *player = GetSide(side);
	if (type >= kMaxAllowableUnitTypes) {
		DebugFatal("CanUnitBeBuilt", "Invalid unitType");
	}
	if (special) {
		if (IS_SPECIAL_WEAPON(gUnitTemplateAttributes[type].behavior)) {
			return true;
		}
	}
	u4 prerequisite = gUnitTemplateAttributes[type].firstPrerequisite;
	for (u4 slot = 0; slot < MAX_BUILDABLE_UNITS; slot++) {
		if (slot >= MAX_BUILDABLE_UNITS) {
			DebugFatal("Main.cpp", "CanUnitBeBuilt - index n out of range");
		}
		s4 queuedType = player->fUnitBuildJobs[slot].itemType;
		if (queuedType >= 0) {
			if (queuedType >= kMaxAllowableUnitTypes) {

				DebugFatal("CanUnitBeBuilt", "Invalid index %d", queuedType);
			}
			if (gUnitTemplateAttributes[queuedType].firstPrerequisite == prerequisite) {
				if (!IS_SPECIAL_WEAPON(gUnitTemplateAttributes[queuedType].behavior)) {
					return false;
				}
			}
		}
	}
	return true;
}

// 0x004431D0
bf CanBuildingBeUpgraded(u1 side, s4 group)
{
	TSide *player = GetSide(side);
	if (group < 0) {
		return false;
	}
	if (player->buildingCounts[group] == 0) {
		return false;
	}
	u4 level = player->buildingUpgradeLevels[group];
	if (level >= kBuildingUpgradeLevels) {
		return false;
	}
	u1 type = player->MyVersionOfBuilding(group, false);

	if (gBuildingTemplateAttributes[type].techLevels[level + 1] <= gMissionSettings.tech[side]) {
		return true;
	}
	return false;
}

// 0x00443250
bf CanDeployHere(s4 x, s4 y)
{
	for (s4 tileY = y - 1; tileY <= y + 1; tileY++) {
		for (s4 tileX = x - 1; tileX <= x + 1; tileX++) {
			/// #BUG Rejects row zero as well as negative rows.
			if (tileX < 0 || tileX >= gGameMap.width || tileY < 1 || tileY >= gGameMap.height) {
				return false;
			}
			if ((!(gGameMap.map[tileX + gCellRows[tileY]].flags & CFLAGS_BUILDABLE) || (gGameMap.map[tileX + gCellRows[tileY]].flags & CFLAGS_DEPLOYOCCUPIEDMASK)) && (tileX != x || tileY != y)) {
				return false;
			}
		}
	}
	return true;
}

// 0x004432F0
bf CanChoosePrimaryBuilding(s4 type)
{
	TSide *player = GetSide(gSideId);
	if (player->buildingCounts[gBuildingTemplateAttributes[type].logicalGroup] > 1) {
		switch (gBuildingTemplateAttributes[type].behavior) {
		case eBuildingBehaviorConstruction:
			return true;
		case eBuildingBehaviorLightFactory:
		case eBuildingBehaviorHeavyFactory:
		case eBuildingBehaviorHighTechFactory:
			return true;
		case eBuildingBehaviorBarracks:
		case eBuildingBehaviorWOR:
		case eBuildingBehaviorStarPort:
			return true;
		case eBuildingBehaviorHarkonnenPalace:
		case eBuildingBehaviorOrdosPalace:
		case eBuildingBehaviorAtreidesPalace:
			return true;
		}
	}
	return false;
}

// 0x00443370
bf HasPendingUnitDeliveries(u1 side)
{
	TSide *player = GetSide(side);
	for (u4 type = 0; type < kMaxAllowableUnitTypes; type++) {
		if (player->pendingUnitCounts[type] > 0) {
			return true;
		}
	}
	return false;
}

static inline void DeployOrSelectUnit(TUnit *target, u1 side, u2 index, u1 x, u1 y)
{
	if (target->selectedGroup && gUnitTemplateAttributes[target->type].behavior == eUnitBehaviorThumper) {
		if (gGameMap.map[x + gCellRows[y]].flags & CFLAGS_SAND) {
			GenerateUnitDeployOrder(side, index);
		} else {
			SelectUnit(side, index, false);
			PlayUnitResponse(false);
			return;
		}
	} else if (target->selectedGroup && gUnitTemplateAttributes[target->type].behavior == eUnitBehaviorSaboteur) {
		if (target->behaviorData >= 160) {
			GenerateUnitDeployOrder(side, index);
		} else {
			SelectUnit(side, index, false);
			PlayUnitResponse(false);
			return;
		}
	} else {
		SelectUnit(side, index, false);
	}
	PlayUnitResponse(false);
}

#define MOUSE_IN_RADAR(marginX, marginY) \
	(gMousePos.x > (marginX) + gRadarLocationX && gMousePos.x < gRadarSideImages[0]->width + gRadarLocationX - (marginX) && \
	 gMousePos.y > (marginY) + gRadarLocationY && gMousePos.y < gRadarSideImages[0]->height + gRadarLocationY - (marginY))

#define RADAR_TILE_X(marginX) (gMousePos.x - (marginX) - gRadarLocationX)
#define RADAR_TILE_Y(marginY) (gMousePos.y - (marginY) - gRadarLocationY)

#define MOUSE_WORLD_X(x) (gViewportX + (x))
#define MOUSE_WORLD_Y(y) ((y) - gTabHeight + gViewportY)
#define MOUSE_TILE_X(x) (MOUSE_WORLD_X(x) / kMapTilePixels)
#define MOUSE_TILE_Y(y) ((u4)MOUSE_WORLD_Y(y) / kMapTilePixels)

#define SIDEBAR_ICON_ROW(y) ((u4)((y) - gSidebarStrip1Y) / gSidebarIconRowSpacing)

static inline void SetScrollCursor(s4 cursor)
{
	if (!gTacticalData.sidebarActionMode && !gTacticalData.draggingBandBox) {
		SetMouseCursor(cursor);
	}
}

static inline void QueueIconScrollSound(void)
{
	QueueSound(GetSampleID("S_ICONSCROLL"), eQueuedSoundRequireEmptyQueue, 0, 0);
}

static inline void QueueEndScrollSound(void)
{
	QueueSound(GetSampleID("S_ENDSCROLL"), eQueuedSoundRequireEmptyQueue, 0, 0);
}

static inline void SetScrollButtonState(eSidebarButtonState state)
{
	gSidebarButtons[eSidebarButtonBuildingDown].state = state;
	gSidebarButtons[eSidebarButtonBuildingUp].state = state;
	gSidebarButtons[eSidebarButtonUnitDown].state = state;
	gSidebarButtons[eSidebarButtonUnitUp].state = state;
}

static inline void QueueTextMessage(const ch *name)
{
	QueueMessage(GetTextString(GetTextID(name), true), -1);
}

static inline u1 GetActivePlayerCount(void)
{
	u1 active = 0;
	for (u1 side = 0; side < gTotalPlayers; side++) {
		if (gOrderQueue[side].playerActive) {
			active++;
		}
	}
	return active;
}

static inline s4 GetMaxViewportX(void)
{
	return kMapTilePixels * gGameMap.width - gViewportWidth;
}

static inline s4 GetMaxViewportY(void)
{
	return kMapTilePixels * gGameMap.height - gViewportHeight;
}

static inline void SetStarportButtonState(eSidebarButtonState state)
{
	gSidebarButtons[eSidebarButtonCancelStarport].state = state;
	gSidebarButtons[eSidebarButtonPurchaseStarport].state = state;
}

static inline void SelectBuildingOnTile(TBuilding *building, u1 side, u2 index)
{
	if (gBuildingTemplateAttributes[building->type].flags & BTFLAGS_SELECTABLE) {
		SelectBuilding(side, index);
	}
}

// 0x004433A0
void HandleGameLoopEvents(void)
{
	TSide *player = GetSide(gSideId);
	if (gGameMap.width % 2) {
		DebugFatal("HandleGameLoopEvents", " gGameMap.width = %d, not even", gGameMap.width);
	}
	if (gGameMap.height % 2) {
		DebugFatal("HandleGameLoopEvents", " gGameMap.height = %d, not even", gGameMap.height);
	}
	s4 radarMarginX = (gRadarSideImages[0]->width - gGameMap.width) / 2;
	s4 radarMarginY = (gRadarSideImages[0]->height - gGameMap.height) / 2;
	TBuilding *building;
	u1 side;
	u2 index;
	u1 x, y;
	u4 flags;
	u4 tileX, tileY;
	s4 releasedButton;
	if (!gTacticalData.draggingBandBox) {
		if (gMousePos.x < gViewportWidth && gMousePos.y > gTabHeight) {
			u4 worldX = MOUSE_WORLD_X(gMousePos.x);
			u4 worldY = MOUSE_WORLD_Y(gMousePos.y);
			tileX = worldX / kMapTilePixels;
			tileY = worldY / kMapTilePixels;
			if ((us4)tileX >= gGameMap.width || (us4)tileY >= gGameMap.height) {
				DebugFatal("HandleGameLoopEvents", "Invalid index to gGameMap.map (1)");
			}
			flags = gGameMap.map[tileX + gCellRows[tileY]].flags;
			bf hidden = false;
			if (gShroudEnabled) {
				hidden = gGameMap.map[tileX + gCellRows[tileY]].shroudIndex % kMapShroudVariantStride == kMapHiddenShroudShape;
			}
			if (gTacticalData.sidebarActionMode == eSidebarActionNone) {
				if (hidden) {
					if (AreAnyUnitsSelected()) {
						SetMouseCursor(eCursorMove);
					} else {
						SetMouseCursor(eCursorDefault);
					}
				} else if (AreAnyUnitsSelected()) {
					side = flags & kMapCellSideMask;
					TUnit *target;
					if (side != gSideId && (flags & CFLAGS_ARRIVALBLOCKEDMASK)) {
						target = GetUnitOnTile(worldX, worldY, &side, &index, true);
					} else {
						target = GetUnitOnTile(worldX, worldY, &side, &index, false);
					}
					if (target != NULL && (!(target->flags & UFLAGS_STEALTH) || !gDiplomacy[gSideId][side])) {
						if (target->selectedGroup && side == gSideId && !gKeysHeld[VK_CONTROL]) {
							if (gKeysHeld[VK_SHIFT]) {
								SetMouseCursor(eCursorOverUnit);
							} else {
								u1 behavior = gUnitTemplateAttributes[target->type].behavior;
								if (behavior == eUnitBehaviorMCV) {
									if (CanDeployHere(tileX, tileY)) {
										SetMouseCursor(eCursorDeploy);
									} else {
										SetMouseCursor(eCursorCannotDeploy);
									}
								} else if (behavior == eUnitBehaviorDevastator) {
									SetMouseCursor(eCursorDeploy);
								} else if (behavior == eUnitBehaviorThumper) {
									if (flags & CFLAGS_SAND) {
										SetMouseCursor(eCursorDeploy);
									} else {
										SetMouseCursor(eCursorCannotDeploy);
									}
								} else if (behavior == eUnitBehaviorSaboteur) {
									if (target->behaviorData >= 160) {
										SetMouseCursor(eCursorDeploy);
									} else {
										SetMouseCursor(eCursorCannotDeploy);
									}
								} else {
									SetMouseCursor(eCursorDefault);
								}
							}
						} else if (!gDiplomacy[gSideId][side] && !gKeysHeld[VK_CONTROL]) {
							SetMouseCursor(eCursorOverUnit);
						} else if (gKeysHeld[VK_MENU] && gUnitTemplateAttributes[target->type].isInfantry && side != gSideId) {
							if (CanAnySelectedUnitCrush() && (flags & CFLAGS_DRIVEABLE)) {
								SetMouseCursor(eCursorMove);
							} else if (AreAnySelectedUnitsArmed()) {
								SetMouseCursor(eCursorAttack);
							} else {
								SetMouseCursor(eCursorCannotMove);
							}
						} else if (AreOtherSelectedUnitsArmed(target)) {
							SetMouseCursor(eCursorAttack);
						} else {
							SetMouseCursor(eCursorCannotMove);
						}
					} else if (GetBuildingOnTile(tileX, tileY, &building, &side, &index)) {
						if (side == gSideId && !gKeysHeld[VK_CONTROL]) {
							if (gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorRepair && AreAnySelectedUnitsNonInfantry()) {
								SetMouseCursor(eCursorEnter);
							} else if (AreAllSelectedUnitsOfBehavior(eUnitBehaviorHarvester) && gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorRefinery) {
								SetMouseCursor(eCursorEnter);
							} else if (flags & CFLAGS_WALLORTURRET) {
								if (gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorTurret) {
									SetMouseCursor(eCursorOverUnit);
								} else {
									SetMouseCursor(eCursorCannotMove);
								}
							} else {
								SetMouseCursor(eCursorOverUnit);
							}
						} else if (!gDiplomacy[gSideId][side] && !gKeysHeld[VK_CONTROL]) {
							if (flags & CFLAGS_WALLORTURRET) {
								if (gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorTurret) {
									SetMouseCursor(eCursorOverUnit);
								} else {
									SetMouseCursor(eCursorCannotMove);
								}
							} else {
								SetMouseCursor(eCursorOverUnit);
							}
						} else if (AreAnySelectedUnitsArmed()) {
							SetMouseCursor(eCursorAttack);
						} else if (IsUnitWithBehaviorSelected(eUnitBehaviorSaboteur)) {
							if (side != gSideId && (building->flags & BFLAGS_SELECTABLE)) {
								SetMouseCursor(eCursorDemolish);
							} else {
								SetMouseCursor(eCursorCannotMove);
							}
						} else if (IsUnitWithBehaviorSelected(eUnitBehaviorEngineer)) {
							if (side != gSideId && (building->flags & BFLAGS_CAPTURABLE)) {
								SetMouseCursor(eCursorEnter);
							} else {
								SetMouseCursor(eCursorCannotMove);
							}
						} else {
							SetMouseCursor(eCursorCannotMove);
						}
					} else if (gKeysHeld[VK_CONTROL] && AreAnySelectedUnitsArmed()) {
						SetMouseCursor(eCursorAttack);
					} else if (flags & CFLAGS_DRIVEABLE) {
						if (flags & CFLAGS_WALKABLE) {
							if ((flags & kMapCellSpiceMask) && AreAllSelectedUnitsOfBehavior(eUnitBehaviorHarvester)) {
								SetMouseCursor(eCursorAttack);
							} else {
								SetMouseCursor(eCursorMove);
							}
						} else {
							SetMouseCursor(eCursorCannotMove);
						}
					} else if ((flags & CFLAGS_WALKABLE) && AreAnySelectedUnitsInfantry()) {
						SetMouseCursor(eCursorMoveMountain);
					} else {
						SetMouseCursor(eCursorCannotMove);
					}
				} else {
					TBuilding *selected = GetSelectedBuildingWithBarrelArt();
					if (selected != NULL) {
						if (!(flags & CFLAGS_DEPLOYOCCUPIEDMASK)) {
							SetMouseCursor(eCursorDefault);
						} else {
							side = flags & kMapCellSideMask;
							if (!gDiplomacy[gSideId][side] && !gKeysHeld[VK_CONTROL]) {
								if (flags & CFLAGS_WALLORTURRET) {
									if (GetBuildingOnTile(tileX, tileY, &building, &side, &index) &&
										gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorTurret) {
										SetMouseCursor(eCursorOverUnit);
									} else {
										SetMouseCursor(eCursorDefault);
									}
								} else {
									SetMouseCursor(eCursorOverUnit);
								}
							} else if (GetBuildingOnTile(tileX, tileY, &building, &side, &index)) {
								if ((building->selected && side == gSideId) || !IsBuildingInRange(selected, building)) {
									SetMouseCursor(eCursorDefault);
								} else {
									SetMouseCursor(eCursorAttack);
								}
							} else if (CanBuildingAttackTile(selected, tileX, tileY, false)) {
								SetMouseCursor(eCursorAttack);
							} else {
								SetMouseCursor(eCursorDefault);
							}
						}
					} else if (AreAnyBuildingsSelected()) {
						if (!(flags & CFLAGS_DEPLOYOCCUPIEDMASK)) {
							SetMouseCursor(eCursorDefault);
						} else if (GetBuildingOnTile(tileX, tileY, &building, &side, &index)) {
							if (building->selected && side == gSideId) {
								if (CanChoosePrimaryBuilding(building->type) && !(building->flags & BFLAGS_PRIMARY)) {
									SetMouseCursor(eCursorDeploy);
								} else {
									SetMouseCursor(eCursorDefault);
								}
							} else if (flags & CFLAGS_WALLORTURRET) {
								if (gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorTurret) {
									SetMouseCursor(eCursorOverUnit);
								} else {
									SetMouseCursor(eCursorDefault);
								}
							} else {
								SetMouseCursor(eCursorOverUnit);
							}
						} else {
							SetMouseCursor(eCursorOverUnit);
						}
					} else if (!(flags & CFLAGS_DEPLOYOCCUPIEDMASK)) {
						SetMouseCursor(eCursorDefault);
					} else if (flags & CFLAGS_WALLORTURRET) {
						if (GetBuildingOnTile(tileX, tileY, &building, &side, &index) &&
							gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorTurret) {
							SetMouseCursor(eCursorOverUnit);
						} else {
							SetMouseCursor(eCursorDefault);
						}
					} else {
						side = flags & kMapCellSideMask;
						if (side != gSideId && (flags & CFLAGS_ARRIVALBLOCKEDMASK)) {
							if (GetUnitOnTile(tileX * kMapTilePixels, tileY * kMapTilePixels, &side, &index, true) != NULL) {
								SetMouseCursor(eCursorOverUnit);
							} else {
								SetMouseCursor(eCursorDefault);
							}
						} else {
							SetMouseCursor(eCursorOverUnit);
						}
					}
				}
			} else if (gTacticalData.sidebarActionMode == eSidebarActionRepair) {
				SetMouseCursor(eCursorCannotRepair);
				if (GetBuildingOnTile(tileX, tileY, &building, &side, &index)) {
					if (side == gSideId && (us4)building->health < (us4)gBuildingTemplateAttributes[building->type].hitPoints &&
						(gBuildingTemplateAttributes[building->type].flags & BTFLAGS_SELECTABLE)) {
						SetMouseCursor(eCursorRepair);
					}
				} else {
					TUnit *target = GetUnitOnTile(tileX * kMapTilePixels, tileY * kMapTilePixels, &side, &index, false);
					if (target != NULL && IsBuildingWithBehaviorBuilt(gSideId, eBuildingBehaviorRepair) && side == gSideId &&
						(us4)target->health < (us4)gUnitTemplateAttributes[target->type].hitPoints && !gUnitTemplateAttributes[target->type].isInfantry) {
						SetMouseCursor(eCursorRepair);
					}
				}
			} else if (gTacticalData.sidebarActionMode == eSidebarActionSell) {
				SetMouseCursor(eCursorCannotSell);
				if (GetBuildingOnTile(tileX, tileY, &building, &side, &index) && side == gSideId) {
					SetMouseCursor(eCursorSell);
				}
			} else if (gTacticalData.sidebarActionMode == eSidebarActionOrnithopter) {
				SetMouseCursor(eCursorSpecial);
			} else if (gTacticalData.sidebarActionMode == eSidebarActionDeathHand) {
				SetMouseCursor(eCursorDeathHand);
			} else {
				SetMouseCursor(eCursorDefault);
			}
		} else if (MOUSE_IN_RADAR(radarMarginX, radarMarginY) &&
			!gTacticalData.showRadarScores && IsBuildingWithBehaviorBuilt(gSideId, eBuildingBehaviorOutpost) && player->powerPercent >= 100U) {
			us4 mx = RADAR_TILE_X(radarMarginX);
			us4 my = RADAR_TILE_Y(radarMarginY);
			if (mx >= gGameMap.width || my >= gGameMap.height) {
				/// #BUG The two missing arguments make the map error report arbitrary coordinates.
				DebugFatal("HandleGameLoopEvents", "Invalid index to gGameMap.map (2) (%d, %d), mx, my");
			}
			if (AreAnyUnitsSelected()) {
				SetMouseCursor(eCursorMoveRadar);
			} else {
				SetMouseCursor(eCursorDefault);
			}
		} else {
			SetMouseCursor(eCursorDefault);
		}
	}
	if ((!gFullscreen && gKeysHeld[VK_DOWN]) || gMousePos.y >= gScreenClipHeight - 1) {
		if (gScrollSize + gViewportY <= GetMaxViewportY()) {
			gViewportY += gScrollSize;
			SetScrollCursor(eCursorScrollSouth);
		} else {
			gViewportY = GetMaxViewportY();
			SetScrollCursor(eCursorCannotScrollSouth);
		}
	} else if ((!gFullscreen && gKeysHeld[VK_UP]) || gMousePos.y < 1) {
		if (gViewportY - gScrollSize >= 0) {
			gViewportY -= gScrollSize;
			SetScrollCursor(eCursorScrollNorth);
		} else {
			gViewportY = 0;
			SetScrollCursor(eCursorCannotScrollNorth);
		}
	}
	if ((!gFullscreen && gKeysHeld[VK_RIGHT]) || gMousePos.x >= gScreenClipWidth - 1 ||
		(gMousePos.x > gViewportWidth && gTacticalData.draggingBandBox)) {
		if (gScrollSize + gViewportX <= GetMaxViewportX()) {
			gViewportX += gScrollSize;
			if (!gTacticalData.sidebarActionMode && !gTacticalData.draggingBandBox) {
				if (gMouseCursorId == eCursorScrollSouth) {
					SetMouseCursor(eCursorScrollSouthEast);
				} else if (gMouseCursorId == eCursorScrollNorth) {
					SetMouseCursor(eCursorScrollNorthEast);
				} else {
					SetMouseCursor(eCursorScrollEast);
				}
			}
		} else {
			gViewportX = GetMaxViewportX();
			if (!gTacticalData.sidebarActionMode && !gTacticalData.draggingBandBox) {
				if (gMouseCursorId == eCursorCannotScrollSouth) {
					SetMouseCursor(eCursorCannotScrollSouthEast);
				} else if (gMouseCursorId == eCursorCannotScrollNorth) {
					SetMouseCursor(eCursorCannotScrollNorthEast);
				} else if (gMouseCursorId != eCursorScrollNorth && gMouseCursorId != eCursorScrollSouth) {
					SetMouseCursor(eCursorCannotScrollEast);
				}
			}
		}
	} else if ((!gFullscreen && gKeysHeld[VK_LEFT]) || gMousePos.x < 1) {
		if (gViewportX - gScrollSize >= 0) {
			gViewportX -= gScrollSize;
			if (!gTacticalData.sidebarActionMode && !gTacticalData.draggingBandBox) {
				if (gMouseCursorId == eCursorScrollSouth) {
					SetMouseCursor(eCursorScrollSouthWest);
				} else if (gMouseCursorId == eCursorScrollNorth) {
					SetMouseCursor(eCursorScrollNorthWest);
				} else {
					SetMouseCursor(eCursorScrollWest);
				}
			}
		} else {
			gViewportX = 0;
			if (!gTacticalData.sidebarActionMode && !gTacticalData.draggingBandBox) {
				if (gMouseCursorId == eCursorCannotScrollSouth) {
					SetMouseCursor(eCursorCannotScrollSouthWest);
				} else if (gMouseCursorId == eCursorCannotScrollNorth) {
					SetMouseCursor(eCursorCannotScrollNorthWest);
				} else if (gMouseCursorId != eCursorScrollNorth && gMouseCursorId != eCursorScrollSouth) {
					SetMouseCursor(eCursorCannotScrollWest);
				}
			}
		}
	}
	if (gTacticalData.sidebarMode == eTooltipSidebarNormal) {
		if (gFullscreen && gKeysHeld[VK_DOWN]) {
			if (gSidebarIconCount + gTacticalData.buildingScroll < player->buildingIconCount) {
				gTacticalData.buildingScroll++;
			}
			if (gSidebarIconCount + gTacticalData.unitScroll < player->unitIconCount) {
				gTacticalData.unitScroll++;
			}
		} else if (gFullscreen && gKeysHeld[VK_UP]) {
			if ((s4)gTacticalData.buildingScroll > 0) {
				gTacticalData.buildingScroll--;
			}
			if ((s4)gTacticalData.unitScroll > 0) {
				gTacticalData.unitScroll--;
			}
		}
	}
	if (gMouseLeftHeld && !gTacticalData.draggingBandBox && !gTacticalData.showRadarScores) {
		if (MOUSE_IN_RADAR(radarMarginX, radarMarginY)) {
			if (IsBuildingWithBehaviorBuilt(gSideId, eBuildingBehaviorOutpost) && player->powerPercent >= 100U && !AreAnyUnitsSelected()) {
				gViewportX = kMapTilePixels * RADAR_TILE_X(radarMarginX) - gViewportWidth / 2;
				gViewportY = kMapTilePixels * RADAR_TILE_Y(radarMarginY) - gViewportHeight / 2;
				if (gViewportX > GetMaxViewportX()) {
					gViewportX = GetMaxViewportX();
				} else if (gViewportX < 0) {
					gViewportX = 0;
				}
				if (gViewportY > GetMaxViewportY()) {
					gViewportY = GetMaxViewportY();
				} else if (gViewportY < 0) {
					gViewportY = 0;
				}
			}
		}
	}
	if (gMouseRightPressPending) {
		gMouseRightPressPending = 0;
		gTacticalData.sidebarActionMode = eSidebarActionNone;
		gTacticalData.draggingBandBox = false;
		if (gTacticalData.sidebarMode == eTooltipSidebarUnitOffers) {
			if (gMousePos.x > gSidebarStrip1X && gMousePos.x < gSidebarStrip2X + gSidebarIconWidth &&
				gMousePos.y > gSidebarStrip1Y && gMousePos.y < gSidebarStrip1Y + gSidebarIconCount * gSidebarIconRowSpacing) {
				if (!player->fStarportDeliveryPending) {
					s4 icon = 2 * SIDEBAR_ICON_ROW(gMousePos.y);
					if (gMousePos.x > gSidebarStrip1X + gSidebarIconWidth) {
						icon++;
					}
					if (icon >= kStarportSlotCount) {
						DebugFatal("HandleGameLoopEvents", "Invalid array index");
					}
					s4 type = player->starportTypes[icon]; /// #BUG The upper bound lets an empty slot become unit type 255 in the order.
					if (type >= kMaxAllowableUnitTypes) {
						DebugFatal("HandleGameLoopEvents", "Invalid unitType");
					}
					GenerateStarportUnpickOrder(gSideId, type);
				}
			} else {
				ClearAllSelections();
			}
		} else if (gTacticalData.sidebarMode == eTooltipSidebarUpgrades) {
			if (gMousePos.x > gSidebarStrip1X && gMousePos.x < gSidebarStrip2X + gSidebarIconWidth &&
				gMousePos.y > gSidebarStrip1Y && gMousePos.y < gSidebarStrip1Y + gSidebarIconCount * gSidebarIconRowSpacing) {
				s4 icon = 2 * SIDEBAR_ICON_ROW(gMousePos.y);
				if (gMousePos.x > gSidebarStrip1X + gSidebarIconWidth) {
					icon++;
				}
				if (icon >= kUpgradeSlotCount) {
					DebugFatal("HandleGameLoopEvents", "Invalid array index");
				}
				s4 type = player->upgradeTypes[icon];
				if (type >= kMaxAllowableBuildingTypes) {
					DebugFatal("HandleGameLoopEvents", "Invalid unitType");
				}
				GenerateUpgradeCancelOrder(gSideId, type);
			} else {
				ClearAllSelections();
			}
		} else if (gMousePos.x > gSidebarStrip1X && gMousePos.x < gSidebarStrip1X + gSidebarIconWidth &&
			gMousePos.y > gSidebarStrip1Y && gMousePos.y < gSidebarStrip1Y + gSidebarIconCount * gSidebarIconRowSpacing) {
			s4 icon = SIDEBAR_ICON_ROW(gMousePos.y);
			if (icon >= gSidebarIconCount) {
				DebugFatal("HandleGameLoopEvents", "Miscalculation in UI");
			}
			s4 type = player->buildingIcons[gTacticalData.buildingScroll + icon];
			if (type >= 0) {
#if DUNE_PATCH > 102
				player->fBuildingBuildJob.specialOrderPending = true;
#endif
				GenerateBuildBuildingCancelOrder(gSideId, type);
			}
		} else if (gMousePos.x > gSidebarStrip2X && gMousePos.x < gSidebarStrip2X + gSidebarIconWidth &&
			gMousePos.y > gSidebarStrip1Y && gMousePos.y < gSidebarStrip1Y + gSidebarIconCount * gSidebarIconRowSpacing) {
			s4 icon = SIDEBAR_ICON_ROW(gMousePos.y);
			if (icon >= gSidebarIconCount) {
				DebugFatal("HandleGameLoopEvents", "Miscalculation in UI");
			}
			s4 type = player->unitIcons[gTacticalData.unitScroll + icon];
			if (type >= 0) {
				if (!IS_SPECIAL_WEAPON(gUnitTemplateAttributes[type].behavior)) {
					GenerateBuildUnitCancelOrder(gSideId, type);
				}
			}
		} else {
			if (HandleSidebarButton(eSidebarButtonBuildingDown, true)) {
				if (gSidebarIconCount + gTacticalData.buildingScroll < player->buildingIconCount) {
					u4 firstIcon = gTacticalData.buildingScroll;
					if (player->buildingIconCount - firstIcon - gSidebarIconCount >= gSidebarIconCount) {
						gTacticalData.buildingScroll += gSidebarIconCount;
					} else {
						gTacticalData.buildingScroll = player->buildingIconCount - 1;
					}
					QueueIconScrollSound();
				} else {
					QueueEndScrollSound();
				}
			} else if (HandleSidebarButton(eSidebarButtonBuildingUp, true)) {
				if ((s4)gTacticalData.buildingScroll > 0) {
					if ((s4)gTacticalData.buildingScroll >= gSidebarIconCount) {
						gTacticalData.buildingScroll -= gSidebarIconCount;
					} else {
						gTacticalData.buildingScroll = 0;
					}
					QueueIconScrollSound();
				} else {
					QueueEndScrollSound();
				}
			} else if (HandleSidebarButton(eSidebarButtonUnitDown, true)) {
				if (gSidebarIconCount + gTacticalData.unitScroll < player->unitIconCount) {
					u4 firstIcon = gTacticalData.unitScroll;
					if (player->unitIconCount - firstIcon - gSidebarIconCount >= gSidebarIconCount) {
						gTacticalData.unitScroll += gSidebarIconCount;
					} else {
						gTacticalData.unitScroll = player->unitIconCount - 1;
					}
					QueueIconScrollSound();
				} else {
					QueueEndScrollSound();
				}
			} else if (HandleSidebarButton(eSidebarButtonUnitUp, true)) {
				if ((s4)gTacticalData.unitScroll > 0) {
					if ((s4)gTacticalData.unitScroll >= gSidebarIconCount) {
						gTacticalData.unitScroll -= gSidebarIconCount;
					} else {
						gTacticalData.unitScroll = 0;
					}
					QueueIconScrollSound();
				} else {
					QueueEndScrollSound();
				}
			} else {
				if ((gMousePos.x < gViewportWidth && gMousePos.y > gTabHeight) ||
					(gMousePos.x > gRadarLocationX && gMousePos.x < gRadarLocationX + gRadarSideImages[0]->width &&
					gMousePos.y > gRadarLocationY && gMousePos.y < gRadarLocationY + gRadarSideImages[0]->height)) {
					ClearAllSelections();
				}
			}
		}
	}
	if (gMouseRightReleasePending) {
		for (releasedButton = 0; releasedButton <= eSidebarButtonUnitDown; releasedButton++) {
			if (gSidebarButtons[releasedButton].state == eSidebarButtonPressed) {
				gSidebarButtons[releasedButton].state = eSidebarButtonReady;
			}
		}
		gMouseRightReleasePending = 0;
	}
	if (gMouseLeftPressPending) {
		gMouseLeftPressPending = 0;
		if (gMouseDownCoords.x < gViewportWidth && gMouseDownCoords.y > gTabHeight) {
			gTacticalData.draggingBandBox = true;
			gTacticalData.bandBoxStartX = MOUSE_WORLD_X(gMouseDownCoords.x);
			gTacticalData.bandBoxStartY = MOUSE_WORLD_Y(gMouseDownCoords.y);
		} else {
			gTacticalData.draggingBandBox = false;
		}
		if (HandleSidebarButton(eSidebarButtonRepair, true)) {
			gTacticalData.sidebarActionMode = gTacticalData.sidebarActionMode != eSidebarActionRepair ? eSidebarActionRepair : eSidebarActionNone;
			QueueSound(GetSampleID("BUTTON"), eQueuedSoundRequireEmptyQueue, 0, 0);
		} else if (HandleSidebarButton(eSidebarButtonSell, true)) {
			gTacticalData.sidebarActionMode = gTacticalData.sidebarActionMode != eSidebarActionSell ? eSidebarActionSell : eSidebarActionNone;
			QueueSound(GetSampleID("BUTTON"), eQueuedSoundRequireEmptyQueue, 0, 0);
		} else if ((gGameType || !gFullscreen) && HandleSidebarButton(eSidebarButtonRadarScoreToggle, true)) {
			gTacticalData.showRadarScores = gTacticalData.showRadarScores == false;
		} else if (HandleSidebarButton(eSidebarButtonGuard, true)) {
			if (AreAnySelectedUnitsArmed()) {
				GenerateUnitGuardOrder(gSideId);
				QueueHouseSound(HOUSE_SAMPLES("GUARDING"), eQueuedSoundRequireEmptyQueue, 0, 0);
			}
		} else if (HandleSidebarButton(eSidebarButtonRetreat, true)) {
			if (AreAnyUnitsSelected() && player->FindBestBasePosition(&x, &y)) {
				GenerateUnitRetreatOrder(gSideId, x, y);
				QueueHouseSound(HOUSE_SAMPLES("RETREAT"), eQueuedSoundRequireEmptyQueue, 0, 0);
			}
		} else if (HandleSidebarButton(eSidebarButtonMenu, true)) {
			gUIMouseOutsideMenu = false;
		}
		if (gTacticalData.sidebarMode == eTooltipSidebarNormal) {
			if (HandleSidebarButton(eSidebarButtonBuildingDown, true)) {
				if (gSidebarIconCount + gTacticalData.buildingScroll < player->buildingIconCount) {
					gTacticalData.buildingScroll++;
					QueueIconScrollSound();
				} else {
					QueueEndScrollSound();
				}
			} else if (HandleSidebarButton(eSidebarButtonBuildingUp, true)) {
				if ((s4)gTacticalData.buildingScroll > 0) {
					gTacticalData.buildingScroll--;
					QueueIconScrollSound();
				} else {
					QueueEndScrollSound();
				}
			} else if (HandleSidebarButton(eSidebarButtonUnitDown, true)) {
				if (gSidebarIconCount + gTacticalData.unitScroll < player->unitIconCount) {
					gTacticalData.unitScroll++;
					QueueIconScrollSound();
				} else {
					QueueEndScrollSound();
				}
			} else if (HandleSidebarButton(eSidebarButtonUnitUp, true)) {
				if ((s4)gTacticalData.unitScroll > 0) {
					gTacticalData.unitScroll--;
					QueueIconScrollSound();
				} else {
					QueueEndScrollSound();
				}
			} else if (HandleSidebarButton(eSidebarButtonShowUpgrades, true)) {
				gTacticalData.sidebarMode = eTooltipSidebarUpgrades;
				SetScrollButtonState(eSidebarButtonDisabled);
				gSidebarButtons[eSidebarButtonShowUpgrades].state = eSidebarButtonDisabled;
				gSidebarButtons[eSidebarButtonCloseUpgrades].state = eSidebarButtonReady;
			} else if (HandleSidebarButton(eSidebarButtonShowStarport, true)) {
				gTacticalData.sidebarMode = eTooltipSidebarUnitOffers;
				SetScrollButtonState(eSidebarButtonDisabled);
				gSidebarButtons[eSidebarButtonShowStarport].state = eSidebarButtonDisabled;
				SetStarportButtonState(eSidebarButtonReady);
			}
		} else if (gTacticalData.sidebarMode == eTooltipSidebarUnitOffers) {
			if (HandleSidebarButton(eSidebarButtonPurchaseStarport, true)) {
				gTacticalData.sidebarMode = eTooltipSidebarNormal;
				SetScrollButtonState(eSidebarButtonReady);
				SetStarportButtonState(eSidebarButtonDisabled);
				if (HasPendingUnitDeliveries(gSideId)) {
					GenerateStarportPurchaseOrder(gSideId);
					QueueHouseSound(HOUSE_SAMPLES("PORTORDER"), eQueuedSoundRequireEmptyQueue, 0, 0);
				}
			} else if (HandleSidebarButton(eSidebarButtonCancelStarport, true)) {
				gTacticalData.sidebarMode = eTooltipSidebarNormal;
				SetScrollButtonState(eSidebarButtonReady);
				gSidebarButtons[eSidebarButtonShowStarport].state = eSidebarButtonReady;
				SetStarportButtonState(eSidebarButtonDisabled);
				if (HasPendingUnitDeliveries(gSideId)) {
					GenerateStarportCancelOrder(gSideId);
					QueueHouseSound(HOUSE_SAMPLES("CANCELLED"), eQueuedSoundRequireEmptyQueue, 0, 0);
				}
			} else if (HandleSidebarButton(eSidebarButtonShowUpgrades, true)) {
				gTacticalData.sidebarMode = eTooltipSidebarUpgrades;
				gSidebarButtons[eSidebarButtonShowUpgrades].state = eSidebarButtonDisabled;
				gSidebarButtons[eSidebarButtonCloseUpgrades].state = eSidebarButtonReady;
				SetStarportButtonState(eSidebarButtonDisabled);
				gSidebarButtons[eSidebarButtonShowStarport].state = eSidebarButtonReady;
				if (HasPendingUnitDeliveries(gSideId)) {
					GenerateStarportCancelOrder(gSideId);
					QueueHouseSound(HOUSE_SAMPLES("CANCELLED"), eQueuedSoundRequireEmptyQueue, 0, 0);
				}
			}
		} else if (gTacticalData.sidebarMode == eTooltipSidebarUpgrades) {
			if (HandleSidebarButton(eSidebarButtonCloseUpgrades, true)) {
				gTacticalData.sidebarMode = eTooltipSidebarNormal;
				SetScrollButtonState(eSidebarButtonReady);
				gSidebarButtons[eSidebarButtonShowUpgrades].state = eSidebarButtonReady;
				gSidebarButtons[eSidebarButtonCloseUpgrades].state = eSidebarButtonDisabled;
			} else if (HandleSidebarButton(eSidebarButtonShowStarport, true)) {
				gTacticalData.sidebarMode = eTooltipSidebarUnitOffers;
				gSidebarButtons[eSidebarButtonShowStarport].state = eSidebarButtonDisabled;
				SetStarportButtonState(eSidebarButtonReady);
				gSidebarButtons[eSidebarButtonShowUpgrades].state = eSidebarButtonReady;
				gSidebarButtons[eSidebarButtonCloseUpgrades].state = eSidebarButtonDisabled;
			}
		}
	}
	if (gMouseLeftReleasePending) {
		if (gSidebarButtons[eSidebarButtonMenu].state == eSidebarButtonPressed) {
			if (!gMainMissionResolved) {
				gUIMgr->QueueMenu(eUICommandNone, "", 0);
				if (gIsNetworkGame) {
					gUIMgr->ReplaceWithOne("INGAME_MP", gBackBuf);
				} else if (gGameType == GameTypeSkirmish) {
					gUIMgr->ReplaceWithOne("INGAME_SKIRMISH", gBackBuf);
				} else {
					gUIMgr->ReplaceWithOne("INGAME", gBackBuf);
				}
			} else {
				if (gIsNetworkGame && !gMissionGameOver) {
					gUIMgr->ReplaceWithOne("ABORT_VM", gBackBuf);
				}
			}
			gUIMouseOutsideMenu = false;
			gSidebarButtons[eSidebarButtonMenu].state = eSidebarButtonReady;
		}
		for (releasedButton = 0; releasedButton < eSidebarButtonCount; releasedButton++) {
			if (gSidebarButtons[releasedButton].state == eSidebarButtonPressed) {
				gSidebarButtons[releasedButton].state = eSidebarButtonReady;
			}
		}
		if (gTacticalData.draggingBandBox && abs(gTacticalData.bandBoxStartX - gViewportX - gMouseClickCoords.x) > 3 &&
			abs(gTabHeight + gTacticalData.bandBoxStartY - gViewportY - gMouseClickCoords.y) > 3) {
			if (DragSelect(gTacticalData.bandBoxStartX, gTacticalData.bandBoxStartY,
				MOUSE_WORLD_X(gMouseClickCoords.x), MOUSE_WORLD_Y(gMouseClickCoords.y))) {
				PlayUnitResponse(false);
			}
			gTacticalData.sidebarActionMode = eSidebarActionNone;
		} else if (gMouseClickCoords.x > gSidebarStrip1X && gMouseClickCoords.x < gSidebarStrip2X + gSidebarIconWidth &&
			gMouseClickCoords.y > gSidebarStrip2Y && gMouseClickCoords.y < gSidebarStrip2Y + gSidebarIconCount * gSidebarIconRowSpacing) {
			if (gTacticalData.sidebarMode == eTooltipSidebarUpgrades) {
				s4 icon = 2 * SIDEBAR_ICON_ROW(gMouseClickCoords.y);
				if (gMouseClickCoords.x > gSidebarStrip1X + gSidebarIconWidth) {
					icon++;
				}
				s4 type = player->upgradeTypes[icon];
				if (type >= 0) {
					u4 group = gBuildingTemplateAttributes[type].logicalGroup;
					if (CanBuildingBeUpgraded(gSideId, group)) {
						GenerateUpgradePickOrder(gSideId, group);
					}
				}
			} else if (gTacticalData.sidebarMode == eTooltipSidebarUnitOffers) {
				if (!player->fStarportDeliveryPending) {
					s4 icon = 2 * SIDEBAR_ICON_ROW(gMouseClickCoords.y);
					if (gMouseClickCoords.x > gSidebarStrip1X + gSidebarIconWidth) {
						icon++;
					}
					s4 type = player->starportTypes[icon]; /// #BUG An empty slot becomes unit type 255 in the purchase order.
					GenerateStarportPickOrder(gSideId, type);
				}
			} else if (gMouseClickCoords.x < gSidebarStrip1X + gSidebarIconWidth) {
				if (player->fBuildingBuildJob.itemType >= 0 && player->fBuildingBuildJob.progress >= kBuildProgressComplete) {
					if (!player->fBuildingBuildJob.specialOrderPending) {
						gTacticalData.sidebarActionMode = eSidebarActionPlaceBuilding;
					}
				} else {
					s4 icon = SIDEBAR_ICON_ROW(gMouseClickCoords.y);
					if (icon >= gSidebarIconCount) {
						DebugFatal("HandleGameLoopEvents", "Miscalculation in UI");
					}
					s4 type = player->buildingIcons[gTacticalData.buildingScroll + icon];
					if (type >= 0) {
						GenerateBuildBuildingPickOrder(gSideId, type);
					}
				}
			} else {
				s4 icon = SIDEBAR_ICON_ROW(gMouseClickCoords.y);
				if (icon >= gSidebarIconCount) {
					DebugFatal("HandleGameLoopEvents", "Miscalculation in UI");
				}
				s4 type = player->unitIcons[gTacticalData.unitScroll + icon];
				if (type >= 0) {
					if (IS_SPECIAL_WEAPON(gUnitTemplateAttributes[type].behavior)) {
						bf ready = false;
						for (s4 slot = 0; slot < MAX_BUILDABLE_UNITS; slot++) {
							if (player->fUnitBuildJobs[slot].itemType == type && player->fUnitBuildJobs[slot].progress == kBuildProgressComplete && !player->fUnitBuildJobs[slot].specialOrderPending) {
								ready = true;
								if (gUnitTemplateAttributes[type].behavior == eUnitBehaviorSaboteur || gUnitTemplateAttributes[type].behavior == eUnitBehaviorFremen) {
									player->fUnitBuildJobs[slot].specialOrderPending = true;
								}
							}
						}
						if (ready) {
							if (gUnitTemplateAttributes[type].behavior == eUnitBehaviorOrnithopter) {
								gTacticalData.sidebarActionMode = eSidebarActionOrnithopter;
							} else if (gUnitTemplateAttributes[type].behavior == eUnitBehaviorDeathHand) {
								gTacticalData.sidebarActionMode = eSidebarActionDeathHand;
							} else if (gUnitTemplateAttributes[type].behavior == eUnitBehaviorSaboteur) {
								GenerateSuperWeaponOrder(gSideId, eUnitBehaviorSaboteur, 0, 0);
							} else {
								GenerateSuperWeaponOrder(gSideId, eUnitBehaviorFremen, 0, 0);
							}
						}
					} else {
						GenerateBuildUnitPickOrder(gSideId, type);
					}
				}
			}
		} else {
			if (!gTacticalData.showRadarScores && MOUSE_IN_RADAR(radarMarginX, radarMarginY)) {
				if (IsBuildingWithBehaviorBuilt(gSideId, eBuildingBehaviorOutpost) && player->powerPercent >= 100U && AreAnyUnitsSelected()) {
					s4 radarX = RADAR_TILE_X(radarMarginX);
					s4 radarY = RADAR_TILE_Y(radarMarginY);
					GenerateUnitMoveOrder(gSideId, radarX, radarY);
					PlayUnitResponse(true);
				}
			} else {
				if (gTacticalData.sidebarActionMode == eSidebarActionPlaceBuilding) {
					if (gMousePos.x < gViewportWidth && gMousePos.y > gTabHeight) {
						if (gTacticalData.placementValid) {
							GenerateBuildPlaceBuildingOrder(gSideId, player->fBuildingBuildJob.itemType,
								MOUSE_TILE_X(gMouseClickCoords.x), max(1U, MOUSE_TILE_Y(gMouseClickCoords.y)));
							player->fBuildingBuildJob.specialOrderPending = true;
							gTacticalData.sidebarActionMode = eSidebarActionNone;
						} else {
							QueueHouseSound(HOUSE_SAMPLES("CANTBUILD"), eQueuedSoundAvoidDuplicates, 0, 0);
						}
					}
				} else if (gTacticalData.sidebarActionMode == eSidebarActionRepair) {
					if (gMousePos.x < gViewportWidth && gMousePos.y > gTabHeight) {
						if (GetBuildingOnTile(MOUSE_TILE_X(gMousePos.x), MOUSE_TILE_Y(gMousePos.y), &building, &side, &index)) {
							if (side == gSideId && (gBuildingTemplateAttributes[building->type].flags & BTFLAGS_SELECTABLE) &&
								(s4)building->health < (s4)gBuildingTemplateAttributes[building->type].hitPoints) {
								GenerateBuildingRepairOrder(side, index);
							}
						} else {
							TUnit *target = GetUnitOnTile(MOUSE_WORLD_X(gMousePos.x), MOUSE_WORLD_Y(gMousePos.y), &side, &index, false);
							if (target != NULL && IsBuildingWithBehaviorBuilt(gSideId, eBuildingBehaviorRepair) && side == gSideId &&
								(us4)target->health < (us4)gUnitTemplateAttributes[target->type].hitPoints && !gUnitTemplateAttributes[target->type].isInfantry) {
								QueueSound(gUnitTemplateAttributes[target->type].confirmationSounds[gSideHouseIDs[gSideId]][gGameTicks % 3U], eQueuedSoundRequireEmptyQueue, 0, 0);
								UnitStartColourFlash(target);
								GenerateUnitRepairDefaultOrder(side, index);
							}
						}
					}
				} else if (gTacticalData.sidebarActionMode == eSidebarActionSell) {
					if (gMousePos.x < gViewportWidth && gMousePos.y > gTabHeight &&
						GetBuildingOnTile(MOUSE_TILE_X(gMouseClickCoords.x), MOUSE_TILE_Y(gMouseClickCoords.y), &building, &side, &index)) {
						if (side == gSideId && !(GetSide(side)->objectArray[index].building.flags & BFLAGS_BUILDUPMASK)) {
							GenerateBuildingSellOrder(side, index);
						} else if (!gFullscreen && !gIsNetworkGame && TransferBuildingToSide(side, gSideId, index)) {
							QueueHouseSound(HOUSE_SAMPLES("CAPTURE"), eQueuedSoundAvoidDuplicates, 0, 0);
						}
					}
				} else if (gTacticalData.sidebarActionMode == eSidebarActionOrnithopter) {
					if (gMousePos.x < gViewportWidth && gMousePos.y > gTabHeight) {
						u4 worldX = MOUSE_WORLD_X(gMousePos.x);
						u4 worldY = MOUSE_WORLD_Y(gMousePos.y);
						bf ready = false;
						for (s4 slot = 0; slot < MAX_BUILDABLE_UNITS; slot++) {
							if (player->fUnitBuildJobs[slot].itemType >= 0 && gUnitTemplateAttributes[player->fUnitBuildJobs[slot].itemType].behavior == eUnitBehaviorOrnithopter &&
								player->fUnitBuildJobs[slot].progress == kBuildProgressComplete && !player->fUnitBuildJobs[slot].specialOrderPending) {
								ready = true;
								player->fUnitBuildJobs[slot].specialOrderPending = true;
							}
						}
						if (ready) {
							GenerateSuperWeaponOrder(gSideId, eUnitBehaviorOrnithopter, worldX / kMapTilePixels, worldY / kMapTilePixels);
						}
						gTacticalData.sidebarActionMode = eSidebarActionNone;
					}
				} else if (gTacticalData.sidebarActionMode == eSidebarActionDeathHand) {
					if (gMousePos.x < gViewportWidth && gMousePos.y > gTabHeight) {
						u4 worldX = MOUSE_WORLD_X(gMousePos.x);
						u4 worldY = MOUSE_WORLD_Y(gMousePos.y);
						bf ready = false;
						for (s4 slot = 0; slot < MAX_BUILDABLE_UNITS; slot++) {
							if (player->fUnitBuildJobs[slot].itemType >= 0 && gUnitTemplateAttributes[player->fUnitBuildJobs[slot].itemType].behavior == eUnitBehaviorDeathHand &&
								player->fUnitBuildJobs[slot].progress == kBuildProgressComplete && !player->fUnitBuildJobs[slot].specialOrderPending) {
								ready = true;
								player->fUnitBuildJobs[slot].specialOrderPending = true;
							}
						}
						if (ready) {
							GenerateSuperWeaponOrder(gSideId, eUnitBehaviorDeathHand, worldX / kMapTilePixels, worldY / kMapTilePixels);
						}
						gTacticalData.sidebarActionMode = eSidebarActionNone;
					}
				} else if (gMousePos.x < gViewportWidth && gMousePos.y > gTabHeight) {
					u4 worldX = MOUSE_WORLD_X(gMousePos.x);
					u4 worldY = MOUSE_WORLD_Y(gMousePos.y);
					tileX = worldX / kMapTilePixels;
					tileY = worldY / kMapTilePixels;
					x = tileX;
					flags = gGameMap.map[tileX + gCellRows[tileY]].flags;
					y = tileY;
					bf hidden = false;
					if (gShroudEnabled) {
						hidden = gGameMap.map[tileX + gCellRows[tileY]].shroudIndex % kMapShroudVariantStride == kMapHiddenShroudShape;
					}
					if (!hidden) {
						side = flags & kMapCellSideMask;
						TUnit *target;
						if (side != gSideId && (flags & CFLAGS_ARRIVALBLOCKEDMASK)) {
							target = GetUnitOnTile(worldX, worldY, &side, &index, true);
						} else {
							target = GetUnitOnTile(worldX, worldY, &side, &index, false);
						}
						if (target != NULL && (!(target->flags & UFLAGS_STEALTH) || !gDiplomacy[gSideId][side])) {
							if (side == gSideId && !gKeysHeld[VK_CONTROL]) {
								if (gKeysHeld[VK_SHIFT]) {
									SelectUnit(side, index, true);
									PlayUnitResponse(false);
								} else if (target->selectedGroup && gUnitTemplateAttributes[target->type].behavior == eUnitBehaviorMCV) {
									if (CanDeployHere(x, y)) {
										GenerateUnitDeployOrder(side, index);
									} else {
										QueueHouseSound(HOUSE_SAMPLES("CANTDEPLOY"), eQueuedSoundAvoidDuplicates, 0, 0);
									}
								} else if (target->selectedGroup && gUnitTemplateAttributes[target->type].behavior == eUnitBehaviorDevastator) {
									if (target->state != esDevastatorCountdown) {
										GenerateUnitDeployOrder(side, index);
										PlayUnitResponse(false);
									}
								} else {
									DeployOrSelectUnit(target, side, index, x, y);
								}
							} else if (!gDiplomacy[gSideId][side] && !gKeysHeld[VK_CONTROL]) {
								SelectUnit(side, index, false);
							} else if (AreAnyUnitsSelected()) {
								UnitStartColourFlash(target);
								if (gKeysHeld[VK_MENU] && gUnitTemplateAttributes[target->type].isInfantry && side != gSideId) {
									if (CanAnySelectedUnitCrush() && (flags & CFLAGS_DRIVEABLE)) {
										GenerateUnitMoveOrder(gSideId, x, y);
										PlayUnitResponse(true);
									} else {
										GenerateUnitAttackUnitOrder(gSideId, side, index);
										PlayUnitResponse(true);
									}
								} else {
									GenerateUnitAttackUnitOrder(gSideId, side, index);
									PlayUnitResponse(true);
								}
							} else {
								TBuilding *selected = GetSelectedBuildingWithBarrelArt();
								if (selected != NULL) {
									if (CanBuildingAttackTile(selected, tileX, tileY, false)) {
										UnitStartColourFlash(target);
										GenerateBuildingAttackUnitOrder(gSideId, side, index);
									} else {
										SelectUnit(side, index, false);
									}
								} else {
									SelectUnit(side, index, false);
								}
							}
						} else if (GetBuildingOnTile(x, y, &building, &side, &index)) {
							if (side == gSideId && !gKeysHeld[VK_CONTROL]) {
								if (AreAllSelectedUnitsOfBehavior(eUnitBehaviorHarvester) && gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorRefinery) {
									GenerateUnitDockOrder(gSideId, index);
									PlayUnitResponse(true);
									BuildingStartColourFlash(building);
								} else if (AreAnyUnitsSelected() && gBuildingTemplateAttributes[building->type].behavior == eBuildingBehaviorRepair &&
									AreAnySelectedUnitsNonInfantry()) {
									GenerateUnitRepairOrder(gSideId, index);
									PlayUnitResponse(true);
									BuildingStartColourFlash(building);
								} else if (gBuildingTemplateAttributes[building->type].flags & BTFLAGS_SELECTABLE) {
									if (building->selected && side == gSideId) {
										if (CanChoosePrimaryBuilding(building->type) && !(building->flags & BFLAGS_PRIMARY)) {
											GenerateSetPrimaryOrder(gSideId);
											QueueHouseSound(HOUSE_SAMPLES("PRIMARY"), eQueuedSoundRequireEmptyQueue, 0, 0);
										}
									} else {
										SelectBuilding(side, index);
									}
								}
							} else if (!gDiplomacy[gSideId][side] && !gKeysHeld[VK_CONTROL]) {
								SelectBuildingOnTile(building, side, index);
							} else {
								TBuilding *selected = GetSelectedBuildingWithBarrelArt();
								if (selected != NULL) {
									if (IsBuildingInRange(selected, building)) {
										BuildingStartColourFlash(building);
										GenerateBuildingAttackBuildingOrder(gSideId, side, index);
									} else {
										SelectBuildingOnTile(building, side, index);
									}
								} else if (AreAnyUnitsSelected()) {
									if (side != gSideId || AreAnySelectedUnitsArmed()) {
										if (AreAllSelectedUnitsOfBehavior(eUnitBehaviorSaboteur)) {
											if (building->flags & BFLAGS_SELECTABLE) {
												BuildingStartColourFlash(building);
												GenerateUnitAttackBuildingOrder(gSideId, side, index);
												PlayUnitResponse(true);
											}
										} else if (AreAllSelectedUnitsOfBehavior(eUnitBehaviorEngineer)) {
											if (building->flags & BFLAGS_CAPTURABLE) {
												BuildingStartColourFlash(building);
												GenerateUnitAttackBuildingOrder(gSideId, side, index);
												PlayUnitResponse(true);
											}
										} else {
											BuildingStartColourFlash(building);
											GenerateUnitAttackBuildingOrder(gSideId, side, index);
											PlayUnitResponse(true);
										}
									}
								} else {
									SelectBuildingOnTile(building, side, index);
								}
							}
						} else if (gKeysHeld[VK_CONTROL]) {
							if (AreAnySelectedUnitsArmed()) {
								GenerateUnitAttackTileOrder(gSideId, x, y);
								AddOverlayExplosion(worldX, worldY);
								PlayUnitResponse(true);
							}
						} else if (AreAnyUnitsSelected()) {
							GenerateUnitMoveOrder(gSideId, x, y);
							AddOverlayExplosion(worldX, worldY);
							PlayUnitResponse(true);
						}
					} else if (AreAnyUnitsSelected()) {
						GenerateUnitMoveOrder(gSideId, x, y);
						AddOverlayExplosion(worldX, worldY);
						PlayUnitResponse(true);
					}
				}
			}
		}
		gMouseLeftReleasePending = 0;
		gTacticalData.draggingBandBox = false;
	}
	if (gUIMgr->fReplacementMode) {
		return;
	}
#if DUNE_PATCH > 102
	if (gKeyPressPending['D'] && gIsNetworkGame && gGameType == GameTypeInternet && gTournamentGame) {
		TModelOrderData order;
		order.timing = gGameTicks + gGameTicksLatency;
		order.indexCount = 0;
		order.packetType = eModelPacketOrder;
		if (!gLocalDrawOffered && !gRemoteDrawOffered) {
			order.type = eModelGameplayOrderDrawOffer;
			order.side = gSideId;
			order.state = 1;
			SubmitModelOrder(&order);
		} else if (!gLocalDrawOffered && gRemoteDrawOffered) {
			order.type = eModelGameplayOrderDrawAccept;
			order.side = gSideId;
			SubmitModelOrder(&order);
		} else if (gLocalDrawOffered && !gRemoteDrawOffered) {
			order.type = eModelGameplayOrderDrawOffer;
			order.side = gSideId;
			order.state = 0;
			SubmitModelOrder(&order);
		}
		gKeyPressPending['D'] = false;
	}
#endif
	if (gKeyPressPending['S']) {
		GenerateStopOrders(gSideId);
		gKeyPressPending['S'] = false;
	}
	if (gKeyPressPending['A']) {
		if (gIsNetworkGame) {
			GenerateAllianceOrder(gSideId);
		}
		gKeyPressPending['A'] = false;
	}
	if (gKeyPressPending['X']) {
		GenerateUnitScatterOrder(gSideId);
		gKeyPressPending['X'] = false;
	}
	if (gKeyPressPending['P']) {
		GenerateSetPrimaryOrder(gSideId);
		gKeyPressPending['P'] = false;
	}
	if (gKeyPressPending['G']) {
		if (AreAnySelectedUnitsArmed()) {
			GenerateUnitGuardOrder(gSideId);
			QueueHouseSound(HOUSE_SAMPLES("GUARDING"), eQueuedSoundRequireEmptyQueue, 0, 0);
		}
		gKeyPressPending['G'] = false;
	}
	if (gKeyPressPending['R']) {
		if (AreAnyUnitsSelected() && player->FindBestBasePosition(&x, &y)) {
			GenerateUnitRetreatOrder(gSideId, x, y);
			QueueHouseSound(HOUSE_SAMPLES("RETREAT"), eQueuedSoundRequireEmptyQueue, 0, 0);
		}
		gKeyPressPending['R'] = false;
	}
	if (gKeyPressPending['H']) {
		GetSide(gSideId)->GetBattleFieldPos(&gViewportX, &gViewportY, true);
		gKeyPressPending['H'] = false;
	}
	if (gKeyPressPending['E']) {
		s4 x = gViewportX;
		s4 y = gViewportY;
		DragSelect(x, y, x + gViewportWidth, y + gViewportHeight);
		gKeyPressPending['E'] = false;
	}
	if (gKeyPressPending['N']) {
		SelectNextUnit();
		CenterViewportOnCurrentUnit(gSideId, &gViewportX, &gViewportY);
		gKeyPressPending['N'] = false;
	}
	if (gKeyPressPending['T']) {
		gTacticalData.sidebarActionMode = eSidebarActionRepair;
		gKeyPressPending['T'] = false;
	}
	if (gKeyPressPending['Y']) {
		gTacticalData.sidebarActionMode = eSidebarActionSell;
		gKeyPressPending['Y'] = false;
	}
	if (gKeyPressPending[VK_HOME]) {
		if (!CenterViewportOnCurrentUnit(gSideId, &gViewportX, &gViewportY)) {
			CenterViewportOnCurrentBuilding(gSideId, &gViewportX, &gViewportY);
		}
		gKeyPressPending[VK_HOME] = false;
	}
	for (s4 presetKey = VK_F9; presetKey <= VK_F12; presetKey++) {
		if (gKeysHeld[presetKey]) {
			if (gKeysHeld[VK_CONTROL]) {
				gTacticalData.viewportPresets[presetKey - VK_F9].x = gViewportX;
				gTacticalData.viewportPresets[presetKey - VK_F9].y = gViewportY;
			} else {
				gViewportX = gTacticalData.viewportPresets[presetKey - VK_F9].x;
				gViewportY = gTacticalData.viewportPresets[presetKey - VK_F9].y;
			}
		}
	}
	for (s4 groupKey = '0'; groupKey < '0' + 10; groupKey++) {
		u1 group = groupKey - '0';
		if (gKeysHeld[groupKey]) {
			if (gKeysHeld[VK_CONTROL]) {
				AssignSelectedUnitGroup(groupKey - '0');
			} else if (gKeysHeld[VK_MENU]) {
				if (GetSide(gSideId)->SelectUnitGroup(groupKey - '0', true)) {
					if (!gMainGroupKeyLatches[group]) {
						PlayUnitResponse(false);
						gMainGroupKeyLatches[group] = 1;
					}
					GetSide(gSideId)->GetUnitGroupViewport(groupKey - '0', &gViewportX, &gViewportY);
				}
			} else if (gKeysHeld[VK_SHIFT]) {
				if (GetSide(gSideId)->SelectUnitGroup(groupKey - '0', false) && gMainGroupKeyLatches[group]) {
					/// #BUG SHIFT needs an already latched group key, so the first press can skip the response and selection cleanup.
					gMainGroupKeyLatches[group] = 1;
					PlayUnitResponse(false);
					for (side = 0; side < gSidesToProcess; side++) {
						if (side != gSideId) {
							GetSide(side)->ClearUnitSelection();
							GetSide(side)->ClearBuildingSelection();
						}
					}
				}
			} else if (GetSide(gSideId)->SelectUnitGroup(groupKey - '0', true) && !gMainGroupKeyLatches[group]) {
				gMainGroupKeyLatches[group] = 1;
				PlayUnitResponse(false);
				for (side = 0; side < gSidesToProcess; side++) {
					if (side != gSideId) {
						GetSide(side)->ClearUnitSelection();
						GetSide(side)->ClearBuildingSelection();
					}
				}
			}
		} else {
			gMainGroupKeyLatches[group] = 0;
		}
	}
	if (gIsNetworkGame) {
		if (!gUIMgr->fReplacementMode && !gDebugOn && !gLose) {
			bf requested = false;
			u1 active = GetActivePlayerCount();
			u1 recipient = 0;
			for (s4 key = VK_F1; key <= VK_F5; key++) {
				if (gKeyPressPending[key] && key - VK_F1 < active - 1) {
					gKeyPressPending[key] = false;
					recipient = key - VK_F1;
					requested = true;
				}
			}
			if (requested) {
				bf found = false;
				u1 ordinal = recipient;
				/// #BUG Chat skips players in high slots when there are gaps in the active player list.
				for (u1 chatSide = 0; chatSide < active; chatSide++) {
					if (gOrderQueue[chatSide].playerActive && gSideId != chatSide) {
						if (ordinal == 0) {
							recipient = chatSide;
							found = true;
							break;
						}
						ordinal--;
					}
				}
				if (found) {
					strcpy(gSendingToPlayer, gScorePlayerNames[recipient]);
					strcat(gSendingToPlayer, " : ");
					gMainMessageRecipient = gOrderQueue[recipient].playerID;
					gUIMgr->ReplaceWithOne("GAMEMESSAGE", gBackBuf);
				}
			}
		}
	}
	if (gKeyPressPending[VK_F7]) {
		if (gIsNetworkGame && gGameType == GameTypeInternet && !gUIMgr->fReplacementMode && IsIngameInternetGame()) {
			if (strlen(gPageUser)) {
				gUIMgr->ReplaceWithOne("PAGE_INGAME", gBackBuf);
			} else {
				QueueTextMessage("NoOneToPage");
			}
		}
		gKeyPressPending[VK_F7] = false;
	}
	if (gKeyPressPending[VK_F8]) {
		if (gIsNetworkGame && gGameType == GameTypeInternet) {
			SetAllowPageUser(!gAllowPageUser);
			if (gAllowPageUser) {
				QueueTextMessage("InPageOnState");
			} else {
				QueueTextMessage("InPageOffState");
			}
		}
		gKeyPressPending[VK_F8] = false;
	}
	if (gKeyPressPending[VK_F6]) {
		if (gIsNetworkGame && !gUIMgr->fReplacementMode) {
			strcpy(gSendingToPlayer, GetTextString(GetTextID("ToAll"), true));
			gMainMessageRecipient = 0;
			gUIMgr->ReplaceWithOne("GAMEMESSAGE", gBackBuf);
		}
		gKeyPressPending[VK_F6] = false;
	}
}

// 0x00446690
void DoScreenShake(void)
{
	if (gScreenShakes) {
		if (--gScreenShakes) {
#line SOURCE_LINE(3839, 3920, 3920) SOURCE_FILE(main.cpp)
			gScreenShakeOffset = Random(__FILE__, __LINE__) % 5U - 2;
#line 1906 SOURCE_FILE(main.cpp)
		} else {
			gScreenShakeOffset = 0;
		}
	}
}

// 0x004466E0
void UpdateSpecialUnitProduction(void)
{
	for (u4 side = 0; side < gSidesToProcess; side++) {
		TSide *player = GetSide(side);
		for (u4 index = 0; index < player->unitIconCount; index++) {
			s4 type = player->unitIcons[index];
			if (type != -1) {
				if (IS_SPECIAL_WEAPON(gUnitTemplateAttributes[type].behavior)) {
					ModelUnitPick(side, type);
				}
			}
		}
	}
}

// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x8003E8A0
bf IsBuildingWithGroupBuilt(u1 side, u1 group)
{
	for (TObject *buildingObject = GetSide(side)->buildingHead; buildingObject; buildingObject = buildingObject->next) {
		if (gBuildingTemplateAttributes[buildingObject->building.type].logicalGroup == group) return true;
	}
	return false;
}

// 0x00446760
bf HasUpgradeableBuildingIcon(u1 side)
{
	TSide *player = GetSide(side);
	s4 type;
	for (s4 icon = 0; icon < kUpgradeSlotCount; icon++) {
		type = player->upgradeTypes[icon];
		if (type != -1) {
			if (type >= kMaxAllowableBuildingTypes || type < 0) {
				DebugFatal("Side.cpp", "UpgradeIconData too big %d / %d\n", type, kMaxAllowableBuildingTypes);
			}
			/// #BUG The local side can decide upgrade eligibility for a different player.
			if (CanBuildingBeUpgraded(gSideId, gBuildingTemplateAttributes[player->upgradeTypes[icon]].logicalGroup)) {
				return true;
			}
		}
	}
	return false;
}

// 0x004467E0
void DoIconBuild(void)
{
	TSide *player;
	for (u4 side = 0; side < gSidesToProcess; side++) {
		player = GetSide(side);
		if (player->fBuildingBuildJob.itemType >= 0 && player->fBuildingBuildJob.progress < kBuildProgressComplete && !player->fBuildingBuildJob.onHold) {
			u4 production = GetBuildingProductionRate((u1)side);
			u4 rate = gBuildingTemplateAttributes[player->fBuildingBuildJob.itemType].productionRates[0] * production / 100U;
			u4 cost = GetBuildingCost(player->fBuildingBuildJob.itemType, 0, side);
			float increment = cost * (rate * kBuildProgressFraction);
			u4 charge = (u4)(player->fBuildingBuildJob.accruedCost + increment) - player->fBuildingBuildJob.paidCost;
			if (player->fBuildingBuildJob.progress + rate >= kBuildProgressComplete) {
				charge = cost - player->fBuildingBuildJob.paidCost;
			}
			if (player->SpendMoney(charge, "DoIconBuild(BuildingBuilt)")) {
				player->fBuildingBuildJob.accruedCost += increment;
				player->fBuildingBuildJob.paidCost += charge;
				player->fBuildingBuildJob.previousProgress = player->fBuildingBuildJob.progress;
				player->fBuildingBuildJob.progress += rate;
				if (player->fBuildingBuildJob.progress >= kBuildProgressComplete) {
					player->fBuildingBuildJob.progress = kBuildProgressComplete;
					if (side == gSideId) {
						QueueHouseSound(HOUSE_SAMPLES("BUILDREADY"), eQueuedSoundAvoidDuplicates, 0, 0);
					}
				}
			}
		}

		for (s4 slot = 0; slot < MAX_BUILDABLE_UNITS; slot++) {
			if (player->fUnitBuildJobs[slot].itemType >= 0) {
				u1 entryX, entryY, exitX, exitY;
				TBuilding *arrival = FindUnitArrivalBuilding(player->fUnitBuildJobs[slot].itemType, side, &entryX, &entryY, &exitX, &exitY, false);
				if (arrival != NULL) {
					if (!player->fUnitBuildJobs[slot].onHold && player->fUnitBuildJobs[slot].progress < kBuildProgressComplete) {
						if (gUnitTemplateAttributes[player->fUnitBuildJobs[slot].itemType].behavior != eUnitBehaviorDeathHand) {
							arrival->flags |= BFLAGS_ANIMATIONLOOPING;
						}
						u4 amount = GetUnitProductionRate(player->fUnitBuildJobs[slot].itemType, side);
						u4 rate = gUnitTemplateAttributes[player->fUnitBuildJobs[slot].itemType].productionRate * amount / 100U;
						u4 cost = GetUnitCost(player->fUnitBuildJobs[slot].itemType, side);
						float increment = cost * (rate * kBuildProgressFraction);
						amount = (u4)(player->fUnitBuildJobs[slot].accruedCost + increment) - player->fUnitBuildJobs[slot].paidCost;
						if (player->fUnitBuildJobs[slot].progress + rate >= kBuildProgressComplete) {
							amount = cost - player->fUnitBuildJobs[slot].paidCost;
						}
						if (player->SpendMoney(amount, "DoIconBuild(UnitBuilt)")) {
							player->fUnitBuildJobs[slot].accruedCost += increment;
							player->fUnitBuildJobs[slot].paidCost += amount;
							player->fUnitBuildJobs[slot].previousProgress = player->fUnitBuildJobs[slot].progress;
							player->fUnitBuildJobs[slot].progress += rate;
							if (player->fUnitBuildJobs[slot].progress >= kBuildProgressComplete) {
								player->fUnitBuildJobs[slot].progress = kBuildProgressComplete;
								if (gUnitTemplateAttributes[player->fUnitBuildJobs[slot].itemType].behavior == eUnitBehaviorOrnithopter) {
									if (side == gSideId) {
										QueueTextMessage("AirStrikeReady");
									}
								} else if (gUnitTemplateAttributes[player->fUnitBuildJobs[slot].itemType].behavior == eUnitBehaviorSaboteur) {
									if (side == gSideId) {
										QueueTextMessage("SaboteurReady");
									}
								} else if (gUnitTemplateAttributes[player->fUnitBuildJobs[slot].itemType].behavior == eUnitBehaviorFremen) {
									if (side == gSideId) {
										QueueTextMessage("FremenReady");
									}
								} else if (gUnitTemplateAttributes[player->fUnitBuildJobs[slot].itemType].behavior == eUnitBehaviorDeathHand) {
									if (side == gSideId) {
										QueueHouseSound(HOUSE_SAMPLES("DEATHREADY"), eQueuedSoundAvoidDuplicates, 0, 0);
									}
								} else {
									if (FindUnitArrivalBuilding(player->fUnitBuildJobs[slot].itemType, side, &entryX, &entryY, &exitX, &exitY, true) != NULL) {
										ModelAddUnit(side, player->fUnitBuildJobs[slot].itemType, entryX, entryY, exitX, exitY, 0, 0);
										player->fUnitBuildJobs[slot].itemType = -1;
										if (side == gSideId) {
											QueueHouseSound(HOUSE_SAMPLES("UNITREADY"), eQueuedSoundAvoidDuplicates, 0, 0);
										}
									}
									arrival->flags &= ~BFLAGS_ANIMATIONLOOPING;
								}
							}
						}
					} else if (!player->fUnitBuildJobs[slot].onHold && player->fUnitBuildJobs[slot].progress == kBuildProgressComplete) {
						if (gUnitTemplateAttributes[player->fUnitBuildJobs[slot].itemType].behavior != eUnitBehaviorOrnithopter && gUnitTemplateAttributes[player->fUnitBuildJobs[slot].itemType].behavior != eUnitBehaviorSaboteur && gUnitTemplateAttributes[player->fUnitBuildJobs[slot].itemType].behavior != eUnitBehaviorFremen && gUnitTemplateAttributes[player->fUnitBuildJobs[slot].itemType].behavior != eUnitBehaviorDeathHand) {
							if (FindUnitArrivalBuilding(player->fUnitBuildJobs[slot].itemType, side, &entryX, &entryY, &exitX, &exitY, true) != NULL) {
								ModelAddUnit(side, player->fUnitBuildJobs[slot].itemType, entryX, entryY, exitX, exitY, 0, 0);
								player->fUnitBuildJobs[slot].itemType = -1;
								if (side == gSideId) {
									QueueHouseSound(HOUSE_SAMPLES("UNITREADY"), eQueuedSoundAvoidDuplicates, 0, 0);
								}
							}
						}
					} else {
						arrival->flags &= ~BFLAGS_ANIMATIONLOOPING;
					}
				} else {
					player->fUnitBuildJobs[slot].itemType = -1;
				}
			}
		}

		if (player->fUpgradeBuildJob.itemType >= 0) {
			u4 group = gBuildingTemplateAttributes[player->fUpgradeBuildJob.itemType].logicalGroup;
			if (player->buildingCounts[group] == 0) {
				u4 cost = GetBuildingCost(player->fUpgradeBuildJob.itemType, player->buildingUpgradeLevels[group] + 1, side);
				player->AddCashDrip(cost * player->fUpgradeBuildJob.progress / kBuildProgressComplete);
				player->fUpgradeBuildJob.itemType = -1;
			} else if (player->fUpgradeBuildJob.progress < kBuildProgressComplete && !player->fUpgradeBuildJob.onHold) {
				u4 upgradeGroup = gBuildingTemplateAttributes[player->fUpgradeBuildJob.itemType].logicalGroup;
				u4 level = player->buildingUpgradeLevels[upgradeGroup];
				u4 rate = gBuildingTemplateAttributes[player->MyVersionOfBuilding(group, false)].productionRates[level + 1];
				u4 cost = GetBuildingCost(player->MyVersionOfBuilding(group, false), level + 1, side);
				float increment = cost * (rate * kBuildProgressFraction);
				u4 charge = (u4)(player->fUpgradeBuildJob.accruedCost + increment) - player->fUpgradeBuildJob.paidCost;
				if (player->fUpgradeBuildJob.progress + rate >= kBuildProgressComplete) {
					charge = cost - player->fUpgradeBuildJob.paidCost;
				}
				if (player->SpendMoney(charge, "DoIconBuild(BuildingUpgraded)")) {
					player->fUpgradeBuildJob.accruedCost += increment;
					player->fUpgradeBuildJob.paidCost += (u2)charge;
					player->fUpgradeBuildJob.previousProgress = player->fUpgradeBuildJob.progress;
					player->fUpgradeBuildJob.progress += rate;
					if (player->fUpgradeBuildJob.progress >= kBuildProgressComplete) {
						player->buildingUpgradeLevels[upgradeGroup]++;
						player->fUpgradeBuildJob.itemType = -1;
						player->RecalcBuildings();
					}
				}
			}
		}
	}

	player = GetSide(gSideId);
	if (player->unitIconCount > player->fPreviousUnitIconCount || player->buildingIconCount > player->fPreviousBuildingIconCount) {
		QueueHouseSound(HOUSE_SAMPLES("NEWOPTIONS"), eQueuedSoundAvoidDuplicates, 0, 0);
	}
	player->fPreviousUnitIconCount = player->unitIconCount;
	player->fPreviousBuildingIconCount = player->buildingIconCount;
	if (player->powerPercent < 100 && player->powerProduced > 0) {
		QueueHouseSound(HOUSE_SAMPLES("LOWPOWER"), eQueuedSoundAvoidDuplicates, kBuildWarningRepeatTicks, 0);
	}
	if (player->spiceReal + 100U > player->spiceCapacity && player->buildingCounts[gTemplateGroupIDs.refinery] != 0) {
		QueueHouseSound(HOUSE_SAMPLES("SILOSNEEDED"), eQueuedSoundAvoidDuplicates, kBuildWarningRepeatTicks, 0);
	}
	if (player->GetRealMoney() == 0) {
		if (!gTacticalData.lowMoneyWarningLatched) {
			gTacticalData.lowMoneyWarningLatched = true;
			QueueHouseSound(HOUSE_SAMPLES("LOWMONEY"), eQueuedSoundAvoidDuplicates, kBuildWarningRepeatTicks, 0);
		}
	} else if ((u4)player->GetRealMoney() >= 100) {
		gTacticalData.lowMoneyWarningLatched = false;
	}
}

// 0x004470A0
void SetModelLatency(void)
{
	bf done = false;
	bf cdOK = true;
	gModelLatencyFailed = false;
	DebugLog("Starting Set Model Latency\n", 0);
	FlushDebugLog();
	gMultiplayerConnectState = eMultiplayerConnectWaiting;
	u4 connectedSeed = 0;
	gLastDirectPlayPlayerID = 0;
	gDeadOrderCount = 0;
	InitOrder();
#if DUNE_PATCH <= 102
	gLimitedModelRate = 0;
	gModelAIProcessingCount = 0;
#endif
	UpdateModelPulseSchedule();
	u4 seed = GetRandomSeed();
	TModelOrderData connectOrder;
	TModelOrderData optionsOrder;
	TModelOrderData countOrder;
	ch buffer[200];

	if (gGameType == GameTypeSkirmish) {
		cdOK = DoCDCheck();
	} else if (gIsNetworkGame) {
		gUIMgr->ReplaceWithOne("FOUND_PLAYERS", gBackBuf);
		CInterface *menu = gUIMgr->FindMenu("FOUND_PLAYERS");
		CTextBox *connecting = gUIMgr->FindTextBox("mp_connecting", menu);
		if (connecting != NULL) {
			sprintf(buffer, GetTextString(GetTextID("ConnectingPlayers"), true), gTotalPlayers);
			connecting->SetfText(buffer);
		}
		CTextBox *found = NULL;
		if (gWigNet->fHostSession) {
			menu = gUIMgr->FindMenu("FOUND_PLAYERS");
			found = gUIMgr->FindTextBox("mp_found", menu);
			if (found != NULL) {
				sprintf(buffer, GetTextString(GetTextID("FoundPlayers"), true), 1);
				found->SetfText(buffer);
			}
		}
		menu = gUIMgr->FindMenu("FOUND_PLAYERS");
		CTextBox *countdown = gUIMgr->FindTextBox("mp_countdown", menu);
		gOrderQueue[0].playerActive = true;
		gOrderQueue[0].networkParticipant = true;
		u4 started = GetNetTicks();
		if (!gWigNet->fHostSession) {
			connectOrder.timing = gGameTicks;
			connectOrder.side = gNetPlayerSide;
			s4 received = 0;
			s4 expected = -1;
			gMultiplayerConnectState = eMultiplayerConnectClient;
			connectOrder.type = eMainConnectionPacketPlayer;
			connectOrder.parameter1C = gNetPlayerColour;
			connectOrder.parameter1E = gNetPlayerHandicap;
			if (gGameType == GameTypeInternet) {
				strcpy((ch *)connectOrder.indices, gLoginName);
			} else {
				strcpy((ch *)connectOrder.indices, gNetPlayerName);
			}
			connectOrder.indexCount = (strlen((ch *)connectOrder.indices) >> 1) + 1;
			connectOrder.packetType = eModelPacketOrder;
			SendOrderPacketTo(&connectOrder, gLastDirectPlayPlayerID);
			while (!done) {
				TModelReceivedMessage *message = RemoveFromNetMessageQueue();
				if (message != NULL) {
					TModelOrderData *order = message->packet;
					if (order->packetType == eModelPacketOrder) {
						order->senderID = message->senderID;
						u1 type = order->type;
						if (type == eMainConnectionPacketCISML) {
							DebugLog("CISML\n", 0);
							FlushDebugLog();
						} else if (type == eMainConnectionPacketGameOptions) {
							DebugLog("SGO\n", 0);
							FlushDebugLog();
							gNetStartingCredits = order->state;
							gNetAIPlayers = order->parameter1A;
							gNetWorms = order->parameter1C;
							gNetCrates = order->parameter1E;
							gNetUnitCount = order->targetIndex;
							received++;
							gNetTechLevel = order->targetSide;
							SetNetworkMap((ch *)order->indices);
						} else if (type == eMainConnectionPacketSideInfo) {
							DebugLog("SCI\n", 0);
							FlushDebugLog();
							received++;
							gOrderQueue[order->side].playerActive = true;
							gOrderQueue[order->side].networkParticipant = true;
							gOrderQueue[order->side].houseId = order->parameter1A;
							gOrderQueue[order->side].colourId = order->parameter1C;
							gOrderQueue[order->side].handicap = order->parameter1E;
							/// #BUG An unterminated player name can make strcpy read beyond the received order.
							strcpy(gScorePlayerNames[order->side], (ch *)order->indices);
							switch (gOrderQueue[order->side].houseId) {
							case eSideHouseAtreides:
								gSideHouseIDs[order->side] = eSideHouseAtreides;
								break;
							case eSideHouseHarkonnen:
								gSideHouseIDs[order->side] = eSideHouseHarkonnen;
								break;
							case eSideHouseOrdos:
								gSideHouseIDs[order->side] = eSideHouseOrdos;
								break;
							}
						} else if (type == eMainConnectionPacketStart) {
							DebugLog("CCSM\n", 0);
							FlushDebugLog();
							gTotalPlayers = order->state;
							expected = gTotalPlayers + 2;
							gOrderQueue[0].houseId = order->parameter1A;
							gOrderQueue[0].colourId = order->parameter1C;
							gOrderQueue[0].handicap = order->parameter1E;
							received++;
							switch (gOrderQueue[0].houseId) {
							case eSideHouseAtreides:
								gSideHouseIDs[0] = eSideHouseAtreides;
								break;
							case eSideHouseHarkonnen:
								gSideHouseIDs[0] = eSideHouseHarkonnen;
								break;
							case eSideHouseOrdos:
								gSideHouseIDs[0] = eSideHouseOrdos;
								break;
							}
							connectedSeed = order->timing;
							gLimitedModelPct = order->targetSide;
							srand(order->timing);
							u4 *playerIDs = (u4 *)order->indices;
							for (u1 player = 0; player < gTotalPlayers; player++) {
								gOrderQueue[player].playerID = playerIDs[player];
							}
						} else if (type == eMainConnectionPacketSideAssignment) {
							received++;
							DebugLog("SCM\n", 0);
							FlushDebugLog();
							if (!gPlaybackGame) {
								gSideId = order->side;
							}
							gSpawnLocationIndex = order->targetSide;
							gOrderQueue[gSideId].playerActive = true;
							gOrderQueue[gSideId].networkParticipant = true;
							gOrderQueue[gSideId].houseId = gNetPlayerSide;
							gOrderQueue[gSideId].colourId = gNetPlayerColour;
							gOrderQueue[gSideId].handicap = gNetPlayerHandicap;
							gLastDirectPlayPlayerID = order->senderID;
							switch (gOrderQueue[gSideId].houseId) {
							case eSideHouseAtreides:
								gSideHouseIDs[gSideId] = eSideHouseAtreides;
								break;
							case eSideHouseHarkonnen:
								gSideHouseIDs[gSideId] = eSideHouseHarkonnen;
								break;
							case eSideHouseOrdos:
								gSideHouseIDs[gSideId] = eSideHouseOrdos;
								break;
							default:
								DebugFatal("SetModelLatency()", "Invalid house %d for my side %d", gOrderQueue[gSideId].houseId, gSideId);
								break;
							}
							strcpy(gScorePlayerNames[0], (ch *)order->indices);
							if (gGameType == GameTypeInternet) {
								strcpy(gScorePlayerNames[gSideId], gLoginName);
							} else {
								strcpy(gScorePlayerNames[gSideId], gNetPlayerName);
							}
						} else {
							DebugLog("Replacing Order With Invalid Type\n", 0);
							AddToNetMessageQueue(message);
						}
						if (received == expected) {
							done = true;
						}
					}
				}
				double elapsed = GetNetTicks() - (double)started;
				if (elapsed > gModelInitialConnectTimeoutMs) {
					gModelLatencyFailed = true;
					gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "NO_FIND_PLAYERS", 0);
					gUIMgr->DoPendingMenu();
					while (gUIMgr->FindMenu("NO_FIND_PLAYERS")) {
						GameCallback(true);
					}
					gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "ABORT_MP_GAME", 0);
					gGameCDCheck = false;
					memset(gSideHouseIDs, 0, sizeof(gSideHouseIDs));
					gGameState = GameStateBriefing;
					gSideHouseIDs[gSideId] = gNetPlayerSide;
					return;
				}
				if (countdown != NULL) {
					s4 seconds = (gModelInitialConnectTimeoutMs + started - GetTickCount()) / 1000;
					if (seconds < 0 || seconds > 60) {
						seconds = 0;
					}
					sprintf(buffer, GetTextString(GetTextID("MPCountdown"), true), seconds);
					countdown->SetfText(buffer);
				}
				CallBack(true);
			}

		} else {
			cdOK = DoCDCheck();
			gMultiplayerConnectState = eMultiplayerConnectHost;
			gLastDirectPlayPlayerID = gWigNet->DPlayerID;
			gOrderQueue[0].playerID = gLastDirectPlayPlayerID;
			gOrderQueue[0].houseId = gNetPlayerSide;
			gSideId = 0;
			gOrderQueue[0].colourId = gNetPlayerColour;
			gOrderQueue[0].handicap = gNetPlayerHandicap;
			switch (gNetPlayerSide) {
			case eSideHouseAtreides:
				gSideHouseIDs[0] = eSideHouseAtreides;
				break;
			case eSideHouseHarkonnen:
				gSideHouseIDs[0] = eSideHouseHarkonnen;
				break;
			case eSideHouseOrdos:
				gSideHouseIDs[0] = eSideHouseOrdos;
				break;
			default:
				DebugFatal("SetModelLatency()", "Invalid house %d for Host side %d", gNetPlayerSide, 0);
				break;
			}
			if (gGameType == GameTypeInternet) {
				strcpy(gScorePlayerNames[0], gLoginName);
			} else {
				strcpy(gScorePlayerNames[0], gNetPlayerName);
			}
			gSpawnLocationIndex = 0;
			TModelOrderData *order;
			while (!done) {
				TModelReceivedMessage *message = RemoveFromNetMessageQueue();
				if (message != NULL || gConnectedPlayers == gTotalPlayers) {
					if (gConnectedPlayers == gTotalPlayers || message->packet->packetType == eModelPacketOrder) {
						if (gConnectedPlayers != gTotalPlayers) {
							order = message->packet;
							order->senderID = message->senderID;
						}
						if (gConnectedPlayers == gTotalPlayers || order->type == eMainConnectionPacketPlayer) {
							if (gConnectedPlayers != gTotalPlayers) {
								TModelOrderData sideOrder;
								gConnectedPlayers++;
								sideOrder.side = gNextConnectedSide;
								sideOrder.type = eMainConnectionPacketSideAssignment;
								sideOrder.packetType = eModelPacketOrder;
								gOrderQueue[gNextConnectedSide].playerActive = true;
								gOrderQueue[gNextConnectedSide].networkParticipant = true;
								gOrderQueue[gNextConnectedSide].playerID = order->senderID;
								gOrderQueue[gNextConnectedSide].houseId = order->side;
								gOrderQueue[gNextConnectedSide].colourId = order->parameter1C;
								gOrderQueue[gNextConnectedSide].handicap = order->parameter1E;
								switch (gOrderQueue[gNextConnectedSide].houseId) {
								case eSideHouseAtreides:
									gSideHouseIDs[gNextConnectedSide] = eSideHouseAtreides;
									break;
								case eSideHouseHarkonnen:
									gSideHouseIDs[gNextConnectedSide] = eSideHouseHarkonnen;
									break;
								case eSideHouseOrdos:
									gSideHouseIDs[gNextConnectedSide] = eSideHouseOrdos;
									break;
								}
								sideOrder.targetSide = 0;
								strcpy(gScorePlayerNames[gNextConnectedSide], (ch *)order->indices);
								gSpawnLocationIndex = 0;
								gNextConnectedSide++;
								if (gGameType == GameTypeInternet) {
									strcpy((ch *)sideOrder.indices, gLoginName);
								} else {
									strcpy((ch *)sideOrder.indices, gNetPlayerName);
								}
								sideOrder.indexCount = (strlen((ch *)sideOrder.indices) >> 1) + 1;
								SendOrderPacketTo(&sideOrder, order->senderID);
								countOrder.type = eMainConnectionPacketPlayerCount;
								countOrder.state = gConnectedPlayers;
								countOrder.indexCount = 0;
								BroadcastOrderPacket(&countOrder);
							}
							if (gConnectedPlayers == gTotalPlayers) {
								DebugLog("Got Them All, Sending Start Message\n", 0);
								FlushDebugLog();
								for (u4 player = 1; player < gTotalPlayers; player++) {
									optionsOrder.type = eMainConnectionPacketSideInfo;
									optionsOrder.parameter1A = gOrderQueue[player].houseId;
									optionsOrder.parameter1C = gOrderQueue[player].colourId;
									optionsOrder.parameter1E = gOrderQueue[player].handicap;
									optionsOrder.side = player;
									strcpy((ch *)optionsOrder.indices, gScorePlayerNames[player]);
									optionsOrder.indexCount = (strlen((ch *)optionsOrder.indices) >> 1) + 1;
									BroadcastOrderPacket(&optionsOrder);
								}
								optionsOrder.state = gNetStartingCredits;
								optionsOrder.parameter1A = gNetAIPlayers;
								optionsOrder.parameter1C = gNetWorms;
								optionsOrder.parameter1E = gNetCrates;
								optionsOrder.targetIndex = gNetUnitCount;
								optionsOrder.type = eMainConnectionPacketGameOptions;
								optionsOrder.targetSide = gNetTechLevel;
								strcpy((ch *)optionsOrder.indices, gNetMap);
								optionsOrder.indexCount = (strlen((ch *)optionsOrder.indices) >> 1) + 1;
								BroadcastOrderPacket(&optionsOrder);
								u4 startSeed = gPlaybackGame ? seed : clock();
								connectOrder.parameter1A = gNetPlayerSide;
								connectOrder.state = gTotalPlayers;
								connectOrder.parameter1C = gNetPlayerColour;
								connectOrder.parameter1E = gNetPlayerHandicap;
								connectOrder.timing = startSeed;
								connectOrder.type = eMainConnectionPacketStart;
								connectOrder.targetSide = gLimitedModelPct;
								connectOrder.packetType = eModelPacketOrder;
								connectOrder.indexCount = sizeof(gOrderQueue[0].playerID) * gTotalPlayers / sizeof(connectOrder.indices[0]);
								connectedSeed = startSeed;
								srand(startSeed);
								u4 *playerIDs = (u4 *)connectOrder.indices;
								for (u1 identity = 0; identity < gTotalPlayers; identity++) {
									*playerIDs++ = gOrderQueue[identity].playerID;
								}
								BroadcastOrderPacket(&connectOrder);
								done = true;
							}
						}
					}
				}
				if (!done) {
					u4 now = GetNetTicks();
					double elapsed = now;
					elapsed -= started;
					if (elapsed > gModelInitialConnectTimeoutMs) {
						gTotalPlayers = gConnectedPlayers;
					}
				}
				if (found != NULL) {
					sprintf(buffer, GetTextString(GetTextID("FoundPlayers"), true), gConnectedPlayers);
					found->SetfText(buffer);
				}
				if (countdown != NULL) {
					s4 seconds = (gModelInitialConnectTimeoutMs + started - GetTickCount()) / 1000;
					if (seconds < 0 || seconds > 60) {
						seconds = 0;
					}
					sprintf(buffer, GetTextString(GetTextID("MPCountdown"), true), seconds);
					countdown->SetfText(buffer);
				}
				CallBack(true);
			}
		}
		StartRecording(connectedSeed, gSideId);
	} else {
		if (!gPlaybackGame) {
			seed = clock();
		}
		srand(seed);
		StartRecording(seed, 0U);
	}
	if (!cdOK) {
		gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "FAILED_CD_CHECK", 0);
		gUIMgr->DoPendingMenu();
		while (gUIMgr->FindMenu("FAILED_CD_CHECK")) {
			GameCallback(true);
		}
		gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "MAINMENU", 0);
		gGameCDCheck = false;
		gGameState = GameStateBriefing;
	}
	DebugLog("Done Model Latency\n", 0);
	FlushDebugLog();
}

// 0x004481B0
void InitOrder(void)
{
	for (u1 slot = 0; slot < kMaxSides; slot++) {
		gDeadOrder[slot] = 0xff;
		gOrderQueue[slot].playerActive = false;
		gOrderQueue[slot].networkParticipant = false;
		gOrderQueue[slot].houseId = 0;
		gOrderQueue[slot].colourId = 0;
		gOrderQueue[slot].handicap = ePlayerHandicapEasy;
		gOrderQueue[slot].confirmedTiming = 0;
		gOrderQueue[slot].reportedRoundTripMs = 2000;
		gOrderQueue[slot].reportedFrameRate = 60;
		gOrderQueue[slot].playerID = 0;
		gOrderQueue[slot].unknown0014 = 2000;
		gOrderQueue[slot].orders = 0;
		gOrderQueue[slot].lastContiguousOrderID = 0;
		gOrderQueue[slot].lastProcessedOrderID = 0;
		gOrderQueue[slot].nextOrderIDToProcess = 1;
		gOrderQueue[slot].lastHeardTick = 0;
		gOrderQueue[slot].pendingOrderIDs = NULL;
		gOrderQueue[slot].pendingOrderSlotCount = 0;
		gOrderQueue[slot].quitPending = false;
		gOrderQueue[slot].quitTiming = 0xFFFFFFFFUL;
		gUsedSpawnLocations[slot] = false;
	}
}

// 0x00448230
void WaitForPlayers(void)
{
	bf done = false;
	gLostSomePlayers = false;
	u4 started = GetNetTicks();

	s2 delays[16];
	for (u4 step = 0; step < ARRAY_SIZE(delays); step++) {
		delays[step] = step * 2000;
	}
	if (!gIsNetworkGame) {
		return;
	}
	bf ready[kConnectionPlayerSlots];
	memset(ready, 0, sizeof(ready));
	TModelOrderData readyOrder;
	readyOrder.type = eModelQueueOrderPlayerReady;
	readyOrder.side = gSideId;
	readyOrder.indexCount = 0;
	/// #BUG An invalid local side can write past the readiness array.
	ready[gSideId] = true;
	DebugLog("Starting Wait......\n", 0);
	FlushDebugLog();
	BroadcastOrderPacket(&readyOrder);

	while (!done) {
		TModelReceivedMessage *message = RemoveFromNetMessageQueue();
		while (message != NULL && !done) {
			TModelOrderData *order = message->packet;
			if (order->packetType == eModelPacketOrder) {
				if (order->type == eModelQueueOrderPlayerReady) {
					ready[order->side] = true;
					u4 count = 0;
					for (u4 side = 0; side < kConnectionPlayerSlots; side++) {
						if (ready[side] == true) {
							count++;
						}
					}
					if (count == gTotalPlayers) {
						DebugLog("Ready to go....\n", 0);
						done = true;
					}
				} else {
					HandleOrderQueue(order);
				}
			}
			HeapFree(GetProcessHeap(), 0, message->packet);
			HeapFree(GetProcessHeap(), 0, message);
			/// #BUG When readiness ends the loop, the last message removed from the queue is neither processed nor freed.
			message = RemoveFromNetMessageQueue();
		}
		Sleep(200);
		if (!done) {
			u4 now = GetNetTicks();
			double elapsed = now;
			elapsed -= started;
			if (elapsed > gModelInitialConnectTimeoutMs / 3U) {
				done = true;
				for (u4 side = 0; side < kConnectionPlayerSlots; side++) {
					if (ready[side] != true && gOrderQueue[side].playerActive) {
						TModelOrderData lostOrder;
						lostOrder.timing = gGameTicksLatency;
						lostOrder.side = gSideId;
						lostOrder.parameter1A = side;
						lostOrder.type = eModelQueueOrderQuit;
						lostOrder.indexCount = 0;
						lostOrder.state = kModelQuitDestroySide;
						lostOrder.senderID = gOrderQueue[side].playerID;
						SubmitModelOrder(&lostOrder);
					}
				}
				gLostSomePlayers = true;
			}
		}
	}
	DebugLog("All Done....\n", 0);
	FlushDebugLog();
}

// 0x00448460
u4 Random(const ch *file, s4 line)
{
	return rand();
}

// 0x00448470
void InitOverlayExplosions(void)
{
	u4 frames = gExplosionArtFrameCounts[gTemplateGroupIDs.overlayExplosionBank];
	for (u4 slot = 0; slot < kMaxOverlayExplosions; slot++) {
		gOverlayExplosions[slot].frame = frames;
	}
}

// 0x00448490
void GameCallback(bf all)
{
	SoundLoop();
	BlitImageWhereMouseWas(gBackBuf);
	gUIMgr->DoUI(gBackBuf, all);
	BlitMouse(gBackBuf, true);
	if (gFullscreen && gUseBackbuffer) {
		BlitDirectDrawSurface(gBackBufferSurface, gDrawingOffsetY, gBackBuf, gScreenShakeOffset);
		if (PrimaryVideoSurface->Flip(NULL, DDFLIP_WAIT) != DD_OK) {
			PrimaryVideoSurface->Restore();
		}
	} else {
		BlitDirectDrawSurface(PrimaryVideoSurface, gDrawingOffsetY, gBackBuf, gScreenShakeOffset);
	}
	WindowsMessageLoop();
}

// 0x0045B830
void CreateStartingUnits(u1 side, u1 house, u1 techLevel, u1 unitCount, tagPOINT location)
{
}

// 0x00448550
void GameLoop(void)
{
	s4 side;
	TModelOrderData order;
	ch timeoutMenu[50];
	ch closedTimeoutMenu[50];
	ch musicPath[100];
	ch abortMenu[100];
	ch timeoutText[200];
	gGameCDCheck = true;
	gGameLoopActive = false;
	gModelTimerAccountingEnabled = false;
	gFontIndex = 1;
	gUIMgr->DestroyBackImages();
	if (gBitsPerPixelChanged) {
		if (gBitsPerPixel != gGameBitsPerPixel) {
			gBitsPerPixel = gGameBitsPerPixel;
			gUIMgr->ResetDDraw();
		}
		gBitsPerPixelChanged = false;
	}
restart:
	gGameLoopActive = false;
	gGameCDCheck = true;
	if (!gRestartGame) {
		if (gBitsPerPixel == eImageBitDepthIndexed8) {
			DoPaletteStuff();
		}
		LoadColors();
	}
#if DUNE_PATCH > 102
	gLocalDrawOffered = false;
	gRemoteDrawOffered = false;
#endif
	gWin = false;
	gLose = false;
	gMissionGameOver = false;
	gMissionHumanSidePresent = true;
	gMainEventsBlocked = false;
	gNextConnectedSide = 1;
	InitNet();
	gGameTicks = 0;
	gTooltipData.visible = false;
	if (!gRestartGame) {
		gTooltipScratchImage = CreateTImage(gScreenClipWidth, 48, gBitsPerPixel, "ToolTip");
	}
	if (!gRestartGame) {
		LoadUIGraphics();
		LoadData();
		LoadTechPos();
	}
	if (gBackBuf == NULL) {
		gBackBuf = CreateTImage(gScreenClipWidth, gScreenClipHeight, gBitsPerPixel, "GameLoop() gBackBuf");
	}
	ClearTImage(gBackBuf, 0, 0);
	gConnectedPlayers = 1;
	SetModelLatency();
	if (!IsCurrentlyShown("FAILED_MP_CONNECT")) {
		gUIMgr->QuitAndJumpToMenu();
	}
	gUIMgr->DoUI(gBackBuf, true);
	if (gBackBuf != NULL) {
		FreeTImage(gBackBuf);
		gBackBuf = NULL;
	}
	gBackBuf = LoadUIBBImage();
	if (gBitsPerPixel == eImageBitDepthIndexed8 && !gRestartGame) {
		UnloadMouse();
		LoadMouse("mouse.bmp", NULL);
	}
	gMainMissionResolved = false;
	if (!gIsNetworkGame && gGameType != GameTypeSkirmish) {
		for (side = 0; side < kMaxSides; side++) {
			gSideHouseIDs[side] = side;
		}
		gMaxNumberOfCrates = 0;
	} else {
		if (gGameType == GameTypeSkirmish) {
			for (side = 0; side < kMaxSides; side++) {
				gSideHouseIDs[side] = side;
			}
			gSideHouseIDs[0] = gNetPlayerSide;
			gSideId = 0;
			gOrderQueue[0].colourId = gNetPlayerColour;
			for (side = 0; side < kMaxGamePlayers; side++) {
				if (side != gSideId) {
					bf duplicate = false;
#line SOURCE_LINE(5460, 5552, 5553) SOURCE_FILE(main.cpp)
					gOrderQueue[side].colourId = Random(__FILE__, __LINE__) & kRandomPlayerColourMask;
#line 2720 SOURCE_FILE(main.cpp)
					while (gOrderQueue[side].colourId == kReservedPlayerColour1 || gOrderQueue[side].colourId == kReservedPlayerColour2) {
#line SOURCE_LINE(5463, 5555, 5556) SOURCE_FILE(main.cpp)
						gOrderQueue[side].colourId = Random(__FILE__, __LINE__) & kRandomPlayerColourMask;
#line 2724 SOURCE_FILE(main.cpp)
					}
					for (u1 previous = 0; previous < side; previous++) {
						if (gOrderQueue[previous].colourId == gOrderQueue[side].colourId
							|| gOrderQueue[gSideId].colourId == gOrderQueue[side].colourId) {
							duplicate = true;
						}
					}
					while (duplicate) {
						duplicate = false;
#line SOURCE_LINE(5473, 5565, 5566) SOURCE_FILE(main.cpp)
						gOrderQueue[side].colourId = Random(__FILE__, __LINE__) & kRandomPlayerColourMask;
#line 2736 SOURCE_FILE(main.cpp)
						while (gOrderQueue[side].colourId == kReservedPlayerColour1 || gOrderQueue[side].colourId == kReservedPlayerColour2) {
#line SOURCE_LINE(5476, 5568, 5569) SOURCE_FILE(main.cpp)
							gOrderQueue[side].colourId = Random(__FILE__, __LINE__) & kRandomPlayerColourMask;
#line 2740 SOURCE_FILE(main.cpp)
						}
						for (u1 previous = 0; previous < side; previous++) {
							if (gOrderQueue[previous].colourId == gOrderQueue[side].colourId
								|| gOrderQueue[gSideId].colourId == gOrderQueue[side].colourId) {
								duplicate = true;
							}
						}
					}
				}
			}
		} else {
			for (side = 0; side < kMaxSides; side++) {
				if (!gOrderQueue[side].playerActive) {
					if (gTotalPlayers > side + 1) {
						gSideHouseIDs[side] = side;
					} else if (gSideHouseIDs[side] >= 3) {
						gSideHouseIDs[side] = 0;
					}
				}
			}
			for (side = 0; side < kMaxGamePlayers; side++) {
				if (!gOrderQueue[side].playerActive) {
					bf duplicate = false;
#line SOURCE_LINE(5510, 5602, 5603) SOURCE_FILE(main.cpp)
					gOrderQueue[side].colourId = Random(__FILE__, __LINE__) & kRandomPlayerColourMask;
#line 2766 SOURCE_FILE(main.cpp)
					while (gOrderQueue[side].colourId == kReservedPlayerColour1 || gOrderQueue[side].colourId == kReservedPlayerColour2) {
#line SOURCE_LINE(5513, 5605, 5606) SOURCE_FILE(main.cpp)
						gOrderQueue[side].colourId = Random(__FILE__, __LINE__) & kRandomPlayerColourMask;
#line 2770 SOURCE_FILE(main.cpp)
					}
					for (u1 previous = 0; previous < side; previous++) {
						if (gOrderQueue[previous].colourId == gOrderQueue[side].colourId) {
							duplicate = true;
						}
					}
					for (u1 player = 0; player < kMaxSides; player++) {
						if (gOrderQueue[player].playerActive && gOrderQueue[player].colourId == gOrderQueue[side].colourId) {
							duplicate = true;
						}
					}
					while (duplicate) {
						duplicate = false;
#line SOURCE_LINE(5529, 5621, 5622) SOURCE_FILE(main.cpp)
						gOrderQueue[side].colourId = Random(__FILE__, __LINE__) & kRandomPlayerColourMask;
#line 2786 SOURCE_FILE(main.cpp)
						while (gOrderQueue[side].colourId == kReservedPlayerColour1 || gOrderQueue[side].colourId == kReservedPlayerColour2) {
#line SOURCE_LINE(5532, 5624, 5625) SOURCE_FILE(main.cpp)
							gOrderQueue[side].colourId = Random(__FILE__, __LINE__) & kRandomPlayerColourMask;
#line 2790 SOURCE_FILE(main.cpp)
						}
						for (u1 previous = 0; previous < side; previous++) {
							if (gOrderQueue[previous].colourId == gOrderQueue[side].colourId) {
								duplicate = true;
							}
						}
						for (u1 player = 0; player < kMaxSides; player++) {
							if (gOrderQueue[player].playerActive && gOrderQueue[player].colourId == gOrderQueue[side].colourId) {
								duplicate = true;
							}
						}
					}
				}
			}
		}
		if (gNetCrates) {
			if (gMissionVariables.cratesPerPlayer) {
				gMaxNumberOfCrates = max(gTotalPlayers, 1) * gMissionVariables.numberOfCrates;
			} else {
				gMaxNumberOfCrates = gMissionVariables.numberOfCrates;
			}
		} else {
			gMaxNumberOfCrates = 0;
		}
	}
	SetupPaletteColors();
	for (s4 unitType = 0; unitType < kMaxAllowableUnitTypes; unitType++) {
		gUnitTooltipTextIDs[unitType] = GetTextID(gUnitTemplateNames[unitType]);
		if (!gUnitTooltipTextIDs[unitType]) {
			gUnitTooltipTextIDs[unitType] = -1;
		}
	}
	for (s4 buildingType = 0; buildingType < kMaxAllowableBuildingTypes; buildingType++) {
		gBuildingTooltipTextIDs[buildingType] = GetTextID(gBuildingTemplateNames[buildingType]);
		if (!gBuildingTooltipTextIDs[buildingType]) {
			gBuildingTooltipTextIDs[buildingType] = -1;
		}
	}
	gUnrevealedTooltipTextID = GetTextID("Unrevealed");
	gEnemyUnitTooltipTextID = GetTextID("EnemyUnit");
	gEnemyBuildingTooltipTextID = GetTextID("EnemyStructure");
	gNeutralUnitTooltipTextID = GetTextID("NeutralUnit");
	gNeutralBuildingTooltipTextID = GetTextID("NeutralStructure");
	gSidesToProcess = 0;
	gScreenShakeOffset = 0;
	gScreenShakes = 0;
	for (side = 0; side < kMaxSides; side++) {
		CreateSide(side);
	}
	for (side = 0; side < kMaxSides; side++) {
		GetSide(side)->fHouseID = gSideHouseIDs[side];
	}
	for (side = 0; side < kMaxSides; side++) {
		gAIArray[side].InitAI(side);
	}
	if (!gUseBinaryMapFiles) {
		ReadMission();
	}
	InitCrates();
	if (!gLoadSavedGame) {
		if (gGameType || CheckForCD(0, true)) {
			LoadMission(gMissionBriefingName);
			LoadMapData(gMissionMap, true);
		}
		if (!gRestartGame) {
			SetupRadarMap();
		}
		SetupRadarColors();
		if (gIsNetworkGame) {
			for (u1 clampedSide = 0; clampedSide < kMaxSides; clampedSide++) {
				if (gSideHouseIDs[clampedSide] > eSideHouseOrdos) {
					gSideHouseIDs[clampedSide] = 0;
				}
			}
		}
		SetupMapStuff("game01.dat");
	} else {
		gMapCircleGrids[0] = gMapCircleMask0;
		gMapCircleGrids[1] = gMapCircleMask1;
		gMapCircleGrids[2] = gMapCircleMask2;
		gMapCircleGrids[3] = gMapCircleMask3;
		gMapCircleGrids[4] = gMapCircleMask4;
		gMapCircleGrids[5] = gMapCircleMask5;
		gMapCircleGrids[6] = gMapCircleMask6;
		gMapCircleGrids[7] = gMapCircleMask7;
	}
	gTacticalData.sidebarActionMode = eSidebarActionNone;
	gTacticalData.sidebarMode = eTooltipSidebarNormal;
	gTacticalData.previousSidebarMode = 0;
	gTacticalData.placementValid = false;
	gTacticalData.buildingScroll = 0;
	gTacticalData.previousBuildingScroll = 0;
	gTacticalData.unitScroll = 0;
	gTacticalData.previousUnitScroll = 0;
	gTacticalData.showRadarScores = false;
	gTacticalData.draggingBandBox = false;
	gTacticalData.radarFade = 1;
	gTacticalData.lowMoneyWarningLatched = false;
	gTacticalData.radarOnline = false;
	InitMessageData();
	for (side = 0; side < eSidebarButtonCount; side++) {
		gSidebarButtons[side].state = eSidebarButtonReady;
		gSidebarButtons[side].drawnState = kSidebarButtonDrawnStateUnset;
	}
	gSidebarButtons[eSidebarButtonShowStarport].state = eSidebarButtonDisabled;
	gSidebarButtons[eSidebarButtonShowUpgrades].state = eSidebarButtonDisabled;
	gSidebarButtons[eSidebarButtonCloseUpgrades].state = eSidebarButtonDisabled;
	SetStarportButtonState(eSidebarButtonDisabled);
	if (gIsNetworkGame) {
		CreateStartingUnits(gSideId, gNetPlayerSide, gNetTechLevel, gNetUnitCount, gSpawnLocations[gSpawnLocationIndex]);
	}
	GetSide(gSideId)->GetBattleFieldPos(&gViewportX, &gViewportY, false);
	for (s4 presetKey = VK_F9; presetKey <= VK_F12; presetKey++) {
		gTacticalData.viewportPresets[presetKey - VK_F9].x = gViewportX;
		gTacticalData.viewportPresets[presetKey - VK_F9].y = gViewportY;
	}
	for (u4 cashSide = 0; cashSide < gSidesToProcess; cashSide++) {
		TSide *player = GetSide(cashSide);
		player->RecalcBuildings();
		player->SetInitialCash();
		player->fPreviousUnitIconCount = player->unitIconCount;
		player->fPreviousBuildingIconCount = player->buildingIconCount;
		player->fBuildingBuildJob.itemType = -1;
		player->fBuildingBuildJob.previousProgress = 0;
		player->fBuildingBuildJob.specialOrderPending = false;
		for (side = 0; side < MAX_BUILDABLE_UNITS; side++) {
			player->fUnitBuildJobs[side].itemType = -1;
			player->fUnitBuildJobs[side].previousProgress = 0;
			player->fUnitBuildJobs[side].specialOrderPending = false;
		}
		player->fUpgradeBuildJob.itemType = -1;
		player->fUpgradeBuildJob.previousProgress = 0;
	}
	for (side = 0; side < kMaxSides; side++) {
		if (gAIArray[side].fIsAI) {
			gAIArray[side].ActivateAI();
		}
	}
	if (!gRestartGame) {
		InitOverlayExplosions();
	}
	InitParticles();
	InitQueuedAudio();
	if (!gRestartGame) {
		GL_ReadFont("FontCol", gFontIndex, 0, 3, 33, 5);
		gFontPalIndex1 = GL_ReadFontPalette("FontCol");
		gFontPalIndex2 = GL_ReadFontPalette("FontCol");
	}
	for (side = 0; side < kMaxSides; side++) {
		if (GetSide(side)->active) {
			GetSide(side)->ClearBuildIcons();
			GetSide(side)->RecalcBuildings();
		}
	}
	if (gLoadSavedGame) {
		LoadGame(gMainSaveGameName, true);
		QueueHouseSound(HOUSE_SAMPLES("GAMELOADED"), eQueuedSoundAvoidDuplicates, 0, 0);
	}
	InitInput();
	strcpy(abortMenu, "ABORTING");
	UpdateSideVisibility(gSideId);
	BlitMouse(gBackBuf, true);
	if (gSoundOn && !gLoadSavedGame) {
		if (!gGameType) {
			sprintf(musicPath, "%s.aud", gCampaignTable[gSideId][gMissionNumber].musicName);
			OpenAudioStream(musicPath);
			strcpy(gMissionCurrentMusicName, gCampaignTable[gSideId][gMissionNumber].musicName);
		} else {
			OpenAudioStream("arakatak.aud");
			strcpy(gMissionCurrentMusicName, "arakatak");
		}
		gSampleMgr->SetStreamVolume(gCDVolume);
	}
	s4 volume = gCDVolume;
	gRestartGame = false;
	gMissionFailed = false;
	if (!gLoadSavedGame) {
		for (side = 0; side < kMaxSides; side++) {
			GetSide(side)->ISideList();
		}
	}
	gLoadSavedGame = false;
	if (gIsNetworkGame) {
		gMainEndDelay = -1;
	}
	InitializeMissionSideState();
	memset(gMainGroupKeyLatches, 0, sizeof(gMainGroupKeyLatches));
	ClearScreen();
	gHasLeftGame = 1;
	gAITakeoverInNetworkGame = false;
#if DUNE_PATCH > 102
	memset(gPlayerCheatReportFlags, 0, kMaxSides);
#endif
	gLostSomePlayers = false;
	if (gIsNetworkGame) {
		if (!gModelLatencyFailed) {
			if (gTotalPlayers >= 2) {
				WaitForPlayers();
			} else {
				gUIMgr->QueueMenu(eUICommandJumpToMenu, "NO_FIND_PLAYERS", 0);
				gUIMgr->DoPendingMenu();
				while (gUIMgr->FindMenu("NO_FIND_PLAYERS")) {
					GameCallback(true);
				}
				gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "ABORT_MP_GAME", 0);
				gGameCDCheck = false;
				gGameState = GameStateBriefing;
			}
		} else {
			gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "ABORT_MP_GAME", 0);
			gGameCDCheck = false;
			gGameState = GameStateBriefing;
		}
	}
	gMainTimeoutClosed = false;
	gMainGameStartTime = GetTickCount();
	gGameEndState = eMainGameEndUnset;
	gDontDoReconnect = false;
	gDontDoDisconnectInMain = false;
	gGameStateIsSaveOrLoad = false;
	OpenDebugLog();
	gGameLoopActive = true;
	while (gGameState == GameStateMainLoop) {
		DebugLog("Loop Start");
		if (gLostSomePlayers) {
			QueueTextMessage("LostSomePlayers");
			gLostSomePlayers = false;
		}
		if (gRestartGame) {
			goto restart;
		}
		if (gSoundOn) {
			DebugLog("Update Music buffers");
			if (gCDVolume != volume) {
				gSampleMgr->SetStreamVolume(gCDVolume);
				volume = gCDVolume;
			}
			gSampleMgr->StreamLoop();
		}
		u4 replacementMode = gUIMgr->fReplacementMode;
		u1 paused = replacementMode;
		if (paused) {
			gModelFramesThisSecond = 0;
		}
		DebugLog("Update UI Sound Q");
		SoundLoop();
		BlitImageWhereMouseWas(gBackBuf);
		BlitWhereTooltipWas(gBackBuf);
		TSide *player = GetSide(gSideId);
		if (!paused || gUIBlitRequested) {
			DebugLog("Blitting Game View");
			gModelFramesThisSecond++;
			BlitTiles(gBackBuf);
			BlitGame(gBackBuf);
			if (gMainDebugTiles) {
				DebugBlitTileGrid(gBackBuf);
				DebugBlitFlaggedTiles(gBackBuf);
				DebugBlitPath(gBackBuf);
			}
			BlitBandBox(gBackBuf);
			if (gTacticalData.showRadarScores) {
				BlitRadarScore(gBackBuf);
			} else if (IsBuildingWithBehaviorBuilt(gSideId, eBuildingBehaviorOutpost) && player->powerPercent >= 100U) {
				BlitRadar(gBackBuf);
			} else {
				BlitRadarHouseImage(gBackBuf);
			}
			BlitPowerbar(gBackBuf);
			BlitPlayerCredits(gBackBuf);
			BlitMessages(gBackBuf);
			if (gSidebarIconCount + gTacticalData.unitScroll > player->unitIconCount) {
				gTacticalData.unitScroll = player->unitIconCount > gSidebarIconCount ? player->unitIconCount - gSidebarIconCount : 0;
			}
			if (gSidebarIconCount + gTacticalData.buildingScroll > player->buildingIconCount) {
				gTacticalData.buildingScroll = player->buildingIconCount > gSidebarIconCount ? player->buildingIconCount - gSidebarIconCount : 0;
			}
			switch (gTacticalData.sidebarMode) {
			case eTooltipSidebarNormal:
				BlitUIIcons(gBackBuf, gTacticalData.buildingScroll, gTacticalData.previousBuildingScroll,
					gTacticalData.unitScroll, gTacticalData.previousUnitScroll, gTacticalData.previousSidebarMode != eTooltipSidebarNormal || gUIBlitRequested);
				gTacticalData.previousBuildingScroll = gTacticalData.buildingScroll;
				gTacticalData.previousUnitScroll = gTacticalData.unitScroll;
				break;
			case eTooltipSidebarUnitOffers:
				BlitUIStarportIcons(gBackBuf, gSideId);
				break;
			case eTooltipSidebarUpgrades:
				BlitUIUpgradeIcons(gBackBuf, gMissionSettings.tech[gSideId],
					gTacticalData.previousSidebarMode != eTooltipSidebarUpgrades || gUIBlitRequested);
				break;
			default:
				DebugFatal("MAIN", "Invalid state");
				break;
			}
			gTacticalData.previousSidebarMode = gTacticalData.sidebarMode;
			BlitSidebarButtons(gBackBuf);
		}
		DebugLog("DoUI Manager");
		gUIMgr->DoUI(gBackBuf, true);
		DebugLog("Network Timeout section");
		if (gIsNetworkGame) {
			if (gModelReconnectElapsedSeconds) {
				if (gGameType == GameTypeInternet) {
					strcpy(timeoutMenu, "INT_TIMEOUT");
					if (!IsCurrentlyShown(timeoutMenu)) {
						gMainInternetTimeoutPending = true;
					}
				} else {
					strcpy(timeoutMenu, "MP_TIMEOUT");
				}
				if (!IsCurrentlyShown(timeoutMenu)) {
					gUIMgr->QueueMenu(eUICommandJumpToMenu, timeoutMenu, 0);
					gUIMgr->DoPendingMenu();
					gUIMgr->SetReplacementMode(eUIReplacementActive);
				}
				CInterface *menu = gUIMgr->FindMenu(timeoutMenu);
				CTextBox *counter = gUIMgr->FindTextBox("timeoutCounter", menu);
				if (counter != NULL) {
					s4 seconds = gModelReconnectTimeoutSeconds - gModelReconnectElapsedSeconds;
					sprintf(timeoutText, GetTextString(GetTextID("MPRetry"), true), seconds);
					counter->SetfText(timeoutText);
				}
			} else {
				if (gGameType == GameTypeInternet) {
					strcpy(closedTimeoutMenu, "INT_TIMEOUT");
				} else {
					strcpy(closedTimeoutMenu, "MP_TIMEOUT");
				}
				if (IsCurrentlyShown(closedTimeoutMenu)) {
					gUIMgr->QueueMenu(eUICommandQuitMenu, "", 0);
					gUIMgr->DoPendingMenu();
#if DUNE_PATCH == 103
					if (gGameType == GameTypeInternet && gGameEndState == eMainGameEndUnset) {
						gGameEndState = eMainGameEndConnectionLost;
						gGameEndTime = GetTickCount();
					}
#endif
#if DUNE_PATCH > 102
					gMainTimeoutClosed = true;
#endif
				}
			}
		}
		if (!gUIBlitHoldCount) {
			gUIBlitRequested = false;
		} else {
			gUIBlitHoldCount--;
		}
		DebugLog("ToolTips");
		if (!paused) {
			gMouseCursorId = gRequestedMouseCursorId;
			HandleTooltips();
		} else {
			gTooltipData.visible = false;
		}
		BlitTooltip(gBackBuf);
		BlitMouse(gBackBuf, true);
		DebugLog("TimeData");
		if (gDisplayDebugScores) {
			DebugPrintOnScreen(gBackBuf);
		}
		DebugLog("Game UI Polling");
		if (!IsBuildingWithBehaviorBuilt(gSideId, eBuildingBehaviorStarPort)) {
			if (gTacticalData.sidebarMode == eTooltipSidebarUnitOffers) {
				gTacticalData.sidebarMode = eTooltipSidebarNormal;
				GenerateStarportCancelOrder(gSideId);
				SetScrollButtonState(eSidebarButtonReady);
				SetStarportButtonState(eSidebarButtonDisabled);
			}
			gSidebarButtons[eSidebarButtonShowStarport].state = eSidebarButtonDisabled;
		} else if (!gSidebarButtons[eSidebarButtonShowStarport].state && gTacticalData.sidebarMode == eTooltipSidebarNormal) {
			gSidebarButtons[eSidebarButtonShowStarport].state = eSidebarButtonReady;
		}
		if (!HasUpgradeableBuildingIcon(gSideId)) {
			gSidebarButtons[eSidebarButtonShowUpgrades].state = eSidebarButtonDisabled;
		} else if (!gSidebarButtons[eSidebarButtonShowUpgrades].state && gTacticalData.sidebarMode == eTooltipSidebarNormal) {
			gSidebarButtons[eSidebarButtonShowUpgrades].state = eSidebarButtonReady;
		}
		if (gTacticalData.sidebarActionMode == eSidebarActionDeathHand && player->fPrimaryHarkonnenPalace == kNoPoolIndex) {
			gTacticalData.sidebarActionMode = eSidebarActionNone;
		}
		if (gTacticalData.sidebarActionMode == eSidebarActionOrnithopter && player->primaryAtHighTech == kNoPoolIndex) {
			gTacticalData.sidebarActionMode = eSidebarActionNone;
		}
		DebugLog("Blit to Screen");
		if (gFullscreen && gUseBackbuffer) {
			BlitDirectDrawSurface(gBackBufferSurface, gDrawingOffsetY, gBackBuf, gScreenShakeOffset);
			if (PrimaryVideoSurface->Flip(NULL, DDFLIP_WAIT) != DD_OK) {
				PrimaryVideoSurface->Restore();
			}
		} else {
			BlitDirectDrawSurface(PrimaryVideoSurface, gDrawingOffsetY, gBackBuf, gScreenShakeOffset);
		}
		gModelTimerAccountingEnabled = true;
		WindowsMessageLoop();
		gModelTimerAccountingEnabled = false;
		DebugLog("Popup UI checks");
		if (gMainInternetTimeoutPending && IsCurrentlyShown("INT_TIMEOUT")) {
			gMainInternetTimeoutPending = false;
			if (!gModelNightmareFail && !TournamentGameHandler()) {
#if DUNE_PATCH <= 102
				gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "LOST_SERVER", 0);
#endif
				OutputDebugStringA("Flagged Nightmare Failure (PING)\n");
			}
		}
		if (gMainLostServer && !IsCurrentlyShown("LOST_SERVER")) {
			gMainLostServer = false;
#if DUNE_PATCH <= 102
			gUIMgr->ReplaceWithOne("LOST_SERVER", gBackBuf);
			paused = 1;
#endif
		} else if (gModelSyncLostAtTick != -1 && gGameEndState != eMainGameEndUnset && !IsCurrentlyShown("OUT_OF_SYNC")) {
			gUIMgr->ReplaceWithOne("OUT_OF_SYNC", gBackBuf);
			paused = 1;
		} else if (gKeyPressPending[VK_ESCAPE] || gKeyPressPending[VK_SPACE]) {
			if ((gUIMgr->FindMenu("GAMEMESSAGE") || gUIMgr->FindMenu("PAGE_INGAME")) && gKeyPressPending[VK_ESCAPE]) {
				gUIMgr->QueueMenu(eUICommandQuitMenu, "", 0);
			} else if (!paused && !gMainMissionResolved) {
				gUIMgr->QueueMenu(eUICommandNone, "", 0);
				if (gIsNetworkGame) {
					gUIMgr->ReplaceWithOne("INGAME_MP", gBackBuf);
				} else if (gGameType == GameTypeSkirmish) {
					gUIMgr->ReplaceWithOne("INGAME_SKIRMISH", gBackBuf);
				} else {
					gUIMgr->ReplaceWithOne("INGAME", gBackBuf);
				}
				paused = 1;
			} else if (!gMissionGameOver && !paused && gMainMissionResolved && gIsNetworkGame) {
				if (gKeyPressPending[VK_ESCAPE]) {
					gUIMgr->ReplaceWithOne("ABORT_VM", gBackBuf);
				}
			} else if (gKeyPressPending[VK_ESCAPE]) {
				gUIMgr->QueueMenu(eUICommandQuitMenu, "", 0);
			}
			gKeyPressPending[VK_ESCAPE] = false;
			if (!gMainMissionResolved) {
				gKeyPressPending[VK_SPACE] = false;
			}
		}
		if (paused && !gIsNetworkGame) {
			SetMouseCursor(eCursorDefault);
		} else {
			if (!paused && !gMainEventsBlocked) {
				HandleGameLoopEvents();
			}
			if (gPlaybackGame && !gIsNetworkGame) {
				PlayRecordedOrders();
			}
			DebugLog("Networking Log stuff");
			if (gIsNetworkGame) {
				DebugLog("GetNetworkOrders");
				GetNetworkOrders();
				DebugLog("ProcessPulseSignal");
				ProcessPulseSignal();
				DebugLog("ProcessPulseSignal done");
				if (!gModelSyncOrderCountdown) {
					DebugLog("PulseCounter == 0");
					gModelSyncOrderCountdown = gTimerLastFrameCount / kSyncOrdersPerSecond;
					if (gModelSyncOrderCountdown) {
						gModelSyncOrderCountdown--;
					}
					order.timing = gGameTicks;
					order.side = gSideId;
					order.parameter1A = gModelSyncRandomValue;
					order.orderID = gOrderQueue[gSideId].lastContiguousOrderID;
					order.type = eModelQueueOrderSync;
					order.parameter1C = gModelSyncLatency;
					if (!gMainPulseTimestampDelay) {
						order.state = GetNetTicks();
#if DUNE_PATCH <= 102
						gMainPulseTimestampDelay = 10;
#else
						gMainPulseTimestampDelay = 24;
#endif
					} else {
						order.state = 0;
						gMainPulseTimestampDelay--;
					}
					order.indexCount = 0;
					BroadcastOrderPacket(&order);
				} else {
					gModelSyncOrderCountdown--;
				}
			}
			DebugLog("Game AI section");
			if (gForceModelProcessing || (GetModelPulse() && gModelTicksThisSecond < gModelAIProcessingCount)) {
				DebugLog("Game AI processing");
				gMainAIProcessing = true;
				if (!gMainEventsBlocked) {
					gModelTicksThisSecond++;
					if (gIsNetworkGame) {
						CheckNetSync(gGameTicks, gModelSyncRandomValue, gModelSyncLatency);
#line SOURCE_LINE(6559, 6645, 6648) SOURCE_FILE(main.cpp)
						gModelSyncRandomValue = Random(__FILE__, __LINE__);
#line 3286 SOURCE_FILE(main.cpp)
#if DUNE_PATCH > 102
						if (gModelFrameRateUpdateReady) {
							UpdateGameSpeed();
						}
#endif
					}
					gModelSyncLatency = gGameTicksLatency;
					gGameTicks++;
					if (gMissionTimerTicks != kMissionTimerDisabled) {
						gMissionTimerTicks--;
					}
					for (side = 0; side < kMaxSides; side++) {
						if (gAIArray[side].fIsAI) {
							gAIArray[side].DoAI();
						}
					}
					HandleCondition();
					RevealConcealedSurvivor();
					if (!gLose && !gWin && !gIsNetworkGame) {
						gMainEndDelay = gMissionVariables.singlePlayerDelay * gModelTicksPerSecond;
					}
					UpdateCrates();
					UpdateSpecialUnitProduction();
					DoScreenShake();
					DoUpdates();
					if (!gFullscreen) {
						CheckAllMarkedTilesHaveUnitOnThem();
					}
					HandleUnitShroudCircles();
					DoIconBuild();
					TSide *current = GetSide((u4)gGameTicks % kMaxSides);
					if (current->active) {
						current->UpdateQueue();
						current->UpdateStarport();
						current->UpdateDeliveries();
					}
					RecordDefeatedPlayers();
					if (gWin == true || (!gIsNetworkGame && gKeysHeld['W'] && !paused && gDebugOn)) {
						gWin = true;
						if (!gMainMissionResolved && gGameType != GameTypeCampaign && gGameType != GameTypeSkirmish) {
							gMainEndDelay = gMissionVariables.singlePlayerDelay * gModelTicksPerSecond;
						}
						if ((gGameType == GameTypeCampaign || gGameType == GameTypeSkirmish) && !gMainMissionResolved) {
							gMainMissionResolved = true;
							gUIMgr->PlayMissionStateSound("S_MISSIONWON");
							gUIMgr->QueueMenu(eUICommandQuitMenu, "", 0);
#if DUNE_PATCH <= 102
							SoundLoop();
							while (gQueuedSoundActive) {
								SoundLoop();
							}
#endif
							SoundLoop();
							while (gQueuedSoundActive) {
								SoundLoop();
#if DUNE_PATCH > 102
								if (gSampleMgr != NULL) {
									gSampleMgr->StreamLoop();
								}
#endif
							}
						}
						if (gIsNetworkGame && !gMainMissionResolved) {
							gDontDoReconnect = true;
							gDontDoDisconnectInMain = true;
							if (gGameType == GameTypeInternet && gGameEndState == eMainGameEndUnset) {
								gGameEndTime = GetTickCount();
								gGameEndState = eMainGameEndNormally;
								gMainInternetResultsReady = true;
							}
							for (u1 winSide = 0; winSide < kMaxSides; winSide++) {
								RecountMissionSidePresence(winSide, 0);
								RecountMissionSidePresence(winSide, 1);
							}
							RevealMap();
							gMainMissionResolved = true;
						}
						if (gMainEndDelay) {
							gMainEndDelay--;
							if (gKeysHeld[VK_ESCAPE]) {
								gMainEndDelay = 0;
							}
						} else {
							if (gMissionNumber == 9) {
								if (gGameType == GameTypeCampaign) {
									gMissionNumber = 10;
									switch (gSideId) {
									case eSideHouseAtreides:
										gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "MVE_ATREIDES_END", 0);
										break;
									case eSideHouseHarkonnen:
										gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "MVE_HARKONNEN_END", 0);
										break;
									case eSideHouseOrdos:
										gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "MVE_ORDOS_END", 0);
										break;
									default:
										DebugFatal("Win mission 9", "Unknown gSideId");
										break;
									}
								} else {
									gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "SCORE", 0);
								}
							} else {
								if (gGameType == GameTypeCampaign) {
									gMissionNumber++;
								}
								gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "SCORE", 0);
							}
							if (gDebugForceRestart) {
								gRestartGame = true;
							} else {
								gGameState = GameStateBriefing;
							}
						}
					}
#if DUNE_PATCH <= 102
					if (gLose == true ||
#else
					if ((gGameType == GameTypeInternet && gTournamentGame && gLocalDrawOffered && gRemoteDrawOffered) || gLose == true ||
#endif
						(gKeysHeld['L'] && !paused && gDebugOn && !gIsNetworkGame)) {
						gLose = true;
						if ((gGameType == GameTypeCampaign || gGameType == GameTypeSkirmish) && !gMainMissionResolved) {
							gMainMissionResolved = true;
							gUIMgr->PlayMissionStateSound("S_MISSIONFAILED");
							gMissionFailed = true;
#if DUNE_PATCH <= 102
							SoundLoop();
							while (gQueuedSoundActive) {
								SoundLoop();
							}
#endif
							SoundLoop();
							while (gQueuedSoundActive) {
								SoundLoop();
#if DUNE_PATCH > 102
								if (gSampleMgr != NULL) {
									gSampleMgr->StreamLoop();
								}
#endif
							}
						}
						if (gIsNetworkGame && !gMainMissionResolved) {
							gDontDoReconnect = true;
							gDontDoDisconnectInMain = true;
#if DUNE_PATCH > 102
							if (gGameType == GameTypeInternet && gTournamentGame && gLocalDrawOffered && gRemoteDrawOffered) {
								gGameEndTime = GetTickCount();
								gGameEndState = eMainGameEndDraw;
								gMainEndDelay = 10 * gModelTicksPerSecond;
							} else if (gGameType == GameTypeInternet && gGameEndState == eMainGameEndUnset) {
#else
							if (gGameType == GameTypeInternet && gGameEndState == eMainGameEndUnset) {
#endif
								gGameEndTime = GetTickCount();
								gGameEndState = eMainGameEndNormally;
							}
							for (u1 loseSide = 0; loseSide < kMaxSides; loseSide++) {
								RecountMissionSidePresence(loseSide, 0);
								RecountMissionSidePresence(loseSide, 1);
							}
							RevealMap();
							gMainMissionResolved = true;
#if DUNE_PATCH > 102
							if (!gLocalDrawOffered || !gRemoteDrawOffered) {
#endif
								strcpy(gNetMessageString, "\xACPlayerDefeated");
								gUIMgr->SendInGameMsgTo(0);
#if DUNE_PATCH > 102
							}
#endif
						}
						if (gMainEndDelay) {
							gMainEndDelay--;
							if (gMissionGameOver || !gMissionHumanSidePresent) {
								gMainEndDelay = 0;
							}
						} else if (!gIsNetworkGame) {
							CInterface *menu = gUIMgr->fMenus[gUIMgr->fCurrentMenu];
							if (menu == NULL || strcmp(menu->fMenuName, "REPLAY_MISSION")) {
								if (gGameType == GameTypeCampaign) {
									gGameState = GameStateBriefing;
									gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "MVE_LOSE", 0);
								} else if (!gDebugForceRestart) {
									gUIMgr->ReplaceWithOne("REPLAY_MISSION", gBackBuf);
								} else {
									gRestartGame = true;
								}
							}
						} else {
							gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "SCORE", 0);
							gGameState = GameStateBriefing;
							if (gGameType == GameTypeInternet) {
								gDontDoReconnect = true;
								gDontDoDisconnectInMain = true;
								gMainInternetResultsReady = true;
							} else {
								gMainInternetResultsReady = false;
							}
						}
					}
					ParticlesLoop();
				}
				gMainAIProcessing = false;
			}
		}
		gTimerFrameCount++;
		if (gDoQuicksave && gGameTicks % kQuickSaveIntervalTicks == 0) {
			SaveGame("FastSave.sav", true, "QuickSave", 0);
		}
		DebugLog("End of game loop");
	}
	CloseDebugLog();
	if (gDebugForceRestart) {
		gRestartGame = true;
		goto restart;
	}
	if (gSoundOn) {
		gSampleMgr->CloseStream();
		InitQueuedAudio();
	}
	if (gIsNetworkGame) {
		DebugLog("StartQuitResponseWait - after game-loop");
		ResetQuittingState();
		order.timing = gGameTicks + gGameTicksLatency;
		order.side = gSideId;
		order.parameter1A = gSideId;
		order.senderID = gWigNet->DPlayerID;
		order.type = eModelQueueOrderQuit;
		order.indexCount = 0;
		order.state = gHasLeftGame;
		if (gGameType == GameTypeInternet) {
			order.state = kModelQuitDestroySide;
		}
		if (gWin) {
			order.state = kModelQuitKeepSide;
		}
		SubmitModelOrder(&order);
		DebugLog("Sent Quit Message, Waiting.......\n", 0);
		FlushDebugLog();
		u4 tries = 0;
		while (HandleQuittingState()) {
			if (tries >= 100) {
				break;
			}
			HandleNetMessages();
			tries++;
			Sleep(100);
		}
		DebugLog("Really Done.  Ending Network\n", 0);
		FlushDebugLog();
	}
	ResetNetworkingVars();
	gGameLoopActive = false;
	gMusicAdvancePending = false;
	StopRecording();
	StopPlayback();
	FreeRecordedOrders();
	if (gIsNetworkGame) {
		DebugLog("Starting Network Game End Sequence\n", 0);
		FlushDebugLog();
		if (gGameType == GameTypeSerial || gGameType == GameTypeModem) {
			u1 members = 0;
			gWigNet->DestroyMemberList();
			for (TWignetMember *member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
				members++;
			}
			if (members < 2 || gAITakeoverInNetworkGame) {
				gUIMgr->BreakFromSession();
				DestroyWigNet(false);
			}
		} else {
			if (gGameType != GameTypeInternet) {
				DebugLog("DestroyWigNet()\n", 0);
			} else {
				DebugLog("DestroyWigNet() Not Really\n", 0);
			}
			FlushDebugLog();
			DestroyWigNet(false);
			DebugLog("WigNet Dead\n", 0);
			FlushDebugLog();
		}
		if (gGameType == GameTypeInternet) {
			DebugLog("Starting Internet Game End Sequence\n", 0);
			FlushDebugLog();
			if (gGameEndState == eMainGameEndUnset) {
				gGameEndState = eMainGameEndWash;
				gGameEndTime = GetTickCount();
			}
			if (gGameCDCheck) {
				gUIMgr->QuitAndJumpToMenu();
#if DUNE_PATCH > 102
				bf cheated = false;
				for (u1 resultSide = 0; resultSide < kMaxSides; resultSide++) {
					if (gPlayerCheatReportFlags[resultSide]) {
						cheated = true;
					}
				}
				if (cheated) {
					gUIMgr->ReplaceWithOne("DOWNLOADING_RESULTX", gBackBuf);
				} else {
					gUIMgr->ReplaceWithOne("DOWNLOADING_RESULTS", gBackBuf);
				}
#else
				gUIMgr->ReplaceWithOne("DOWNLOADING_RESULTS", gBackBuf);
#endif
				gUIMgr->DoUI(gBackBuf, true);
				gUIMgr->QuitAndJumpToMenu();
				BlitDirectDrawSurface(PrimaryVideoSurface, gDrawingOffsetY, gBackBuf, 0);
				DebugLog("Starting SendGameResultsToServer\n", 0);
				FlushDebugLog();
				SendLadderData("Scores");
				DebugLog("DONE SendGameResultsToServer\n", 0);
				FlushDebugLog();
			}
			DebugLog("Entering Disconnecting WestwoodOnline.\n", 0);
			FlushDebugLog();
			if (gMultiplayerConnectState == eMultiplayerConnectHost) {
				gpChat->RequestGameEnd();
			}
			for (s4 pump = 0; pump < 100; pump++) {
				Sleep(20);
				gpChat->PumpMessages();
			}
			DisconnectFromWestwoodChat();
			DebugLog("Disconnected.  Sending Results to Ladder\n", 0);
			FlushDebugLog();
		}
	}
	DebugLog("Done Network Section\n", 0);
	FlushDebugLog();
	if (gGameState == GameStateBriefing) {
		gUIMgr->QuitAndJumpToMenu();
		gUIMgr->ReplaceWithOne(abortMenu, gBackBuf);
		gUIMgr->DoUI(gBackBuf, true);
		gUIMgr->QuitAndJumpToMenu();
		BlitDirectDrawSurface(PrimaryVideoSurface, gDrawingOffsetY, gBackBuf, 0);
	}
	DebugLog("Freeing Fonts Etc\n", 0);
	FlushDebugLog();
	GL_FreeFont(gFontIndex);
	GL_DeinitFontPalettes();
	ReleaseUIGraphics();
	FreeTemplateImages();
	FreePaletteColors();
	FreeResources();
	FreeRadarMaps();
	FreeTImage(gTooltipScratchImage);
	DebugLog("DONE Freeing Fonts Etc:  Freeing BackBuf\n", 0);
	FlushDebugLog();
	FreeTImage(gBackBuf);
	gBackBuf = NULL;
	DebugLog("Leaving Main Loop\n", 0);
	FlushDebugLog();
}

// 0x0044A870
void LoadResources(void)
{
	LAYOUT_CHECK(MainResourceViewsCheck, sizeof(CUIManager) == 0x14C && sizeof(gTooltipData) == 0xC0 &&
	offsetof(TDisplayTooltipData, color) == 0xB8);
	memset(&gTooltipData, 0, sizeof(gTooltipData));
	gTooltipColor.rgbRed = 230;
	gTooltipColor.rgbGreen = 230;
	gTooltipColor.rgbBlue = 30;
	gTerrainTooltipColor.rgbRed = 150;
	gTerrainTooltipColor.rgbGreen = 150;
	gTerrainTooltipColor.rgbBlue = 150;
	gTooltipData.color = gTooltipColor;
	InitDirectionTables();
	FileSetResPath("resource.cfg");
	if (gSoundOn) {
		SoundInit();
		InitQueuedAudio();
	}
	GetColourTables();
	ReadVariables();
	LoadFonts();
	gUIMgr = new CUIManager;
	for (u1 side = 0; side < kMaxSides; side++) {
		gSideColourIDs[side] = side;
	}
	LoadMouse("mouse.bmp", "CURSORS");
	while (gGameState != GameStateQuit) {
		switch (gGameState) {
		case GameStateBriefing:
			BriefingLoop();
			break;
		case GameStateMainLoop:
			SetCursorPos(gScreenWidth / 2, gScreenHeight / 2);
			GameLoop();
			break;
		case GameStateQuit:
			break;
		default:
			DebugFatal("main", "invalid game state");
			break;
		}
	}
	if (gSoundOn) {
		SoundDeinit();
	}
	delete gUIMgr;
	UnloadMouse();
}

// 0x0044A9F0
void DoRepairs(void)
{
	s4 repairValue = gMissionVariables.buildingRepairValue;
	u1 side = (u4)gGameTicks % kMaxSides;
	/// #BUG With fewer than eight sides the repair pass also checks the first unused side.
	if (side <= gSidesToProcess) {
		TSide *player = GetSide(side);
		for (TObject *buildingObject = player->buildingHead; buildingObject != NULL; buildingObject = buildingObject->next) {
			TBuilding *building = &buildingObject->building;
			if (building->flags & BFLAGS_REPAIRENABLED) {
				u4 type = building->type;
				if ((s4)building->health < (s4)gBuildingTemplateAttributes[type].hitPoints) {
					u4 cost = GetBuildingCost(type, 0, side);
					cost = repairValue * cost / 2 / gBuildingTemplateAttributes[type].hitPoints;
					if (cost < 1) {
						cost = 1;
					}
					if (cost <= player->GetRealMoney()) {
						player->SpendMoney(cost, "DoRepairs()");
						building->health += repairValue;
						if ((s4)building->health >= (s4)gBuildingTemplateAttributes[type].hitPoints) {
							building->health = gBuildingTemplateAttributes[type].hitPoints;
							building->flags &= ~BFLAGS_REPAIRENABLED;
						}
					} else {
						building->flags &= ~BFLAGS_REPAIRENABLED;
					}
				} else {
					building->flags &= ~BFLAGS_REPAIRENABLED;
				}
			}
		}
	}
}

// 0x0044AAE0
void DoPower(void)
{
	for (u4 side = 0; side < kMaxSides; side++) {
		GetSide(side)->UpdatePower();
	}
	TSide *player = GetSide(gSideId);
	if (player->drawnPowerPercent == kDrawnPowerPercentUnset) {
		return;
	}
	if (player->powerPercent < 100 && player->drawnPowerPercent >= 100) {
		QueueSound(GetSampleID("S_POWERDOWN"), eQueuedSoundRequireEmptyQueue, 0, 0);
	}

	if (player->powerPercent < 100) {
		return;
	}
	if (player->drawnPowerPercent < 100) {
		if (IsBuildingWithBehaviorBuilt(gSideId, eBuildingBehaviorOutpost)) {
			QueueSound(GetSampleID("S_RADARONLINE"), eQueuedSoundRequireEmptyQueue, 0, 0);
			gTacticalData.radarOnline = true;
		} else {
			QueueSound(GetSampleID("S_POWERUP"), eQueuedSoundRequireEmptyQueue, 0, 0);
		}
	} else if (IsBuildingWithBehaviorBuilt(gSideId, eBuildingBehaviorOutpost)) {
		if (!gTacticalData.radarOnline) {
			QueueSound(GetSampleID("S_RADARONLINE"), eQueuedSoundRequireEmptyQueue, 0, 0);
			gTacticalData.radarOnline = true;
		}
	} else {
		gTacticalData.radarOnline = false;
	}
}

// 0x0044ABE0
void DoCash(void)
{
	for (u4 side = 0; side < kMaxSides; side++) {
		TSide *player = GetSide(side);
		player->UpdateCashDrip();
		player->spiceCapacity = 0;
		TBuilding *building;
		for (TObject *buildingObject = player->buildingHead; buildingObject != NULL; buildingObject = buildingObject->next) {
			building = &buildingObject->building;
			u1 type = building->type;

			if (gBuildingTemplateAttributes[type].behavior == eBuildingBehaviorRefinery) {
				player->spiceCapacity += kRefinerySpiceCapacity;
			}
			if (gBuildingTemplateAttributes[type].behavior == eBuildingBehaviorSilo) {
				player->spiceCapacity += kSiloSpiceCapacity;
			}
		}
		if (player->spiceReal > player->spiceCapacity) {
			if (player->spiceDrip >= 0) {
				player->spiceDrip = 0;
				player->spiceReal = player->spiceCapacity;
			} else {
				player->spiceDrip += player->spiceReal - player->spiceCapacity;
				player->spiceReal = player->spiceCapacity;
			}
		}
	}
}

// 0x0044ACA0
void DoUpdates(void)
{
	DoOrders();
	ModelUpdates();
	DoRepairs();
	DoPower();
	DoCash();
}

// 0x0044ACC0
void LoadColors(void)
{
	RGBQUAD colors[] = {
		{ 0x00, 0xC8, 0x00, 0 },
		{ 0x00, 0xDC, 0xDC, 0 },
		{ 0x00, 0x00, 0xC8, 0 },
		{ 0x00, 0x00, 0x00, 0 },
		{ 0xA5, 0xB5, 0xC6, 0 },
		{ 0xC8, 0x00, 0x00, 0 },
		{ 0xA0, 0x96, 0x96, 0 },
		{ 0x00, 0x96, 0x00, 0 },
		{ 0xC8, 0x96, 0x96, 0 },
		{ 0x1E, 0x1E, 0x1E, 0 },
		{ 0x32, 0x32, 0x3C, 0 },
		{ 0x46, 0x46, 0x46, 0 },
		{ 0x64, 0x64, 0x64, 0 },
	};
	if (gBitsPerPixel == eImageBitDepthRGB16) {
		gColorDarkGreen16 = RGB24ToRGB16(gPixelFormat, colors[0]);
		gColorYellow16 = RGB24ToRGB16(gPixelFormat, colors[1]);
		gColorDarkRed16 = RGB24ToRGB16(gPixelFormat, colors[2]);
		gColorBlack16 = RGB24ToRGB16(gPixelFormat, colors[3]);
		gColorTan16 = RGB24ToRGB16(gPixelFormat, colors[4]);
		gColorDarkBlue16 = RGB24ToRGB16(gPixelFormat, colors[5]);
		gColorBlueGrey16 = RGB24ToRGB16(gPixelFormat, colors[6]);
		gColorMutedGreen16 = RGB24ToRGB16(gPixelFormat, colors[7]);
		gColorLightBlue16 = RGB24ToRGB16(gPixelFormat, colors[8]);
		gRadarSandColor16 = RGB24ToRGB16(gPixelFormat, colors[9]);
		gRadarDriveOnColor16 = RGB24ToRGB16(gPixelFormat, colors[10]);
		gRadarNotDriveOnColor16 = RGB24ToRGB16(gPixelFormat, colors[11]);
		gRadarSpiceColor16 = RGB24ToRGB16(gPixelFormat, colors[12]);
	} else {
		gColorDarkGreen8 = RGB24ToPal(0, 50, 0, gImagePalette, false, false, true);
		gColorYellow8 = RGB24ToPal(55, 55, 0, gImagePalette, false, false, true);
		gColorDarkRed8 = RGB24ToPal(50, 0, 0, gImagePalette, false, false, true);
		gColorBlack8 = RGB24ToPal(0, 0, 0, gImagePalette, false, false, true);
		gColorTan8 = RGB24ToPal(49, 45, 41, gImagePalette, false, false, true);
		gColorDarkBlue8 = RGB24ToPal(0, 0, 50, gImagePalette, false, false, true);
		gColorBlueGrey8 = RGB24ToPal(37, 37, 40, gImagePalette, false, false, true);
		gColorMutedGreen8 = RGB24ToPal(0, 37, 0, gImagePalette, false, false, true);
		gColorLightBlue8 = RGB24ToPal(37, 37, 50, gImagePalette, false, false, true);
		gRadarSandColor8 = RGB24ToPal(7, 7, 7, gImagePalette, false, false, true);
		gRadarDriveOnColor8 = RGB24ToPal(15, 12, 12, gImagePalette, false, false, true);
		gRadarNotDriveOnColor8 = RGB24ToPal(17, 17, 17, gImagePalette, false, false, true);
		gRadarSpiceColor8 = RGB24ToPal(25, 25, 25, gImagePalette, false, false, true);
	}
}

// 0x0044B090
void InitDirectionTables(void)
{
	for (u4 magnitude = 0; magnitude < ARRAY_SIZE(gSinValues[0]); magnitude++) {
		for (u4 direction = 0; direction < kFacingCount; direction++) {
			double angle = direction * kRadiansPerTurn;
			angle /= kFacingCount;
			gSinValues[direction][magnitude] = sin(angle) * (magnitude * (kPositionOnePixel / kDirectionStepsPerPixel));
			gCosValues[direction][magnitude] = cos(angle) * (magnitude * (kPositionOnePixel / kDirectionStepsPerPixel));
		}
	}
	for (u4 degree = 0; degree < kIconSweepQuarterTurn; degree++) {
		double angle = degree * kRadiansPerTurn;
		gTangentValues[degree] = tan(angle / kIconSweepFullTurn) * 256.0;
	}
	gTangentValues[kIconSweepQuarterTurn] = gTangentValues[kIconSweepLastTangent];
}

// 0x0044B170
void AssignSelectedUnitGroup(u1 group)
{
	u4 selected = 0;
	TSide *player = GetSide(gSideId);
	TObject *unitObject;
	for (unitObject = player->unitHead; unitObject != NULL; unitObject = unitObject->next) {
		if (unitObject->unit.selectedGroup) {
			selected++;
		}
	}
	if (selected != 0) {
		for (unitObject = player->unitHead; unitObject != NULL; unitObject = unitObject->next) {
			if (unitObject->unit.aiGroup == group) {
				unitObject->unit.aiGroup = kNoAIGroup;
			}
			if (unitObject->unit.selectedGroup) {
				unitObject->unit.aiGroup = group;
			}
		}
	}
}

// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x80041094
void CheckGameOver(void)
{
	bf othersGone = true;
	bf playerGone = false;
	if (gGameTicks & 0x7F) return;
	TSide *player;
	for (u1 side = 0; side < kMaxSides; side++) {
		player = GetSide(side);
		if (side != gSideId) {
			if (player->active == true && (player->buildingHead || player->unitHead)) othersGone = false;
		} else {
			if (!player->buildingHead && !player->unitHead) playerGone = true;
		}
	}
	if (othersGone) gGameState = GameStateBriefing;
	if (playerGone) gGameState = GameStateBriefing;
}

// 0x0044B1D0
void SellBuildingImmediately(TBuilding *building, u2 index, TSide *side)
{
	SetBuildingState(building, eBuildingStateDestroyed);
	building->flags |= BFLAGS_REFUNDONREMOVAL;
}

// NO_OUT_OF_LINE_COUNTERPART
/// #DECOMP PSX 0x800411C4
u2 FindOtherBuildingOfType(u1 type, u1 side, u2 index)
{
	for (TObject *buildingObject = GetSide(side)->buildingHead; buildingObject; buildingObject = buildingObject->next) {
		if (buildingObject->building.type == type && buildingObject->index != index) return buildingObject->index;
	}
	return kNoPoolIndex;
}

// 0x0044B1F0
void BuildingSetPrimary(u1 side, u2 index)
{
	TSide *player = GetSide(side);
	TBuilding *building = GetBuilding(side, index);
	if (building == NULL) {
		return;
	}

	switch (gBuildingTemplateAttributes[building->type].behavior) {
	case eBuildingBehaviorConstruction:
		if (player->primaryConyard == kNoPoolIndex) {
			DebugFatal("MAIN.CPP", "NO PRIMARY CY EXISTS, BUT BUILDING DOES");
		}
		player->objectArray[player->primaryConyard].building.flags &= ~(BFLAGS_PRIMARY | BFLAGS_ANIMATIONLOOPING);
		player->primaryConyard = index;
		player->objectArray[player->primaryConyard].building.flags |= BFLAGS_PRIMARY;
		break;
	case eBuildingBehaviorLightFactory:
		if (player->primaryLightFactory == kNoPoolIndex) {
			DebugFatal("MAIN.CPP", "NO PRIMARY LIGHT FACTORY EXISTS, BUT BUILDING DOES");
		}
		player->objectArray[player->primaryLightFactory].building.flags &= ~(BFLAGS_PRIMARY | BFLAGS_ANIMATIONLOOPING);
		player->primaryLightFactory = index;
		player->objectArray[player->primaryLightFactory].building.flags |= BFLAGS_PRIMARY;
		break;
	case eBuildingBehaviorHeavyFactory:
		if (player->primaryHeavyFactory == kNoPoolIndex) {
			DebugFatal("MAIN.CPP", "NO PRIMARY HEAVY FACTORY EXISTS, BUT BUILDING DOES");
		}
		player->objectArray[player->primaryHeavyFactory].building.flags &= ~(BFLAGS_PRIMARY | BFLAGS_ANIMATIONLOOPING);
		player->primaryHeavyFactory = index;
		player->objectArray[player->primaryHeavyFactory].building.flags |= BFLAGS_PRIMARY;
		break;
	case eBuildingBehaviorHighTechFactory:
		if (player->primaryHighTech == kNoPoolIndex) {
			DebugFatal("MAIN.CPP", "NO PRIMARY HITECH EXISTS, BUT BUILDING DOES");
		}
		player->objectArray[player->primaryHighTech].building.flags &= ~(BFLAGS_PRIMARY | BFLAGS_ANIMATIONLOOPING);
		player->primaryHighTech = index;
		player->objectArray[player->primaryHighTech].building.flags |= BFLAGS_PRIMARY;
		break;
	case eBuildingBehaviorAtreidesHighTechFactory:
		if (player->primaryAtHighTech == kNoPoolIndex) {
			DebugFatal("MAIN.CPP", "NO PRIMARY AT_HITECH EXISTS, BUT BUILDING DOES");
		}
		player->objectArray[player->primaryAtHighTech].building.flags &= ~(BFLAGS_PRIMARY | BFLAGS_ANIMATIONLOOPING);
		player->primaryAtHighTech = index;
		player->objectArray[player->primaryAtHighTech].building.flags |= BFLAGS_PRIMARY;
		break;
	case eBuildingBehaviorBarracks:
		if (player->primaryBarracks == kNoPoolIndex) {
			DebugFatal("MAIN.CPP", "NO PRIMARY BARRACKS EXISTS, BUT BUILDING DOES");
		}
		player->objectArray[player->primaryBarracks].building.flags &= ~(BFLAGS_PRIMARY | BFLAGS_ANIMATIONLOOPING);
		player->primaryBarracks = index;
		player->objectArray[player->primaryBarracks].building.flags |= BFLAGS_PRIMARY;
		break;
	case eBuildingBehaviorWOR:
		if (player->primaryWor == kNoPoolIndex) {
			DebugFatal("MAIN.CPP", "NO PRIMARY WOR EXISTS, BUT BUILDING DOES");
		}
		player->objectArray[player->primaryWor].building.flags &= ~BFLAGS_PRIMARY;
		player->primaryWor = index;
		player->objectArray[player->primaryWor].building.flags |= BFLAGS_PRIMARY;
		break;
	case eBuildingBehaviorStarPort:
		if (player->primaryStarport == kNoPoolIndex) {
			DebugFatal("MAIN.CPP", "NO PRIMARY STARPORT EXISTS, BUT BUILDING DOES");
		}
		player->objectArray[player->primaryStarport].building.flags &= ~BFLAGS_PRIMARY;
		player->primaryStarport = index;
		player->objectArray[player->primaryStarport].building.flags |= BFLAGS_PRIMARY;
		break;
	case eBuildingBehaviorAtreidesPalace:
		if (player->fPrimaryAtreidesPalace == kNoPoolIndex) {
			DebugFatal("MAIN.CPP", "NO PRIMARY A. PALACE EXISTS, BUT BUILDING DOES");
		}
		player->objectArray[player->fPrimaryAtreidesPalace].building.flags &= ~BFLAGS_PRIMARY;
		player->fPrimaryAtreidesPalace = index;
		player->objectArray[player->fPrimaryAtreidesPalace].building.flags |= BFLAGS_PRIMARY;
		break;
	case eBuildingBehaviorHarkonnenPalace:
		if (player->fPrimaryHarkonnenPalace == kNoPoolIndex) {
			DebugFatal("MAIN.CPP", "NO PRIMARY A. PALACE EXISTS, BUT BUILDING DOES");
		}
		player->objectArray[player->fPrimaryHarkonnenPalace].building.flags &= ~BFLAGS_PRIMARY;
		player->fPrimaryHarkonnenPalace = index;
		player->objectArray[player->fPrimaryHarkonnenPalace].building.flags |= BFLAGS_PRIMARY;
		break;
	case eBuildingBehaviorOrdosPalace:
		if (player->fPrimaryOrdosPalace == kNoPoolIndex) {
			DebugFatal("MAIN.CPP", "NO PRIMARY A. PALACE EXISTS, BUT BUILDING DOES");
		}
		player->objectArray[player->fPrimaryOrdosPalace].building.flags &= ~BFLAGS_PRIMARY;
		player->fPrimaryOrdosPalace = index;
		player->objectArray[player->fPrimaryOrdosPalace].building.flags |= BFLAGS_PRIMARY;
		break;
	default:
		return;
	}
}

#define kTooltipMouseMargin 10
#define kSidebarButtonTooltipY 160

static inline u4 GetSidebarIconColumn(s4 left)
{
	return (gMousePos.x - left) / (u4)gSidebarIconWidth;
}

static inline u4 GetSidebarIconRow(s4 top)
{
	return (gMousePos.y - top) / (u4)gSidebarIconRowSpacing;
}

// 0x0044B5C0
void HandleTooltips(void)
{
	TSide *player = GetSide(gSideId);
	gTooltipData.visible = false;
	s4 x = 0;
	s4 y = 0;
	const ch *text = NULL;
	u4 rightLimit = 0;
	us4 bottomLimit = 0;
	/// #BUG The wsprintfA and strcpy calls into textBuffer are unbounded.
	ch textBuffer[200];
	u1 otherSide;
	u2 otherIndex;

	if (gMousePos.x > 0 && gMousePos.x < gViewportWidth && gMousePos.y > gTabHeight && gMousePos.y < gScreenClipHeight) {
		if (gTooltipData.lastWorldX == MOUSE_WORLD_X(gMousePos.x) &&
			gTooltipData.lastWorldY == gMousePos.y + gViewportY) {
			x = gMousePos.x + 14;
			y = gMousePos.y + 14;
			/// #BUG Neither tile coordinate has a lower-bound guard.
			us4 tileX = MOUSE_TILE_X(gMousePos.x);
			us4 tileY = MOUSE_TILE_Y(gMousePos.y);
			if (++gTooltipData.hoverFrameCount >= kTooltipHoverFrames) {
				if (tileX >= gGameMap.width || tileY >= gGameMap.height) {
					DebugFatal("MAIN.CPP", "TOOLTIPS: Map item out of range");
				}
				if ((gGameMap.map[tileX + gCellRows[tileY]].shroudIndex & kMapShroudShapeMask) == kMapHiddenShroudShape && gShroudEnabled) {
					gTooltipData.visible = true;
					gTooltipData.detailValue = -1;
					gTooltipData.color = gTooltipColor;
					rightLimit = gViewportWidth;
					bottomLimit = gScreenClipHeight;
					text = GetTextString(gUnrevealedTooltipTextID, true);
				} else {
					TUnit *unit = GetUnitOnTile(MOUSE_WORLD_X(gMousePos.x), MOUSE_WORLD_Y(gMousePos.y), &otherSide, &otherIndex, false);
					if (unit != NULL) {
						if (!gFullscreen) {
							gTooltipData.visible = true;
							gTooltipData.detailValue = -1;
							gTooltipData.color = gTooltipColor;
							rightLimit = gViewportWidth;
							bottomLimit = gScreenClipHeight;
							wsprintfA(textBuffer, "%s, Side %d, Index %d, State %d RMode %d",
								GetTextString(gUnitTooltipTextIDs[gUnitTemplateAttributes[unit->type].logicalGroup], false),
								otherSide, otherIndex, unit->state, unit->routeMode);
							text = textBuffer;
						} else {
							u1 relation = gDiplomacy[gSideId][otherSide];
							if (relation == eSideDiplomacyFriendly) {
								gTooltipData.visible = true;
								gTooltipData.detailValue = -1;
								gTooltipData.color = gTooltipColor;
								rightLimit = gViewportWidth;
								bottomLimit = gScreenClipHeight;
								text = GetTextString(gUnitTooltipTextIDs[gUnitTemplateAttributes[unit->type].logicalGroup], false);
							} else if ((unit->flags & UFLAGS_STEALTH) == 0) {
								gTooltipData.visible = true;
								gTooltipData.detailValue = -1;
								gTooltipData.color = gTooltipColor;
								if (relation == eSideDiplomacyNeutral) {
									rightLimit = gViewportWidth;
									bottomLimit = gScreenClipHeight;
									text = GetTextString(gNeutralUnitTooltipTextID, true);
								} else {
									rightLimit = gViewportWidth;
									bottomLimit = gScreenClipHeight;
									text = GetTextString(gEnemyUnitTooltipTextID, true);
								}
							}
						}
					} else if (GetBuildingOnTile(tileX, tileY, &otherSide, &otherIndex)) {
						if (gIsNetworkGame && !gFullscreen) {
							gTooltipData.visible = true;
							gTooltipData.detailValue = -1;
							gTooltipData.color = gTooltipColor;
							rightLimit = gViewportWidth;
							bottomLimit = gScreenClipHeight;
							/// #BUG The debug tooltip labels a building index as a unit.
							wsprintfA(textBuffer, "Unit Index %d: side %d", otherIndex, otherSide);
							text = textBuffer;
						} else {
							u1 relation = gDiplomacy[gSideId][otherSide];
							gTooltipData.visible = true;
							rightLimit = gViewportWidth;
							bottomLimit = gScreenClipHeight;
							if (relation == eSideDiplomacyFriendly) {
								gTooltipData.color = gTooltipColor;
								text = GetTextString(gBuildingTooltipTextIDs[gBuildingTemplateAttributes[
									GetSide(otherSide)->objectArray[otherIndex].building.type].logicalGroup], false);
								gTooltipData.detailValue = -1;
							} else {
								gTooltipData.detailValue = -1;
								gTooltipData.color = gTooltipColor;
								if (relation == eSideDiplomacyNeutral) {
									text = GetTextString(gNeutralBuildingTooltipTextID, true);
								} else {
									text = GetTextString(gEnemyBuildingTooltipTextID, true);
								}
							}
						}
					} else {
						gTooltipData.color = gTerrainTooltipColor;
						if (gGameMap.map[tileX + gCellRows[tileY]].tileIndex >= kTilesetResourceCount) {
							DebugFatal("MAIN.CPP", "TT: INVALID TILE");
						}
						text = GetTextString(gMapTileTooltips[gGameMap.map[tileX + gCellRows[tileY]].tileIndex], false);
						if (text != NULL) {
							gTooltipData.visible = true;
							gTooltipData.detailValue = -1;
							rightLimit = gViewportWidth;
							bottomLimit = gScreenClipHeight;
						}
					}
				}
			}
		}
	} else if (gMousePos.x > gSidebarStrip1X && gMousePos.x < gSidebarStrip2X + gSidebarIconWidth &&
		gMousePos.y > gSidebarStrip1Y && gMousePos.y < gSidebarStrip1Y + gSidebarIconCount * gSidebarIconRowSpacing) {
		u4 row;
		x = gSidebarStrip1X + GetSidebarIconColumn(gSidebarStrip1X) * gSidebarIconWidth + ((u4)gSidebarIconWidth >> 1);
		y = gSidebarStrip1Y + GetSidebarIconRow(gSidebarStrip1Y) * gSidebarIconImageHeight + ((u4)gSidebarIconImageHeight >> 1);
		switch (gTacticalData.sidebarMode) {
		case eTooltipSidebarUpgrades:
			{
				row = min(1, GetSidebarIconColumn(gSidebarStrip1X)) + 2 * GetSidebarIconRow(gSidebarStrip1Y);
				if (row > kUpgradeSlotCount - 1) {
					row = kUpgradeSlotCount - 1;
				}
				s4 type = player->upgradeTypes[row];
				if (type == -1) {
					break;
				}
				if (player->buildingCounts[gBuildingTemplateAttributes[type].logicalGroup] == 0) {
					break;
				}
				text = GetTextString(gBuildingTooltipTextIDs[gBuildingTemplateAttributes[type].logicalGroup], false);
				if (CanBuildingBeUpgraded(gSideId, gBuildingTemplateAttributes[player->upgradeTypes[row]].logicalGroup)) {
					type = player->upgradeTypes[row];
					u4 level = player->buildingUpgradeLevels[gBuildingTemplateAttributes[type].logicalGroup];
					gTooltipData.detailValue = gBuildingTemplateAttributes[type].costs[level + 1];
				} else {
					gTooltipData.detailValue = 0;
				}
				gTooltipData.color = gTooltipColor;
				gTooltipData.visible = true;
				rightLimit = row & 1 ? gSidebarStrip2X : gSidebarStrip1X;
				bottomLimit = gScreenClipHeight;
			}
			break;
		case eTooltipSidebarUnitOffers:
			{
				row = min(1, GetSidebarIconColumn(gSidebarStrip1X)) + 2 * GetSidebarIconRow(gSidebarStrip1Y);
				s4 type = player->starportTypes[row];
				if (type == -1) {
					break;
				}
				text = GetTextString(gUnitTooltipTextIDs[gUnitTemplateAttributes[type].logicalGroup], false);
				gTooltipData.detailValue = player->starportPrices[player->starportTypes[row]];
				gTooltipData.color = gTooltipColor;
				gTooltipData.visible = true;
				rightLimit = row & 1 ? gSidebarStrip2X : gSidebarStrip1X;
				bottomLimit = gScreenClipHeight;
			}
			break;
		default:
			if (gMousePos.x < gSidebarStrip1X + gSidebarIconWidth) {
				row = GetSidebarIconRow(gSidebarStrip1Y) + gTacticalData.buildingScroll;
				s4 type = player->buildingIcons[row];
				if (type == -1) {
					break;
				}
				text = GetTextString(gBuildingTooltipTextIDs[gBuildingTemplateAttributes[type].logicalGroup], false);
				gTooltipData.detailValue = GetBuildingCost(player->buildingIcons[row], 0, gSideId);
				gTooltipData.color = gTooltipColor;
				gTooltipData.visible = true;
				rightLimit = gSidebarStrip1X;
				bottomLimit = gScreenClipHeight;
			} else if (gMousePos.x > gSidebarStrip2X && gMousePos.y > gSidebarStrip2Y &&
				gMousePos.y < gSidebarStrip2Y + gSidebarIconCount * gSidebarIconRowSpacing) {
				row = GetSidebarIconRow(gSidebarStrip2Y) + gTacticalData.unitScroll;
				s4 type = player->unitIcons[row];
				if (type == -1) {
					break;
				}
				text = GetTextString(gUnitTooltipTextIDs[gUnitTemplateAttributes[type].logicalGroup], false);
				gTooltipData.detailValue = GetUnitCost(player->unitIcons[row], gSideId);
				gTooltipData.color = gTooltipColor;
				gTooltipData.visible = true;
				rightLimit = gSidebarStrip2X;
				bottomLimit = gScreenClipHeight;
			}
			break;
		}
	} else if (gTooltipData.lastWorldX == MOUSE_WORLD_X(gMousePos.x) &&
		gTooltipData.lastWorldY == gViewportY + gMousePos.y &&
		++gTooltipData.hoverFrameCount >= kTooltipHoverFrames) {
		if (HandleSidebarButton(eSidebarButtonRepair, false)) {
			text = GetTextString(GetTextID("REPAIR"), false);
			gTooltipData.detailValue = 0;
			gTooltipData.color = gTooltipColor;
			rightLimit = gSidebarButtons[eSidebarButtonRepair].x;
			bottomLimit = gScreenClipHeight;
			gTooltipData.visible = true;
			x = gSidebarButtons[eSidebarButtonRepair].x;
			y = kSidebarButtonTooltipY;
		} else if (HandleSidebarButton(eSidebarButtonSell, false)) {
			text = GetTextString(GetTextID("SELLBUILDING"), false);
			gTooltipData.detailValue = 0;
			gTooltipData.color = gTooltipColor;
			rightLimit = gSidebarButtons[eSidebarButtonSell].x;
			bottomLimit = gScreenClipHeight;
			gTooltipData.visible = true;
			x = gSidebarButtons[eSidebarButtonSell].x;
			y = kSidebarButtonTooltipY;
		} else if (gGameType != GameTypeCampaign && HandleSidebarButton(eSidebarButtonRadarScoreToggle, false)) {
			text = GetTextString(GetTextID("MapToggle"), false);
			gTooltipData.detailValue = 0;
			gTooltipData.color = gTooltipColor;
			rightLimit = gSidebarButtons[eSidebarButtonRadarScoreToggle].x;
			bottomLimit = gScreenClipHeight;
			gTooltipData.visible = true;
			x = gSidebarButtons[eSidebarButtonRadarScoreToggle].x;
			y = kSidebarButtonTooltipY;
		} else if (HandleSidebarButton(eSidebarButtonGuard, false)) {
			text = GetTextString(GetTextID("GUARD"), false);
			gTooltipData.detailValue = 0;
			gTooltipData.color = gTooltipColor;
			rightLimit = gSidebarButtons[eSidebarButtonGuard].x;
			bottomLimit = gScreenClipHeight;
			gTooltipData.visible = true;
			x = gSidebarButtons[eSidebarButtonGuard].x;
			y = kSidebarButtonTooltipY;
		} else if (HandleSidebarButton(eSidebarButtonRetreat, false)) {
			text = GetTextString(GetTextID("RETREAT"), false);
			gTooltipData.detailValue = 0;
			gTooltipData.color = gTooltipColor;
			rightLimit = gSidebarButtons[eSidebarButtonRetreat].x;
			bottomLimit = gScreenClipHeight;
			gTooltipData.visible = true;
			x = gSidebarButtons[eSidebarButtonRetreat].x;
			y = kSidebarButtonTooltipY;
		} else {
			if (gMousePos.x >= gPowerBarX && gMousePos.y >= gPowerBarY &&
				gMousePos.x <= gPowerBarX + gPowerBarImages[eDisplayPowerBarBackground]->width && gMousePos.y <= gScreenClipHeight) {
				s4 percent = GetSide(gSideId)->powerPercent;
				wsprintfA(textBuffer, "%s %d%%", GetTextString(GetTextID("POWER"), false), percent);
				text = textBuffer;
				gTooltipData.detailValue = 0;
				gTooltipData.color = gTooltipColor;
				rightLimit = gPowerBarX;
				bottomLimit = gScreenClipHeight;
				gTooltipData.visible = true;
				x = gMousePos.x;
				y = gMousePos.y;
			}
		}

	}
	if (text == NULL) {
		gTooltipData.visible = false;
	}
	if (gTooltipData.visible) {
		strcpy(gTooltipData.text, text);
		if (gTooltipData.detailValue != -1) {
			wsprintfA(gTooltipData.detailText, "$%d", gTooltipData.detailValue);
		}
		gTooltipData.mouseRect.left = gMousePos.x - kTooltipMouseMargin;
		gTooltipData.mouseRect.right = gMousePos.x + kTooltipMouseMargin;
		gTooltipData.mouseRect.top = gMousePos.y - kTooltipMouseMargin;
		/// #BUG The tooltip rectangle has zero height. Its top and bottom are both above the mouse.
		gTooltipData.mouseRect.bottom = gMousePos.y - kTooltipMouseMargin;
		gTooltipData.visible = true;
		gTooltipData.left = x;
		gTooltipData.top = y;
		gTooltipData.savedRect.left = x;
		gTooltipData.savedRect.top = y;
		gTooltipData.savedRect.right = gTooltipData.left + GL_GetStringWidth(gTooltipData.text, 0) + 5;
		gTooltipData.savedRect.bottom = gTooltipData.top + (u1)GL_GetFontHeight(0) + 2;
		gTooltipData.bodyRect = gTooltipData.savedRect;
		if (gTooltipData.detailValue == 0) {
			gTooltipData.detailValue = -1;
		}
		if (gTooltipData.detailValue == -1) {
			gTooltipData.detailRect = gTooltipData.savedRect;
		} else {
			gTooltipData.detailRect.left = gTooltipData.savedRect.left;
			gTooltipData.detailRect.right = gTooltipData.detailRect.left + GL_GetStringWidth(gTooltipData.detailText, 0) + 5;
			gTooltipData.detailRect.top = gTooltipData.savedRect.bottom - 1;
			gTooltipData.detailRect.bottom = gTooltipData.detailRect.top + (u1)GL_GetFontHeight(0);
		}
		gTooltipData.savedRect.bottom = gTooltipData.detailRect.bottom;
		us4 rightEdge = gTooltipData.savedRect.right;
		if (gTooltipData.detailValue != -1 && rightEdge <= gTooltipData.detailRect.right) {
			rightEdge = gTooltipData.detailRect.right;
		}
		gTooltipData.savedRect.right = max(gTooltipData.detailRect.right, gTooltipData.bodyRect.right);
		if (gTooltipData.detailRect.bottom > bottomLimit) {
#if DUNE_PATCH <= 102
			gTooltipData.top += bottomLimit - gTooltipData.detailRect.bottom;
			gTooltipData.bodyRect.top += bottomLimit - gTooltipData.detailRect.bottom;
			gTooltipData.bodyRect.bottom += bottomLimit - gTooltipData.detailRect.bottom;
			gTooltipData.detailRect.top += bottomLimit - gTooltipData.detailRect.bottom;
			gTooltipData.detailRect.bottom = bottomLimit;
			gTooltipData.savedRect.top += bottomLimit - gTooltipData.savedRect.bottom;
			gTooltipData.savedRect.bottom = bottomLimit;
#else
			s4 offset = bottomLimit - gTooltipData.detailRect.bottom;
			gTooltipData.top += offset;
			gTooltipData.bodyRect.top += offset;
			gTooltipData.bodyRect.bottom += offset;
			gTooltipData.detailRect.top += offset;
			gTooltipData.detailRect.bottom += offset;
			gTooltipData.savedRect.top += offset;
			gTooltipData.savedRect.bottom = bottomLimit;
#endif
		}
		if (rightEdge > rightLimit) {
			gTooltipData.left += rightLimit - rightEdge;
			gTooltipData.bodyRect.left += rightLimit - rightEdge;
			gTooltipData.bodyRect.right += rightLimit - rightEdge;
			gTooltipData.detailRect.left += rightLimit - rightEdge;
			gTooltipData.detailRect.right += rightLimit - rightEdge;
			gTooltipData.savedRect.left += rightLimit - rightEdge;
			gTooltipData.savedRect.right += rightLimit - rightEdge;
		}
		gTooltipData.savedImage = gTooltipScratchImage;
		gTooltipScratchImage->width = gTooltipData.savedRect.right - gTooltipData.savedRect.left;
		gTooltipScratchImage->height = gTooltipData.savedRect.bottom - gTooltipData.savedRect.top;
	}
	if (!gTooltipData.visible && gTooltipData.savedImage != NULL) {
		gTooltipData.savedImage = NULL;
		gTooltipData.hoverFrameCount = 0;
	}
	gTooltipData.lastWorldX = MOUSE_WORLD_X(gMousePos.x);
	gTooltipData.lastWorldY = gViewportY + gMousePos.y;
}

// 0x0044C420
void SetMouseCursor(s4 cursor)
{
	if (gUIMgr->fReplacementMode) {
		gMouseCursorId = eCursorDefault;
		gRequestedMouseCursorId = cursor;
	} else {
		gRequestedMouseCursorId = cursor;
		gMouseCursorId = cursor;
	}
}

// 0x0044C460
void RestartGame(void)
{
	gRestartGame = true;
	gUIMgr->QueueMenu(eUICommandQuitMenu, "", 0);
}

// 0x0044C480
void RevealMap(void)
{
#if DUNE_PATCH > 102
	if (gLastMapShroudChecksum != GetMapShroudChecksum()) {
		gPlayerCheatReportFlags[gSideId] |= CHEATREPORTFLAGS_SHROUDOFF;
	}
#endif
	us4 x;
	for (us4 y = 0; y < gGameMap.height; y++) {
		for (x = 0; x < gGameMap.width; x++) {
			gGameMap.map[x + gCellRows[y]].shroudIndex = 0;
		}
	}
#if DUNE_PATCH > 102
	gLastMapShroudChecksum = GetMapShroudChecksum();
#endif
}

// 0x0044C4F0
void RecordPlayerDefeat(u1 side)
{
	if (gDeadOrder[side] == 0xFF) {
		gDeadOrder[side] = gDeadOrderCount++;
	}
}

// 0x0044C520
void RecordDefeatedPlayers(void)
{
	for (u1 side = 0; side < kMaxSides; side++) {
		if (gBuildingsExist[side] == false && gUnitsExist[side] == false) {
			RecordPlayerDefeat(side);
		}
	}
}

// 0x0044C560
void ClearScreen(void)
{
	RECT rect;
	DDBLTFX fill;
	fill.dwSize = sizeof(fill);
	fill.dwFillColor = 0;
	SetRect(&rect, 0, 0, gScreenWidth, gScreenHeight);
	PrimaryVideoSurface->Blt(&rect, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &fill);
	if (gBackBufferSurface != NULL) {
		gBackBufferSurface->Blt(&rect, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &fill);
	}
}

#if DUNE_PATCH > 102
// 0x0044C5E0
void DrawDrawOfferStatus(TImage *image)
{
	if (gLocalDrawOffered && !gRemoteDrawOffered) {
		GL_DrawString(image, GetTextString(GetTextID("OfferingADraw"), true), 20, 370, 0,
			gColourTable[GetColourID("White")]->colour, kFontNativeColorFromRGB);
	} else if (!gLocalDrawOffered && gRemoteDrawOffered) {
		GL_DrawString(image, GetTextString(GetTextID("OfferedADraw"), true), 20, 370, 0,
			gColourTable[GetColourID("White")]->colour, kFontNativeColorFromRGB);
	} else if (gLocalDrawOffered && gRemoteDrawOffered) {
		GL_DrawString(image, GetTextString(GetTextID("DrawAccepted"), true), 20, 370, 0,
			gColourTable[GetColourID("White")]->colour, kFontNativeColorFromRGB);
	}
}
#endif

// 0x00516290
u4 gDirectPlayEnumCount = 0;

// 0x00516298
struct _GUID gDirectPlayFoundGuid = {0};

// 0x005162A8
struct _GUID *gDirectPlayCurrentGuid = 0;

// 0x005162AC Never referenced.
u4 gMainUnknown005162AC = 0;

// 0x005162B0
u1 gFontIndex = 0;

// 0x005162B4
u1 gColorDarkGreen8 = 0;

// 0x005162B8
s2 gColorTan16 = 0;

// 0x005162BC
u1 gColorDarkRed8 = 0;

// 0x005162C0
u1 gColorYellow8 = 0;

// 0x005162C8
TDisplaySidebarButton gSidebarButtons[eSidebarButtonCount] = {0};

// 0x00516430
TDisplayTacticalData gTacticalData = {0};

// 0x00516484
u1 gColorBlack8 = 0;

// 0x00516488
s2 gColorLightBlue16 = 0;

// 0x00516490
TDisplayOverlayExplosion gOverlayExplosions[kMaxOverlayExplosions] = {0};

// 0x00516530
u2 gRadarNotDriveOnColor16 = 0;

// 0x00516534
u1 gColorLightBlue8 = 0;

// 0x00516538
s2 gColorYellow16 = 0;

// 0x0051653C
s2 gColorDarkRed16 = 0;

// 0x00516540
s4 gMainEndDelay = 0;

// 0x00516548
ch gMainSaveGameName[100] = {0};

// 0x005165B0
u1 gMainGroupKeyLatches[10] = {0};

// 0x005165BC
u1 gColorTan8 = 0;

// 0x005165C0
u2 gRadarDriveOnColor16 = 0;

// 0x005165C8
ch gMissionAttribFileName[200] = {0};

// 0x00516690
s2 gColorDarkGreen16 = 0;

// 0x00516694
s2 gColorMutedGreen16 = 0;

// 0x00516698
u1 gColorMutedGreen8 = 0;

// 0x005166A0
ch gMissionBloxFileName[200] = {0};

// 0x00516768
u1 gColorBlueGrey8 = 0;

// 0x0051676C
u1 gFontPalIndex1 = 0;

// 0x00516770
s4 gMapTileTooltips[kTilesetResourceCount] = {0};

// 0x005173F0
u2 gRadarSandColor16 = 0;

// 0x005173F4
s4 gGameTicks = 0;

// 0x005173F8
s4 gNeutralUnitTooltipTextID = 0;

// 0x005173FC
u1 gRadarDriveOnColor8 = 0;

// 0x00517400
bf gMainMissionResolved = false;

// 0x00517408
s4 gUnitTooltipTextIDs[kMaxAllowableUnitTypes] = {0};

// 0x005174F8
s2 gColorBlack16 = 0;

// 0x005174FC
RGBQUAD gTooltipColor = {0};

#if DUNE_PATCH > 102
// 0x00517500
u1 gPlayerCheatReportFlags[kMaxSides] = {0};
#endif

// 0x00517508
TDisplayTooltipData gTooltipData = {0};

// 0x005175C8
TImage *gTooltipScratchImage = 0;

// 0x005175CC
u1 gFontPalIndex2 = 0;

// 0x005175D0
RGBQUAD gTerrainTooltipColor = {0};

// 0x005175D4
s4 gNeutralBuildingTooltipTextID = 0;

// 0x005175D8
u1 gSideColourIDs[kMaxSides] = {0};

// 0x005175E0
s4 gUnrevealedTooltipTextID = 0;

// 0x005175E4
s2 gColorBlueGrey16 = 0;

// 0x005175E8
s4 gBuildingTooltipTextIDs[kMaxAllowableBuildingTypes] = {0};
LAYOUT_CHECK(MainStateBufferExtentsCheck, sizeof(gUnitTooltipTextIDs) == 240 && sizeof(gBuildingTooltipTextIDs) == 400);

// 0x00517778
s4 gEnemyUnitTooltipTextID = 0;

// 0x0051777C
u1 gColorDarkBlue8 = 0;

// 0x00517780
u1 gRadarSpiceColor8 = 0;

// 0x00517784
s4 gEnemyBuildingTooltipTextID = 0;

// 0x00517788
s2 gColorDarkBlue16 = 0;

// 0x0051778C
u1 gRadarSandColor8 = 0;

// 0x00517790
u1 gRadarNotDriveOnColor8 = 0;

// 0x00517798
u1 gClosestPalette[256] = {0};

// 0x00517898
u2 gRadarSpiceColor16 = 0;

// 0x0051789C
s4 gRequestedMouseCursorId = 0;

// 0x005178A0
bf gLostSomePlayers = false;

// 0x005178A4
bf gJumpToWOLLogin = false;

// 0x005178A8
bf gMissionFailed = false;

// 0x005178AC
bf gUIBlitRequested = false;

// 0x005178B0
u1 gUIBlitHoldCount = 0;

// 0x005178B4
TImage *gBackBuf = 0;

// 0x005178B8
bf gUIMoviePlaying = false;

// 0x005178BC
bf gLoadSavedGame = false;

// 0x005178C0
s4 gLoadFileID = 0;

// 0x005178C4
bf gDisplayDebugScores = false;

// 0x005178C8
bf gMainDebugTiles = false;

// 0x005178CC Never referenced.
u4 gMainUnknown005178CC = 0;

// 0x005178D0 Never referenced.
u4 gMainUnknown005178D0 = 0;

// 0x005178D4
s2 gScreenShakeOffset = 0;

// 0x005178D8
u2 gScreenShakes = 0;

// 0x005178E0
ch gModelChatMessageBuffer[200] = {0};

// 0x005179A8
u4 gModelChatMessageTicks = 0;

// 0x005179AC Never referenced.
u4 gMainUnknown005179AC = 0;

// 0x005179B0 Never referenced.
u4 gMainUnknown005179B0 = 0;

// 0x005179B4
bf gModelLatencyFailed = false;

// 0x005179B8 Never referenced.
u4 gMainUnknown005179B8 = 0;

// 0x005179BC
bf gMainEventsBlocked = false;

// 0x005179C0
u2 gModelSyncRandomValue = 0;

// 0x005179C4
bf gMainAIProcessing = false;

// 0x005179C8 Never referenced.
u4 gMainUnknown005179C8 = 0;

// 0x005179CC
bf gForceModelProcessing = false;

// 0x005179D0
bf gGameLoopActive = false;
