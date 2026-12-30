/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#line 11 "C:\\MsDev\\Projects\\July2000\\code\\UIManager.cpp"
#include "error.h"
#include "main.h"
#include "uimanager.h"
#include "uiobject.h"
#include "display.h"
#include "side.h"
#include "setup.h"
#include "winmain.h"
#include "image.h"
#include "graphlib.h"
#include "file.h"
#include "memory.h"
#include "globe.h"
#include "interface.h"
#include "loadsave.h"
#include "mission.h"
#include "network.h"

#include "moviecode/ddstuff.h"
#include "moviecode/movies.h"
#include "networkcode/wolapi/wolapi.h"
#include "networkcode/wolapi/chatdefs.h"
#include "networkcode/wchat.h"
#include "sound.h"
#include "volcheck.h"
#include "wignet.h"
#include "moviecode/monochrm.h"
#include "map.h"

#include <cstdlib>
#include <cstring>
#include <ddraw.h>
#include <io.h>
#include <malloc.h>
#include <mmsystem.h>
#include <time.h>

#define kWOLIconCount 16

enum eCampaignDirection {
	eCampaignDirectionNorth = 0,
	eCampaignDirectionNorthEast = 1,
	eCampaignDirectionEast = 2,
	eCampaignDirectionSouthEast = 3,
	eCampaignDirectionSouth = 4,
	eCampaignDirectionSouthWest = 5,
	eCampaignDirectionWest = 6,
	eCampaignDirectionNorthWest = 7
};

#if DUNE_PATCH <= 102
// 0x00795690
ch gUIMenuMusicName[kMenuTrackFilenameBytes] = {0};
#endif
// 0x00795640
TImage *gUIHandicapIcons[3] = {0};

// 0x00795650
ch gUIMusicName[60] = {0};

#if DUNE_PATCH > 102
// 0x00795690
ch gUIMenuMusicName[kMenuTrackFilenameBytes] = {0};
#endif

#if DUNE_PATCH > 102
// 0x007956A0
ch gUITooltipKey[100] = {0};
#endif

// 0x00795708
TCampaignRecord gCampaignTable[3][10] = {0};

// 0x00797580
DWORD gLastMainMenuTick = 0;

// 0x00797584
DWORD gCurrentMainMenuTick = 0;

// 0x00797588
bf gINetLobbyPending = false;

// 0x0079758C
u1 gINetLobbyCountdown = 0;

// 0x00797590
bf gUIMouseOutsideMenu = false;

// 0x00797594
u1 gMouseCounter = 0;

// 0x00797598
bf gGotWinTimerMessage = false;

// 0x0079759C
CUIManager *gUIMgr = 0;

// 0x007975A0
TColourTableEntry **gColourTable = 0;

// 0x007975A4
u4 gColourTableCount = 0;

// 0x007975A8
TUITextTableEntry **gTextTable = 0;

// 0x007975AC
u4 gTextTableCount = 0;

// 0x007975B0
TMenuTableEntry **gMenuTable = 0;

// 0x007975B4
u4 gMenuTableCount = 0;

// 0x007975B8
TSampleTableEntry **gSampleTable = 0;

// 0x007975BC
u4 gSampleTableCount = 0;

// 0x007975C0
TUIAllocationRecord **gUIAllocationRecords = 0;

// 0x007975C4
u4 gUIAllocationRecordCount = 0;

#if DUNE_PATCH > 102
// 0x007975C8
DWORD gUITooltipTick = 0;
#endif

// 0x007975D0
ch gNetIPAddress[100] = {0};

// 0x00797638
ch gNetMap[100] = {0};

// 0x007976A0
ch gUIMemberNameBuffer[200] = {0};

// 0x00797768
ch gWigNetError[400] = {0};

// 0x007978F8
ch gSendingToPlayer[100] = {0};

// 0x00797960
ch gNetModemPhone[100] = {0};

// 0x007979C8
ch gLastUIError[100] = {0};

// 0x00797A30
ch gSendingPageToPlayer[100] = {0};

// 0x00797A98
ch gMissionCurrentMusicName[10] = {0};

// 0x00797AA8
ch gNetMapDesc[200] = {0};

// 0x00797B70
u1 gDeadOrder[kMaxSides] = {0};

// 0x00797B78 Cleared when the caller ID registry key cannot be opened; never read.
u1 gUICallerIDUnknown00797B78 = 0;

// 0x00797B80 Never referenced.
u1 gUIManagerUnknown00797B80[96] = {0};

// 0x00797BE0
s4 gUINetColours[kPlayerColourCount] = {0};

// 0x00797C00
TScoreData gScoreData[kMaxSides] = {0};

// 0x00797DE0
u1 gNetPlayerSideCopy = 0;

// 0x00797DE4
bf gGameStateIsSaveOrLoad = false;

// 0x00797DE8
bf gDisconnectingWOL = false;

// 0x00797DEC
u4 gBinaryStringsRemaining = 0;

// 0x00797DF0
bf gSpawnedGame = false;

// 0x00797DF4
bf gMusicFound = false;

// 0x00797DF8
u1 gHasLeftGame = 0;

// 0x00797DFC
bf gAITakeoverInNetworkGame = false;

// 0x00797E00
bf gDoLeaveCheck = false;

// 0x00797E04
s4 gLeaveCheckStartTick = 0;

// 0x00797E08
s4 SoundInitialized = 0;

// 0x00797E0C
bf gStorePassword = false;

// 0x00797E10
bf gGameRequest = false;

// 0x00797E14
bf gMainTimeoutClosed = false;

// 0x00797E18
u4 gMainMessageRecipient = 0;

// 0x00797E1C
bf gRestartGame = false;

// 0x00797E20
bf gCancelConnect = false;

// 0x00797E24
u1 gUISettingsAcceptCount = 0;

// 0x00797E28
bf gUIMovieFullscreenRedraw = false;

// 0x00797E2C
bf gCDState = false;

// 0x00797E30
bf gForceNoCD = false;

// 0x00797E34
s4 gGameType = GameTypeCampaign;

// 0x00797E38
u1 gDeadOrderCount = 0;

void UIInitialCDCheck(void);
void LoadWOLIcons(void);
void ConvertToBinary(ch *name);
u4 WriteBinaryString(ch *string, FILE *file);
void FreeWOLIcons(void);
void StartMenuMusic(void);
ch *InitMenuMusic(const ch *previous);
bf TrackForHouse(s4 house, const ch *name);

struct TUIValueDescriptor {
	ch name[60];
	void *global;
	void *handler;
};
LAYOUT_CHECK(TUIValueDescriptorLayoutCheck, sizeof(TUIValueDescriptor) == 0x44 && offsetof(TUIValueDescriptor, global) == 0x3C &&
	offsetof(TUIValueDescriptor, handler) == 0x40);

struct TUIStringDescriptor {
	ch name[60];
	ch *global;
	void (*handler)(const ch *value);
};
LAYOUT_CHECK(TUIStringDescriptorLayoutCheck, sizeof(TUIStringDescriptor) == 0x44 && offsetof(TUIStringDescriptor, global) == 0x3C &&
	offsetof(TUIStringDescriptor, handler) == 0x40 && sizeof(((TUIStringDescriptor *)0)->handler) == 4);

struct TUIEnumDescriptor {
	ch name[60];
	s4 value;
};
LAYOUT_CHECK(TUIEnumDescriptorLayoutCheck, sizeof(TUIEnumDescriptor) == 0x40 && offsetof(TUIEnumDescriptor, value) == 0x3C &&
	sizeof(((TUIEnumDescriptor *)0)->value) == 4);

// 0x004E7ACC
bf gUIFirstTime = true;

// 0x004E7AD0
bf gUseCampaignSelection = true;

// 0x004E7AD4
bf gMouseState = true;

// 0x004E7AD8
static u1 *gUICDMissionNumber = &gMissionNumber;

// 0x004E7ADC
u1 **gUICDStopFlagPointer = &gUICDMissionNumber;

// 0x004E7AE0
bf gUICDVolumeCheckEnabled = true;

// 0x004C9460
static const TUIValueDescriptor gS1Globals[] = {
	{ "gBitsPerPixel", &gBitsPerPixel, NULL },
};

// 0x004C94A8
static const TUIValueDescriptor gS2Globals[] = {
	{ "gBitsPerPixel", &gBitsPerPixel, NULL },
	{ "gGameBitsPerPixel", &gGameBitsPerPixel, (void *)SetGameBitsPerPixel },
	{ "gScrollSize", &gScrollSize, NULL },
	{ "gNetNetworkType", &gNetNetworkType, NULL },
};

// 0x004C95B8
static const TUIValueDescriptor gS4Globals[] = {
	{ "gSideId", &gSideId, NULL },
	{ "gSFXVolume", &gSFXVolume, NULL },
	{ "gCDVolume", &gCDVolume, NULL },
};

// 0x004C9688
static const TUIValueDescriptor gU1Globals[] = {
	{ "gMissionNumber", &gMissionNumber, NULL },
	{ "gNetUnitCount", &gNetUnitCount, (void *)SetNetUnitCount },
	{ "gNetTechLevel", &gNetTechLevel, (void *)SetNetTechLevel },
	{ "gNetAIPlayers", &gNetAIPlayers, (void *)SetNetAIPlayers },
	{ "gNetPlayerSide", &gNetPlayerSide, (void *)SetNetPlayerSide },
	{ "gNetPlayerColour", &gNetPlayerColour, (void *)SetNetPlayerColour },
	{ "gNetPlayerHandicap", &gNetPlayerHandicap, (void *)SetNetPlayerHandicap },
	{ "gNetSerialComPort", &gNetSerialComPort, (void *)SetNetSerialComPort },
	{ "gNetWorms", &gNetWorms, (void *)SetNetWorms },
	{ "gMaxPlayers", &gMaxPlayers, NULL },
	{ "gTournamentGame", &gTournamentGame, NULL },
};

// 0x004C9978
static const TUIValueDescriptor gU2Globals[] = {
	{ "gNetStartingCredits", &gNetStartingCredits, (void *)SetNetStartingCredits },
	{ "gMyCurrentFrameRate", &gMyCurrentFrameRate, (void *)SetMyCurrentFrameRate },
	{ "gLimitedModelRate", &gLimitedModelRate, (void *)SetLimitedModelRate },
	{ "gLimitedModelPct", &gLimitedModelPct, (void *)SetLimitedModelPct },
	{ "gDifficultyLevel", &gDifficultyLevel, NULL },
};

// 0x004C9AD0
static const TUIValueDescriptor gU4Globals[] = {
	{ "gGameState", &gGameState, NULL },
	{ "gLoadFileID", &gLoadFileID, NULL },
	{ "gCurrentCDTrack", &gCurrentCDTrack, NULL },
	{ "gGameType", &gGameType, NULL },
};

// 0x004C9BE0
static const TUIStringDescriptor gSGlobals[] = {
	{ "gNetPlayerName", gNetPlayerName, SetNetPlayerName },
	{ "gNetRejectPlayerName", gNetRejectPlayerName, NULL },
	{ "gNetSessionName", gNetSessionName, NULL },
	{ "gHighScore0", gHighScores[0].name, NULL },
	{ "gHighScore1", gHighScores[1].name, NULL },
	{ "gHighScore2", gHighScores[2].name, NULL },
	{ "gHighScore3", gHighScores[3].name, NULL },
	{ "gHighScore4", gHighScores[4].name, NULL },
	{ "gHighScore5", gHighScores[5].name, NULL },
	{ "gNetMessageString", gNetMessageString, NULL },
	{ "gNetModemPhone", gNetModemPhone, NULL },
	{ "gNetIPAddress", gNetIPAddress, NULL },
	{ "gLoginName", gLoginName, SetLoginName },
	{ "gPassword", gPassword, SetPassword },
	{ "gNetMap", gNetMap, SetNetMap },
	{ "gNetMapDesc", gNetMapDesc, NULL },
	{ "gGamePassword", gGamePassword, NULL },
	{ "gLastUIError", gLastUIError, NULL },
	{ "gPageSendMessage", gPageSendMessage, NULL },
	{ "gSendingToPlayer", gSendingToPlayer, NULL },
	{ "gSendingPageToPlayer", gSendingPageToPlayer, NULL },
	{ "gWigNetError", gWigNetError, NULL },
	{ "gPageUser", gPageUser, NULL },
};

// 0x004CA200
static const TUIValueDescriptor gBFGlobals[] = {
	{ "gLoadSavedGame", &gLoadSavedGame, NULL },
	{ "gRepeatTrack", &gRepeatTrack, (void *)SetRepeatTrack },
	{ "gNetCrates", &gNetCrates, (void *)SetNetCrates },
	{ "gBitsPerPixelChanged", &gBitsPerPixelChanged, NULL },
	{ "gUseCampaignSelection", &gUseCampaignSelection, NULL },
	{ "gTournamentGame", &gTournamentGame, (void *)SetTournamentGame },
	{ "gPrivateGame", &gPrivateGame, NULL },
	{ "gAllowFindUser", &gAllowFindUser, (void *)SetAllowFindUser },
	{ "gAllowPageUser", &gAllowPageUser, (void *)SetAllowPageUser },
	{ "gShowLatency", &gShowLatency, (void *)SetShowLatency },
	{ "gRestartGame", &gRestartGame, NULL },
	{ "gCancelConnect", &gCancelConnect, NULL },
	{ "gLanguageFilter", &gLanguageFilter, (void *)SetLangFilter },
	{ "gWin", &gWin, NULL },
	{ "gLose", &gLose, NULL },
	{ "gStorePassword", &gStorePassword, NULL },
	{ "gCallerIDOn", &gCallerIDOn, (void *)SetCallerID },
	{ "gGotOfficialChatChannels", &gGotOfficialChatChannels, NULL },
	{ "gMicrophone", &gMicrophone, (void *)SetMicrophone },
	{ "gShowAllGames", &gShowAllGames, (void *)SetShowAllGames },
	{ "gDisconnectingWOL", &gDisconnectingWOL, NULL },
	{ "gDontDoDisconnectInMain", &gDontDoDisconnectInMain, NULL },
	{ "gDontDoReconnect", &gDontDoReconnect, NULL },
};

// 0x004CA820
static const TUIEnumDescriptor gEC[] = {
	{ "GameStateIntro", GameStateIntro },
	{ "GameStateBriefing", GameStateBriefing },
	{ "GameStateMainLoop", GameStateMainLoop },
	{ "GameStateLoad", GameStateLoad },
	{ "GameStateSave", GameStateSave },
	{ "GameStateQuit", GameStateQuit },
	{ "AnimStopped", AnimStopped },
	{ "AnimLoopForwardCycle", AnimLoopForwardCycle },
	{ "AnimLoopBackwardCycle", AnimLoopBackwardCycle },
	{ "AnimLoopToggleCycle", AnimLoopToggleCycle },
	{ "AnimLoopForwardOnce", AnimLoopForwardOnce },
	{ "AnimLoopBackwardOnce", AnimLoopBackwardOnce },
	{ "AnimLoopToggleOnce", AnimLoopToggleOnce },
	{ "AnimStepForwardCycle", AnimStepForwardCycle },
	{ "AnimStepBackwardCycle", AnimStepBackwardCycle },
	{ "AnimStepToggleCycle", AnimStepToggleCycle },
	{ "AnimStepForwardToEnd", AnimStepForwardToEnd },
	{ "AnimStepBackwardToStart", AnimStepBackwardToStart },
	{ "GameTypeCampaign", GameTypeCampaign },
	{ "GameTypeSkirmish", GameTypeSkirmish },
	{ "GameTypeNetwork", GameTypeNetwork },
	{ "GameTypeSerial", GameTypeSerial },
	{ "GameTypeModem", GameTypeModem },
	{ "GameTypeInternet", GameTypeInternet },
};

// 0x0045B830
void CUIManager::StoreUserNames(void)
{
}

// 0x004706C0
void SetMouseState(bf state)
{
	if (gMouseState != state) {
		if (state) gMouseCounter = 10;
		else gMouseCounter = 0;
		gMouseState = state;
	}
}

// 0x004706F0
bf GetMouseState(void)
{
	if (gMouseCounter) {
		gMouseCounter--;
		return false;
	}
	return gMouseState;
}

// 0x00470710
CUIManager::CUIManager(void)
{
	struct _finddata_t found;
	ch buffer[40];
	ch filename[200];
	gDontDoReconnect = false;
	gMainInternetResultsReady = false;
	s4 handle = _findfirst("GameSave", &found);
	if (handle == -1) {
#if DUNE_PATCH <= 102
		OutputDebugString("GameSave directory does not exist - Creating it now.\n");
#endif
		CreateDirectoryA("GameSave", NULL);
	} else {
		_findclose(handle);
	}
	gMusicAdvancePending = false;
	gUIUnknown004F0EB4 = 0;
	for (u2 colour = 0; colour < ARRAY_SIZE(gUINetColours); colour++) {
		sprintf(buffer, "NetColour%d", colour);
		gUINetColours[colour] = GetColourID(buffer);
	}
	gLastUIError[0] = 0;
	gNetUnitCount = kDefaultNetUnitCount;
	strcpy(gNetRejectPlayerName, "");
	gNetTechLevel = kDefaultNetTechLevel;
	gNetStartingCredits = kDefaultNetStartingCredits;
	gNetAIPlayers = 0;
	strcpy(gNetSessionName, "");
	gNetCrates = false;
	gNetWorms = eNetWormOff;
	gNetPlayerSide = eSideHouseAtreides;
	gNetPlayerColour = 0;
	gNetPlayerHandicap = ePlayerHandicapNormal;
	gNetNetworkType = WIGNET_PIX;

	memset(fMenus, 0, sizeof(fMenus));
	fUnknown0050 = 0;
	SetCurrentInterface(0);
	fPendingCommand = eUICommandNone;
	GL_InitFonts();
	GL_ReadFont("font", 0, 1, 3, 33, 5);
	gColourTable = NULL;
	gColourTableCount = 0;
	gTextTable = NULL;
	gTextTableCount = 0;
	gMenuTable = NULL;
	gMenuTableCount = 0;
	gUIAllocationRecords = NULL;
	gUIAllocationRecordCount = 0;
	if (gReadBinaryUIData) {
		LoadBinaryUIData();
	} else {
		LoadColourInformation();
		LoadTextInformation();
		LoadMenuInformation();
		LoadSampleInformation();
		LoadCampaignInformation();
		SaveBinaryUIData();
		ConvertToBinaryUIData();
	}
	gCDCheckHandler = UIInitialCDCheck;
	if (gSpawnCheckEnabled) {
		bf delay = false;
		FILE *file = FileOpen("dune2000.cfg", "rb", "");
		if (file) {
			FileClose(file);
		} else {
			for (s4 retry = 10; retry; retry--) {
				Sleep(1000);
				WindowsMessageLoop();
			}
			delay = true;
		}
		gSpawnedGame = !IsGameCDAvailable(delay);
	} else {
		gSpawnedGame = false;
	}
	gMusicFound = true;
	sprintf(filename, "%smusic", gRES_PATH);
	handle = _findfirst(filename, &found);
	if (handle == -1) {
		gMusicFound = false;
#if DUNE_PATCH <= 102
		OutputDebugString("Music directory does not exist on HD.\n");
#endif
	} else {
		gMusicFound = true;
		_findclose(handle);
	}
	strcpy(gNetMessageString, "");
	SetNetworkMap("");
	strcpy(gSendingToPlayer, GetTextString(GetTextID("ToAll"), true));
	strcpy(gNetPlayerName, GetTextString(GetTextID("NONAME"), true));
	for (u2 slot = 0; slot < 2; slot++) {
		gINetNickRecords[slot].enabled = false;
		gINetNickRecords[slot].mangled = false;
		gINetNickRecords[slot].nick[0] = 0;
		gINetNickRecords[slot].password[0] = 0;
	}
	ReadConfig();
	fReplacementMode = eUIReplacementInactive;
	fFadeSourceImage = CreateTImage(gScreenClipWidth, gScreenClipHeight, gBitsPerPixel, "CUIManager()");
	fFadeTargetImage = CreateTImage(gScreenClipWidth, gScreenClipHeight, gBitsPerPixel, "CUIManager()");
	fInputBlocked = false;
	SetMouseState(true);
	fFadePhase = 0;
	fFadeIntervalMilliseconds = 12;
	fLastFadeTick = GetTickCount();
	gModemNotAvailable = false;
	gIPXNotAvailable = false;
	gUDPNotAvailable = false;
	if (IsWindowsNTMachine()) {
		gMultiplayerEnabled = true;
		gModemNotAvailable = false;
		gIPXNotAvailable = false;
		gUDPNotAvailable = false;
	} else {
		gMultiplayerEnabled = false;
		CreateWigNet();
		for (TWignetNetworkType *type = gWigNet->GetNetworkTypes(); type; type = type->fNext) {
			switch (type->fType) {
				case WIGNET_MODEM: gModemNotAvailable = true; break;
				case WIGNET_INET: gUDPNotAvailable = true; break;
				case WIGNET_PIX: gIPXNotAvailable = true; break;
			}
		}
		DestroyWigNet(true);
	}
	gINetCOMInitialized = false;
	LoadWOLIcons();
}

// 0x00470B90
CUIManager::~CUIManager(void)
{
	FreeWOLIcons();
	ShutDownChat();
	WriteConfig();
	QuitAndJumpToMenu();
	GL_DeinitFonts();
	u4 i;
	for (i = 0; i < gColourTableCount; i++) {
		MemoryFree(gColourTable[i]->id);
		delete gColourTable[i];
	}
	MemoryFree(gColourTable);
	for (i = 0; i < gTextTableCount; i++) {
		MemoryFree(gTextTable[i]->id);
		MemoryFree(gTextTable[i]->text);
		delete gTextTable[i];
	}
	MemoryFree(gTextTable);
	for (i = 0; i < gMenuTableCount; i++) {
		MemoryFree(gMenuTable[i]->id);
		MemoryFree(gMenuTable[i]->file);
		delete gMenuTable[i];
	}
	MemoryFree(gMenuTable);
	for (i = 0; i < gSampleTableCount; i++) {
		MemoryFree(gSampleTable[i]->id);
		MemoryFree(gSampleTable[i]->file);
		delete gSampleTable[i];
	}
	MemoryFree(gSampleTable);
	if (gUIAllocationRecords) {
		for (i = 0; i < gUIAllocationRecordCount; i++) {
			MemoryFree(gUIAllocationRecords[i]->allocation);
			delete gUIAllocationRecords[i];
		}
		MemoryFree(gUIAllocationRecords);
		gUIAllocationRecords = NULL;
	}
	gUIAllocationRecordCount = 0;
	if (gBitsPerPixel == eImageBitDepthIndexed8 && gImagePalette) {
		MemoryFree(gImagePalette);
		gImagePalette = NULL;
	}
	FreeTImage(fFadeSourceImage);
	FreeTImage(fFadeTargetImage);
}

// 0x00470DC0
void CUIManager::CreateBackImages(void)
{
	if (!fFadeSourceImage) {
		fFadeSourceImage = CreateTImage(gScreenClipWidth, gScreenClipHeight, 16, "CUIManager::CreateBackImages()");
	}
	if (!fFadeTargetImage) {
		fFadeTargetImage = CreateTImage(gScreenClipWidth, gScreenClipHeight, 16, "CUIManager::CreateBackImages()");
	}
}

// 0x00470E20
void CUIManager::DestroyBackImages(void)
{
	FreeTImage(fFadeSourceImage);
	FreeTImage(fFadeTargetImage);
	fFadeSourceImage = NULL;
	fFadeTargetImage = NULL;
}

// 0x00470E60
void CUIManager::ReplaceWithOne(const ch *name, TImage *image)
{
	QuitAndJumpToMenu();
	BackToAndJumpTo(name);
	SetReplacementMode(eUIReplacementActive);
	RedrawMenu(image);
}

// 0x00470E90
void CUIManager::SetCurrentInterface(u1 index)
{
	CInterface *menu = fMenus[index];
	if (menu) {
		if (fMenuFadeMode != eUIMenuFadeTween || index >= fCurrentMenu) {
			s4 left = menu->fRect.left;
			s4 right = menu->fRect.right;
			s4 top = menu->fRect.top;
			s4 bottom = menu->fRect.bottom;
			SetFadeRect(left, top, right, bottom);
		}
	}
	fCurrentMenu = index;
}

// 0x00470F10
CInterface *CUIManager::FindMenu(const ch *name)
{
	CInterface *found = NULL;
	for (s4 i = 0; i < ARRAY_SIZE(fMenus); i++) {
		if (fMenus[i] && strcmp(name, fMenus[i]->GetfMenuName()) == 0) {
			found = fMenus[i];
		}
	}
	return found;
}

// 0x00470F90
void CUIManager::SetReplacementMode(s4 mode)
{
	if (mode != fReplacementMode) {
		fReplacementMode = mode;
		if (mode != eUIReplacementInactive) {
			CInterface *menu = fMenus[fCurrentMenu];
			if (menu) {
				const ch *name = menu->GetfMenuName();
				if (strcmp("GAMEMESSAGE", name) == 0 || strcmp("PAGE_INGAME", name) == 0) {
					fReplacementMode = eUIReplacementInactive;
				}
			}
		}
	}
}

// 0x00471050
void CUIManager::OnMouseLeftDoubleClick(POINT pt)
{
	CInterface *menu = fMenus[fCurrentMenu];
	if (menu) {
		menu->OnMouseLeftDoubleClick(pt);
	}
}

// 0x00471070
void CUIManager::OnMouseRightDoubleClick(POINT pt)
{
	CInterface *menu = fMenus[fCurrentMenu];
	if (menu) {
		menu->OnMouseRightDoubleClick(pt);
	}
}

// 0x00471090
void CUIManager::OnMouseMove(POINT pt)
{
	if (fMenus[fCurrentMenu]) {
#if DUNE_PATCH > 102
		gUITooltipTick = GetTickCount();
#endif
		fMenus[fCurrentMenu]->OnMouseMove(pt);
#if DUNE_PATCH <= 102
		CInterface *menu = fMenus[fCurrentMenu];
		if (!strcmp(menu->fMenuName, "INETLOBBY") || !strcmp(menu->fMenuName, "HOSTINETGAME") || !strcmp(menu->fMenuName, "CLIENTINETGAME")) {
			CTextBox *tooltip = FindTextBox("tooltip", NULL);
			if (tooltip) {
				bf found = false;
				ch buffer[60];
				for (s4 i = 0; i < ARRAY_SIZE(menu->fButtons); i++) {
					if (menu->fButtons[i] && menu->fButtons[i]->IsMouseOverObject(pt)) {
						sprintf(buffer, "tooltip_%s", menu->fButtons[i]->GetfUniqueName());
						tooltip->SetfText(GetTextString(GetTextID(buffer), true));
						found = true;
					}
				}
				for (i = 0; i < ARRAY_SIZE(menu->fCheckBoxes); i++) {
					if (menu->fCheckBoxes[i] && menu->fCheckBoxes[i]->IsMouseOverObject(pt)) {
						sprintf(buffer, "tooltip_%s", menu->fCheckBoxes[i]->GetfUniqueName());
						tooltip->SetfText(GetTextString(GetTextID(buffer), true));
						found = true;
					}
				}
				if (!found) tooltip->SetfText("");
			}
		}
#endif
	}
}

// 0x004710D0
void CUIManager::OnMouseLeftUp(POINT pt)
{
	CInterface *menu = fMenus[fCurrentMenu];
	if (menu) {
		menu->OnMouseLeftUp(pt);
		if ((IsCurrentlyShown("INGAME") || IsCurrentlyShown("INGAME_MP") || IsCurrentlyShown("INGAME_SKIRMISH") || IsCurrentlyShown("ABORT_VM")) &&
			gUIMouseOutsideMenu) {
			CInterface *current = fMenus[fCurrentMenu];
			RECT rect;
			rect.left = current->fRect.left;
			rect.right = current->fRect.right;
			rect.top = current->fRect.top;
			rect.bottom = current->fRect.bottom;
			if (!PtInRect(&rect, pt)) QueueMenu(eUICommandQuitMenu, "", NULL);
		}
	}
}

// 0x004711A0
void CUIManager::OnMouseLeftDown(POINT pt)
{
	CInterface *menu = fMenus[fCurrentMenu];
	if (menu) {
		menu->OnMouseLeftDown(pt);
		if (IsCurrentlyShown("INGAME") || IsCurrentlyShown("INGAME_MP") || IsCurrentlyShown("INGAME_SKIRMISH") || IsCurrentlyShown("ABORT_VM")) {
			CInterface *current = fMenus[fCurrentMenu];
			RECT rect;
			rect.left = current->fRect.left;
			rect.right = current->fRect.right;
			rect.top = current->fRect.top;
			rect.bottom = current->fRect.bottom;
			if (!PtInRect(&rect, pt)) gUIMouseOutsideMenu = true;
		}
	}
}

// 0x00471250
void CUIManager::OnMouseRightUp(POINT pt)
{
	gUIMouseOutsideMenu = false;
	CInterface *menu = fMenus[fCurrentMenu];
	if (menu) menu->OnMouseRightUp(pt);
}

// 0x00471280
void CUIManager::OnChar(u4 key)
{
	CInterface *menu = fMenus[fCurrentMenu];
	if (menu) menu->OnChar(key);
}

// 0x004712A0
void CUIManager::OnKeyDown(u4 key)
{
	CInterface *menu = fMenus[fCurrentMenu];
	if (menu) menu->OnKeyDown(key);
}

#if DUNE_PATCH > 102
static inline void SetTooltipColours(CTextBox *tooltip, const ch *background, const ch *edge)
{
	tooltip->SetfBackgroundColour(GetColourID(background));
	tooltip->SetfLowerEdgeColour(GetColourID(edge));
	tooltip->SetfUpperEdgeColour(GetColourID(edge));
}
#endif

static inline void PlayAnimation(const ch *name)
{
	CAnimation *animation = gUIMgr->FindAnimation(name, NULL);
	if (animation) animation->SetState(AnimLoopForwardOnce);
}

// 0x004712C0
u4 CUIManager::DoUI(TImage *image, bf all)
{
	if (PrimarySurfaceResetPending) PrimarySurfaceResetPending--;
	StartMenuMusic();
	if (DrawFade(image)) return 1;
#if DUNE_PATCH > 102
	if (gGameState == GameStateBriefing && (IsCurrentlyShown("HOSTINETGAME") || IsCurrentlyShown("CLIENTINETGAME") ||
		IsCurrentlyShown("INETLOBBY") || IsCurrentlyShown("IPXLOBBY") || IsCurrentlyShown("HOSTHEADTOHEAD") ||
		IsCurrentlyShown("CLIENTMULTIPLAYER") || IsCurrentlyShown("HOST_MP2") || IsCurrentlyShown("JOIN_MP2") || IsCurrentlyShown("SKIRMISH"))) {
		CInterface *menu = fMenus[fCurrentMenu];
		CTextBox *tooltip = FindTextBox("tooltip", NULL);
		if (tooltip) {
			RECT objectRect;
			objectRect.left = 0;
			objectRect.top = 0;
			objectRect.right = 0;
			objectRect.bottom = 0;
			bf valid = false;
			ch buffer[60];
			ch house[32];
			ch rank[52];

			s4 i;
			buffer[0] = 0;
			for (i = 0; i < ARRAY_SIZE(menu->fButtons); i++) {
				if (menu->fButtons[i] && menu->fButtons[i]->IsMouseOverObject(gMousePos)) {
					sprintf(buffer, "tooltip_%s", menu->fButtons[i]->GetfUniqueName());
					if (IsText(buffer)) {
						valid = true;
						objectRect.left = menu->fButtons[i]->GetfXPos();
						objectRect.right = menu->fButtons[i]->GetfWidth() + objectRect.left;
						objectRect.top = menu->fButtons[i]->GetfYPos();
						objectRect.bottom = menu->fButtons[i]->GetfHeight() + objectRect.top;
					} else {
						valid = false;
					}
				}
			}
			for (i = 0; i < ARRAY_SIZE(menu->fCheckBoxes); i++) {
				if (menu->fCheckBoxes[i] && menu->fCheckBoxes[i]->IsMouseOverObject(gMousePos)) {
					sprintf(buffer, "tooltip_%s", menu->fCheckBoxes[i]->GetfUniqueName());
					if (IsText(buffer)) {
						valid = true;
						objectRect.left = menu->fCheckBoxes[i]->GetfXPos();
						objectRect.right = menu->fCheckBoxes[i]->GetfWidth() + objectRect.left;
						objectRect.top = menu->fCheckBoxes[i]->GetfYPos();
						objectRect.bottom = menu->fCheckBoxes[i]->GetfHeight() + objectRect.top;
					} else {
						buffer[0] = 0;
						valid = false;
					}
				}
			}
			for (i = 0; i < ARRAY_SIZE(menu->fMultiStateBoxes); i++) {
				if (menu->fMultiStateBoxes[i] && menu->fMultiStateBoxes[i]->IsMouseOverObject(gMousePos)) {
					sprintf(buffer, "tooltip_%s", menu->fMultiStateBoxes[i]->GetfUniqueName());
					if (IsText(buffer)) {
						valid = true;
						objectRect.left = menu->fMultiStateBoxes[i]->GetfXPos();
						objectRect.right = menu->fMultiStateBoxes[i]->GetfWidth() + objectRect.left;
						objectRect.top = menu->fMultiStateBoxes[i]->GetfYPos();
						objectRect.bottom = menu->fMultiStateBoxes[i]->GetfHeight() + objectRect.top;
					} else {
						buffer[0] = 0;
						valid = false;
					}
				}
			}
			for (i = 0; i < ARRAY_SIZE(menu->fValueBars); i++) {
				if (menu->fValueBars[i] && menu->fValueBars[i]->IsMouseOverObject(gMousePos)) {
					sprintf(buffer, "tooltip_%s", menu->fValueBars[i]->GetfUniqueName());
					if (IsText(buffer)) {
						valid = true;
						objectRect.left = menu->fValueBars[i]->GetfXPos();
						objectRect.right = menu->fValueBars[i]->GetfWidth() + objectRect.left;
						objectRect.top = menu->fValueBars[i]->GetfYPos();
						objectRect.bottom = menu->fValueBars[i]->GetfHeight() + objectRect.top;
					} else {
						buffer[0] = 0;
						valid = false;
					}
				}
			}
			bf inetLobby = IsCurrentlyShown("INETLOBBY");
			bf outsideIPXLobby = !IsCurrentlyShown("IPXLOBBY");
			for (u1 listIndex = 0; listIndex < ARRAY_SIZE(menu->fListBoxes); listIndex++) {
				if (menu->fListBoxes[listIndex] && menu->fListBoxes[listIndex]->IsMouseOverObject(gMousePos)) {
					bf special = false;
					CListBox *list;
					s4 entry;
					s4 visible;
					u2 row;
					if (gAutopingEnabled && inetLobby && !strcmp(menu->fListBoxes[listIndex]->GetfUniqueName(), "WOLlist")) {
						list = menu->fListBoxes[listIndex];
						entry = -1;
						visible = 0;
						RECT rowRect;
						rowRect.left = list->GetfXPos();
						rowRect.right = list->GetfWidth() + rowRect.left - 16;
						rowRect.top = list->GetfYPos();
						rowRect.bottom = rowRect.top + list->GetfFontChar0Height();
						for (row = list->GetfFirstVisible(); row < list->GetfEntryCount(); row++) {
							if (PtInRect(&rowRect, gMousePos)) {
								objectRect.left = rowRect.left;
								entry = row;
								objectRect.right = rowRect.right;
								objectRect.top = rowRect.top;
								objectRect.bottom = rowRect.bottom;
								break;
							}
							rowRect.top += list->GetfFontChar0Height();
							rowRect.bottom += list->GetfFontChar0Height();
							visible++;
							if (visible == list->GetfVisibleEntries()) break;
						}
						if (entry > 0 && (s4)gGameChannelCount > entry - 1 && gGameChannels[entry - 1] != NULL) {
							Channel *channel = gGameChannels[entry - 1];
							bf tournament = channel->tournament == 1;
							if (channel->flags & CHAN_MODE_KEY) {
								if (tournament) strcpy(buffer, "PrivateTournament");
								else strcpy(buffer, "PrivateFriendly");
							} else {
								if (tournament) strcpy(buffer, "PublicTournament");
								else strcpy(buffer, "PublicFriendly");
							}
							if (IsText(buffer)) {
								valid = true;
								special = true;
							} else {
								buffer[0] = 0;
								valid = false;
								special = false;
							}
						}
					} else if (outsideIPXLobby && !strcmp(menu->fListBoxes[listIndex]->GetfUniqueName(), "playerList")) {
						list = menu->fListBoxes[listIndex];
						entry = -1;
						visible = 0;
						RECT rowRect;
						rowRect.left = list->GetfXPos();
						rowRect.right = list->GetfWidth() + rowRect.left - 16;
						rowRect.top = list->GetfYPos();
						rowRect.bottom = rowRect.top + list->GetfFontChar0Height();
						for (row = list->GetfFirstVisible(); row < list->GetfEntryCount(); row++) {
							if (PtInRect(&rowRect, gMousePos)) {
								objectRect.left = rowRect.left;
								entry = row;
								objectRect.right = rowRect.right;
								objectRect.top = rowRect.top;
								objectRect.bottom = rowRect.bottom;
								break;
							}
							rowRect.top += list->GetfFontChar0Height();
							rowRect.bottom += list->GetfFontChar0Height();
							visible++;
							if (visible == list->GetfVisibleEntries()) break;
						}
						if (entry >= 0) {
							if (gMousePos.x > objectRect.left && gMousePos.x < objectRect.left + 20) valid = true;
							else valid = false;
							bf host = false;
							u1 handicap = ePlayerHandicapNormal;
							house[0] = 0;
							if (gGameType == GameTypeInternet) {
								handicap = gINetPlayerState[entry].handicap;
								switch (list->GetEntryData(entry)) {
								case eSideHouseAtreides:
									sprintf(house, " (%s)", GetTextString(GetTextID("Atreides"), true));
									break;
								case eSideHouseHarkonnen:
									sprintf(house, " (%s)", GetTextString(GetTextID("Harkonnen"), true));
									break;
								case eSideHouseOrdos:
									sprintf(house, " (%s)", GetTextString(GetTextID("Ordos"), true));
									break;
								}
							} else {
								u1 count = entry + 1;
								s4 groupID = GetPlayerGroupID(gWigNet->GetMemberName());
								gWigNet->DestroyMemberList();
								for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
									if (GetPlayerGroupID(member->fName) == groupID) count--;
									if (!count) {
										sprintf(house, " (%s)", GetPlayerHouse(member->fName));
										host = IsPlayerHost(member->fName);
										handicap = GetPlayerHandicap(member->fName);
										break;
									}
								}
							}
							rank[0] = 0;
							if (gGameType == GameTypeInternet && gMyChannelRanks && gMyChannelRanks[entry] >= 1) {
								sprintf(rank, " (%s %ld) ", GetTextString(GetTextID("Rank"), true), gMyChannelRanks[entry]);
							}
							s4 iconX = objectRect.left + GL_GetStringWidth(list->GetEntryString(entry), 0) +
								GL_GetStringWidth(rank, 0) + GL_GetStringWidth(house, 0) + 20;
							if (gGameType == GameTypeInternet) host = (gMyChannelUsers[entry]->flags & CHAT_USER_CHANNELOWNER) > 0;
							bf hostIcon;
							if (gMousePos.x > iconX && gMousePos.x < iconX + 16 && (gINetAcceptedStatus.users[entry] || host)) hostIcon = true;
							else hostIcon = false;
							if (valid) {
								switch (handicap) {
								case ePlayerHandicapEasy:
									strcpy(buffer, "EasyHandicapLevel");
									break;
								case ePlayerHandicapNormal:
									strcpy(buffer, "NormalHandicapLevel");
									break;
								case ePlayerHandicapHard:
									strcpy(buffer, "HardHandicapLevel");
									break;
								}
							} else if (hostIcon) {
								if (host) strcpy(buffer, "UserIsHost");
								else strcpy(buffer, "UserAccepted");
							}
							if (IsText(buffer)) {
								valid = true;
								special = true;
							} else {
								buffer[0] = 0;
								valid = false;
								special = false;
							}
						}
					}
					if (!special) {
						sprintf(buffer, "tooltip_%s", menu->fListBoxes[listIndex]->GetfUniqueName());
						if (IsText(buffer)) {
							valid = true;
							objectRect.left = menu->fListBoxes[listIndex]->GetfXPos();
							objectRect.right = menu->fListBoxes[listIndex]->GetfWidth() + objectRect.left;
							objectRect.top = menu->fListBoxes[listIndex]->GetfYPos();
							objectRect.bottom = menu->fListBoxes[listIndex]->GetfHeight() + objectRect.top;
						} else {
							buffer[0] = 0;
							valid = false;
						}
					}
				}
			}
			for (i = 0; i < ARRAY_SIZE(menu->fEditBoxes); i++) {
				if (menu->fEditBoxes[i] && menu->fEditBoxes[i]->IsMouseOverObject(gMousePos)) {
					sprintf(buffer, "tooltip_%s", menu->fEditBoxes[i]->GetfUniqueName());
					if (IsText(buffer)) {
						valid = true;
						objectRect.left = menu->fEditBoxes[i]->GetfXPos();
						objectRect.right = menu->fEditBoxes[i]->GetfWidth() + objectRect.left;
						objectRect.top = menu->fEditBoxes[i]->GetfYPos();
						objectRect.bottom = menu->fEditBoxes[i]->GetfHeight() + objectRect.top;
					} else {
						buffer[0] = 0;
						valid = false;
					}
				}
			}
			if (valid && (!strlen(gUITooltipKey) || strcmpi(gUITooltipKey, buffer))) gUITooltipTick = GetTickCount();
			bf due = false;
			if (valid && !strcmpi(gUITooltipKey, buffer) && abs(gUITooltipTick - GetTickCount()) > 600) due = true;
			else if (IsText(buffer)) {
				strcpy(gUITooltipKey, buffer);
				buffer[0] = 0;
				valid = false;
			} else {
				buffer[0] = 0;
				valid = false;
			}
			if (due) {
				if (strcmpi(gUITooltipKey, buffer)) {
					strcpy(gUITooltipKey, buffer);
					if (valid && IsText(gUITooltipKey)) {
						s4 width = GL_GetStringWidth(GetTextString(GetTextID(gUITooltipKey), true), 0) + 10;
						POINT position = gMousePos;
						s4 alignment = eTextBoxAlignLeft;
						u2 centreX = (objectRect.left + objectRect.right) / 2;
						u2 centreY = (objectRect.top + objectRect.bottom) / 2;
						if (centreY < kInterfaceCanvasHeight / 2) position.y += 20;
						else position.y -= 25;
						if (centreX > kInterfaceCanvasWidth / 2) alignment = eTextBoxAlignRight;
						if (position.x < 0) position.x = 0;
						if (position.y < 0) position.y = 0;
						if (position.x + width > kInterfaceCanvasWidth) position.x = kInterfaceCanvasWidth - 1 - width;
						if (position.y + 20 > kInterfaceCanvasHeight) position.y = kInterfaceCanvasHeight - 1 - 20;
						SetTooltipColours(tooltip, "Black", "Yellow");
						tooltip->SetfAlignment(alignment);
						tooltip->FreeBackImage();
						tooltip->SetfXPos(position.x);
						tooltip->SetfYPos(position.y);
						tooltip->SetfWidth(width);
						tooltip->SetfHeight(20);
						tooltip->SetfText(GetTextString(GetTextID(gUITooltipKey), true));
						menu->FlagToRedraw();
					} else {
						SetTooltipColours(tooltip, "Transparent", "Transparent");
						tooltip->SetfText("");
						tooltip->FreeBackImage();
						tooltip->SetfXPos(0);
						tooltip->SetfYPos(0);
						tooltip->SetfWidth(4);
						tooltip->SetfHeight(4);
						menu->FlagToRedraw();
					}
				} else if (strlen(gUITooltipKey)) {
					s4 width = GL_GetStringWidth(GetTextString(GetTextID(gUITooltipKey), true), 0) + 10;
					POINT position = gMousePos;
					u2 centreY = (objectRect.top + objectRect.bottom) / 2;
					if (centreY < kInterfaceCanvasHeight / 2) position.y += 20;
					else position.y -= 25;
					if (position.x < 0) position.x = 0;
					if (position.y < 0) position.y = 0;
					if (position.x + width > kInterfaceCanvasWidth) position.x = kInterfaceCanvasWidth - 1 - width;
					if (position.y + 20 > kInterfaceCanvasHeight) position.y = kInterfaceCanvasHeight - 1 - 20;
					SetTooltipColours(tooltip, "Black", "Yellow");
					tooltip->FreeBackImage();
					tooltip->SetfXPos(position.x);
					tooltip->SetfYPos(position.y);
					tooltip->SetfWidth(width);
					tooltip->SetfHeight(20);
					tooltip->SetfText(GetTextString(GetTextID(gUITooltipKey), true));
					menu->FlagToRedraw();
				} else if (!valid) {
					if (tooltip->GetfBackgroundColour() != GetColourID("Transparent")) {
						SetTooltipColours(tooltip, "Transparent", "Transparent");
						tooltip->SetfText("");
						tooltip->FreeBackImage();
						tooltip->SetfXPos(0);
						tooltip->SetfYPos(0);
						tooltip->SetfWidth(4);
						tooltip->SetfHeight(4);
						menu->FlagToRedraw();
					}
				}
			} else if (!valid) {
				if (tooltip->GetfBackgroundColour() != GetColourID("Transparent")) {
					SetTooltipColours(tooltip, "Transparent", "Transparent");
					tooltip->SetfText("");
					tooltip->FreeBackImage();
					tooltip->SetfXPos(0);
					tooltip->SetfYPos(0);
					tooltip->SetfWidth(4);
					tooltip->SetfHeight(4);
					menu->FlagToRedraw();
				}
			}
		}
	}
#endif
	if (gGameState == GameStateBriefing && (IsCurrentlyShown("HOSTINETGAME") || IsCurrentlyShown("CLIENTINETGAME"))) {
		CListBox *list = FindListBox("playerList", NULL);
		if (list && !list->GetfEntryCount()) UpdateScreenUsers();
	}
	if (gGameState == GameStateBriefing && IsCurrentlyShown("MAINMENU")) {
		if (abs(gLastMainMenuTick - GetTickCount()) > 300000) {
			PlayAnimation("l_eye");
			PlayAnimation("r_eye");
			gLastMainMenuTick = GetTickCount();
		}
		if (abs(gCurrentMainMenuTick - GetTickCount()) > 20000) {
			PlayAnimation("duneLogo");
			gCurrentMainMenuTick = GetTickCount();
		}
	}
	if (fMenus[fCurrentMenu]) {
		if (gINetLobbyPending) {
			if (!strcmp(fMenus[fCurrentMenu]->GetfMenuName(), "INETLOBBY")) {
				gINetLobbyCountdown = 10;
				QueueMenu(eUICommandJumpToMenu, "ENTERING_ONLINE", NULL);
				DoPendingMenu();
			}
			if (gINetLobbyPending) gINetLobbyCountdown--;
		}
		if (!gINetLobbyCountdown && gINetLobbyPending && !strcmp(fMenus[fCurrentMenu]->GetfMenuName(), "ENTERING_ONLINE")) {
			gINetLobbyPending = false;
			if (!ConnectToWWChat() && !gINetConnectionError) {
				gUIMgr->QueueMenu(eUICommandBackToAndJumpTo, "INETLOBBY", "ERROR_CONNECTING");
				gUIMgr->DoPendingMenu();
			}
		}
	}
	if (fMenus[fCurrentMenu] && fMenus[fCurrentMenu]->GetfRefreshObjectsPending()) {
		gUIMgr->RefreshObjects(1);
		fMenus[fCurrentMenu]->SetfRefreshObjectsPending(0);
	}
	if (all) ProcessWOLAPIMessages();
	u4 result = 0;
	if (fMenus[fCurrentMenu] && fMenus[fCurrentMenu]->fNonTransitionMenu) DoPendingMenu();
	bf redrawAbove = false;
	for (u1 i = 0; i < ARRAY_SIZE(fMenus); i++) {
		if (fMenus[i] && fPendingCommand != eUICommandBackMenu) {
			if (redrawAbove || (gUIBlitRequested && gGameState == GameStateMainLoop)) fMenus[i]->FlagToRedraw();
			if (fMenus[i]->Draw(image) && i < fCurrentMenu) redrawAbove = true;
			result = 1;
		}
	}
	return result;
}

// 0x00472730
void CUIManager::RedrawMenu(TImage *image)
{
	if (gGameState == GameStateMainLoop || gBitsPerPixel == eImageBitDepthIndexed8 || !fFadeSourceImage || !fFadeTargetImage) {
		fFadePhase = 0;
		fInputBlocked = false;
		SetMouseState(true);
		fRevealFadeStarted = false;
		fDarkenFadeStarted = false;
	} else if (fMenuFadeMode != eUIMenuFadeSkip) {
		fInputBlocked = true;
		SetMouseState(false);
		RECT rect;
		rect.left = 0;
		rect.top = 0;
		rect.right = image->width;
		rect.bottom = image->height;
		BlitClipTImage(fFadeSourceImage, &rect, 0, 0, image, false, false);
		BlitClipTImage(fFadeTargetImage, &rect, 0, 0, gBackBuf, false, false);
		bf drew = false;
		for (s4 i = 0; i < ARRAY_SIZE(fMenus); i++) {
			if (fMenus[i]) {
				fMenus[i]->FlagToRedraw();
				fMenus[i]->Draw(fFadeTargetImage);
				drew = true;
			}
		}
		fFadePhase = 0;
		fRevealFadeStarted = false;
		fDarkenFadeStarted = false;
		if (!drew) ClearTImage(fFadeTargetImage, 0, 0);
	}
}

#define kUIBlendFadePhaseScale 32

// 0x00472870
bf CUIManager::DrawFade(TImage *image)
{
	if (fInputBlocked && gBitsPerPixel != eImageBitDepthIndexed8 && gGameState != GameStateMainLoop) {
		if (fMenuFadeMode == eUIMenuFadeTween) {
			if (fFadePhase >= kUIBlendFadePhaseScale) {
				fFadePhase = 0;
				fInputBlocked = false;
				SetMouseState(true);
				RECT bounds;
				bounds.left = 0;
				bounds.top = 0;
				bounds.right = image->width;
				bounds.bottom = image->height;
				BlitClipTImage(image, &bounds, 0, 0, fFadeTargetImage, 0, 0);
				return false;
			}
			BlendFade(fFadeSourceImage, fFadeTargetImage, image, fFadePhase);
			fFadePhase += 4;
			if (fFadePhase > kUIBlendFadePhaseScale) {
				fFadePhase = kUIBlendFadePhaseScale;
			}
			return true;
		}
		if (fMenuFadeMode == eUIMenuFadeReveal || fMenuFadeMode == eUIMenuFadeDarken) {
			if (abs(GetTickCount() - fLastFadeTick) < fFadeIntervalMilliseconds) return true;
			fLastFadeTick = GetTickCount();
			if (!fDarkenFadeStarted && !fRevealFadeStarted && fFadeEntering) fMenuFadeMode = fMenuFadeMode == eUIMenuFadeReveal ? eUIMenuFadeDarken : eUIMenuFadeReveal;
			if (fFadePhase > 10) {
				fFadePhase = 0;
				fInputBlocked = false;
				SetMouseState(true);
				RECT bounds;
				bounds.left = 0;
				bounds.top = 0;
				bounds.right = image->width;
				bounds.bottom = image->height;
				BlitClipTImage(image, &bounds, 0, 0, fFadeTargetImage, 0, 0);
				return false;
			}
			if (fMenuFadeMode == eUIMenuFadeDarken) {
				fDarkenFadeStarted = true;
				DarkenFade(fFadeSourceImage, image, fFadePhase);
				if (fFadePhase >= 10) fFadePhase = 0;
			} else {
				fRevealFadeStarted = true;
				RevealFade(fFadeTargetImage, image, fFadePhase);
			}
			fFadePhase++;
			if (fFadePhase > 10) fFadePhase = 10;
			if (fFadePhase >= 10) {
				fFadePhase = 0;
				if (!fDarkenFadeStarted) {
					fMenuFadeMode = eUIMenuFadeDarken;
					return true;
				}
				if (!fRevealFadeStarted) {
					fMenuFadeMode = eUIMenuFadeReveal;
					return true;
				}
				fInputBlocked = false;
				SetMouseState(true);
				RECT bounds;
				bounds.left = 0;
				bounds.top = 0;
				bounds.right = image->width;
				bounds.bottom = image->height;
				BlitClipTImage(image, &bounds, 0, 0, fFadeTargetImage, 0, 0);
				return false;
			}
			return true;
		}
	}
	fFadePhase = 0;
	fInputBlocked = false;
	SetMouseState(true);
	return false;
}

// 0x00472B50
void CUIManager::BlendFade(TImage *fadeSource, TImage *fadeTarget, TImage *image, u1 phase)
{
	if (gBitsPerPixel == eImageBitDepthRGB16 && gGameState != GameStateMainLoop) {
		u1 inverse = kUIBlendFadePhaseScale - phase;
		for (s4 y = fFadeRect.top; y < fFadeRect.bottom; y++) {
			s4 row = y * image->width;
			for (s4 x = fFadeRect.left; x < fFadeRect.right; x++) {
				u2 *pixel = (u2 *)image->buffer + (x + row);
				u2 *sourcePixelPtr = (u2 *)fadeSource->buffer + (x + row);
				u2 targetPixel = ((u2 *)fadeTarget->buffer)[x + row];
				s4 red;
				s4 green;
				s4 blue;
				if (gPixelFormat == eImagePixelFormatRGB565) {
					red = ((*sourcePixelPtr & kImageRGB565RedMask) * inverse + (targetPixel & kImageRGB565RedMask) * phase) / kUIBlendFadePhaseScale & kImageRGB565RedMask;
					green = ((targetPixel & kImageRGB565GreenMask) * phase + (*sourcePixelPtr & kImageRGB565GreenMask) * inverse) / kUIBlendFadePhaseScale & kImageRGB565GreenMask;
					blue = ((*sourcePixelPtr & kImageChannel5Mask) * inverse + (targetPixel & kImageChannel5Mask) * phase) / kUIBlendFadePhaseScale & kImageChannel5Mask;
				} else {
					red = ((*sourcePixelPtr & kImageRGB555RedMask) * inverse + (targetPixel & kImageRGB555RedMask) * phase) / kUIBlendFadePhaseScale & kImageRGB555RedMask;
					green = ((targetPixel & kImageRGB555GreenMask) * phase + (*sourcePixelPtr & kImageRGB555GreenMask) * inverse) / kUIBlendFadePhaseScale & kImageRGB555GreenMask;
					blue = ((*sourcePixelPtr & kImageChannel5Mask) * inverse + (targetPixel & kImageChannel5Mask) * phase) / kUIBlendFadePhaseScale & kImageChannel5Mask;
				}
				*pixel = blue | green | red;
			}
		}
	} else {
		RECT bounds;
		bounds.left = 0;
		bounds.top = 0;
		bounds.right = image->width;
		bounds.bottom = image->height;
		BlitClipTImage(image, &bounds, 0, 0, fadeTarget, 0, 0);
		fFadePhase = 0;
		fInputBlocked = false;
		SetMouseState(true);
	}
}

// 0x00472DB0
void CUIManager::DarkenFade(TImage *source, TImage *image, u1 phase)
{
	if (gBitsPerPixel == eImageBitDepthRGB16 && gGameState != GameStateMainLoop) {
		bf skip = false;
		if (phase % 2 == 0) skip = true;
		for (s4 y = fFadeRect.top; y < fFadeRect.bottom; y++) {
			s4 row = y * image->width;
			skip = !skip;
			for (s4 x = fFadeRect.left; x < fFadeRect.right; x++) {
				skip = !skip;
				if (!skip) {
					u2 *pixel = (u2 *)image->buffer + (row + x);
					u2 value;
					u2 red;
					u2 green;
					if (gPixelFormat == eImagePixelFormatRGB565) {
						value = *pixel;
						red = value >> 1 & kImageRGB565RedHalfMask;
						green = value >> 1 & kImageRGB565GreenHalfMask;
					} else {
						value = *pixel;
						red = value >> 1 & kImageRGB555RedHalfMask;
						green = value >> 1 & kImageRGB555GreenHalfMask;
					}
					*pixel = value >> 1 & kImageChannel5HalfMask | red | green;
				}
			}
		}
	} else {
		RECT bounds;
		bounds.left = 0;
		bounds.top = 0;
		bounds.right = image->width;
		bounds.bottom = image->height;
		BlitClipTImage(image, &bounds, 0, 0, source, 0, 0);
		fFadePhase = 0;
		fInputBlocked = false;
		SetMouseState(true);
	}
}

// 0x00472F20
void CUIManager::RevealFade(TImage *source, TImage *image, u1 phase)
{
	if (gBitsPerPixel == eImageBitDepthRGB16 && gGameState != GameStateMainLoop) {
		u1 shift = (10 - phase) / 2;
		bf skip = false;
		if (phase % 2 == 0) skip = true;
		for (s4 y = fFadeRect.top; y < fFadeRect.bottom; y++) {
			s4 row = y * image->width;
			skip = !skip;
			for (s4 x = fFadeRect.left; x < fFadeRect.right; x++) {
				skip = !skip;
				if (!skip) {
					u2 *target = (u2 *)image->buffer + (row + x);
					u2 *pixel = (u2 *)source->buffer + (row + x);
					u2 red;
					u2 green;
					u2 blue;
					if (gPixelFormat == eImagePixelFormatRGB565) {
						red = ((*pixel & kImageRGB565RedMask) >> shift) & kImageRGB565RedMask;
						green = ((*pixel & kImageRGB565GreenMask) >> shift) & kImageRGB565GreenMask;
						blue = ((*pixel & kImageChannel5Mask) >> shift) & kImageChannel5Mask;
					} else {
						red = ((*pixel & kImageRGB555RedMask) >> shift) & kImageRGB555RedMask;
						green = ((*pixel & kImageRGB555GreenMask) >> shift) & kImageRGB555GreenMask;
						blue = ((*pixel & kImageChannel5Mask) >> shift) & kImageChannel5Mask;
					}
					*target = blue | green | red;
				}
			}
		}
	} else {
		RECT bounds;
		bounds.left = 0;
		bounds.top = 0;
		bounds.right = image->width;
		bounds.bottom = image->height;
		BlitClipTImage(image, &bounds, 0, 0, source, 0, 0);
		fFadePhase = 0;
		fInputBlocked = false;
		SetMouseState(true);
	}
}

// 0x004730F0
void CUIManager::QuitAndJumpToMenu(void)
{
	for (u1 i = 0; i < ARRAY_SIZE(fMenus); i++) {
		if (fMenus[i]) BackTo(i, false);
	}
}

// 0x00473130
void CUIManager::BackTo(u1 index, bf enterLobby)
{
	CInterface *menu = fMenus[index];
	if (menu) {
		delete menu;
	}
	fMenus[index] = NULL;
	if (fCurrentMenu > 0) SetCurrentInterface(fCurrentMenu - 1);
	gInterfaceHead = fMenus[fCurrentMenu];
	if (fMenus[fCurrentMenu]) {
		if (!strcmp(fMenus[fCurrentMenu]->GetfMenuName(), "MAINMENU")) {
			OpenAudioStream("options.aud");
			gCurrentMainMenuTick = GetTickCount();
			gLastMainMenuTick = gCurrentMainMenuTick;
		} else if (!strncmp(fMenus[fCurrentMenu]->GetfMenuName(), "SCORE", 5)) {
			OpenAudioStream("score.aud");
		} else if (gGameState == GameStateBriefing) {
			CloseAudioStream();
		}
		fMenus[fCurrentMenu]->RenableAll();
		if (!strcmp(fMenus[fCurrentMenu]->GetfMenuName(), "IPXLOBBY") && gGameState == GameStateBriefing) {
			gUIMgr->RefreshObjects(0);
			if (enterLobby) gUIMgr->EnterLobby();
		}
		fMenus[fCurrentMenu]->SetfRefreshObjectsPending(1);
	}
	for (s4 i = 0; i < ARRAY_SIZE(fMenus); i++) {
		if (fMenus[i]) fMenus[i]->FlagToRedraw();
	}
	SetReplacementMode(eUIReplacementInactive);
	for (i = 0; i < ARRAY_SIZE(fMenus); i++) {
		if (fMenus[i]) SetReplacementMode(eUIReplacementActive);
	}
	gUIBlitRequested = true;
	gUIBlitHoldCount = 1;
}

// 0x00473300
void CUIManager::RemoveMenu(void)
{
	if (gGameState != GameStateBriefing) return;
	CInterface *menu = fMenus[fCurrentMenu];
	if (menu) {
		delete menu;
		fMenus[fCurrentMenu] = NULL;
		if (fCurrentMenu > 0) SetCurrentInterface(fCurrentMenu - 1);
		gInterfaceHead = fMenus[fCurrentMenu];
		if (fMenus[fCurrentMenu]) {
			if (!strcmp(fMenus[fCurrentMenu]->GetfMenuName(), "MAINMENU")) {
				OpenAudioStream("options.aud");
				gCurrentMainMenuTick = GetTickCount();
				gLastMainMenuTick = gCurrentMainMenuTick;
			} else if (!strncmp(fMenus[fCurrentMenu]->GetfMenuName(), "SCORE", 5)) {
				OpenAudioStream("score.aud");
			} else if (gGameState == GameStateBriefing) {
				CloseAudioStream();
			}
			fMenus[fCurrentMenu]->RenableAll();
			if (!strcmp(fMenus[fCurrentMenu]->GetfMenuName(), "IPXLOBBY") && gGameState == GameStateBriefing) {
				gUIMgr->RefreshObjects(0);
				gUIMgr->EnterLobby();
			}
			fMenus[fCurrentMenu]->SetfRefreshObjectsPending(1);
		}
	}
	for (s4 i = 0; i < ARRAY_SIZE(fMenus); i++) {
		if (fMenus[i]) fMenus[i]->FlagToRedraw();
	}
	SetReplacementMode(eUIReplacementInactive);
	for (i = 0; i < ARRAY_SIZE(fMenus); i++) {
		if (fMenus[i]) SetReplacementMode(eUIReplacementActive);
	}
	gUIBlitRequested = true;
	gUIBlitHoldCount = 1;
	if (fReplacementMode == eUIReplacementInactive) gGameState = GameStateQuit;
}

// 0x004734E0
void CUIManager::BackToAndJumpTo(const ch *name)
{
	u1 index;
	for (index = 0; ; index++) {
		if (index >= ARRAY_SIZE(fMenus)) {
			return;
		}
		if (!fMenus[index]) break;
	}
	if (!strcmp(name, "HOSTGAME")) {
		gTournamentGame = false;
	} else if (!gSpawnedGame && !strncmp(name, "MVE_", 4) && !CheckCD(false) && !CheckForCD(NULL, false)) {
		return;
	}
	fMenus[index] = new CInterface(name, index);
	SetCurrentInterface(index);
	if (!strcmp(name, "INETLOBBY")) {
		gINetLobbyPending = true;
		gINetLobbyCountdown = 10;
	} else if (!strcmp(name, "IPXLOBBY") || !strcmp(name, "MODEM_JOIN") || !strcmp(name, "SERIALLOBBY") || !strcmp(name, "SKIRMISH")) {
		SetNetPlayerColour(gNetPlayerColour);
	}
	if (!strcmp(name, "MAINMENU")) {
		gCurrentMainMenuTick = GetTickCount();
		gLastMainMenuTick = gCurrentMainMenuTick;
		OpenAudioStream("options.aud");
	} else if (!strncmp(fMenus[fCurrentMenu]->GetfMenuName(), "SCORE", 5)) {
		OpenAudioStream("score.aud");
	} else if (gGameState == GameStateBriefing) {
		CloseAudioStream();
	}
}

// 0x004737D0
void CUIManager::Back(s4 command, const ch *menu, const ch *message)
{
	if (fPendingCommand == eUICommandNone) {
		fPendingCommand = command;
		strcpy(fPendingMenuName, menu);
		if (message) strcpy(fPendingMessage, message);
	}
}

// 0x00473840
void CUIManager::QueueMenu(s4 command, const ch *menu, const ch *message)
{
	fPendingCommand = command;
	strcpy(fPendingMenuName, menu);
	if (message) strcpy(fPendingMessage, message);
}

// 0x004738B0
void CUIManager::DoPendingMenu(void)
{
	if (fPendingCommand == eUICommandNone) return;
	gUICommandDispatchActive = true;
	switch (fPendingCommand) {
	case eUICommandQuitMenu:
		fPendingCommand = eUICommandNone;
		QuitAndJumpToMenu();
		RedrawMenu(gBackBuf);
		break;
	case eUICommandBackMenu:
		fPendingCommand = eUICommandNone;
		BackTo(fCurrentMenu, true);
		RedrawMenu(gBackBuf);
		break;
	case eUICommandGoBackMenu: {
		fPendingCommand = eUICommandNone;
		for (u1 count = 0; count < atoi(fPendingMenuName); count++) BackTo(fCurrentMenu, true);
		RedrawMenu(gBackBuf);
		break;
	}
	case eUICommandGoBackMenuAndJumpTo: {
		fPendingCommand = eUICommandNone;
		for (u1 count = 0; count < atoi(fPendingMenuName); count++) BackTo(fCurrentMenu, true);
		BackToAndJumpTo(fPendingMessage);
		if (!strncmp(fPendingMessage, "MVE_", 4)) SetMouseState(false);
		RedrawMenu(gBackBuf);
		break;
	}
	case eUICommandBackMenuAndJumpTo:
		fPendingCommand = eUICommandNone;
		BackTo(fCurrentMenu, false);
		if (!strcmp("LOBBY_SCREEN", fPendingMenuName)) {
			if (gGameType == GameTypeSkirmish) {
				BackToAndJumpTo("SKIRMISH");
			} else if (gGameType == GameTypeInternet) {
				BackToAndJumpTo("MULTIPLAYERTYPE");
			} else if (gGameType == GameTypeNetwork) {
				CreateWigNet();
				gNetNetworkType = WIGNET_PIX;
				BackToAndJumpTo("IPXLOBBY");
			} else if (gGameType == GameTypeSerial) {
				if (gWigNet) {
					BackToAndJumpTo("MULTIPLAYERTYPE");
					CreateWigNet();
					strcpy(gNetMessageString, "");
					gNetNetworkType = WIGNET_SERIAL;
					BackToAndJumpTo("CONNECTION_TYPE");
					gIsNetworkGame = true;
				}
				if (gWigNet && !gGameStateIsSaveOrLoad) {
					gINetAcceptedUserCount = 0;
					memset(&gINetAcceptedStatus, 0, sizeof(gINetAcceptedStatus));
					if (!gMultiplayerConnectState) {
						gWigNet->SetMode(true, gTotalPlayers, true, true);
						gWigNet->ChangeMemberName(GetMemberName(true, 1), true);
						gDoLeaveCheck = false;
						gLeaveCheckStartTick = 0;
						BackToAndJumpTo("HOST_MP2");
					} else {
						gWigNet->SetMode(false, gTotalPlayers, true, true);
						gWigNet->ChangeMemberName(GetMemberName(false, 1), true);
						gDoLeaveCheck = false;
						gLeaveCheckStartTick = 0;
						BackToAndJumpTo("JOIN_MP2");
					}
				}
			} else if (gGameType == GameTypeModem) {
				if (gWigNet) {
					BackToAndJumpTo("MULTIPLAYERTYPE");
					CreateWigNet();
					strcpy(gNetMessageString, "");
					gNetNetworkType = WIGNET_MODEM;
					if (gMultiplayerConnectState != 1) BackToAndJumpTo("CONNECTION_TYPE");
					gIsNetworkGame = true;
				}
				if (gWigNet && !gGameStateIsSaveOrLoad) {
					gINetAcceptedUserCount = 0;
					memset(&gINetAcceptedStatus, 0, sizeof(gINetAcceptedStatus));
					gGameRequest = false;
					if (!gMultiplayerConnectState) {
						gWigNet->SetMode(true, gTotalPlayers, true, true);
						gWigNet->ChangeMemberName(GetMemberName(true, 1), true);
						gDoLeaveCheck = false;
						gLeaveCheckStartTick = 0;
						BackToAndJumpTo("HOST_MP2");
					} else {
						gWigNet->SetMode(false, gTotalPlayers, true, true);
						gWigNet->ChangeMemberName(GetMemberName(false, 1), true);
						gDoLeaveCheck = false;
						gLeaveCheckStartTick = 0;
						BackToAndJumpTo("JOIN_MP2");
					}
				}
			}
		} else {
			BackToAndJumpTo(fPendingMenuName);
		}
		if (!strncmp(fPendingMenuName, "MVE_", 4)) SetMouseState(false);
		RedrawMenu(gBackBuf);
		break;
	case eUICommandJumpToMenu: {
		fPendingCommand = eUICommandNone;
		if (!strlen(fPendingMenuName)) return;
		if (!strcmp(fPendingMenuName, "CONFIRM_ABORT_MP") && (gGameType == GameTypeSerial || gGameType == GameTypeModem)) {
			strcpy(fPendingMenuName, "ABORT_CONNECTION");
		} else if (!strcmp(fPendingMenuName, "LOAD") && !DoesSaveSlotZeroExist()) {
			strcpy(fPendingMenuName, "NO_SAVED_GAMES");
		}
		bf found = false;
		if (FindMenu("ERROR_MESSAGE") && !strcmp(fPendingMenuName, "ERROR_MESSAGE")) found = true;
		if (found) break;
		BackToAndJumpTo(fPendingMenuName);
		if (!strncmp(fPendingMenuName, "MVE_", 4)) SetMouseState(false);
		RedrawMenu(gBackBuf);
		break;
	}
	case eUICommandQuitAndJumpToMenu:
		fPendingCommand = eUICommandNone;
		QuitAndJumpToMenu();
		if (!strcmp(fPendingMenuName, "ABORT_MP_GAME")) {
			BackToAndJumpTo("MAINMENU");
			if (gGameType == GameTypeSkirmish) {
				BackToAndJumpTo("MULTIPLAYERTYPE");
				BackToAndJumpTo("SCORE");
			} else if (gGameType == GameTypeInternet) {
				BackToAndJumpTo("MULTIPLAYERTYPE");
				CreateWigNet();
				gNetNetworkType = WIGNET_INET;
				BackToAndJumpTo("INETLOBBY");
			} else if (gGameType == GameTypeNetwork) {
				BackToAndJumpTo("MULTIPLAYERTYPE");
				CreateWigNet();
				gNetNetworkType = WIGNET_PIX;
				BackToAndJumpTo("IPXLOBBY");
			} else if (gGameType == GameTypeSerial) {
				BackToAndJumpTo("MULTIPLAYERTYPE");
				CreateWigNet();
				gNetNetworkType = WIGNET_SERIAL;
				BackToAndJumpTo("CONNECTION_TYPE");
			} else if (gGameType == GameTypeModem) {
				BackToAndJumpTo("MULTIPLAYERTYPE");
				CreateWigNet();
				gNetNetworkType = WIGNET_MODEM;
				BackToAndJumpTo("CONNECTION_TYPE");
			}
		} else if (!strcmp(fPendingMenuName, "SCORE")) {
			BackToAndJumpTo("MAINMENU");
			if (gGameType == GameTypeCampaign) {
				if (gMissionNumber <= 9) {
					if (gUseCampaignSelection) BackToAndJumpTo("GLOBE");
					else BackToAndJumpTo("LOADMISSION");
				} else BackToAndJumpTo("CREDITS");
				strcpy(fPendingMenuName, "SCORE_SINGLE");
			} else if (gGameType == GameTypeInternet) {
				BackToAndJumpTo("MULTIPLAYERTYPE");
			}
			BackToAndJumpTo(fPendingMenuName);
		} else if (!strcmp(fPendingMenuName, "LOADMISSION")) {
			BackToAndJumpTo("MAINMENU");
			if (gGameType == GameTypeCampaign) {
				if (gMissionNumber <= 9) {
					if (gUseCampaignSelection) {
						BackToAndJumpTo("GLOBE");
						if (gMissionFailed) gMissionFailed = false;
					} else BackToAndJumpTo("LOADMISSION");
				}
				strcpy(fPendingMenuName, "SCORE_SINGLE");
			} else if (gGameType == GameTypeSkirmish) BackToAndJumpTo("SCORE");
		} else {
			if (!strcmp(fPendingMenuName, "HOUSESELECTION")) BackToAndJumpTo("MAINMENU");
			BackToAndJumpTo(fPendingMenuName);
		}
		if (!strncmp(fPendingMenuName, "MVE_", 4)) SetMouseState(false);
		RedrawMenu(gBackBuf);
		break;
	case eUICommandRemoveMenu:
		fPendingCommand = eUICommandNone;
		RemoveMenu();
		RedrawMenu(gBackBuf);
		break;
	case eUICommandBackTo: {
		fPendingCommand = eUICommandNone;
		if (!gUIMgr->FindMenu(fPendingMenuName)) DebugFatal("BackTo error", " ");
		if (!FindMenu(fPendingMenuName)) break;
		bf found = false;
		while (!found && fMenus[fCurrentMenu]) {
			if (!strcmp(fPendingMenuName, fMenus[fCurrentMenu]->GetfMenuName())) found = true;
			else BackTo(fCurrentMenu, true);
		}
		RedrawMenu(gBackBuf);
		break;
	}
	case eUICommandBackToAndJumpTo:
		fPendingCommand = eUICommandNone;
		if (FindMenu(fPendingMenuName)) {
			bf found = false;
			while (!found && fMenus[fCurrentMenu]) {
				if (!strcmp(fPendingMenuName, fMenus[fCurrentMenu]->GetfMenuName())) found = true;
				else BackTo(fCurrentMenu, true);
			}
		}
		BackToAndJumpTo(fPendingMessage);
		if (!strncmp(fPendingMessage, "MVE_", 4)) SetMouseState(false);
		RedrawMenu(gBackBuf);
		break;
	}
	gUICommandDispatchActive = false;
}

// 0x00474250
void CUIManager::UnCheck(const ch *name, s4 checkedState)
{
	CCheckBox *box = FindCheckBox(name, NULL);
	if (box) box->SetfCheckedState(checkedState);
}

// 0x00474280
void CUIManager::AddStringInList(CEditBox *edit, const ch *name)
{
	CListBox *list = FindListBox(name, NULL);
	if (list && strlen(edit->GetfText())) {
		list->AddEntry(edit->GetfText(), 0, 0);
		edit->SetText(NULL);
	}
}

// 0x004742F0
void CUIManager::AddStringInList(CButton *button, const ch *name)
{
	if (!fMenus[fCurrentMenu]) {
		return;
	}
	for (u2 i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fEditBoxes); i++) {
		CEditBox *edit = fMenus[fCurrentMenu]->fEditBoxes[i];
		if (edit && !strcmp(name, edit->GetfUniqueName())) {
			CEditBox *source = NULL;
			u1 command;
			for (command = 0; command < edit->GetfCommandCount(); command++) {
				if (edit->fCommands[command].id == eUICommandAddStringInList) {
					source = edit;
					break;
				}
			}
			if (source) {
				for (u2 j = 0; j < ARRAY_SIZE(fMenus[fCurrentMenu]->fListBoxes); j++) {
					CListBox *list = fMenus[fCurrentMenu]->fListBoxes[j];
					if (list && !strcmp(source->fCommands[command].arg1, list->GetfUniqueName())) {
						if (strlen(source->GetfText())) {
							list->AddEntry(source->GetfText(), 0, 0);
							source->SetText(NULL);
						}
					}
				}
			}
		}
	}
}

// 0x004744B0
void CUIManager::RemoveStringInList(const ch *name)
{
	if (fMenus[fCurrentMenu]) {
		for (u2 i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fListBoxes); i++) {
			CListBox *list = fMenus[fCurrentMenu]->fListBoxes[i];
			if (list && strcmp(name, list->GetfUniqueName()) == 0) {
				list->DelEntry();
			}
		}
	}
}

// 0x00474540
void CUIManager::SetStringInTextBox(const ch *name, ch *text)
{
	if (!fMenus[fCurrentMenu]) {
		return;
	}
	for (u2 i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fTextBoxes); i++) {
		CTextBox *textBox = fMenus[fCurrentMenu]->fTextBoxes[i];
		if (textBox && strcmp(name, textBox->GetfUniqueName()) == 0) {
			fMenus[fCurrentMenu]->fTextBoxes[i]->SetfTextID(GetTextID(text));
		}
	}
}

// 0x00474600
void CUIManager::SetIfOn(const ch *name, const ch *value, s4 on)
{
	if (on) {
		for (u2 index = 0; index < ARRAY_SIZE(gS2Globals); index++) {
			if (strcmp(name, gS2Globals[index].name) == 0) {
				*(s2 *)gS2Globals[index].global = atoi(value);
			}
		}
	}
}

// 0x00474670
void CUIManager::SetIfOff(const ch *name, const ch *value, s4 on)
{
	if (!on) {
		for (u2 index = 0; index < ARRAY_SIZE(gS2Globals); index++) {
			if (strcmp(name, gS2Globals[index].name) == 0) {
				*(s2 *)gS2Globals[index].global = atoi(value);
			}
		}
	}
}

// 0x004746E0
void CUIManager::SetOnIf(CUIObject *object, const ch *name, const ch *value)
{
	if (object->GetfType() == CInterface::eUIWidgetToggleButton) {
		CToggleButton *button = static_cast<CToggleButton *>(object);
		for (u2 index = 0; index < ARRAY_SIZE(gS2Globals); index++) {
			if (strcmp(name, gS2Globals[index].name) == 0 && *(s2 *)gS2Globals[index].global == atoi(value)) button->SetfCurrentState(1);
		}
	}
}

// 0x00474780
void CUIManager::SetOffIf(CUIObject *object, const ch *name, const ch *value)
{
	if (object->GetfType() == CInterface::eUIWidgetToggleButton) {
		CToggleButton *button = static_cast<CToggleButton *>(object);
		for (u2 index = 0; index < ARRAY_SIZE(gS2Globals); index++) {
			if (strcmp(name, gS2Globals[index].name) == 0 && *(s2 *)gS2Globals[index].global == atoi(value)) button->SetfCurrentState(0);
		}
	}
}

// 0x00474820
void CUIManager::ResetDDraw(void)
{
	ClearScreen();
	if (gBitsPerPixel == eImageBitDepthRGB16) {
		UnloadMouse();
		if (gImagePalette) {
			MemoryFree(gImagePalette);
			gImagePalette = NULL;
		}
		PrimarySurfaceInit();
	} else {
		UnloadMouse();
		PrimarySurfaceInit();
		if (!gImagePalette) gImagePalette = (u1 *)MemoryAlloc(768, "CUIManager::ResetDDraw");
		ReadPalette();
		SetPalette(gImagePalette);
	}
	LoadMouse("mouse.bmp", "RESETDDRAW");
	ReloadImages();
	for (s4 i = 0; i < ARRAY_SIZE(fMenus); i++) if (fMenus[i]) fMenus[i]->FlagToRedraw();
}

// 0x004748D0
void CUIManager::SetAnimationState(const ch *name, const ch *state)
{
	CAnimation *animation = FindAnimation(name, NULL);
	if (animation) {
		s4 value;
		if (TryGetValueECInit(state, &value)) animation->SetState(value);
	}
}

// 0x00474910
void CUIManager::OnMouseUp(void)
{
	if (fMenus[fCurrentMenu]) {
		for (u2 i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fListBoxes); i++) {
			CListBox *list = fMenus[fCurrentMenu]->fListBoxes[i];
			if (list && list->IsMouseOverObject(gMousePos)) {
				fMenus[fCurrentMenu]->fListBoxes[i]->ExecuteDoubleClickCommands();
			}
		}
	}
}

// 0x00474970
void CUIManager::UpdateListboxes(CListBox *list)
{
	if (!fMenus[fCurrentMenu]) {
		return;
	}
	for (u2 i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fListBoxes); i++) {
		CListBox *current = fMenus[fCurrentMenu]->fListBoxes[i];
		if (current && list == current) {
			current->UpdateListboxes();
		}
	}
}

// 0x004749C0
void CUIManager::ParseEndCommands(CUIObject *except)
{
	if (!fMenus[fCurrentMenu]) {
		return;
	}
	for (u2 i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fButtons); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fButtons[i];
		if (object && except != object) {
			object->ParseCommands(1);
		}
	}
	for (i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fToggleButtons); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fToggleButtons[i];
		if (object && except != object) {
			object->ParseCommands(1);
		}
	}
	for (i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fGroupBoxes); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fGroupBoxes[i];
		if (object && except != object) {
			object->ParseCommands(1);
		}
	}
	for (i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fListBoxes); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fListBoxes[i];
		if (object && except != object) {
			object->ParseCommands(1);
		}
	}
	for (i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fCheckBoxes); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fCheckBoxes[i];
		if (object && except != object) {
			object->ParseCommands(1);
		}
	}
	for (i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fMultiStateBoxes); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fMultiStateBoxes[i];
		if (object && except != object) {
			object->ParseCommands(1);
		}
	}
	for (i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fEditBoxes); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fEditBoxes[i];
		if (object && except != object) {
			object->ParseCommands(1);
		}
	}
	for (i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fTextBoxes); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fTextBoxes[i];
		if (object && except != object) {
			object->ParseCommands(1);
		}
	}
	for (i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fValueBars); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fValueBars[i];
		if (object && except != object) {
			object->ParseCommands(1);
		}
	}
}

// 0x00474B60
void CUIManager::RefreshObjects(s4 all)
{
	if (!fMenus[fCurrentMenu]) return;
	if (!all) {
		for (u2 i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fListBoxes); i++) {
			CUIObject *object = fMenus[fCurrentMenu]->fListBoxes[i];
			if (object) object->RefreshValues();
		}
		return;
	}
	for (u2 i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fButtons); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fButtons[i];
		if (object) object->RefreshValues();
	}
	for (i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fToggleButtons); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fToggleButtons[i];
		if (object) object->RefreshValues();
	}
	for (i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fGroupBoxes); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fGroupBoxes[i];
		if (object) object->RefreshValues();
	}
	for (i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fListBoxes); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fListBoxes[i];
		if (object) object->RefreshValues();
	}
	for (i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fCheckBoxes); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fCheckBoxes[i];
		if (object) object->RefreshValues();
	}
	for (i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fMultiStateBoxes); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fMultiStateBoxes[i];
		if (object) object->RefreshValues();
	}
	for (i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fEditBoxes); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fEditBoxes[i];
		if (object) object->RefreshValues();
	}
	for (i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fTextBoxes); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fTextBoxes[i];
		if (object) object->RefreshValues();
	}
	for (i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fValueBars); i++) {
		CUIObject *object = fMenus[fCurrentMenu]->fValueBars[i];
		if (object) object->RefreshValues();
	}
}

// 0x00474CF0
void CUIManager::UICheckSaveGame(const ch *listName, const ch *editName)
{
	CEditBox *edit = FindEditBox(editName, NULL);
	CListBox *list = FindListBox(listName, NULL);
	if (edit && list && strlen(edit->GetfText())) {
		bf found = false;
		for (u2 index = 0; index < list->GetfEntryCount() - 1; index++) {
			if (!strcmpi(edit->GetfText(), list->GetEntryString(index + 1))) found = true;
		}
		if (!found && list->GetfSelectedEntry() <= 0) {
			UISaveGame(listName, editName, false);
			return;
		}
		QueueMenu(eUICommandJumpToMenu, "CONFIRM_OVERWRITE", NULL);
		return;
	}
	if (edit && list && !strlen(edit->GetfText())) QueueMenu(eUICommandJumpToMenu, "SAVE_DESC", NULL);
}

// 0x00474E20
void CUIManager::UISaveGame(const ch *listName, const ch *editName, bf backTwo)
{
	CEditBox *edit = FindEditBox(editName, FindMenu("SAVE"));
	CListBox *list = FindListBox(listName, FindMenu("SAVE"));
	if (!edit) return;
	if (!list) return;
	if (!strlen(edit->GetfText())) return;
	u2 index;
	if (list->GetfSelectedEntry() > 0) index = list->GetfSelectedEntry() - 1;
	else index = list->GetfEntryCount();
	for (u2 scan = 0; scan < list->GetfEntryCount() - 1; scan++) {
		if (!strcmpi(edit->GetfText(), list->GetEntryString(scan + 1))) index = scan + 1;
	}
	if (list->GetfEmptySlot()) index--;
	DWORD sectorsPerCluster, bytesPerSector, freeClusters, totalClusters;
	if (!GetDiskFreeSpaceA(NULL, &sectorsPerCluster, &bytesPerSector, &freeClusters, &totalClusters)) {
		DebugFatal("UISaveGame()", "GetDiskFreeSpace() error");
	}
	ch fileName[200];
	ch newName[200];
	_finddata_t fileData;
	u4 existingBytes = 0;
	sprintf(fileName, "GameSave\\S%d.SAV", index);
	if (gGameType == GameTypeSkirmish) {
		sprintf(fileName, "GameSave\\P%d.SAV", index);
	}
	s4 find = _findfirst(fileName, &fileData);
	if (find != -1) {
		existingBytes = fileData.size;
		_findclose(find);
	}
	bf enough;
	if (gGameState == GameStateMainLoop) {
		enough = kFullSaveDiskBytes / (bytesPerSector * sectorsPerCluster) < freeClusters;
		if (!enough && existingBytes >= kFullSaveDiskBytes) enough = true;
	} else {
		enough = kShortSaveDiskBytes / (bytesPerSector * sectorsPerCluster) < freeClusters;
		if (!enough && existingBytes >= kShortSaveDiskBytes) enough = true;
	}
	if (enough) {
		if (index + 1 == list->GetfEntryCount()) {
			for (s4 oldIndex = list->GetfEntryCount() - 2; oldIndex >= 0; oldIndex--) {
				if (gGameType == GameTypeSkirmish) {
					sprintf(fileName, "GameSave\\P%d.SAV", oldIndex);
				} else {
					sprintf(fileName, "GameSave\\S%d.SAV", oldIndex);
				}
				FILE *file = FileOpen(fileName, "r", "");
				if (file) {
					FileClose(file);
					if (gGameType == GameTypeSkirmish) {
						sprintf(newName, "GameSave\\P%d.SAV", oldIndex + 1);
					} else {
						sprintf(newName, "GameSave\\S%d.SAV", oldIndex + 1);
					}
					rename(fileName, newName);
				} else {
					DebugFatal("UISaveGame", "Save file %s missing", fileName);
				}
			}
		} else {
			if (gGameType == GameTypeSkirmish) {
				sprintf(fileName, "GameSave\\P%d.SAV", index);
			} else {
				sprintf(fileName, "GameSave\\S%d.SAV", index);
			}
			remove(fileName);
			for (s4 oldIndex = index - 1; oldIndex >= 0; oldIndex--) {
				if (gGameType == GameTypeSkirmish) {
					sprintf(fileName, "GameSave\\P%d.SAV", oldIndex);
				} else {
					sprintf(fileName, "GameSave\\S%d.SAV", oldIndex);
				}
				FILE *file = FileOpen(fileName, "r", "");
				if (file) {
					FileClose(file);
					if (gGameType == GameTypeSkirmish) {
						sprintf(newName, "GameSave\\P%d.SAV", oldIndex + 1);
					} else {
						sprintf(newName, "GameSave\\S%d.SAV", oldIndex + 1);
					}
					rename(fileName, newName);
				} else {
					DebugFatal("UISaveGame", "Save file %s missing", fileName);
				}
			}
		}
		if (gGameType == GameTypeSkirmish) {
			sprintf(fileName, "GameSave\\P%d.SAV", 0);
		} else {
			sprintf(fileName, "GameSave\\S%d.SAV", 0);
		}
		if (gGameState == GameStateMainLoop) SaveGame(fileName, true, edit->GetfText(), 0);
		else SaveGame(fileName, false, edit->GetfText(), 0);
		list->AddEntry(edit->GetfText(), 0, 0);
		QueueHouseSound(HOUSE_SAMPLES("GAMESAVED"), eQueuedSoundAvoidDuplicates, 0, 0);
		if (backTwo) {
			QueueMenu(eUICommandGoBackMenu, "2", NULL);
		} else {
			QueueMenu(eUICommandBackMenu, "", NULL);
		}
	} else {
		QueueMenu(eUICommandJumpToMenu, "NO_FREE_SPACE", NULL);
	}
}

// 0x004752C0
void CUIManager::LoadMission(const ch *name)
{
	fMenuFadeMode = eUIMenuFadeReveal;
	bf exists = true;
	ch buffer[200];
	ch menu[100];
	if (gIsNetworkGame) {
		sprintf(gMissionMap, "%s.map", name);
		sprintf(gMissionBriefingName, "%s.mis", "prac");
	} else if (gGameType == GameTypeSkirmish) {
		sprintf(gMissionMap, "%s.map", name);
		sprintf(gMissionBriefingName, "%s.mis", "prac");
	} else if (!strcmp(name, "test")) {
		strcpy(gMissionMap, "test");
		strcat(gMissionMap, ".map");
		strcpy(gMissionBriefingName, name);
		switch (gSideId) {
		case eSideHouseAtreides: strcat(gMissionBriefingName, "a"); break;
		case eSideHouseHarkonnen: strcat(gMissionBriefingName, "h"); break;
		case eSideHouseOrdos: strcat(gMissionBriefingName, "o"); break;
		}
		strcat(gMissionBriefingName, ".mis");
	} else {
		strcpy(gMissionBriefingName, name);
		strcat(gMissionBriefingName, ".mis");
		strcpy(gMissionMap, name);
		strcat(gMissionMap, ".map");
	}
	if (gUseBinaryMapFiles) sprintf(buffer, "_%s", gMissionBriefingName);
	else strcpy(buffer, gMissionBriefingName);
	FILE *file;
	if (gGameType == GameTypeCampaign) file = FileOpen(buffer, "rb", gMISSIONS_FOR_ONE_PLAYER_RES_PATH);
	else file = FileOpen(buffer, "rb", gMAPS_RES_PATH);
	if (file) {
		FileClose(file);
		if (gGameType == GameTypeCampaign) file = FileOpen(gMissionMap, "rb", gMISSIONS_FOR_ONE_PLAYER_RES_PATH);
		else file = FileOpen(gMissionMap, "rb", gMAPS_RES_PATH);
		if (file) FileClose(file);
		else {
			exists = false;
			DebugFatal("CUIManager::LoadMission()", "File gMissionMap %s does not exist", gMissionMap);
		}
	} else if (gGameType == GameTypeCampaign) {
		if (!CheckForCD(NULL, true)) return;
		exists = true;
	}
	if (!exists) return;
	gLoadSavedGame = false;
	if (gIsNetworkGame) gGameState = GameStateMainLoop;
	if (gGameType == GameTypeCampaign) {
		gMissionNumber = atoi(name + 1);
		switch (*name) {
		case 'A': case 'a': gSideId = eSideHouseAtreides; sprintf(menu, "MVE_ATREIDES%d", gMissionNumber); break;
		case 'H': case 'h': gSideId = eSideHouseHarkonnen; sprintf(menu, "MVE_HARKONNEN%d", gMissionNumber); break;
		case 'O': case 'o': gSideId = eSideHouseOrdos; sprintf(menu, "MVE_ORDOS%d", gMissionNumber); break;
		}
		gUIMgr->QueueMenu(eUICommandJumpToMenu, menu, NULL);
	} else if (!FindMenu("LOADING")) gUIMgr->QueueMenu(eUICommandJumpToMenu, "LOADING", NULL);
	DoPendingMenu();
}

// 0x00475740
void CUIManager::UILoadGame(const ch *name)
{
	ch buffer[200];
	TSaveHeader header;
	for (u2 i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fListBoxes); i++) {
		CListBox *list = fMenus[fCurrentMenu]->fListBoxes[i];
		if (list) {
			if (!strcmp(name, list->GetfUniqueName()) && list->GetfSelectedEntry() > 0) {
				bf full = false;
				if (list->GetEntryColour(list->GetfSelectedEntry() - 1) == GetColourID("White")) full = true;
				sprintf(buffer, "GameSave\\S%d.SAV", list->GetfSelectedEntry() - 1);
				if (gGameType == GameTypeSkirmish) sprintf(buffer, "GameSave\\P%d.SAV", list->GetfSelectedEntry() - 1);
#if DUNE_PATCH > 102
				else if (gUICDVolumeCheckEnabled && !gForceNoCD && !VolumeCheck()) return;
#endif
				if (gGameState != GameStateMainLoop) {
					if (full) {
						strcpy(gMainSaveGameName, buffer);
						gLoadSavedGame = true;
						gGameState = GameStateMainLoop;
						Back(eUICommandQuitMenu, "", NULL);
					} else {
						gUseCampaignSelection = true;
						LoadGame(buffer, false);
						Back(eUICommandQuitAndJumpToMenu, "LOADMISSION", NULL);
					}
				} else if (full) {
					FreeResources();
					FreeRadarMaps();
					gLoadSavedGame = false;
					LoadGame(buffer, true);
					Back(eUICommandQuitMenu, "", NULL);
					QueueHouseSound(HOUSE_SAMPLES("GAMELOADED"), eQueuedSoundAvoidDuplicates, 0, 0);
				} else {
					gUseCampaignSelection = true;
					gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "LOADMISSION", NULL);
					gGameState = GameStateBriefing;
					FILE *file = FileOpen(buffer, "rb", "");
					if (file) {
						FileRead(&header, sizeof(header), 1, file);
						FileRead(&gMissionNumber, 1, 1, file);
						FileRead(&gSideId, 1, 1, file);
						FileClose(file);
					}
				}
			}
		}
	}
}

// 0x00475A00
void CUIManager::GetGameSaves(CListBox *list)
{
	ch fileName[200];
	TSaveHeader header;
	s4 index = 0;
	sprintf(fileName, "GameSave\\S%d.SAV", 0);
	if (gGameType == GameTypeSkirmish) {
		sprintf(fileName, "GameSave\\P%d.SAV", 0);
	}
	sprintf(fileName, "GameSave\\S%d.SAV", 0);
	if (gGameType == GameTypeSkirmish) {
		sprintf(fileName, "GameSave\\P%d.SAV", 0);
	}
	FILE *file = FileOpen(fileName, "r", "");
	while (file) {
		FileRead(&header, sizeof(header), 1, file);
		FileClose(file);
		if (header.fullData) {
			list->AddEntry(header.nameAndTail, GetColourID("White"), index);
		} else {
			list->AddEntry(header.nameAndTail, list->GetfColour(), index);
		}
		index++;
		sprintf(fileName, "GameSave\\S%d.SAV", index);
		if (gGameType == GameTypeSkirmish) {
			sprintf(fileName, "GameSave\\P%d.SAV", index);
		}
		file = FileOpen(fileName, "r", "");
	}
}

// 0x00475B60
void CUIManager::ParseEditBox(const ch *name)
{
	for (u2 index = 0; index < ARRAY_SIZE(fMenus[fCurrentMenu]->fEditBoxes); index++) {
		CEditBox *edit = fMenus[fCurrentMenu]->fEditBoxes[index];
		if (edit && !strcmp(name, edit->GetfUniqueName()) && (strlen(edit->GetfText()) || IsCurrentlyShown("SAVE"))) {
			edit->ParseCommands(0);
		}
	}
}

// 0x00475C10
void CUIManager::CopyToEditBox(const ch *name, CListBox *list, const ch *delimiter, const ch *mode)
{
	CEditBox *edit = FindEditBox(name, NULL);
	if (edit && list->GetfEmptySlot() && !list->GetfSelectedEntry()) edit->SetText("");
	if (!edit || list->GetfSelectedEntry() <= 0) return;
	if (!strcmp(mode, "CLEAR")) {
		edit->SetText("");
		CInterface *menu = gUIMgr->fMenus[gUIMgr->fCurrentMenu];
		if (menu) {
			for (s4 index = 0; index < ARRAY_SIZE(menu->fEditBoxes); index++) {
				CEditBox *other = menu->fEditBoxes[index];
				if (other) other->SetfFocused(0);
			}
		}
		edit->SetfFocused(1);
	} else {
		ch text[200];
		strcpy(text, list->GetEntryString(list->GetfSelectedEntry() - 1));
		ch *value = text;
		if (delimiter) {
			if (!strcmp(name, "phoneNumber")) {
				value = strtok(text, delimiter);
			} else if (!strcmp(name, "phoneName")) {
				u4 start = strcspn(text, delimiter);
				while (text[++start] == ' ');
				value = &text[start];
			} else {
				value = strtok(text, delimiter);
			}
		}
		edit->SetText(value);
	}
	edit->ApplyValue();
}

// 0x00475F50
void CUIManager::CopyUserToEditBoxes(CListBox *list, const ch *name, const ch *secondName)
{
	CEditBox *first = FindEditBox(name, NULL);
	CEditBox *second = FindEditBox(secondName, NULL);
	if (first && second && list->GetfSelectedEntry() > 0) {
		u1 slot = list->GetfSelectedEntry() - 1;
		ch *nick = gINetNickRecords[slot].nick;
		gINetNickIndex = slot + 1;
		gINetNickRecords[slot].enabled = true;
		first->SetText(nick);
		second->SetText(gINetNickRecords[slot].password);
		first->ApplyValue();
		second->ApplyValue();
		gPasswordPlaintext = true;
		gINetNickRecords[gINetNickIndex - 1].enabled = true;
	}
}

// 0x004760C0
void CUIManager::DeleteGame(const ch *name)
{
	ch oldName[200];
	ch fileName[200];
	ch newName[200];
	for (u2 index = 0; index < ARRAY_SIZE(fMenus[fCurrentMenu - 1]->fListBoxes); index++) {
		CListBox *list = fMenus[fCurrentMenu - 1]->fListBoxes[index];
		if (list && !strcmp(name, list->GetfUniqueName()) && list->GetfSelectedEntry() > 0) {
			s4 destination = list->GetfSelectedEntry() - 1;
			sprintf(fileName, "GameSave\\S%d.SAV", destination);
			if (gGameType == GameTypeSkirmish) {
				sprintf(fileName, "GameSave\\P%d.SAV", destination);
			}
			remove(fileName);
			s4 source = destination + 1;
			sprintf(oldName, "GameSave\\S%d.SAV", source);
			if (gGameType == GameTypeSkirmish) {
				sprintf(oldName, "GameSave\\P%d.SAV", source);
			}
			FILE *file = FileOpen(oldName, "r", "");
			while (file) {
				FileClose(file);
				sprintf(newName, "GameSave\\S%d.SAV", destination);
				if (gGameType == GameTypeSkirmish) {
					sprintf(newName, "GameSave\\P%d.SAV", destination);
				}
				rename(oldName, newName);
				destination++;
				source++;
				sprintf(oldName, "GameSave\\S%d.SAV", source);
				if (gGameType == GameTypeSkirmish) {
					sprintf(oldName, "GameSave\\P%d.SAV", source);
				}
				file = FileOpen(oldName, "r", "");
			}
			list->DelEntry();
		}
	}
	gUIMgr->QueueMenu(eUICommandBackMenu, "", NULL);
}

// 0x004762E0
void CUIManager::LoadSavedGame(const ch *name)
{
}

// 0x004762F0
void CUIManager::PlayMissionStateSound(const ch *name)
{
	if (!gSoundOn) return;
	if (!strcmp(name, "S_MISSIONABORT")) {
		QueueHouseSound(HOUSE_SAMPLES("MISSIONABORT"), eQueuedSoundAvoidDuplicates, 0, 0);
	} else if (!strcmp(name, "S_MISSIONFAILED")) {
		QueueHouseSound(HOUSE_SAMPLES("MISSIONFAILED"), eQueuedSoundAvoidDuplicates, 0, 0);
	} else if (!strcmp(name, "S_MISSIONWON")) {
		QueueHouseSound(HOUSE_SAMPLES("MISSIONWON"), eQueuedSoundAvoidDuplicates, 0, 0);
	} else if (gGameState == GameStateMainLoop) {
		gSampleMgr->PlaySound(GetSampleID(name), 64, gSFXVolume, 0, 5, 0);
	} else {
		gSampleMgr->PlaySound(GetSampleID(name), 64, 100, 0, 5, 0);
	}
}

// 0x00476470
void CUIManager::StopCDTrack(s4 unused)
{
	gSampleMgr->CloseStream();
	strcpy(gMissionCurrentMusicName, "");
}

// 0x004764B0
void CUIManager::PlayCDTrack(const ch *name)
{
	ch filename[100];
	for (u2 i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fListBoxes); i++) {
		CListBox *list = fMenus[fCurrentMenu]->fListBoxes[i];
		if (list && !strcmp(name, list->GetfUniqueName()) && list->GetfSelectedEntry() > 0) {
			ch *music = GetMusicName(list->GetfSelectedEntry() - 1);
			sprintf(filename, "%s.aud", music);
			gSampleMgr->OpenStream(filename);
			strcpy(gMissionCurrentMusicName, music);
		}
	}
}

// 0x00476590
void CUIManager::GetCDTracks(CListBox *list)
{
	ch text[60];
	_finddata_t data;
	ch pattern[200];
	if (gSampleMgr) {
		s4 selected = -1;
		list->Clear();
		sprintf(pattern, "%s*.aud", gMUSIC_RES_PATH);
		s4 handle = _findfirst(pattern, &data);
#if DUNE_PATCH <= 102
		if (handle == -1) {
			OutputDebugString("No music tracks found in data\\");
		} else {
#else
		if (handle != -1) {
#endif
			sprintf(text, "music_%s", data.name);
			text[strlen(text) - 4] = 0;
			if (GetTextID(text)) {
				list->AddEntry(GetTextString(GetTextID(text), true), 0, 0);
				if (!strcmpi(gMissionCurrentMusicName, text + 6)) selected = list->GetfEntryCount();
			}
			while (!_findnext(handle, &data)) {
				sprintf(text, "music_%s", data.name);
				text[strlen(text) - 4] = 0;
				if (GetTextID(text)) {
					list->AddEntry(GetTextString(GetTextID(text), true), 0, 0);
					if (!strcmpi(gMissionCurrentMusicName, text + 6)) selected = list->GetfEntryCount();
				}
			}
			_findclose(handle);
		}
		if (selected != -1) list->HandleEntrySelection(selected, false);
		if (!gCurrentCDTrack) gCurrentCDTrack = 1;
	}
}

// 0x00476770
ch *CUIManager::GetMusicName(s4 index)
{
	ch pattern[200];
	_finddata_t data;
	sprintf(pattern, "%s*.aud", gMUSIC_RES_PATH);
	s4 handle = _findfirst(pattern, &data);
#if DUNE_PATCH <= 102
	if (handle == -1) {
		OutputDebugString("No music tracks found in data\\");
		return NULL;
	}
#else
	if (handle == -1) return NULL;
#endif
	if (!index) {
		_findclose(handle);
		strcpy(gUIMusicName, data.name);
		gUIMusicName[strlen(gUIMusicName) - 4] = 0;
		return gUIMusicName;
	}
	while (!_findnext(handle, &data)) {
		sprintf(gUIMusicName, "music_%s", data.name);
		gUIMusicName[strlen(gUIMusicName) - 4] = 0;
		if (!--index) {
			_findclose(handle);
			strcpy(gUIMusicName, data.name);
			gUIMusicName[strlen(gUIMusicName) - 4] = 0;
			return gUIMusicName;
		}
	}
	_findclose(handle);
	return NULL;
}

// 0x004768E0
void CUIManager::GetToggleStatus(const ch *name, const ch *value, CToggleButton *button)
{
	for (u2 index = 0; index < ARRAY_SIZE(gBFGlobals); index++) {
		if (strcmp(name, gBFGlobals[index].name) == 0) {
			if (value && strcmp(value, "OFF") == 0) {
				if (*(bf *)gBFGlobals[index].global) button->SetfCurrentState(!button->GetfCurrentState());
			} else if (value && strcmp(value, "ON") == 0 && !*(bf *)gBFGlobals[index].global) button->SetfCurrentState(!button->GetfCurrentState());
		}
	}
}

// 0x00476A00
void CUIManager::ResetToggleButton(const ch *name)
{
	for (u2 i = 0; i < ARRAY_SIZE(fMenus[fCurrentMenu]->fToggleButtons); i++) {
		CToggleButton *button = fMenus[fCurrentMenu]->fToggleButtons[i];
		if (button && strcmp(name, button->GetfUniqueName()) == 0) {
			button->SetfCurrentState(0);
			gRepeatTrack = false;
		}
	}
}

// 0x00476AA0
void CUIManager::LoadGfxIfValueU1Is(CUIObject *object, const ch *imageName, const ch *name, const ch *value)
{
	u1 current;
	if (object->GetfType() == CInterface::eUIWidgetGroupBox && TryGetValueU1Init(name, &current)) {
		if (atoi(value) == current) static_cast<CGroupBox *>(object)->SetfBackImageName(imageName);
	}
}

// 0x00476AF0
void CUIManager::LoadColourInformation()
{
	if (!gColourTable) {
		ch name[20];
		ch line[200];
		ch buffer[200];
		ch token[200];
		u2 count = 0;
		sprintf(buffer, "UI_data\\%s", "colours.uii");
		FILE *file = FileOpen(buffer, "r", NULL);
		if (!file) {
			DebugFatal("gUIMgr::LoadColourInformation()", "File %s not found.", buffer);
		}
		while (!feof(file)) {
			ParseLineToBuffer(line, sizeof(line), file);
			if (strlen(line) && line[0] != '/') {
				count++;
			}
		}
		FileClose(file);
		gColourTable = (TColourTableEntry **)MemoryAlloc(sizeof(*gColourTable) * count, "CUIManager::LoadColourInformation");
		file = FileOpen(buffer, "r", NULL);
		if (file) {
			u2 index = 0;
			gColourTableCount = count;
			while (!feof(file)) {
				ParseLineToBuffer(line, sizeof(line), file);
				if (strlen(line) && line[0] != '/') {
					gColourTable[index] = new TColourTableEntry;
					gColourTable[index]->colour.rgbRed = GetIntFromLine(line, 1);
					gColourTable[index]->colour.rgbGreen = GetIntFromLine(line, 2);
					gColourTable[index]->colour.rgbBlue = GetIntFromLine(line, 3);
					gColourTable[index]->colour.rgbReserved = 0;
					GetStringFromLine(line, 0, token);
					gColourTable[index]->id = (ch *)MemoryAlloc(strlen(token) + 1, "CUIManager::LoadColourInformation (id)");
					strcpy(gColourTable[index]->id, token);
					index++;
				}
			}
			FileClose(file);
			for (u1 colourIndex = 0; colourIndex < ARRAY_SIZE(gUINetColours); colourIndex++) {
				sprintf(name, "NetColour%d", colourIndex);
				s4 colourID = GetColourID(name);
				u1 *rgb = GetNetColourBGR(colourIndex);
				gColourTable[colourID]->colour.rgbRed = rgb[2];
				gColourTable[colourID]->colour.rgbGreen = rgb[1];
				gColourTable[colourID]->colour.rgbBlue = rgb[0];
				sprintf(name, "NetFadedColour%d", colourIndex);
				colourID = GetColourID(name);
				rgb = GetNetColourBGR(colourIndex);
				gColourTable[colourID]->colour.rgbRed = rgb[2];
				gColourTable[colourID]->colour.rgbGreen = rgb[1];
				gColourTable[colourID]->colour.rgbBlue = rgb[0];
			}
		}
	}
}

// 0x00476E00
void CUIManager::LoadTextInformation()
{
	if (!gTextTable) {
		u2 count = 0;
		ch buffer[200];
		ch line[5600];
		ch string[5600];
		sprintf(buffer, "UI_data\\%s", "text.uii");
		FILE *file = FileOpen(buffer, "r", NULL);
		if (!file) {
			DebugFatal("gUIMgr::LoadTextInformation()", "File %s not found.", buffer);
		}
		while (!feof(file)) {
			ParseLineToBuffer(line, sizeof(line), file);
			if (strlen(line) && line[0] != '/') {
				count++;
			}
		}
		FileClose(file);
		gTextTable = (TUITextTableEntry **)MemoryAlloc(sizeof(*gTextTable) * count, "CUIManager::LoadTextInformation");
		file = FileOpen(buffer, "r", NULL);
		if (file) {
			gTextTableCount = count;
			u2 index = 0;

			while (!feof(file)) {
				ParseLineToBuffer(line, sizeof(line), file);
				if (strlen(line) && line[0] != '/') {
					ch *cursor = line;
					bf expectingOpen = true;
					u1 seenCount = 0;
					u1 bracketCount = 0;
					for (u4 c = 0; c < strlen(line); c++) {
						ch character = line[c];
						if (character == '{' || character == '}') {
							if (expectingOpen && character == '{') {
								bracketCount++;
								expectingOpen = false;
							} else if (!expectingOpen && character == '}') {
								bracketCount++;
								expectingOpen = true;
							}
							seenCount++;
							if (seenCount == 2 && bracketCount != 2) {
								DebugFatal("gUIMgr::LoadTextInformation()", "String %s \ndoes not have the brackets \nin the right order", line);
							}
						}
					}
					if (bracketCount < 2) {
						DebugFatal("gUIMgr::LoadTextInformation()", "String %s \ndoes not have enough brackets, \nor they are not in the right order", line);
					}
					gTextTable[index] = new TUITextTableEntry;
					GetStringFromLine(line, 0, string);
					gTextTable[index]->id = (ch *)MemoryAlloc(strlen(string) + 1, "CUIManager::LoadTextInformation (id)");
					strcpy(gTextTable[index]->id, string);
					strcpy(string, "");
					s4 closed = 0;
					s4 inside = 0;
					while (!closed) {
						if (*cursor == '{') {
							inside = 1;
						} else if (*cursor == '}') {
							closed = 1;
						} else if (inside) {
							strncat(string, cursor, 1);
						}
						cursor++;
					}
					gTextTable[index]->text = (ch *)MemoryAlloc(strlen(string) + 1, "CUIManager::LoadTextInformation (text)");
					strcpy(gTextTable[index]->text, string);
					index++;
				}
			}
			FileClose(file);
		}
	}
}

// 0x00477190
void CUIManager::LoadMenuInformation()
{
	if (!gMenuTable) {
		u2 count = 0;
		ch string[200];
		ch line[200];
		ch buffer[200];
		sprintf(buffer, "UI_data\\%s", "menus.uii");
		FILE *file = FileOpen(buffer, "r", NULL);
		if (!file) {
			DebugFatal("gUIMgr::LoadMenuInformation()", "File %s not found.", buffer);
		}
		while (!feof(file)) {
			ParseLineToBuffer(line, sizeof(line), file);
			if (strlen(line) && line[0] != '/') {
				count++;
			}
		}
		FileClose(file);
		gMenuTable = (TMenuTableEntry **)MemoryAlloc(sizeof(*gMenuTable) * count, "CUIManager::LoadMenuInformation");
		file = FileOpen(buffer, "r", NULL);
		if (file) {
			gMenuTableCount = count;
			u2 index = 0;
			while (!feof(file)) {
				ParseLineToBuffer(line, sizeof(line), file);
				if (strlen(line) && line[0] != '/') {
					gMenuTable[index] = new TMenuTableEntry;
					GetStringFromLine(line, 3, string);
					if (!strncmp(string, "FADE", 4)) {
						gMenuTable[index]->leavingFade = eUIMenuFadeDarken;
					} else if (!strncmp(string, "TWEEN", 5)) {
						gMenuTable[index]->leavingFade = eUIMenuFadeTween;
					} else if (!strncmp(string, "SKIP", 4)) {
						gMenuTable[index]->leavingFade = eUIMenuFadeSkip;
					} else {
						DebugFatal("LoadMenuInformation()", "no valid leaving fade");
					}
					GetStringFromLine(line, 2, string);
					if (!strncmp(string, "FADE", 4)) {
						gMenuTable[index]->enteringFade = eUIMenuFadeReveal;
					} else if (!strncmp(string, "TWEEN", 5)) {
						gMenuTable[index]->enteringFade = eUIMenuFadeTween;
					} else if (!strncmp(string, "SKIP", 4)) {
						gMenuTable[index]->enteringFade = eUIMenuFadeSkip;
					} else {
						DebugFatal("LoadMenuInformation()", "no valid entering fade");
					}
					GetStringFromLine(line, 1, string);
					gMenuTable[index]->file = (ch *)MemoryAlloc(strlen(string) + 1, "CUIManager::LoadMenuInformation (file)");
					strcpy(gMenuTable[index]->file, string);
					GetStringFromLine(line, 0, string);
					gMenuTable[index]->id = (ch *)MemoryAlloc(strlen(string) + 1, "CUIManager::LoadMenuInformation (id)");
					strcpy(gMenuTable[index]->id, string);
					index++;
				}
			}
			FileClose(file);
		}
	}
}

// 0x00477530
void CUIManager::LoadSampleInformation()
{
	if (!gSampleTable) {
		u2 count = 0;
		ch line[200];
		ch string[200];
		ch buffer[200];
		sprintf(buffer, "UI_data\\%s", "samples.uii");
		FILE *file = FileOpen(buffer, "r", NULL);
		if (!file) {
			DebugFatal("gUIMgr::LoadSampleInformation()", "File %s not found.", buffer);
		}
		while (!feof(file)) {
			ParseLineToBuffer(line, sizeof(line), file);
			if (strlen(line) && line[0] != '/') {
				count++;
			}
		}
		FileClose(file);
		gSampleTable = (TSampleTableEntry **)MemoryAlloc(sizeof(*gSampleTable) * count, "CUIManager::LoadSampleInformation");
		file = FileOpen(buffer, "r", NULL);
		if (file) {
			gSampleTableCount = count;
			u2 index = 0;
			while (!feof(file)) {
				ParseLineToBuffer(line, sizeof(line), file);
				if (strlen(line) && line[0] != '/') {
					gSampleTable[index] = new TSampleTableEntry;
					GetStringFromLine(line, 1, string);
					gSampleTable[index]->file = (ch *)MemoryAlloc(strlen(string) + 1, "CUIManager::LoadSampleInformation (file)");
					strcpy(gSampleTable[index]->file, string);
					GetStringFromLine(line, 0, string);
					gSampleTable[index]->id = (ch *)MemoryAlloc(strlen(string) + 1, "CUIManager::LoadSampleInformation (id)");
					strcpy(gSampleTable[index]->id, string);
					gSampleTable[index]->rateLimitTick = 0;
					index++;
				}
			}
			FileClose(file);
		}
	}
}

// 0x00477790
void CUIManager::LoadCampaignInformation()
{
	u1 house = 0;
	u1 mission = 0;
	bf finished = false;
	ch token[20];
	FILE *file = FileOpen("Campaign.txt", "r", NULL);
	ch line[200];
	if (!file) {
		DebugFatal("gUIMgr::LoadCampaignInformation()", "File Campaign.Txt not found.");
	}

	while (!feof(file) && !finished) {
		ParseLineToBuffer(line, sizeof(line), file);
		if (strlen(line) && line[0] != '/') {
			gCampaignTable[house][mission].region1 = GetIntFromLine(line, 0);
			gCampaignTable[house][mission].region2 = GetIntFromLine(line, 1);
			GetStringFromLine(line, 2, token);
			if (!strcmpi(token, "North")) {
				gCampaignTable[house][mission].direction1 = eCampaignDirectionNorth;
			} else if (!strcmpi(token, "NorthEast")) {
				gCampaignTable[house][mission].direction1 = eCampaignDirectionNorthEast;
			} else if (!strcmpi(token, "East")) {
				gCampaignTable[house][mission].direction1 = eCampaignDirectionEast;
			} else if (!strcmpi(token, "SouthEast")) {
				gCampaignTable[house][mission].direction1 = eCampaignDirectionSouthEast;
			} else if (!strcmpi(token, "South")) {
				gCampaignTable[house][mission].direction1 = eCampaignDirectionSouth;
			} else if (!strcmpi(token, "SouthWest")) {
				gCampaignTable[house][mission].direction1 = eCampaignDirectionSouthWest;
			} else if (!strcmpi(token, "West")) {
				gCampaignTable[house][mission].direction1 = eCampaignDirectionWest;
			} else if (!strcmpi(token, "NorthWest")) {
				gCampaignTable[house][mission].direction1 = eCampaignDirectionNorthWest;
			} else {
				gCampaignTable[house][mission].direction1 = eCampaignDirectionNorth;
			}
			gCampaignTable[house][mission].point1.x = (s2)GetIntFromLine(line, 3);
			gCampaignTable[house][mission].point1.y = (s2)GetIntFromLine(line, 4);
			GetStringFromLine(line, 5, token);
			if (!strcmpi(token, "North")) {
				gCampaignTable[house][mission].direction2 = eCampaignDirectionNorth;
			} else if (!strcmpi(token, "NorthEast")) {
				gCampaignTable[house][mission].direction2 = eCampaignDirectionNorthEast;
			} else if (!strcmpi(token, "East")) {
				gCampaignTable[house][mission].direction2 = eCampaignDirectionEast;
			} else if (!strcmpi(token, "SouthEast")) {
				gCampaignTable[house][mission].direction2 = eCampaignDirectionSouthEast;
			} else if (!strcmpi(token, "South")) {
				gCampaignTable[house][mission].direction2 = eCampaignDirectionSouth;
			} else if (!strcmpi(token, "SouthWest")) {
				gCampaignTable[house][mission].direction2 = eCampaignDirectionSouthWest;
			} else if (!strcmpi(token, "West")) {
				gCampaignTable[house][mission].direction2 = eCampaignDirectionWest;
			} else if (!strcmpi(token, "NorthWest")) {
				gCampaignTable[house][mission].direction2 = eCampaignDirectionNorthWest;
			} else {
				gCampaignTable[house][mission].direction2 = eCampaignDirectionNorth;
			}
			gCampaignTable[house][mission].point2.x = (s2)GetIntFromLine(line, 6);
			gCampaignTable[house][mission].point2.y = (s2)GetIntFromLine(line, 7);
			gCampaignTable[house][mission].regionChanges[0][0] = GetIntFromLine(line, 8);
			gCampaignTable[house][mission].regionChanges[0][1] = GetIntFromLine(line, 9);
			gCampaignTable[house][mission].regionChanges[0][2] = GetIntFromLine(line, 10);
			gCampaignTable[house][mission].regionChanges[1][0] = GetIntFromLine(line, 11);
			gCampaignTable[house][mission].regionChanges[1][1] = GetIntFromLine(line, 12);
			gCampaignTable[house][mission].regionChanges[1][2] = GetIntFromLine(line, 13);
			gCampaignTable[house][mission].regionChanges[2][0] = GetIntFromLine(line, 14);
			gCampaignTable[house][mission].regionChanges[2][1] = GetIntFromLine(line, 15);
			gCampaignTable[house][mission].regionChanges[2][2] = GetIntFromLine(line, 16);
			gCampaignTable[house][mission].scoreMultiplier = GetIntFromLine(line, 17) * 0.01f;
			GetStringFromLine(line, 18, token);
			if (!strcmpi(token, "Atreides")) {
				gCampaignTable[house][mission].houseOrder[0] = eGlobeRegionHouseAtreides;
			} else if (!strcmpi(token, "Harkonnen")) {
				gCampaignTable[house][mission].houseOrder[0] = eGlobeRegionHouseHarkonnen;
			} else if (!strcmpi(token, "Ordos")) {
				gCampaignTable[house][mission].houseOrder[0] = eGlobeRegionHouseOrdos;
			}
			GetStringFromLine(line, 19, token);
			if (!strcmpi(token, "Atreides")) {
				gCampaignTable[house][mission].houseOrder[1] = eGlobeRegionHouseAtreides;
			} else if (!strcmpi(token, "Harkonnen")) {
				gCampaignTable[house][mission].houseOrder[1] = eGlobeRegionHouseHarkonnen;
			} else if (!strcmpi(token, "Ordos")) {
				gCampaignTable[house][mission].houseOrder[1] = eGlobeRegionHouseOrdos;
			}
			GetStringFromLine(line, 20, token);
			if (!strcmpi(token, "Atreides")) {
				gCampaignTable[house][mission].houseOrder[2] = eGlobeRegionHouseAtreides;
			} else if (!strcmpi(token, "Harkonnen")) {
				gCampaignTable[house][mission].houseOrder[2] = eGlobeRegionHouseHarkonnen;
			} else if (!strcmpi(token, "Ordos")) {
				gCampaignTable[house][mission].houseOrder[2] = eGlobeRegionHouseOrdos;
			}
			GetStringFromLine(line, 21, gCampaignTable[house][mission].houseAudio[0]);
			GetStringFromLine(line, 22, gCampaignTable[house][mission].houseAudio[1]);
			GetStringFromLine(line, 23, gCampaignTable[house][mission].houseAudio[2]);
			GetStringFromLine(line, 24, token);
			if (!strcmpi(token, "Atreides")) {
				gCampaignTable[house][mission].enemy = eSideHouseAtreides;
			} else if (!strcmpi(token, "Harkonnen")) {
				gCampaignTable[house][mission].enemy = eSideHouseHarkonnen;
			} else if (!strcmpi(token, "Ordos")) {
				gCampaignTable[house][mission].enemy = eSideHouseOrdos;
			}
			GetStringFromLine(line, 25, gCampaignTable[house][mission].musicName);
			if (gCampaignTable[house][mission].region1 > 0) {
				switch (house) {
				case eSideHouseAtreides:
					sprintf(gCampaignTable[house][mission].mission1, "a%dv1", mission);
					break;
				case eSideHouseHarkonnen:
					sprintf(gCampaignTable[house][mission].mission1, "h%dv1", mission);
					break;
				case eSideHouseOrdos:
					sprintf(gCampaignTable[house][mission].mission1, "o%dv1", mission);
					break;
				}
			} else {
				strcpy(gCampaignTable[house][mission].mission1, "");
			}
			if (gCampaignTable[house][mission].region2 > 0) {
				switch (house) {
				case eSideHouseAtreides:
					sprintf(gCampaignTable[house][mission].mission2, "a%dv2", mission);
					break;
				case eSideHouseHarkonnen:
					sprintf(gCampaignTable[house][mission].mission2, "h%dv2", mission);
					break;
				case eSideHouseOrdos:
					sprintf(gCampaignTable[house][mission].mission2, "o%dv2", mission);
					break;
				}
			} else {
				strcpy(gCampaignTable[house][mission].mission2, "");
			}
			mission++;
			if (mission == ARRAY_SIZE(gCampaignTable[house]) && house != eSideHouseOrdos) {
				mission = 0;
				house++;
			} else if (mission == ARRAY_SIZE(gCampaignTable[house]) && house == eSideHouseOrdos) {
				finished = true;
			}
		}
	}

	FileClose(file);
	if (!finished) {
		DebugFatal("gUIMgr::LoadCampaignInformation()", "Campaign Table not filled.");
	}
}

// 0x00477FB0
void CUIManager::LoadPhoneInfo(CListBox *list)
{
	ch line[200];
	if (list->GetfType() == CInterface::eUIWidgetListBox) {
		FILE *file = FileOpen("numbers.dat", "r", "");
		if (file) {
			ParseLineToBuffer(line, sizeof(line), file);
			line[0] = 0;
			while (!feof(file)) {
				ParseLineToBuffer(line, sizeof(line), file);
				if (strlen(line) && line[0] != '/' && line[0] != '#') {
					list->AddEntry(line, 0, 0);
				}
			}
			FileClose(file);
			list->UpdateScrollThumb();
			list->SetfRedrawPending(1);
		}
	}
}

// 0x00478100
void CUIManager::SavePhoneInfo(const ch *name)
{
	u2 i;
	CListBox *list = FindListBox(name, FindMenu("MODEM_JOIN"));
	if (!list) return;
	FILE *file = FileOpen("numbers.dat", "w", "");
	if (!file) return;
	fputs("#Phone numbers", file);
	fputs("\n", file);
	if (list->GetfEntryCount() > 0) {
		for (i = 0; i < list->GetfEntryCount() - 1; i++) {
			fputs(list->GetEntryString(i), file);
			fputs("\n", file);
		}
		fputs(list->GetEntryString(i), file);
	}
	FileClose(file);
}

// 0x004781E0
void CUIManager::LoadUserNames(CListBox *list)
{
	SetupChat(ProgramInstance);
	LPCSTR nick = NULL;
	LPCSTR password = NULL;
	bf found = false;
	gPasswordPlaintext = false;
	u1 slot;
	for (slot = 0; slot < ARRAY_SIZE(gINetNickRecords); slot++) {
		if (!gpChat->GetNick(slot + 1, &nick, &password) && strlen(nick) && strlen(password)) {
			gINetNickRecords[slot].enabled = true;
			gINetNickRecords[slot].mangled = true;
			strcpy(gINetNickRecords[slot].nick, nick);
			strcpy(gINetNickRecords[slot].password, password);
			if (!found) {
				found = true;
				strcpy(gLoginName, nick);
				strcpy(gPassword, password);
				gINetNickIndex = slot + 1;
			}
		} else {
			gINetNickRecords[slot].enabled = false;
			gINetNickRecords[slot].mangled = false;
			strcpy(gINetNickRecords[slot].nick, "");
			strcpy(gINetNickRecords[slot].password, "");
		}
	}
	if (!found) {
		gINetNickIndex = 1;
		strcpy(gLoginName, "");
		strcpy(gPassword, "");
	}
	ShutDownChat();
	if (list->GetfType() == CInterface::eUIWidgetListBox && list) {
		for (slot = 0; slot < ARRAY_SIZE(gINetNickRecords); slot++) {
			if (gINetNickRecords[slot].enabled) list->AddEntry(gINetNickRecords[slot].nick, 0, 0);
		}
		if (list->GetfEntryCount() > 0) {
			gPasswordPlaintext = true;
			return;
		}
		gUIMgr->QueueMenu(eUICommandJumpToMenu, "CONFIRM_REGISTER", NULL);
	}
}

// 0x00478460
void CUIManager::SaveUserNames(void)
{
	if (gStorePassword) {
		if (gpChat) {
			bf found = false;
			for (u1 index = 0; index < ARRAY_SIZE(gINetNickRecords); index++) {
				if (strlen(gINetNickRecords[index].nick) && !strcmpi(gINetNickRecords[index].nick, gLoginName)) found = true;
			}
			if (!found) {
				for (u1 slot = 0; slot < ARRAY_SIZE(gINetNickRecords); slot++) {
					if (!strlen(gINetNickRecords[slot].nick) || !strlen(gINetNickRecords[slot].password)) {
						gINetNickIndex = slot + 1;
						break;
					}
				}
				gpChat->SetNick(gINetNickIndex, gLoginName, gPassword, 1);
			}
		} else {
			DebugFatal("SaveUserNames()", "gpChat not open - cant save users to registry");
		}
	}
}

// 0x00478550
void CUIManager::RemoveUserName(void)
{
	LPCSTR secondNick = NULL;
	LPCSTR secondPassword = NULL;
	CListBox *list = FindListBox("userNames", FindMenu("INETLOGON"));
	u1 selected = 0;
	if (list->GetfSelectedEntry() > 0) selected = list->GetfSelectedEntry();
	if (!selected) return;
	CEditBox *edit = FindEditBox("idName", FindMenu("INETLOGON"));
	CEditBox *passwordEdit = FindEditBox("idPassword", FindMenu("INETLOGON"));
	if (!strcmpi(gINetNickRecords[selected - 1].nick, gLoginName)) {
		gLoginName[0] = 0;
		gPassword[0] = 0;
		if (edit) edit->SetText(gLoginName);
		if (passwordEdit) passwordEdit->SetText(gPassword);
	}
	SetupChat(ProgramInstance);
	gpChat->SetNick(selected, "", "", 0);
	if (!gpChat->GetNick(2, &secondNick, &secondPassword) && strlen(secondNick) && strlen(secondPassword)) {
		gpChat->SetNick(1, secondNick, secondPassword, 0);
		gpChat->SetNick(2, "", "", 0);
	}
	if (list) {
		list->Clear();
		LPCSTR nick = NULL;
		LPCSTR password = NULL;
		bf found = false;
		gPasswordPlaintext = false;
		for (u1 slot = 0; slot < ARRAY_SIZE(gINetNickRecords); slot++) {
			if (!gpChat->GetNick(slot + 1, &nick, &password) && strlen(nick) && strlen(password)) {
				gINetNickRecords[slot].enabled = true;
				gINetNickRecords[slot].mangled = true;
				strcpy(gINetNickRecords[slot].nick, nick);
				strcpy(gINetNickRecords[slot].password, password);
				if (!found) {
					found = true;
					strcpy(gLoginName, nick);
					strcpy(gPassword, password);
					gINetNickIndex = slot + 1;
				}
			} else {
				gINetNickRecords[slot].enabled = false;
				gINetNickRecords[slot].mangled = false;
				strcpy(gINetNickRecords[slot].nick, "");
				strcpy(gINetNickRecords[slot].password, "");
			}
		}
		if (!found) {
			gINetNickIndex = 1;
			strcpy(gLoginName, "");
			strcpy(gPassword, "");
		}
		for (u1 i = 0; i < ARRAY_SIZE(gINetNickRecords); i++) {
			if (gINetNickRecords[i].enabled) list->AddEntry(gINetNickRecords[i].nick, 0, 0);
		}
		if (list->GetfEntryCount() > 0) gPasswordPlaintext = true;
		list->HandleEntrySelection(0, false);
		list->SetfRedrawPending(1);
	}
	ShutDownChat();
}

// 0x004789E0
void CUIManager::AddPhoneToList(const ch *firstName, const ch *secondName, const ch *listName)
{
	CEditBox *first = FindEditBox(firstName, FindMenu("MODEM_JOIN"));
	CEditBox *second = FindEditBox(secondName, FindMenu("MODEM_JOIN"));
	CListBox *list = FindListBox(listName, FindMenu("MODEM_JOIN"));
	ch text[200];
	if (list && first && second && strlen(first->GetfText()) && strlen(second->GetfText())) {
		sprintf(text, "%s\xAC %s", second->GetfText(), first->GetfText());
		if (list->GetfSelectedEntry() > 0) list->ModifyEntryString(list->GetfSelectedEntry() - 1, text);
		else list->AddEntry(text, 0, 0);
		list->HandleEntrySelection(0, false);
	}
}

// 0x00478AD0
void CUIManager::SavePhoneNumbers(const ch *firstName, const ch *secondName, const ch *listName)
{
	CEditBox *first = FindEditBox(firstName, FindMenu("MODEM_JOIN"));
	CEditBox *second = FindEditBox(secondName, FindMenu("MODEM_JOIN"));
	CListBox *list = FindListBox(listName, FindMenu("MODEM_JOIN"));
	ch text[200];
	if (list && first && second && strlen(first->GetfText()) && strlen(second->GetfText())) {
		sprintf(text, "%s\xAC %s", second->GetfText(), first->GetfText());
		if (list->GetfSelectedEntry() > 0) {
			QueueMenu(eUICommandJumpToMenu, "OVERWRITE_NUMBER", NULL);
		} else {
			list->AddEntry(text, 0, 0);
			SavePhoneInfo(listName);
			list->HandleEntrySelection(0, false);
		}
	}
}

// 0x00478BF0
void CUIManager::DeleteEntry(const ch *name)
{
	CListBox *list = FindListBox(name, NULL);
	if (list && list->GetfSelectedEntry() > 0) list->DelEntry();
}

// 0x00478C20
void CUIManager::ReadConfig(void)
{
	FILE *file = FileOpen("dune2000.cfg", "rb", "");
	if (!file) {
		if (gForce8Bit) {
			gGameBitsPerPixel = 8;
			gBitsPerPixelChanged = true;
		} else if (gForce16Bit) {
			gGameBitsPerPixel = 16;
			gBitsPerPixelChanged = false;
		}
		if (gSpawnedGame) {
			gUIFirstTime = false;
			return;
		}
	} else {
		FileRead(&gUIFirstTime, sizeof(gUIFirstTime), 1, file);
		FileRead(&gNetUnitCount, sizeof(gNetUnitCount), 1, file);
		FileRead(&gNetTechLevel, sizeof(gNetTechLevel), 1, file);
		FileRead(&gNetStartingCredits, sizeof(gNetStartingCredits), 1, file);
		FileRead(&gNetAIPlayers, sizeof(gNetAIPlayers), 1, file);
		FileRead(&gNetCrates, sizeof(gNetCrates), 1, file);
		FileRead(&gNetWorms, sizeof(gNetWorms), 1, file);
		FileRead(gNetPlayerName, 1, 100, file);
		FileRead(&gNetPlayerSide, sizeof(gNetPlayerSide), 1, file);
		FileRead(&gNetPlayerColour, sizeof(gNetPlayerColour), 1, file);
		FileRead(gNetIPAddress, 1, sizeof(gNetIPAddress), file);
		FileRead(gNetModemPhone, 1, sizeof(gNetModemPhone), file);
		FileRead(&gNetSerialComPort, sizeof(gNetSerialComPort), 1, file);
		FileRead(&gScrollSize, sizeof(gScrollSize), 1, file);
		FileRead(&gLimitedModelPct, sizeof(gLimitedModelPct), 1, file);
		FileRead(&gGameBitsPerPixel, sizeof(gGameBitsPerPixel), 1, file);
		FileRead(&gSFXVolume, sizeof(gSFXVolume), 1, file);
		FileRead(&gCDVolume, sizeof(gCDVolume), 1, file);
		FileRead(&gAllowFindUser, sizeof(gAllowFindUser), 1, file);
		FileRead(&gAllowPageUser, sizeof(gAllowPageUser), 1, file);
		FileRead(&gLanguageFilter, sizeof(gLanguageFilter), 1, file);
		FileRead(&gShowAllGames, sizeof(gShowAllGames), 1, file);
		FileRead(&gMicrophone, sizeof(gMicrophone), 1, file);
		if (gUIFirstTime != true && gUIFirstTime != false) {
			gUIFirstTime = true;
		}
		if (gNetUnitCount > 10) {
			gNetUnitCount = 0;
		}
		if (gNetTechLevel < 1 || gNetTechLevel > 7) {
			gNetTechLevel = 1;
		}
		if (gNetStartingCredits < 2500 || gNetStartingCredits > 7000) {
			gNetStartingCredits = 2500;
		}
		if (gNetAIPlayers > 5) {
			gNetAIPlayers = 1;
		}
		if (gNetCrates != true && gNetCrates != false) {
			gNetCrates = false;
		}
		if (gNetWorms > eNetWormHigh) {
			gNetWorms = eNetWormOff;
		}
		if (gNetPlayerSide > eSideHouseOrdos) {
			gNetPlayerSide = eSideHouseAtreides;
		}
		if (gNetPlayerColour > kPlayerColourCount - 1) {
			gNetPlayerColour = 0;
		}
		if (gScrollSize < 4 || gScrollSize > 40) {
			gScrollSize = 20;
		}
		if (gLimitedModelPct > 100) {
			gLimitedModelPct = 100;
		}
		if (gGameBitsPerPixel != 8 && gGameBitsPerPixel != 16) {
			gGameBitsPerPixel = 16;
		}
		if (gSFXVolume < 0 || gSFXVolume > 100) {
			gSFXVolume = 100;
		}
		if (gCDVolume < 0 || gCDVolume > 100) {
			gCDVolume = 100;
		}
		if (gGameBitsPerPixel == 8) {
			gBitsPerPixelChanged = true;
		} else if (gGameBitsPerPixel == 16) {
			gBitsPerPixelChanged = false;
		}
		if (gForce8Bit) {
			gGameBitsPerPixel = 8;
			gBitsPerPixelChanged = true;
		} else if (gForce16Bit) {
			gGameBitsPerPixel = 16;
			gBitsPerPixelChanged = false;
		}
		FileClose(file);
	}
}

// 0x00478FA0
void CUIManager::WriteConfig(void)
{
	FILE *file = FileOpen("dune2000.cfg", "wb", "");
	if (file) {
		FileWrite(&gUIFirstTime, sizeof(gUIFirstTime), 1, file);
		FileWrite(&gNetUnitCount, sizeof(gNetUnitCount), 1, file);
		FileWrite(&gNetTechLevel, sizeof(gNetTechLevel), 1, file);
		FileWrite(&gNetStartingCredits, sizeof(gNetStartingCredits), 1, file);
		FileWrite(&gNetAIPlayers, sizeof(gNetAIPlayers), 1, file);
		FileWrite(&gNetCrates, sizeof(gNetCrates), 1, file);
		FileWrite(&gNetWorms, sizeof(gNetWorms), 1, file);
		FileWrite(gNetPlayerName, 1, 100, file);
		FileWrite(&gNetPlayerSide, sizeof(gNetPlayerSide), 1, file);
		FileWrite(&gNetPlayerColour, sizeof(gNetPlayerColour), 1, file);
		FileWrite(gNetIPAddress, 1, sizeof(gNetIPAddress), file);
		FileWrite(gNetModemPhone, 1, sizeof(gNetModemPhone), file);
		FileWrite(&gNetSerialComPort, sizeof(gNetSerialComPort), 1, file);
		FileWrite(&gScrollSize, sizeof(gScrollSize), 1, file);
		FileWrite(&gLimitedModelPct, sizeof(gLimitedModelPct), 1, file);
		FileWrite(&gGameBitsPerPixel, sizeof(gGameBitsPerPixel), 1, file);
		FileWrite(&gSFXVolume, sizeof(gSFXVolume), 1, file);
		FileWrite(&gCDVolume, sizeof(gCDVolume), 1, file);
		FileWrite(&gAllowFindUser, sizeof(gAllowFindUser), 1, file);
		FileWrite(&gAllowPageUser, sizeof(gAllowPageUser), 1, file);
		FileWrite(&gLanguageFilter, sizeof(gLanguageFilter), 1, file);
		FileWrite(&gShowAllGames, sizeof(gShowAllGames), 1, file);
		FileWrite(&gMicrophone, sizeof(gMicrophone), 1, file);
		FileClose(file);
	}
}

// 0x00479170
void CUIManager::ReloadImages(void)
{
	for (s4 menuIndex = 0; menuIndex < ARRAY_SIZE(fMenus); menuIndex++) {
		CInterface *menu = fMenus[menuIndex];
		if (menu) {
			s4 i;
			if (menu->GetfBackImage()) {
				ch buffer[200];
				FreeTImage(menu->GetfBackImage());
				menu->fBackImage = NULL;
				sprintf(buffer, "UI_gfx\\%s", menu->fBackImageName);
				menu->fBackImage = CreateImageFromFile(buffer, 0);
			}
			for (i = 0; i < ARRAY_SIZE(menu->fButtons); i++) {
				if (menu->fButtons[i]) {
					if (menu->fButtons[i]->GetfUpImage()) {
						ch buffer[200];
						FreeTImage(menu->fButtons[i]->GetfUpImage());
						menu->fButtons[i]->SetfUpImage(NULL);
						sprintf(buffer, "UI_gfx\\%s", menu->fButtons[i]->GetfUpImageName());
						menu->fButtons[i]->SetfUpImage(CreateImageFromFile(buffer, 0));
					}
					if (menu->fButtons[i]->GetfDownImage()) {
						ch buffer[200];
						FreeTImage(menu->fButtons[i]->GetfDownImage());
						menu->fButtons[i]->SetfDownImage(NULL);
						sprintf(buffer, "UI_gfx\\%s", menu->fButtons[i]->GetfDownImageName());
						menu->fButtons[i]->SetfDownImage(CreateImageFromFile(buffer, 0));
					}
				}
			}
			for (i = 0; i < ARRAY_SIZE(menu->fToggleButtons); i++) {
				if (menu->fToggleButtons[i]) {
					if (menu->fToggleButtons[i]->GetfUpImage()) {
						ch buffer[200];
						FreeTImage(menu->fToggleButtons[i]->GetfUpImage());
						menu->fToggleButtons[i]->SetfUpImage(NULL);
						sprintf(buffer, "UI_gfx\\%s", menu->fToggleButtons[i]->GetfUpImageName());
						menu->fToggleButtons[i]->SetfUpImage(CreateImageFromFile(buffer, 0));
					}
					if (menu->fToggleButtons[i]->GetfDownImage()) {
						ch buffer[200];
						FreeTImage(menu->fToggleButtons[i]->GetfDownImage());
						menu->fToggleButtons[i]->SetfDownImage(NULL);
						sprintf(buffer, "UI_gfx\\%s", menu->fToggleButtons[i]->GetfDownImageName());
						menu->fToggleButtons[i]->SetfDownImage(CreateImageFromFile(buffer, 0));
					}
				}
			}
			for (i = 0; i < ARRAY_SIZE(menu->fGroupBoxes); i++) {
				if (menu->fGroupBoxes[i]) {
					if (menu->fGroupBoxes[i]->GetfBackImage()) {
						ch buffer[200];
						FreeTImage(menu->fGroupBoxes[i]->GetfBackImage());
						menu->fGroupBoxes[i]->SetfBackImage(NULL);
						sprintf(buffer, "UI_gfx\\%s", menu->fGroupBoxes[i]->GetfBackImageName());
						menu->fGroupBoxes[i]->SetfBackImage(CreateImageFromFile(buffer, 0));
					}
				}
			}
			for (i = 0; i < ARRAY_SIZE(menu->fCheckBoxes); i++) {
				if (menu->fCheckBoxes[i]) {
					if (menu->fCheckBoxes[i]->GetfUnCheckedImage()) {
						ch buffer[200];
						FreeTImage(menu->fCheckBoxes[i]->GetfUnCheckedImage());
						menu->fCheckBoxes[i]->SetfUnCheckedImage(NULL);
						sprintf(buffer, "UI_gfx\\%s", menu->fCheckBoxes[i]->GetfUnCheckedImageName());
						menu->fCheckBoxes[i]->SetfUnCheckedImage(CreateImageFromFile(buffer, 0));
					}
					if (menu->fCheckBoxes[i]->GetfCheckedImage()) {
						ch buffer[200];
						FreeTImage(menu->fCheckBoxes[i]->GetfCheckedImage());
						menu->fCheckBoxes[i]->SetfCheckedImage(NULL);
						sprintf(buffer, "UI_gfx\\%s", menu->fCheckBoxes[i]->GetfCheckedImageName());
						menu->fCheckBoxes[i]->SetfCheckedImage(CreateImageFromFile(buffer, 0));
					}
				}
			}
		}
	}
}

// 0x004794C0
CButton *CUIManager::FindButton(const ch *name, CInterface *menu)
{
	CInterface *current = menu ? menu : fMenus[fCurrentMenu];
	if (!current) {
		return NULL;
	}
	for (u2 i = 0; i < ARRAY_SIZE(current->fButtons); i++) {
		if (current->fButtons[i] && strcmp(name, current->fButtons[i]->GetfUniqueName()) == 0) {
			return current->fButtons[i];
		}
	}
	return NULL;
}

// 0x00479550
CGroupBox *CUIManager::FindGroupBox(const ch *name, CInterface *menu)
{
	CInterface *current = menu ? menu : fMenus[fCurrentMenu];
	if (!current) {
		return NULL;
	}
	for (u2 i = 0; i < ARRAY_SIZE(current->fGroupBoxes); i++) {
		if (current->fGroupBoxes[i] && strcmp(name, current->fGroupBoxes[i]->GetfUniqueName()) == 0) {
			return current->fGroupBoxes[i];
		}
	}
	return NULL;
}

// 0x004795F0
CListBox *CUIManager::FindListBox(const ch *name, CInterface *menu)
{
	CInterface *current = menu ? menu : fMenus[fCurrentMenu];
	if (!current) {
		return NULL;
	}
	for (u2 i = 0; i < ARRAY_SIZE(current->fListBoxes); i++) {
		if (current->fListBoxes[i] && strcmp(name, current->fListBoxes[i]->GetfUniqueName()) == 0) {
			return current->fListBoxes[i];
		}
	}
	return NULL;
}

// 0x00479690
CCheckBox *CUIManager::FindCheckBox(const ch *name, CInterface *menu)
{
	CInterface *current = menu ? menu : fMenus[fCurrentMenu];
	if (!current) {
		return NULL;
	}
	for (u2 i = 0; i < ARRAY_SIZE(current->fCheckBoxes); i++) {
		if (current->fCheckBoxes[i] && strcmp(name, current->fCheckBoxes[i]->GetfUniqueName()) == 0) {
			return current->fCheckBoxes[i];
		}
	}
	return NULL;
}

// 0x00479730
CEditBox *CUIManager::FindEditBox(const ch *name, CInterface *menu)
{
	CInterface *current = menu ? menu : fMenus[fCurrentMenu];
	if (!current) {
		return NULL;
	}
	for (u2 i = 0; i < ARRAY_SIZE(current->fEditBoxes); i++) {
		if (current->fEditBoxes[i] && strcmp(name, current->fEditBoxes[i]->GetfUniqueName()) == 0) {
			return current->fEditBoxes[i];
		}
	}
	return NULL;
}

// 0x004797D0
CTextBox *CUIManager::FindTextBox(const ch *name, CInterface *menu)
{
	CInterface *current = menu ? menu : fMenus[fCurrentMenu];
	if (!current) {
		return NULL;
	}
	for (u2 i = 0; i < ARRAY_SIZE(current->fTextBoxes); i++) {
		if (current->fTextBoxes[i] && strcmp(name, current->fTextBoxes[i]->GetfUniqueName()) == 0) {
			return current->fTextBoxes[i];
		}
	}
	return NULL;
}

// 0x00479870
CValueBar *CUIManager::FindValueBar(const ch *name, CInterface *menu)
{
	CInterface *current = menu ? menu : fMenus[fCurrentMenu];
	if (!current) return NULL;
	for (u2 i = 0; i < ARRAY_SIZE(current->fValueBars); i++) {
		if (current->fValueBars[i] && strcmp(name, current->fValueBars[i]->GetfUniqueName()) == 0) {
			return current->fValueBars[i];
		}
	}
	return NULL;
}

// 0x00479910
CAnimation *CUIManager::FindAnimation(const ch *name, CInterface *menu)
{
	CInterface *current = menu ? menu : fMenus[fCurrentMenu];
	if (!current) {
		return NULL;
	}
	for (u2 i = 0; i < ARRAY_SIZE(current->fAnimations); i++) {
		if (current->fAnimations[i] && strcmp(name, current->fAnimations[i]->GetfUniqueName()) == 0) {
			return current->fAnimations[i];
		}
	}
	return NULL;
}

// 0x004799B0
void CUIManager::RemoveObject(CUIObject *object)
{
	CInterface *menu = fMenus[fCurrentMenu];
	if (menu) {
		menu->Remove(object);
	}
}

// 0x004799D0
ch CUIManager::SetNetworkType(void)
{
	ch port[2];
	ch buffer[20];
	switch (gNetNetworkType) {
	case WIGNET_PIX:
		gWigNet->SetNetworkType(WIGNET_PIX, NULL);
		return 8;
	case WIGNET_INET:
		gWigNet->SetNetworkType(WIGNET_INET, gNetIPAddress);
		return 4;
	case WIGNET_SERIAL:
		gWigNet->CloseSession(1);
		itoa(gNetSerialComPort, port, 10);
		if (!gWigNet->TestPort(port)) DebugFatal("SetNetworkType()", "Port %d not available", gNetSerialComPort);
		sprintf(buffer, "%d", gNetSerialComPort);
		gWigNet->SetNetworkType((eNetworkType)gNetNetworkType, buffer);
		return 2;
	case WIGNET_MODEM:
		gWigNet->CloseSession(1);
		gWigNet->SetNetworkType((eNetworkType)gNetNetworkType, gNetModemPhone);
		return 2;
	case WIGNET_NONE:
		DebugFatal("CUIManager::SetNetworkType", "WIGNET_NONE not allowed here");
		gWigNet->SetNetworkType((eNetworkType)gNetNetworkType, NULL);
		return 0;
	}
	DebugFatal("CUIManager::SetNetworkType", "Type is unknown");
	return 0;
}

// 0x00479B30
void CUIManager::EnterLobby(void)
{
	bf found;
	ch tries;
#if DUNE_PATCH > 102
	bf retry;
	GUID instance;
#endif
	TUINetControlMessage message;
	if (!gWigNet) return;
	gIsNetworkGame = true;
	gINetAcceptedUserCount = 0;
	memset(&gINetAcceptedStatus, 0, sizeof(gINetAcceptedStatus));
#if DUNE_PATCH > 102
	for (;;) {
		retry = false;
#endif
		gWigNet->SetMode(false, 100, false, true);
		SetNetworkType();
		srand(clock());
		tries = 1;
		found = false;
		gWigNet->DestroySessionList();
		while (!found && tries) {
			TWignetSession *session = gWigNet->GetSessionList(NULL);
			while (session) {
				if (!strcmp(session->fName, "-Dune Lobby-")) {
					found = true;
					session = NULL;
				} else session = session->fNext;
			}
			tries--;
		}
		if (found && gWigNet->SetSessionName(GetMemberName(false, 0), "-Dune Lobby-", NULL)) {
			message.command = eUINetControlJoining;
			s4 group = GetPlayerGroupID(gWigNet->GetMemberName());
			gWigNet->DestroyMemberList();
			for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
				if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
			}
#if DUNE_PATCH > 102
			break;
#else
			RefreshObjects(1);
			return;
#endif
		}
		gWigNet->CloseSession(1);
		gWigNet->SetMode(true, 100, false, true);
		SetNetworkType();
		gWigNet->SetSessionName(GetMemberName(false, 0), "-Dune Lobby-", NULL);
#if DUNE_PATCH > 102
		if (CreateDirectPlay("-Dune Lobby-", &gWigNet->SessionDesc.guidInstance, &instance)) retry = true;
		if (!retry) break;
		gWigNet->CloseSession(1);
		Sleep(2000);
	}
#endif
	RefreshObjects(1);
}

// 0x00479D40
void CUIManager::BreakFromLobby(void)
{
	if (gWigNet) {
		TUINetControlMessage message;
		message.command = eUINetControlLeave;
		message.flag = false;
		SendUINetControlMessage(&message, 0);
		gWigNet->CloseSession(1);
		gWigNet->SetMode(false, 0, false, false);
		SetNetworkType();
		gIsNetworkGame = false;
	}
}

// 0x00479DB0
void CUIManager::BreakFromSession(void)
{
	if (gWigNet) {
		TUINetControlMessage message;
		message.command = eUINetControlLeave;
		message.flag = IsPlayerHost(gWigNet->GetMemberName());
		if (gNetNetworkType == WIGNET_PIX) {
			s4 groupID = GetPlayerGroupID(gWigNet->GetMemberName());
			gWigNet->DestroyMemberList();
			for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
				if (GetPlayerGroupID(member->fName) == groupID) SendUINetControlMessage(&message, member->fID);
			}
		} else SendUINetControlMessage(&message, 0);
		gIsNetworkGame = false;
		ReEnterLobby();
	}
}

// 0x00479E80
void CUIManager::StartGame(void)
{
	TWignetMember *member;
	s4 group;
	u1 count;
	u1 index;
	ch names[4][50];
	TUINetControlMessage message;
	ch gameName[200];
	if (gGameType == GameTypeSkirmish) {
		gGameState = GameStateMainLoop;
		LoadMission(gNetMap);
	}
	if (!gWigNet) return;
	bf enough = GetNetPlayerCount(GetPlayerGroupID(gWigNet->GetMemberName())) >= 2;
	if (!enough) return;
	if (!gNetMap[0]) return;
	if (gGameType == GameTypeModem || gGameType == GameTypeSerial) {
		group = GetPlayerGroupID(gWigNet->GetMemberName());
		gWigNet->DestroyMemberList();
		member = gWigNet->GetMemberList(NULL);
		gTotalPlayers = 0;
		count = 0;
		while (member) {
			if (GetPlayerGroupID(member->fName) == group) {
				strcpy(names[count], GetPlayerNameSuffix(member->fName));
				count++;
			}
			member = member->fNext;
		}
		for (index = 0; index < count; index++) {
			if (!strlen(names[index])) {
				sprintf(names[0], GetTextString(GetTextID("NoNameEntered"), true));
				DisplayNetMessage(names[0]);
				return;
			}
		}
		if (index == kDirectLinkPlayers && !strcmp(names[0], names[1])) {
			sprintf(names[0], GetTextString(GetTextID("ChangeName"), true));
			DisplayNetMessage(names[0]);
			return;
		}
	}
	gGameRequest = true;
	ParseEndCommands(NULL);
	message.command = eUINetControlStartGame;
	message.byteValue = gTotalPlayers;
	sprintf(message.text, "%s's Game", gNetPlayerName);
	sprintf(message.mapName, "%s", gNetMap);
	switch (gNetNetworkType) {
	case WIGNET_PIX:
		group = GetPlayerGroupID(gWigNet->GetMemberName());
		gWigNet->DestroyMemberList();
		member = gWigNet->GetMemberList(NULL);
		gTotalPlayers = 0;
		while (member) {
			if (GetPlayerGroupID(member->fName) == group) gTotalPlayers++;
			member = member->fNext;
		}

		message.byteValue = gTotalPlayers;
		for (member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
			if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
		}
		gWigNet->CloseSession(1);
		sprintf(names[0], "%s's Game", gNetPlayerName);
		gWigNet->SetMode(true, 8, false, true);
		SetNetworkType();
		gWigNet->SetSessionName(gNetPlayerName, names[0], NULL);
		break;
	case WIGNET_MODEM: case WIGNET_SERIAL:
		gTotalPlayers = 2;
		SendUINetControlMessage(&message, 0);
		break;
	case WIGNET_INET:
		LeaveINetChannel(false);
		sprintf(gameName, "%s's Game", gLoginName);
		gWigNet->SetMode(true, 4, false, true);
		SetNetworkType();
		gWigNet->SetSessionName(gLoginName, gameName, NULL);
		break;
	}
	gIsNetworkGame = true;
	gGameState = GameStateMainLoop;
	LoadMission(gNetMap);
}

// 0x0047A2B0
u1 CUIManager::GetNetPlayerCount(s4 groupID)
{
	if (!gWigNet) return 0;
	u1 count = 0;
	gWigNet->DestroyMemberList();
	for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
		switch (gNetNetworkType) {
			case WIGNET_MODEM:
			case WIGNET_SERIAL:
				count++;
				break;
			case WIGNET_PIX:
				if (GetPlayerGroupID(member->fName) == groupID) count++;
				break;
		}
	}
	return count;
}

// 0x0047A320
bf CUIManager::NetCanUseName(s4 groupID)
{
	if (!gWigNet) return false;
	gWigNet->DestroyMemberList();
	for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
		switch (gNetNetworkType) {
		case WIGNET_MODEM:
		case WIGNET_SERIAL:
		case WIGNET_PIX:
			if (GetPlayerGroupID(member->fName) == groupID && !strcmp(GetPlayerNameSuffix(member->fName), gNetPlayerName)) return false;
		}
	}
	return true;
}

// 0x0047A3E0
ch *CUIManager::GetNetHostMemberName(s4 groupID)
{
	if (!gWigNet) return NULL;
	gWigNet->DestroyMemberList();
	for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
		if (GetPlayerGroupID(member->fName) == groupID && IsPlayerHost(member->fName)) return member->fName;
	}
	return NULL;
}

// 0x0047A450
void CUIManager::GetMapList(CListBox *list)
{
	if (list->GetfType() != CInterface::eUIWidgetListBox) return;
	list->Clear();
	u4 selected = 0xFFFFFFFF;
	bf first = true;
	ch firstMap[20];
	ch buffer[200];
	_finddata_t data;
	for (u4 index = 0; index < gTextTableCount; index++) {
		if (strncmp(gTextTable[index]->id, "map_", 4)) continue;
		sprintf(buffer, "%s%s.map", gMAPS_RES_PATH, gTextTable[index]->id + 4);
		s4 handle = _findfirst(buffer, &data);
#if DUNE_PATCH <= 102
		if (handle == -1) {
			ch message[100];
			sprintf(message, "Map %s not found\n", gTextTable[index]->id + 4);
			OutputDebugString(message);
			continue;
		}
#else
		if (handle == -1) continue;
#endif
		if (first) {
			first = false;
			strcpy(firstMap, gTextTable[index]->id + 4);
		}
		list->AddEntry(GetTextString(index, true), GetColourID("White"), 0);
		if (!strcmpi(gNetMap, gTextTable[index]->id + 4)) selected = list->GetfEntryCount();
		_findclose(handle);
	}
	if (selected != 0xFFFFFFFF) {
		u2 count, visible;
		s2 top;
		list->HandleEntrySelection(selected, false);
		top = (s2)selected - 1;
		if (top < 0) top = 0;
		else {
			u2 entries = list->fEntryCount;
			u2 page = list->fVisibleEntries;
			if (top > entries - page) top = entries - page;
		}
		if (top < 0) top = 0;
		if (list->fFirstVisible != top) {
			count = list->fEntryCount;
			visible = list->fVisibleEntries;
			list->fFirstVisible = top;
			list->fRedrawPending = 1;
			if (count > visible) list->fLastVisible = list->fFirstVisible + visible - 1;
			else list->fLastVisible = count - 1;
			if (count > 0) {
				u4 bottom = list->fScrollBottom;
				u4 travel = bottom - list->fScrollTop;
				u4 height = (s4)(travel * visible) / count;
				if (height > travel) height = travel;
				else if (height < 5) height = 5;
				u4 offset = (list->fLastVisible - visible + 1) * travel / count;
				if (offset + height > bottom) offset = bottom - height; /// #BUG The map list thumb can go below the track. The offset is relative.
				list->fRedrawPending = 1;
				list->fThumbRect.top = offset + list->fScrollTop;
				list->fThumbRect.bottom = height + (offset + list->fScrollTop);
			}
		}
	} else {
		/// #BUG With no maps, SetNetworkMap receives an uninitialised name.
		SetNetworkMap(firstMap);
		list->HandleEntrySelection(1, false);
	}
}

// 0x0047A6F0
void CUIManager::GetLobbyList(CListBox *list, ch *name, CInterface *menu)
{
	ch buffer[200];
	switch (gNetNetworkType) {
	case WIGNET_PIX: {
		if (!gWigNet) return;
		list->Clear();
		gWigNet->DestroyMemberList();
		TWignetMember *member = gWigNet->GetMemberList(NULL);
		TWignetMember *members = member;
		s4 group = 0;
		bf ownGroup = true;
		if (strcmpi(name, "NONE")) {
			ownGroup = false;
			CListBox *games = FindListBox(name, menu);
			games->Clear();
			games->AddEntry(GetTextString(GetTextID("Dune2000Lobby"), true), games->GetfColour(), 0);
			while (member) {
				if (IsPlayerHost(member->fName)) {
					strcpy(buffer, GetPlayerNameSuffix(member->fName));
					strcat(buffer, "'s Game");
					games->AddEntry(buffer, GetColourID(GetPlayerColour(member->fName)), GetPlayerGroupID(member->fName));
				}
				member = member->fNext;
			}
			games->ClampSelection();
			if (games->GetfSelectedEntry() > 0) group = games->GetEntryData(games->GetfSelectedEntry() - 1);
			member = members;
		} else {
			group = GetPlayerGroupID(gWigNet->GetMemberName());
		}
		while (member) {
			if (GetPlayerGroupID(member->fName) == group) {
				if (ownGroup) {
					strcpy(buffer, GetPlayerNameSuffix(member->fName));
					list->AddEntry(buffer, GetColourID(GetPlayerColour(member->fName)), GetPlayerHandicap(member->fName));
				} else if (group || !IsPlayerHost(member->fName)) {
					strcpy(buffer, GetPlayerNameSuffix(member->fName));
					list->AddEntry(buffer, GetColourID(GetPlayerColour(member->fName)), GetPlayerGroupID(member->fName));
				}
			}
			member = member->fNext;
		}
		list->ClampSelection();
		break;
	}
	case WIGNET_MODEM: case WIGNET_SERIAL: {
		if (!gWigNet) return;
		list->Clear();
		gWigNet->DestroyMemberList();
		for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
			strcpy(buffer, GetPlayerNameSuffix(member->fName));
			list->AddEntry(buffer, GetColourID(GetPlayerColour(member->fName)), GetPlayerHandicap(member->fName));
		}
		list->ClampSelection();
		break;
	}
	case WIGNET_INET:
		RefreshINetUserList(&gLastINetChannel);
		break;
	}
}

// 0x0047AC10
void CUIManager::StartSession(void)
{
	ch buffer[200];
	if (!gWigNet) return;
	if (!strlen(gNetPlayerName)) {
		sprintf(buffer, GetTextString(GetTextID("NoNameEntered"), true));
		DisplayNetMessage(buffer);
		return;
	}
	switch (gNetNetworkType) {
	case WIGNET_PIX:
		GetUniqueGroupID();
		gWigNet->ChangeMemberName(GetMemberName(true, GetUniqueGroupID()), true);
		gDoLeaveCheck = false;
		gLeaveCheckStartTick = 0;
		QueueMenu(eUICommandJumpToMenu, "HOSTHEADTOHEAD", NULL);
		break;
	case WIGNET_MODEM: case WIGNET_SERIAL:
		sprintf(gNetSessionName, "%s's Game", gNetPlayerName);
		gWigNet->SetMode(true, 2, false, true);
		SetNetworkType();
		gWigNet->SetSessionName(GetMemberName(true, 1), gNetSessionName, NULL);
		gDoLeaveCheck = false;
		gLeaveCheckStartTick = 0;
		if (gNetNetworkType == WIGNET_SERIAL) QueueMenu(eUICommandBackMenuAndJumpTo, "HOST_MP2", NULL);
		else QueueMenu(eUICommandJumpToMenu, "HOST_MP2", NULL);
		break;
	}
	gIsNetworkGame = true;
	gTotalPlayers = 1;
}

// 0x0047AD60
void CUIManager::JoinSession(CUIObject *object, const ch *name)
{
	ch buffer[200];
	TUINetControlMessage message;
	TWignetSession *session;
	DWORD pollTick;
	DWORD startTick;
	bf timedOut;
	if (!gWigNet) return;
	gDoLeaveCheck = false;
	gLeaveCheckStartTick = 0;
	if (!strlen(gNetPlayerName)) {
		sprintf(buffer, GetTextString(GetTextID("NoNameEntered"), true));
		DisplayNetMessage(buffer);
		return;
	}
	switch (gNetNetworkType) {
	case WIGNET_PIX: {
		CListBox *list = FindListBox(name, NULL);
		if (!list || list->GetfSelectedEntry() <= 1) {
			sprintf(buffer, GetTextString(GetTextID("NoGameSelected"), true));
			DisplayNetMessage(buffer);
			return;
		}
		u1 count = GetNetPlayerCount(list->GetEntryData(list->GetfSelectedEntry() - 1));
		bf canUse = NetCanUseName(list->GetEntryData(list->GetfSelectedEntry() - 1));
		if (count >= kMaxGamePlayers) {
			sprintf(buffer, GetTextString(GetTextID("GameIsFull"), true));
			DisplayNetMessage(buffer);
		} else if (!canUse) {
			sprintf(buffer, GetTextString(GetTextID("NameIsUsed"), true));
			DisplayNetMessage(buffer);
		}
		if (count >= kMaxGamePlayers) return;
		if (!canUse) return;
		s4 group = list->GetEntryData(list->GetfSelectedEntry() - 1);
		gNetPlayerColour = GetColourSelected(group, gNetPlayerColour);
		UpdateNetPlayerColourCheckboxes();
		gNetAIPlayers = 0;
		gWigNet->ChangeMemberName(GetMemberName(false, group), true);
		strcpy(buffer, GetNetHostMemberName(group));
		message.command = eUINetControlJoining;
		s4 ownGroup = GetPlayerGroupID(gWigNet->GetMemberName());
		gWigNet->DestroyMemberList();
		for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
			if (GetPlayerGroupID(member->fName) == ownGroup) SendUINetControlMessage(&message, member->fID);
		}
		ParseEndCommands(NULL);
		gIsNetworkGame = true;
		gUIMgr->QueueMenu(eUICommandJumpToMenu, "CLIENTMULTIPLAYER", NULL);
		return;
	}
	case WIGNET_MODEM: case WIGNET_SERIAL: {
		if (gNetNetworkType == WIGNET_MODEM && !strlen(gNetModemPhone)) {
			gUIMgr->QueueMenu(eUICommandJumpToMenu, "NO_NUMBER", NULL);
			CallBack(true);
			return;
		}
		gTotalPlayers = 2;
		gCancelConnect = false;
		gWigNet->SetMode(false, 2, true, false);
		SetNetworkType();
		gWigNet->DestroySessionList();
		session = gWigNet->GetSessionList(NULL);
		if (gNetNetworkType == WIGNET_MODEM) gUIMgr->QueueMenu(eUICommandJumpToMenu, "MODEM_DIALING", NULL);
		else gUIMgr->QueueMenu(eUICommandJumpToMenu, "SERIAL_CONNECTING", NULL);
		pollTick = GetTickCount();
		startTick = GetTickCount();
		timedOut = false;
		while (!gCancelConnect) {
			if (session) {
				gCancelConnect = true;
			} else {
				if (!timedOut && abs(startTick - GetTickCount()) > 60000) {
					timedOut = true;
					if (gNetNetworkType == WIGNET_MODEM) gUIMgr->QueueMenu(eUICommandBackMenuAndJumpTo, "MODEM_PROBLEM", NULL);
					else gUIMgr->QueueMenu(eUICommandBackMenuAndJumpTo, "SERIAL_PROBLEM", NULL);
				} else if (!timedOut && abs(pollTick - GetTickCount()) > 10000) {
					pollTick = GetTickCount();
					session = gWigNet->GetSessionList(NULL);
				}
				CTextBox *text = NULL;
				if (gUIMgr->FindMenu("MODEM_DIALING")) text = gUIMgr->FindTextBox("timeleft", gUIMgr->FindMenu("MODEM_DIALING"));
				else if (gUIMgr->FindMenu("SERIAL_CONNECTING")) text = gUIMgr->FindTextBox("timeleft", gUIMgr->FindMenu("SERIAL_CONNECTING"));
				if (text) {
					s4 seconds = 60 - abs(startTick - GetTickCount()) / 1000;
					if (seconds < 0) seconds = 0;
					else if (seconds > 60) seconds = 60;
					sprintf(buffer, "%d %s", seconds, GetTextString(GetTextID("SecondsRemaining"), true));
					text->SetfText(buffer);
				}
				CallBack(true);
			}
		}
		if (!session) return;
		u1 count = 0;
		s4 group = 1;
		s4 colour = 0;
		gWigNet->DestroyMemberList();
		for (TWignetMember *member = gWigNet->GetMemberList(session->fID); member; member = member->fNext) {
			group = GetPlayerGroupID(member->fName);
			colour = (u1)GetPlayerColourNumber(member->fName);
			count++;
		}
		if (count >= 2) {
			sprintf(buffer, GetTextString(GetTextID("GameIsFull"), true));
			DisplayNetMessage(buffer);
		}
		if (count >= 2) return;
		if (colour == gNetPlayerColour) {
			while (colour == gNetPlayerColour || gNetPlayerColour == kReservedPlayerColour1 || gNetPlayerColour == kReservedPlayerColour2) {
#line SOURCE_LINE(6025, 6514, 6516) SOURCE_FILE(UIManager.cpp)
				gNetPlayerColour = Random(__FILE__, __LINE__) % ARRAY_SIZE(gUINetColours);
#line 4163 SOURCE_FILE(UIManager.cpp)
			}
		}
		UpdateNetPlayerColourCheckboxes();
		ParseEndCommands(NULL);
		strcpy(gNetSessionName, session->fName);
		gIsNetworkGame = true;
		gNetPlayerColour = GetColourSelected(group, gNetPlayerColour);
		UpdateNetPlayerColourCheckboxes();
		gWigNet->SetSessionName(GetMemberName(false, group), gNetSessionName, NULL);
		JoinSessionDbl(NULL, "Joining", NULL);
		if (gNetNetworkType == WIGNET_SERIAL) gUIMgr->QueueMenu(eUICommandBackToAndJumpTo, "CONNECTION_TYPE", "JOIN_MP2");
		else gUIMgr->QueueMenu(eUICommandBackToAndJumpTo, "MODEM_JOIN", "JOIN_MP2");
		return;
	}
	}
}

// 0x0047B470
void CUIManager::ReEnterLobby(void)
{
	if (gWigNet) {
		gINetAcceptedUserCount = 0;
		memset(&gINetAcceptedStatus, 0, sizeof(gINetAcceptedStatus));
		switch (gNetNetworkType) {
		case WIGNET_MODEM: case WIGNET_SERIAL:
			Sleep(2000);
			gWigNet->CloseSession(1);
			gDoLeaveCheck = false;
			gLeaveCheckStartTick = 0;
			break;
		case WIGNET_PIX:
			gWigNet->ChangeMemberName(GetMemberName(false, 0), true);
			gDoLeaveCheck = false;
			gLeaveCheckStartTick = 0;
			break;
		}

	}
}

// 0x0047B4F0
void CUIManager::RefreshLobbyList(CUIObject *object, const ch *name)
{
	if (!gWigNet) return;
	CListBox *list = static_cast<CListBox *>(object);
	ch buffer[200];
	switch (gNetNetworkType) {
	case WIGNET_PIX: {
		u4 oldFirst = list->GetfFirstVisible();
		list->Clear();
		gWigNet->DestroyMemberList();
		TWignetMember *member = gWigNet->GetMemberList(NULL);
		TWignetMember *members = member;
		s4 group = 0;
		bf ownGroup = true;
		if (strcmpi(name, "NONE")) {
			ownGroup = false;
			CListBox *games = FindListBox(name, NULL);
			games->Clear();
			games->AddEntry(GetTextString(GetTextID("Dune2000Lobby"), true), games->GetfColour(), 0);
			while (member) {
				if (IsPlayerHost(member->fName)) {
					strcpy(buffer, GetPlayerNameSuffix(member->fName));
					strcat(buffer, "'s Game");
					games->AddEntry(buffer, GetColourID(GetPlayerColour(member->fName)), GetPlayerGroupID(member->fName));
				}
				member = member->fNext;
			}
			games->ClampSelection();
			if (games->GetfSelectedEntry() > 0) group = games->GetEntryData(games->GetfSelectedEntry() - 1);
			member = members;
		} else group = GetPlayerGroupID(gWigNet->GetMemberName());
		while (member) {
			if (GetPlayerGroupID(member->fName) == group) {
				if (ownGroup) {
					strcpy(buffer, GetPlayerNameSuffix(member->fName));
					list->AddEntry(buffer, GetColourID(GetPlayerColour(member->fName)), GetPlayerHandicap(member->fName));
				} else if (group || !IsPlayerHost(member->fName)) {
					strcpy(buffer, GetPlayerNameSuffix(member->fName));
					list->AddEntry(buffer, GetColourID(GetPlayerColour(member->fName)), GetPlayerGroupID(member->fName));
				}
			}
			member = member->fNext;
		}
		list->ClampSelection();
		list->SetFirstVisible(oldFirst);
		break;
	}
	case WIGNET_MODEM: case WIGNET_SERIAL: {
		gWigNet->DestroyMemberList();
		TWignetMember *member = gWigNet->GetMemberList(NULL);
		CListBox *updated = NULL;
		if (member) {
			updated = list;
			list->Clear();
		}
		while (member) {
			strcpy(buffer, GetPlayerNameSuffix(member->fName));
			updated->AddEntry(buffer, GetColourID(GetPlayerColour(member->fName)), GetPlayerHandicap(member->fName));
			member = member->fNext;
		}
		if (updated) {
			updated->ClampSelection();
		}
		break;
	}
	}
}

// 0x0047BAE0
void CUIManager::SendInGameMsgTo(s4 destination)
{
	TModelOrderData order;
	ch localized[300];
	order.type = eModelQueueOrderChat;
	if (gGameType == GameTypeInternet) strcpy(order.chatText, gLoginName);
	else strcpy(order.chatText, gNetPlayerName);
	if (gNetMessageString[0] == '\xAC') {
		strcpy(localized, order.chatText);
		strcat(localized, " ");
		strcat(localized, GetTextString(GetTextID(gNetMessageString + 1), true));
		strcat(order.chatText, " ");
		strcat(order.chatText, gNetMessageString);
		order.indexCount = strlen(order.chatText) / 2 + 1;
	} else {
		strcat(order.chatText, " : ");
		strcat(order.chatText, gNetMessageString);
		order.indexCount = strlen(order.chatText) / 2 + 1;
		QueueMessage(order.chatText, gNetPlayerColour);
	}
	if (destination) SendOrderPacketTo(&order, destination);
	else BroadcastOrderPacket(&order);
}

// 0x0047BD00
void CUIManager::SendMsgToAll(CUIObject *object, const ch *name)
{
	if (object->GetfType() == CInterface::eUIWidgetEditBox) {
		CEditBox *edit = static_cast<CEditBox *>(object);
		if (strlen(edit->GetfText())) {
			JoinSessionDbl(object, "SendMessage", name);
			edit->SetText("");
		}
	}
}

// 0x0047BDA0
void CUIManager::JoinSessionDbl(CUIObject *object, const ch *command, const ch *name)
{
	TUINetControlMessage message;
	s4 group;
	TWignetMember *member;
	CListBox *list;
	if (!strcmp(command, "ClientWantsToJoin")) {
		list = FindListBox("gameList", NULL);
		if (list && list->GetfSelectedEntry() > 1) {
			if (gUIMgr->GetNetPlayerCount(list->GetEntryData(list->GetfSelectedEntry() - 1)) < kMaxGamePlayers) {
				group = list->GetEntryData(list->GetfSelectedEntry() - 1);
				message.command = eUINetControlClientWantsToJoin;
				message.wordValue = kUINetControlVersion;
				if (group != GetPlayerGroupID(gWigNet->GetMemberName())) {
					gWigNet->DestroyMemberList();
					for (member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
						if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
					}
				}
			} else {
				ch buffer[200];
				sprintf(buffer, GetTextString(GetTextID("GameIsFull"), true));
				DisplayNetMessage(buffer);
			}
		}
		return;
	} else if (!strcmp(command, "ClientWantsToQuit")) {
		if (gINetScreenUpdateEnabled) {
			SendGameOptions("WANT_TO_QUIT", NULL);
			return;
		}
		if (!gDoLeaveCheck) {
			message.command = eUINetControlClientWantsToQuit;
			group = GetPlayerGroupID(gWigNet->GetMemberName());
			gWigNet->DestroyMemberList();
			for (member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
				if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
			}
			gDoLeaveCheck = true;
			gLeaveCheckStartTick = GetTickCount();
		}
		return;
	} else if (!strcmp(command, "Searching")) {
		message.command = eUINetControlSearching;
	} else if (!strcmp(command, "Hosting")) {
		message.command = eUINetControlHosting;
	} else if (!strcmp(command, "Joining")) {
		message.command = eUINetControlJoining;
		group = GetPlayerGroupID(gWigNet->GetMemberName());
		gWigNet->DestroyMemberList();
		for (member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
			if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
		}
		return;
	} else if (!strcmp(command, "Break")) {
		message.command = eUINetControlLeave;
		message.flag = gWigNet->fHostSession;
		SendUINetControlMessage(&message, 0);
		return;
	} else if (!strcmp(command, "Reject")) {
		if (!strcmp(gNetPlayerName, gNetRejectPlayerName)) return;
		message.command = eUINetControlReject;
		strcpy(message.text, gNetRejectPlayerName);
		group = GetPlayerGroupID(gWigNet->GetMemberName());
		gWigNet->DestroyMemberList();
		for (member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
			if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
		}
		DisableMultiplayerStart();
		return;
	} else if (!strcmp(command, "AcceptSettings")) {
		message.command = eUINetControlAcceptSettings;
		sprintf(message.text, "%d %d %d %d %d %d %s", gNetStartingCredits, gNetAIPlayers,
			gNetWorms, gNetCrates, gNetUnitCount, gNetTechLevel, gNetMap);
		group = GetPlayerGroupID(gWigNet->GetMemberName());
		gWigNet->DestroyMemberList();
		for (member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
			if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
		}
		DisableMultiplayerAccept();
		return;
	} else if (!strcmp(command, "WantColour")) {
		if (gINetScreenUpdateEnabled) SendGameOptions("WANT_COLOUR", NULL);
		return;
	} else if (!strcmp(command, "TechLevel") && object->GetfType() == CInterface::eUIWidgetValueBar) {
		if (gINetScreenUpdateEnabled) {
#if DUNE_PATCH > 102
			ResetINetGameAcceptance();
#endif
			SendGameOptions("HOST_INFO", NULL);
			return;
		}
		message.command = eUINetControlTechLevel;
		message.byteValue = static_cast<CValueBar *>(object)->GetfValue();
		group = GetPlayerGroupID(gWigNet->GetMemberName());
		gWigNet->DestroyMemberList();
		for (member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
			if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
		}
		DisableMultiplayerStart();
		return;
	} else if (!strcmp(command, "UnitCount") && object->GetfType() == CInterface::eUIWidgetValueBar) {
		if (gINetScreenUpdateEnabled) {
			ResetINetGameAcceptance();
			SendGameOptions("HOST_INFO", NULL);
			return;
		}
		message.command = eUINetControlUnitCount;
		message.byteValue = static_cast<CValueBar *>(object)->GetfValue();
		group = GetPlayerGroupID(gWigNet->GetMemberName());
		gWigNet->DestroyMemberList();
		for (member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
			if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
		}
		DisableMultiplayerStart();
		return;
	} else if (!strcmp(command, "StartingCredits") && object->GetfType() == CInterface::eUIWidgetValueBar) {
		if (gINetScreenUpdateEnabled) {
			ResetINetGameAcceptance();
			SendGameOptions("HOST_INFO", NULL);
			return;
		}
		message.command = eUINetControlStartingCredits;
		message.wordValue = static_cast<CValueBar *>(object)->GetfValue();
		group = GetPlayerGroupID(gWigNet->GetMemberName());
		gWigNet->DestroyMemberList();
		for (member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
			if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
		}
		DisableMultiplayerStart();
		return;
	} else if (!strcmp(command, "AIPlayers") && object->GetfType() == CInterface::eUIWidgetValueBar) {
		if (gINetScreenUpdateEnabled) {
			ResetINetGameAcceptance();
			SendGameOptions("HOST_INFO", NULL);
			return;
		}
		message.command = eUINetControlAIPlayers;
		message.byteValue = static_cast<CValueBar *>(object)->GetfValue();
		group = GetPlayerGroupID(gWigNet->GetMemberName());
		gWigNet->DestroyMemberList();
		for (member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
			if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
		}
		DisableMultiplayerStart();
		return;
	} else if (!strcmp(command, "Crates") && object->GetfType() == CInterface::eUIWidgetCheckBox) {
		if (gINetScreenUpdateEnabled) {
			ResetINetGameAcceptance();
			SendGameOptions("HOST_INFO", NULL);
			return;
		}
		message.command = eUINetControlCrates;
		message.flag = static_cast<CCheckBox *>(object)->GetfCheckedState();
		group = GetPlayerGroupID(gWigNet->GetMemberName());
		gWigNet->DestroyMemberList();
		for (member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
			if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
		}
		DisableMultiplayerStart();
		return;
	} else if (!strcmp(command, "Worms") && object->GetfType() == CInterface::eUIWidgetMultiStateBox) {
		if (gINetScreenUpdateEnabled) {
			ResetINetGameAcceptance();
			SendGameOptions("HOST_INFO", NULL);
			return;
		}
		message.command = eUINetControlWorms;
		message.byteValue = static_cast<CMultiStateBox *>(object)->GetfCurrentState();
		group = GetPlayerGroupID(gWigNet->GetMemberName());
		gWigNet->DestroyMemberList();
		for (member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
			if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
		}
		DisableMultiplayerStart();
		return;
	} else if (!strcmp(command, "SendMessage") && object->GetfType() == CInterface::eUIWidgetEditBox) {
		message.command = eUINetControlChatMessage;
		sprintf(message.text, "%d%s : ", gNetPlayerColour, gNetPlayerName);
		strcat(message.text, static_cast<CEditBox *>(object)->GetfText());
		list = FindListBox(name, NULL);
		list->CropEntries();
		if (list) {
			ch colourName[20];
			sprintf(colourName, "NetColour%d", gNetPlayerColour);
			list->SetEntry(message.text + 1, GetColourID(colourName), 0);
		}
		if (gNetNetworkType == WIGNET_PIX) {
			group = GetPlayerGroupID(gWigNet->GetMemberName());
			gWigNet->DestroyMemberList();
			for (member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
				if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
			}
			return;
		}
	} else if (!strcmp(command, "PlayerSide")) {
		if (gINetScreenUpdateEnabled) {
			if (gINetChannelViewLevel == eINetChannelViewHostGame) {
				ResetINetGameAcceptance();
				SendGameOptions("HOUSE", NULL);
				CInterface *menu = gUIMgr->FindMenu("HOSTINETGAME");
				if (!menu) menu = gUIMgr->FindMenu("CLIENTINETGAME");
				list = gUIMgr->FindListBox("playerList", menu);
				if (!list) return;
				for (u2 index = 0; index < list->GetfEntryCount(); index++) {
					ch login[20];
					strcpy(login, gLoginName);
					if (!strnicmp(list->GetEntryString(index), login, strlen(login))) {
						list->ModifyEntryData(index, gNetPlayerSide);
						gINetPlayerState[index].side = gNetPlayerSide;
					}
				}
				return;
			}
			if (gINetChannelViewLevel == eINetChannelViewClientGame) SendGameOptions("WANT_HOUSE", NULL);
			return;
		}
		message.command = eUINetControlPlayerSide;
		message.byteValue = gNetPlayerSide;
		SendUINetControlMessage(&message, 0);
		if (IsCurrentlyShown("HOST_MP2") && IsPlayerHost(gWigNet->GetMemberName())) {
			DisableMultiplayerStart();
			return;
		}
		if (IsCurrentlyShown("JOIN_MP2") && !IsPlayerHost(gWigNet->GetMemberName())) EnableMultiplayerAccept();
		return;
	} else if (!strcmp(command, "PlayerColour")) {
		if (gINetScreenUpdateEnabled) {
			SendGameOptions("COLOUR", NULL);
			list = gUIMgr->FindListBox("playerList", NULL);
			if (!list) return;
			for (u2 index = 0; index < list->GetfEntryCount(); index++) {
				ch login[20];
				strcpy(login, gLoginName);
				if (!strnicmp(list->GetEntryString(index), login, strlen(login))) {
					ch colourText[8];
					sprintf(colourText, " %d", gNetPlayerColour);
					list->ModifyEntryColour(index, GetColourID(GetPlayerColour(colourText)));
					gINetPlayerState[index].colour = gNetPlayerColour;
				}
			}
			return;
		}
		message.command = eUINetControlPlayerColour;
		message.byteValue = gNetPlayerColour;
		SendUINetControlMessage(&message, 0);
		return;
	} else if (!strcmp(command, "PlayerHandicap")) {
		if (gINetScreenUpdateEnabled) {
			ResetINetGameAcceptance();
			SendGameOptions("HANDICAP", NULL);
			list = gUIMgr->FindListBox("playerList", NULL);
			if (!list) return;
			for (u2 index = 0; index < list->GetfEntryCount(); index++) {
				ch login[20];
				strcpy(login, gLoginName);
				if (!strnicmp(list->GetEntryString(index), login, strlen(login))) gINetPlayerState[index].handicap = gNetPlayerHandicap;
			}
			return;
		}
		message.command = eUINetControlPlayerHandicap;
		message.byteValue = gNetPlayerHandicap;
		group = GetPlayerGroupID(gWigNet->GetMemberName());
		gWigNet->DestroyMemberList();
		for (member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
			if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
		}
		return;
	} else if (!strcmp(command, "PlayerName")) {
		message.command = eUINetControlPlayerName;
		strcpy(message.text, gNetPlayerName);
		SendUINetControlMessage(&message, 0);
		return;
	} else if (!strcmp(command, "StartGame")) {
		message.command = eUINetControlStartGame;
		message.byteValue = gTotalPlayers;
		sprintf(message.text, "%s's Game", gNetPlayerName);
		if (gNetNetworkType == WIGNET_PIX) {
			group = GetPlayerGroupID(gWigNet->GetMemberName());
			gWigNet->DestroyMemberList();
			for (member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
				if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
			}
			return;
		}
		SendUINetControlMessage(&message, 0);
		return;
	} else {
		if (!strcmp(command, "GameSpeed") && object->GetfType() == CInterface::eUIWidgetValueBar) {
			TModelOrderData order;
			order.type = eModelQueueOrderPercentage;
			order.side = static_cast<CValueBar *>(object)->GetfValue();
			order.indexCount = 0;
			BroadcastOrderPacket(&order);
		}
		return;
	}
	SendUINetControlMessage(&message, 0);
}

// 0x0047D190
void CUIManager::RefreshChatList(CUIObject *object)
{
	if (object->GetfType() == CInterface::eUIWidgetListBox && strlen(gNetMessageString)) {
		CListBox *list = static_cast<CListBox *>(object);
		list->CropEntries();
		ch digit[2];
		digit[0] = gNetMessageString[0];
		digit[1] = 0;
		ch buffer[20];
		sprintf(buffer, "NetColour%d", atoi(digit));
		list->SetEntry(gNetMessageString + 1, GetColourID(buffer), 0);
		gNetMessageString[0] = 0;
	}
}

// 0x0047D210
void CUIManager::RefreshValueS1(CUIObject *object, const ch *name)
{
	s1 value;
	if (object->GetfType() == CInterface::eUIWidgetValueBar && TryGetValueS1Init(name, &value)) static_cast<CValueBar *>(object)->UpdateValueBar(value);
}

// 0x0047D2E0
void CUIManager::RefreshValueS2(CUIObject *object, const ch *name)
{
	s2 value;
	if (object->GetfType() == CInterface::eUIWidgetValueBar && TryGetValueS2Init(name, &value)) static_cast<CValueBar *>(object)->UpdateValueBar(value);
}

// 0x0047D3B0
void CUIManager::RefreshValueS4(CUIObject *object, const ch *name)
{
	s4 value;
	if (object->GetfType() == CInterface::eUIWidgetValueBar && TryGetValueS4Init(name, &value)) static_cast<CValueBar *>(object)->UpdateValueBar(value);
}

// 0x0047D480
void CUIManager::RefreshValueU1(CUIObject *object, const ch *name)
{
	u1 value;
	if (object->GetfType() == CInterface::eUIWidgetValueBar) {
		if (TryGetValueU1Init(name, &value)) {
			static_cast<CValueBar *>(object)->UpdateValueBar(value);
		}
	} else if (object->GetfType() == CInterface::eUIWidgetMultiStateBox && TryGetValueU1Init(name, &value)) {
		CMultiStateBox *box = static_cast<CMultiStateBox *>(object);
		box->SetfCurrentState(value);
	}
}

// 0x0047D5D0
void CUIManager::RefreshValueU2(CUIObject *object, const ch *name)
{
	u2 value;
	if (object->GetfType() == CInterface::eUIWidgetValueBar && TryGetValueU2Init(name, &value)) static_cast<CValueBar *>(object)->UpdateValueBar(value);
}

// 0x0047D6B0
void CUIManager::RefreshValueU4(CUIObject *object, const ch *name)
{
	u4 value;
	if (object->GetfType() == CInterface::eUIWidgetValueBar && TryGetValueU4Init(name, &value)) static_cast<CValueBar *>(object)->UpdateValueBar(value);
}

// 0x0047D780
void CUIManager::RefreshValueBF(CUIObject *object, const ch *name)
{
	bf value;
	if (object->GetfType() == CInterface::eUIWidgetCheckBox) {
		if (TryGetValueBFInit(name, &value)) {
			CCheckBox *box = static_cast<CCheckBox *>(object);
			box->SetfCheckedState(value);
		}
	} else if (object->GetfType() == CInterface::eUIWidgetToggleButton && TryGetValueBFInit(name, &value)) {
		CToggleButton *button = static_cast<CToggleButton *>(object);
		button->SetfCurrentState(value);
	}
}

// 0x0047D810
void CUIManager::SetValueS1AtEnd(const ch *name, s1 value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gS1Globals); index++) {
		if (strcmp(name, gS1Globals[index].name) == 0) {
			if (gS1Globals[index].handler) {
				((void (*)(s1))gS1Globals[index].handler)(value);
			} else {
				*(s1 *)gS1Globals[index].global = value;
			}
		}
	}
}

// 0x0047D890
void CUIManager::SetValueS2AtEnd(const ch *name, s2 value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gS2Globals); index++) {
		if (strcmp(name, gS2Globals[index].name) == 0) {
			if (gS2Globals[index].handler) {
				((void (*)(s2))gS2Globals[index].handler)(value);
			} else {
				*(s2 *)gS2Globals[index].global = value;
			}
		}
	}
}

// 0x0047D910
void CUIManager::SetValueS4AtEnd(const ch *name, s4 value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gS4Globals); index++) {
		if (strcmp(name, gS4Globals[index].name) == 0) {
			if (gS4Globals[index].handler) {
				((void (*)(s4))gS4Globals[index].handler)(value);
			} else {
				*(s4 *)gS4Globals[index].global = value;
			}
		}
	}
}

// 0x0047D990
void CUIManager::SetValueU1AtEnd(const ch *name, u1 value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gU1Globals); index++) {
		if (strcmp(name, gU1Globals[index].name) == 0) {
			if (gU1Globals[index].handler) {
				((void (*)(u1))gU1Globals[index].handler)(value);
			} else {
				*(u1 *)gU1Globals[index].global = value;
			}
		}
	}
}

// 0x0047DA10
void CUIManager::SetValueU2AtEnd(const ch *name, u2 value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gU2Globals); index++) {
		if (strcmp(name, gU2Globals[index].name) == 0) {
			if (gU2Globals[index].handler) {
				((void (*)(u2))gU2Globals[index].handler)(value);
			} else {
				*(u2 *)gU2Globals[index].global = value;
			}
		}
	}
}

// 0x0047DA90
void CUIManager::SetValueU4AtEnd(const ch *name, s4 value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gU4Globals); index++) {
		if (strcmp(name, gU4Globals[index].name) == 0) {
			if (gU4Globals[index].handler) {
				((void (*)(u4))gU4Globals[index].handler)(value);
			} else {
				*(u4 *)gU4Globals[index].global = value;
			}
		}
	}
}

// 0x0047DB10
void CUIManager::SetValueBFAtEnd(const ch *name, CUIObject *object)
{
	if (object->GetfType() == CInterface::eUIWidgetCheckBox) {
		CCheckBox *box = static_cast<CCheckBox *>(object);
		for (u2 index = 0; index < ARRAY_SIZE(gBFGlobals); index++) {
			if (strcmp(name, gBFGlobals[index].name) == 0) {
				if (gBFGlobals[index].handler) {
					((void (*)(bf))gBFGlobals[index].handler)(box->GetfCheckedState());
				} else {
					*(bf *)gBFGlobals[index].global = box->GetfCheckedState();
				}
			}
		}
	}
}

// 0x0047DBA0
void CUIManager::SetStringAtEnd(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gSGlobals); index++) {
		if (strcmp(name, gSGlobals[index].name) == 0) {
			if (gSGlobals[index].handler) {
				gSGlobals[index].handler(value);
			} else {
				strcpy(gSGlobals[index].global, value);
			}
		}
	}
}

// 0x0047DC30
void CUIManager::SetValueS1To(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gS1Globals); index++) {
		if (strcmp(name, gS1Globals[index].name) == 0) {
			if (gS1Globals[index].handler) {
				((void (*)(s1))gS1Globals[index].handler)(atol(value));
			} else {
				*(s1 *)gS1Globals[index].global = atol(value);
			}
		}
	}
}

// 0x0047DCC0
void CUIManager::SetValueS2To(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gS2Globals); index++) {
		if (strcmp(name, gS2Globals[index].name) == 0) {
			if (gS2Globals[index].handler) {
				((void (*)(s2))gS2Globals[index].handler)(atol(value));
			} else {
				*(s2 *)gS2Globals[index].global = atol(value);
			}
		}
	}
}

// 0x0047DD50
void CUIManager::SetValueS4To(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gS4Globals); index++) {
		if (strcmp(name, gS4Globals[index].name) == 0) {
			if (gS4Globals[index].handler) {
				((void (*)(s4))gS4Globals[index].handler)(atol(value));
			} else {
				*(s4 *)gS4Globals[index].global = atol(value);
			}
		}
	}
}

// 0x0047DDE0
void CUIManager::SetValueU1To(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gU1Globals); index++) {
		if (strcmp(name, gU1Globals[index].name) == 0) {
			if (gU1Globals[index].handler) {
				((void (*)(u1))gU1Globals[index].handler)(atol(value));
			} else {
				*(u1 *)gU1Globals[index].global = atol(value);
			}
		}
	}
}

// 0x0047DE70
void CUIManager::SetValueU2To(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gU2Globals); index++) {
		if (strcmp(name, gU2Globals[index].name) == 0) {
			if (gU2Globals[index].handler) {
				((void (*)(u2))gU2Globals[index].handler)(atol(value));
			} else {
				*(u2 *)gU2Globals[index].global = atol(value);
			}
		}
	}
}

// 0x0047DF00
void CUIManager::SetValueU4To(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gU4Globals); index++) {
		if (strcmp(name, gU4Globals[index].name) == 0) {
			if (gU4Globals[index].handler) {
				((void (*)(u4))gU4Globals[index].handler)(atol(value));
			} else {
				*(u4 *)gU4Globals[index].global = atol(value);
			}
		}
	}
}

// 0x0047DF90
void CUIManager::SetValueBFTo(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gBFGlobals); index++) {
		if (strcmp(name, gBFGlobals[index].name) == 0) {
			if (strcmp(value, "TRUE") == 0) {
				if (gBFGlobals[index].handler) {
					((void (*)(bf))gBFGlobals[index].handler)(true);
				} else {
					*(bf *)gBFGlobals[index].global = true;
				}
			} else if (strcmp(value, "FALSE") == 0) {
				if (gBFGlobals[index].handler) {
					((void (*)(bf))gBFGlobals[index].handler)(false);
				} else {
					*(bf *)gBFGlobals[index].global = false;
				}
			} else if (strcmp(value, "TOGGLE") == 0) {
				if (gBFGlobals[index].handler) {
					((void (*)(bf))gBFGlobals[index].handler)(!*(bf *)gBFGlobals[index].global);
				} else {
					*(bf *)gBFGlobals[index].global = !*(bf *)gBFGlobals[index].global;
				}
			}
		}
	}
}

// 0x0047E0F0
void CUIManager::SetValueECTo(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gU4Globals); index++) {
		if (strcmp(name, gU4Globals[index].name) == 0) {
			for (u2 enumIndex = 0; enumIndex < ARRAY_SIZE(gEC); enumIndex++) {
				if (strcmp(value, gEC[enumIndex].name) == 0) *(s4 *)gU4Globals[index].global = gEC[enumIndex].value;
			}
		}
	}
}

// 0x0047E1A0
void CUIManager::SetStringTo(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gSGlobals); index++) {
		if (strcmp(name, gSGlobals[index].name) == 0) {
			if (gSGlobals[index].handler) {
				gSGlobals[index].handler(value);
			} else {
				strcpy(gSGlobals[index].global, value);
			}
		}
	}
}

// 0x0047E230
void CUIManager::SetFromUIValueS1To(const ch *name, CUIObject *object)
{
	for (u2 index = 0; index < ARRAY_SIZE(gS1Globals); index++) {
		if (strcmp(name, gS1Globals[index].name) == 0) {
			if (object->GetfType() == CInterface::eUIWidgetListBox && static_cast<CListBox *>(object)->GetfSelectedEntry() > 0) {
				if (gS1Globals[index].handler) ((void (*)(s1))gS1Globals[index].handler)(static_cast<CListBox *>(object)->GetfSelectedEntry() - 1);
				else *(s1 *)gS1Globals[index].global = static_cast<CListBox *>(object)->GetfSelectedEntry() - 1;
			} else if (object->GetfType() == CInterface::eUIWidgetValueBar) {
				if (gS1Globals[index].handler) ((void (*)(s1))gS1Globals[index].handler)(static_cast<CValueBar *>(object)->GetfValue());
				else *(s1 *)gS1Globals[index].global = static_cast<CValueBar *>(object)->GetfValue();
			}
		}
	}
}

// 0x0047E2F0
void CUIManager::SetFromUIValueS2To(const ch *name, CUIObject *object)
{
	for (u2 index = 0; index < ARRAY_SIZE(gS2Globals); index++) {
		if (strcmp(name, gS2Globals[index].name) == 0) {
			if (object->GetfType() == CInterface::eUIWidgetListBox && static_cast<CListBox *>(object)->GetfSelectedEntry() > 0) {
				if (gS2Globals[index].handler) ((void (*)(s2))gS2Globals[index].handler)(static_cast<CListBox *>(object)->GetfSelectedEntry() - 1);
				else *(s2 *)gS2Globals[index].global = static_cast<CListBox *>(object)->GetfSelectedEntry() - 1;
			} else if (object->GetfType() == CInterface::eUIWidgetValueBar) {
				if (gS2Globals[index].handler) ((void (*)(s2))gS2Globals[index].handler)(static_cast<CValueBar *>(object)->GetfValue());
				else *(s2 *)gS2Globals[index].global = static_cast<CValueBar *>(object)->GetfValue();
			}
		}
	}
}

// 0x0047E3B0
void CUIManager::SetFromUIValueS4To(const ch *name, CUIObject *object)
{
	for (u2 index = 0; index < ARRAY_SIZE(gS4Globals); index++) {
		if (strcmp(name, gS4Globals[index].name) == 0) {
			if (object->GetfType() == CInterface::eUIWidgetListBox && static_cast<CListBox *>(object)->GetfSelectedEntry() > 0) {
				if (gS4Globals[index].handler) ((void (*)(s4))gS4Globals[index].handler)(static_cast<CListBox *>(object)->GetfSelectedEntry() - 1);
				else *(s4 *)gS4Globals[index].global = static_cast<CListBox *>(object)->GetfSelectedEntry() - 1;
			} else if (object->GetfType() == CInterface::eUIWidgetValueBar) {
				if (gS4Globals[index].handler) ((void (*)(s4))gS4Globals[index].handler)(static_cast<CValueBar *>(object)->GetfValue());
				else *(s4 *)gS4Globals[index].global = static_cast<CValueBar *>(object)->GetfValue();
			}
		}
	}
}

// 0x0047E470
void CUIManager::SetFromUIValueU1To(const ch *name, CUIObject *object)
{
	for (u2 index = 0; index < ARRAY_SIZE(gU1Globals); index++) {
		if (strcmp(name, gU1Globals[index].name) == 0) {
			if (object->GetfType() == CInterface::eUIWidgetListBox && static_cast<CListBox *>(object)->GetfSelectedEntry() > 0) {
				if (gU1Globals[index].handler) ((void (*)(u1))gU1Globals[index].handler)(static_cast<CListBox *>(object)->GetfSelectedEntry() - 1);
				else *(u1 *)gU1Globals[index].global = static_cast<CListBox *>(object)->GetfSelectedEntry() - 1;
			} else if (object->GetfType() == CInterface::eUIWidgetValueBar) {
				if (gU1Globals[index].handler) ((void (*)(u1))gU1Globals[index].handler)(static_cast<CValueBar *>(object)->GetfValue());
				else *(u1 *)gU1Globals[index].global = static_cast<CValueBar *>(object)->GetfValue();
			} else if (object->GetfType() == CInterface::eUIWidgetMultiStateBox) {
				if (gU1Globals[index].handler) ((void (*)(u1))gU1Globals[index].handler)(static_cast<CMultiStateBox *>(object)->GetfCurrentState());
				else *(u1 *)gU1Globals[index].global = static_cast<CMultiStateBox *>(object)->GetfCurrentState();
			}
		}
	}
}

// 0x0047E550
void CUIManager::SetFromUIValueU2To(const ch *name, CUIObject *object)
{
	for (u2 index = 0; index < ARRAY_SIZE(gU2Globals); index++) {
		if (strcmp(name, gU2Globals[index].name) == 0) {
			if (object->GetfType() == CInterface::eUIWidgetListBox && static_cast<CListBox *>(object)->GetfSelectedEntry() > 0) {
				if (gU2Globals[index].handler) ((void (*)(u2))gU2Globals[index].handler)(static_cast<CListBox *>(object)->GetfSelectedEntry() - 1);
				else *(u2 *)gU2Globals[index].global = static_cast<CListBox *>(object)->GetfSelectedEntry() - 1;
			} else if (object->GetfType() == CInterface::eUIWidgetValueBar) {
				if (gU2Globals[index].handler) ((void (*)(u2))gU2Globals[index].handler)(static_cast<CValueBar *>(object)->GetfValue());
				else *(u2 *)gU2Globals[index].global = static_cast<CValueBar *>(object)->GetfValue();
			}
		}
	}
}

// 0x0047E610
void CUIManager::SetFromUIValueU4To(const ch *name, CUIObject *object)
{
	for (u2 index = 0; index < ARRAY_SIZE(gU4Globals); index++) {
		/// #BUG Looking up the name in gU1Globals can change an unrelated 32-bit setting or miss the requested setting.
		if (strcmp(name, gU1Globals[index].name) == 0) {
			if (object->GetfType() == CInterface::eUIWidgetListBox && static_cast<CListBox *>(object)->GetfSelectedEntry() > 0) {
				if (gU4Globals[index].handler) ((void (*)(u4))gU4Globals[index].handler)(static_cast<CListBox *>(object)->GetfSelectedEntry() - 1);
				else *(u4 *)gU4Globals[index].global = static_cast<CListBox *>(object)->GetfSelectedEntry() - 1;
			} else if (object->GetfType() == CInterface::eUIWidgetValueBar) {
				if (gU4Globals[index].handler) ((void (*)(u4))gU4Globals[index].handler)(static_cast<CValueBar *>(object)->GetfValue());
				else *(u4 *)gU4Globals[index].global = static_cast<CValueBar *>(object)->GetfValue();
			}
		}
	}
}

// 0x0047E6E0
void CUIManager::SetFromUIValueBFTo(const ch *name, CUIObject *object)
{
	for (u2 index = 0; index < ARRAY_SIZE(gBFGlobals); index++) {
		if (strcmp(name, gBFGlobals[index].name) == 0) {
			if (object->GetfType() == CInterface::eUIWidgetCheckBox) {
				if (gBFGlobals[index].handler) {
					((void (*)(bf))gBFGlobals[index].handler)(static_cast<CCheckBox *>(object)->GetfCheckedState());
				} else {
					*(bf *)gBFGlobals[index].global = static_cast<CCheckBox *>(object)->GetfCheckedState();
				}
			} else if (object->GetfType() == CInterface::eUIWidgetToggleButton) {
				if (gBFGlobals[index].handler) {
					((void (*)(bf))gBFGlobals[index].handler)(static_cast<CToggleButton *>(object)->GetfCurrentState());
				} else {
					*(bf *)gBFGlobals[index].global = static_cast<CToggleButton *>(object)->GetfCurrentState();
				}
			}
		}
	}
}

// 0x0047E7A0
void CUIManager::SetFromUIValueECTo(const ch *name, CUIObject *object)
{
}

// 0x0047E7B0
void CUIManager::SetFromUIStringTo(const ch *name, CUIObject *object)
{
	for (u2 index = 0; index < ARRAY_SIZE(gSGlobals); index++) {
		if (!strcmp(name, gSGlobals[index].name)) {
			if (object->GetfType() == CInterface::eUIWidgetListBox && static_cast<CListBox *>(object)->GetfSelectedEntry() > 0) {
				CListBox *list = static_cast<CListBox *>(object);
				if (gSGlobals[index].handler) gSGlobals[index].handler(list->GetEntryString(list->GetfSelectedEntry() - 1));
				else strcpy(gSGlobals[index].global, list->GetEntryString(list->GetfSelectedEntry() - 1));
			} else if (object->GetfType() == CInterface::eUIWidgetEditBox) {
				if (gSGlobals[index].handler) gSGlobals[index].handler(static_cast<CEditBox *>(object)->GetfText());
				else strcpy(gSGlobals[index].global, static_cast<CEditBox *>(object)->GetfText());
			}
		}
	}
}

// 0x0047E8A0
void CUIManager::SetValueS1SpecialFrom(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gS1Globals); index++) {
		if (strcmp(name, gS1Globals[index].name) == 0) {
			for (u2 sourceIndex = 0; sourceIndex < ARRAY_SIZE(gS1Globals); sourceIndex++) {
				if (strcmp(value, gS1Globals[sourceIndex].name) == 0) {
					if (gS1Globals[index].handler) {
						((void (*)(s1))gS1Globals[index].handler)(*(s1 *)gS1Globals[sourceIndex].global);
					} else {
						*(s1 *)gS1Globals[index].global = *(s1 *)gS1Globals[sourceIndex].global;
					}
				}
			}
		}
	}
}

// 0x0047E960
void CUIManager::SetValueS1Special(const ch *name, s1 value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gS1Globals); index++) {
		if (strcmp(name, gS1Globals[index].name) == 0) {
			if (gS1Globals[index].handler) {
				((void (*)(s1))gS1Globals[index].handler)(value);
			} else {
				*(s1 *)gS1Globals[index].global = value;
			}
		}
	}
}

// 0x0047E9E0
void CUIManager::SetValueS2SpecialFrom(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gS2Globals); index++) {
		if (strcmp(name, gS2Globals[index].name) == 0) {
			for (u2 sourceIndex = 0; sourceIndex < ARRAY_SIZE(gS2Globals); sourceIndex++) {
				if (strcmp(value, gS2Globals[sourceIndex].name) == 0) {
					if (gS2Globals[index].handler) {
						((void (*)(s2))gS2Globals[index].handler)(*(s2 *)gS2Globals[sourceIndex].global);
					} else {
						*(s2 *)gS2Globals[index].global = *(s2 *)gS2Globals[sourceIndex].global;
					}
				}
			}
		}
	}
}

// 0x0047EAB0
void CUIManager::SetValueS2Special(const ch *name, s2 value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gS2Globals); index++) {
		if (strcmp(name, gS2Globals[index].name) == 0) {
			if (gS2Globals[index].handler) {
				((void (*)(s2))gS2Globals[index].handler)(value);
			} else {
				*(s2 *)gS2Globals[index].global = value;
			}
		}
	}
}

// 0x0047EB30
void CUIManager::SetValueS4SpecialFrom(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gS4Globals); index++) {
		if (strcmp(name, gS4Globals[index].name) == 0) {
			for (u2 sourceIndex = 0; sourceIndex < ARRAY_SIZE(gS4Globals); sourceIndex++) {
				if (strcmp(value, gS4Globals[sourceIndex].name) == 0) {
					if (gS4Globals[index].handler) {
						((void (*)(s4))gS4Globals[index].handler)(*(s4 *)gS4Globals[sourceIndex].global);
					} else {
						*(s4 *)gS4Globals[index].global = *(s4 *)gS4Globals[sourceIndex].global;
					}
				}
			}
		}
	}
}

// 0x0047EBF0
void CUIManager::SetValueS4Special(const ch *name, s4 value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gS4Globals); index++) {
		if (strcmp(name, gS4Globals[index].name) == 0) {
			if (gS4Globals[index].handler) {
				((void (*)(s4))gS4Globals[index].handler)(value);
			} else {
				*(s4 *)gS4Globals[index].global = value;
			}
		}
	}
}

// 0x0047EC70
void CUIManager::SetValueU1SpecialFrom(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gU1Globals); index++) {
		if (strcmp(name, gU1Globals[index].name) == 0) {
			for (u2 sourceIndex = 0; sourceIndex < ARRAY_SIZE(gU1Globals); sourceIndex++) {
				if (strcmp(value, gU1Globals[sourceIndex].name) == 0) {
					if (gU1Globals[index].handler) {
						((void (*)(u1))gU1Globals[index].handler)(*(u1 *)gU1Globals[sourceIndex].global);
					} else {
						*(u1 *)gU1Globals[index].global = *(u1 *)gU1Globals[sourceIndex].global;
					}
				}
			}
		}
	}
}

// 0x0047ED30
void CUIManager::SetValueU1Special(const ch *name, u1 value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gU1Globals); index++) {
		if (strcmp(name, gU1Globals[index].name) == 0) {
			if (gU1Globals[index].handler) {
				((void (*)(u1))gU1Globals[index].handler)(value);
			} else {
				*(u1 *)gU1Globals[index].global = value;
			}
		}
	}
}

// 0x0047EDB0
void CUIManager::SetValueU2SpecialFrom(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gU2Globals); index++) {
		if (strcmp(name, gU2Globals[index].name) == 0) {
			for (u2 sourceIndex = 0; sourceIndex < ARRAY_SIZE(gU2Globals); sourceIndex++) {
				if (strcmp(value, gU2Globals[sourceIndex].name) == 0) {
					if (gU2Globals[index].handler) {
						((void (*)(u2))gU2Globals[index].handler)(*(u2 *)gU2Globals[sourceIndex].global);
					} else {
						*(u2 *)gU2Globals[index].global = *(u2 *)gU2Globals[sourceIndex].global;
					}
				}
			}
		}
	}
}

// 0x0047EE80
void CUIManager::SetValueU2Special(const ch *name, u2 value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gU2Globals); index++) {
		if (strcmp(name, gU2Globals[index].name) == 0) {
			if (gU2Globals[index].handler) {
				((void (*)(u2))gU2Globals[index].handler)(value);
			} else {
				*(u2 *)gU2Globals[index].global = value;
			}
		}
	}
}

// 0x0047EF00
void CUIManager::SetValueU4SpecialFrom(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gU4Globals); index++) {
		if (!strcmp(name, gU4Globals[index].name)) {
			/// #BUG Using the eleven-entry byte table as the limit reads past the four 32-bit settings.
			for (u2 sourceIndex = 0; sourceIndex < ARRAY_SIZE(gU1Globals); sourceIndex++) {
				if (!strcmp(value, gU4Globals[sourceIndex].name)) {
					if (gU4Globals[index].handler) ((void (*)(u4))gU4Globals[index].handler)(*(u4 *)gU4Globals[sourceIndex].global);
					else *(u4 *)gU4Globals[index].global = *(u4 *)gU4Globals[sourceIndex].global;
				}
			}
		}
	}
}

// 0x0047EFC0
void CUIManager::SetValueU4Special(const ch *name, u4 value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gU4Globals); index++) {
		if (strcmp(name, gU4Globals[index].name) == 0) {
			if (gU4Globals[index].handler) {
				((void (*)(u4))gU4Globals[index].handler)(value);
			} else {
				*(u4 *)gU4Globals[index].global = value;
			}
		}
	}
}

// 0x0047F040
void CUIManager::SetValueBFSpecialFrom(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gBFGlobals); index++) {
		if (strcmp(name, gBFGlobals[index].name) == 0) {
			for (u2 sourceIndex = 0; sourceIndex < ARRAY_SIZE(gBFGlobals); sourceIndex++) {
				if (strcmp(value, gBFGlobals[sourceIndex].name) == 0) {
					if (gBFGlobals[index].handler) ((void (*)(bf))gBFGlobals[index].handler)(*(bf *)gBFGlobals[sourceIndex].global);
					else *(bf *)gBFGlobals[index].global = *(bf *)gBFGlobals[sourceIndex].global;
				}
			}
		}
	}
}

// 0x0047F100
void CUIManager::SetValueBFSpecial(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gBFGlobals); index++) {
		if (strcmp(name, gBFGlobals[index].name) == 0) {
			if (strcmp(value, "TRUE") == 0) {
				if (gBFGlobals[index].handler) {
					((void (*)(bf))gBFGlobals[index].handler)(true);
				} else {
					*(bf *)gBFGlobals[index].global = true;
				}
			} else if (strcmp(value, "FALSE") == 0) {
				if (gBFGlobals[index].handler) {
					((void (*)(bf))gBFGlobals[index].handler)(false);
				} else {
					*(bf *)gBFGlobals[index].global = false;
				}
			} else if (strcmp(value, "TOGGLE") == 0) {
				if (gBFGlobals[index].handler) {
					((void (*)(bf))gBFGlobals[index].handler)(!*(bf *)gBFGlobals[index].global);
				} else {
					*(bf *)gBFGlobals[index].global = !*(bf *)gBFGlobals[index].global;
				}
			}
		}
	}
}

// 0x0047F260
void CUIManager::SetStringSpecial(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gSGlobals); index++) {
		if (strcmp(name, gSGlobals[index].name) == 0) {
			if (gSGlobals[index].handler) {
				gSGlobals[index].handler(value);
			} else {
				strcpy(gSGlobals[index].global, value);
			}
		}
	}
}

// 0x0047F2F0
void CUIManager::SetStringSpecialFrom(const ch *name, const ch *value)
{
	for (u2 index = 0; index < ARRAY_SIZE(gSGlobals); index++) {
		if (strcmp(name, gSGlobals[index].name) == 0) {
			for (u2 sourceIndex = 0; sourceIndex < ARRAY_SIZE(gSGlobals); sourceIndex++) {
				if (strcmp(value, gSGlobals[sourceIndex].name) == 0) {
					if (gSGlobals[index].handler) gSGlobals[index].handler(gSGlobals[sourceIndex].global);
					else strcpy(gSGlobals[index].global, gSGlobals[sourceIndex].global);
				}
			}
		}
	}
}

// 0x0047F3F0
s1 CUIManager::GetValueS1MaxInit(const ch *name)
{
	for (u2 i = 0; i < ARRAY_SIZE(gS1Globals); i++) {
		if (strcmp(name, gS1Globals[i].name) == 0) {
			return *(s1 *)gS1Globals[i].global;
		}
	}
#if DUNE_PATCH <= 102
	ch buffer[200];
	sprintf(buffer, "UI  s1 var {%s} is unknown, and was ignored.\n", name);
	OutputDebugString(buffer);
#endif
	return 0;
}

// 0x0047F480
s2 CUIManager::GetValueS2MaxInit(const ch *name)
{
	for (u2 i = 0; i < ARRAY_SIZE(gS2Globals); i++) {
		if (strcmp(name, gS2Globals[i].name) == 0) {
			return *(s2 *)gS2Globals[i].global;
		}
	}
#if DUNE_PATCH <= 102
	ch buffer[200];
	sprintf(buffer, "UI  s2 var {%s} is unknown, and was ignored.\n", name);
	OutputDebugString(buffer);
#endif
	return 0;
}

// 0x0047F510
s4 CUIManager::GetValueS4MaxInit(const ch *name)
{
	for (u2 i = 0; i < ARRAY_SIZE(gS4Globals); i++) {
		if (strcmp(name, gS4Globals[i].name) == 0) {
			return *(s4 *)gS4Globals[i].global;
		}
	}
#if DUNE_PATCH <= 102
	ch buffer[200];
	sprintf(buffer, "UI  s4 var {%s} is unknown, and was ignored.\n", name);
	OutputDebugString(buffer);
#endif
	return 0;
}

// 0x0047F5A0
u1 CUIManager::GetValueU1MaxInit(const ch *name)
{
	for (u2 i = 0; i < ARRAY_SIZE(gU1Globals); i++) {
		if (strcmp(name, gU1Globals[i].name) == 0) {
			return *(u1 *)gU1Globals[i].global;
		}
	}
#if DUNE_PATCH <= 102
	ch buffer[200];
	sprintf(buffer, "UI  u1 var {%s} is unknown, and was ignored.\n", name);
	OutputDebugString(buffer);
#endif
	return 0;
}

// 0x0047F630
u2 CUIManager::GetValueU2MaxInit(const ch *name)
{
	for (u2 i = 0; i < ARRAY_SIZE(gU2Globals); i++) {
		if (strcmp(name, gU2Globals[i].name) == 0) {
			return *(u2 *)gU2Globals[i].global;
		}
	}
#if DUNE_PATCH <= 102
	ch buffer[200];
	sprintf(buffer, "UI  u2 var {%s} is unknown, and was ignored.\n", name);
	OutputDebugString(buffer);
#endif
	return 0;
}

// 0x0047F6C0
u4 CUIManager::GetValueU4MaxInit(const ch *name)
{
	for (u2 i = 0; i < ARRAY_SIZE(gU4Globals); i++) {
		if (strcmp(name, gU4Globals[i].name) == 0) {
			return *(u4 *)gU4Globals[i].global;
		}
	}
#if DUNE_PATCH <= 102
	ch buffer[200];
	sprintf(buffer, "UI  u4 var {%s} is unknown, and was ignored.\n", name);
	OutputDebugString(buffer);
#endif
	return 0;
}

// 0x0047F750
s4 CUIManager::GetValueECInit(const ch *name)
{
	for (u2 i = 0; i < ARRAY_SIZE(gEC); i++) {
		if (strcmp(name, gEC[i].name) == 0) {
			return gEC[i].value;
		}
	}
#if DUNE_PATCH <= 102
	ch buffer[200];
	sprintf(buffer, "UI  EC value {%s} is unknown, and was ignored.\n", name);
	OutputDebugString(buffer);
#endif
	return 0;
}

// 0x0047F7D0
ch *CUIManager::GetStringInit(const ch *name)
{
	for (u2 i = 0; i < ARRAY_SIZE(gSGlobals); i++) {
		if (strcmp(name, gSGlobals[i].name) == 0) {
			return gSGlobals[i].global;
		}
	}
#if DUNE_PATCH <= 102
	ch buffer[200];
	sprintf(buffer, "UI  string var {%s} is unknown, and was ignored.\n", name);
	OutputDebugString(buffer);
#endif
	return NULL;
}

// 0x0047F850
bf CUIManager::CheckIfValueS1(CUIObject *object, const ch *name, const ch *value)
{
	if (object->GetfType() == CInterface::eUIWidgetCheckBox) {
		CCheckBox *box = static_cast<CCheckBox *>(object);
		for (u2 index = 0; index < ARRAY_SIZE(gS1Globals); index++) {
			if (strcmp(name, gS1Globals[index].name) == 0) {
				if (*(s1 *)gS1Globals[index].global == (s1)atoi(value)) {
					box->SetfCheckedState(1);
					return true;
				}
				box->SetfCheckedState(0);
				return false;
			}
		}
	}
	return false;
}

// 0x0047F930
bf CUIManager::CheckIfValueS2(CUIObject *object, const ch *name, const ch *value)
{
	if (object->GetfType() == CInterface::eUIWidgetCheckBox) {
		CCheckBox *box = static_cast<CCheckBox *>(object);
		for (u2 index = 0; index < ARRAY_SIZE(gS2Globals); index++) {
			if (strcmp(name, gS2Globals[index].name) == 0) {
				if (*(s2 *)gS2Globals[index].global == (s2)atoi(value)) {
					box->SetfCheckedState(1);
					return true;
				}
				box->SetfCheckedState(0);
				return false;
			}
		}
	}
	return false;
}

// 0x0047FA10
bf CUIManager::CheckIfValueS4(CUIObject *object, const ch *name, const ch *value)
{
	if (object->GetfType() == CInterface::eUIWidgetCheckBox) {
		CCheckBox *box = static_cast<CCheckBox *>(object);
		for (u2 index = 0; index < ARRAY_SIZE(gS4Globals); index++) {
			if (strcmp(name, gS4Globals[index].name) == 0) {
				if (*(s4 *)gS4Globals[index].global == atoi(value)) {
					box->SetfCheckedState(1);
					return true;
				}
				box->SetfCheckedState(0);
				return false;
			}
		}
	}
	return false;
}

// 0x0047FAF0
bf CUIManager::CheckIfValueU1(CUIObject *object, const ch *name, const ch *value)
{
	if (object->GetfType() == CInterface::eUIWidgetCheckBox) {
		CCheckBox *box = static_cast<CCheckBox *>(object);
		for (u2 i = 0; i < ARRAY_SIZE(gU1Globals); i++) {
			if (strcmp(name, gU1Globals[i].name) == 0) {
				if (*(u1 *)gU1Globals[i].global == (u1)atoi(value)) {
					box->SetfCheckedState(1);
					return true;
				}
				box->SetfCheckedState(0);
				return false;
			}
		}
	} else if (object->GetfType() == CInterface::eUIWidgetMultiStateBox) {
		CMultiStateBox *box = static_cast<CMultiStateBox *>(object);
		for (u2 i = 0; i < ARRAY_SIZE(gU1Globals); i++) {
			if (strcmp(name, gU1Globals[i].name) == 0) {
				box->SetfCurrentState(*(u1 *)gU1Globals[i].global);
				return true;
			}
		}
	}
	return false;
}

// 0x0047FCB0
bf CUIManager::CheckIfValueU2(CUIObject *object, const ch *name, const ch *value)
{
	if (object->GetfType() == CInterface::eUIWidgetCheckBox) {
		CCheckBox *box = static_cast<CCheckBox *>(object);
		for (u2 index = 0; index < ARRAY_SIZE(gU2Globals); index++) {
			if (strcmp(name, gU2Globals[index].name) == 0) {
				if (*(u2 *)gU2Globals[index].global == (u2)atoi(value)) {
					box->SetfCheckedState(1);
					return true;
				}
				box->SetfCheckedState(0);
				return false;
			}
		}
	}
	return false;
}

// 0x0047FD90
bf CUIManager::CheckIfValueU4(CUIObject *object, const ch *name, const ch *value)
{
	if (object->GetfType() == CInterface::eUIWidgetCheckBox) {
		CCheckBox *box = static_cast<CCheckBox *>(object);
		for (u2 index = 0; index < ARRAY_SIZE(gU4Globals); index++) {
			if (strcmp(name, gU4Globals[index].name) == 0) {
				if (*(u4 *)gU4Globals[index].global == atoi(value)) {
					box->SetfCheckedState(1);
					return true;
				}
				box->SetfCheckedState(0);
				return false;
			}
		}
	}
	return false;
}

// 0x0047FE70
bf CUIManager::CheckIfValueBF(CUIObject *object, const ch *name, const ch *value)
{
	if (object->GetfType() != CInterface::eUIWidgetCheckBox) {
		return false;
	}
	CCheckBox *checkBox = static_cast<CCheckBox *>(object);
	for (u2 i = 0; i < ARRAY_SIZE(gBFGlobals); i++) {
		if (strcmp(name, gBFGlobals[i].name) == 0) {
			if (strcmp(value, "TRUE") == 0) {
				if (*(bf *)gBFGlobals[i].global == true) {
					checkBox->SetfCheckedState(1);
					return true;
				}
				checkBox->SetfCheckedState(0);
				return false;
			}
			if (strcmp(value, "FALSE") == 0) {
				if (*(bf *)gBFGlobals[i].global == false) {
					checkBox->SetfCheckedState(1);
					return true;
				}
				checkBox->SetfCheckedState(0);
				return false;
			}
		}
	}
	return false;
}

// 0x00480010
bf CUIManager::CheckIfValueEC(CUIObject *object, const ch *name, const ch *value)
{
	if (object->GetfType() != CInterface::eUIWidgetCheckBox) {
		return false;
	}
	CCheckBox *box = static_cast<CCheckBox *>(object);
	for (u2 i = 0; i < ARRAY_SIZE(gU4Globals); i++) {
		if (strcmp(name, gU4Globals[i].name) == 0) {
			for (u2 j = 0; j < ARRAY_SIZE(gEC); j++) {
				if (strcmp(value, gEC[j].name) == 0) {
					if (*(u4 *)gU4Globals[i].global == gEC[j].value) {
						box->SetfCheckedState(1);
						return true;
					}
					box->SetfCheckedState(0);
					return false;
				}
			}
		}
	}
	return false;
}

// 0x00480140
void CUIManager::GetStringIfValueS1Init(CUIObject *object, const ch *name, const ch *value, ch *string)
{
	if (object->GetfType() != CInterface::eUIWidgetEditBox && object->GetfType() != CInterface::eUIWidgetTextBox) {
		return;
	}
	for (u2 i = 0; i < ARRAY_SIZE(gS1Globals); i++) {
		if (strcmp(name, gS1Globals[i].name) == 0 && *(s1 *)gS1Globals[i].global == (s1)atoi(value)) {
			if (object->GetfType() == CInterface::eUIWidgetEditBox) {
				CEditBox *edit = static_cast<CEditBox *>(object);
				edit->SetText(::GetStringInit(string));
			} else if (object->GetfType() == CInterface::eUIWidgetTextBox) {
				CTextBox *textBox = static_cast<CTextBox *>(object);
				textBox->SetfTextID(GetTextID(string));
			}
		}
	}
}

// 0x00480280
void CUIManager::GetStringIfValueS2Init(CUIObject *object, const ch *name, const ch *value, ch *string)
{
	if (object->GetfType() != CInterface::eUIWidgetEditBox && object->GetfType() != CInterface::eUIWidgetTextBox) {
		return;
	}
	for (u2 i = 0; i < ARRAY_SIZE(gS2Globals); i++) {
		if (strcmp(name, gS2Globals[i].name) == 0 && *(s2 *)gS2Globals[i].global == (s2)atoi(value)) {
			if (object->GetfType() == CInterface::eUIWidgetEditBox) {
				CEditBox *edit = static_cast<CEditBox *>(object);
				edit->SetText(::GetStringInit(string));
			} else if (object->GetfType() == CInterface::eUIWidgetTextBox) {
				CTextBox *textBox = static_cast<CTextBox *>(object);
				textBox->SetfTextID(GetTextID(string));
			}
		}
	}
}

// 0x004803C0
void CUIManager::GetStringIfValueS4Init(CUIObject *object, const ch *name, const ch *value, ch *string)
{
	if (object->GetfType() != CInterface::eUIWidgetEditBox && object->GetfType() != CInterface::eUIWidgetTextBox) {
		return;
	}
	for (u2 i = 0; i < ARRAY_SIZE(gS4Globals); i++) {
		if (strcmp(name, gS4Globals[i].name) == 0 && *(s4 *)gS4Globals[i].global == atoi(value)) {
			if (object->GetfType() == CInterface::eUIWidgetEditBox) {
				CEditBox *edit = static_cast<CEditBox *>(object);
				edit->SetText(::GetStringInit(string));
			} else if (object->GetfType() == CInterface::eUIWidgetTextBox) {
				CTextBox *textBox = static_cast<CTextBox *>(object);
				textBox->SetfTextID(GetTextID(string));
			}
		}
	}
}

// 0x00480500
void CUIManager::GetStringIfValueU1Init(CUIObject *object, const ch *name, const ch *value, ch *string)
{
	if (object->GetfType() != CInterface::eUIWidgetEditBox && object->GetfType() != CInterface::eUIWidgetTextBox) {
		return;
	}
	for (u2 i = 0; i < ARRAY_SIZE(gU1Globals); i++) {
		if (strcmp(name, gU1Globals[i].name) == 0 && *(u1 *)gU1Globals[i].global == (u1)atoi(value)) {
			if (object->GetfType() == CInterface::eUIWidgetEditBox) {
				CEditBox *edit = static_cast<CEditBox *>(object);
				edit->SetText(::GetStringInit(string));
			} else if (object->GetfType() == CInterface::eUIWidgetTextBox) {
				CTextBox *textBox = static_cast<CTextBox *>(object);
				textBox->SetfTextID(GetTextID(string));
			}
		}
	}
}

// 0x00480640
void CUIManager::GetStringIfValueU2Init(CUIObject *object, const ch *name, const ch *value, ch *string)
{
	if (object->GetfType() != CInterface::eUIWidgetEditBox && object->GetfType() != CInterface::eUIWidgetTextBox) {
		return;
	}
	for (u2 i = 0; i < ARRAY_SIZE(gU2Globals); i++) {
		if (strcmp(name, gU2Globals[i].name) == 0 && *(u2 *)gU2Globals[i].global == (u2)atoi(value)) {
			if (object->GetfType() == CInterface::eUIWidgetEditBox) {
				CEditBox *edit = static_cast<CEditBox *>(object);
				edit->SetText(::GetStringInit(string));
			} else if (object->GetfType() == CInterface::eUIWidgetTextBox) {
				CTextBox *textBox = static_cast<CTextBox *>(object);
				textBox->SetfTextID(GetTextID(string));
			}
		}
	}
}

// 0x00480780
void CUIManager::GetStringIfValueU4Init(CUIObject *object, const ch *name, const ch *value, ch *string)
{
	if (object->GetfType() != CInterface::eUIWidgetEditBox && object->GetfType() != CInterface::eUIWidgetTextBox) {
		return;
	}
	for (u2 i = 0; i < ARRAY_SIZE(gU4Globals); i++) {
		if (strcmp(name, gU4Globals[i].name) == 0 && *(u4 *)gU4Globals[i].global == atoi(value)) {
			if (object->GetfType() == CInterface::eUIWidgetEditBox) {
				CEditBox *edit = static_cast<CEditBox *>(object);
				edit->SetText(::GetStringInit(string));
			} else if (object->GetfType() == CInterface::eUIWidgetTextBox) {
				CTextBox *textBox = static_cast<CTextBox *>(object);
				textBox->SetfTextID(GetTextID(string));
			}
		}
	}
}

// 0x004808C0
void CUIManager::GetStringIfValueBFInit(CUIObject *object, const ch *name, const ch *value, ch *string)
{
	if (object->GetfType() != CInterface::eUIWidgetEditBox && object->GetfType() != CInterface::eUIWidgetTextBox) {
		return;
	}
	for (u2 i = 0; i < ARRAY_SIZE(gBFGlobals); i++) {
		if (strcmp(name, gBFGlobals[i].name) == 0 && *(bf *)gBFGlobals[i].global == (bf)atoi(value)) {
			if (object->GetfType() == CInterface::eUIWidgetEditBox) {
				CEditBox *edit = static_cast<CEditBox *>(object);
				edit->SetText(::GetStringInit(string));
			} else if (object->GetfType() == CInterface::eUIWidgetTextBox) {
				CTextBox *textBox = static_cast<CTextBox *>(object);
				textBox->SetfTextID(GetTextID(string));
			}
		}
	}
}

// 0x00480A00
void CUIManager::GetStringIfValueECInit(CUIObject *object, const ch *name, const ch *value, ch *string)
{
	if (object->GetfType() != CInterface::eUIWidgetEditBox && object->GetfType() != CInterface::eUIWidgetTextBox) {
		return;
	}
	for (u2 i = 0; i < ARRAY_SIZE(gU4Globals); i++) {
		if (strcmp(name, gU4Globals[i].name) == 0) {
			for (u2 j = 0; j < ARRAY_SIZE(gEC); j++) {
				if (strcmp(value, gEC[j].name) == 0 && *(u4 *)gU4Globals[i].global == gEC[j].value) {
					if (object->GetfType() == CInterface::eUIWidgetEditBox) {
						CEditBox *edit = static_cast<CEditBox *>(object);
						edit->SetText(::GetStringInit(string));
					} else if (object->GetfType() == CInterface::eUIWidgetTextBox) {
						CTextBox *textBox = static_cast<CTextBox *>(object);
						textBox->SetfTextID(GetTextID(string));
					}
				}
			}
		}
	}
}

// 0x00480B90
void CUIManager::SetLanguageTo(const ch *language)
{
	struct _finddata_t data;
	s4 handle;
	if (strcmp(language, "ENGLISH") == 0) {
		handle = _findfirst("data", &data);
#if DUNE_PATCH <= 102
		if (handle == -1) {
			OutputDebugString("No directory Data found");
		} else {
#else
		if (handle != -1) {
#endif
			_findclose(handle);
			strcpy(gRES_PATH, "data\\");
		}
	} else if (strcmp(language, "FRENCH") == 0) {
		handle = _findfirst("french", &data);
#if DUNE_PATCH <= 102
		if (handle == -1) {
			OutputDebugString("No directory French found");
		} else {
#else
		if (handle != -1) {
#endif
			_findclose(handle);
			strcpy(gRES_PATH, "french\\");
		}
	} else if (strcmp(language, "GERMAN") == 0) {
		handle = _findfirst("german", &data);
#if DUNE_PATCH <= 102
		if (handle == -1) {
			OutputDebugString("No directory German found");
		} else {
#else
		if (handle != -1) {
#endif
			_findclose(handle);
			strcpy(gRES_PATH, "german\\");
		}
	}
	for (u4 i = 0; i < gTextTableCount; i++) {
		MemoryFree(gTextTable[i]->id);
		MemoryFree(gTextTable[i]->text);
		delete gTextTable[i];
	}
	MemoryFree(gTextTable);
	gTextTable = NULL;
	LoadTextInformation();
	fMenus[fCurrentMenu]->FlagToRedraw();
}

// 0x00480D80
bf CUIManager::ConnectToWWChat(void)
{
	if (ConnectToWestwoodChat(gLoginName, gPassword)) {
		SaveUserNames();
		return true;
	}
	if (gINetDownloadActive) return true;
	DisconnectFromWestwoodChat();
	return false;
}

// 0x00480DC0
void CUIManager::JumpIfSelected(const ch *name, const ch *menu)
{
	CListBox *list = FindListBox(name, NULL);
	if (list && list->GetfSelectedEntry() > 0) QueueMenu(eUICommandJumpToMenu, menu, NULL);
}

// 0x00480E00
void CUIManager::EnterText(CUIObject *object, ch *string)
{
	if (object->GetfType() == CInterface::eUIWidgetListBox) {
		const ch *text = GetTextString(GetTextID(string), true);
		static_cast<CListBox *>(object)->SetEntry(text, 0, 0);
	} else if (object->GetfType() == CInterface::eUIWidgetTextBox) {
		CTextBox *box = static_cast<CTextBox *>(object);
		if (!strcmp(string, "ZERO")) {
			box->SetText("0");
		} else {
			box->SetText(::GetStringInit(string));
		}
	} else if (object->GetfType() == CInterface::eUIWidgetCheckBox) {
		CCheckBox *box = static_cast<CCheckBox *>(object);
		box->SetfTextID(GetTextID(string));
	}
}

// 0x00480F30
void CreateWigNet(void)
{
	gInternetSettingsWritable = true;
	gDoLeaveCheck = false;
	gLeaveCheckStartTick = 0;
	strcpy(gNetMessageString, "");
	gGameRequest = false;
	memset(&gINetAcceptedStatus, 0, sizeof(gINetAcceptedStatus));
	gINetAcceptedUserCount = 0;
	if (!gWigNet) {
		gWigNet = new Wignet(ProgramInstance, MainWindow);
		gWigNet->SetMode(false, 0, false, false);

		Wignet *network = gWigNet;
		network->FailMessageCallback = ModelNetworkError;
		network->ShowFailMessages = false;
		network = gWigNet;
		network->PreEnumSessionsCallback = WindowsMessageLoop;

#if DUNE_PATCH <= 102
	} else {
		OutputDebugString("CreateWigNet() : WigNet already exists - Warning\n");
#endif
	}
}

// 0x00481030
void DestroyWigNet(bf finalCleanup)
{
	strcpy(gNetMessageString, "");
	if (gpChat) {
		gpChat->RequestChannelLeave();
		gINetChannelViewLevel = eINetChannelViewNone;
	}
	if (gWigNet && finalCleanup) {
		gWigNet->CloseSession(1);
		Sleep(1000);
		delete gWigNet;
		Sleep(1000);
		gWigNet = NULL;
#if DUNE_PATCH <= 102
	} else {
		OutputDebugString("DestroyWigNet() : WigNet does not exist - Warning\n");
#endif
	}
}

// 0x004810D0
void LoadWOLIcons(void)
{
	ch buffer[200];
	sprintf(buffer, "UI_gfx\\%s", "icon_ww");
	gUIIconWW = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "icon_d2");
	gUIWOLIcon = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "icon_sq");
	gUIIconSQ = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "icon_oc");
	gUIIconOC = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "icon_uc");
	gUIIconUC = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "icon_ui");
	gUIIconUI = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "icon_li");
	gUIIconLI = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "icon_prv");
	gUIIconPRV = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "icon_op");
	gUIIconOP = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "icon_cl");
	gUIIconCL = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "icon_ac");
	gUIIconAC = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "icon_ho");
	gUIIconHO = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "icon_cop");
	gUIIconCOP = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "icon_mop");
	gUIIconMOP = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "icon_tng");
	gUIIconTNG = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "icon_tpg");
	gUIIconTPG = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "hand1");
	gUIHandicapIcons[0] = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "hand2");
	gUIHandicapIcons[1] = CreateImageFromFile(buffer, 0);
	sprintf(buffer, "UI_gfx\\%s", "hand3");
	gUIHandicapIcons[2] = CreateImageFromFile(buffer, 0);
}

// 0x00481410
void FreeWOLIcons(void)
{
	TImage **icons = &gUIIconWW;
	u2 i;
	for (i = 0; i < kWOLIconCount; i++) {
		if (icons[i]) {
			FreeTImage(icons[i]);
			icons[i] = NULL;
		}
	}
	for (i = 0; i < ARRAY_SIZE(gUIHandicapIcons); i++) {
		if (gUIHandicapIcons[i]) {
			FreeTImage(gUIHandicapIcons[i]);
			gUIHandicapIcons[i] = NULL;
		}
	}
}

// 0x00481460
void StartMenuMusic(void)
{
	if (gSampleMgr && gMusicAdvancePending) {
		gMusicAdvancePending = false;
		OpenAudioStream(InitMenuMusic(gMissionCurrentMusicName));
	}
}

// 0x00481490
ch *InitMenuMusic(const ch *previous)
{
	s4 count = 0;
	if (gSampleMgr) {
		s4 house = 3;
		switch (gSideId) {
		case eSideHouseOrdos: house = eSideHouseOrdos; break;
		case eSideHouseHarkonnen: house = eSideHouseHarkonnen; break;
		case eSideHouseAtreides: house = eSideHouseAtreides; break;
		}
		WIN32_FIND_DATA data;
		ch pattern[200];
		ch tracks[50][kMenuTrackFilenameBytes];
		sprintf(pattern, "%s*.aud", gMUSIC_RES_PATH);
		HANDLE handle = FindFirstFile(pattern, &data);
#if DUNE_PATCH <= 102
		if (handle == INVALID_HANDLE_VALUE) {
			OutputDebugString("No music tracks found in data\\");
		} else {
#else
		if (handle != INVALID_HANDLE_VALUE) {
#endif
			if (TrackForHouse(house, data.cFileName)) {
				strcpy(tracks[count], data.cFileName);
				count++;
			}
			while (FindNextFile(handle, &data)) {
				if (TrackForHouse(house, data.cFileName)) {
					strcpy(tracks[count], data.cFileName);
					count++;
				}
			}
			FindClose(handle);
		}
		if (count > 0) { /// #BUG Selection never ends if every track starts with the previous name or the previous name is empty.
#line SOURCE_LINE(8397, 8894, 8896) SOURCE_FILE(UIManager.cpp)
			strcpy(gUIMenuMusicName, tracks[Random(__FILE__, __LINE__) % count]);
			while (!strnicmp(gUIMenuMusicName, previous, strlen(previous))) {
				strcpy(gUIMenuMusicName, tracks[Random(__FILE__, __LINE__) % count]);
#line 6061 SOURCE_FILE(UIManager.cpp)
			}
			memset(gMissionCurrentMusicName, 0, sizeof(gMissionCurrentMusicName));
			strncpy(gMissionCurrentMusicName, gUIMenuMusicName, strlen(gUIMenuMusicName) - 4);
			return gUIMenuMusicName;
		}
	}
	return NULL;
}

// 0x00481700
bf TrackForHouse(s4 house, const ch *name)
{
	switch (house) {
	case eSideHouseAtreides: if (!strcmpi("atregain.aud", name)) return true; break;
	case eSideHouseHarkonnen:
		if (!strcmpi("hark_bat.aud", name)) return true;
		if (!strcmpi("risehark.aud", name)) return true;
		break;
	case eSideHouseOrdos: if (!strcmpi("entordos.aud", name)) return true; break;
	default: DebugFatal("bf TrackForHouse(house)", "Unknown House number %ld", house); break;
	}
	if (!strcmpi("arakatak.aud", name)) return true;
	if (!strcmpi("fightpwr.aud", name)) return true;
	if (!strcmpi("fremen.aud", name)) return true;
	if (!strcmpi("landsand.aud", name)) return true;
	if (!strcmpi("robotix.aud", name)) return true;
	if (!strcmpi("spicesct.aud", name)) return true;
	if (!strcmpi("undercon.aud", name)) return true;
	if (!strcmpi("waitgame.aud", name)) return true;
	if (!strcmpi("soldappr.aud", name)) return true;
	if (!strcmpi("plotting.aud", name)) return true;
	if (!strcmpi("ambush.aud", name)) return true;
	return false;
}

// 0x00481870
void CUIManager::SaveBinaryUIData(void)
{
	u2 length = 0;
	ch filename[200];
	FILE *file;
	sprintf(filename, "UI_data\\%s", "colours.uib");
	file = FileOpen(filename, "wb", NULL);
	if (file) {
		FileWrite(&gColourTableCount, sizeof(gColourTableCount), 1, file);
		for (u4 i = 0; i < gColourTableCount; i++) {
			length = strlen(gColourTable[i]->id) + 1;
			FileWrite(&length, sizeof(length), 1, file);
			FileWrite(gColourTable[i]->id, 1, length, file);
			FileWrite(&gColourTable[i]->colour, sizeof(gColourTable[i]->colour), 1, file);
		}
		FileClose(file);
	}
	sprintf(filename, "UI_data\\%s", "text.uib");
	file = FileOpen(filename, "wb", NULL);
	if (file) {
		FileWrite(&gTextTableCount, sizeof(gTextTableCount), 1, file);
		for (u4 i = 0; i < gTextTableCount; i++) {
			length = strlen(gTextTable[i]->id) + 1;
			FileWrite(&length, sizeof(length), 1, file);
			FileWrite(gTextTable[i]->id, 1, length, file);
			length = strlen(gTextTable[i]->text) + 1;
			FileWrite(&length, sizeof(length), 1, file);
			FileWrite(gTextTable[i]->text, 1, length, file);
		}
		FileClose(file);
	}
	sprintf(filename, "UI_data\\%s", "menus.uib");
	file = FileOpen(filename, "wb", NULL);
	if (file) {
		FileWrite(&gMenuTableCount, sizeof(gMenuTableCount), 1, file);
		for (u4 i = 0; i < gMenuTableCount; i++) {
			length = strlen(gMenuTable[i]->id) + 1;
			FileWrite(&length, sizeof(length), 1, file);
			FileWrite(gMenuTable[i]->id, 1, length, file);
			length = strlen(gMenuTable[i]->file) + 1;
			FileWrite(&length, sizeof(length), 1, file);
			FileWrite(gMenuTable[i]->file, 1, length, file);
			FileWrite(&gMenuTable[i]->enteringFade, sizeof(gMenuTable[i]->enteringFade), 1, file);
			FileWrite(&gMenuTable[i]->leavingFade, sizeof(gMenuTable[i]->leavingFade), 1, file);
		}
		FileClose(file);
	}
	sprintf(filename, "UI_data\\%s", "samples.uib");
	file = FileOpen(filename, "wb", NULL);
	if (file) {
		FileWrite(&gSampleTableCount, sizeof(gSampleTableCount), 1, file);
		for (u4 i = 0; i < gSampleTableCount; i++) {
			length = strlen(gSampleTable[i]->id) + 1;
			FileWrite(&length, sizeof(length), 1, file);
			FileWrite(gSampleTable[i]->id, 1, length, file);
			length = strlen(gSampleTable[i]->file) + 1;
			FileWrite(&length, sizeof(length), 1, file);
			FileWrite(gSampleTable[i]->file, 1, length, file);
		}
		FileClose(file);
	}
	sprintf(filename, "UI_data\\%s", "campaign.uib");
	file = FileOpen(filename, "wb", NULL);
	if (file) {
		FileWrite(gCampaignTable, sizeof(gCampaignTable), 1, file);
		FileClose(file);
	}
}

// 0x00481CF0
void CUIManager::LoadBinaryUIData(void)
{
	ch filename[200];
	u2 length = 0;
	if (!gColourTable) {
		sprintf(filename, "UI_data\\%s", "colours.uib");
		FILE *file = FileOpen(filename, "rb", NULL);
		if (file) {
			FileRead(&gColourTableCount, sizeof(gColourTableCount), 1, file);
			gColourTable = (TColourTableEntry **)MemoryAlloc(sizeof(*gColourTable) * gColourTableCount, "CUIManager::LoadBinaryUIData - gColourTable");
			for (u4 i = 0; i < gColourTableCount; i++) {
				gColourTable[i] = new TColourTableEntry;
				FileRead(&length, sizeof(length), 1, file);
				gColourTable[i]->id = (ch *)MemoryAlloc(length, "CUIManager::LoadBinaryUIData - gColourTable - id str len");
				FileRead(gColourTable[i]->id, 1, length, file);
				FileRead(&gColourTable[i]->colour, sizeof(gColourTable[i]->colour), 1, file);
			}
			FileClose(file);
		}
	}
	if (!gTextTable) {
		sprintf(filename, "UI_data\\%s", "text.uib");
		FILE *file = FileOpen(filename, "rb", NULL);
		if (file) {
			FileRead(&gTextTableCount, sizeof(gTextTableCount), 1, file);
			gTextTable = (TUITextTableEntry **)MemoryAlloc(sizeof(*gTextTable) * gTextTableCount, "CUIManager::LoadBinaryUIData - gTextTable");
			for (u4 i = 0; i < gTextTableCount; i++) {
				gTextTable[i] = new TUITextTableEntry;
				FileRead(&length, sizeof(length), 1, file);
				gTextTable[i]->id = (ch *)MemoryAlloc(length, "CUIManager::LoadBinaryUIData - gTextTable (id)");
				FileRead(gTextTable[i]->id, 1, length, file);
				FileRead(&length, sizeof(length), 1, file);
				gTextTable[i]->text = (ch *)MemoryAlloc(length, "CUIManager::LoadBinaryUIData (text)");
				FileRead(gTextTable[i]->text, 1, length, file);
			}
			FileClose(file);
		}
	}
	if (!gMenuTable) {
		sprintf(filename, "UI_data\\%s", "menus.uib");
		FILE *file = FileOpen(filename, "rb", NULL);
		if (file) {
			FileRead(&gMenuTableCount, sizeof(gMenuTableCount), 1, file);
			gMenuTable = (TMenuTableEntry **)MemoryAlloc(sizeof(*gMenuTable) * gMenuTableCount, "CUIManager::LoadBinaryUIData - gMenuTable");
			for (u4 i = 0; i < gMenuTableCount; i++) {
				gMenuTable[i] = new TMenuTableEntry;
				FileRead(&length, sizeof(length), 1, file);
				gMenuTable[i]->id = (ch *)MemoryAlloc(length, "CUIManager::LoadBinaryUIData - gMenuTable (id)");
				FileRead(gMenuTable[i]->id, 1, length, file);
				FileRead(&length, sizeof(length), 1, file);
				gMenuTable[i]->file = (ch *)MemoryAlloc(length, "CUIManager::LoadBinaryUIData gMenuTable (file)");
				FileRead(gMenuTable[i]->file, 1, length, file);
				FileRead(&gMenuTable[i]->enteringFade, sizeof(gMenuTable[i]->enteringFade), 1, file);
				FileRead(&gMenuTable[i]->leavingFade, sizeof(gMenuTable[i]->leavingFade), 1, file);
			}
			FileClose(file);
		}
	}
	if (!gSampleTable) {
		sprintf(filename, "UI_data\\%s", "samples.uib");
		FILE *file = FileOpen(filename, "rb", NULL);
		if (file) {
			FileRead(&gSampleTableCount, sizeof(gSampleTableCount), 1, file);
			gSampleTable = (TSampleTableEntry **)MemoryAlloc(sizeof(*gSampleTable) * gSampleTableCount, "CUIManager::LoadBinaryUIData - gSampleTable");
			for (u4 i = 0; i < gSampleTableCount; i++) {
				gSampleTable[i] = new TSampleTableEntry;
				FileRead(&length, sizeof(length), 1, file);
				gSampleTable[i]->id = (ch *)MemoryAlloc(length, "CUIManager::LoadBinaryUIData - gSampleTable (id)");
				FileRead(gSampleTable[i]->id, 1, length, file);
				FileRead(&length, sizeof(length), 1, file);
				gSampleTable[i]->file = (ch *)MemoryAlloc(length, "CUIManager::LoadBinaryUIData gSampleTable (file)");
				FileRead(gSampleTable[i]->file, 1, length, file);
			}
			FileClose(file);
		}
	}
	sprintf(filename, "UI_data\\%s", "campaign.uib");
	FILE *file = FileOpen(filename, "rb", NULL);
	if (file) {
		FileRead(gCampaignTable, sizeof(gCampaignTable), 1, file);
		FileClose(file);
	}
}

// 0x004822C0
void CUIManager::ConvertToBinaryUIData(void)
{
	ch stem[60];
	struct _finddata_t data;
	ch buffer[256];
	sprintf(buffer, "%sui_data\\*.uid", gRES_PATH);
	s4 handle = _findfirst(buffer, &data);
#if DUNE_PATCH <= 102
	if (handle == -1) {
		OutputDebugString("No uid files found in data\\ui_data");
	} else {
#else
	if (handle != -1) {
#endif
		ConvertToBinary(data.name);
		strcpy(stem, data.name);
		stem[strlen(stem) - 4] = 0;
		while (!_findnext(handle, &data)) {
			strcpy(stem, data.name);
			stem[strlen(stem) - 4] = 0;
			ConvertToBinary(data.name);
		}
		_findclose(handle);
	}
}

// 0x004823D0
void ConvertToBinary(ch *name)
{
	ch line[200];
	ch filename[200];
	sprintf(filename, "ui_data\\%s", name);
	FILE *file = FileOpen(filename, "r", NULL);
	if (!file) return;
	u4 count = 0;
	while (!feof(file)) {
		ParseLineToBuffer(line, sizeof(line), file);
		if (strlen(line) && line[0] != '/') {
			count++;
		}
	}
	FileClose(file);
	file = FileOpen(filename, "r", NULL);
	if (!file) return;
	name[strlen(name) - 4] = 0;
	sprintf(filename, "ui_data\\%s.uil", name);
	FILE *binary = FileOpen(filename, "wb", NULL);
	if (!binary) {
		DebugFatal("ConvertToBinary()", "Could not open file %s for writing", filename);
		return;
	}
	FileWrite(&count, sizeof(count), 1, binary);
	while (!feof(file)) {
		ParseLineToBuffer(line, sizeof(line), file);
		if (strlen(line) && line[0] != '/') {
			WriteBinaryString(line, binary);
		}
	}
	FileClose(file);
	FileClose(binary);
}

// 0x00482560
u4 WriteBinaryString(ch *string, FILE *file)
{
	u2 length = strlen(string) + 1;
	FileWrite(&length, sizeof(length), 1, file);
	return FileWrite(string, 1, length, file);
}

// 0x004825B0
u4 ReadBinaryString(ch *buffer, FILE *file, bf allocate)
{
	u2 length;
	FileRead(&length, sizeof(length), 1, file);
	if (allocate) {

		buffer = (ch *)MemoryAlloc(length, "ReadBinaryString (string)");
	}
	gBinaryStringsRemaining--;
	/// #BUG A short length read can leave a bad size. The string read has no capacity check and adds no terminator.
	return FileRead(buffer, 1, length, file);
}

// 0x00482620
void UIInitialCDCheck(void)
{
	if (gUICDVolumeCheckEnabled && !gForceNoCD && gMissionNumber == 2 && !VolumeCheck()) **gUICDStopFlagPointer = 1;
}

// 0x00482650
bf DoCDCheck(void)
{
	bf result = false;
	if (gUICDVolumeCheckEnabled && !gForceNoCD) {
		if (VolumeCheck()) {
			gCDCheckHandler = UIInitialCDCheck;
			result = true;
		}
		return result;
	}
	gCDCheckHandler = UIInitialCDCheck;
	return true;
}

// 0x00482690
bf CheckCD(bf delay)
{
	ch volume[100];
	ch root[4];
	gCDCheckHandler = UIInitialCDCheck;
	if (gForceNoCD) return true;
	root[0] = gMOVIES_RES_PATH[0];
	root[1] = gMOVIES_RES_PATH[1];
	root[2] = '\\';
	root[3] = 0;
	s4 retries = delay ? 20 : 1;
	while (retries--) {
		if (GetDriveTypeA(root) == DRIVE_CDROM && GetVolumeInformationA(root, volume, sizeof(volume), NULL, NULL, NULL, NULL, 0) &&
			!strcmpi(volume, GetTextString(GetTextID("Dune2000CDLabel"), true))) {
			return true;
		}
		Sleep(500);
	}
	return false;
}

// 0x00797E3C Never referenced.
u4 gUIManagerUnknown00797E3C = 0;

// 0x00797E40
u1 gColourMaskBytes[3] = {0};

// 0x00797E44
bf gCallerIDModem = false;

// 0x00797E48
bf gCallerIDOn = false;
