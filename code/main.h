/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_MAIN_H
#define DUNE_MAIN_H

#include "always.h"

struct TBuilding;
struct TImage;
struct TSide;

enum eGameState
{
	GameStateIntro = 0,
	GameStateBriefing = 1,
	GameStateMainLoop = 2,
	GameStateLoad = 3,
	GameStateSave = 4,
	GameStateQuit = 5
};

enum eCursorType {
	eCursorDefault = 0,
	eCursorMove = 1,
	eCursorAttack = 2,
	eCursorCannotMove = 3,
	eCursorEnter = 4,
	eCursorOverUnit = 5,
	eCursorMoveRadar = 6,
	eCursorCannotSell = 7,
	eCursorCannotRepair = 8,
	eCursorSpecial = 9,
	eCursorSell = 10,
	eCursorRepair = 11,
	eCursorDeploy = 12,
	eCursorCannotDeploy = 13,
	eCursorScrollNorth = 14,
	eCursorScrollNorthEast = 15,
	eCursorScrollEast = 16,
	eCursorScrollSouthEast = 17,
	eCursorScrollSouth = 18,
	eCursorScrollSouthWest = 19,
	eCursorScrollWest = 20,
	eCursorScrollNorthWest = 21,
	eCursorCannotScrollNorth = 22,
	eCursorCannotScrollNorthEast = 23,
	eCursorCannotScrollEast = 24,
	eCursorCannotScrollSouthEast = 25,
	eCursorCannotScrollSouth = 26,
	eCursorCannotScrollSouthWest = 27,
	eCursorCannotScrollWest = 28,
	eCursorCannotScrollNorthWest = 29,
	eCursorDeathHand = 30,
	eCursorDemolish = 31,
	eCursorMoveMountain = 32
};

#define kTooltipHoverFrames 18
#define kBuildingUpgradeLevels 3
#define kQuickSaveIntervalTicks 250U
#define kRefinerySpiceCapacity 2000
#define kSiloSpiceCapacity 1500
#define kDirectPlaySessionEnumerationTimeoutMs 4000
#define kBuildProgressFraction (1.0f / kBuildProgressComplete)
#define kBuildWarningRepeatTicks 2000
#define kMaxGamePlayers 6
#define kReservedPlayerColour1 4
#define kReservedPlayerColour2 7
#define kRandomPlayerColourMask 7
#define kBuildProgressComplete 0x5A00

enum eGameType {
	GameTypeCampaign = 0,
	GameTypeSkirmish = 1,
	GameTypeNetwork = 2,
	GameTypeSerial = 3,
	GameTypeModem = 4,
	GameTypeInternet = 5
};

enum eSidebarActionMode {
	eSidebarActionNone = 0,
	eSidebarActionPlaceBuilding = 1,
	eSidebarActionRepair = 2,
	eSidebarActionSell = 3,
	eSidebarActionOrnithopter = 4,
	eSidebarActionDeathHand = 5
};

enum eMainGameEndState {
	eMainGameEndNormally = 0,
	eMainGameEndLocalSurrender = 1,
	eMainGameEndOpponentSurrender = 2,
	eMainGameEndOutOfSync = 3,
	eMainGameEndConnectionLost = 4,
	eMainGameEndOnlineServerDisconnected = 5,
	eMainGameEndWash = 6,
#if DUNE_PATCH > 102
	eMainGameEndDraw = 7,
	eMainGameEndUnset = 8
#else
	eMainGameEndUnset = 7
#endif
};

struct TDisplayTacticalData {
	u4 sidebarMode;
	u4 previousSidebarMode;
	u4 sidebarActionMode;
	bf showRadarScores;
	bf placementValid;
	u4 buildingScroll;
	u4 unitScroll;
	u4 previousBuildingScroll;
	u4 previousUnitScroll;
	s4 bandBoxStartX;
	s4 bandBoxStartY;
	bf draggingBandBox;
	POINT viewportPresets[4];
	s4 radarFade;
	bf lowMoneyWarningLatched;
	bf radarOnline;
};
LAYOUT_CHECK(DisplayTacticalSizeCheck, sizeof(TDisplayTacticalData) == 0x54);
LAYOUT_CHECK(DisplayTacticalOffsetsCheck, offsetof(TDisplayTacticalData, sidebarMode) == 0x00 &&
	offsetof(TDisplayTacticalData, previousSidebarMode) == 0x04 && offsetof(TDisplayTacticalData, sidebarActionMode) == 0x08 &&
	offsetof(TDisplayTacticalData, showRadarScores) == 0x0C && offsetof(TDisplayTacticalData, placementValid) == 0x0D &&
	offsetof(TDisplayTacticalData, buildingScroll) == 0x10 &&
	offsetof(TDisplayTacticalData, unitScroll) == 0x14 && offsetof(TDisplayTacticalData, previousBuildingScroll) == 0x18 &&
	offsetof(TDisplayTacticalData, previousUnitScroll) == 0x1C && offsetof(TDisplayTacticalData, bandBoxStartX) == 0x20 &&
	offsetof(TDisplayTacticalData, bandBoxStartY) == 0x24 && offsetof(TDisplayTacticalData, draggingBandBox) == 0x28 &&
	offsetof(TDisplayTacticalData, viewportPresets) == 0x2C &&
	offsetof(TDisplayTacticalData, radarFade) == 0x4C && offsetof(TDisplayTacticalData, lowMoneyWarningLatched) == 0x50 &&
	offsetof(TDisplayTacticalData, radarOnline) == 0x51);
LAYOUT_CHECK(DisplayTacticalWidthsCheck, sizeof(u4) == 4 && sizeof(s4) == 4 && sizeof(POINT) == 8 &&
	sizeof(((TDisplayTacticalData *)0)->showRadarScores) == 1 && sizeof(((TDisplayTacticalData *)0)->placementValid) == 1 &&
	sizeof(((TDisplayTacticalData *)0)->lowMoneyWarningLatched) == 1 && sizeof(((TDisplayTacticalData *)0)->radarOnline) == 1 &&
	sizeof(((TDisplayTacticalData *)0)->viewportPresets) == 32 && sizeof(((POINT *)0)->x) == 4 && sizeof(((POINT *)0)->y) == 4 &&
	offsetof(POINT, x) == 0 && offsetof(POINT, y) == 4);

struct TDisplayTooltipData {
	ch text[0x50];
	s4 left;
	s4 top;
	u4 lastWorldX;
	u4 lastWorldY;
	bf visible;
	u4 hoverFrameCount;
	RECT mouseRect;
	RECT savedRect;
	RECT bodyRect;
	ch detailText[0x0C];
	RECT detailRect;
	s4 detailValue;
	RGBQUAD color;
	TImage *savedImage;
};
LAYOUT_CHECK(DisplayTooltipSizeCheck, sizeof(TDisplayTooltipData) == 0xC0);
LAYOUT_CHECK(DisplayTooltipOffsetsCheck, offsetof(TDisplayTooltipData, lastWorldX) == 0x58 &&
	offsetof(TDisplayTooltipData, lastWorldY) == 0x5C &&
	offsetof(TDisplayTooltipData, visible) == 0x60 &&
	offsetof(TDisplayTooltipData, hoverFrameCount) == 0x64 && offsetof(TDisplayTooltipData, mouseRect) == 0x68 &&
	offsetof(TDisplayTooltipData, savedRect) == 0x78 && offsetof(TDisplayTooltipData, bodyRect) == 0x88 &&
	offsetof(TDisplayTooltipData, detailText) == 0x98 && offsetof(TDisplayTooltipData, detailRect) == 0xA4 &&
	offsetof(TDisplayTooltipData, detailValue) == 0xB4 && offsetof(TDisplayTooltipData, color) == 0xB8 &&
	offsetof(TDisplayTooltipData, savedImage) == 0xBC);
LAYOUT_CHECK(DisplayTooltipWidthsCheck, sizeof(((TDisplayTooltipData *)0)->visible) == 1 &&
	sizeof(((TDisplayTooltipData *)0)->hoverFrameCount) == 4 &&
	sizeof(((TDisplayTooltipData *)0)->mouseRect) == 0x10 && sizeof(((TDisplayTooltipData *)0)->color) == 4 &&
	sizeof(((TDisplayTooltipData *)0)->savedImage) == 4);

enum eSidebarButtonID {
	eSidebarButtonBuildingUp = 0,
	eSidebarButtonBuildingDown = 1,
	eSidebarButtonUnitUp = 2,
	eSidebarButtonUnitDown = 3,
	eSidebarButtonRepair = 4,
	eSidebarButtonSell = 5,
	eSidebarButtonRadarScoreToggle = 6,
	eSidebarButtonGuard = 7,
	eSidebarButtonRetreat = 8,
	eSidebarButtonShowUpgrades = 9,
	eSidebarButtonShowStarport = 10,
	eSidebarButtonMenu = 11,
	eSidebarButtonCloseUpgrades = 12,
	eSidebarButtonCancelStarport = 13,
	eSidebarButtonPurchaseStarport = 14,
	eSidebarButtonCount
};

enum eSidebarButtonState {
	eSidebarButtonDisabled = 0,
	eSidebarButtonReady = 1,
	eSidebarButtonPressed = 2
};

struct TDisplaySidebarButton {
	TImage *images[3];
#if DUNE_PATCH <= 102
	u4 x;
	u4 y;
#else
	s4 x;
	s4 y;
#endif
	u1 state;
	u1 drawnState;
};
LAYOUT_CHECK(DisplaySidebarButtonStrideCheck, sizeof(TDisplaySidebarButton) == 0x18);
LAYOUT_CHECK(DisplaySidebarButtonOffsetsCheck, offsetof(TDisplaySidebarButton, x) == 0x0C && offsetof(TDisplaySidebarButton, y) == 0x10 &&
	offsetof(TDisplaySidebarButton, state) == 0x14 && offsetof(TDisplaySidebarButton, drawnState) == 0x15);
LAYOUT_CHECK(DisplaySidebarButtonWidthsCheck, sizeof(((TDisplaySidebarButton *)0)->images) == 0x0C &&
	sizeof(((TDisplaySidebarButton *)0)->state) == 1 && sizeof(((TDisplaySidebarButton *)0)->drawnState) == 1);

#define kMaxOverlayExplosions 10

struct TDisplayOverlayExplosion {
	s4 x;
	s4 y;
	u4 frame;
	u4 frameTicks;
};
LAYOUT_CHECK(DisplayOverlayExplosionLayoutCheck, sizeof(TDisplayOverlayExplosion) == 0x10 &&
	offsetof(TDisplayOverlayExplosion, frame) == 8 && offsetof(TDisplayOverlayExplosion, frameTicks) == 0x0C);

enum ePlayerCheatReportFlag {
	CHEATREPORTFLAGS_SHROUDOFF = 0x01,
	CHEATREPORTFLAGS_INSTANTBUILD = 0x02,
	CHEATREPORTFLAGS_FREECASH = 0x04
};

extern s4 gGameState;
extern s4 gGameTicks;
extern u4 gDirectPlayEnumCount;
extern struct _GUID gDirectPlayFoundGuid;
extern struct _GUID *gDirectPlayCurrentGuid;
extern u2 gScreenShakes;
extern s2 gScreenShakeOffset;
extern s4 gRequestedMouseCursorId;
extern s2 gColorYellow16;
extern s2 gColorBlack16;
extern u1 gColorYellow8;
extern u1 gColorBlack8;
extern s4 gUnitTooltipTextIDs[60];
extern s4 gBuildingTooltipTextIDs[100];
extern s4 gUnrevealedTooltipTextID;
extern s4 gNeutralUnitTooltipTextID;
extern s4 gEnemyUnitTooltipTextID;
extern s4 gNeutralBuildingTooltipTextID;
extern s4 gEnemyBuildingTooltipTextID;
extern struct tagRGBQUAD gTooltipColor;
extern struct tagRGBQUAD gTerrainTooltipColor;
extern bf gLostSomePlayers;
extern TImage *gBackBuf;
extern bf gModelLatencyFailed;
extern bf gGameCDCheck;
extern u1 gNextConnectedSide;
extern bf gMainEventsBlocked;
extern bf gMainMissionResolved;
extern bf gMissionFailed;
extern bf gLoadSavedGame;
extern ch gMainSaveGameName[100];
extern s4 gMainEndDelay;
extern u1 gMainGroupKeyLatches[10];
extern bf gMainDebugTiles;
extern u4 gMainPulseTimestampDelay;
extern bf gMainAIProcessing;
extern bf gShroudEnabled;
extern u1 gFontIndex;
extern u1 gColorDarkGreen8;
extern s2 gColorTan16;
extern u1 gColorDarkRed8;
extern TDisplaySidebarButton gSidebarButtons[eSidebarButtonCount];
extern TDisplayTacticalData gTacticalData;
extern s2 gColorLightBlue16;
extern TDisplayOverlayExplosion gOverlayExplosions[kMaxOverlayExplosions];
extern u2 gRadarNotDriveOnColor16;
extern u1 gColorLightBlue8;
extern s2 gColorDarkRed16;
extern u1 gColorTan8;
extern u2 gRadarDriveOnColor16;
extern ch gMissionAttribFileName[200];
extern s2 gColorDarkGreen16;
extern s2 gColorMutedGreen16;
extern u1 gColorMutedGreen8;
extern ch gMissionBloxFileName[200];
extern u1 gColorBlueGrey8;
extern u1 gFontPalIndex1;
extern s4 gMapTileTooltips[800];
extern u2 gRadarSandColor16;
extern u1 gRadarDriveOnColor8;
extern u1 gPlayerCheatReportFlags[];
extern TDisplayTooltipData gTooltipData;
extern TImage *gTooltipScratchImage;
extern u1 gFontPalIndex2;
extern u1 gSideColourIDs[8];
extern s2 gColorBlueGrey16;
extern u1 gColorDarkBlue8;
extern u1 gRadarSpiceColor8;
extern s2 gColorDarkBlue16;
extern u1 gRadarSandColor8;
extern u1 gRadarNotDriveOnColor8;
extern u1 gClosestPalette[256];
extern u2 gRadarSpiceColor16;
extern bf gJumpToWOLLogin;
extern bf gUIBlitRequested;
extern u1 gUIBlitHoldCount;
extern bf gUIMoviePlaying;
extern s4 gLoadFileID;
extern bf gDisplayDebugScores;
extern ch gModelChatMessageBuffer[200];
extern u4 gModelChatMessageTicks;
extern u2 gModelSyncRandomValue;
extern bf gForceModelProcessing;
extern bf gGameLoopActive;

LAYOUT_CHECK(MainRequestedCursorDwordCheck, sizeof(gRequestedMouseCursorId) == 4);

s4 CompareGuid(const void *left, const void *right);
bf CreateDirectPlay(const ch *sessionName, struct _GUID *currentGuid, struct _GUID *foundGuid);
void InitInput(void);
void BriefingLoop(void);
bf IsBuildingWithBehaviorBuilt(u1 side, u1 behavior);
u4 GetProductionRateModifier(u1 side);
u4 GetCostModifier(u1 side);
u4 GetUnitProductionRate(u1 type, u1 side);
u4 GetBuildingProductionRate(u4 side);
u4 GetUnitCost(s4 type, u1 side);
u4 GetBuildingCost(s4 type, s4 costIndex, u1 side);
TBuilding *FindUnitArrivalBuilding(u1 type, u1 side, u1 *entryX, u1 *entryY, u1 *exitX, u1 *exitY, bf checkEntry);
bf HandleSidebarButton(s4 index, bf pressedDown);
bf CanUnitBeBuilt(u1 side, u1 type, bf special);
bf CanBuildingBeUpgraded(u1 side, s4 group);
bf CanDeployHere(s4 x, s4 y);
bf CanChoosePrimaryBuilding(s4 type);
bf HasPendingUnitDeliveries(u1 side);
void HandleGameLoopEvents(void);
void DoScreenShake(void);
void UpdateSpecialUnitProduction(void);
bf HasUpgradeableBuildingIcon(u1 side);
void DoIconBuild(void);
void SetModelLatency(void);
void InitOrder(void);
void WaitForPlayers(void);
u4 Random(const ch *file = __FILE__, s4 line = __LINE__);
void InitOverlayExplosions(void);
void GameCallback(bf all);
void CreateStartingUnits(u1 side, u1 house, u1 techLevel, u1 unitCount, tagPOINT location);
void GameLoop(void);
void LoadResources(void);
void DoRepairs(void);
void DoPower(void);
void DoCash(void);
void DoUpdates(void);
void LoadColors(void);
void InitDirectionTables(void);
void AssignSelectedUnitGroup(u1 group);
void SellBuildingImmediately(TBuilding *building, u2 index, TSide *side);
void BuildingSetPrimary(u1 side, u2 index);
void HandleTooltips(void);
void SetMouseCursor(s4 cursor);
void RestartGame(void);
void RevealMap(void);
void RecordPlayerDefeat(u1 side);
void RecordDefeatedPlayers(void);
void ClearScreen(void);
void DrawDrawOfferStatus(TImage *image);

#endif
