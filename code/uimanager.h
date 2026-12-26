/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_UIMANAGER_H
#define DUNE_UIMANAGER_H

#include "always.h"

#include <stdio.h>

class CAnimation;
class CButton;
class CCheckBox;
class CEditBox;
class CGroupBox;
class CInterface;
class CListBox;
class CTextBox;
class CToggleButton;
class CUIObject;
class CValueBar;
struct TImage;

struct TSampleTableEntry {
	ch *id;
	ch *file;
	s4 rateLimitTick;
};
LAYOUT_CHECK(sSampleTableEntryLayoutCheck, sizeof(TSampleTableEntry) == 0xC &&
	offsetof(TSampleTableEntry, file) == 0x4 && offsetof(TSampleTableEntry, rateLimitTick) == 0x8);

struct TColourTableEntry {
	ch *id;
	RGBQUAD colour;
};
LAYOUT_CHECK(sColorTableEntryLayoutCheck, sizeof(TColourTableEntry) == 8 &&
	offsetof(TColourTableEntry, colour) == 0x4 && sizeof(((TColourTableEntry *)0)->colour) == 4);

enum eUIMenuFadeMode {
	eUIMenuFadeReveal = 0,
	eUIMenuFadeDarken = 1,
	eUIMenuFadeTween = 2,
	eUIMenuFadeSkip = 3
};

struct TMenuTableEntry {
	ch *id;
	ch *file;
	s4 enteringFade;
	s4 leavingFade;
};
LAYOUT_CHECK(sMenuTableEntryLayoutCheck, sizeof(TMenuTableEntry) == 0x10 && offsetof(TMenuTableEntry, file) == 0x4 &&
	offsetof(TMenuTableEntry, enteringFade) == 0x8 && offsetof(TMenuTableEntry, leavingFade) == 0xC);

#define kMaxMultiStateBoxStates 10

enum eUIReplacementMode {
	eUIReplacementInactive = 0,
	eUIReplacementActive = 1
};

#define kPlayerColourCount 8
#define kDefaultNetUnitCount 6
#define kDefaultNetTechLevel 7
#define kDefaultNetStartingCredits 4000
#define kMenuTrackFilenameBytes 15
#define kDirectLinkPlayers 2
#define kUITextLineBreak ((ch)0xAC)
#define kInterfaceCanvasWidth 640
#define kInterfaceCanvasHeight 400

class CUIManager
{
public:
	s1 GetValueS1MaxInit(const ch *name);
	s2 GetValueS2MaxInit(const ch *name);
	s4 GetValueS4MaxInit(const ch *name);
	u1 GetValueU1MaxInit(const ch *name);
	u2 GetValueU2MaxInit(const ch *name);
	u4 GetValueU4MaxInit(const ch *name);
	s4 GetValueECInit(const ch *name);
	ch *GetStringInit(const ch *name);

	CUIManager(void);

	void ReadConfig(void);
	static void LoadBinaryUIData(void);
	static void ConvertToBinaryUIData(void);

	~CUIManager(void);

	void WriteConfig(void);

	void OnMouseLeftDoubleClick(POINT pt);
	void OnMouseRightDoubleClick(POINT pt);
	void OnMouseMove(POINT pt);
	void OnMouseLeftUp(POINT pt);
	void OnMouseLeftDown(POINT pt);
	void OnMouseRightUp(POINT pt);
	void OnChar(u4 key);
	void OnKeyDown(u4 key);

	u4 DoUI(TImage *image, bf all);
	bf DrawFade(TImage *image);
	void BlendFade(TImage *fadeSource, TImage *fadeTarget, TImage *image, u1 phase);
	void DarkenFade(TImage *source, TImage *image, u1 phase);
	void RevealFade(TImage *source, TImage *image, u1 phase);
	bf ConnectToWWChat(void);
	void JumpIfSelected(const ch *name, const ch *menu);
	void QueueMenu(s4 command, const ch *menu, const ch *message);
	void AddStringInList(CEditBox *edit, const ch *name);
	void AddStringInList(CButton *button, const ch *name);
	CInterface *FindMenu(const ch *name);
	CButton *FindButton(const ch *name, CInterface *menu);
	CGroupBox *FindGroupBox(const ch *name, CInterface *menu);
	CListBox *FindListBox(const ch *name, CInterface *menu);
	CCheckBox *FindCheckBox(const ch *name, CInterface *menu);
	CEditBox *FindEditBox(const ch *name, CInterface *menu);
	CTextBox *FindTextBox(const ch *name, CInterface *menu);
	CValueBar *FindValueBar(const ch *name, CInterface *menu);
	CAnimation *FindAnimation(const ch *name, CInterface *menu);
	void EnterText(CUIObject *object, ch *string);
	void PlayMissionStateSound(const ch *name);

	void CreateBackImages(void);
	void DestroyBackImages(void);
	void DoPendingMenu(void);
	void ReplaceWithOne(const ch *name, TImage *image);
	void RemoveObject(CUIObject *object);
	void QuitAndJumpToMenu(void);
	void BackTo(u1 index, bf enterLobby);
	void RemoveMenu(void);
	void BackToAndJumpTo(const ch *name);
	void RedrawMenu(TImage *image);
	void SetCurrentInterface(u1 index);
	void SetReplacementMode(s4 mode);
	void Back(s4 command, const ch *menu, const ch *message);
	void UnCheck(const ch *name, s4 checkedState);
	void RemoveStringInList(const ch *name);
	void SetStringInTextBox(const ch *name, ch *text);
	void SetIfOn(const ch *name, const ch *value, s4 on);
	void SetIfOff(const ch *name, const ch *value, s4 on);
	void SetOnIf(CUIObject *object, const ch *name, const ch *value);
	void SetOffIf(CUIObject *object, const ch *name, const ch *value);
	void ResetDDraw(void);
	void ReloadImages(void);
	void SetAnimationState(const ch *name, const ch *state);
	void OnMouseUp(void);
	void UpdateListboxes(CListBox *list);
	void ParseEndCommands(CUIObject *except);
	void RefreshObjects(s4 all);
	void UICheckSaveGame(const ch *listName, const ch *editName);
	void UISaveGame(const ch *listName, const ch *editName, bf backTwo);
	void LoadMission(const ch *name);
	void UILoadGame(const ch *name);
	void GetGameSaves(CListBox *list);
	void ParseEditBox(const ch *name);
	void CopyToEditBox(const ch *name, CListBox *list, const ch *delimiter, const ch *mode);
	void CopyUserToEditBoxes(CListBox *list, const ch *name, const ch *secondName);
	void DeleteGame(const ch *name);
	void LoadSavedGame(const ch *name);
	void StopCDTrack(s4 unused);
	void PlayCDTrack(const ch *name);
	ch *GetMusicName(s4 index);
	void GetCDTracks(CListBox *list);
	void GetToggleStatus(const ch *name, const ch *value, CToggleButton *button);
	void ResetToggleButton(const ch *name);
	void LoadGfxIfValueU1Is(CUIObject *object, const ch *imageName, const ch *name, const ch *value);
	void LoadColourInformation();
	void LoadTextInformation();
	void LoadMenuInformation();
	void LoadSampleInformation();
	void LoadCampaignInformation();
	void LoadPhoneInfo(CListBox *list);
	void SavePhoneInfo(const ch *name);
	void LoadUserNames(CListBox *list);
	void SaveUserNames(void);
	void StoreUserNames(void);
	void RemoveUserName();
	void AddPhoneToList(const ch *firstName, const ch *secondName, const ch *listName);
	void SavePhoneNumbers(const ch *firstName, const ch *secondName, const ch *listName);
	void DeleteEntry(const ch *name);
	ch SetNetworkType(void);
	bf NetCanUseName(s4 groupID);
	void EnterLobby(void);
	void BreakFromLobby(void);
	void BreakFromSession(void);
	void StartGame(void);
	u1 GetNetPlayerCount(s4 groupID);
	ch *GetNetHostMemberName(s4 groupID);
	void GetMapList(CListBox *list);
	void GetLobbyList(CListBox *list, ch *name, CInterface *menu);
	void StartSession(void);
	void JoinSession(CUIObject *object, const ch *name);
	void ReEnterLobby(void);
	void RefreshLobbyList(CUIObject *object, const ch *name);
	void SendInGameMsgTo(s4 destination);
	void SendMsgToAll(CUIObject *object, const ch *name);
	void JoinSessionDbl(CUIObject *object, const ch *command, const ch *name);
	void RefreshChatList(CUIObject *object);
	void RefreshValueS1(CUIObject *object, const ch *name);
	void RefreshValueS2(CUIObject *object, const ch *name);
	void RefreshValueS4(CUIObject *object, const ch *name);
	void RefreshValueU1(CUIObject *object, const ch *name);
	void RefreshValueU2(CUIObject *object, const ch *name);
	void RefreshValueU4(CUIObject *object, const ch *name);
	void RefreshValueBF(CUIObject *object, const ch *name);
	void SetValueS1AtEnd(const ch *name, s1 value);
	void SetValueS2AtEnd(const ch *name, s2 value);
	void SetValueS4AtEnd(const ch *name, s4 value);
	void SetValueU1AtEnd(const ch *name, u1 value);
	void SetValueU2AtEnd(const ch *name, u2 value);
	void SetValueU4AtEnd(const ch *name, s4 value);
	void SetValueBFAtEnd(const ch *name, CUIObject *object);
	void SetStringAtEnd(const ch *name, const ch *value);
	void SetValueS1To(const ch *name, const ch *value);
	void SetValueS2To(const ch *name, const ch *value);
	void SetValueS4To(const ch *name, const ch *value);
	void SetValueU1To(const ch *name, const ch *value);
	void SetValueU2To(const ch *name, const ch *value);
	void SetValueU4To(const ch *name, const ch *value);
	void SetValueBFTo(const ch *name, const ch *value);
	void SetValueECTo(const ch *name, const ch *value);
	void SetStringTo(const ch *name, const ch *value);
	void SetFromUIValueS1To(const ch *name, CUIObject *object);
	void SetFromUIValueS2To(const ch *name, CUIObject *object);
	void SetFromUIValueS4To(const ch *name, CUIObject *object);
	void SetFromUIValueU1To(const ch *name, CUIObject *object);
	void SetFromUIValueU2To(const ch *name, CUIObject *object);
	void SetFromUIValueU4To(const ch *name, CUIObject *object);
	void SetFromUIValueBFTo(const ch *name, CUIObject *object);
	void SetFromUIValueECTo(const ch *name, CUIObject *object);
	void SetFromUIStringTo(const ch *name, CUIObject *object);
	void SetValueS1SpecialFrom(const ch *name, const ch *value);
	void SetValueS1Special(const ch *name, s1 value);
	void SetValueS2SpecialFrom(const ch *name, const ch *value);
	void SetValueS2Special(const ch *name, s2 value);
	void SetValueS4SpecialFrom(const ch *name, const ch *value);
	void SetValueS4Special(const ch *name, s4 value);
	void SetValueU1SpecialFrom(const ch *name, const ch *value);
	void SetValueU1Special(const ch *name, u1 value);
	void SetValueU2SpecialFrom(const ch *name, const ch *value);
	void SetValueU2Special(const ch *name, u2 value);
	void SetValueU4SpecialFrom(const ch *name, const ch *value);
	void SetValueU4Special(const ch *name, u4 value);
	void SetValueBFSpecialFrom(const ch *name, const ch *value);
	void SetValueBFSpecial(const ch *name, const ch *value);
	void SetStringSpecial(const ch *name, const ch *value);
	void SetStringSpecialFrom(const ch *name, const ch *value);
	bf CheckIfValueS1(CUIObject *object, const ch *name, const ch *value);
	bf CheckIfValueS2(CUIObject *object, const ch *name, const ch *value);
	bf CheckIfValueS4(CUIObject *object, const ch *name, const ch *value);
	bf CheckIfValueU1(CUIObject *object, const ch *name, const ch *value);
	bf CheckIfValueU2(CUIObject *object, const ch *name, const ch *value);
	bf CheckIfValueU4(CUIObject *object, const ch *name, const ch *value);
	bf CheckIfValueBF(CUIObject *object, const ch *name, const ch *value);
	bf CheckIfValueEC(CUIObject *object, const ch *name, const ch *value);

	void GetStringIfValueS1Init(CUIObject *object, const ch *name, const ch *value, ch *string);

	void GetStringIfValueS2Init(CUIObject *object, const ch *name, const ch *value, ch *string);

	void GetStringIfValueS4Init(CUIObject *object, const ch *name, const ch *value, ch *string);

	void GetStringIfValueU1Init(CUIObject *object, const ch *name, const ch *value, ch *string);

	void GetStringIfValueU2Init(CUIObject *object, const ch *name, const ch *value, ch *string);

	void GetStringIfValueU4Init(CUIObject *object, const ch *name, const ch *value, ch *string);

	void GetStringIfValueBFInit(CUIObject *object, const ch *name, const ch *value, ch *string);

	void GetStringIfValueECInit(CUIObject *object, const ch *name, const ch *value, ch *string);

	void SetLanguageTo(const ch *language);

	static void SaveBinaryUIData(void);

	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetFadeRect(s4 left, s4 top, s4 right, s4 bottom)
	{
		if (fMenuFadeMode == eUIMenuFadeReveal || fMenuFadeMode == eUIMenuFadeDarken) SetRect(&fFadeRect, 0, 0, kInterfaceCanvasWidth, kInterfaceCanvasHeight);
		else SetRect(&fFadeRect, left, top, right, bottom);
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfFadePhase(u1 value) { fFadePhase = value; }

public:
	CInterface *fMenus[20];
	u1 fUnknown0050; // Set to 0 at start; never read.
	u1 fCurrentMenu;
	s4 fPendingCommand;
	ch fPendingMenuName[60];
	ch fPendingMessage[124];
	s4 fReplacementMode;
	TImage *fFadeSourceImage;
	TImage *fFadeTargetImage;
	u1 fFadePhase;
	bf fInputBlocked;
	s4 fMenuFadeMode;
	RECT fFadeRect;
	bf fRevealFadeStarted;
	bf fDarkenFadeStarted;
	bf fFadeEntering;
	u4 fFadeIntervalMilliseconds;
	DWORD fLastFadeTick;
	u1 fUnknown0140[0xC]; // Never read or written.
};
LAYOUT_CHECK(CUIManagerWindowTailCheck, offsetof(CUIManager, fFadeSourceImage) == 0x114 && offsetof(CUIManager, fFadeTargetImage) == 0x118 &&
	offsetof(CUIManager, fRevealFadeStarted) == 0x134 && offsetof(CUIManager, fDarkenFadeStarted) == 0x135 &&
	offsetof(CUIManager, fReplacementMode) == 0x110 && sizeof(((CUIManager *)0)->fReplacementMode) == 4 &&
	offsetof(CUIManager, fFadePhase) == 0x11C && sizeof(((CUIManager *)0)->fFadePhase) == 1 &&
	offsetof(CUIManager, fInputBlocked) == 0x11D && sizeof(((CUIManager *)0)->fInputBlocked) == 1 &&
	offsetof(CUIManager, fMenuFadeMode) == 0x120 && sizeof(((CUIManager *)0)->fMenuFadeMode) == 4 &&
	offsetof(CUIManager, fFadeRect) == 0x124 && sizeof(((CUIManager *)0)->fFadeRect) == 16 &&
	offsetof(CUIManager, fFadeEntering) == 0x136 && sizeof(((CUIManager *)0)->fFadeEntering) == 1 &&
	offsetof(CUIManager, fFadeIntervalMilliseconds) == 0x138 && offsetof(CUIManager, fLastFadeTick) == 0x13C &&
	sizeof(CUIManager) == 0x14C);

struct TCampaignRecord {
	u1 region1;
	u1 region2;
	ch mission1[5];
	ch mission2[5];
	s4 direction1;
	s4 direction2;
	POINT point1;
	POINT point2;
	u1 regionChanges[3][3];
	float scoreMultiplier;
	s4 houseOrder[3];
	ch houseAudio[3][60];
	/// #BUG GetStringFromLine copies the music token without checking the destination size.
	ch musicName[12];
	s4 enemy;
};
LAYOUT_CHECK(CampaignRecordLayoutCheck, sizeof(TCampaignRecord) == 0x104 && offsetof(TCampaignRecord, enemy) == 0x100 &&
	offsetof(TCampaignRecord, region1) == 0x0 && offsetof(TCampaignRecord, region2) == 0x1 && offsetof(TCampaignRecord, mission1) == 0x2 &&
	offsetof(TCampaignRecord, mission2) == 0x7 && offsetof(TCampaignRecord, direction1) == 0xC && offsetof(TCampaignRecord, direction2) == 0x10 &&
	offsetof(TCampaignRecord, point1) == 0x14 && offsetof(TCampaignRecord, point2) == 0x1C &&
	offsetof(TCampaignRecord, regionChanges) == 0x24 && sizeof(((TCampaignRecord *)0)->regionChanges) == 9 &&
	offsetof(TCampaignRecord, scoreMultiplier) == 0x30 && offsetof(TCampaignRecord, houseOrder) == 0x34 &&
	offsetof(TCampaignRecord, houseAudio) == 0x40 && offsetof(TCampaignRecord, musicName) == 0xF4);

struct TUIAllocationRecord {
	void *allocation;
};

struct TScoreData
{
	bf active;
	u1 house;
	u1 diplomacy;
	u4 unitsLost;
	u4 buildingsLost;
	u4 harvested;
	u4 unitsKilled;
	u4 buildingsDestroyed;
	u4 unitsBuilt;
	u4 buildingsBuilt;
	s4 unitCasualties;
	s4 buildingCasualties;
	s4 spiceHarvested;
	s4 displayedUnitCasualties;
	s4 displayedBuildingCasualties;
	s4 displayedSpiceHarvested;
	u4 totalScore;
};
LAYOUT_CHECK(ScoreDataSizeCheck, sizeof(TScoreData) == 0x3C);
LAYOUT_CHECK(ScoreDataByteOffsetsCheck, offsetof(TScoreData, active) == 0x00 && offsetof(TScoreData, house) == 0x01 &&
	offsetof(TScoreData, diplomacy) == 0x02);
LAYOUT_CHECK(ScoreDataCountersOffsetCheck, offsetof(TScoreData, unitsLost) == 0x04 &&
	offsetof(TScoreData, buildingsLost) == 0x08 && offsetof(TScoreData, harvested) == 0x0C &&
	offsetof(TScoreData, unitsKilled) == 0x10 && offsetof(TScoreData, buildingsDestroyed) == 0x14 &&
	offsetof(TScoreData, unitsBuilt) == 0x18 && offsetof(TScoreData, buildingsBuilt) == 0x1C);
LAYOUT_CHECK(ScoreDataComponentsOffsetCheck, offsetof(TScoreData, unitCasualties) == 0x20 &&
	offsetof(TScoreData, buildingCasualties) == 0x24 && offsetof(TScoreData, spiceHarvested) == 0x28 &&
	offsetof(TScoreData, displayedUnitCasualties) == 0x2C && offsetof(TScoreData, displayedBuildingCasualties) == 0x30 &&
	offsetof(TScoreData, displayedSpiceHarvested) == 0x34 && offsetof(TScoreData, totalScore) == 0x38);

struct TUITextTableEntry {
	ch *id;
	ch *text;
};
LAYOUT_CHECK(sTextTableEntryLayoutCheck, sizeof(TUITextTableEntry) == 8 && offsetof(TUITextTableEntry, text) == 0x4);

extern ch gWigNetError[400];
extern bf gStorePassword;
extern bf gSpawnedGame;
extern bf gCDState;
extern TSampleTableEntry **gSampleTable;
extern TColourTableEntry **gColourTable;
extern u4 gColourTableCount;
extern TMenuTableEntry **gMenuTable;
extern u4 gMenuTableCount;
extern ch gNetMap[100];
extern ch gNetMapDesc[200];
extern ch gNetIPAddress[100];
extern ch gNetModemPhone[100];
extern bf gUIFirstTime;
extern s4 gUINetColours[kPlayerColourCount];
extern bf gMusicFound;
extern bf gUIMouseOutsideMenu;
extern CUIManager *gUIMgr;
extern TCampaignRecord gCampaignTable[3][10];
extern u4 gBinaryStringsRemaining;
extern ch gSendingToPlayer[100];
extern ch gSendingPageToPlayer[100];
extern DWORD gLastMainMenuTick;
extern DWORD gCurrentMainMenuTick;
extern bf gINetLobbyPending;
extern u1 gINetLobbyCountdown;
extern bf gUseCampaignSelection;
extern TUIAllocationRecord **gUIAllocationRecords;
extern u4 gUIAllocationRecordCount;
extern ch gUITooltipKey[100];
extern DWORD gUITooltipTick;
/// #BUG Out-of-range indices are not clamped.
extern TImage *gUIHandicapIcons[3];
extern bf gCallerIDModem;
extern bf gCallerIDOn;
extern u1 gUICallerIDUnknown00797B78;
/// #BUG Writes into these strings are unbounded.
extern ch gUIMusicName[60];
extern ch gUIMenuMusicName[kMenuTrackFilenameBytes];
extern bf gUIMovieFullscreenRedraw;
extern bf gForceNoCD;
extern u1 gNetPlayerSideCopy;
extern u1 gUISettingsAcceptCount;
extern ch gUIMemberNameBuffer[200];
extern bf gUICDVolumeCheckEnabled;
extern u1 **gUICDStopFlagPointer;
extern bf gCancelConnect;
extern bf gGotWinTimerMessage;
extern ch gMissionCurrentMusicName[10];
extern u1 gDeadOrder[8];
extern TScoreData gScoreData[];
extern bf gGameStateIsSaveOrLoad;
extern bf gDisconnectingWOL;
extern u1 gHasLeftGame;
extern bf gAITakeoverInNetworkGame;
extern bf gDoLeaveCheck;
extern s4 gLeaveCheckStartTick;
extern bf gGameRequest;
extern bf gMainTimeoutClosed;
extern u4 gMainMessageRecipient;
extern bf gRestartGame;
extern s4 gGameType;
extern u1 gDeadOrderCount;
extern u1 gColourMaskBytes[3];
extern ch gLastUIError[100];
extern TUITextTableEntry **gTextTable;
extern u4 gTextTableCount;
extern u4 gSampleTableCount;

void SetMouseState(bf state);
bf GetMouseState(void);
void CreateWigNet(void);
void DestroyWigNet(bf finalCleanup);
u4 ReadBinaryString(ch *buffer, FILE *file, bf allocate);
bf DoCDCheck(void);
bf CheckCD(bf delay);

#endif
