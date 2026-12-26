/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_INTERFACE_H
#define DUNE_INTERFACE_H

#include "always.h"
#include "uiobject.h"

struct TImage;

class CInterface
{
public:
	enum eUIWidgetType {
		eUIWidgetButton = 0, eUIWidgetToggleButton = 1, eUIWidgetGroupBox = 2, eUIWidgetListBox = 3,
		eUIWidgetCheckBox = 4, eUIWidgetMultiStateBox = 5, eUIWidgetEditBox = 6, eUIWidgetTextBox = 7,
		eUIWidgetValueBar = 8, eUIWidgetAnimation = 9, eUIWidgetMovie = 10
	};

	enum eCampaignHouse {
		eCampaignHouseAtreides = 0, eCampaignHouseHarkonnen = 1, eCampaignHouseOrdos = 2
	};

	CInterface(const ch *menuName, s2 stackIndex);
	~CInterface(void);

	void OnMouseLeftDoubleClick(POINT pt);
	void OnMouseRightDoubleClick(POINT pt);
	void OnMouseMove(POINT pt);
	void OnMouseLeftUp(POINT pt);
	void OnMouseLeftDown(POINT pt);
	void OnMouseRightUp(POINT pt);
	void AddBackground(const ch *name);
	CButton *AddButton(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 text,
		s4 highlightColour, s4 shadowColour, s4 upColour, s4 downColour, s4 fontUpColour, s4 fontDownColour,
		const ch *upImage, const ch *downImage, s4 font);
	CToggleButton *AddToggleButton(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 upText, s4 downText,
		s4 highlightColour, s4 shadowColour, s4 upColour, s4 downColour, s4 fontUpColour, s4 fontDownColour,
		const ch *upImage, const ch *downImage, s4 font);
	CGroupBox *AddGroupBox(const ch *id, POINT position, SIZE size,
		s4 backgroundColour, s4 borderColour, const ch *backImage);
	CListBox *AddListBox(const ch *id, s4 x, s4 y, s4 width, s4 height,
		s4 backgroundColour, s4 fontColour, s4 frameColour, s4 highlightColour, s4 highlight, s4 shadow, s4 buttonUpColour, s4 buttonDownColour,
		s4 emptySlot, s4 multiSelect, s4 crop, const ch *backImage, const ch *scrollBarImage,
		const ch *topUpImage, const ch *topDownImage, const ch *bottomUpImage, const ch *bottomDownImage, s4 font);
	CCheckBox *AddCheckBox(const ch *id, s4 x, s4 y, s4 width, s4 height,
		s4 borderAndUncheckedTextColour, s4 checkedFillAndTextColour, s4 uncheckedFillColour, const ch *checkedImage, const ch *uncheckedImage);
	CMultiStateBox *AddMultiStateBox(const ch *id, s4 x, s4 y, s4 width, s4 height,
		s4 borderColour, u1 stateCount, s4 *stateColours, ch **stateImages);
	CEditBox *AddEditBox(const ch *id, POINT position, SIZE size,
		s4 backgroundColour, s4 borderColour, s4 textColour, s4 focused, s4 font);
	CTextBox *AddTextBox(const ch *id, POINT location, SIZE size,
		s4 backgroundColour, s4 lowerEdgeColour, s4 upperEdgeColour, s4 textColour, s4 textID, s4 alignment, bf underline, s4 font);
	CValueBar *AddValueBar(const ch *id, s4 x, s4 y, s4 width, s4 height,
		s4 regionColour, s4 thumbColour, s4 highlightColour, s4 shadowColour, s4 valueTextColour, s4 valueBackgroundColour,
		u4 minimum, u4 maximum, s4 step, u4 value, bf showValue,
		const ch *regionImage, const ch *barImage, s4 font);
	CAnimation *AddAnimations(const ch *id, POINT position, SIZE size, const ch *resource,
		u4 fps, bf hideWhenFinished);
	CMovie *AddMovie(const ch *id, s4 x, s4 y, s4 width, s4 height);
	void Remove(CUIObject *object);
	void LoadUI(ch *name);
	s4 LoadBackground(FILE *file, ch *line, const ch *sourceName);
	s4 LoadButton(FILE *file, ch *line, const ch *sourceName);
	s4 LoadToggleButton(FILE *file, ch *line, const ch *sourceName);
	s4 LoadGroupBox(FILE *file, ch *line, const ch *sourceName);
	s4 LoadListBox(FILE *file, ch *line, s4 emptySlot, s4 multiSelect, s4 crop, const ch *sourceName);
	s4 LoadCheckBox(FILE *file, ch *line, const ch *sourceName);
	s4 LoadMultiStateBox(FILE *file, ch *line, const ch *sourceName);
	s4 LoadEditBox(FILE *file, ch *line, s4 focused, const ch *sourceName);
	s4 LoadTextBox(FILE *file, ch *line, s4 alignment, bf underline, const ch *sourceName);
	s4 LoadValueBar(FILE *file, ch *line, bf showValue, const ch *sourceName);
	s4 LoadAnimation(FILE *file, ch *line, const ch *sourceName);
	s4 LoadMovie(FILE *file, ch *line, const ch *sourceName);
	void ParseCommands(ch *line, CUIObject *object, ch *debug);
	/// #BUG The animation result overwrites, rather than ORs, the earlier redraw result.
	bf Draw(TImage *image);
	void FlagToRedraw(void);
	void OnChar(ch key);
	void OnKeyDown(ch key);
	bf UIOutsideRect(CUIObject *object);
	void RenableAll(void);
	inline void RemoveButton(const ch *name);
	// NO_OUT_OF_LINE_COUNTERPART
	inline void UpdateRect(CUIObject *object);
	// NO_OUT_OF_LINE_COUNTERPART
	inline TImage *GetfBackImage(void) { return fBackImage; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline s4 GetfRefreshObjectsPending(void) { return fRefreshObjectsPending; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline void SetfRefreshObjectsPending(s4 value) { fRefreshObjectsPending = value; }
	// NO_OUT_OF_LINE_COUNTERPART
	inline ch *GetfMenuName(void) { return fMenuName; }

public:
	s4 fMenuID;
	u2 fInterfaceStackIndex;
	s4 fLeftPressed;
	s4 fLeftReleased;
	POINT fLeftDownPosition;
	POINT fLeftUpPosition;
	POINT fCursorPosition;
	s4 fNonTransitionMenu;
	s4 fIsGlobeMenu;
	s4 fIsScoreMenu;
	s4 fIsCreditsMenu;
	s4 fIsMultiplayerMenu;
	s4 fRefreshObjectsPending;
	RECT fRect;
	s4 fRedrawBackground;
	TImage *fBackImage;
	ch *fBackImageName;
	CButton *fButtons[80];
	CToggleButton *fToggleButtons[50];
	CGroupBox *fGroupBoxes[20];
	CListBox *fListBoxes[20];
	CCheckBox *fCheckBoxes[50];
	CMultiStateBox *fMultiStateBoxes[10];
	CEditBox *fEditBoxes[20];
	CTextBox *fTextBoxes[100];
	CValueBar *fValueBars[20];
	CAnimation *fAnimations[10];
	CMovie *fMovies[2];
	ch *fMenuName;
};
LAYOUT_CHECK(CInterfacePoolLayoutCheck, sizeof(CInterface) == 0x658 && offsetof(CInterface, fMenuName) == 0x654 &&
	offsetof(CInterface, fMenuID) == 0x0 && sizeof(((CInterface *)0)->fMenuID) == 4 &&
	offsetof(CInterface, fInterfaceStackIndex) == 0x4 && sizeof(((CInterface *)0)->fInterfaceStackIndex) == 2 &&
	offsetof(CInterface, fNonTransitionMenu) == 0x28 && sizeof(((CInterface *)0)->fNonTransitionMenu) == 4 &&
	offsetof(CInterface, fIsGlobeMenu) == 0x2C && sizeof(((CInterface *)0)->fIsGlobeMenu) == 4 &&
	offsetof(CInterface, fIsScoreMenu) == 0x30 && sizeof(((CInterface *)0)->fIsScoreMenu) == 4 &&
	offsetof(CInterface, fIsCreditsMenu) == 0x34 && sizeof(((CInterface *)0)->fIsCreditsMenu) == 4 &&
	offsetof(CInterface, fIsMultiplayerMenu) == 0x38 && sizeof(((CInterface *)0)->fIsMultiplayerMenu) == 4 &&
	offsetof(CInterface, fRefreshObjectsPending) == 0x3C && sizeof(((CInterface *)0)->fRefreshObjectsPending) == 4 &&
	offsetof(CInterface, fRedrawBackground) == 0x50 && sizeof(((CInterface *)0)->fRedrawBackground) == 4 &&
	offsetof(CInterface, fBackImage) == 0x54 && sizeof(((CInterface *)0)->fBackImage) == 4 &&
	offsetof(CInterface, fBackImageName) == 0x58 && sizeof(((CInterface *)0)->fBackImageName) == 4 &&
	offsetof(CInterface, fButtons) == 0x5C && sizeof(((CInterface *)0)->fButtons) == 80 * 4 &&
	offsetof(CInterface, fToggleButtons) == 0x19C && sizeof(((CInterface *)0)->fToggleButtons) == 50 * 4 &&
	offsetof(CInterface, fGroupBoxes) == 0x264 && sizeof(((CInterface *)0)->fGroupBoxes) == 20 * 4 &&
	offsetof(CInterface, fListBoxes) == 0x2B4 && sizeof(((CInterface *)0)->fListBoxes) == 20 * 4 &&
	offsetof(CInterface, fCheckBoxes) == 0x304 && sizeof(((CInterface *)0)->fCheckBoxes) == 50 * 4 &&
	offsetof(CInterface, fMultiStateBoxes) == 0x3CC && sizeof(((CInterface *)0)->fMultiStateBoxes) == 10 * 4 &&
	offsetof(CInterface, fEditBoxes) == 0x3F4 && sizeof(((CInterface *)0)->fEditBoxes) == 20 * 4 &&
	offsetof(CInterface, fTextBoxes) == 0x444 && sizeof(((CInterface *)0)->fTextBoxes) == 100 * 4 &&
	offsetof(CInterface, fValueBars) == 0x5D4 && sizeof(((CInterface *)0)->fValueBars) == 20 * 4 &&
	offsetof(CInterface, fAnimations) == 0x624 && sizeof(((CInterface *)0)->fAnimations) == 10 * 4 &&
	offsetof(CInterface, fMovies) == 0x64C && sizeof(((CInterface *)0)->fMovies) == 2 * 4 &&
	sizeof(((CInterface *)0)->fMenuName) == 4);
LAYOUT_CHECK(CInterfaceMouseLayoutCheck, offsetof(CInterface, fLeftPressed) == 0x8 && sizeof(((CInterface *)0)->fLeftPressed) == 4 &&
	offsetof(CInterface, fLeftReleased) == 0xC && sizeof(((CInterface *)0)->fLeftReleased) == 4 &&
	offsetof(CInterface, fLeftDownPosition) == 0x10 && sizeof(((CInterface *)0)->fLeftDownPosition) == 8 &&
	offsetof(CInterface, fLeftUpPosition) == 0x18 && sizeof(((CInterface *)0)->fLeftUpPosition) == 8 &&
	offsetof(CInterface, fCursorPosition) == 0x20 && sizeof(((CInterface *)0)->fCursorPosition) == 8 &&
	offsetof(CInterface, fRect) == 0x40 && sizeof(((CInterface *)0)->fRect) == 16);

struct TCreditsEntry
{
	u1 unknown0000[0xC]; // Never read or written.
	ch *text;
};
LAYOUT_CHECK(CreditsEntryLayoutCheck, sizeof(TCreditsEntry) == 0x10 &&
	offsetof(TCreditsEntry, unknown0000) == 0x0 && sizeof(((TCreditsEntry *)0)->unknown0000) == 0xC &&
	offsetof(TCreditsEntry, text) == 0xC && sizeof(((TCreditsEntry *)0)->text) == 4);

#define kHighScoreStoredEntries 5

/// #BUG Name copies are unbounded.
struct THighScoreRecord
{
	bf active;
	s4 rank;
	ch name[200];
	s4 house;
	u1 mission;
	u4 score;
};
LAYOUT_CHECK(HighScoreRecordSizeCheck, sizeof(THighScoreRecord) == 0xDC && sizeof(THighScoreRecord) * kHighScoreStoredEntries == 0x44C);
LAYOUT_CHECK(HighScoreRecordOffsetsCheck, offsetof(THighScoreRecord, active) == 0x00 &&
	offsetof(THighScoreRecord, rank) == 0x04 &&
	offsetof(THighScoreRecord, name) == 0x08 && sizeof(((THighScoreRecord *)0)->name) == 0xC8 &&
	offsetof(THighScoreRecord, house) == 0xD0 && offsetof(THighScoreRecord, mission) == 0xD4 &&
	offsetof(THighScoreRecord, score) == 0xD8);

enum eScoreBarImage {
	eScoreBarImagePlayerUnits = 0,
	eScoreBarImageEnemyUnits = 1,
	eScoreBarImagePlayerBuildings = 2,
	eScoreBarImageEnemyBuildings = 3,
	eScoreBarImagePlayerSpice = 4,
	eScoreBarImageEnemySpice = 5,
};

enum eScoreHouse {
	eScoreHouseAtreides = 0,
	eScoreHouseHarkonnen = 1,
	eScoreHouseOrdos = 2,
	eScoreHouseNone = 3
};

extern CInterface *gInterfaceHead;
extern bf gMultiplayerEnabled;
extern bf gModemNotAvailable;
extern bf gIPXNotAvailable;
extern bf gUDPNotAvailable;
extern DWORD gInterfaceInitTick2;
extern DWORD gInterfaceInitTick;
extern s4 gCreditsGlyphHeight;
extern s4 gCreditsScrollStep;
extern RECT gCreditsRect;
extern s4 gCreditsLineSpacing;
extern TCreditsEntry **gCredits;
extern u4 gCreditsEntryCount;
extern u4 gCreditsScroll;
extern u4 gCreditsScrollLimit;
extern u4 gCreditsFirstLine;
extern u4 gCreditsLastLine;
extern CInterface *gCreditsInterface;
extern u4 gCreditsEndTick;
extern u4 gCreditsLastFrameTick;
extern bf gUIFileStarted;
extern bf gUIMovieLoaded;
extern THighScoreRecord gHighScores[kHighScoreStoredEntries + 1];
extern TImage *gScoreImages[eScoreBarImageEnemySpice + 1];
extern TImage *gScoreBackgroundImage;
extern s4 gScoreDisplayedEnemyUnitCasualties;
extern s4 gScoreDisplayedEnemyBuildingCasualties;
extern s4 gScoreDisplayedEnemySpiceHarvested;
extern s4 gScoreEnemyUnitCasualties;
extern s4 gScoreEnemyBuildingCasualties;
extern s4 gScoreEnemySpiceHarvested;
extern bf gScoreHighScoresShown;
extern bf gScoreSkipRequested;
extern bf gScoreSkipPending;
extern s4 gScoreUnitCasualtyWeight;
extern s4 gScoreBuildingCasualtyWeight;
extern s4 gScoreSpiceWeight;
extern u4 gScoreEnemyUnitsLost;
extern u4 gScoreEnemyBuildingsLost;
extern u4 gScoreEnemyHarvested;
extern CInterface *gScoreInterface;
extern s4 gCampaignScore;
extern s4 gScoreEnemyTotal;
extern s4 gScoreBarScale;
/// #TODO What do the six unreferenced integers at 0x004DEDD0-0x004DEDE8 represent?
extern s4 gScoreUnknown4DEDD0;
extern s4 gScoreUnknown4DEDD4;
extern s4 gScoreUnknown4DEDD8;
extern s4 gScoreUnknown4DEDE0;
extern s4 gScoreUnknown4DEDE4;
extern s4 gScoreUnknown4DEDE8;
extern bf gScoreDelayActive;
extern u4 gScoreDelayTick;
extern CInterface *gLastINetInterface;
/// #TODO Why do ApplyValue commands, JumpToChannelScreen and AlterHandicap share the flag at +0xBA?
extern const TUICommand gUICommandDescriptors[eUICommandNone];

void CreateCredits(CInterface *iface);
void DeleteCredits(void);
void DrawCredits(TImage *image);
void CreateMPScore(CInterface *menu);
void CreateScore(CInterface *menu);
void SaveScoresClearImages(void);
void ScoreCreateData(void);
void ScoreFillData(void);
void CampaignScoreLoop(TImage *image);
void LoadHighScores(void);
void SaveHighScores(void);
bf ScoreLoop(TImage *image);
void DrainScoreLoop(TImage *image);
s4 ScoreToRank(u4 score);
void HighScores(void);
CTextBox *FindTextbox(CInterface *menu, const ch *name);
CAnimation *FindAnimation(CInterface *menu, const ch *name);
void FillScorescreenData(void);

#endif
