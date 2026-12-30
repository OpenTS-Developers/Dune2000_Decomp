/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "globe.h"
#include "interface.h"
#include "ai.h"
#include "error.h"
#include "file.h"
#include "graphlib.h"
#include "image.h"
#include "main.h"
#include "memory.h"
#include "mission.h"
#include "moviecode/ddstuff.h"
#include "networkcode/wchat.h"
#include "side.h"
#include "sound.h"
#include "uimanager.h"
#include "wignet.h"
#include "winmain.h"
#include "network.h"
#include "uiobject.h"
#include "world.h"
#include "display.h"

#include <limits.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum eHighScoreRank {
	eHighScoreRank1 = 0, eHighScoreRank2 = 1, eHighScoreRank3 = 2, eHighScoreRank4 = 3,
	eHighScoreRank5 = 4, eHighScoreRank6 = 5, eHighScoreRank7 = 6, eHighScoreRank8 = 7,
	eHighScoreRank9 = 8, eHighScoreRank10 = 9, eHighScoreRank11 = 10, eHighScoreRank12 = 11
};

#define kCreditsFadeOpacityScale 32
#define kScorePlacementBonusPercent 20

// 0x004BEB88
const TUICommand gUICommandDescriptors[eUICommandNone] = {
	{ eUICommandSetLanguageTo, "SetLanguageTo", "", "", 0, 0, 0, 0 },
	{ eUICommandRetryCDInDrive, "RetryCDInDrive", "", "", 0, 0, 0, 0 },
	{ eUICommandNoCDSoQuit, "NoCDSoQuit", "", "", 0, 0, 0, 0 },
	{ eUICommandCheckForCD, "CheckForCD", "", "", 0, 0, 0, 0 },
	{ eUICommandInsertCD, "InsertCD", "", "", 0, 0, 0, 0 },
	{ eUICommandLeftGame, "LeftGame", "", "", 0, 0, 0, 0 },
	{ eUICommandAbortGame, "AbortGame", "", "", 0, 0, 0, 0 },
	{ eUICommandRemoveUserName, "RemoveUserName", "", "", 0, 0, 0, 0 },
	{ eUICommandQueryRemoveUserName, "QueryRemoveUserName", "", "", 0, 0, 0, 0 },
	{ eUICommandDune2000CdCheck, "Dune2000CdCheck", "", "", 0, 0, 0, 0 },
	{ eUICommandDisplayNetMessage, "DisplayNetMessage", "", "", 0, 0, 0, 0 },
	{ eUICommandSetEditFocus, "SetEditFocus", "", "", 0, 0, 0, 0 },
	{ eUICommandDisableThis, "DisableThis", "", "", 0, 0, 0, 0 },
	{ eUICommandRedrawEachTime, "RedrawEachTime", "", "", 1, 0, 0, 0 },
	{ eUICommandGrabBgdEachTime, "GrabBgdEachTime", "", "", 1, 0, 0, 0 },
	{ eUICommandEnterText, "EnterText", "", "", 1, 0, 0, 0 },
	{ eUICommandAddStringInList, "AddStringInList", "", "", 0, 0, 0, 0 },
	{ eUICommandRemoveStringInList, "RemoveStringInList", "", "", 0, 0, 0, 0 },
	{ eUICommandSetStringInTextBox, "SetStringInTextBox", "", "", 0, 0, 0, 0 },
	{ eUICommandSetIfOn, "SetIfOn", "", "", 0, 0, 0, 0 },
	{ eUICommandSetIfOff, "SetIfOff", "", "", 0, 0, 0, 0 },
	{ eUICommandSetOnIf, "SetOnIf", "", "", 1, 0, 0, 0 },
	{ eUICommandSetOffIf, "SetOffIf", "", "", 1, 0, 0, 0 },
	{ eUICommandResetDDraw, "ResetDDraw", "", "", 0, 0, 0, 0 },
	{ eUICommandSetAnimationState, "SetAnimationState", "", "", 0, 0, 0, 0 },
	{ eUICommandJumpIfSelected, "JumpIfSelected", "", "", 0, 0, 0, 0 },
	{ eUICommandGetComPorts, "GetComPorts", "", "", 1, 0, 0, 0 },
	{ eUICommandCreateProcess, "CreateProcess", "", "", 0, 0, 0, 0 },
	{ eUICommandJoinFindGame, "JoinFindGame", "", "", 0, 0, 0, 0 },
	{ eUICommandEditBoxEmpty, "EditBoxEmpty", "", "", 0, 0, 0, 0 },
	{ eUICommandForceButtonDown, "ForceButtonDown", "", "", 0, 0, 0, 0 },
	{ eUICommandAddPhoneToList, "AddPhoneToList", "", "", 0, 0, 0, 0 },
	{ eUICommandDeleteEntry, "DeleteEntry", "", "", 0, 0, 0, 0 },
	{ eUICommandLoadPhoneInfo, "LoadPhoneInfo", "", "", 1, 0, 0, 0 },
	{ eUICommandSavePhoneInfo, "SavePhoneInfo", "", "", 0, 0, 0, 0 },
	{ eUICommandSavePhoneNumbers, "SavePhoneNumbers", "", "", 0, 0, 0, 0 },
	{ eUICommandLoadUserNames, "LoadUserNames", "", "", 1, 0, 0, 0 },
	{ eUICommandSaveUserNames, "SaveUserNames", "", "", 0, 0, 0, 0 },
	{ eUICommandStoreUserNames, "StoreUserNames", "", "", 0, 0, 0, 0 },
	{ eUICommandGetMapList, "GetMapList", "", "", 1, 0, 0, 0 },
	{ eUICommandGetMapFromList, "GetMapFromList", "", "", 0, 0, 1, 0 },
	{ eUICommandStaySelected, "StaySelected", "", "", 1, 0, 0, 0 },
	{ eUICommandStaySelectedSpecial, "StaySelectedSpecial", "", "", 0, 0, 1, 0 },
	{ eUICommandWigNetError, "WigNetError", "", "", 0, 0, 0, 0 },
	{ eUICommandStartRegisterProg, "StartRegisterProg", "", "", 0, 0, 0, 0 },
	{ eUICommandConnectToWWChat, "ConnectToWWChat", "", "", 0, 0, 0, 0 },
	{ eUICommandEnterLobby, "EnterLobby", "", "", 1, 0, 0, 0 },
	{ eUICommandStartGame, "StartGame", "", "", 0, 0, 0, 0 },
	{ eUICommandGetLobbyList, "GetLobbyList", "", "", 1, 0, 0, 0 },
	{ eUICommandRefreshLobbyList, "RefreshLobbyList", "", "", 0, 0, 0, 1 },
	{ eUICommandStartSession, "StartSession", "", "", 0, 0, 0, 0 },
	{ eUICommandJoinSession, "JoinSession", "", "", 0, 0, 0, 0 },
	{ eUICommandJoinSessionDbl, "JoinSessionDbl", "", "", 0, 0, 0, 0 },
	{ eUICommandReEnterLobby, "ReEnterLobby", "", "", 0, 0, 0, 0 },
	{ eUICommandBreakFromSession, "BreakFromSession", "", "", 0, 0, 0, 0 },
	{ eUICommandBreakFromLobby, "BreakFromLobby", "", "", 0, 0, 0, 0 },
	{ eUICommandEnterWWChat, "EnterWWChat", "", "", 0, 0, 0, 0 },
	{ eUICommandLeaveWWChat, "LeaveWWChat", "", "", 0, 0, 0, 0 },
	{ eUICommandBanUser, "BanUser", "", "", 0, 0, 0, 0 },
	{ eUICommandCreateWigNet, "CreateWigNet", "", "", 0, 0, 0, 0 },
	{ eUICommandDestroyWigNet, "DestroyWigNet", "", "", 0, 0, 0, 0 },
	{ eUICommandCloseSession, "CloseSession", "", "", 0, 0, 0, 0 },
	{ eUICommandReturnPageMessage, "ReturnPageMessage", "", "", 0, 0, 0, 0 },
	{ eUICommandLaunchDune2KLadder, "LaunchDune2KLadder", "", "", 0, 0, 0, 0 },
	{ eUICommandLaunchGameBrowse, "LaunchGameBrowse", "", "", 0, 0, 0, 0 },
	{ eUICommandLaunchChatHelp, "LaunchChatHelp", "", "", 0, 0, 0, 0 },
	{ eUICommandCancelDownload, "CancelDownload", "", "", 0, 0, 0, 0 },
	{ eUICommandAbortDownload, "AbortDownload", "", "", 0, 0, 0, 0 },
	{ eUICommandStartDownload, "StartDownload", "", "", 0, 0, 0, 0 },
	{ eUICommandDownloadFinished, "DownloadFinished", "", "", 0, 0, 0, 0 },
	{ eUICommandCopyUserToEditBoxes, "CopyUserToEditBoxes", "", "", 0, 0, 1, 0 },
	{ eUICommandJoinINetChannel, "JoinINetChannel", "", "", 0, 0, 0, 0 },
	{ eUICommandJoinPrivateGame, "JoinPrivateGame", "", "", 0, 0, 0, 0 },
	{ eUICommandCreateGameChannel, "CreateGameChannel", "", "", 0, 0, 0, 0 },
	{ eUICommandCreateChatChannel, "CreateChatChannel", "", "", 0, 0, 0, 0 },
	{ eUICommandCreateNewChannel, "CreateNewChannel", "", "", 0, 0, 0, 0 },
	{ eUICommandLeaveINetChannel, "LeaveINetChannel", "", "", 0, 0, 0, 0 },
	{ eUICommandRequestChatChannels, "RequestChatChannels", "", "", 0, 0, 0, 0 },
	{ eUICommandRequestGameChannels, "RequestGameChannels", "", "", 0, 0, 0, 0 },
	{ eUICommandRequestUserKick, "RequestUserKick", "", "", 0, 0, 0, 0 },
	{ eUICommandRequestGameStart, "RequestGameStart", "", "", 0, 0, 0, 0 },
	{ eUICommandRequestUserSquelch, "RequestUserSquelch", "", "", 0, 0, 0, 0 },
	{ eUICommandRequestFindUser, "RequestFindUser", "", "", 0, 0, 0, 0 },
	{ eUICommandRequestPageUser, "RequestPageUser", "", "", 0, 0, 0, 0 },
	{ eUICommandRefreshINetUserList, "RefreshINetUserList", "", "", 0, 0, 0, 1 },
	{ eUICommandRefreshINetChannelList, "RefreshINetChannelList", "", "", 0, 0, 0, 1 },
	{ eUICommandRefreshINetLobbyList, "RefreshINetLobbyList", "", "", 0, 0, 0, 0 },
	{ eUICommandSendINetMsgToAll, "SendINetMsgToAll", "", "", 0, 0, 0, 0 },
	{ eUICommandJumpToChannelScreen, "JumpToChannelScreen", "", "", 0, 0, 1, 0 },
	{ eUICommandAlterHandicap, "AlterHandicap", "", "", 0, 0, 1, 0 },
	{ eUICommandBackView, "BackView", "", "", 0, 0, 0, 0 },
	{ eUICommandHomeView, "HomeView", "", "", 0, 0, 0, 0 },
	{ eUICommandSendGameOptions, "SendGameOptions", "", "", 0, 0, 0, 0 },
	{ eUICommandPreviousMission, "PreviousMission", "", "", 0, 0, 0, 0 },
	{ eUICommandNextMission, "NextMission", "", "", 0, 0, 0, 0 },
	{ eUICommandSendInGameMsgTo, "SendInGameMsgTo", "", "", 0, 0, 0, 0 },
	{ eUICommandSendMsgToAll, "SendMsgToAll", "", "", 0, 0, 0, 0 },
	{ eUICommandSendUIMsgToAll, "SendUIMsgToAll", "", "", 0, 0, 0, 0 },
	{ eUICommandRefreshChatList, "RefreshChatList", "", "", 0, 0, 0, 1 },
	{ eUICommandRefreshValueS1, "RefreshValueS1", "", "", 0, 0, 0, 1 },
	{ eUICommandRefreshValueS2, "RefreshValueS2", "", "", 0, 0, 0, 1 },
	{ eUICommandRefreshValueS4, "RefreshValueS4", "", "", 0, 0, 0, 1 },
	{ eUICommandRefreshValueU1, "RefreshValueU1", "", "", 0, 0, 0, 1 },
	{ eUICommandRefreshValueU2, "RefreshValueU2", "", "", 0, 0, 0, 1 },
	{ eUICommandRefreshValueU4, "RefreshValueU4", "", "", 0, 0, 0, 1 },
	{ eUICommandRefreshValueBF, "RefreshValueBF", "", "", 0, 0, 0, 1 },
	{ eUICommandRefreshValueCH, "RefreshValueCH", "", "", 0, 0, 0, 1 },
	{ eUICommandGetValueU1MaxInit, "GetValueU1MaxInit", "", "", 1, 0, 0, 0 },
	{ eUICommandGetValueU2MaxInit, "GetValueU2MaxInit", "", "", 1, 0, 0, 0 },
	{ eUICommandGetValueU4MaxInit, "GetValueU4MaxInit", "", "", 1, 0, 0, 0 },
	{ eUICommandGetValueS1MaxInit, "GetValueS1MaxInit", "", "", 1, 0, 0, 0 },
	{ eUICommandGetValueS2MaxInit, "GetValueS2MaxInit", "", "", 1, 0, 0, 0 },
	{ eUICommandGetValueS4MaxInit, "GetValueS4MaxInit", "", "", 1, 0, 0, 0 },
	{ eUICommandGetValueS1Init, "GetValueS1Init", "", "", 1, 0, 0, 0 },
	{ eUICommandGetValueS2Init, "GetValueS2Init", "", "", 1, 0, 0, 0 },
	{ eUICommandGetValueS4Init, "GetValueS4Init", "", "", 1, 0, 0, 0 },
	{ eUICommandGetValueU1Init, "GetValueU1Init", "", "", 1, 0, 0, 0 },
	{ eUICommandGetValueU2Init, "GetValueU2Init", "", "", 1, 0, 0, 0 },
	{ eUICommandGetValueU4Init, "GetValueU4Init", "", "", 1, 0, 0, 0 },
	{ eUICommandGetValueBFInit, "GetValueBFInit", "", "", 1, 0, 0, 0 },
	{ eUICommandGetValueECInit, "GetValueECInit", "", "", 1, 0, 0, 0 },
	{ eUICommandGetStringInit, "GetStringInit", "", "", 1, 0, 0, 0 },
	{ eUICommandCheckIfValueS1Init, "CheckIfValueS1Init", "", "", 1, 0, 0, 0 },
	{ eUICommandCheckIfValueS2Init, "CheckIfValueS2Init", "", "", 1, 0, 0, 0 },
	{ eUICommandCheckIfValueS4Init, "CheckIfValueS4Init", "", "", 1, 0, 0, 0 },
	{ eUICommandCheckIfValueU1Init, "CheckIfValueU1Init", "", "", 1, 0, 0, 0 },
	{ eUICommandCheckIfValueU2Init, "CheckIfValueU2Init", "", "", 1, 0, 0, 0 },
	{ eUICommandCheckIfValueU4Init, "CheckIfValueU4Init", "", "", 1, 0, 0, 0 },
	{ eUICommandCheckIfValueBFInit, "CheckIfValueBFInit", "", "", 1, 0, 0, 0 },
	{ eUICommandCheckIfValueECInit, "CheckIfValueECInit", "", "", 1, 0, 0, 0 },
	{ eUICommandCheckIfValueS1, "CheckIfValueS1", "", "", 0, 0, 0, 0 },
	{ eUICommandCheckIfValueS2, "CheckIfValueS2", "", "", 0, 0, 0, 0 },
	{ eUICommandCheckIfValueS4, "CheckIfValueS4", "", "", 0, 0, 0, 0 },
	{ eUICommandCheckIfValueU1, "CheckIfValueU1", "", "", 0, 0, 0, 0 },
	{ eUICommandCheckIfValueU2, "CheckIfValueU2", "", "", 0, 0, 0, 0 },
	{ eUICommandCheckIfValueU4, "CheckIfValueU4", "", "", 0, 0, 0, 0 },
	{ eUICommandCheckIfValueBF, "CheckIfValueBF", "", "", 0, 0, 0, 0 },
	{ eUICommandCheckIfValueEC, "CheckIfValueEC", "", "", 0, 0, 0, 0 },
	{ eUICommandUnCheck, "UnCheck", "", "", 0, 0, 0, 0 },
	{ eUICommandCheck, "Check", "", "", 1, 0, 0, 0 },
	{ eUICommandGetStringIfValueS1Init, "GetStringIfValueS1Init", "", "", 1, 0, 0, 0 },
	{ eUICommandGetStringIfValueS2Init, "GetStringIfValueS2Init", "", "", 1, 0, 0, 0 },
	{ eUICommandGetStringIfValueS4Init, "GetStringIfValueS4Init", "", "", 1, 0, 0, 0 },
	{ eUICommandGetStringIfValueU1Init, "GetStringIfValueU1Init", "", "", 1, 0, 0, 0 },
	{ eUICommandGetStringIfValueU2Init, "GetStringIfValueU2Init", "", "", 1, 0, 0, 0 },
	{ eUICommandGetStringIfValueU4Init, "GetStringIfValueU4Init", "", "", 1, 0, 0, 0 },
	{ eUICommandGetStringIfValueBFInit, "GetStringIfValueBFInit", "", "", 1, 0, 0, 0 },
	{ eUICommandGetStringIfValueECInit, "GetStringIfValueECInit", "", "", 1, 0, 0, 0 },
	{ eUICommandSetValueS1AtEnd, "SetValueS1AtEnd", "", "", 0, 1, 0, 0 },
	{ eUICommandSetValueS2AtEnd, "SetValueS2AtEnd", "", "", 0, 1, 0, 0 },
	{ eUICommandSetValueS4AtEnd, "SetValueS4AtEnd", "", "", 0, 1, 0, 0 },
	{ eUICommandSetValueU1AtEnd, "SetValueU1AtEnd", "", "", 0, 1, 0, 0 },
	{ eUICommandSetValueU2AtEnd, "SetValueU2AtEnd", "", "", 0, 1, 0, 0 },
	{ eUICommandSetValueU4AtEnd, "SetValueU4AtEnd", "", "", 0, 1, 0, 0 },
	{ eUICommandSetValueBFAtEnd, "SetValueBFAtEnd", "", "", 0, 1, 0, 0 },
	{ eUICommandSetStringAtEnd, "SetStringAtEnd", "", "", 0, 1, 0, 0 },
	{ eUICommandSetValueS1Special, "SetValueS1Special", "", "", 0, 0, 1, 0 },
	{ eUICommandSetValueS1SpecialFrom, "SetValueS1SpecialFrom", "", "", 0, 0, 1, 0 },
	{ eUICommandSetValueS2Special, "SetValueS2Special", "", "", 0, 0, 1, 0 },
	{ eUICommandSetValueS2SpecialFrom, "SetValueS2SpecialFrom", "", "", 0, 0, 1, 0 },
	{ eUICommandSetValueS4Special, "SetValueS4Special", "", "", 0, 0, 1, 0 },
	{ eUICommandSetValueS4SpecialFrom, "SetValueS4SpecialFrom", "", "", 0, 0, 1, 0 },
	{ eUICommandSetValueU1Special, "SetValueU1Special", "", "", 0, 0, 1, 0 },
	{ eUICommandSetValueU1SpecialFrom, "SetValueU1SpecialFrom", "", "", 0, 0, 1, 0 },
	{ eUICommandSetValueU2Special, "SetValueU2Special", "", "", 0, 0, 1, 0 },
	{ eUICommandSetValueU2SpecialFrom, "SetValueU2SpecialFrom", "", "", 0, 0, 1, 0 },
	{ eUICommandSetValueU4Special, "SetValueU4Special", "", "", 0, 0, 1, 0 },
	{ eUICommandSetValueU4SpecialFrom, "SetValueU4SpecialFrom", "", "", 0, 0, 1, 0 },
	{ eUICommandSetValueBFSpecial, "SetValueBFSpecial", "", "", 0, 0, 1, 0 },
	{ eUICommandSetValueBFSpecialFrom, "SetValueBFSpecialFrom", "", "", 0, 0, 1, 0 },
	{ eUICommandSetValueECSpecial, "SetValueECSpecial", "", "", 0, 0, 1, 0 },
	{ eUICommandSetValueECSpecialFrom, "SetValueECSpecialFrom", "", "", 0, 0, 1, 0 },
	{ eUICommandSetStringSpecial, "SetStringSpecial", "", "", 0, 0, 1, 0 },
	{ eUICommandSetStringSpecialFrom, "SetStringSpecialFrom", "", "", 0, 0, 1, 0 },
	{ eUICommandSetFromUIStringSpecial, "SetFromUIStringSpecial", "", "", 0, 0, 1, 0 },
	{ eUICommandSetValueS1To, "SetValueS1To", "", "", 0, 0, 0, 0 },
	{ eUICommandSetValueS2To, "SetValueS2To", "", "", 0, 0, 0, 0 },
	{ eUICommandSetValueS4To, "SetValueS4To", "", "", 0, 0, 0, 0 },
	{ eUICommandSetValueU1To, "SetValueU1To", "", "", 0, 0, 0, 0 },
	{ eUICommandSetValueU2To, "SetValueU2To", "", "", 0, 0, 0, 0 },
	{ eUICommandSetValueU4To, "SetValueU4To", "", "", 0, 0, 0, 0 },
	{ eUICommandSetValueBFTo, "SetValueBFTo", "", "", 0, 0, 0, 0 },
	{ eUICommandSetValueECTo, "SetValueECTo", "", "", 0, 0, 0, 0 },
	{ eUICommandSetStringTo, "SetStringTo", "", "", 0, 0, 0, 0 },
	{ eUICommandSetFromUIValueS1To, "SetFromUIValueS1To", "", "", 0, 0, 0, 0 },
	{ eUICommandSetFromUIValueS2To, "SetFromUIValueS2To", "", "", 0, 0, 0, 0 },
	{ eUICommandSetFromUIValueS4To, "SetFromUIValueS4To", "", "", 0, 0, 0, 0 },
	{ eUICommandSetFromUIValueU1To, "SetFromUIValueU1To", "", "", 0, 0, 0, 0 },
	{ eUICommandSetFromUIValueU2To, "SetFromUIValueU2To", "", "", 0, 0, 0, 0 },
	{ eUICommandSetFromUIValueU4To, "SetFromUIValueU4To", "", "", 0, 0, 0, 0 },
	{ eUICommandSetFromUIBFValueTo, "SetFromUIBFValueTo", "", "", 0, 0, 0, 0 },
	{ eUICommandSetFromUIECValueTo, "SetFromUIECValueTo", "", "", 0, 0, 0, 0 },
	{ eUICommandSetFromUIStringTo, "SetFromUIStringTo", "", "", 0, 0, 0, 0 },
	{ eUICommandNoSpaces, "NoSpaces", "", "", 1, 0, 0, 0 },
	{ eUICommandNoLetters, "NoLetters", "", "", 1, 0, 0, 0 },
	{ eUICommandNoNumbers, "NoNumbers", "", "", 1, 0, 0, 0 },
	{ eUICommandNoOtherChars, "NoOtherChars", "", "", 1, 0, 0, 0 },
	{ eUICommandMaxCharacters, "MaxCharacters", "", "", 1, 0, 0, 0 },
	{ eUICommandNoHighlight, "NoHighlight", "", "", 1, 0, 0, 0 },
	{ eUICommandEnterActions, "EnterActions", "", "", 1, 0, 0, 0 },
	{ eUICommandParseEndCommands, "ParseEndCommands", "", "", 0, 0, 0, 0 },
	{ eUICommandUISaveGame, "UISaveGame", "", "", 0, 0, 0, 0 },
	{ eUICommandUICheckSaveGame, "UICheckSaveGame", "", "", 0, 0, 0, 0 },
	{ eUICommandLoadMission, "LoadMission", "", "", 0, 0, 0, 0 },
	{ eUICommandUILoadGame, "UILoadGame", "", "", 0, 0, 0, 0 },
	{ eUICommandGetGameSaves, "GetGameSaves", "", "", 1, 0, 0, 0 },
	{ eUICommandParseEditBox, "ParseEditBox", "", "", 0, 0, 0, 0 },
	{ eUICommandCopyToEditBox, "CopyToEditBox", "", "", 0, 0, 1, 0 },
	{ eUICommandCopyToEditBoxAll, "CopyToEditBox_All", "", "", 0, 0, 1, 0 },
	{ eUICommandDeleteGame, "DeleteGame", "", "", 0, 0, 0, 0 },
	{ eUICommandLoadSavedGame, "LoadSavedGame", "", "", 0, 0, 0, 0 },
	{ eUICommandPlaySample, "PlaySample", "", "", 0, 0, 0, 0 },
	{ eUICommandPlayCDTrack, "PlayCDTrack", "", "", 0, 0, 0, 0 },
	{ eUICommandStopCDTrack, "StopCDTrack", "", "", 0, 0, 0, 0 },
	{ eUICommandGetCDTracks, "GetCDTracks", "", "", 1, 0, 0, 0 },
	{ eUICommandGetToggleStatus, "GetToggleStatus", "", "", 1, 0, 0, 0 },
	{ eUICommandResetToggleButton, "ResetToggleButton", "", "", 0, 0, 0, 0 },
	{ eUICommandLoadGfxIfValueU1Is, "LoadGfxIfValueU1Is", "", "", 1, 0, 0, 0 },
	{ eUICommandRestartGame, "RestartGame", "", "", 0, 0, 0, 0 },
	{ eUICommandQuitMenu, "QuitMenu", "", "", 0, 0, 0, 0 },
	{ eUICommandBackMenuAndJumpTo, "BackMenuAndJumpTo", "", "", 0, 0, 0, 0 },
	{ eUICommandBackMenu, "BackMenu", "", "", 0, 0, 0, 0 },
	{ eUICommandGoBackMenu, "GoBackMenu", "", "", 0, 0, 0, 0 },
	{ eUICommandGoBackMenuAndJumpTo, "GoBackMenuAndJumpTo", "", "", 0, 0, 0, 0 },
	{ eUICommandJumpToMenu, "JumpToMenu", "", "", 0, 0, 0, 0 },
	{ eUICommandQuitAndJumpToMenu, "QuitAndJumpToMenu", "", "", 0, 0, 0, 0 },
	{ eUICommandRemoveMenu, "RemoveMenu", "", "", 0, 0, 0, 0 },
	{ eUICommandBackTo, "BackTo", "", "", 0, 0, 0, 0 },
	{ eUICommandBackToAndJumpTo, "BackToAndJumpTo", "", "", 0, 0, 0, 0 }
};

// 0x00515BB8
THighScoreRecord gHighScores[kHighScoreStoredEntries + 1] = {0};
// 0x005160E0
TImage *gScoreImages[eScoreBarImageEnemySpice + 1] = {0};
// 0x005160F8
bf gUIFileStarted = false;
// 0x004DEDA8
s4 gCreditsGlyphHeight = 10;
s4 gCreditsScrollStep = 1;
RECT gCreditsRect = { 0, 50, kInterfaceCanvasWidth, 350 };
s4 gCreditsLineSpacing = 5;
// 0x004DEDC4
s4 gScoreUnitCasualtyWeight = 150;
// 0x004DEDC8
s4 gScoreBuildingCasualtyWeight = 100;
// 0x004DEDCC
s4 gScoreSpiceWeight = 50;
// 0x004DEDD0 Never referenced.
s4 gScoreUnknown4DEDD0 = 35;
// 0x004DEDD4 Never referenced.
s4 gScoreUnknown4DEDD4 = 320;
// 0x004DEDD8 Never referenced.
s4 gScoreUnknown4DEDD8 = 160;
// 0x004DEDDC
s4 gScoreBarScale = 100;
// 0x004DEDE0 Never referenced.
s4 gScoreUnknown4DEDE0 = 16;
// 0x004DEDE4 Never referenced.
s4 gScoreUnknown4DEDE4 = 44;
// 0x004DEDE8 Never referenced.
s4 gScoreUnknown4DEDE8 = 56;

// NO_OUT_OF_LINE_COUNTERPART
inline void CInterface::RemoveButton(const ch *name)
{
	CButton *button = gUIMgr->FindButton(name, this);
	if (button) Remove(button);
}

// 0x004359A0
CInterface::CInterface(const ch *menuName, s2 stackIndex)
{
	gInterfaceHead = this;
	gInterfaceInitTick = GetTickCount();
	gInterfaceInitTick2 = gInterfaceInitTick;
	fInterfaceStackIndex = stackIndex;
	RECT *rect = &fRect;
	SetRect(rect, kInterfaceCanvasWidth, kInterfaceCanvasHeight, 0, 0);
	fMenuName = (ch *)MemoryAlloc(strlen(menuName) + 1, "CInterface() fMenuName");
	strcpy(fMenuName, menuName);
	bf movie = false;
	if (!strcmp(menuName, "MVE_ATREIDES") || !strcmp(menuName, "MVE_HARKONNEN") || !strcmp(menuName, "MVE_ORDOS"))
		movie = true;
	if (!strcmp(menuName, "LOADMISSION") && gUseCampaignSelection) {
		MemoryFree(fMenuName);
		fMenuName = (ch *)MemoryAlloc(strlen("HOUSESELECTION") + 1, "CInterface() fMenuName");
		strcpy(fMenuName, "HOUSESELECTION");
	}
	gMouseCursorId = 0;
	if (strcmp(fMenuName, "ABORTING") && strcmp(fMenuName, "WIN") && strcmp(fMenuName, "LOSE") &&
#if DUNE_PATCH <= 102
		strcmp(fMenuName, "LOADING") && strcmp(fMenuName, "DOWNLOADING_RESULTS") &&
#else
		strcmp(fMenuName, "LOADING") && strcmp(fMenuName, "DOWNLOADING_RESULTS") && strcmp(fMenuName, "DOWNLOADING_RESULTX") &&
#endif
		strcmp(fMenuName, "ENTERING_ONLINE") && strcmp(fMenuName, "FOUND_PLAYERS") && strcmp(fMenuName, "NOT_ALL_FOUND") &&
		strcmp(fMenuName, "FAILED_MP_CONNECT"))
		fNonTransitionMenu = 1;
	else
		fNonTransitionMenu = 0;
	fLeftPressed = 0;
	fLeftReleased = 0;
	fRedrawBackground = 1;
	fBackImage = NULL;
	fBackImageName = (ch *)MemoryAlloc(sizeof("NONE"), "CInterface() fBackImageName");
	strcpy(fBackImageName, "NONE");
	for (s4 i = 0; i < ARRAY_SIZE(fButtons); i++)
		fButtons[i] = NULL;
	for (i = 0; i < ARRAY_SIZE(fToggleButtons); i++)
		fToggleButtons[i] = NULL;
	for (i = 0; i < ARRAY_SIZE(fGroupBoxes); i++)
		fGroupBoxes[i] = NULL;
	for (i = 0; i < ARRAY_SIZE(fListBoxes); i++)
		fListBoxes[i] = NULL;
	for (i = 0; i < ARRAY_SIZE(fCheckBoxes); i++)
		fCheckBoxes[i] = NULL;
	for (i = 0; i < ARRAY_SIZE(fMultiStateBoxes); i++)
		fMultiStateBoxes[i] = NULL;
	for (i = 0; i < ARRAY_SIZE(fEditBoxes); i++)
		fEditBoxes[i] = NULL;
	for (i = 0; i < ARRAY_SIZE(fTextBoxes); i++)
		fTextBoxes[i] = NULL;
	for (i = 0; i < ARRAY_SIZE(fValueBars); i++)
		fValueBars[i] = NULL;
	for (i = 0; i < ARRAY_SIZE(fAnimations); i++)
		fAnimations[i] = NULL;
	for (i = 0; i < ARRAY_SIZE(fMovies); i++)
		fMovies[i] = NULL;
	if (strcmp(fMenuName, "CNV_BINARY")) {
		fMenuID = -1;
		if (!strcmp(fMenuName, "RECAP")) {
			/// #BUG house is uninitialized for out-of-domain side IDs.
			ch house;
			switch (gSideId) {
			case eCampaignHouseAtreides: house = 'A'; break;
			case eCampaignHouseHarkonnen: house = 'H'; break;
			case eCampaignHouseOrdos: house = 'O'; break;
			}
			MemoryFree(fMenuName);
			fMenuName = (ch *)MemoryAlloc(strlen("IG  MIS.UID") + 1, "CInterface() fMenuName");
			if (gReadBinaryUIData)
				sprintf(fMenuName, "IG%c%dMIS.UIL", house, gMissionNumber);
			else
				sprintf(fMenuName, "IG%c%dMIS.UID", house, gMissionNumber);
			LoadUI(fMenuName);
		} else if (!strcmp(fMenuName, "PRECAP")) {
			ch house;
			switch (gSideId) {
			case eCampaignHouseAtreides: house = 'A'; break;
			case eCampaignHouseHarkonnen: house = 'H'; break;
			case eCampaignHouseOrdos: house = 'O'; break;
			}
			MemoryFree(fMenuName);
			fMenuName = (ch *)MemoryAlloc(strlen("L  MIS.UID") + 1, "CInterface() fMenuName");
			if (gReadBinaryUIData)
				sprintf(fMenuName, "L%c%dMIS.UIL", house, gMissionNumber);
			else
				sprintf(fMenuName, "L%c%dMIS.UID", house, gMissionNumber);
			LoadUI(fMenuName);
		} else {
			fMenuID = GetMenuID(fMenuName);
			LoadUI(gMenuTable[fMenuID]->file);
		}
		fIsGlobeMenu = 0;
		fIsCreditsMenu = 0;
		fIsScoreMenu = 0;
		if (!strcmp(fMenuName, "SCORE") || !strcmp(fMenuName, "SCORE_SINGLE")) {
			fIsScoreMenu = 1;
			if (gGameType == GameTypeCampaign)
				CreateScore(this);
			else
				CreateMPScore(this);
		} else if (!strcmp(fMenuName, "CREDITS")) {
			fIsCreditsMenu = 1;
			CreateCredits(this);
		} else if (!strcmp(fMenuName, "GLOBE")) {
			fIsGlobeMenu = 1;
			CreateGlobe(this);
		}
		if (strcmp(fMenuName, "HOSTHEADTOHEAD") && strcmp(fMenuName, "CLIENTMULTIPLAYER") &&
			strcmp(fMenuName, "HOST_MP2") && strcmp(fMenuName, "JOIN_MP2") && strcmp(fMenuName, "IPXLOBBY") &&
			strcmp(fMenuName, "INETLOBBY") && strcmp(fMenuName, "CHATSERVER"))
			fIsMultiplayerMenu = 0;
		else
			fIsMultiplayerMenu = 1;
		if (!strcmp(fMenuName, "WIN") || !strcmp(fMenuName, "LOSE") || !strcmp(fMenuName, "ABORTING"))
			gIsNetworkGame = false;
		fRefreshObjectsPending = 0;
		gUIMgr->fMenuFadeMode = eUIMenuFadeReveal;
		s4 left = rect->left;
		s4 top = rect->top;
		s4 right = rect->right;
		s4 bottom = rect->bottom;
		gUIMgr->SetFadeRect(left, top, right, bottom);
		if (fMenuID >= 0)
			gUIMgr->fMenuFadeMode = gMenuTable[fMenuID]->enteringFade;
		gUIMgr->SetfFadePhase(0);
		gUIMgr->fInputBlocked = true;
		SetMouseState(false);
		gUIMgr->fFadeEntering = true;
		CButton *button;
		if (!strcmp(fMenuName, "GLOBE") && !gDebugOn) {
			RemoveButton("prev");
			RemoveButton("next");
		}
		if (!strcmp(fMenuName, "MAINMENU")) {
			if (!gDebugOn) {
				RemoveButton("startNewGame");
			}
			if (gMultiplayerEnabled) {
				s4 x = 250;
				s4 y = 220;
				s4 width = 140;
				s4 height = 20;
				button = gUIMgr->FindButton("startMultiplayer", this);
				if (button) {
					x = button->GetfXPos();
					y = button->GetfYPos();
					width = button->GetfWidth();
					height = button->GetfHeight();
					Remove(button);
				}
				button = AddButton("practice", x, y, width, height, GetTextID("Practice"),
					GetColourID("LightRed"), GetColourID("VDarkRed"), GetColourID("Red"), GetColourID("DarkRed"),
					GetColourID("ButtonUpColour"), GetColourID("ButtonDownColour"), "but4_up", "but4_dn", 0);
				button->AddCommand(eUICommandSetValueS2To, "gNetNetworkType", "0", "");
				button->AddCommand(eUICommandSetValueECTo, "gGameType", "GameTypeSkirmish", "");
				button->AddCommand(eUICommandJumpToMenu, "SKIRMISH", "", "");
			}
		} else if (!strcmp(fMenuName, "MULTIPLAYERTYPE")) {
			if (!gModemNotAvailable) {
				button = gUIMgr->FindButton("serialModem", this);
				s4 x = 250;
				s4 y = 200;
				s4 width = 140;
				s4 height = 20;
				if (button) {
					x = button->GetfXPos();
					y = button->GetfYPos();
					width = button->GetfWidth();
					height = button->GetfHeight();
					Remove(button);
				}
				button = AddButton("null", x, y, width, height, GetTextID("NullModem"),
					GetColourID("LightRed"), GetColourID("VDarkRed"), GetColourID("Red"), GetColourID("DarkRed"),
					GetColourID("ButtonUpColour"), GetColourID("ButtonDownColour"), "but1_up", "but1_dn", 0);
				button->AddCommand(eUICommandCreateWigNet, "", "", "");
				button->AddCommand(eUICommandSetValueS2To, "gNetNetworkType", "3", "");
				button->AddCommand(eUICommandSetValueECTo, "gGameType", "GameTypeSerial", "");
				button->AddCommand(eUICommandJumpToMenu, "SERIALLOBBY", "", "");
			}
			if (!gIPXNotAvailable) {
				RemoveButton("network");
			}
			if (!gUDPNotAvailable) {
				RemoveButton("internet");
			}
		}
		if (!strcmp(fMenuName, "HOSTINETGAME") && gTournamentGame) {
			CValueBar *bar = gUIMgr->FindValueBar("aiBar", this);
			if (bar) {
				bar->SetUpperLimit(0);
				gNetAIPlayers = 0;
			}
		}
		if (!strcmp(fMenuName, "IPXLOBBY") || !strcmp(fMenuName, "HOST_MP2") || !strcmp(fMenuName, "JOIN_MP2")) {
			if (strcmp(gNetPlayerName, GetTextString(GetTextID("NoName"), true))) {
				CEditBox *nameEdit = gUIMgr->FindEditBox("nameEdit", this);
				CEditBox *chat = gUIMgr->FindEditBox("chat", this);
				if (nameEdit && chat) {
					nameEdit->SetfFocused(0);
					chat->SetfFocused(1);
				}
			}
		}
	}
}

// 0x00437040
CInterface::~CInterface(void)
{
	if (!strlen(gNetPlayerName))
		strcpy(gNetPlayerName, GetTextString(GetTextID("NONAME"), true));
	gMouseLeftHeld = 0;
	gMouseLeftPressPending = 0;
	bf binary = false;
	if (fMenuName) {
		if (!strcmp(fMenuName, "CNV_BINARY"))
			binary = true;
		if (!strcmp(fMenuName, "INETLOBBY") && gDisconnectWOLOnLobbyClose) {
			DisconnectFromWestwoodChat();
		} else if (!strcmp(fMenuName, "SCORE") && gGameType == GameTypeInternet) {
			CreateWigNet();
			gNetNetworkType = WIGNET_INET;
			gUIMgr->QueueMenu(eUICommandJumpToMenu, "INETLOBBY", NULL);
		}
		MemoryFree(fMenuName);
	}
	if (fBackImageName)
		MemoryFree(fBackImageName);
	if (fBackImage) {
		FreeTImage(fBackImage);
		fBackImage = NULL;
	}
	for (s4 i = 0; i < ARRAY_SIZE(fButtons); i++) {
		if (fButtons[i])
			delete fButtons[i];
	}
	for (i = 0; i < ARRAY_SIZE(fToggleButtons); i++) {
		if (fToggleButtons[i])
			delete fToggleButtons[i];
	}
	for (i = 0; i < ARRAY_SIZE(fGroupBoxes); i++) {
		if (fGroupBoxes[i])
			delete fGroupBoxes[i];
	}
	for (i = 0; i < ARRAY_SIZE(fListBoxes); i++) {
		if (fListBoxes[i])
			delete fListBoxes[i];
	}
	for (i = 0; i < ARRAY_SIZE(fCheckBoxes); i++) {
		if (fCheckBoxes[i])
			delete fCheckBoxes[i];
	}
	for (i = 0; i < ARRAY_SIZE(fMultiStateBoxes); i++) {
		if (fMultiStateBoxes[i])
			delete fMultiStateBoxes[i];
	}
	for (i = 0; i < ARRAY_SIZE(fEditBoxes); i++) {
		if (fEditBoxes[i])
			delete fEditBoxes[i];
	}
	for (i = 0; i < ARRAY_SIZE(fTextBoxes); i++) {
		if (fTextBoxes[i])
			delete fTextBoxes[i];
	}
	for (i = 0; i < ARRAY_SIZE(fValueBars); i++) {
		if (fValueBars[i])
			delete fValueBars[i];
	}
	for (i = 0; i < ARRAY_SIZE(fAnimations); i++) {
		if (fAnimations[i])
			delete fAnimations[i];
	}
	for (i = 0; i < ARRAY_SIZE(fMovies); i++) {
		if (fMovies[i])
			delete fMovies[i];
	}
	if (fIsGlobeMenu)
		DeleteGlobe();
	else if (fIsScoreMenu)
		SaveScoresClearImages();
	else if (fIsCreditsMenu)
		DeleteCredits();
	if (!binary) {
		gUIMgr->fMenuFadeMode = eUIMenuFadeDarken;
		if (fMenuID >= 0) {
			gUIMgr->fMenuFadeMode = gMenuTable[fMenuID]->leavingFade;
			s4 left = fRect.left;
			s4 right = fRect.right;
			s4 top = fRect.top;
			s4 bottom = fRect.bottom;
			gUIMgr->SetFadeRect(left, top, right, bottom);
		}
		gUIMgr->SetfFadePhase(0);
		gUIMgr->fInputBlocked = true;
		SetMouseState(false);
		gUIMgr->fFadeEntering = false;
	}
}

// 0x00437480
void CInterface::OnMouseLeftDoubleClick(POINT pt)
{
	if (gUIMgr->fInputBlocked)
		return;
	for (s4 i = 0; i < ARRAY_SIZE(fListBoxes); i++) {
		if (fListBoxes[i] && fListBoxes[i]->IsMouseOverObject(pt)) {
			fListBoxes[i]->HandleMouseClick(pt, true);
		}
	}
}

// 0x004374D0
void CInterface::OnMouseRightDoubleClick(POINT pt)
{
	if (gUIMgr->fInputBlocked)
		return;
	for (s4 i = 0; i < ARRAY_SIZE(fListBoxes); i++) {
		if (fListBoxes[i] && fListBoxes[i]->IsMouseOverObject(pt)) {
			fListBoxes[i]->HandleMouseClick(pt, false);
		}
	}
}

// 0x00437520
void CInterface::OnMouseMove(POINT pt)
{
	fCursorPosition.x = pt.x;
	fCursorPosition.y = pt.y;
	for (s4 i = 0; i < ARRAY_SIZE(fButtons); i++) {
		if (fButtons[i] && fButtons[i]->GetfPressed())
			fButtons[i]->OnMouseMove(pt);
	}
	for (i = 0; i < ARRAY_SIZE(fToggleButtons); i++) {
		if (fToggleButtons[i] && fToggleButtons[i]->GetfPressed())
			fToggleButtons[i]->OnMouseMove(pt);
	}
	for (i = 0; i < ARRAY_SIZE(fListBoxes); i++) {
		if (fListBoxes[i]) {
			if (fListBoxes[i]->GetfDragging())
				fListBoxes[i]->OnMouseMove(pt);
			fListBoxes[i]->UpdateMouseHighlight(pt);
		}
	}
	for (i = 0; i < ARRAY_SIZE(fValueBars); i++) {
		if (fValueBars[i] && fValueBars[i]->GetfDragging())
			fValueBars[i]->OnMouseMove(pt);
	}
}

// 0x00437600
void CInterface::OnMouseLeftUp(POINT pt)
{
	if (gUIMgr->fInputBlocked || (!GetMouseState() && gGameState != GameStateMainLoop))
		return;
	fLeftPressed = 0;
	fLeftReleased = 1;
	fLeftUpPosition.x = pt.x;
	fLeftUpPosition.y = pt.y;
	if (IsCurrentlyShown("HOSTINETGAME") && !gInternetSettingsWritable)
		return;
	for (s4 i = 0; i < ARRAY_SIZE(fButtons); i++) {
		if (fButtons[i] && fButtons[i]->GetfPressed()) {
			if (fButtons[i]->IsMouseOverObject(pt) && !fButtons[i]->GetfDisabled()) {
				gUIMgr->PlayMissionStateSound("BUTTON");
				fButtons[i]->ParseCommands(0);
			}
			fButtons[i]->OnMouseLeftUp(0);
		}
	}
	for (i = 0; i < ARRAY_SIZE(fToggleButtons); i++) {
		if (fToggleButtons[i] && fToggleButtons[i]->GetfPressed()) {
			if (fToggleButtons[i]->IsMouseOverObject(pt)) {
				gUIMgr->PlayMissionStateSound("BUTTON");
				fToggleButtons[i]->ParseCommands(0);
			}
			fToggleButtons[i]->OnMouseLeftUp(0);
		}
	}
	for (i = 0; i < ARRAY_SIZE(fListBoxes); i++) {
		if (fListBoxes[i]) {
			if (fListBoxes[i]->GetfDragging())
				fListBoxes[i]->SetfDragging(0);
			fListBoxes[i]->OnMouseLeftUp(pt);
		}
	}
	for (i = 0; i < ARRAY_SIZE(fValueBars); i++) {
		if (fValueBars[i]) fValueBars[i]->OnMouseLeftUp();
	}
}

// 0x00437840
void CInterface::OnMouseLeftDown(POINT pt)
{
	if (gUIMgr->fInputBlocked || (!GetMouseState() && gGameState != GameStateMainLoop))
		return;
	fLeftPressed = 1;
	fLeftReleased = 0;
	fLeftDownPosition.x = pt.x;
	fLeftDownPosition.y = pt.y;
	if (IsCurrentlyShown("HOSTINETGAME") && !gInternetSettingsWritable)
		return;
	for (s4 i = 0; i < ARRAY_SIZE(fButtons); i++) {
		if (fButtons[i] && fButtons[i]->IsMouseOverObject(pt)) {
			fButtons[i]->SetfPressed(1);
		}
	}
	for (i = 0; i < ARRAY_SIZE(fToggleButtons); i++) {
		if (fToggleButtons[i] && fToggleButtons[i]->IsMouseOverObject(pt)) {
			fToggleButtons[i]->SetfPressed(1);
		}
	}
	for (i = 0; i < ARRAY_SIZE(fListBoxes); i++) {
		if (fListBoxes[i] && fListBoxes[i]->IsMouseOverObject(pt))
			fListBoxes[i]->HandleMouseClick(pt, false);
	}
	for (i = 0; i < ARRAY_SIZE(fCheckBoxes); i++) {
		if (fCheckBoxes[i] && fCheckBoxes[i]->IsMouseOverObject(pt))
			fCheckBoxes[i]->OnMouseLeftDown();
	}
	for (i = 0; i < ARRAY_SIZE(fMultiStateBoxes); i++) {
		if (fMultiStateBoxes[i] && fMultiStateBoxes[i]->IsMouseOverObject(pt))
			fMultiStateBoxes[i]->OnMouseLeftDown();
	}
	for (u2 index = 0; index < ARRAY_SIZE(fEditBoxes); index++) {
		if (fEditBoxes[index] && fEditBoxes[index]->IsMouseOverObject(pt)) {
			fEditBoxes[index]->SetfFocused(1);
			for (u1 other = 0; other < ARRAY_SIZE(fEditBoxes); other++) {
				if (fEditBoxes[other] && index != other) fEditBoxes[other]->SetfFocused(0);
			}
		}
	}
	for (i = 0; i < ARRAY_SIZE(fValueBars); i++) {
		if (fValueBars[i] && fValueBars[i]->IsMouseOverObject(pt))
			fValueBars[i]->OnMouseLeftDown(pt);
	}
	if (fIsGlobeMenu)
		LoadGlobeMissionAt(gMousePos.x, gMousePos.y);
	else if (fIsCreditsMenu)
		OnChar(VK_ESCAPE);
}

// 0x00437AF0
void CInterface::OnMouseRightUp(POINT pt)
{
	if (gUIMgr->fInputBlocked || (!GetMouseState() && gGameState != GameStateMainLoop))
		return;
	for (s4 i = 0; i < ARRAY_SIZE(fListBoxes); i++) {
		if (fListBoxes[i] && fListBoxes[i]->IsMouseOverObject(pt))
			fListBoxes[i]->HandleEntrySelection(0, false);
	}
}

// 0x00437B60
void CInterface::AddBackground(const ch *name)
{
	ch filename[200];
	u1 palette[1024];
	if (fBackImage) {
		FreeTImage(fBackImage);
		fBackImage = NULL;
	}
	if (fBackImageName) {
		MemoryFree(fBackImageName);
		fBackImageName = NULL;
	}
	/// #BUG If the background name allocation returns NULL, opening the menu dereferences it.
	fBackImageName = (ch *)MemoryAlloc(strlen(name) + 1, "CInterface() fBackImageName");
	strcpy(fBackImageName, name);
	if (strncmp(fBackImageName, "NONE", sizeof("NONE") - 1)) {
		sprintf(filename, "UI_gfx\\%s", fBackImageName);
		if (gBitsPerPixel == eImageBitDepthIndexed8) {
			if (!gImagePalette)
				gImagePalette = (u1 *)MemoryAlloc(768, "CInterface::AddBackground");
			u1 *destination = gImagePalette;
			GetPaletteFromBMP(filename, palette);
			for (s4 i = 0; i < 256; i++) {
				*destination++ = palette[i * 4 + 2] >> 2;
				*destination++ = palette[i * 4 + 1] >> 2;
				*destination++ = palette[i * 4] >> 2;
			}
		}
		fBackImage = CreateImageFromFile(filename, 0);
		if (gBitsPerPixel == eImageBitDepthIndexed8)
			SetPalette(gImagePalette);
		/// #BUG No null check on the image.
		s4 right = fBackImage->width - 1;
		s4 bottom = fBackImage->height - 1;
		if (fRect.left > 0)
			fRect.left = 0;
		if (right > fRect.right)
			fRect.right = right;
		if (fRect.top > 0)
			fRect.top = 0;
		if (bottom > fRect.bottom)
			fRect.bottom = bottom;
	}
}

// NO_OUT_OF_LINE_COUNTERPART
inline void CInterface::UpdateRect(CUIObject *object)
{
	s4 left = object->GetfXPos();
	s4 right = left + object->GetfWidth();
	s4 top = object->GetfYPos();
	s4 bottom = top + object->GetfHeight();
	if (left < fRect.left)
		fRect.left = left;
	if (right > fRect.right)
		fRect.right = right;
	if (top < fRect.top)
		fRect.top = top;
	if (bottom > fRect.bottom)
		fRect.bottom = bottom;
}

// 0x00437CE0
CButton *CInterface::AddButton(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 text,
	s4 highlightColour, s4 shadowColour, s4 upColour, s4 downColour, s4 fontUpColour, s4 fontDownColour,
	const ch *upImage, const ch *downImage, s4 font)
{
	for (u2 index = 0; index < ARRAY_SIZE(fButtons); index++) {
		if (!fButtons[index]) {
			fButtons[index] = new CButton(id, x, y, width, height, text, highlightColour, shadowColour,
				upColour, downColour, fontUpColour, fontDownColour, upImage, downImage, font);
			/// #BUG No null check on the allocation.
			UpdateRect(fButtons[index]);
			return fButtons[index];
		}
	}
	DebugFatal("CInterface::AddButton", "No free slot");
	return NULL;
}

// 0x00437E00
CToggleButton *CInterface::AddToggleButton(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 upText, s4 downText,
	s4 highlightColour, s4 shadowColour, s4 upColour, s4 downColour, s4 fontUpColour, s4 fontDownColour,
	const ch *upImage, const ch *downImage, s4 font)
{
	for (u2 index = 0; index < ARRAY_SIZE(fToggleButtons); index++) {
		if (!fToggleButtons[index]) {
			fToggleButtons[index] = new CToggleButton(id, x, y, width, height, upText, downText,
				highlightColour, shadowColour, upColour, downColour, fontUpColour, fontDownColour, upImage, downImage, font);
			UpdateRect(fToggleButtons[index]);
			return fToggleButtons[index];
		}
	}
	DebugFatal("CInterface::AddToggleButton", "No free slot");
	return NULL;
}

// 0x00437F30
CGroupBox *CInterface::AddGroupBox(const ch *id, POINT position, SIZE size,
	s4 backgroundColour, s4 borderColour, const ch *backImage)
{
	for (u2 index = 0; index < ARRAY_SIZE(fGroupBoxes); index++) {
		if (!fGroupBoxes[index]) {
			fGroupBoxes[index] = new CGroupBox(id, position.x, position.y, size.cx, size.cy, backgroundColour, borderColour, backImage);
			/// #BUG No null check on the allocation.
			UpdateRect(fGroupBoxes[index]);
			return fGroupBoxes[index];
		}
	}
	DebugFatal("CInterface::AddGroupBox", "No free slot");
	return NULL;
}

// 0x00438030
CListBox *CInterface::AddListBox(const ch *id, s4 x, s4 y, s4 width, s4 height,
	s4 backgroundColour, s4 fontColour, s4 frameColour, s4 highlightColour, s4 highlight, s4 shadow, s4 buttonUpColour, s4 buttonDownColour,
	s4 emptySlot, s4 multiSelect, s4 crop, const ch *backImage, const ch *scrollBarImage,
	const ch *topUpImage, const ch *topDownImage, const ch *bottomUpImage, const ch *bottomDownImage, s4 font)
{
	for (u2 index = 0; index < ARRAY_SIZE(fListBoxes); index++) {
		if (!fListBoxes[index]) {
			fListBoxes[index] = new CListBox(id, x, y, width, height, backgroundColour, fontColour, frameColour, highlightColour,
				highlight, shadow, buttonUpColour, buttonDownColour, emptySlot, multiSelect, crop,
				backImage, scrollBarImage, topUpImage, topDownImage, bottomUpImage, bottomDownImage, font);
			UpdateRect(fListBoxes[index]);
			return fListBoxes[index];
		}
	}
	DebugFatal("CInterface::AddListBox", "No free slot");
	return NULL;
}

// 0x00438180
CCheckBox *CInterface::AddCheckBox(const ch *id, s4 x, s4 y, s4 width, s4 height,
	s4 borderAndUncheckedTextColour, s4 checkedFillAndTextColour, s4 uncheckedFillColour, const ch *checkedImage, const ch *uncheckedImage)
{
	for (u2 index = 0; index < ARRAY_SIZE(fCheckBoxes); index++) {
		if (!fCheckBoxes[index]) {
			fCheckBoxes[index] = new CCheckBox(id, x, y, width, height, borderAndUncheckedTextColour, checkedFillAndTextColour, uncheckedFillColour, checkedImage, uncheckedImage);
			UpdateRect(fCheckBoxes[index]);
			return fCheckBoxes[index];
		}
	}
	DebugFatal("CInterface::AddCheckBox", "No free slot");
	return NULL;
}

// 0x00438290
CMultiStateBox *CInterface::AddMultiStateBox(const ch *id, s4 x, s4 y, s4 width, s4 height,
	s4 borderColour, u1 stateCount, s4 *stateColours, ch **stateImages)
{
	for (u2 index = 0; index < ARRAY_SIZE(fMultiStateBoxes); index++) {
		if (!fMultiStateBoxes[index]) {
			fMultiStateBoxes[index] = new CMultiStateBox(id, x, y, width, height, borderColour, stateCount, stateColours, stateImages);
			UpdateRect(fMultiStateBoxes[index]);
			return fMultiStateBoxes[index];
		}
	}
	DebugFatal("CInterface::AddMultiStateBox", "No free slot");
	return NULL;
}

// 0x00438390
CEditBox *CInterface::AddEditBox(const ch *id, POINT position, SIZE size,
	s4 backgroundColour, s4 borderColour, s4 textColour, s4 focused, s4 font)
{
	for (u2 index = 0; index < ARRAY_SIZE(fEditBoxes); index++) {
		if (!fEditBoxes[index]) {
			fEditBoxes[index] = new CEditBox(id, position.x, position.y, size.cx, size.cy, backgroundColour, borderColour, textColour, focused, font);
			/// #BUG No null check on the allocation.
			UpdateRect(fEditBoxes[index]);
			return fEditBoxes[index];
		}
	}
	DebugFatal("CInterface::AddEditBox", "No free slot");
	return NULL;
}

// 0x004384A0
CTextBox *CInterface::AddTextBox(const ch *id, POINT location, SIZE size,
	s4 backgroundColour, s4 lowerEdgeColour, s4 upperEdgeColour, s4 textColour, s4 textID, s4 alignment, bf underline, s4 font)
{
	for (u2 index = 0; index < ARRAY_SIZE(fTextBoxes); index++) {
		if (!fTextBoxes[index]) {
			fTextBoxes[index] = new CTextBox(id, location.x, location.y, size.cx, size.cy, backgroundColour, lowerEdgeColour, upperEdgeColour, textColour,
				textID, alignment, underline, font);
			/// #BUG No null check on the allocation.
			UpdateRect(fTextBoxes[index]);
			const ch *text = GetTextString(textID, true);
			if (GL_GetStringWidth(text, fTextBoxes[index]->GetfFont()) >= (u4)size.cx) {
				bf noSeparator = true;
				for (u4 scan = 0; scan < strlen(text); scan++) {
					if (text[scan] == ' ' || text[scan] == kUITextLineBreak || !text[scan])
						noSeparator = false;
				}
				if (noSeparator)
					DebugFatal("CInterface::AddTextBox", "The string '%s' is too long.\nHas to fit within %d pixels.", text, size.cx);
				u4 lastFit = 0;
				u4 position = 0;
				u1 lineNumber = 1;
				bf finished = false;
				bf firstLineSet = false;
				bf split;
				u4 length;
				ch line[1000];
				do {
					text += lastFit;
					split = false;
					do {
						while (text[position] != kUITextLineBreak && text[position] != ' ' && text[position])
							position++;
						if (text[position] == ' ') {
							position++;
						} else if (text[position] == kUITextLineBreak) {
							position++;
							strcpy(line, "");
							split = true;
							for (length = 0; length < position; length++)
								line[length] = text[length];
							line[length] = 0;
							if (GL_GetStringWidth(line, fTextBoxes[index]->GetfFont()) < (u4)size.cx)
								lastFit = position;
							else
								position = lastFit;
						}
						strcpy(line, "");
						for (length = 0; length < position; length++)
							line[length] = text[length];
						line[length] = 0;
						if (!split && GL_GetStringWidth(line, fTextBoxes[index]->GetfFont()) < (u4)size.cx &&
							lastFit != position) {
							lastFit = position;
						} else {
							if (lastFit == position && !split)
								finished = true;
							strcpy(line, "");
							split = true;
							for (length = 0; length < lastFit; length++)
								line[length] = text[length];
							line[length] = 0;
							text += lastFit;
							ch *trimmed = line;
							while (*trimmed == ' ' || *trimmed == kUITextLineBreak)
								trimmed++;
							/// #BUG No empty-string guard; can read before the trimmed string.
							while (trimmed[strlen(trimmed) - 1] == ' ' || trimmed[strlen(trimmed) - 1] == kUITextLineBreak)
								trimmed[strlen(trimmed) - 1] = 0;
							lastFit = 0;
							position = 0;
							if (!firstLineSet) {
								firstLineSet = true;
								fTextBoxes[index]->SetText(trimmed);
							} else {

								if (index + lineNumber == ARRAY_SIZE(fTextBoxes))
									DebugFatal("CInterface::AddTextBox", "No free slot for split-lined TextBox");
								location.y += size.cy;
								CTextBox *extra = new CTextBox(id, location.x, location.y, size.cx, size.cy, backgroundColour, lowerEdgeColour, upperEdgeColour, textColour,
									textID, alignment, underline, fTextBoxes[index]->GetfFont());
								fTextBoxes[index + lineNumber] = extra;
								UpdateRect(extra);
								fTextBoxes[index + lineNumber]->SetText(trimmed);
								lineNumber++;
							}
						}
					} while (!split);
				} while (!finished);
			}
			return fTextBoxes[index];
		}
	}
	DebugFatal("CInterface::AddTextBox", "No free slot");
	return NULL;
}

// 0x00438AD0
CValueBar *CInterface::AddValueBar(const ch *id, s4 x, s4 y, s4 width, s4 height,
	s4 regionColour, s4 thumbColour, s4 highlightColour, s4 shadowColour, s4 valueTextColour, s4 valueBackgroundColour,
	u4 minimum, u4 maximum, s4 step, u4 value, bf showValue,
	const ch *regionImage, const ch *barImage, s4 font)
{
	for (u2 index = 0; index < ARRAY_SIZE(fValueBars); index++) {
		if (!fValueBars[index]) {
			fValueBars[index] = new CValueBar(id, x, y, width, height, regionColour, thumbColour, highlightColour, shadowColour,
				valueTextColour, valueBackgroundColour, minimum, maximum, step, value, showValue, regionImage, barImage, font);
			UpdateRect(fValueBars[index]);
			return fValueBars[index];
		}
	}
	DebugFatal("CInterface::AddValueBar", "No free slot");
	return NULL;
}

// 0x00438C10
CAnimation *CInterface::AddAnimations(const ch *id, POINT position, SIZE size, const ch *resource,
	u4 fps, bf hideWhenFinished)
{
	for (u2 index = 0; index < ARRAY_SIZE(fAnimations); index++) {
		if (!fAnimations[index]) {
			fAnimations[index] = new CAnimation(id, position.x, position.y, size.cx, size.cy, resource, fps, hideWhenFinished);
			/// #BUG No null check on the allocation.
			UpdateRect(fAnimations[index]);
			return fAnimations[index];
		}
	}
	DebugFatal("CInterface::AddAnimations", "No free slot");
	return NULL;
}

// 0x00438D10
CMovie *CInterface::AddMovie(const ch *id, s4 x, s4 y, s4 width, s4 height)
{
	for (u2 index = 0; index < ARRAY_SIZE(fMovies); index++) {
		if (!fMovies[index]) {
			fMovies[index] = new CMovie(id, x, y, width, height);
			/// #BUG No null check on the allocation.
			UpdateRect(fMovies[index]);
			return fMovies[index];
		}
	}
	DebugFatal("CInterface::AddMovie", "No free slot");
	return NULL;
}

// 0x00438E00
void CInterface::Remove(CUIObject *object)
{
	if (!object)
		return;
	switch (object->GetfType()) {
	case eUIWidgetButton: {
		for (s4 i = 0; i < ARRAY_SIZE(fButtons); i++) {
			if (fButtons[i] && object == fButtons[i]) {
				delete fButtons[i];
				fButtons[i] = NULL;
			}
		}
		break;
	}
	case eUIWidgetToggleButton: {
		for (s4 i = 0; i < ARRAY_SIZE(fToggleButtons); i++) {
			if (fToggleButtons[i] && object == fToggleButtons[i]) {
				delete fToggleButtons[i];
				fToggleButtons[i] = NULL;
			}
		}
		break;
	}
	case eUIWidgetGroupBox: {
		for (s4 i = 0; i < ARRAY_SIZE(fGroupBoxes); i++) {
			if (fGroupBoxes[i] && object == fGroupBoxes[i]) {
				delete fGroupBoxes[i];
				fGroupBoxes[i] = NULL;
			}
		}
		break;
	}
	case eUIWidgetListBox: {
		for (s4 i = 0; i < ARRAY_SIZE(fListBoxes); i++) {
			if (fListBoxes[i] && object == fListBoxes[i]) {
				delete fListBoxes[i];
				fListBoxes[i] = NULL;
			}
		}
		break;
	}
	case eUIWidgetCheckBox: {
		for (s4 i = 0; i < ARRAY_SIZE(fCheckBoxes); i++) {
			if (fCheckBoxes[i] && object == fCheckBoxes[i]) {
				delete fCheckBoxes[i];
				fCheckBoxes[i] = NULL;
			}
		}
		break;
	}
	case eUIWidgetMultiStateBox: {
		for (s4 i = 0; i < ARRAY_SIZE(fMultiStateBoxes); i++) {
			if (fMultiStateBoxes[i] && object == fMultiStateBoxes[i]) {
				delete fMultiStateBoxes[i];
				fMultiStateBoxes[i] = NULL;
			}
		}
		break;
	}
	case eUIWidgetEditBox: {
		for (s4 i = 0; i < ARRAY_SIZE(fEditBoxes); i++) {
			if (fEditBoxes[i] && object == fEditBoxes[i]) {
				delete fEditBoxes[i];
				fEditBoxes[i] = NULL;
			}
		}
		break;
	}
	case eUIWidgetTextBox: {
		for (s4 i = 0; i < ARRAY_SIZE(fTextBoxes); i++) {
			if (fTextBoxes[i] && object == fTextBoxes[i]) {
				delete fTextBoxes[i];
				fTextBoxes[i] = NULL;
			}
		}
		break;
	}
	case eUIWidgetValueBar: {
		for (s4 i = 0; i < ARRAY_SIZE(fValueBars); i++) {
			if (fValueBars[i] && object == fValueBars[i]) {
				delete fValueBars[i];
				fValueBars[i] = NULL;
			}
		}
		break;
	}
	case eUIWidgetAnimation: {
		for (s4 i = 0; i < ARRAY_SIZE(fAnimations); i++) {
			if (fAnimations[i] && object == fAnimations[i]) {
				delete fAnimations[i];
				fAnimations[i] = NULL;
			}
		}
		break;
	}
	case eUIWidgetMovie: {
		for (s4 i = 0; i < ARRAY_SIZE(fMovies); i++) {
			if (fMovies[i] && object == fMovies[i]) {
				delete fMovies[i];
				fMovies[i] = NULL;
			}
		}
		break;
	}
	}
}

// NO_OUT_OF_LINE_COUNTERPART
static inline void ReadUILine(ch *buffer, s4 length, FILE *file)
{
	if (gReadBinaryUIData)
		ReadBinaryString(buffer, file, false);
	else
		ParseLineToBuffer(buffer, length, file);
}

// 0x004390E0
void CInterface::LoadUI(ch *name)
{
	ch line[200];
	ch filename[200];
	if (gReadBinaryUIData) {
		name[strlen(name) - 1] = 'l';
	}
	gUIMovieLoaded = false;
	gUIFileStarted = false;
	sprintf(filename, "UI_data\\%s", name);
	FILE *file;
	if (gReadBinaryUIData)
		file = FileOpen(filename, "rb", NULL);
	else
		file = FileOpen(filename, "r", NULL);
	if (!file)
		return;
	if (gReadBinaryUIData)
		FileRead(&gBinaryStringsRemaining, sizeof(gBinaryStringsRemaining), 1, file);
	while (!feof(file)) {
		if (!gBinaryStringsRemaining && gReadBinaryUIData) break;
		ReadUILine(line, sizeof(line), file);
		if (!strncmp(line, "BACKGROUND", sizeof("BACKGROUND") - 1))
			LoadBackground(file, line, name);
		else if (!strncmp(line, "TOGGLEBUTTON", sizeof("TOGGLEBUTTON") - 1))
			LoadToggleButton(file, line, name);
		else if (!strncmp(line, "BUTTON", sizeof("BUTTON") - 1))
			LoadButton(file, line, name);
		else if (!strncmp(line, "GROUPBOX", sizeof("GROUPBOX") - 1))
			LoadGroupBox(file, line, name);
		else if (!strncmp(line, "LISTBOX_MULTI", sizeof("LISTBOX_MULTI") - 1))
			LoadListBox(file, line, 0, 1, 0, name);
		else if (!strncmp(line, "LISTBOXEMPTYSLOT", sizeof("LISTBOXEMPTYSLOT") - 1))
			LoadListBox(file, line, 1, 0, 0, name);
		else if (!strncmp(line, "LISTBOX_CROPPED", sizeof("LISTBOX_CROPPED") - 1))
			LoadListBox(file, line, 0, 0, 1, name);
		else if (!strncmp(line, "LISTBOX", sizeof("LISTBOX") - 1))
			LoadListBox(file, line, 0, 0, 0, name);
		else if (!strncmp(line, "CHECKBOX", sizeof("CHECKBOX") - 1))
			LoadCheckBox(file, line, name);
		else if (!strncmp(line, "MULTISTATEBOX", sizeof("MULTISTATEBOX") - 1))
			LoadMultiStateBox(file, line, name);
		else if (!strncmp(line, "EDITBOXFOCUS", sizeof("EDITBOXFOCUS") - 1))
			LoadEditBox(file, line, 1, name);
		else if (!strncmp(line, "EDITBOX", sizeof("EDITBOX") - 1))
			LoadEditBox(file, line, 0, name);
		else if (!strncmp(line, "TEXTBOX_L_UL", sizeof("TEXTBOX_L_UL") - 1))
			LoadTextBox(file, line, eTextBoxAlignLeft, true, name);
		else if (!strncmp(line, "TEXTBOX_R_UL", sizeof("TEXTBOX_R_UL") - 1))
			LoadTextBox(file, line, eTextBoxAlignRight, true, name);
		else if (!strncmp(line, "TEXTBOX_UL", sizeof("TEXTBOX_UL") - 1))
			LoadTextBox(file, line, eTextBoxAlignCentre, true, name);
		else if (!strncmp(line, "TEXTBOX_L", sizeof("TEXTBOX_L") - 1))
			LoadTextBox(file, line, eTextBoxAlignLeft, false, name);
		else if (!strncmp(line, "TEXTBOX_R", sizeof("TEXTBOX_R") - 1))
			LoadTextBox(file, line, eTextBoxAlignRight, false, name);
		else if (!strncmp(line, "TEXTBOX", sizeof("TEXTBOX") - 1))
			LoadTextBox(file, line, eTextBoxAlignCentre, false, name);
		else if (!strncmp(line, "VALUEBAR_NOVAL", sizeof("VALUEBAR_NOVAL") - 1))
			LoadValueBar(file, line, false, name);
		else if (!strncmp(line, "VALUEBAR", sizeof("VALUEBAR") - 1))
			LoadValueBar(file, line, true, name);
		else if (!strncmp(line, "ANIMATION", sizeof("ANIMATION") - 1))
			LoadAnimation(file, line, name);
		else if (!strncmp(line, "MOVIE", sizeof("MOVIE") - 1)) {
			LoadMovie(file, line, name);
			gUIMovieLoaded = true;
		}
	}
	FileClose(file);
}

// 0x00439590
s4 CInterface::LoadBackground(FILE *file, ch *line, const ch *sourceName)
{
	ch buffer[200];
	ch name[200];
	GetStringFromLine(line, 1, name);
	AddBackground(name);
	ReadUILine(buffer, sizeof(buffer), file);
	/// #BUG No EOF or error check in this loop.
	while (strncmp(buffer, "END_BACKGROUND", sizeof("END_BACKGROUND") - 1)) {
		ReadUILine(buffer, sizeof(buffer), file);
	}
	return 1;
}

// 0x00439670
s4 CInterface::LoadButton(FILE *file, ch *line, const ch *sourceName)
{
	ch buffer[200];
	ch id[200];
	ch text[200];
	ch highlightColour[200];
	ch shadowColour[200];
	ch upColour[200];
	ch downColour[200];
	ch fontUpColour[200];
	ch fontDownColour[200];
	ch upImage[200];
	ch downImage[200];
	ch debug[200];
	GetStringFromLine(line, 1, id);
	sprintf(debug, "%s in File %s", id, sourceName);
	ReadUILine(buffer, sizeof(buffer), file);
	POINT position;
	position.x = GetIntFromLine(buffer, 0);
	position.y = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	SIZE size;
	size.cx = GetIntFromLine(buffer, 0);
	size.cy = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, text);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, highlightColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, shadowColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, upColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, downColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, fontUpColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, fontDownColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, upImage);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, downImage);

	CButton *button = AddButton(id, position.x, position.y, size.cx, size.cy, GetTextID(text), GetColourID(highlightColour), GetColourID(shadowColour),
		GetColourID(upColour), GetColourID(downColour), GetColourID(fontUpColour), GetColourID(fontDownColour), upImage, downImage, 0);
	ReadUILine(buffer, sizeof(buffer), file);
	while (strncmp(buffer, "END_BUTTON", sizeof("END_BUTTON") - 1)) {
		ParseCommands(buffer, button, debug);
		ReadUILine(buffer, sizeof(buffer), file);
	}
	return 1;
}

// 0x00439B10
s4 CInterface::LoadToggleButton(FILE *file, ch *line, const ch *sourceName)
{
	ch buffer[200];
	ch id[200];
	ch upText[200];
	ch downText[200];
	ch highlightColour[200];
	ch shadowColour[200];
	ch upColour[200];
	ch downColour[200];
	ch fontUpColour[200];
	ch fontDownColour[200];
	ch upImage[200];
	ch downImage[200];
	ch debug[200];
	GetStringFromLine(line, 1, id);
	sprintf(debug, "%s in File %s", id, sourceName);
	ReadUILine(buffer, sizeof(buffer), file);
	POINT position;
	position.x = GetIntFromLine(buffer, 0);
	position.y = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	SIZE size;
	size.cx = GetIntFromLine(buffer, 0);
	size.cy = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, upText);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, downText);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, highlightColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, shadowColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, upColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, downColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, fontUpColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, fontDownColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, upImage);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, downImage);
	CToggleButton *object = AddToggleButton(id, position.x, position.y, size.cx, size.cy, GetTextID(upText), GetTextID(downText), GetColourID(highlightColour),
		GetColourID(shadowColour), GetColourID(upColour), GetColourID(downColour), GetColourID(fontUpColour), GetColourID(fontDownColour), upImage, downImage, 0);
	/// #BUG Compares only the first ten bytes of END_TOGGLEBUTTON.
	ReadUILine(buffer, sizeof(buffer), file);
	while (strncmp(buffer, "END_TOGGLEBUTTON", 10)) {
		ParseCommands(buffer, object, debug);
		ReadUILine(buffer, sizeof(buffer), file);
	}
	return 1;
}

// 0x0043A000
s4 CInterface::LoadGroupBox(FILE *file, ch *line, const ch *sourceName)
{
	ch buffer[200];
	ch id[200];
	ch backgroundColour[200];
	ch borderColour[200];
	ch backImage[200];
	ch debug[200];
	GetStringFromLine(line, 1, id);
	sprintf(debug, "%s in File %s", id, sourceName);
	ReadUILine(buffer, sizeof(buffer), file);
	POINT position;
	position.x = GetIntFromLine(buffer, 0);
	position.y = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	SIZE size;
	size.cx = GetIntFromLine(buffer, 0);
	size.cy = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, backgroundColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, borderColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, backImage);
	CGroupBox *object = AddGroupBox(id, position, size, GetColourID(backgroundColour), GetColourID(borderColour), backImage);
	ReadUILine(buffer, sizeof(buffer), file);
	while (strncmp(buffer, "END_GROUPBOX", sizeof("END_GROUPBOX") - 1)) {
		ParseCommands(buffer, object, debug);
		ReadUILine(buffer, sizeof(buffer), file);
	}
	return 1;
}

// 0x0043A2C0
s4 CInterface::LoadListBox(FILE *file, ch *line, s4 emptySlot, s4 multiSelect, s4 crop, const ch *sourceName)
{
	ch buffer[200];
	ch id[200];
	ch backgroundColour[200];
	ch fontColour[200];
	ch frameColour[200];
	ch highlightColour[200];
	ch highlight[200];
	ch shadow[200];
	ch buttonUpColour[200];
	ch buttonDownColour[200];
	ch backImage[200];
	ch scrollBarImage[200];
	ch topUpImage[200];
	ch topDownImage[200];
	ch bottomUpImage[200];
	ch bottomDownImage[200];
	ch debug[200];
	GetStringFromLine(line, 1, id);
	sprintf(debug, "%s in File %s", id, sourceName);
	ReadUILine(buffer, sizeof(buffer), file);
	POINT position;
	position.x = GetIntFromLine(buffer, 0);
	position.y = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	SIZE size;
	size.cx = GetIntFromLine(buffer, 0);
	size.cy = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, backgroundColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, fontColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, frameColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, highlightColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, highlight);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, shadow);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, buttonUpColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, buttonDownColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, backImage);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, scrollBarImage);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, topUpImage);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, topDownImage);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, bottomUpImage);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, bottomDownImage);
	CListBox *object = AddListBox(id, position.x, position.y, size.cx, size.cy, GetColourID(backgroundColour), GetColourID(fontColour),
		GetColourID(frameColour), GetColourID(highlightColour), GetColourID(highlight), GetColourID(shadow), GetColourID(buttonUpColour),
		GetColourID(buttonDownColour), emptySlot, multiSelect, crop, backImage, scrollBarImage, topUpImage, topDownImage, bottomUpImage, bottomDownImage, 0);
	ReadUILine(buffer, sizeof(buffer), file);
	while (strncmp(buffer, "END_LISTBOX", sizeof("END_LISTBOX") - 1)) {
		ParseCommands(buffer, object, debug);
		ReadUILine(buffer, sizeof(buffer), file);
	}
	return 1;
}

// 0x0043A900
s4 CInterface::LoadCheckBox(FILE *file, ch *line, const ch *sourceName)
{
	ch buffer[200];
	ch id[200];
	ch borderAndUncheckedTextColour[200];
	ch checkedFillAndTextColour[200];
	ch uncheckedFillColour[200];
	ch checkedImage[200];
	ch uncheckedImage[200];
	ch debug[200];
	GetStringFromLine(line, 1, id);
	sprintf(debug, "%s in File %s", id, sourceName);
	ReadUILine(buffer, sizeof(buffer), file);
	POINT position;
	position.x = GetIntFromLine(buffer, 0);
	position.y = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	SIZE size;
	size.cx = GetIntFromLine(buffer, 0);
	size.cy = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, borderAndUncheckedTextColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, checkedFillAndTextColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, uncheckedFillColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, checkedImage);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, uncheckedImage);
	CCheckBox *check = AddCheckBox(id, position.x, position.y, size.cx, size.cy, GetColourID(borderAndUncheckedTextColour), GetColourID(checkedFillAndTextColour), GetColourID(uncheckedFillColour),
		checkedImage, uncheckedImage);
	ReadUILine(buffer, sizeof(buffer), file);
	while (strncmp(buffer, "END_CHECKBOX", sizeof("END_CHECKBOX") - 1)) {
		ParseCommands(buffer, check, debug);
		ReadUILine(buffer, sizeof(buffer), file);
	}
	return 1;
}

// 0x0043AC50
s4 CInterface::LoadMultiStateBox(FILE *file, ch *line, const ch *sourceName)
{
	ch buffer[200];
	ch id[200];
	ch borderColour[200];
	ch debug[200];
	ch stateColour[200];
	s4 stateColours[200];
	ch **stateImages = (ch **)MemoryAlloc(kMaxMultiStateBoxStates * sizeof(*stateImages), "LoadMultiStateBox() gfx");
	for (s4 i = 0; i < kMaxMultiStateBoxStates; i++)
		stateImages[i] = (ch *)MemoryAlloc(200, "LoadMultiStateBox() gfx[]");
	GetStringFromLine(line, 1, id);
	sprintf(debug, "%s in File %s", id, sourceName);
	ReadUILine(buffer, sizeof(buffer), file);
	POINT position;
	position.x = GetIntFromLine(buffer, 0);
	position.y = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	SIZE size;
	size.cx = GetIntFromLine(buffer, 0);
	size.cy = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, borderColour);
	ReadUILine(buffer, sizeof(buffer), file);
	u1 stateCount = GetIntFromLine(buffer, 0);
	ReadUILine(buffer, sizeof(buffer), file);
	/// #BUG The count is not clamped; more than ten states overrun the arrays.
	u1 state;
	for (state = 0; state < stateCount; state++) {
		GetStringFromLine(buffer, state, stateColour);
		stateColours[state] = GetColourID(stateColour);
	}
	for (; state < kMaxMultiStateBoxStates; state++)
		stateColours[state] = GetColourID("Transparent");
	ReadUILine(buffer, sizeof(buffer), file);
	for (state = 0; state < stateCount; state++)
		GetStringFromLine(buffer, state, stateImages[state]);
	for (; state < kMaxMultiStateBoxStates; state++)
		strcpy(stateImages[state], "NONE");
	CMultiStateBox *object = AddMultiStateBox(id, position.x, position.y, size.cx, size.cy, GetColourID(borderColour), stateCount, stateColours, stateImages);
	ReadUILine(buffer, sizeof(buffer), file);
	while (strncmp(buffer, "END_MULTISTATEBOX", sizeof("END_MULTISTATEBOX"))) {
		ParseCommands(buffer, object, debug);
		ReadUILine(buffer, sizeof(buffer), file);
	}
	for (i = 0; i < kMaxMultiStateBoxStates; i++)
		MemoryFree(stateImages[i]);
	MemoryFree(stateImages);
	return 1;
}

// 0x0043B080
s4 CInterface::LoadEditBox(FILE *file, ch *line, s4 focused, const ch *sourceName)
{
	ch buffer[200];
	ch id[200];
	ch backgroundColour[200];
	ch borderColour[200];
	ch textColour[200];
	ch debug[200];
	GetStringFromLine(line, 1, id);
	sprintf(debug, "%s in File %s", id, sourceName);
	ReadUILine(buffer, sizeof(buffer), file);
	POINT position;
	position.x = GetIntFromLine(buffer, 0);
	position.y = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	SIZE size;
	size.cx = GetIntFromLine(buffer, 0);
	size.cy = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, backgroundColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, borderColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, textColour);
	if (!strcmp("GAMEMESSAGE", fMenuName) && !strcmpi(id, "msgEdit")) {
		position.x = GL_GetStringWidth(gSendingToPlayer, 0) + 15;
		size.cx = 445 - position.x;
		if (gGameType == GameTypeInternet) {
			size.cx -= GL_GetStringWidth(gLoginName, 0);
		} else {
			size.cx -= GL_GetStringWidth(gNetPlayerName, 0);
		}
	} else if (!strcmp("PAGE_INGAME", fMenuName) && !strcmpi(id, "pageEdit")) {
		position.x = GL_GetStringWidth(gSendingPageToPlayer, 0) + 15;
		size.cx = 445 - position.x;
		if (gGameType == GameTypeInternet) {
			size.cx -= GL_GetStringWidth(gLoginName, 0);
		} else {
			size.cx -= GL_GetStringWidth(gNetPlayerName, 0);
		}
	}
	CEditBox *object = AddEditBox(id, position, size, GetColourID(backgroundColour), GetColourID(borderColour), GetColourID(textColour),
		focused, 0);
	ReadUILine(buffer, sizeof(buffer), file);
	while (strncmp(buffer, "END_EDITBOX", sizeof("END_EDITBOX"))) {
		ParseCommands(buffer, object, debug);
		ReadUILine(buffer, sizeof(buffer), file);
	}
	return 1;
}

// 0x0043B470
s4 CInterface::LoadTextBox(FILE *file, ch *line, s4 alignment, bf underline, const ch *sourceName)
{
	ch buffer[200];
	ch id[200];
	ch backgroundColour[200];
	ch lowerEdgeColour[200];
	ch upperEdgeColour[200];
	ch textColour[200];
	ch text[200];
	ch debug[200];
	GetStringFromLine(line, 1, id);
	sprintf(debug, "%s in File %s", id, sourceName);
	ReadUILine(buffer, sizeof(buffer), file);
	POINT position;
	position.x = GetIntFromLine(buffer, 0);
	position.y = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	SIZE size;
	size.cx = GetIntFromLine(buffer, 0);
	size.cy = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, backgroundColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, lowerEdgeColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, upperEdgeColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, textColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, text);
	if (!strcmp("GAMEMESSAGE", fMenuName) && !strcmpi(id, "playerName"))
		size.cx = GL_GetStringWidth(gSendingToPlayer, 0) + 10;
	else if (!strcmp("PAGE_INGAME", fMenuName) && !strcmpi(id, "username"))
		size.cx = GL_GetStringWidth(gSendingPageToPlayer, 0) + 10;
	CTextBox *box = AddTextBox(id, position, size, GetColourID(backgroundColour), GetColourID(lowerEdgeColour), GetColourID(upperEdgeColour),
		GetColourID(textColour), GetTextID(text), alignment, underline, 0);
	ReadUILine(buffer, sizeof(buffer), file);
	while (strncmp(buffer, "END_TEXTBOX", sizeof("END_TEXTBOX"))) {
		ParseCommands(buffer, box, debug);
		ReadUILine(buffer, sizeof(buffer), file);
	}
	return 1;
}

// 0x0043B8B0
s4 CInterface::LoadValueBar(FILE *file, ch *line, bf showValue, const ch *sourceName)
{
	ch buffer[200];
	ch id[200];
	ch regionColour[200];
	ch thumbColour[200];
	ch highlightColour[200];
	ch shadowColour[200];
	ch valueTextColour[200];
	ch valueBackgroundColour[200];
	ch regionImage[200];
	ch barImage[200];
	ch debug[200];
	GetStringFromLine(line, 1, id);
	sprintf(debug, "%s in File %s", id, sourceName);
	ReadUILine(buffer, sizeof(buffer), file);
	POINT position;
	position.x = GetIntFromLine(buffer, 0);
	position.y = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	SIZE size;
	size.cx = GetIntFromLine(buffer, 0);
	size.cy = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, regionColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, thumbColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, highlightColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, shadowColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, valueTextColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, valueBackgroundColour);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, regionImage);
	ReadUILine(buffer, sizeof(buffer), file);
	GetStringFromLine(buffer, 0, barImage);
	ReadUILine(buffer, sizeof(buffer), file);
	u4 minimum = GetIntFromLine(buffer, 0);
	u4 maximum = GetIntFromLine(buffer, 1);
	s4 step = GetIntFromLine(buffer, 2);
	u4 value = GetIntFromLine(buffer, 3);
	CValueBar *object = AddValueBar(id, position.x, position.y, size.cx, size.cy, GetColourID(regionColour), GetColourID(thumbColour), GetColourID(highlightColour),
		GetColourID(shadowColour), GetColourID(valueTextColour), GetColourID(valueBackgroundColour), minimum, maximum, step, value, showValue, regionImage, barImage, 0);
	ReadUILine(buffer, sizeof(buffer), file);
	while (strncmp(buffer, "END_VALUEBAR", sizeof("END_VALUEBAR") - 1)) {
		ParseCommands(buffer, object, debug);
		ReadUILine(buffer, sizeof(buffer), file);
	}
	return 1;
}

// 0x0043BD90
s4 CInterface::LoadAnimation(FILE *file, ch *line, const ch *sourceName)
{
	ch buffer[200];
	ch id[200];
	ch resource[200];
	ch debug[200];
	GetStringFromLine(line, 1, id);
	sprintf(debug, "%s in File %s", id, sourceName);
	ReadUILine(buffer, sizeof(buffer), file);
	POINT position;
	position.x = GetIntFromLine(buffer, 0);
	position.y = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	SIZE size;
	size.cx = GetIntFromLine(buffer, 0);
	size.cy = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	u4 fps = GetIntFromLine(buffer, 1);
	GetStringFromLine(buffer, 0, resource);
	CAnimation *object = AddAnimations(id, position, size, resource, fps, true);
	ReadUILine(buffer, sizeof(buffer), file);
	while (strncmp(buffer, "END_ANIMATION", sizeof("END_ANIMATION") - 1)) {
		ParseCommands(buffer, object, debug);
		ReadUILine(buffer, sizeof(buffer), file);
	}
	return 1;
}

// 0x0043BFC0
s4 CInterface::LoadMovie(FILE *file, ch *line, const ch *sourceName)
{
	ch buffer[200];
	ch id[200];
	ch debug[200];
	GetStringFromLine(line, 1, id);
	sprintf(debug, "%s in File %s", id, sourceName);
	ReadUILine(buffer, sizeof(buffer), file);
	s4 x = GetIntFromLine(buffer, 0);
	s4 y = GetIntFromLine(buffer, 1);
	ReadUILine(buffer, sizeof(buffer), file);
	s4 width = GetIntFromLine(buffer, 0);
	s4 height = GetIntFromLine(buffer, 1);
	if (!strcmp("mve_lost", id)) {
		switch (gSideId) {
		case eCampaignHouseAtreides: strcat(id, "A"); break;
		case eCampaignHouseHarkonnen: strcat(id, "H"); break;
		case eCampaignHouseOrdos: strcat(id, "O"); break;
		default: DebugFatal("LoadMovie(..)", "Unknown side %d for losing movie", gSideId); break;
		}
	}
	CMovie *object = AddMovie(GetTextString(GetTextID(id), true), x, y, width, height);
	ReadUILine(buffer, sizeof(buffer), file);
	/// #BUG No EOF, error or null check; END_MOVIE is a prefix test.
	while (strncmp(buffer, "END_MOVIE", sizeof("END_MOVIE") - 1)) {
		ParseCommands(buffer, object, debug);
		ReadUILine(buffer, sizeof(buffer), file);
	}
	return 1;
}

// 0x0043C270
void CInterface::ParseCommands(ch *line, CUIObject *object, ch *debug)
{
	if (strlen(line) && *line != '/' && *line != ' ' && *line != '\t') {
		ch arg1[200];
		ch arg3[200];
		ch arg2[200];
		ch command[200];
#if DUNE_PATCH <= 102
		bf unknownCommand = true;
#endif
		arg3[0] = 0;
		arg2[0] = 0;
		arg1[0] = 0;
		u4 argCount = GetLineArgCount(line);
		if (argCount > 3)
			GetStringFromLine(line, 3, arg3);
		if (argCount > 2)
			GetStringFromLine(line, 2, arg2);
		if (argCount > 1)
			GetStringFromLine(line, 1, arg1);
		GetStringFromLine(line, 0, command);
		for (u1 i = 0; i < ARRAY_SIZE(gUICommandDescriptors); i++) {
			if (!strcmp(command, gUICommandDescriptors[i].commandName)) {
#if DUNE_PATCH <= 102
				unknownCommand = false;
#endif
				if (gUICommandDescriptors[i].executeOnLoad) {
					object->HandleCommand(gUICommandDescriptors[i].id, arg1, arg2, arg3, this);
				} else {
					object->AddCommand(gUICommandDescriptors[i].id, arg1, arg2, arg3);
				}
			}
		}
#if DUNE_PATCH <= 102
		if (unknownCommand) {
			ch buffer[200];
			sprintf(buffer, "UI command {%s} is unknown -%s-, and was ignored.\n", line, debug);
			OutputDebugString(buffer);
		}
#endif
	}
}

// 0x0043C4B0
bf CInterface::Draw(TImage *image)
{
	bf drawn = false;
	gLastINetInterface = this;
	RECT rect = { 0, 0, image->width, image->height };
	if (gINetScreenUpdateEnabled)
		UpdateINetScreen();
	if (fIsCreditsMenu && gUIMgr->fMenus[gUIMgr->fCurrentMenu] == this && !gUIMgr->fInputBlocked) {
		SetMouseState(false);
#if DUNE_PATCH > 102
		FlagToRedraw();
#endif
	} else if (gUIMgr->fMenus[gUIMgr->fCurrentMenu] == this &&
		(!strcmp("GAMEMESSAGE", fMenuName) || !strcmp("PAGE_INGAME", fMenuName))) {
		SetMouseState(false);
		FlagToRedraw();
	}
	if (fBackImage && fRedrawBackground) {
		fRedrawBackground = 0;
		BlitClipTImage(image, &rect, rect.left, rect.top, fBackImage, false, false);
		drawn = true;
	}
	if (fIsGlobeMenu && gUIMgr->fMenus[gUIMgr->fCurrentMenu] == this && gUIMgr->fInputBlocked)
		return drawn;
	if (fIsMultiplayerMenu && gUIMgr->fMenus[gUIMgr->fCurrentMenu] == this && !gUIMgr->fInputBlocked)
		ProcessUINetMessages(false);
	for (u1 groupIndex = 0; groupIndex < ARRAY_SIZE(fGroupBoxes); groupIndex++) {
		if (fGroupBoxes[groupIndex] && fGroupBoxes[groupIndex]->GetfRedrawPending()) {
			fGroupBoxes[groupIndex]->Draw(image, &rect);
			drawn = true;
		}
	}
	for (s4 i = 0; i < ARRAY_SIZE(fButtons); i++) {
		if (fButtons[i] && fButtons[i]->GetfRedrawPending()) {
			fButtons[i]->Draw(image, &rect);
			drawn = true;
		}
	}
	for (i = 0; i < ARRAY_SIZE(fToggleButtons); i++) {
		if (fToggleButtons[i] && fToggleButtons[i]->GetfRedrawPending()) {
			fToggleButtons[i]->Draw(image, &rect);
			drawn = true;
		}
	}
	for (i = 0; i < ARRAY_SIZE(fListBoxes); i++) {
		if (fListBoxes[i] && fListBoxes[i]->GetfRedrawPending()) {
			fListBoxes[i]->Draw(image, &rect);
			drawn = true;
		}
	}
	for (i = 0; i < ARRAY_SIZE(fCheckBoxes); i++) {
		if (fCheckBoxes[i] && fCheckBoxes[i]->GetfRedrawPending()) {
			fCheckBoxes[i]->Draw(image, &rect);
			drawn = true;
		}
	}
	for (i = 0; i < ARRAY_SIZE(fMultiStateBoxes); i++) {
		if (fMultiStateBoxes[i] && fMultiStateBoxes[i]->GetfRedrawPending()) {
			fMultiStateBoxes[i]->Draw(image, &rect);
			drawn = true;
		}
	}
	for (i = 0; i < ARRAY_SIZE(fEditBoxes); i++) {
		if (fEditBoxes[i] && fEditBoxes[i]->GetfRedrawPending()) {
			fEditBoxes[i]->Draw(image, &rect);
			drawn = true;
		}
	}
	for (i = 0; i < ARRAY_SIZE(fTextBoxes); i++) {
#if DUNE_PATCH <= 102
		if (fTextBoxes[i] && fTextBoxes[i]->GetfRedrawPending()) {
#else
		if (fTextBoxes[i] && fTextBoxes[i]->GetfRedrawPending() && strcmpi("tooltip", fTextBoxes[i]->GetfUniqueName())) {
#endif
			fTextBoxes[i]->Draw(image, &rect);
			drawn = true;
		}
	}
	for (i = 0; i < ARRAY_SIZE(fValueBars); i++) {
		if (fValueBars[i]) {
			if (fValueBars[i]->GetfRedrawPending()) {
				fValueBars[i]->Draw(image, &rect);
				drawn = true;
			} else if (fValueBars[i]->GetfRepeatActive()) {
				fValueBars[i]->UpdateRepeat();
			}
		}
	}
	for (i = 0; i < ARRAY_SIZE(fAnimations); i++) {
		if (fAnimations[i] && (fAnimations[i]->GetfRedrawPending() ||
			((fInterfaceStackIndex == gUIMgr->fCurrentMenu || UIOutsideRect(fAnimations[i])) && !gUIMgr->fInputBlocked)))
			drawn = fAnimations[i]->DoAnimation(image, &rect);
	}
	for (i = 0; i < ARRAY_SIZE(fMovies); i++) {
		if (fMovies[i] && fMovies[i]->GetfRedrawPending() && !gUIMgr->fInputBlocked) {
			fMovies[i]->Draw(image, &rect);
			drawn = true;
		}
	}
	if (fIsCreditsMenu && gUIMgr->fMenus[gUIMgr->fCurrentMenu] == this && !gUIMgr->fInputBlocked) {
		DrawCredits(image);
	} else if (fIsScoreMenu && gUIMgr->fMenus[gUIMgr->fCurrentMenu] == this && !gUIMgr->fInputBlocked) {
		CampaignScoreLoop(image);
	} else if (fIsGlobeMenu && gUIMgr->fMenus[gUIMgr->fCurrentMenu] == this && !gUIMgr->fInputBlocked) {
		HandleGlobe(image, &rect);
		drawn = true;
	}
	if (!gUIMgr->fInputBlocked && !strcmp(fMenuName, "HOSTINETGAME")) {
		CCheckBox *crate = gUIMgr->FindCheckBox("crateCheck", this);
		if (crate)
			crate->Draw(image, &rect);
#if DUNE_PATCH > 102
		for (i = 0; i < ARRAY_SIZE(fTextBoxes); i++) {
			if (fTextBoxes[i] && fTextBoxes[i]->GetfRedrawPending() && !strcmpi("tooltip", fTextBoxes[i]->GetfUniqueName()))
				fTextBoxes[i]->Draw(image, &rect);
		}
#endif
		return true;
	}
#if DUNE_PATCH > 102
	for (i = 0; i < ARRAY_SIZE(fTextBoxes); i++) {
		if (fTextBoxes[i] && fTextBoxes[i]->GetfRedrawPending() && !strcmpi("tooltip", fTextBoxes[i]->GetfUniqueName())) {
			fTextBoxes[i]->Draw(image, &rect);
			drawn = true;
		}
	}
#endif
	return drawn;
}

// 0x0043CA50
void CInterface::FlagToRedraw(void)
{
	if (fBackImage)
		fRedrawBackground = 1;
	for (s4 i = 0; i < ARRAY_SIZE(fGroupBoxes); i++) {
		if (fGroupBoxes[i])
			fGroupBoxes[i]->SetfRedrawPending(1);
	}
	for (i = 0; i < ARRAY_SIZE(fButtons); i++) {
		if (fButtons[i])
			fButtons[i]->SetfRedrawPending(1);
	}
	for (i = 0; i < ARRAY_SIZE(fToggleButtons); i++) {
		if (fToggleButtons[i])
			fToggleButtons[i]->SetfRedrawPending(1);
	}
	for (i = 0; i < ARRAY_SIZE(fListBoxes); i++) {
		if (fListBoxes[i])
			fListBoxes[i]->SetfRedrawPending(1);
	}
	for (i = 0; i < ARRAY_SIZE(fCheckBoxes); i++) {
		if (fCheckBoxes[i])
			fCheckBoxes[i]->SetfRedrawPending(1);
	}
	for (i = 0; i < ARRAY_SIZE(fMultiStateBoxes); i++) {
		if (fMultiStateBoxes[i])
			fMultiStateBoxes[i]->SetfRedrawPending(1);
	}
	for (i = 0; i < ARRAY_SIZE(fEditBoxes); i++) {
		if (fEditBoxes[i])
			fEditBoxes[i]->SetfRedrawPending(1);
	}
	for (i = 0; i < ARRAY_SIZE(fTextBoxes); i++) {
		if (fTextBoxes[i])
			fTextBoxes[i]->SetfRedrawPending(1);
	}
	for (i = 0; i < ARRAY_SIZE(fValueBars); i++) {
		if (fValueBars[i])
			fValueBars[i]->SetfRedrawPending(1);
	}
	for (i = 0; i < ARRAY_SIZE(fAnimations); i++) {
		if (fAnimations[i])
			fAnimations[i]->SetfRedrawPending(1);
	}
}

// 0x0043CB70
void CInterface::OnChar(ch key)
{
	if (key == VK_ESCAPE && !gUIMoviePlaying) {
		if (!IsCurrentlyShown("GAMEMESSAGE") && !IsCurrentlyShown("PAGE_INGAME"))
			gKeyPressPending[VK_ESCAPE] = false;
		if (fIsGlobeMenu && !gGlobeReady)
			return;
		if (fIsScoreMenu && !gScoreSkipRequested) {
			gScoreSkipRequested = true;
			gScoreSkipPending = true;
			return;
		}
		if (fIsCreditsMenu)
			gUIMgr->Back(eUICommandRemoveMenu, "", NULL);
		for (u2 index = 0; index < ARRAY_SIZE(fButtons); index++) {
			if (fButtons[index]) {
				for (u1 command = 0; command < fButtons[index]->GetfCommandCount(); command++) {
					if (fButtons[index]->fCommands[command].id == eUICommandBackMenu) {
						fButtons[index]->ParseCommands(0);
						fButtons[index]->OnMouseLeftUp(0);
						return;
					}
				}
			}
		}
	} else if (key == VK_RETURN) {
		for (s4 i = 0; i < ARRAY_SIZE(fEditBoxes); i++) {
			if (fEditBoxes[i] && fEditBoxes[i]->GetfFocused())
				fEditBoxes[i]->ParseCommands(0);
		}
		for (i = 0; i < ARRAY_SIZE(fButtons); i++) {
			if (fButtons[i] && fButtons[i]->GetfEnterActions())
				fButtons[i]->ParseCommands(0);
		}
	} else if (key >= ' ' && key <= UCHAR_MAX) {
		for (s4 i = 0; i < ARRAY_SIZE(fEditBoxes); i++) {
			if (fEditBoxes[i] && fEditBoxes[i]->GetfFocused()) {
				if ((key == ' ' && !(fEditBoxes[i]->GetfExcludedCharacterMask() & EDITBOXEXCLUDEFLAGS_SPACE)) ||
					(key >= '0' && key <= '9' && !(fEditBoxes[i]->GetfExcludedCharacterMask() & EDITBOXEXCLUDEFLAGS_DIGITS)) ||
					(key >= 'A' && key <= 'Z' && !(fEditBoxes[i]->GetfExcludedCharacterMask() & EDITBOXEXCLUDEFLAGS_LETTERS)) ||
					(key >= 'a' && key <= 'z' && !(fEditBoxes[i]->GetfExcludedCharacterMask() & EDITBOXEXCLUDEFLAGS_LETTERS)) ||
					(key >= '!' && key <= '/' && !(fEditBoxes[i]->GetfExcludedCharacterMask() & EDITBOXEXCLUDEFLAGS_PUNCTUATION)) ||
					(key >= ':' && key <= '@' && !(fEditBoxes[i]->GetfExcludedCharacterMask() & EDITBOXEXCLUDEFLAGS_PUNCTUATION)) ||
					(key >= '[' && key <= '`' && !(fEditBoxes[i]->GetfExcludedCharacterMask() & EDITBOXEXCLUDEFLAGS_PUNCTUATION)) ||
					(key >= '{' && key <= UCHAR_MAX && !(fEditBoxes[i]->GetfExcludedCharacterMask() & EDITBOXEXCLUDEFLAGS_PUNCTUATION))) {
					fEditBoxes[i]->InsertCharacter(key);
					fEditBoxes[i]->ApplyValue();
				}
			}
		}
	}
}

// 0x0043CDF0
void CInterface::OnKeyDown(ch key)
{
	if (key == VK_LEFT) {
		for (s4 i = 0; i < ARRAY_SIZE(fEditBoxes); i++) {
			if (fEditBoxes[i] && fEditBoxes[i]->GetfFocused())
				fEditBoxes[i]->MoveCursorLeft();
		}
	} else if (key == VK_RIGHT) {
		for (s4 i = 0; i < ARRAY_SIZE(fEditBoxes); i++) {
			if (fEditBoxes[i] && fEditBoxes[i]->GetfFocused())
				fEditBoxes[i]->MoveCursorRight();
		}
	} else if (key == VK_BACK) {
		for (s4 i = 0; i < ARRAY_SIZE(fEditBoxes); i++) {
			if (fEditBoxes[i] && fEditBoxes[i]->GetfFocused()) {
				fEditBoxes[i]->Backspace();
				fEditBoxes[i]->ApplyValue();
			}
		}
	} else if (key == VK_DELETE) {
		for (s4 i = 0; i < ARRAY_SIZE(fEditBoxes); i++) {
			if (fEditBoxes[i] && fEditBoxes[i]->GetfFocused()) {
				fEditBoxes[i]->DeleteCharacter();
				fEditBoxes[i]->ApplyValue();
			}
		}
	} else if (key == VK_TAB && (!fIsGlobeMenu || gGlobeReady)) {
		if (fIsScoreMenu && !gScoreSkipRequested) {
			gScoreSkipRequested = true;
			gScoreSkipPending = true;
			return;
		}
		if (fIsCreditsMenu)
			gUIMgr->Back(eUICommandRemoveMenu, "", NULL);
		s4 previous = -1;
		u2 index;
		for (index = 0; index < ARRAY_SIZE(fEditBoxes); index++) {
			if (fEditBoxes[index] && fEditBoxes[index]->GetfFocused()) {
				fEditBoxes[index]->SetfFocused(0);
				previous = index;
				break;
			}
		}
		bf focused = false;
		for (index = previous + 1; index < ARRAY_SIZE(fEditBoxes); index++) {
			if (fEditBoxes[index] && !fEditBoxes[index]->GetfFocused()) {
				fEditBoxes[index]->SetfFocused(1);
				focused = true;
				break;
			}
		}
		if (!focused) {
			for (index = 0; index < ARRAY_SIZE(fEditBoxes); index++) {
				if (fEditBoxes[index] && !fEditBoxes[index]->GetfFocused()) {
					fEditBoxes[index]->SetfFocused(1);
					break;
				}
			}
		}
	}
}

// 0x0043D070
bf CInterface::UIOutsideRect(CUIObject *object)
{
	RECT menuRect;
	RECT objectRect;
	RECT overlap;
	if (fInterfaceStackIndex != gUIMgr->fCurrentMenu && fInterfaceStackIndex < gUIMgr->fCurrentMenu) {
		objectRect.left = object->GetfXPos();
		objectRect.right = object->GetfXPos() + object->GetfWidth();
		objectRect.top = object->GetfYPos();
		objectRect.bottom = object->GetfYPos() + object->GetfHeight();
		for (u1 index = fInterfaceStackIndex + 1; index <= gUIMgr->fCurrentMenu; index++) {
			CInterface *menu = gUIMgr->fMenus[index];
			if (menu) {
				menuRect.left = menu->fRect.left;
				menuRect.right = menu->fRect.right;
				menuRect.top = menu->fRect.top;
				menuRect.bottom = menu->fRect.bottom;
				if (IntersectRect(&overlap, &objectRect, &menuRect))
					return false;
			}
		}
	}
	return true;
}

// 0x0043D150
void CInterface::RenableAll(void)
{
	for (s4 i = 0; i < ARRAY_SIZE(fButtons); i++) {
		if (fButtons[i])
			fButtons[i]->SetfDisabled(false);
	}
	for (i = 0; i < ARRAY_SIZE(fToggleButtons); i++) {
		if (fToggleButtons[i])
			fToggleButtons[i]->SetfDisabled(false);
	}
	for (i = 0; i < ARRAY_SIZE(fGroupBoxes); i++) {
		if (fGroupBoxes[i])
			fGroupBoxes[i]->SetfDisabled(false);
	}
	for (i = 0; i < ARRAY_SIZE(fListBoxes); i++) {
		if (fListBoxes[i])
			fListBoxes[i]->SetfDisabled(false);
	}
	for (i = 0; i < ARRAY_SIZE(fCheckBoxes); i++) {
		if (fCheckBoxes[i])
			fCheckBoxes[i]->SetfDisabled(false);
	}
	for (i = 0; i < ARRAY_SIZE(fMultiStateBoxes); i++) {
		if (fMultiStateBoxes[i])
			fMultiStateBoxes[i]->SetfDisabled(false);
	}
	for (i = 0; i < ARRAY_SIZE(fEditBoxes); i++) {
		if (fEditBoxes[i])
			fEditBoxes[i]->SetfDisabled(false);
	}
	for (i = 0; i < ARRAY_SIZE(fTextBoxes); i++) {
		if (fTextBoxes[i])
			fTextBoxes[i]->SetfDisabled(false);
	}
	for (i = 0; i < ARRAY_SIZE(fValueBars); i++) {
		if (fValueBars[i])
			fValueBars[i]->SetfDisabled(false);
	}
	for (i = 0; i < ARRAY_SIZE(fAnimations); i++) {
		if (fAnimations[i])
			fAnimations[i]->SetfDisabled(false);
	}
	for (i = 0; i < ARRAY_SIZE(fMovies); i++) {
		if (fMovies[i])
			fMovies[i]->SetfDisabled(false);
	}
}

// 0x0043D2A0
void CreateCredits(CInterface *iface)
{
	SetMouseState(false);
	gCreditsInterface = iface;
	u4 startText = GetTextID("CreditsStart");
	u4 endText = GetTextID("CreditsEnd");
	u4 lineHeight = gCreditsGlyphHeight + gCreditsLineSpacing;
	s4 visibleHeight = gCreditsRect.bottom - gCreditsRect.top;
	s4 blankSlots = visibleHeight / lineHeight + 1;
	gCreditsEntryCount = blankSlots + endText - startText + 1;
	gCredits = (TCreditsEntry **)MemoryAlloc(gCreditsEntryCount * sizeof(TCreditsEntry *), "CreateCredits() gCredits");
	for (s4 i = 0; i < blankSlots; i++) {
		gCredits[i] = new TCreditsEntry;
		gCredits[i]->text = NULL;
		gCredits[i]->text = (ch *)MemoryAlloc(1, "CreateCredits() gCredits[]->text");
		strcpy(gCredits[i]->text, "");
	}
	for (u4 id = startText; id <= endText; id++) {
		gCredits[blankSlots + id - startText] = new TCreditsEntry;
		gCredits[blankSlots + id - startText]->text = NULL;
		if (strlen(GetTextString(id, true))) {
			gCredits[blankSlots + id - startText]->text =
				(ch *)MemoryAlloc(strlen(GetTextString(id, true)) + 1, "CreateCredits() gCredits[]->text");
			strcpy(gCredits[blankSlots + id - startText]->text, GetTextString(id, true));
		}
	}
	gCreditsScroll = 0;
	gCreditsScrollLimit = (gCreditsLineSpacing + gCreditsGlyphHeight) * gCreditsEntryCount;
	gCreditsLastFrameTick = GetTickCount();
}

// 0x0043D4C0
void DeleteCredits(void)
{
	for (u4 i = 0; i < gCreditsEntryCount; i++) {
		if (gCredits[i]->text)
			MemoryFree(gCredits[i]->text);
		delete gCredits[i];
	}
	MemoryFree(gCredits);
	SetMouseState(true);
}

// 0x0043D520
void DrawCredits(TImage *image)
{
	if (gCreditsScroll >= gCreditsScrollLimit) {
		if (abs(gCreditsEndTick - GetTickCount()) > 2000)
			gCreditsScroll = 0;
		return;
	}
	u4 lineHeight = gCreditsGlyphHeight + gCreditsLineSpacing;
	s4 visibleHeight = gCreditsRect.bottom - gCreditsRect.top;
	s4 width = gCreditsRect.right - gCreditsRect.left;
	gCreditsFirstLine = gCreditsScroll / lineHeight;
	u4 lastLine = visibleHeight / lineHeight + gCreditsFirstLine;
	gCreditsLastLine = gCreditsEntryCount - 1;
	if (gCreditsLastLine >= lastLine)
		gCreditsLastLine = lastLine;
	s4 left = gCreditsRect.left;
	s4 fadeHeight = visibleHeight / 10;
	s4 bottomFadeStart = gCreditsRect.bottom;
	s4 topFadeEnd = gCreditsRect.top + fadeHeight;
	bottomFadeStart -= fadeHeight;
	s4 y = gCreditsRect.top - gCreditsScroll % lineHeight;
	for (u4 index = gCreditsFirstLine; index <= gCreditsLastLine; index++) {
		if (gCredits[index]->text && y > gCreditsRect.top && y < gCreditsRect.bottom) {
			if (y > bottomFadeStart) {
				s4 level = y - bottomFadeStart;
				level = abs(fadeHeight - level);
				if (level >= fadeHeight)
					level = fadeHeight;
				GL_DrawStringCenteredRGB(image, gCredits[index]->text, left, y, width, 0,
					gColourTable[GetColourID("White")]->colour, level * kCreditsFadeOpacityScale / fadeHeight);
			} else if (y < topFadeEnd) {
				s4 level = topFadeEnd - y;
				level = abs(fadeHeight - level);
				if (level >= fadeHeight)
					level = fadeHeight;
				GL_DrawStringCenteredRGB(image, gCredits[index]->text, left, y, width, 0,
					gColourTable[GetColourID("White")]->colour, level * kCreditsFadeOpacityScale / fadeHeight);
			} else {
				GL_DrawStringCentered(image, gCredits[index]->text, left, y, width, 0,
					gColourTable[GetColourID("White")]->colour);
			}
		}
		y += lineHeight;
	}
	if (abs(gCreditsLastFrameTick - GetTickCount()) > 10) {
		gCreditsLastFrameTick = GetTickCount();
		gCreditsScroll += gCreditsScrollStep;
	}
	if (gCreditsScroll >= gCreditsScrollLimit)
		gCreditsEndTick = GetTickCount();
}

// 0x0043D7E0
void CreateMPScore(CInterface *menu)
{
	gScoreInterface = menu;
	menu->AddBackground("scoreMP");
	CAnimation *animation = FindAnimation(gScoreInterface, "dune");
	if (animation)
		gScoreInterface->Remove(animation);
	ScoreCreateData();
}

static inline void LoadScoreImage(s4 index, const ch *name, ch *buffer)
{
	sprintf(buffer, "UI_gfx\\%s", name);
	gScoreImages[index] = CreateImageFromFile(buffer, 0);
}

// 0x0043D820
void CreateScore(CInterface *menu)
{
	RECT rect;
	ch buffer[200];
	ch background[200];

	gScoreInterface = menu;
	LoadHighScores();
	gCampaignScore = 0;
	gScoreHighScoresShown = false;
	gScoreDelayActive = false;
	gScoreDelayTick = 0;
	ScoreFillData();
	gScoreSkipRequested = false;
	gScoreSkipPending = false;

	/// #BUG Mission zero reads the previous house row or, for the first house, before the campaign table.
	switch (gCampaignTable[gScoreData[gSideId].house][gMissionNumber - 1].enemy) {
	case eScoreHouseOrdos:
		LoadScoreImage(eScoreBarImageEnemyUnits, "u2_g", buffer);
		LoadScoreImage(eScoreBarImageEnemyBuildings, "b2_g", buffer);
		LoadScoreImage(eScoreBarImageEnemySpice, "s2_g", buffer);
		break;
	case eScoreHouseHarkonnen:
		LoadScoreImage(eScoreBarImageEnemyUnits, "u2_r", buffer);
		LoadScoreImage(eScoreBarImageEnemyBuildings, "b2_r", buffer);
		LoadScoreImage(eScoreBarImageEnemySpice, "s2_r", buffer);
		break;
	case eScoreHouseAtreides:
		LoadScoreImage(eScoreBarImageEnemyUnits, "u2_b", buffer);
		LoadScoreImage(eScoreBarImageEnemyBuildings, "b2_b", buffer);
		LoadScoreImage(eScoreBarImageEnemySpice, "s2_b", buffer);
		break;
	default:
		DebugFatal("CreateScore()", "Enemy house not valid gCampaignTable[][].enemy = %d", gCampaignTable[gScoreData[gSideId].house][gMissionNumber - 1].enemy);
		break;
	}

	switch (gSideArray[gSideId].fHouseID) {
	case eScoreHouseOrdos:
		sprintf(background, "UI_gfx\\%s", "od_score");
		LoadScoreImage(eScoreBarImagePlayerUnits, "u1_g", buffer);
		LoadScoreImage(eScoreBarImagePlayerBuildings, "b1_g", buffer);
		LoadScoreImage(eScoreBarImagePlayerSpice, "s1_g", buffer);
		break;
	case eScoreHouseHarkonnen:
		sprintf(background, "UI_gfx\\%s", "hk_score");
		LoadScoreImage(eScoreBarImagePlayerUnits, "u1_r", buffer);
		LoadScoreImage(eScoreBarImagePlayerBuildings, "b1_r", buffer);
		LoadScoreImage(eScoreBarImagePlayerSpice, "s1_r", buffer);
		break;
	case eScoreHouseAtreides:
		sprintf(background, "UI_gfx\\%s", "at_score");
		LoadScoreImage(eScoreBarImagePlayerUnits, "u1_b", buffer);
		LoadScoreImage(eScoreBarImagePlayerBuildings, "b1_b", buffer);
		LoadScoreImage(eScoreBarImagePlayerSpice, "s1_b", buffer);
		break;
	default:
		DebugFatal("CreateScore()", "House not valid gSideArray[gSideId].fHouseId = %d", gSideArray[gSideId].fHouseID);

		break;
	}
	gScoreBackgroundImage = CreateImageFromFile(background, 0);
	rect.left = 0;
	rect.top = 0;
	rect.right = gScoreInterface->fBackImage->width;
	rect.bottom = gScoreInterface->fBackImage->height;
	BlitClipTImage(gScoreInterface->fBackImage, &rect, 16, 12, gScoreBackgroundImage, true, true);
}

// 0x0043DC60
void SaveScoresClearImages(void)
{
	if (gGameType == GameTypeCampaign) {
		SaveHighScores();
		for (u1 i = 0; i < ARRAY_SIZE(gScoreImages); i++) {
			FreeTImage(gScoreImages[i]);
			gScoreImages[i] = NULL;
		}
		FreeTImage(gScoreBackgroundImage);
		gScoreBackgroundImage = NULL;
	}
}

// 0x0043DCB0
void ScoreCreateData(void)
{
	u1 activeCount = 0;
	u4 unitsLost = 0;
	u4 buildingsLost = 0;
	u4 harvested = 0;
	bf practice = gGameType == GameTypeSkirmish;
	bf computer[kMaxSides];
	u1 order[kMaxSides];
	ch name[60];
	ch buffer[100];
	ch image[40];
	ch colour[40];

	for (u1 index = 0; index < ARRAY_SIZE(computer); index++) {
		computer[index] = false;
		if (gOrderQueue[index].networkParticipant || gAIArray[index].fIsAI || (practice && index == gSideId)) {
			if (gAIArray[index].fIsAI)
				computer[index] = true;
			gScoreData[index].active = true;
			gScoreData[index].house = gSideHouseIDs[index];
			gScoreData[index].diplomacy = gDiplomacy[gSideId][gSideArray[index].sideId];
			gScoreData[index].unitsLost = gSideArray[index].unitsLost;
			gScoreData[index].buildingsLost = gSideArray[index].buildingsLost;
			gScoreData[index].harvested = gSideArray[index].harvested;
			gScoreData[index].unitsKilled = gSideArray[index].unitsKilled;
			gScoreData[index].buildingsDestroyed = gSideArray[index].buildingsDestroyed;
			unitsLost += gScoreData[index].unitsLost;
			buildingsLost += gScoreData[index].buildingsLost;
			harvested += gScoreData[index].harvested;
			activeCount++;
		} else {
			gScoreData[index].active = false;
		}
	}

	for (u1 i = 0; i < ARRAY_SIZE(computer); i++) {
		if (gScoreData[i].active) {
			if (unitsLost)
				gScoreData[i].unitCasualties = (unitsLost - gScoreData[i].unitsLost) * activeCount * gScoreUnitCasualtyWeight / unitsLost;
			else if (activeCount)
				gScoreData[i].unitCasualties = 0;
			else
				gScoreData[i].unitCasualties = gScoreUnitCasualtyWeight;
			gScoreData[i].unitCasualties -= gScoreData[i].unitsKilled;
			if (buildingsLost)
				gScoreData[i].buildingCasualties = (buildingsLost - gScoreData[i].buildingsLost) * activeCount * gScoreBuildingCasualtyWeight / buildingsLost;
			else if (activeCount)
				gScoreData[i].buildingCasualties = 0;
			else
				gScoreData[i].buildingCasualties = gScoreBuildingCasualtyWeight;
			gScoreData[i].buildingCasualties -= gScoreData[i].buildingsDestroyed;
			if (harvested)
				gScoreData[i].spiceHarvested = gScoreData[i].harvested * activeCount * gScoreSpiceWeight / harvested;
			else if (activeCount)
				gScoreData[i].spiceHarvested = 0;
			else
				gScoreData[i].spiceHarvested = gScoreSpiceWeight;
			gScoreData[i].totalScore = gScoreData[i].unitCasualties + gScoreData[i].buildingCasualties + gScoreData[i].spiceHarvested;
			/// #BUG With one active player the placement bonus divides by zero on the score screen.
			s4 placeStep = kScorePlacementBonusPercent / (activeCount - 1);
			s4 bonus;
			if (gDeadOrder[i] != 255) {
				s4 bonusPercent = (gDeadOrder[i] - 1) * placeStep;
				bonus = bonusPercent * gScoreData[i].totalScore;
			} else {
				bonus = kScorePlacementBonusPercent * gScoreData[i].totalScore;
			}
			gScoreData[i].totalScore += bonus / 100;
		}
	}

	/// #BUG Initializes a dense prefix, not the active side indices.
	for (index = 0; index < activeCount; index++)
		order[index] = index;
	for (index = 0; index < activeCount; index++) {
		for (u1 candidate = index; candidate < activeCount; candidate++) {
			if (gDeadOrder[order[index]] < gDeadOrder[order[candidate]]) {
				u1 previous = order[index];
				order[index] = order[candidate];
				order[candidate] = previous;
			}
		}
	}

	SIZE widgetSize;
	POINT widgetPosition;
	widgetSize.cx = 600;
	widgetSize.cy = 25;
	widgetPosition.x = 20;
	widgetPosition.y = 20;
	if (gGameType == GameTypeSkirmish)
		gScoreInterface->AddTextBox("title", widgetPosition, widgetSize,
			GetColourID("Transparent"), GetColourID("White"), GetColourID("Transparent"), GetColourID("White"),
			GetTextID("TitlePracticeScore"), eTextBoxAlignCentre, true, 0);
	else
		gScoreInterface->AddTextBox("title", widgetPosition, widgetSize,
			GetColourID("Transparent"), GetColourID("White"), GetColourID("Transparent"), GetColourID("White"),
			GetTextID("TitleMultiScore"), eTextBoxAlignCentre, true, 0);
	widgetSize.cx = 150;
	widgetSize.cy = 24;
	widgetPosition.x = 87;
	widgetPosition.y = 53;
	gScoreInterface->AddTextBox("names", widgetPosition, widgetSize,
		GetColourID("Transparent"), GetColourID("White"), GetColourID("Transparent"), GetColourID("White"),
		GetTextID("PlayerNames"), eTextBoxAlignCentre, false, 0);
	widgetSize.cx = 133;
	widgetSize.cy = 24;
	widgetPosition.x = 235;
	widgetPosition.y = 53;
	gScoreInterface->AddTextBox("casualties", widgetPosition, widgetSize,
		GetColourID("Transparent"), GetColourID("White"), GetColourID("Transparent"), GetColourID("White"),
		GetTextID("Casualties"), eTextBoxAlignCentre, false, 0);
	widgetSize.cx = 124;
	widgetSize.cy = 24;
	widgetPosition.x = 368;
	widgetPosition.y = 53;
	gScoreInterface->AddTextBox("buildings", widgetPosition, widgetSize,
		GetColourID("Transparent"), GetColourID("White"), GetColourID("Transparent"), GetColourID("White"),
		GetTextID("Buildings"), eTextBoxAlignCentre, false, 0);
	widgetSize.cx = 59;
	widgetSize.cy = 24;
	widgetPosition.x = 492;
	widgetPosition.y = 53;
	gScoreInterface->AddTextBox("spice", widgetPosition, widgetSize,
		GetColourID("Transparent"), GetColourID("White"), GetColourID("Transparent"), GetColourID("White"),
		GetTextID("Spice"), eTextBoxAlignCentre, false, 0);
	widgetSize.cx = 69;
	widgetSize.cy = 24;
	widgetPosition.x = 235;
	widgetPosition.y = 77;
	gScoreInterface->AddTextBox("unit_dest", widgetPosition, widgetSize,
		GetColourID("Transparent"), GetColourID("White"), GetColourID("Transparent"), GetColourID("White"),
		GetTextID("Inflicted"), eTextBoxAlignCentre, false, 0);
	widgetSize.cx = 64;
	widgetSize.cy = 24;
	widgetPosition.x = 304;
	widgetPosition.y = 77;
	gScoreInterface->AddTextBox("unit_cas", widgetPosition, widgetSize,
		GetColourID("Transparent"), GetColourID("White"), GetColourID("Transparent"), GetColourID("White"),
		GetTextID("Received"), eTextBoxAlignCentre, false, 0);
	widgetSize.cx = 60;
	widgetSize.cy = 24;
	widgetPosition.x = 368;
	widgetPosition.y = 77;
	gScoreInterface->AddTextBox("build_cas", widgetPosition, widgetSize,
		GetColourID("Transparent"), GetColourID("White"), GetColourID("Transparent"), GetColourID("White"),
		GetTextID("Lost"), eTextBoxAlignCentre, false, 0);
	widgetSize.cx = 64;
	widgetSize.cy = 24;
	widgetPosition.x = 428;
	widgetPosition.y = 77;
	gScoreInterface->AddTextBox("build_dest", widgetPosition, widgetSize,
		GetColourID("Transparent"), GetColourID("White"), GetColourID("Transparent"), GetColourID("White"),
		GetTextID("Destroyed"), eTextBoxAlignCentre, false, 0);
	widgetSize.cx = 58;
	widgetSize.cy = 24;
	widgetPosition.x = 492;
	widgetPosition.y = 77;
	gScoreInterface->AddTextBox("harvested", widgetPosition, widgetSize,
		GetColourID("Transparent"), GetColourID("White"), GetColourID("Transparent"), GetColourID("White"),
		GetTextID("Harvested"), eTextBoxAlignCentre, false, 0);
	s4 grey = GetColourID("LGrey");
	for (u1 row = 0; row < activeCount; row++) {
		s4 rowY = 101 + row * 24;
		sprintf(colour, "NetColour%d", gOrderQueue[order[row]].colourId);
		s4 playerColour = GetColourID(colour);
		sprintf(name, "icon%d", row);
		widgetSize.cx = 24;
		widgetSize.cy = 24;
		widgetPosition.x = 87;
		widgetPosition.y = rowY + 1;
		switch (gSideHouseIDs[order[row]]) {
		case eScoreHouseAtreides: strcpy(image, "mp_at"); break;
		case eScoreHouseHarkonnen: strcpy(image, "mp_hk"); break;
		case eScoreHouseOrdos: strcpy(image, "mp_or"); break;
		default: break; /// #BUG image is uninitialized or stale for an invalid house.
		}
		gScoreInterface->AddGroupBox(name, widgetPosition, widgetSize,
			GetColourID("Transparent"), GetColourID("Transparent"), image);
		sprintf(name, "name%d", row);
		widgetSize.cx = 124;
		widgetSize.cy = 24;
		widgetPosition.x = 113;
		widgetPosition.y = rowY;
		CTextBox *box = gScoreInterface->AddTextBox(name, widgetPosition, widgetSize,
			GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), playerColour, 0, eTextBoxAlignLeft, false, 0);
		/// #BUG Percent signs in a remote name are interpreted as format directives on the score screen.
		sprintf(buffer, gScorePlayerNames[order[row]]);
		if (computer[order[row]]) {
			box->SetfText(GetTextString(GetTextID("UI_Computer"), true));
		} else if (practice && order[row] == 0) {
			box->SetfText(gNetPlayerName);
		} else box->SetfText(buffer);
		sprintf(name, "unitdest%d", row);
		widgetSize.cx = 69;
		widgetSize.cy = 24;
		widgetPosition.x = 235;
		widgetPosition.y = rowY;
		box = gScoreInterface->AddTextBox(name, widgetPosition, widgetSize,
			GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), grey, 0, eTextBoxAlignLeft, false, 0);
		sprintf(buffer, "%d", gScoreData[order[row]].unitsKilled);
		box->SetfText(buffer);
		sprintf(name, "unitcas%d", row);
		widgetSize.cx = 64;
		widgetSize.cy = 24;
		widgetPosition.x = 304;
		widgetPosition.y = rowY;
		box = gScoreInterface->AddTextBox(name, widgetPosition, widgetSize,
			GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), grey, 0, eTextBoxAlignLeft, false, 0);
		sprintf(buffer, "%d", gScoreData[order[row]].unitsLost);
		box->SetfText(buffer);
		sprintf(name, "buildcas%d", row);
		widgetSize.cx = 60;
		widgetSize.cy = 24;
		widgetPosition.x = 368;
		widgetPosition.y = rowY;
		box = gScoreInterface->AddTextBox(name, widgetPosition, widgetSize,
			GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), grey, 0, eTextBoxAlignLeft, false, 0);
		sprintf(buffer, "%d", gScoreData[order[row]].buildingsLost);
		box->SetfText(buffer);
		sprintf(name, "builddest%d", row);
		widgetSize.cx = 64;
		widgetSize.cy = 24;
		widgetPosition.x = 428;
		widgetPosition.y = rowY;
		box = gScoreInterface->AddTextBox(name, widgetPosition, widgetSize,
			GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), grey, 0, eTextBoxAlignLeft, false, 0);
		sprintf(buffer, "%d", gScoreData[order[row]].buildingsDestroyed);
		box->SetfText(buffer);
		sprintf(name, "spice%d", row);
		widgetSize.cx = 58;
		widgetSize.cy = 24;
		widgetPosition.x = 492;
		widgetPosition.y = rowY;
		box = gScoreInterface->AddTextBox(name, widgetPosition, widgetSize,
			GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), grey, 0, eTextBoxAlignLeft, false, 0);
		sprintf(buffer, "%d", gScoreData[order[row]].harvested);
		box->SetfText(buffer);
	}
}

// 0x0043EC70
void ScoreFillData(void)
{
	u1 count = 0;
	u4 unitsLost = 0;
	u4 buildingsLost = 0;
	u4 harvested = 0;

	for (u1 side = 0; side < ARRAY_SIZE(gSideArray); side++) {
		if (gSideArray[side].active) {
			gScoreData[side].active = true;
			gScoreData[side].house = gSideArray[side].fHouseID;
			gScoreData[side].diplomacy = gDiplomacy[gSideId][gSideArray[side].sideId];
			gScoreData[side].unitsLost = gSideArray[side].unitsLost;
			gScoreData[side].buildingsLost = gSideArray[side].buildingsLost;
			gScoreData[side].harvested = gSideArray[side].harvested;
			gScoreData[side].unitsKilled = gSideArray[side].unitsKilled;
			gScoreData[side].buildingsDestroyed = gSideArray[side].buildingsDestroyed;
			unitsLost += gScoreData[side].unitsLost;
			buildingsLost += gScoreData[side].buildingsLost;
			harvested += gScoreData[side].harvested;
			count++;
		} else {
			gScoreData[side].active = false;
		}
	}
	if (unitsLost) {
		gScoreData[gSideId].unitCasualties = (unitsLost - gScoreData[gSideId].unitsLost) * gScoreUnitCasualtyWeight / unitsLost;
		gScoreEnemyUnitsLost = unitsLost - gScoreData[gSideId].unitsLost;
		gScoreEnemyUnitCasualties = gScoreUnitCasualtyWeight - gScoreData[gSideId].unitCasualties;
	} else {
		if (count)
			gScoreData[gSideId].unitCasualties = 0;
		else
			gScoreData[gSideId].unitCasualties = 0;
		gScoreData[gSideId].unitsLost = 0;
		gScoreEnemyUnitCasualties = 0;
		gScoreEnemyUnitsLost = 0;
	}
	if (buildingsLost) {
		gScoreData[gSideId].buildingCasualties =
			(buildingsLost - gScoreData[gSideId].buildingsLost) * gScoreBuildingCasualtyWeight / buildingsLost;
		gScoreEnemyBuildingsLost = buildingsLost - gScoreData[gSideId].buildingsLost;
		gScoreEnemyBuildingCasualties = gScoreBuildingCasualtyWeight - gScoreData[gSideId].buildingCasualties;
	} else {
		if (count)
			gScoreData[gSideId].buildingCasualties = 0;
		else
			gScoreData[gSideId].buildingCasualties = 0;
		gScoreData[gSideId].buildingsLost = 0;
		gScoreEnemyBuildingCasualties = 0;
		gScoreEnemyBuildingsLost = 0;
	}
	if (harvested) {
		gScoreData[gSideId].spiceHarvested = gScoreSpiceWeight * gScoreData[gSideId].harvested / harvested;
		gScoreEnemyHarvested = harvested - gScoreData[gSideId].harvested;
		gScoreEnemySpiceHarvested = gScoreSpiceWeight - gScoreData[gSideId].spiceHarvested;
	} else {
		if (count)
			gScoreData[gSideId].spiceHarvested = 0;
		else
			gScoreData[gSideId].spiceHarvested = 0;
		gScoreData[gSideId].harvested = 0;
		gScoreEnemySpiceHarvested = 0;
		gScoreEnemyHarvested = 0;
	}
	gScoreData[gSideId].displayedUnitCasualties = 0;
	gScoreData[gSideId].displayedBuildingCasualties = 0;
	gScoreDisplayedEnemyUnitCasualties = 0;
	gScoreDisplayedEnemyBuildingCasualties = 0;
	gScoreDisplayedEnemySpiceHarvested = 0;
	gScoreData[gSideId].displayedSpiceHarvested = 0;
}

// 0x0043EE80
void CampaignScoreLoop(TImage *image)
{
	if (gGameType == GameTypeCampaign) {
		if (gScoreSkipRequested && gScoreSkipPending) {
			DrainScoreLoop(image);
			gScoreSkipPending = false;
		} else if (!ScoreLoop(image) && !gScoreHighScoresShown) {
			HighScores();
			gScoreHighScoresShown = true;
		}
	}
}

// 0x0043EEE0
void LoadHighScores(void)
{
	FILE *file = FileOpen("GameSave\\hs.dat", "rb", "");
	if (file) {
		/// #BUG The read count is ignored, including short reads.
		FileRead(gHighScores, kHighScoreStoredEntries * sizeof(*gHighScores), 1, file);
		FileClose(file);
		gHighScores[kHighScoreStoredEntries].active = false;
		gHighScores[kHighScoreStoredEntries].rank = eHighScoreRank1;
		strcpy(gHighScores[kHighScoreStoredEntries].name, "");
		gHighScores[kHighScoreStoredEntries].house = eScoreHouseNone;
		gHighScores[kHighScoreStoredEntries].mission = 0;
		gHighScores[kHighScoreStoredEntries].score = 0;
	} else {
		for (u1 i = 0; i < ARRAY_SIZE(gHighScores); i++) {
			gHighScores[i].active = false;
			gHighScores[i].rank = eHighScoreRank1;
			strcpy(gHighScores[i].name, "");
			gHighScores[i].house = eScoreHouseNone;
			gHighScores[i].mission = 0;
			gHighScores[i].score = 0;
		}
	}
}

// 0x0043EFD0
void SaveHighScores(void)
{
	FILE *file = FileOpen("GameSave\\hs.dat", "wb", "");
	if (file) {
		FileWrite(gHighScores, kHighScoreStoredEntries * sizeof(*gHighScores), 1, file);
		FileClose(file);
	} else {
		DebugFatal("SaveHighScores()", "Could not write to file %s",
			"GameSave\\hs.dat");
	}
}

// 0x0043F030
bf ScoreLoop(TImage *image)
{
	RECT rect;
	ch buffer[32];
	CTextBox *textBox;

	GetColourID("Yellow");
	switch (gHighScores[gSideId].house) {
	case eScoreHouseAtreides: GetColourID("Blue"); break;
	case eScoreHouseHarkonnen: GetColourID("Red"); break;
	case eScoreHouseOrdos: GetColourID("Green"); break;
	default: GetColourID("White"); break;
	}
	u1 lossDivisor = 1;
	if (gLose)
		lossDivisor = 2;
	if (gScoreDelayActive && abs(GetTickCount() - gScoreDelayTick) < 2000)
		return true;
	gScoreDelayActive = false;
	gScoreDelayTick = GetTickCount();

	/// #BUG Atreides mission zero reads the raw bits of the sound-list head as the multiplier.
	float multiplier = gCampaignTable[gScoreData[gSideId].house][gMissionNumber - 1].scoreMultiplier;

	if (gScoreData[gSideId].displayedUnitCasualties == gScoreData[gSideId].unitCasualties &&
		gScoreEnemyUnitCasualties == gScoreDisplayedEnemyUnitCasualties) {
		if (gScoreData[gSideId].displayedBuildingCasualties == gScoreData[gSideId].buildingCasualties &&
			gScoreEnemyBuildingCasualties == gScoreDisplayedEnemyBuildingCasualties) {
			if (gScoreData[gSideId].displayedSpiceHarvested == gScoreData[gSideId].spiceHarvested &&
				gScoreEnemySpiceHarvested == gScoreDisplayedEnemySpiceHarvested) {
				gScoreSkipRequested = true;
				return false;
			}
			QueueSound(GetSampleID("S_SCORETICK"), eQueuedSoundRequireEmptyQueue, 0, 0);
			if (gScoreData[gSideId].displayedSpiceHarvested != gScoreData[gSideId].spiceHarvested) {
				gScoreData[gSideId].displayedSpiceHarvested++;
				textBox = FindTextbox(gScoreInterface, "ourSpiceHarvested");
				sprintf(buffer, "%d", (u4)(gScoreData[gSideId].displayedSpiceHarvested * multiplier) / lossDivisor);
				textBox->SetfText(buffer);
				rect.left = 265;
				rect.top = 160;
				rect.bottom = 176;
				rect.right = (u4)(gScoreData[gSideId].displayedSpiceHarvested * gScoreBarScale) / gScoreSpiceWeight + 265;
				BlitClipTImage(image, &rect, 265, 160, gScoreImages[eScoreBarImagePlayerSpice], true, true);
			}
			if (gScoreEnemySpiceHarvested != gScoreDisplayedEnemySpiceHarvested) {
				gScoreDisplayedEnemySpiceHarvested++;
				textBox = FindTextbox(gScoreInterface, "theirSpiceHarvested");
				sprintf(buffer, "%d", (s4)(gScoreDisplayedEnemySpiceHarvested * multiplier));
				textBox->SetfText(buffer);
				rect.left = 265;
				rect.top = 180;
				rect.bottom = 196;
				rect.right = (u4)(gScoreDisplayedEnemySpiceHarvested * gScoreBarScale) / gScoreSpiceWeight + 265;
				BlitClipTImage(image, &rect, 265, 180, gScoreImages[eScoreBarImageEnemySpice], true, true);
			}
		} else {
			QueueSound(GetSampleID("S_SCORETICK"), eQueuedSoundRequireEmptyQueue, 0, 0);
			if (gScoreData[gSideId].displayedBuildingCasualties != gScoreData[gSideId].buildingCasualties) {
				gScoreData[gSideId].displayedBuildingCasualties++;
				textBox = FindTextbox(gScoreInterface, "ourBuildingCasualty");
				sprintf(buffer, "%d", (u4)(gScoreData[gSideId].displayedBuildingCasualties * multiplier) / lossDivisor);
				textBox->SetfText(buffer);
				rect.left = 265;
				rect.top = 100;
				rect.bottom = 116;
				rect.right = (u4)(gScoreData[gSideId].displayedBuildingCasualties * 100) / gScoreBuildingCasualtyWeight + 265;
				BlitClipTImage(image, &rect, 265, 100, gScoreImages[eScoreBarImagePlayerBuildings], true, true);
			}
			if (gScoreEnemyBuildingCasualties != gScoreDisplayedEnemyBuildingCasualties) {
				gScoreDisplayedEnemyBuildingCasualties++;
				textBox = FindTextbox(gScoreInterface, "theirBuildingCasualty");
				sprintf(buffer, "%d", (s4)(gScoreDisplayedEnemyBuildingCasualties * multiplier));
				textBox->SetfText(buffer);
				rect.left = 265;
				rect.top = 120;
				rect.bottom = 136;
				rect.right = (u4)(gScoreDisplayedEnemyBuildingCasualties * gScoreBarScale) / gScoreBuildingCasualtyWeight + 265;
				BlitClipTImage(image, &rect, 265, 120, gScoreImages[eScoreBarImageEnemyBuildings], true, true);
			}
			if (gScoreData[gSideId].displayedBuildingCasualties == gScoreData[gSideId].buildingCasualties &&
				gScoreEnemyBuildingCasualties == gScoreDisplayedEnemyBuildingCasualties) {
				gScoreDelayActive = true;
				gScoreDelayTick = GetTickCount();
			}
		}
	} else {
		QueueSound(GetSampleID("S_SCORETICK"), eQueuedSoundRequireEmptyQueue, 0, 0);
		if (gScoreData[gSideId].displayedUnitCasualties != gScoreData[gSideId].unitCasualties) {
			gScoreData[gSideId].displayedUnitCasualties++;
			textBox = FindTextbox(gScoreInterface, "ourUnitCasualty");
			sprintf(buffer, "%d", (u4)(gScoreData[gSideId].displayedUnitCasualties * multiplier) / lossDivisor);
			textBox->SetfText(buffer);
			rect.left = 265;
			rect.top = 40;
			rect.bottom = 56;
			rect.right = (u4)(gScoreData[gSideId].displayedUnitCasualties * 100) / gScoreUnitCasualtyWeight + 265;
			BlitClipTImage(image, &rect, 265, 40, gScoreImages[eScoreBarImagePlayerUnits], true, true);
		}
		if (gScoreEnemyUnitCasualties != gScoreDisplayedEnemyUnitCasualties) {
			gScoreDisplayedEnemyUnitCasualties++;
			textBox = FindTextbox(gScoreInterface, "theirUnitCasualty");
			sprintf(buffer, "%d", (s4)(gScoreDisplayedEnemyUnitCasualties * multiplier));
			textBox->SetfText(buffer);
			rect.left = 265;
			rect.top = 60;
			rect.bottom = 76;
			rect.right = (u4)(gScoreDisplayedEnemyUnitCasualties * gScoreBarScale) / gScoreUnitCasualtyWeight + 265;
			BlitClipTImage(image, &rect, 265, 60, gScoreImages[eScoreBarImageEnemyUnits], true, true);
		}
		if (gScoreData[gSideId].displayedUnitCasualties == gScoreData[gSideId].unitCasualties &&
			gScoreEnemyUnitCasualties == gScoreDisplayedEnemyUnitCasualties) {
			gScoreDelayActive = true;
			gScoreDelayTick = GetTickCount();
		}
	}

	gScoreEnemyTotal = (s4)(gScoreDisplayedEnemySpiceHarvested * multiplier);
	gScoreEnemyTotal += (s4)(gScoreDisplayedEnemyBuildingCasualties * multiplier);
	gScoreEnemyTotal += (s4)(gScoreDisplayedEnemyUnitCasualties * multiplier);
	u4 total = (u4)(gScoreData[gSideId].displayedSpiceHarvested * multiplier) / lossDivisor;
	total += (u4)(gScoreData[gSideId].displayedBuildingCasualties * multiplier) / lossDivisor;
	total += (u4)(gScoreData[gSideId].displayedUnitCasualties * multiplier) / lossDivisor;
	/// #BUG A defeat reduces each score component and then divides the total by the same penalty again.
	gCampaignScore = (s4)total / lossDivisor;
	textBox = FindTextbox(gScoreInterface, "ourScore");
	sprintf(buffer, "%d", gCampaignScore);
	textBox->SetfText(buffer);
	textBox = FindTextbox(gScoreInterface, "theirScore");
	sprintf(buffer, "%d", gScoreEnemyTotal);
	textBox->SetfText(buffer);
	return true;
}

// 0x0043FB60
void DrainScoreLoop(TImage *image)
{
	if (gScoreData[gSideId].unitCasualties > 0)
		gScoreData[gSideId].displayedUnitCasualties = gScoreData[gSideId].unitCasualties - 1;
	if (gScoreData[gSideId].buildingCasualties > 0)
		gScoreData[gSideId].displayedBuildingCasualties = gScoreData[gSideId].buildingCasualties - 1;
	if (gScoreData[gSideId].spiceHarvested > 0)
		gScoreData[gSideId].displayedSpiceHarvested = gScoreData[gSideId].spiceHarvested - 1;
	if (gScoreEnemyUnitCasualties > 0)
		gScoreDisplayedEnemyUnitCasualties = gScoreEnemyUnitCasualties - 1;
	if (gScoreEnemyBuildingCasualties > 0)
		gScoreDisplayedEnemyBuildingCasualties = gScoreEnemyBuildingCasualties - 1;
	if (gScoreEnemySpiceHarvested > 0)
		gScoreDisplayedEnemySpiceHarvested = gScoreEnemySpiceHarvested - 1;
	while (ScoreLoop(image)) {
	}
}

// 0x0043FC00
s4 ScoreToRank(u4 score)
{
	if (score >= 1350) return eHighScoreRank12;
	if (score >= 1300) return eHighScoreRank11;
	if (score >= 1200) return eHighScoreRank10;
	if (score >= 1100) return eHighScoreRank9;
	if (score >= 950) return eHighScoreRank8;
	if (score >= 800) return eHighScoreRank7;
	if (score >= 650) return eHighScoreRank6;
	if (score >= 500) return eHighScoreRank5;
	if (score >= 350) return eHighScoreRank4;
	if (score >= 300) return eHighScoreRank3;
	if (score >= 250) return eHighScoreRank2;
	return eHighScoreRank1;
}

// 0x0043FC90
void HighScores(void)
{
	ch buffer[200];
	ch name[200];
	ch command[200];
	CTextBox *box;
	POINT position;
	SIZE size;

	position.x = 90;
	position.y = 233;
	size.cx = 10;
	size.cy = 10;
	gScoreInterface->AddGroupBox("hs_border", position, size,
		GetColourID("Transparent"), GetColourID("Transparent"), "hs_table");
	position.y = 220;
	size.cx = 410;
	size.cy = 15;
	box = gScoreInterface->AddTextBox("high_scores", position, size,
		GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"),
		0, eTextBoxAlignCentre, false, 0);
	box->SetfText(GetTextString(GetTextID("SS_HighScore"), true));
	position.x = 110;
	position.y = 235;
	size.cx = 100;
	size.cy = 15;
	box = gScoreInterface->AddTextBox("name", position, size,
		GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"),
		0, eTextBoxAlignLeft, false, 0);
	box->SetfText(GetTextString(GetTextID("SS_Name"), true));
	position.x = 210;
	size.cx = 160;
	size.cy = 15;
	box = gScoreInterface->AddTextBox("rank", position, size,
		GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"),
		0, eTextBoxAlignLeft, false, 0);
	box->SetfText(GetTextString(GetTextID("SS_Rating"), true));
	position.x = 370;
	size.cx = 80;
	size.cy = 15;
	box = gScoreInterface->AddTextBox("house", position, size,
		GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"),
		0, eTextBoxAlignLeft, false, 0);
	box->SetfText(GetTextString(GetTextID("SS_House"), true));
	position.x = 450;
	size.cx = 40;
	size.cy = 15;
	box = gScoreInterface->AddTextBox("mission", position, size,
		GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"),
		0, eTextBoxAlignLeft, false, 0);
	box->SetfText(GetTextString(GetTextID("SS_Mission"), true));
	position.x = 500;
	size.cx = 60;
	size.cy = 15;
	box = gScoreInterface->AddTextBox("score", position, size,
		GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"),
		0, eTextBoxAlignLeft, false, 0);
	box->SetfText(GetTextString(GetTextID("SS_Score"), true));
	size.cx = 20;
	size.cy = 15;
	position.x = 90;
	position.y = 250;
	box = gScoreInterface->AddTextBox("slot1", position, size,
		GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"), 0, eTextBoxAlignLeft, false, 0);
	box->SetfText("1");
	position.y += size.cy;
	box = gScoreInterface->AddTextBox("slot2", position, size,
		GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"), 0, eTextBoxAlignLeft, false, 0);
	box->SetfText("2");
	position.y += size.cy;
	box = gScoreInterface->AddTextBox("slot3", position, size,
		GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"), 0, eTextBoxAlignLeft, false, 0);
	box->SetfText("3");
	position.y += size.cy;
	box = gScoreInterface->AddTextBox("slot4", position, size,
		GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"), 0, eTextBoxAlignLeft, false, 0);
	box->SetfText("4");
	position.y += size.cy;
	box = gScoreInterface->AddTextBox("slot5", position, size,
		GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"), 0, eTextBoxAlignLeft, false, 0);
	box->SetfText("5");
	position.y += size.cy;
	box = gScoreInterface->AddTextBox("slot6", position, size,
		GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"), 0, eTextBoxAlignLeft, false, 0);
	box->SetfText("6");

	u4 score = gCampaignScore;
	bf inserted = false;
	u1 insertedRow = 0;
	u1 row;
	for (row = 0; row < ARRAY_SIZE(gHighScores); row++) {
		if (!gHighScores[row].active || gHighScores[row].score < score) {
			memmove(&gHighScores[row + 1], &gHighScores[row], (kHighScoreStoredEntries - row) * sizeof(*gHighScores));
			gHighScores[row].rank = ScoreToRank(score);
			if (gHighScores[row].rank >= (eHighScoreRank12 + 1))
				gHighScores[row].rank = eHighScoreRank12;
			gHighScores[row].active = true;
			strcpy(gHighScores[row].name, "");
			switch (gSideId) {
			case eScoreHouseAtreides: gHighScores[row].house = eScoreHouseAtreides; break;
			case eScoreHouseHarkonnen: gHighScores[row].house = eScoreHouseHarkonnen; break;
			case eScoreHouseOrdos: gHighScores[row].house = eScoreHouseOrdos; break;
			default: gHighScores[row].house = eScoreHouseNone; break;
			}
			gHighScores[row].mission = gMissionNumber - 1;
			if (!gHighScores[row].mission)
				gHighScores[row].mission = 1;
			gHighScores[row].score = score;
			inserted = true;
			insertedRow = row;
			break;
		}
	}

	for (row = 0; row < ARRAY_SIZE(gHighScores); row++) {
		if (!gHighScores[row].active)
			continue;
		s4 rowY = 250 + row * size.cy;
		position.x = 110;
		size.cx = 100;
		sprintf(name, "name%d", row);
		position.y = rowY;
		if (inserted && insertedRow == row) {
			CEditBox *edit = gScoreInterface->AddEditBox(name, position, size,
				GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"), 1, 0);
			edit->SetText("");
			sprintf(command, "gHighScore%d", row);
			edit->AddCommand(eUICommandSetFromUIStringSpecial, command, "", "");
			edit->AddCommand(eUICommandBackMenu, "", "", "");
		} else {
			box = gScoreInterface->AddTextBox(name, position, size,
				GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"), 0, eTextBoxAlignLeft, false, 0);
			box->SetfText(gHighScores[row].name);
		}
		position.x = 210;
		size.cx = 130;
		sprintf(name, "rank%d", row);
		position.y = rowY;
		box = gScoreInterface->AddTextBox(name, position, size,
			GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"), 0, eTextBoxAlignLeft, false, 0);
		switch (gHighScores[row].rank) {
		case eHighScoreRank1: strcpy(buffer, GetTextString(GetTextID("Rank1"), true)); break;
		case eHighScoreRank2: strcpy(buffer, GetTextString(GetTextID("Rank2"), true)); break;
		case eHighScoreRank3: strcpy(buffer, GetTextString(GetTextID("Rank3"), true)); break;
		case eHighScoreRank4: strcpy(buffer, GetTextString(GetTextID("Rank4"), true)); break;
		case eHighScoreRank5: strcpy(buffer, GetTextString(GetTextID("Rank5"), true)); break;
		case eHighScoreRank6: strcpy(buffer, GetTextString(GetTextID("Rank6"), true)); break;
		case eHighScoreRank7: strcpy(buffer, GetTextString(GetTextID("Rank7"), true)); break;
		case eHighScoreRank8: strcpy(buffer, GetTextString(GetTextID("Rank8"), true)); break;
		case eHighScoreRank9: strcpy(buffer, GetTextString(GetTextID("Rank9"), true)); break;
		case eHighScoreRank10: strcpy(buffer, GetTextString(GetTextID("Rank10"), true)); break;
		case eHighScoreRank11: strcpy(buffer, GetTextString(GetTextID("Rank11"), true)); break;
		case eHighScoreRank12: strcpy(buffer, GetTextString(GetTextID("Rank12"), true)); break;
		default: strcpy(buffer, "Error"); break;
		}
		box->SetfText(buffer);
		position.x = 370;
		size.cx = 80;
		sprintf(name, "house%d", row);
		position.y = rowY;
		box = gScoreInterface->AddTextBox(name, position, size,
			GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"), 0, eTextBoxAlignLeft, false, 0);
		switch (gHighScores[row].house) {
		case eScoreHouseAtreides: strcpy(buffer, GetTextString(GetTextID("Atreides"), true)); break;
		case eScoreHouseHarkonnen: strcpy(buffer, GetTextString(GetTextID("Harkonnen"), true)); break;
		case eScoreHouseOrdos: strcpy(buffer, GetTextString(GetTextID("Ordos"), true)); break;
		default: strcpy(buffer, "Error"); break;
		}
		box->SetfText(buffer);
		position.x = 450;
		size.cx = 40;
		sprintf(name, "mission%d", row);
		position.y = rowY;
		box = gScoreInterface->AddTextBox(name, position, size,
			GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"), 0, eTextBoxAlignLeft, false, 0);
		sprintf(buffer, "%d", gHighScores[row].mission);
		box->SetfText(buffer);
		position.x = 500;
		size.cx = 60;
		sprintf(name, "score%d", row);
		position.y = rowY;
		box = gScoreInterface->AddTextBox(name, position, size,
			GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("Transparent"), GetColourID("White"), 0, eTextBoxAlignLeft, false, 0);
		sprintf(buffer, "%d", gHighScores[row].score);
		box->SetfText(buffer);
	}
}

// 0x004411C0
CTextBox *FindTextbox(CInterface *menu, const ch *name)
{
	if (menu == NULL) return NULL;
	for (u2 index = 0; index < ARRAY_SIZE(menu->fTextBoxes); index++) {
		CTextBox *textBox = menu->fTextBoxes[index];
		if (textBox != NULL && strcmp(name, textBox->GetfUniqueName()) == 0)
			return menu->fTextBoxes[index];
	}
	return NULL;
}

// 0x00441240
CAnimation *FindAnimation(CInterface *menu, const ch *name)
{
	if (menu == NULL) return NULL;
	for (u2 index = 0; index < ARRAY_SIZE(menu->fAnimations); index++) {
		CAnimation *animation = menu->fAnimations[index];
		if (animation != NULL && strcmp(name, animation->GetfUniqueName()) == 0)
			return menu->fAnimations[index];
	}
	return NULL;
}

// 0x004412C0
void FillScorescreenData(void)
{
	u1 activeCount = 0;
	u4 unitsLost = 0;
	u4 buildingsLost = 0;
	u4 harvested = 0;
	bf practice = gGameType == GameTypeSkirmish;

	for (u1 index = 0; index < ARRAY_SIZE(gSideArray); index++) {
		if ((gOrderQueue[index].networkParticipant && !practice) ||
			((gAIArray[index].fIsAI || index == gSideId) && practice)) {
			gScoreData[index].active = true;
			gScoreData[index].unitsLost = gSideArray[index].unitsLost;
			gScoreData[index].buildingsLost = gSideArray[index].buildingsLost;
			gScoreData[index].harvested = gSideArray[index].harvested;
			gScoreData[index].unitsKilled = gSideArray[index].unitsKilled;
			gScoreData[index].buildingsDestroyed = gSideArray[index].buildingsDestroyed;
			gScoreData[index].unitsBuilt = gSideArray[index].fUnitsBuilt;
			gScoreData[index].buildingsBuilt = gSideArray[index].fBuildingsBuilt;
			unitsLost += gScoreData[index].unitsLost;
			buildingsLost += gScoreData[index].buildingsLost;
			harvested += gScoreData[index].harvested;
			activeCount++;
		} else {
			gScoreData[index].active = false;
			gScorePlayerTotals[index] = 0;
		}
	}

	for (u1 i = 0; i < ARRAY_SIZE(gSideArray); i++) {
		if (gScoreData[i].active) {
			if (unitsLost) {
				gScoreData[i].unitCasualties =
					(unitsLost - gScoreData[i].unitsLost) * activeCount * gScoreUnitCasualtyWeight / unitsLost;
			} else {
				gScoreData[i].unitCasualties = 0;
			}
			gScoreData[i].unitCasualties -= gScoreData[i].unitsKilled;
			if (buildingsLost) {
				gScoreData[i].buildingCasualties =
					(buildingsLost - gScoreData[i].buildingsLost) * activeCount * gScoreBuildingCasualtyWeight / buildingsLost;
			} else {
				gScoreData[i].buildingCasualties = 0;
			}
			gScoreData[i].buildingCasualties -= gScoreData[i].buildingsDestroyed;
			if (harvested) {
				gScoreData[i].spiceHarvested = gScoreData[i].harvested * activeCount * gScoreSpiceWeight / harvested;
			} else {
				gScoreData[i].spiceHarvested = 0;
			}
			gScorePlayerTotals[i] = gScoreData[i].totalScore =
				gScoreData[i].buildingCasualties + gScoreData[i].spiceHarvested + gScoreData[i].unitCasualties;
		}
	}
}

// 0x00516100 Never referenced.
u1 gInterfaceUnknown00516100[248] = {0};
// 0x005161F8
bf gUIMovieLoaded = false;
// 0x005161FC
CInterface *gInterfaceHead = NULL;
// 0x00516200
CInterface *gLastINetInterface = NULL;
// 0x00516204
bf gMultiplayerEnabled = false;
// 0x00516208
bf gModemNotAvailable = false;
// 0x0051620C
bf gIPXNotAvailable = false;
// 0x00516210
bf gUDPNotAvailable = false;
// 0x00516214
TCreditsEntry **gCredits = NULL;
// 0x00516218
u4 gCreditsEntryCount = 0;
// 0x0051621C
u4 gCreditsScroll = 0;
// 0x00516220
u4 gCreditsScrollLimit = 0;
// 0x00516224
u4 gCreditsFirstLine = 0;
// 0x00516228
u4 gCreditsLastLine = 0;
// 0x0051622C
CInterface *gCreditsInterface = NULL;
// 0x00516230
u4 gCreditsEndTick = 0;
// 0x00516234
u4 gCreditsLastFrameTick = 0;
// 0x00516238
u4 gScoreEnemyUnitsLost = 0;
// 0x0051623C
u4 gScoreEnemyBuildingsLost = 0;
// 0x00516240
u4 gScoreEnemyHarvested = 0;
// 0x00516244
s4 gScoreDisplayedEnemyUnitCasualties = 0;
// 0x00516248
s4 gScoreDisplayedEnemyBuildingCasualties = 0;
// 0x0051624C
s4 gScoreDisplayedEnemySpiceHarvested = 0;
// 0x00516250
s4 gScoreEnemyUnitCasualties = 0;
// 0x00516254
s4 gScoreEnemyBuildingCasualties = 0;
// 0x00516258
s4 gScoreEnemySpiceHarvested = 0;
// 0x0051625C
CInterface *gScoreInterface = NULL;
// 0x00516260
TImage * gScoreBackgroundImage = NULL;
// 0x00516264
s4 gCampaignScore = 0;
// 0x00516268
s4 gScoreEnemyTotal = 0;
// 0x0051626C
bf gScoreHighScoresShown = false;
// 0x00516270
bf gScoreSkipRequested = false;
// 0x00516274
bf gScoreSkipPending = false;
// 0x00516278
DWORD gInterfaceInitTick2 = 0;
// 0x0051627C
DWORD gInterfaceInitTick = 0;
// 0x00516280
bf gScoreDelayActive = false;
// 0x00516284
u4 gScoreDelayTick = 0;
