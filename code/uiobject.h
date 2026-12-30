/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_UIOBJECT_H
#define DUNE_UIOBJECT_H

#include "always.h"
#include "error.h"
#include "uimanager.h"

#include <stdio.h>

#define kUICommandStringBytes 60
#define kMaxObjectCommands 10

class CButton;
class CInterface;
struct TImage;
struct TWignetNetMessage;

enum eMultiplayerConnectState {
	eMultiplayerConnectHost = 0,
	eMultiplayerConnectClient = 1,
	eMultiplayerConnectWaiting = 2
};

enum eUICommandID {
	eUICommandSetLanguageTo = 0,
	eUICommandRetryCDInDrive = 1,
	eUICommandNoCDSoQuit = 2,
	eUICommandCheckForCD = 3,
	eUICommandInsertCD = 4,
	eUICommandLeftGame = 5,
	eUICommandAbortGame = 6,
	eUICommandRemoveUserName = 7,
	eUICommandQueryRemoveUserName = 8,
	eUICommandDune2000CdCheck = 9,
	eUICommandDisplayNetMessage = 10,
	eUICommandSetEditFocus = 11,
	eUICommandDisableThis = 12,
	eUICommandRedrawEachTime = 13,
	eUICommandGrabBgdEachTime = 14,
	eUICommandEnterText = 15,
	eUICommandAddStringInList = 16,
	eUICommandRemoveStringInList = 17,
	eUICommandSetStringInTextBox = 18,
	eUICommandSetIfOn = 19,
	eUICommandSetIfOff = 20,
	eUICommandSetOnIf = 21,
	eUICommandSetOffIf = 22,
	eUICommandResetDDraw = 23,
	eUICommandSetAnimationState = 24,
	eUICommandJumpIfSelected = 25,
	eUICommandGetComPorts = 26,
	eUICommandCreateProcess = 27,
	eUICommandJoinFindGame = 28,
	eUICommandEditBoxEmpty = 29,
	eUICommandForceButtonDown = 30,
	eUICommandAddPhoneToList = 31,
	eUICommandDeleteEntry = 32,
	eUICommandLoadPhoneInfo = 33,
	eUICommandSavePhoneInfo = 34,
	eUICommandSavePhoneNumbers = 35,
	eUICommandLoadUserNames = 36,
	eUICommandSaveUserNames = 37,
	eUICommandStoreUserNames = 38,
	eUICommandGetMapList = 39,
	eUICommandGetMapFromList = 40,
	eUICommandStaySelected = 41,
	eUICommandStaySelectedSpecial = 42,
	eUICommandWigNetError = 43,
	eUICommandStartRegisterProg = 44,
	eUICommandConnectToWWChat = 45,
	eUICommandEnterLobby = 46,
	eUICommandStartGame = 47,
	eUICommandGetLobbyList = 48,
	eUICommandRefreshLobbyList = 49,
	eUICommandStartSession = 50,
	eUICommandJoinSession = 51,
	eUICommandJoinSessionDbl = 52,
	eUICommandReEnterLobby = 53,
	eUICommandBreakFromSession = 54,
	eUICommandBreakFromLobby = 55,
	eUICommandEnterWWChat = 56,
	eUICommandLeaveWWChat = 57,
	eUICommandBanUser = 58,
	eUICommandCreateWigNet = 59,
	eUICommandDestroyWigNet = 60,
	eUICommandCloseSession = 61,
	eUICommandReturnPageMessage = 62,
	eUICommandLaunchDune2KLadder = 63,
	eUICommandLaunchGameBrowse = 64,
	eUICommandLaunchChatHelp = 65,
	eUICommandCancelDownload = 66,
	eUICommandAbortDownload = 67,
	eUICommandStartDownload = 68,
	eUICommandDownloadFinished = 69,
	eUICommandCopyUserToEditBoxes = 70,
	eUICommandJoinINetChannel = 71,
	eUICommandJoinPrivateGame = 72,
	eUICommandCreateGameChannel = 73,
	eUICommandCreateChatChannel = 74,
	eUICommandCreateNewChannel = 75,
	eUICommandLeaveINetChannel = 76,
	eUICommandRequestChatChannels = 77,
	eUICommandRequestGameChannels = 78,
	eUICommandRequestUserKick = 79,
	eUICommandRequestGameStart = 80,
	eUICommandRequestUserSquelch = 81,
	eUICommandRequestFindUser = 82,
	eUICommandRequestPageUser = 83,
	eUICommandRefreshINetUserList = 84,
	eUICommandRefreshINetChannelList = 85,
	eUICommandRefreshINetLobbyList = 86,
	eUICommandSendINetMsgToAll = 87,
	eUICommandJumpToChannelScreen = 88,

	eUICommandAlterHandicap = 89,
	eUICommandBackView = 90,
	eUICommandHomeView = 91,
	eUICommandSendGameOptions = 92,
	eUICommandPreviousMission = 93,
	eUICommandNextMission = 94,
	eUICommandSendInGameMsgTo = 95,
	eUICommandSendMsgToAll = 96,
	eUICommandSendUIMsgToAll = 97,
	eUICommandRefreshChatList = 98,
	eUICommandRefreshValueS1 = 99,
	eUICommandRefreshValueS2 = 100,
	eUICommandRefreshValueS4 = 101,
	eUICommandRefreshValueU1 = 102,
	eUICommandRefreshValueU2 = 103,
	eUICommandRefreshValueU4 = 104,
	eUICommandRefreshValueBF = 105,
	eUICommandRefreshValueCH = 106,
	eUICommandGetValueU1MaxInit = 107,
	eUICommandGetValueU2MaxInit = 108,
	eUICommandGetValueU4MaxInit = 109,
	eUICommandGetValueS1MaxInit = 110,
	eUICommandGetValueS2MaxInit = 111,
	eUICommandGetValueS4MaxInit = 112,
	eUICommandGetValueS1Init = 113,
	eUICommandGetValueS2Init = 114,
	eUICommandGetValueS4Init = 115,
	eUICommandGetValueU1Init = 116,
	eUICommandGetValueU2Init = 117,
	eUICommandGetValueU4Init = 118,
	eUICommandGetValueBFInit = 119,
	eUICommandGetValueECInit = 120,
	eUICommandGetStringInit = 121,
	eUICommandCheckIfValueS1Init = 122,
	eUICommandCheckIfValueS2Init = 123,
	eUICommandCheckIfValueS4Init = 124,
	eUICommandCheckIfValueU1Init = 125,
	eUICommandCheckIfValueU2Init = 126,
	eUICommandCheckIfValueU4Init = 127,
	eUICommandCheckIfValueBFInit = 128,
	eUICommandCheckIfValueECInit = 129,
	eUICommandCheckIfValueS1 = 130,
	eUICommandCheckIfValueS2 = 131,
	eUICommandCheckIfValueS4 = 132,
	eUICommandCheckIfValueU1 = 133,
	eUICommandCheckIfValueU2 = 134,
	eUICommandCheckIfValueU4 = 135,
	eUICommandCheckIfValueBF = 136,
	eUICommandCheckIfValueEC = 137,
	eUICommandUnCheck = 138,
	eUICommandCheck = 139,
	eUICommandGetStringIfValueS1Init = 140,
	eUICommandGetStringIfValueS2Init = 141,
	eUICommandGetStringIfValueS4Init = 142,
	eUICommandGetStringIfValueU1Init = 143,
	eUICommandGetStringIfValueU2Init = 144,
	eUICommandGetStringIfValueU4Init = 145,
	eUICommandGetStringIfValueBFInit = 146,
	eUICommandGetStringIfValueECInit = 147,
	eUICommandSetValueS1AtEnd = 148,
	eUICommandSetValueS2AtEnd = 149,
	eUICommandSetValueS4AtEnd = 150,
	eUICommandSetValueU1AtEnd = 151,
	eUICommandSetValueU2AtEnd = 152,
	eUICommandSetValueU4AtEnd = 153,
	eUICommandSetValueBFAtEnd = 154,
	eUICommandSetStringAtEnd = 155,
	eUICommandSetValueS1Special = 156,
	eUICommandSetValueS1SpecialFrom = 157,
	eUICommandSetValueS2Special = 158,
	eUICommandSetValueS2SpecialFrom = 159,
	eUICommandSetValueS4Special = 160,
	eUICommandSetValueS4SpecialFrom = 161,
	eUICommandSetValueU1Special = 162,
	eUICommandSetValueU1SpecialFrom = 163,
	eUICommandSetValueU2Special = 164,
	eUICommandSetValueU2SpecialFrom = 165,
	eUICommandSetValueU4Special = 166,
	eUICommandSetValueU4SpecialFrom = 167,
	eUICommandSetValueBFSpecial = 168,
	eUICommandSetValueBFSpecialFrom = 169,
	eUICommandSetValueECSpecial = 170,
	eUICommandSetValueECSpecialFrom = 171,
	eUICommandSetStringSpecial = 172,
	eUICommandSetStringSpecialFrom = 173,
	eUICommandSetFromUIStringSpecial = 174,
	eUICommandSetValueS1To = 175,
	eUICommandSetValueS2To = 176,
	eUICommandSetValueS4To = 177,
	eUICommandSetValueU1To = 178,
	eUICommandSetValueU2To = 179,
	eUICommandSetValueU4To = 180,
	eUICommandSetValueBFTo = 181,
	eUICommandSetValueECTo = 182,
	eUICommandSetStringTo = 183,
	eUICommandSetFromUIValueS1To = 184,
	eUICommandSetFromUIValueS2To = 185,
	eUICommandSetFromUIValueS4To = 186,
	eUICommandSetFromUIValueU1To = 187,
	eUICommandSetFromUIValueU2To = 188,
	eUICommandSetFromUIValueU4To = 189,
	eUICommandSetFromUIBFValueTo = 190,
	eUICommandSetFromUIECValueTo = 191,
	eUICommandSetFromUIStringTo = 192,
	eUICommandNoSpaces = 193,
	eUICommandNoLetters = 194,
	eUICommandNoNumbers = 195,
	eUICommandNoOtherChars = 196,
	eUICommandMaxCharacters = 197,
	eUICommandNoHighlight = 198,
	eUICommandEnterActions = 199,
	eUICommandParseEndCommands = 200,
	eUICommandUISaveGame = 201,
	eUICommandUICheckSaveGame = 202,
	eUICommandLoadMission = 203,
	eUICommandUILoadGame = 204,
	eUICommandGetGameSaves = 205,
	eUICommandParseEditBox = 206,
	eUICommandCopyToEditBox = 207,
	eUICommandCopyToEditBoxAll = 208,
	eUICommandDeleteGame = 209,
	eUICommandLoadSavedGame = 210,
	eUICommandPlaySample = 211,
	eUICommandPlayCDTrack = 212,
	eUICommandStopCDTrack = 213,
	eUICommandGetCDTracks = 214,
	eUICommandGetToggleStatus = 215,
	eUICommandResetToggleButton = 216,
	eUICommandLoadGfxIfValueU1Is = 217,
	eUICommandRestartGame = 218,
	eUICommandQuitMenu = 219,
	eUICommandBackMenuAndJumpTo = 220,
	eUICommandBackMenu = 221,
	eUICommandGoBackMenu = 222,
	eUICommandGoBackMenuAndJumpTo = 223,
	eUICommandJumpToMenu = 224,
	eUICommandQuitAndJumpToMenu = 225,
	eUICommandRemoveMenu = 226,
	eUICommandBackTo = 227,
	eUICommandBackToAndJumpTo = 228,
	eUICommandNone = 229
};

class CUIObject
{
public:
	CUIObject(s4 type, const ch * name, s4 x, s4 y, s4 w, s4 h, u1 font);
	~CUIObject(void);

	// NO_OUT_OF_LINE_COUNTERPART
	inline void AddCommand(s4 id, const ch *arg1, const ch *arg2, const ch *arg3)
	{
		if (fCommandCount == ARRAY_SIZE(fCommands)) {
			DebugFatal("CUIObject::AddCommand", "No free slot for another command\n - extend command list size");
		} else {
			fCommands[fCommandCount].id = id;
			/// #BUG An argument of 60 bytes or more overruns its slot.
			strcpy(fCommands[fCommandCount].arg1, arg1);
			strcpy(fCommands[fCommandCount].arg2, arg2);
			strcpy(fCommands[fCommandCount].arg3, arg3);
			fCommandCount++;
		}
	}

	// NO_OUT_OF_LINE_COUNTERPART
	inline void ClearCommands(void)
	{
		for (u2 i = 0; i < fCommandCount; i++) fCommands[i].id = eUICommandNone;
		fCommandCount = 0;
	}

	void SetFont(u1 font);
	void ParseCommands(s4 end);
	void ApplyValue(void);
	void RefreshValues(void);
	void UpdateListboxes(void);
	void ExecuteDoubleClickCommands(void);
	void HandleCommand(s4 id, ch *arg1, ch *arg2, ch *arg3, CInterface *menu);
	s4 IsMouseOverObject(POINT pt);

	s4 NeedsRedrawEachTime(void);

	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfXPos(void) { return fXPos; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfYPos(void) { return fYPos; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfWidth(void) { return fWidth; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfHeight(void) { return fHeight; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfRedrawPending(s4 value) { fRedrawPending = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfType(void) { return fType; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline ch *GetfUniqueName(void) { return fUniqueName; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfXPos(s4 value) { fXPos = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfYPos(s4 value) { fYPos = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfWidth(s4 value) { fWidth = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfHeight(s4 value) { fHeight = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfRedrawPending(void) { return fRedrawPending; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline u1 GetfCommandCount(void) { return fCommandCount; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline u1 GetfFont(void) { return fFont; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline bf GetfDisabled(void) { return fDisabled; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfDisabled(bf value) { fDisabled = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline u1 GetfFontChar0Height(void) { return fFontChar0Height; }

public:
	s4 fType;
	ch *fUniqueName;
	s4 fXPos;
	s4 fYPos;
	s4 fWidth;
	s4 fHeight;
	s4 fRedrawPending;

	struct TCommand {
		s4 id;
		ch arg1[kUICommandStringBytes];
		ch arg2[kUICommandStringBytes];
		ch arg3[kUICommandStringBytes];
		u1 unknown00B8[4]; // Same place as the four flags of TUICommand; never read or written.
	} fCommands[kMaxObjectCommands];
	u1 fCommandCount;
	u1 fFont;
	bf fDisabled;
	bf fRedrawEachTime;
	bf fGrabBgdEachTime;
	u1 fFontChar0Height;
};
LAYOUT_CHECK(CUIObjectCommandTailReviewedCheck,
	offsetof(CUIObject::TCommand, unknown00B8) == 0xB8 && sizeof(((CUIObject::TCommand *)0)->unknown00B8) == 4 && sizeof(CUIObject::TCommand) == 0xBC
	&& offsetof(CUIObject, fRedrawPending) == 0x18 && sizeof(((CUIObject *)0)->fRedrawPending) == 4);
LAYOUT_CHECK(CUIObjectPrefixSizeCheck, sizeof(CUIObject) == 0x77C && offsetof(CUIObject, fRedrawPending) == 0x18 &&
	sizeof(((CUIObject *)0)->fRedrawPending) == 4 && sizeof(CUIObject::TCommand) == 0xBC && offsetof(CUIObject, fCommandCount) == 0x774);

// NO_OUT_OF_LINE_COUNTERPART
inline s4 CUIObject::NeedsRedrawEachTime(void)
{
	if (fRedrawEachTime) return 1;
	else return 0;
}

class CToggleButton : public CUIObject
{
public:
	CToggleButton(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 upText, s4 downText,
		s4 highlightColour, s4 shadowColour, s4 upColour, s4 downColour, s4 fontUpColour, s4 fontDownColour,
		const ch *upImage, const ch *downImage, s4 font);
	~CToggleButton(void);

	void OnMouseMove(POINT pt);
	void OnMouseLeftUp(s4 hovered);
	void Draw(TImage *image, RECT *rect);
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfCurrentState(s4 state)
	{
		if (fCurrentState != state) {
			fCurrentState = state;
			SetfRedrawPending(1);
		}
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfPressed(s4 pressed)
	{
		if (fPressed != pressed) {
			fHovered = 1;
			fPressed = pressed;
			SetfRedrawPending(1);
		}
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfHovered(s4 hovered)
	{
		if (fHovered != hovered) {
			fHovered = hovered;
			SetfRedrawPending(1);
		}
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfCurrentState(void) { return fCurrentState; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfPressed(void) { return fPressed; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline TImage *GetfDownImage(void) { return fDownImage; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfDownImage(TImage *value) { fDownImage = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline ch *GetfUpImageName(void) { return fUpImageName; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline ch *GetfDownImageName(void) { return fDownImageName; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline TImage *GetfUpImage(void) { return fUpImage; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfUpImage(TImage *value) { fUpImage = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void Toggle(void)
	{
		fCurrentState = fCurrentState == 0;
		SetfRedrawPending(1);
	}

public:
	s4 fCurrentState;
	s4 fUpTextID;
	s4 fDownTextID;
	s4 fHighlightColour;
	s4 fShadowColour;
	s4 fUpColour;
	s4 fDownColour;
	s4 fFontUpColour;
	s4 fFontDownColour;
	s4 fPressed;
	s4 fHovered;
	TImage *fDownImage;
	ch *fUpImageName;
	ch *fDownImageName;
	TImage *fUpImage;
};
LAYOUT_CHECK(CToggleButtonReviewedColourLayoutCheck,
	offsetof(CToggleButton, fHighlightColour) == 0x788 && sizeof(((CToggleButton *)0)->fHighlightColour) == 4
	&& offsetof(CToggleButton, fShadowColour) == 0x78C && sizeof(((CToggleButton *)0)->fShadowColour) == 4 && offsetof(CToggleButton, fUpColour) == 0x790
	&& sizeof(((CToggleButton *)0)->fUpColour) == 4 && offsetof(CToggleButton, fDownColour) == 0x794 && sizeof(((CToggleButton *)0)->fDownColour) == 4
	&& offsetof(CToggleButton, fFontUpColour) == 0x798 && sizeof(((CToggleButton *)0)->fFontUpColour) == 4 && offsetof(CToggleButton, fFontDownColour) == 0x79C
	&& sizeof(((CToggleButton *)0)->fFontDownColour) == 4);
LAYOUT_CHECK(CToggleButtonResourceOffsetsCheck, offsetof(CToggleButton, fUpTextID) == 0x780 && offsetof(CToggleButton, fDownTextID) == 0x784 &&
	offsetof(CToggleButton, fDownImage) == 0x7A8 && offsetof(CToggleButton, fUpImageName) == 0x7AC &&
	offsetof(CToggleButton, fDownImageName) == 0x7B0 && offsetof(CToggleButton, fUpImage) == 0x7B4);

class CCheckBox : public CUIObject
{
public:
	CCheckBox(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 borderAndUncheckedTextColour, s4 checkedFillAndTextColour, s4 uncheckedFillColour,
		const ch *checkedImage, const ch *uncheckedImage);
	~CCheckBox(void);

	void OnMouseLeftDown(void);
	void Draw(TImage *image, RECT *rect);
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfCheckedState(s4 state)
	{
		if (fCheckedState != state) {
			fCheckedState = state;
			SetfRedrawPending(1);
		}
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfTextID(s4 textID)
	{
		if (fTextID != textID) {
			fTextID = textID;
			SetfRedrawPending(1);
		}
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline TImage *GetfUnCheckedImage(void) { return fUnCheckedImage; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfUnCheckedImage(TImage *value) { fUnCheckedImage = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline ch *GetfUnCheckedImageName(void) { return fUnCheckedImageName; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline ch *GetfCheckedImageName(void) { return fCheckedImageName; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfCheckedState(void) { return fCheckedState; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline TImage *GetfCheckedImage(void) { return fCheckedImage; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfCheckedImage(TImage *value) { fCheckedImage = value; }

public:
	s4 fBorderAndUncheckedTextColour;
	s4 fCheckedFillAndTextColour;
	s4 fUncheckedFillColour;
	TImage *fUnCheckedImage;
	ch *fUnCheckedImageName;
	ch *fCheckedImageName;
	s4 fCheckedState;
	s4 fTextID;
	TImage *fCheckedImage;
};
LAYOUT_CHECK(BFWidgetStateWidthCheck, offsetof(CCheckBox, fCheckedState) == 0x794 && sizeof(((CCheckBox *)0)->fCheckedState) == 4 &&
	offsetof(CToggleButton, fCurrentState) == 0x77C && sizeof(((CToggleButton *)0)->fCurrentState) == 4);
LAYOUT_CHECK(CCheckBoxReviewedColourLayoutCheck,
	offsetof(CCheckBox, fBorderAndUncheckedTextColour) == 0x77C && sizeof(((CCheckBox *)0)->fBorderAndUncheckedTextColour) == 4
	&& offsetof(CCheckBox, fCheckedFillAndTextColour) == 0x780 && sizeof(((CCheckBox *)0)->fCheckedFillAndTextColour) == 4
	&& offsetof(CCheckBox, fUncheckedFillColour) == 0x784 && sizeof(((CCheckBox *)0)->fUncheckedFillColour) == 4);
LAYOUT_CHECK(CCheckBoxResourceOffsetsCheck, offsetof(CCheckBox, fUnCheckedImage) == 0x788 && offsetof(CCheckBox, fUnCheckedImageName) == 0x78C &&
	offsetof(CCheckBox, fCheckedImageName) == 0x790 && offsetof(CCheckBox, fTextID) == 0x798 && offsetof(CCheckBox, fCheckedImage) == 0x79C);

enum eEditBoxCharacterExclusion {
	EDITBOXEXCLUDEFLAGS_SPACE = 0x01,
	EDITBOXEXCLUDEFLAGS_DIGITS = 0x02,
	EDITBOXEXCLUDEFLAGS_LETTERS = 0x04,
	EDITBOXEXCLUDEFLAGS_PUNCTUATION = 0x08
};

class CEditBox : public CUIObject
{
public:
	CEditBox(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 backgroundColour, s4 borderColour, s4 textColour, s4 focused, s4 font);
	~CEditBox(void);

	void MoveCursorLeft(void);
	void MoveCursorRight(void);
	void Backspace(void);
	void DeleteCharacter(void);
	void InsertCharacter(ch character);
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetText(const ch *text)
	{
		if (text) strcpy(fText, text); else fText[0] = 0;
		SetfCursorPosition(strlen(fText));
		SetfRedrawPending(1);
	}
	void Draw(TImage *image, RECT *rect);
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfFocused(s4 focused)
	{
		if (fFocused != focused) {
			fFocused = focused;
			SetfRedrawPending(1);
			if (focused) SetfCursorPosition(strlen(fText));
		}
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfCursorPosition(u4 position)
	{
		if (fCursorPosition != position) {
			fCursorPosition = position;
			SetfRedrawPending(1);
		}
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline ch *GetfText(void) { return fText; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfFocused(void) { return fFocused; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline u1 GetfExcludedCharacterMask(void) { return fExcludedCharacterMask; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfMaxCharacters(u2 value) { fMaxCharacters = value; }

public:
	ch fText[800];
	u4 fCursorPosition;
	s4 fBorderColour;
	s4 fBackgroundColour;
	s4 fTextColour;
	s4 fFocused;
	u1 fExcludedCharacterMask;
	u2 fMaxCharacters;
	TImage *fBackImage;
};
LAYOUT_CHECK(CEditBoxReviewedColourLayoutCheck,
	offsetof(CEditBox, fBorderColour) == 0xAA0 && sizeof(((CEditBox *)0)->fBorderColour) == 4 && offsetof(CEditBox, fBackgroundColour) == 0xAA4
	&& sizeof(((CEditBox *)0)->fBackgroundColour) == 4 && offsetof(CEditBox, fTextColour) == 0xAA8 && sizeof(((CEditBox *)0)->fTextColour) == 4);
LAYOUT_CHECK(CEditBoxFieldOffsetsCheck, offsetof(CEditBox, fText) == 0x77C && offsetof(CEditBox, fCursorPosition) == 0xA9C &&
	offsetof(CEditBox, fBorderColour) == 0xAA0 && offsetof(CEditBox, fBackgroundColour) == 0xAA4 && offsetof(CEditBox, fTextColour) == 0xAA8 &&
	offsetof(CEditBox, fFocused) == 0xAAC && offsetof(CEditBox, fExcludedCharacterMask) == 0xAB0 &&
	offsetof(CEditBox, fMaxCharacters) == 0xAB2 && offsetof(CEditBox, fBackImage) == 0xAB4);

enum eTextBoxAlignment {
	eTextBoxAlignLeft = 0,
	eTextBoxAlignRight = 1,
	eTextBoxAlignCentre = 2
};

class CTextBox : public CUIObject
{
public:
	CTextBox(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 backgroundColour, s4 lowerEdgeColour,
		s4 upperEdgeColour, s4 textColour, s4 textID, s4 alignment, bf underline, u1 font);
	~CTextBox(void);

	void FreeBackImage(void);
	void Draw(TImage *image, RECT *rect);
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetText(const ch *text)
	{
		fUseCustomText = true;
		strcpy(fText, text);
		SetfRedrawPending(1);
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfText(const ch *text)
	{
		if (strcmp(fText, text)) {
			fUseCustomText = true;
			strcpy(fText, text);
			SetfRedrawPending(1);
		}
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfTextID(s4 textID)
	{
		if (fTextID != textID) {
			fUseCustomText = false;
			fTextID = textID;
			SetfRedrawPending(1);
		}
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfBackgroundColour(void) { return fBackgroundColour; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfBackgroundColour(s4 value) { fBackgroundColour = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfLowerEdgeColour(s4 value) { fLowerEdgeColour = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfUpperEdgeColour(s4 value) { fUpperEdgeColour = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfAlignment(s4 value) { fAlignment = value; }

public:
	s4 fBackgroundColour;
	s4 fLowerEdgeColour;
	s4 fUpperEdgeColour;
	s4 fTextColour;
	s4 fTextID;
	ch fText[200];
	bf fUseCustomText;
	s4 fAlignment;
	TImage *fBackImage;
	bf fUnderline;
};
LAYOUT_CHECK(CTextBoxReviewedColourLayoutCheck,
	offsetof(CTextBox, fBackgroundColour) == 0x77C && sizeof(((CTextBox *)0)->fBackgroundColour) == 4 && offsetof(CTextBox, fLowerEdgeColour) == 0x780
	&& sizeof(((CTextBox *)0)->fLowerEdgeColour) == 4 && offsetof(CTextBox, fUpperEdgeColour) == 0x784 && sizeof(((CTextBox *)0)->fUpperEdgeColour) == 4
	&& offsetof(CTextBox, fTextColour) == 0x788 && sizeof(((CTextBox *)0)->fTextColour) == 4);
LAYOUT_CHECK(CTextBoxTextOffsetsCheck, offsetof(CTextBox, fTextID) == 0x78C && offsetof(CTextBox, fText) == 0x790 &&
	offsetof(CTextBox, fUseCustomText) == 0x858 && offsetof(CTextBox, fAlignment) == 0x85C &&
	offsetof(CTextBox, fBackImage) == 0x860 && offsetof(CTextBox, fUnderline) == 0x864);

class CListBox : public CUIObject
{
public:
	CListBox(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 backgroundColour, s4 fontColour,
		s4 frameColour, s4 highlightColour, s4 highlight, s4 shadow, s4 buttonUpColour, s4 buttonDownColour,
		s4 emptySlot, s4 multi, s4 crop, const ch *backImage, const ch *scrollBarImage,
		const ch *topUpImage, const ch *topDownImage, const ch *bottomUpImage, const ch *bottomDownImage, s4 font);
	~CListBox(void);

	void HandleMouseClick(POINT pt, bf activate);
	void OnMouseMove(POINT pt);
	void UpdateMouseHighlight(POINT pt);
	void OnMouseLeftUp(POINT pt);
	void HandleEntrySelection(u2 entry, bf activate);
	void Draw(TImage *image, RECT *rect);
	void SetfEntryArraySize(u2 size);
	void ModifyEntryString(u2 index, const ch *string);
	void ModifyEntryColour(u2 index, s4 colour);
	void ModifyEntryData(u2 index, s4 entryData);
	void AddEntry(const ch *string, s4 colour, s4 entryData);
	void SetEntry(const ch *string, s4 colour, s4 entryData);
	void DelEntry(void);
	void CropEntries(void);
	// 0x0040B7C0
	inline void UpdateScrollThumb(void)
	{
		if (fEntryCount > 0) {
			u4 thumbHeight = fVisibleEntries * (fScrollBottom - fScrollTop) / fEntryCount;
			if (thumbHeight > fScrollBottom - fScrollTop) thumbHeight = fScrollBottom - fScrollTop;
			else if (thumbHeight < 5) thumbHeight = 5;
			u4 offset = (u4)((fLastVisible - fVisibleEntries + 1) * (fScrollBottom - fScrollTop)) / fEntryCount;
			/// #BUG The thumb offset is relative to the top, so testing against the absolute bottom can let the thumb extend past the track.
			if (offset + thumbHeight > fScrollBottom) offset = fScrollBottom - thumbHeight;
			fThumbRect.top = fScrollTop + offset;
			fThumbRect.bottom = fThumbRect.top + thumbHeight;
		} else return;
		SetfRedrawPending(1);
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline void ClampSelection(void)
	{
		if (fEntryCount < fSelectedEntry) fSelectedEntry = fEntryCount;
		UpdateScrollThumb();
		SetfRedrawPending(1);
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetFirstVisible(s2 first, bf updateThumb = true)
	{
		if (first < 0) first = 0;
		else if (first > fEntryCount - fVisibleEntries) first = fEntryCount - fVisibleEntries;
		if (first < 0) first = 0;
		if (fFirstVisible != first) {
			fFirstVisible = first;
			SetfRedrawPending(1);
		} else return;
		if (fEntryCount > fVisibleEntries) fLastVisible = fFirstVisible + fVisibleEntries - 1;
		else fLastVisible = fEntryCount - 1;
		if (updateThumb) UpdateScrollThumb();
	}
	void Clear(void);
	// NO_OUT_OF_LINE_COUNTERPART
	inline u2 GetfEntryCount(void) { return fEntryCount; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetEntryData(u2 index) { return fEntryData[index]; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline u2 GetfFirstVisible(void) { return fFirstVisible; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline u2 GetfSelectedEntry(void) { return fSelectedEntry; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfColour(void) { return fColour; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline u2 GetfVisibleEntries(void) { return fVisibleEntries; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline ch *GetEntryString(u2 index) { return fEntries[index]; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetEntryColour(u2 index) { return fEntryColour[index]; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfDragging(void) { return fDragging; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfDragging(s4 value) { fDragging = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline u2 GetfMouseEntry(void) { return fMouseEntry; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfEmptySlot(void) { return fEmptySlot; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline bf GetfMultiSelect(void) { return fMultiSelect; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline bf GetEntrySelected(u2 index) { return fEntrySelected[index]; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfNoHighlight(bf value) { fNoHighlight = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetEntrySelected(u2 index, bf selected) { fEntrySelected[index] = selected; }

public:
	s4 fBackgroundColour;
	s4 fColour;
	s4 fHighlightColour;
	u2 fVisibleEntries;
	u2 fEntryCount;
	u2 fEntryArraySize;
	ch **fEntries;
	s4 *fEntryData;
	s4 *fEntryColour;
	u2 fFirstVisible;
	u2 fLastVisible;
	s4 fScrollBarOn;
	s4 fTopButtonLeft;
	s4 fTopButtonTop;
	s4 fTopButtonRight;
	s4 fScrollTop;
	s4 fBottomButtonLeft;
	s4 fScrollBottom;
	s4 fBottomButtonRight;
	s4 fBottomButtonBottom;
	RECT fThumbRect;
	RECT fScrollRect;
	s4 fDragging;
	u2 fSelectedEntry;
	u2 fMouseEntry;
	CButton *fTopButton;
	CButton *fBottomButton;
	s4 fEmptySlot;
	bf fMultiSelect;
	bf *fEntrySelected;
	s4 fFrameColour;
	TImage *fScrollBarImage;
	TImage *fBackImage;
	ch *fBackImageName;
	ch *fScrollBarImageName;
	bf fCrop;
	bf fNoHighlight;
	s4 fDragOffset;
};
LAYOUT_CHECK(CListBoxMouseLayoutCheck, sizeof(CListBox) == 0x81C && offsetof(CListBox, fScrollRect) == 0x7D4 &&
	offsetof(CListBox, fSelectedEntry) == 0x7E8 && sizeof(((CListBox *)0)->fSelectedEntry) == 2 &&
	offsetof(CListBox, fEntrySelected) == 0x7FC && offsetof(CListBox, fDragOffset) == 0x818);
LAYOUT_CHECK(CListBoxResourcesLayoutCheck, offsetof(CListBox, fBackgroundColour) == 0x77C && offsetof(CListBox, fTopButtonLeft) == 0x7A4 &&
	offsetof(CListBox, fBottomButtonLeft) == 0x7B4 && offsetof(CListBox, fThumbRect) == 0x7C4 && sizeof(((CListBox *)0)->fThumbRect) == 16 && offsetof(CListBox, fEmptySlot) == 0x7F4 &&
	offsetof(CListBox, fFrameColour) == 0x800 && offsetof(CListBox, fScrollBarImage) == 0x804 && offsetof(CListBox, fBackImage) == 0x808 &&
	offsetof(CListBox, fBackImageName) == 0x80C && offsetof(CListBox, fScrollBarImageName) == 0x810 && offsetof(CListBox, fNoHighlight) == 0x815);

class CButton : public CUIObject
{
public:
	CButton(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 text, s4 highlightColour, s4 shadowColour,
		s4 upColour, s4 downColour, s4 fontUpColour, s4 fontDownColour, const ch *upImage, const ch *downImage, s4 font);
	~CButton(void);

	void ForceDown(void);
	void ChangefUpImage(const ch *name);
	void ChangefDownImage(const ch *name);
	void SetFontColours(s4 upColour, s4 downColour);
	void OnMouseMove(POINT pt);
	void OnMouseLeftUp(s4 hovered);
	void Draw(TImage *image, RECT *rect);
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfPressed(s4 pressed)
	{
		if (fPressed != pressed) {
			fHovered = 1;
			fPressed = pressed;
			SetfRedrawPending(1);
		}
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfHovered(s4 hovered)
	{
		if (fHovered != hovered) {
			fHovered = hovered;
			SetfRedrawPending(1);
		}
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfPressed(void) { return fPressed; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline TImage *GetfDownImage(void) { return fDownImage; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfDownImage(TImage *value) { fDownImage = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline ch *GetfUpImageName(void) { return fUpImageName; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline ch *GetfDownImageName(void) { return fDownImageName; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline bf GetfEnterActions(void) { return fEnterActions; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfEnterActions(bf value) { fEnterActions = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline TImage *GetfUpImage(void) { return fUpImage; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfUpImage(TImage *value) { fUpImage = value; }

public:
	s4 fTextID;
	s4 fHighlightColour;
	s4 fShadowColour;
	s4 fUpColour;
	s4 fDownColour;
	s4 fFontUpColour;
	s4 fFontDownColour;
	s4 fPressed;
	s4 fHovered;
	TImage *fDownImage;
	ch *fUpImageName;
	ch *fDownImageName;
	bf fEnterActions;
	bf fForcedDown;
	DWORD fForcedDownTick;
	s4 fForcedDownDuration;
	TImage *fUpImage;
};
LAYOUT_CHECK(CButtonResourceOffsetsCheck, offsetof(CButton, fTextID) == 0x77C && offsetof(CButton, fDownImage) == 0x7A0 &&
	offsetof(CButton, fUpImageName) == 0x7A4 && offsetof(CButton, fDownImageName) == 0x7A8 && offsetof(CButton, fUpImage) == 0x7B8);

class CGroupBox : public CUIObject
{
public:
	CGroupBox(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 backgroundColour, s4 borderColour, const ch *backImage);
	~CGroupBox(void);

	void SetfBackImageName(const ch *name);
	void Draw(TImage *image, RECT *rect);
	// NO_OUT_OF_LINE_COUNTERPART
	inline TImage *GetfBackImage(void) { return fBackImage; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfBackImage(TImage *value) { fBackImage = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline ch *GetfBackImageName(void) { return fBackImageName; }

public:
	s4 fBackgroundColour;
	s4 fBorderColour;
	TImage *fBackImage;
	ch *fBackImageName;
};
LAYOUT_CHECK(CGroupBoxReviewedColourLayoutCheck,
	offsetof(CGroupBox, fBackgroundColour) == 0x77C && sizeof(((CGroupBox *)0)->fBackgroundColour) == 4 && offsetof(CGroupBox, fBorderColour) == 0x780
	&& sizeof(((CGroupBox *)0)->fBorderColour) == 4);
LAYOUT_CHECK(CGroupBoxFieldOffsetsCheck, offsetof(CGroupBox, fBackgroundColour) == 0x77C && offsetof(CGroupBox, fBorderColour) == 0x780 &&
	offsetof(CGroupBox, fBackImage) == 0x784 && offsetof(CGroupBox, fBackImageName) == 0x788);

class CMultiStateBox : public CUIObject
{
public:
	CMultiStateBox(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 borderColour, ch stateCount, s4 *colours, const ch *const *images);
	~CMultiStateBox(void);

	void OnMouseLeftDown(void);
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfCurrentState(u1 state)
	{
		if (fCurrentState != state) {
			if (state >= fStateCount) DebugFatal("SetfCurrentState()", "new state is out of range (0-%d) is %d", fStateCount - 1, state);
			fCurrentState = state;
			SetfRedrawPending(1);
		}
	}
	void Draw(TImage *image, RECT *rect);
	// NO_OUT_OF_LINE_COUNTERPART
	inline u1 GetfCurrentState(void) { return fCurrentState; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline u1 GetfStateCount(void) { return fStateCount; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 *GetfColours(void) { return fColours; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline TImage **GetfImages(void) { return fImages; }

public:
	s4 fBorderColour;
	s4 fColours[kMaxMultiStateBoxStates];
	TImage *fImages[kMaxMultiStateBoxStates];
	u1 fCurrentState;
	u1 fStateCount;
};
LAYOUT_CHECK(CMultiStateBoxLayoutCheck, sizeof(CMultiStateBox) == 0x7D4 && offsetof(CMultiStateBox, fColours) == 0x780 &&
	offsetof(CMultiStateBox, fImages) == 0x7A8 && offsetof(CMultiStateBox, fStateCount) == 0x7D1);

class CMovie : public CUIObject
{
public:
	CMovie(const ch *id, s4 x, s4 y, s4 width, s4 height);
	~CMovie(void);

	void Draw(TImage *image, RECT *rect);
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfCDReady(bf value) { fCDReady = value; }

public:
	ch fFilename[200];
	u1 fUnknown0844[4]; // Never read or written.
	u1 fUnknown0848; // The constructor sets it to 0; never read.
	s4 fUnknown084C; // The constructor sets it to 0; never read.
	s4 fUnknown0850; // The constructor sets it to 250; never read.
	bf fCDReady;
};
LAYOUT_CHECK(CMovieLayoutCheck, sizeof(CMovie) == 0x858 && offsetof(CMovie, fFilename) == 0x77C &&
	offsetof(CMovie, fUnknown0848) == 0x848 && offsetof(CMovie, fUnknown084C) == 0x84C &&
	offsetof(CMovie, fUnknown0850) == 0x850 && offsetof(CMovie, fCDReady) == 0x854);

#define kValueBarThumbWidthDivisor 5

class CValueBar : public CUIObject
{
public:
	CValueBar(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 regionColour, s4 thumbColour, s4 highlightColour,
		s4 shadowColour, s4 valueTextColour, s4 valueBackgroundColour, u4 minimum, u4 maximum, s4 step,
		u4 value, bf showValue, const ch *regionImage, const ch *barImage, s4 font);
	~CValueBar(void);

	void OnMouseMove(POINT pt);
	void OnMouseLeftDown(POINT pt);
	void UpdateRepeat(void);
	// NO_OUT_OF_LINE_COUNTERPART
	inline u4 GetfValue(void) { return fValue; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline u4 GetfMinimum(void) { return fMinimum; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline u4 GetfMaximum(void) { return fMaximum; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline RECT GetfRegionRect(void) { return fRegionRect; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline RECT GetfThumbRect(void) { return fThumbRect; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline DWORD GetfRepeatTick(void) { return fRepeatTick; }
	// 0x0048FD80
	inline void UpdateValueBar(u4 value)
	{
		if (value < fMinimum) value = fMinimum;
		if (value > fMaximum) value = fMaximum;
		if (value < fLowerLimit) value = fLowerLimit;
		if (value > fUpperLimit) value = fUpperLimit;
		if (GetfValue() != value) {
			fValue = value;
			fThumbRect.left = fXPos + (GetfWidth() - GetfWidth() / kValueBarThumbWidthDivisor) * (GetfValue() - fMinimum) / (fMaximum - fMinimum);
			fThumbRect.right = fThumbRect.left + GetfWidth() / kValueBarThumbWidthDivisor;
			fThumbRect.top = GetfYPos();
			fThumbRect.bottom = GetfYPos() + GetfHeight();
			fRedrawPending = 1;
		}
	}

	void Draw(TImage *image, RECT *rect);
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetUpperLimit(u4 value)
	{
		fUpperLimit = value;
		if (GetfValue() > GetfUpperLimit()) UpdateValueBar(GetfUpperLimit());
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline u4 GetfUpperLimit(void) { return fUpperLimit; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfDragging(void) { return fDragging; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfHighlightColour(void) { return fHighlightColour; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfThumbColour(void) { return fThumbColour; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfRegionColour(void) { return fRegionColour; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline u4 GetfLowerLimit(void) { return fLowerLimit; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void OnMouseLeftUp(void)
	{
		if (fDragging) {
			fThumbRect.left = fXPos + (fWidth - fWidth / kValueBarThumbWidthDivisor) * (fValue - fMinimum) / (fMaximum - fMinimum);
			fThumbRect.right = fThumbRect.left + fWidth / kValueBarThumbWidthDivisor;
			fThumbRect.top = fYPos;
			fThumbRect.bottom = fYPos + fHeight;
			fRedrawPending = 1;
			ApplyValue();
			ParseCommands(0);
			fDragging = 0;
			SetfRedrawPending(1);
		} else if (fRepeatActive) {
			ApplyValue();
			ParseCommands(0);
			fRepeatActive = false;
			SetfRedrawPending(1);
		}
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfUpperLimit(u4 value) { fUpperLimit = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline bf GetfRepeatActive(void) { return fRepeatActive; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline TImage *GetfRegionImage(void) { return fRegionImage; }

public:
	s4 fValueTextColour;
	s4 fValueBackgroundColour;
	s4 fRegionColour;
	s4 fThumbColour;
	s4 fHighlightColour;
	s4 fShadowColour;
	TImage *fBackImage;
	TImage *fBarImage;
	ch *fRegionImageName;
	ch *fBarImageName;
	u4 fMinimum;
	u4 fMaximum;
	s4 fStep;
	u4 fValue;
	u4 fLowerLimit;
	u4 fUpperLimit;
	RECT fThumbRect;
	RECT fRegionRect;
	s4 fDragging;
	bf fRepeatActive;
	DWORD fRepeatTick;
	s4 fDragOffset;
	bf fShowValue;
	TImage *fRegionImage;
};
LAYOUT_CHECK(WidgetAllocationSizesCheck, sizeof(CButton) == 0x7BC && sizeof(CToggleButton) == 0x7B8 &&
	sizeof(CCheckBox) == 0x7A0 && sizeof(CGroupBox) == 0x78C && sizeof(CEditBox) == 0xAB8 &&
	sizeof(CValueBar) == 0x7F4 && sizeof(CTextBox) == 0x868);
LAYOUT_CHECK(CValueBarReviewedColourLayoutCheck,
	offsetof(CValueBar, fValueTextColour) == 0x77C && sizeof(((CValueBar *)0)->fValueTextColour) == 4 && offsetof(CValueBar, fValueBackgroundColour) == 0x780
	&& sizeof(((CValueBar *)0)->fValueBackgroundColour) == 4 && offsetof(CValueBar, fRegionColour) == 0x784 && sizeof(((CValueBar *)0)->fRegionColour) == 4
	&& offsetof(CValueBar, fThumbColour) == 0x788 && sizeof(((CValueBar *)0)->fThumbColour) == 4 && offsetof(CValueBar, fHighlightColour) == 0x78C
	&& sizeof(((CValueBar *)0)->fHighlightColour) == 4 && offsetof(CValueBar, fShadowColour) == 0x790 && sizeof(((CValueBar *)0)->fShadowColour) == 4);
LAYOUT_CHECK(CValueBarFieldOffsetsCheck, offsetof(CValueBar, fValueTextColour) == 0x77C && offsetof(CValueBar, fBackImage) == 0x794 &&
	offsetof(CValueBar, fBarImage) == 0x798 && offsetof(CValueBar, fRegionImageName) == 0x79C && offsetof(CValueBar, fBarImageName) == 0x7A0 &&
	offsetof(CValueBar, fStep) == 0x7AC && offsetof(CValueBar, fRegionRect) == 0x7CC && offsetof(CValueBar, fRepeatTick) == 0x7E4 &&
	offsetof(CValueBar, fDragOffset) == 0x7E8 && offsetof(CValueBar, fShowValue) == 0x7EC && offsetof(CValueBar, fRegionImage) == 0x7F0);

enum eUIAnimationState {
	AnimStopped = 0,
	AnimLoopForwardCycle = 1,
	AnimLoopBackwardCycle = 2,
	AnimLoopToggleCycle = 3,
	AnimLoopForwardOnce = 4,
	AnimLoopBackwardOnce = 5,
	AnimLoopToggleOnce = 6,
	AnimStepForwardCycle = 7,
	AnimStepBackwardCycle = 8,
	AnimStepToggleCycle = 9,
	AnimStepForwardToEnd = 10,
	AnimStepBackwardToStart = 11
};

class CAnimation : public CUIObject
{
public:
	CAnimation(const ch *id, s4 x, s4 y, s4 width, s4 height, const ch *resource, u4 fps, bf hideWhenFinished);
	~CAnimation(void);

	void SetState(s4 state);
	void SetfCurrentFrame(s4 frame);
	void InitializeState(s4 state);
	bf DoAnimation(TImage *image, RECT *rect);
	void Draw(TImage *image, RECT *rect);
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfAnimFPS(u4 fps)
	{
		if (!fps) {
			DebugFatal("CAnimation:SetfAnimFPS()", "Cannot have Zero fps");
		}
		fAnimFPS = fps;
		fFramePeriod = 1000u / fps;
	}
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfFrameCount(void) { return fFrameCount; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfCurrentState(void) { return fCurrentState; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfCurrentFrame(void) { return fCurrentFrame; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline bf GetfForward(void) { return fForward; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline bf GetfHideWhenFinished(void) { return fHideWhenFinished; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline bf GetfFrameHidden(void) { return fFrameHidden; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline u4 GetfFramePeriod(void) { return fFramePeriod; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline u4 GetfLastTick(void) { return fLastTick; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfForward(bf value) { fForward = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfCurrentState(s4 value) { fCurrentState = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfFrameHidden(bf value) { fFrameHidden = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfLastTick(u4 value) { fLastTick = value; }

public:
	s4 fCurrentState;
	s4 fCurrentFrame;
	bf fForward;
	s4 fFrameCount;
	u4 fAnimFPS;
	u4 fFramePeriod;
	u4 fLastTick;
	bf fFrameHidden;
	bf fHideWhenFinished;
	TImage *fBackImage;
	TImage **fAnimFrames;
};
LAYOUT_CHECK(CAnimationFieldOffsetsCheck, sizeof(CAnimation) == 0x7A4 && offsetof(CAnimation, fCurrentState) == 0x77C &&
	offsetof(CAnimation, fCurrentFrame) == 0x780 && offsetof(CAnimation, fForward) == 0x784 &&
	offsetof(CAnimation, fFrameCount) == 0x788 && offsetof(CAnimation, fFramePeriod) == 0x790 &&
	offsetof(CAnimation, fLastTick) == 0x794 && offsetof(CAnimation, fFrameHidden) == 0x798 &&
	offsetof(CAnimation, fHideWhenFinished) == 0x799 && offsetof(CAnimation, fBackImage) == 0x79C &&
	offsetof(CAnimation, fAnimFrames) == 0x7A0);

struct TUICommand {
	s4 id;
	ch commandName[kUICommandStringBytes];
	ch arg2[kUICommandStringBytes];
	ch arg3[kUICommandStringBytes];
	bf executeOnLoad;
	bf executeAtEnd;
	bf isSpecialCommand;
	bf isRefreshCommand;
};
LAYOUT_CHECK(CUICommandLayoutCheck, sizeof(TUICommand) == 0xBC && offsetof(TUICommand, commandName) == 0x4 &&
	offsetof(TUICommand, arg2) == 0x40 && offsetof(TUICommand, arg3) == 0x7C &&
	offsetof(TUICommand, executeOnLoad) == 0xB8 && sizeof(((TUICommand *)0)->executeOnLoad) == 1 &&
	offsetof(TUICommand, executeAtEnd) == 0xB9 && sizeof(((TUICommand *)0)->executeAtEnd) == 1 &&
	offsetof(TUICommand, isSpecialCommand) == 0xBA && offsetof(TUICommand, isRefreshCommand) == 0xBB);

#define kUINetStringBytes 200
#define kUINetControlPacketType 1000
#if DUNE_PATCH <= 102
#define kUINetControlVersion 1
#elif DUNE_PATCH == 103
#define kUINetControlVersion 2
#else
#define kUINetControlVersion 3
#endif

enum eUINetControlCommand {
	eUINetControlSearching = 0,
	eUINetControlHosting = 1,
	eUINetControlJoining = 2,
	eUINetControlLeave = 3,
	eUINetControlReject = 4,
	eUINetControlStartGame = 5,
	eUINetControlMapName = 6,
	eUINetControlPlayerName = 9,
	eUINetControlPlayerSide = 10,
	eUINetControlPlayerColour = 11,
	eUINetControlPlayerHandicap = 12,
	eUINetControlCyclePlayerHandicap = 13,
	eUINetControlTechLevel = 14,
	eUINetControlUnitCount = 15,
	eUINetControlStartingCredits = 16,
	eUINetControlAIPlayers = 17,
	eUINetControlCrates = 18,
	eUINetControlWorms = 19,
	eUINetControlChatMessage = 21,
	eUINetControlAcceptSettings = 22,
	eUINetControlDisableStart = 23,
	eUINetControlSettingsReply = 24,
	eUINetControlClientWantsToQuit = 25,
	eUINetControlLeaveReply = 26,
	eUINetControlClientWantsToJoin = 27,
	eUINetControlJoinReply = 28
};

struct TUINetControlMessage {
	u4 sequence;
	u2 packetType;
	s4 command;
	/// #BUG Copies into text are unbounded.
	ch text[kUINetStringBytes];
	ch mapName[kUINetStringBytes];
	u1 byteValue;
	u2 wordValue;
	bf flag;
};
LAYOUT_CHECK(UINetControlMessageLayoutCheck, sizeof(TUINetControlMessage) == 0x1A4 &&
	offsetof(TUINetControlMessage, packetType) == 4 && offsetof(TUINetControlMessage, command) == 8 &&
	offsetof(TUINetControlMessage, text) == 0x0C && offsetof(TUINetControlMessage, mapName) == 0xD4 &&
	offsetof(TUINetControlMessage, byteValue) == 0x19C && offsetof(TUINetControlMessage, wordValue) == 0x19E &&
	offsetof(TUINetControlMessage, flag) == 0x1A0);

extern bf gSpawnCheckEnabled;
extern u1 gNetSerialComPort;
extern bf gReadBinaryUIData;
extern const TUICommand gUIExecutionCommands[eUICommandNone];
extern u1 gUIGamePlayerCount;
extern s4 gMultiplayerConnectState;
extern u2 gDifficultyLevel;
extern u1 gMaxPlayers;

void ParseLineToBuffer(ch *buffer, s4 length, FILE *file);
void TerminateLineWithNull(ch *line);
s4 GetIntFromLine(const ch *line, u2 index);
void GetStringFromLine(ch *line, u2 index, ch *string);
u4 GetLineArgCount(const ch *line);
s4 GetColourID(const ch *string);
s4 GetTextID(const ch *string);
bf IsText(const ch *string);
const ch *GetTextString(u4 id, bf check);
s4 GetMenuID(const ch *string);
s4 GetSampleID(const ch *string);
const ch *GetSampleFile(u4 id);
bf TryGetValueS1Init(const ch *name, s1 *value);
bf TryGetValueS2Init(const ch *name, s2 *value);
bf TryGetValueS4Init(const ch *name, s4 *value);
bf TryGetValueU1Init(const ch *name, u1 *value);
bf TryGetValueU2Init(const ch *name, u2 *value);
bf TryGetValueU4Init(const ch *name, u4 *value);
bf TryGetValueBFInit(const ch *name, bf *value);
bf TryGetValueECInit(const ch *name, s4 *value);
s1 *GetValueS1Init(const ch *name);
s2 *GetValueS2Init(const ch *name);
s4 *GetValueS4Init(const ch *name);
u1 *GetValueU1Init(const ch *name);
u2 *GetValueU2Init(const ch *name);
u4 *GetValueU4Init(const ch *name);
ch *GetStringInit(const ch *name);
s4 SendUINetControlMessage(TUINetControlMessage *message, u4 destination);
void ProcessUINetMessages(bf disabled);
void HandleUINetControlMessage(TUINetControlMessage *controlMessage, TWignetNetMessage *received);
void SetRepeatTrack(bf value);
void SetTournamentGame(bf tournamentEnabled);
void RefreshNetworkUI(void);
void SetNetSerialComPort(u1 unused);
void SetNetUnitCount(u1 value);
void SetNetTechLevel(u1 value);
void SetNetAIPlayers(u1 value);
void SetNetWorms(u1 value);
void SetNetStartingCredits(u2 value);
void SetNetMap(const ch *value);
void SetNetCrates(bf value);
void SetNetPlayerName(const ch *value);
void SetNetPlayerSide(u1 value);
void SetNetPlayerColour(u1 value);
void SetNetPlayerHandicap(u1 value);
void SetLoginName(const ch *name);
void SetPassword(const ch *password);
void GetMapFromList(CListBox *list);
void StaySelected(CListBox *list);
void StaySelectedSpecial(CListBox *list);
TImage *CreateImageFromFile(const ch *name, u1 depth);
const ch *GetPlayerHouse(const ch *name);
const ch *GetPlayerColour(const ch *name);
ch GetPlayerColourNumber(const ch *name);
bf IsPlayerHost(const ch *name);
s4 GetPlayerGroupID(const ch *name);
u1 GetPlayerHandicap(const ch *name);
const ch *GetPlayerNameSuffix(const ch *name);
ch *GetMemberName(bf host, u4 groupID);
s4 GetUniqueGroupID(void);
u1 GetColourSelected(s4 groupID, u1 requested);
bf DoesSkirmishMapExist(const ch *name);
bf DoesMapExist(const ch *name);
void SetGameBitsPerPixel(s2 value);
u1 *GetNetColourBGR(u1 index);
void AlterHandicap(CListBox *list);
void CycleNetPlayerHandicap(void);
bf IsWindowsNTMachine(void);
void GetComPorts(CListBox *list);
void DisableMultiplayerStart(void);
void DisableMultiplayerAccept(void);
void EnableMultiplayerStart(void);
void EnableMultiplayerAccept(void);
bf DoesSaveSlotZeroExist(void);
BOOL CreateControlProcess(const ch *name);
void RetryCDInDrive(void);
void NoCDSoQuit(void);
void DisplayNetMessage(const ch *message);
void CallBack(bf all);
void UpdateNetPlayerColourCheckboxes(void);
bf CheckForCD(CUIObject *object, bf quit);
void LeftGame(void);
void AbortGame(void);
bf IsEditBoxEmpty(const ch *name);
void ForceButtonDown(const ch *name);
void SetCallerID(bf value);
void SetNetworkMap(const ch *name);
void WigNetError(void);
void HandleCrateToggle(void);
void HandleWormToggle(void);

#endif
