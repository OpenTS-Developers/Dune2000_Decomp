/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "uiobject.h"
#include "display.h"
#include "uimanager.h"
#include "globe.h"
#include "graphlib.h"
#include "image.h"
#include "interface.h"
#include "main.h"
#include "mission.h"
#include "moviecode/assert.h"
#include "moviecode/audio.h"
#include "moviecode/ddstuff.h"
#include "moviecode/movies.h"
#include "moviecode/option.h"
#include "networkcode/connect.h"
#include "networkcode/wolapi/wolapi.h"
#include "networkcode/wolapi/chatdefs.h"
#include "networkcode/wchat.h"
#include "error.h"
#include "setup.h"
#include "side.h"
#include "sound.h"
#include "wignet.h"
#include "memory.h"
#include "network.h"
#include "file.h"
#include "winmain.h"
#include "model.h"
#include "ai.h"
#include "map.h"
#include "world.h"
#include "loadsave.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ddraw.h>
#include <io.h>
#include <malloc.h>
#include <math.h>
#include <memory.h>
#include <mmsystem.h>
#include <time.h>

#define kValueBarTextWidth 40
#define kMemberHostOffset 2
#define kMemberGroupOffset 3
#define kMemberHandicapOffset 6
#define kMemberPrefixLength 7

// 0x004CAE28
const TUICommand gUIExecutionCommands[eUICommandNone] = {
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

// 0x00482780
CUIObject::CUIObject(s4 type, const ch * name, s4 x, s4 y, s4 w, s4 h, u1 font)
{
	fType = type;
	fUniqueName = (ch *)MemoryAlloc(strlen(name) + 1, "CUIObject() fUniqueName");
	strcpy(fUniqueName, name);
	fXPos = x;
	fYPos = y;
	fWidth = w;
	fHeight = h;
	fRedrawPending = 1;
	fCommandCount = 0;
	SetFont(font);
	fDisabled = false;
	fRedrawEachTime = false;
	fGrabBgdEachTime = false;
}

// 0x00482820
CUIObject::~CUIObject(void)
{
	MemoryFree(fUniqueName);
}

// 0x00482830
void CUIObject::SetFont(u1 font)
{
	/// #BUG font is ignored, and glyph zero is used without a null check.
	fFont = 0;
	fFontChar0Height = gFont[0].glyphs[0]->height;
}

// 0x00482850
void CUIObject::ParseCommands(s4 end)
{
	ch buffer[200];
	if (fType == CInterface::eUIWidgetToggleButton) {
		static_cast<CToggleButton *>(this)->Toggle();
	}
	s4 toggle = 1;
	if (strcmp(gUIMgr->fMenus[gUIMgr->fCurrentMenu]->GetfMenuName(), "IPXLOBBY") &&
		(fType == CInterface::eUIWidgetCheckBox || fType == CInterface::eUIWidgetMultiStateBox) && gWigNet &&
		!IsPlayerHost(gWigNet->GetMemberName()) && gIsNetworkGame && gUIMgr->fMenus[gUIMgr->fCurrentMenu]->fIsMultiplayerMenu &&
		fYPos > 100) {
		sprintf(buffer, GetTextString(GetTextID("NoChangeOptions"), true));
		DisplayNetMessage(buffer);
		return;
	}
	if (gINetScreenUpdateEnabled) {
		if (!strcmp(gUIMgr->fMenus[gUIMgr->fCurrentMenu]->GetfMenuName(), "CLIENTINETGAME") &&
			(fType == CInterface::eUIWidgetCheckBox || fType == CInterface::eUIWidgetMultiStateBox) && fYPos > 100) {
			sprintf(buffer, GetTextString(GetTextID("NoChangeOptions"), true));
			DisplayInternetMessage(buffer, false);
			return;
		}
	}
	if (fType == CInterface::eUIWidgetMultiStateBox) {
		CMultiStateBox *box = static_cast<CMultiStateBox *>(this);
		u1 next = box->GetfCurrentState() + 1;
		if (box->GetfStateCount() > next) box->SetfCurrentState(next);
		else box->SetfCurrentState(0);
	}
	if (!end && fType == CInterface::eUIWidgetCheckBox) {
		for (u2 i = 0; i < fCommandCount; i++) {
			if (fCommands[i].id == eUICommandUnCheck) toggle = 0;
		}
		CCheckBox *box = static_cast<CCheckBox *>(this);
		if (toggle) {
			box->SetfCheckedState(box->GetfCheckedState() == 0);
		} else box->SetfCheckedState(1);
	}
	for (u2 index = 0; index < fCommandCount; index++) {
		if (end && gUIExecutionCommands[fCommands[index].id].executeAtEnd) {
			switch (fCommands[index].id) {
			case eUICommandSetValueS1AtEnd:
				if (fType == CInterface::eUIWidgetValueBar) {
					gUIMgr->SetValueS1AtEnd(fCommands[index].arg1, static_cast<CValueBar *>(this)->GetfValue());
				} else if (fType == CInterface::eUIWidgetListBox && static_cast<CListBox *>(this)->GetfSelectedEntry() > 0) {
					gUIMgr->SetValueS1AtEnd(fCommands[index].arg1, static_cast<CListBox *>(this)->GetfSelectedEntry() - 1);
				} else if (fType == CInterface::eUIWidgetCheckBox && static_cast<CCheckBox *>(this)->GetfCheckedState()) {
					gUIMgr->SetValueS1AtEnd(fCommands[index].arg1, atoi(fCommands[index].arg2));
				}
				break;
			case eUICommandSetValueS2AtEnd:
				if (fType == CInterface::eUIWidgetValueBar) {
					gUIMgr->SetValueS2AtEnd(fCommands[index].arg1, static_cast<CValueBar *>(this)->GetfValue());
				} else if (fType == CInterface::eUIWidgetListBox && static_cast<CListBox *>(this)->GetfSelectedEntry() > 0) {
					gUIMgr->SetValueS2AtEnd(fCommands[index].arg1, static_cast<CListBox *>(this)->GetfSelectedEntry() - 1);
				} else if (fType == CInterface::eUIWidgetCheckBox && static_cast<CCheckBox *>(this)->GetfCheckedState()) {
					gUIMgr->SetValueS2AtEnd(fCommands[index].arg1, atoi(fCommands[index].arg2));
				}
				break;
			case eUICommandSetValueS4AtEnd:
				if (fType == CInterface::eUIWidgetValueBar) {
					gUIMgr->SetValueS4AtEnd(fCommands[index].arg1, static_cast<CValueBar *>(this)->GetfValue());
				} else if (fType == CInterface::eUIWidgetListBox && static_cast<CListBox *>(this)->GetfSelectedEntry() > 0) {
					gUIMgr->SetValueS4AtEnd(fCommands[index].arg1, static_cast<CListBox *>(this)->GetfSelectedEntry() - 1);
				} else if (fType == CInterface::eUIWidgetCheckBox && static_cast<CCheckBox *>(this)->GetfCheckedState()) {
					gUIMgr->SetValueS4AtEnd(fCommands[index].arg1, atol(fCommands[index].arg2));
				}
				break;
			case eUICommandSetValueU1AtEnd:
				if (fType == CInterface::eUIWidgetValueBar) {
					gUIMgr->SetValueU1AtEnd(fCommands[index].arg1, static_cast<CValueBar *>(this)->GetfValue());
				} else if (fType == CInterface::eUIWidgetListBox && static_cast<CListBox *>(this)->GetfSelectedEntry() > 0) {
					gUIMgr->SetValueU1AtEnd(fCommands[index].arg1, static_cast<CListBox *>(this)->GetfSelectedEntry() - 1);
				} else if (fType == CInterface::eUIWidgetCheckBox && static_cast<CCheckBox *>(this)->GetfCheckedState()) {
					gUIMgr->SetValueU1AtEnd(fCommands[index].arg1, atoi(fCommands[index].arg2));
				}
				break;
			case eUICommandSetValueU2AtEnd:
				if (fType == CInterface::eUIWidgetValueBar) {
					gUIMgr->SetValueU2AtEnd(fCommands[index].arg1, static_cast<CValueBar *>(this)->GetfValue());
				} else if (fType == CInterface::eUIWidgetListBox && static_cast<CListBox *>(this)->GetfSelectedEntry() > 0) {
					gUIMgr->SetValueU2AtEnd(fCommands[index].arg1, static_cast<CListBox *>(this)->GetfSelectedEntry() - 1);
				} else if (fType == CInterface::eUIWidgetCheckBox && static_cast<CCheckBox *>(this)->GetfCheckedState()) {
					gUIMgr->SetValueU2AtEnd(fCommands[index].arg1, atoi(fCommands[index].arg2));
				}
				break;
			case eUICommandSetValueU4AtEnd:
				if (fType == CInterface::eUIWidgetValueBar) {
					gUIMgr->SetValueU4AtEnd(fCommands[index].arg1, static_cast<CValueBar *>(this)->GetfValue());
				} else if (fType == CInterface::eUIWidgetListBox && static_cast<CListBox *>(this)->GetfSelectedEntry() > 0) {
					gUIMgr->SetValueU4AtEnd(fCommands[index].arg1, static_cast<CListBox *>(this)->GetfSelectedEntry() - 1);
				} else if (fType == CInterface::eUIWidgetCheckBox && static_cast<CCheckBox *>(this)->GetfCheckedState()) {
					gUIMgr->SetValueU4AtEnd(fCommands[index].arg1, atol(fCommands[index].arg2));
				}
				break;
			case eUICommandSetValueBFAtEnd: gUIMgr->SetValueBFAtEnd(fCommands[index].arg1, this); break;
			case eUICommandSetStringAtEnd:
				if (fType == CInterface::eUIWidgetEditBox) gUIMgr->SetStringAtEnd(fCommands[index].arg1, static_cast<CEditBox *>(this)->GetfText());
				break;
			}
		} else if (!end && !gUIExecutionCommands[fCommands[index].id].executeAtEnd) {
			switch (fCommands[index].id) {
			case eUICommandSetLanguageTo:
				gUIMgr->SetLanguageTo(fCommands[index].arg1);
				break;
			case eUICommandRetryCDInDrive:
				RetryCDInDrive();
				break;
			case eUICommandNoCDSoQuit:
				NoCDSoQuit();
				break;
			case eUICommandCheckForCD:
				if (!CheckForCD(this, false)) return;
				break;
			case eUICommandInsertCD:
				if (!CheckForCD(this, true)) return;
				break;
			case eUICommandLeftGame:
				LeftGame();
				break;
			case eUICommandAbortGame:
				AbortGame();
				break;
			case eUICommandRemoveUserName:
				gUIMgr->RemoveUserName();
				break;
			case eUICommandQueryRemoveUserName: {
				CListBox *list = gUIMgr->FindListBox("userNames", gUIMgr->FindMenu("INETLOGON"));
				if (list && list->GetfSelectedEntry() > 0) gUIMgr->QueueMenu(eUICommandJumpToMenu, "REMOVE_USERNAME", NULL);
				break;
			}
			case eUICommandDune2000CdCheck: {
				if (gSpawnCheckEnabled && gSpawnedGame && !IsGameCDAvailable(false)) {
					gUIMgr->QueueMenu(eUICommandJumpToMenu, "CD_REQUIRED", NULL);
					return;
				}
				break;
			}
			case eUICommandDisplayNetMessage:
				sprintf(buffer, GetTextString(GetTextID(fCommands[index].arg1), true));
				if (gGameType == GameTypeInternet) DisplayInternetMessage(buffer, false);
				else DisplayNetMessage(buffer);
				break;
			case eUICommandSetEditFocus: {
				if (fType == CInterface::eUIWidgetEditBox) {
					CEditBox *edit = static_cast<CEditBox *>(this);
					edit->SetfFocused(0);
					CEditBox *target = gUIMgr->FindEditBox(fCommands[index].arg1, NULL);
					if (target) target->SetfFocused(1);
				}
				/// #BUG SetEditFocus falls through DisableThis into CheckIfValueS1, which can stop the command list.
			}
			case eUICommandDisableThis: {
				if (fType == CInterface::eUIWidgetButton) fDisabled = true;
			}
			case eUICommandCheckIfValueS1:
				if (!gUIMgr->CheckIfValueS1(this, fCommands[index].arg1, fCommands[index].arg2)) return;
				break;
			case eUICommandCheckIfValueS2:
				if (!gUIMgr->CheckIfValueS2(this, fCommands[index].arg1, fCommands[index].arg2)) return;
				break;
			case eUICommandCheckIfValueS4:
				if (!gUIMgr->CheckIfValueS4(this, fCommands[index].arg1, fCommands[index].arg2)) return;
				break;
			case eUICommandCheckIfValueU1:
				if (!gUIMgr->CheckIfValueU1(this, fCommands[index].arg1, fCommands[index].arg2)) return;
				break;
			case eUICommandCheckIfValueU2:
				if (!gUIMgr->CheckIfValueU2(this, fCommands[index].arg1, fCommands[index].arg2)) return;
				break;
			case eUICommandCheckIfValueU4:
				if (!gUIMgr->CheckIfValueU4(this, fCommands[index].arg1, fCommands[index].arg2)) return;
				break;
			case eUICommandCheckIfValueBF:
				if (!gUIMgr->CheckIfValueBF(this, fCommands[index].arg1, fCommands[index].arg2)) return;
				break;
			case eUICommandCheckIfValueEC:
				if (!gUIMgr->CheckIfValueEC(this, fCommands[index].arg1, fCommands[index].arg2)) return;
				break;
			case eUICommandUnCheck:
				gUIMgr->UnCheck(fCommands[index].arg1, 0);
				break;
			case eUICommandAddStringInList:
				if (fType == CInterface::eUIWidgetEditBox) gUIMgr->AddStringInList(static_cast<CEditBox *>(this), fCommands[index].arg1);
				else if (fType == CInterface::eUIWidgetButton) gUIMgr->AddStringInList(static_cast<CButton *>(this), fCommands[index].arg1);
				break;
			case eUICommandRemoveStringInList:
				gUIMgr->RemoveStringInList(fCommands[index].arg1);
				break;
			case eUICommandSetStringInTextBox:
				gUIMgr->SetStringInTextBox(fCommands[index].arg2, fCommands[index].arg1);
				break;
			case eUICommandSendInGameMsgTo:
				gUIMgr->SendInGameMsgTo(gMainMessageRecipient);
				break;
			case eUICommandSendMsgToAll:
				gUIMgr->SendMsgToAll(this, fCommands[index].arg1);
				break;
			case eUICommandSendUIMsgToAll:
				gUIMgr->JoinSessionDbl(this, fCommands[index].arg1, NULL);
				break;
			case eUICommandSendINetMsgToAll:
				if (fType == CInterface::eUIWidgetEditBox) SendINetMsgToAll(fUniqueName, fCommands[index].arg1, false);
				else SendINetMsgToAll(fCommands[index].arg1, fCommands[index].arg2, true);
				break;
			case eUICommandBackView:
				BackView();
				break;
			case eUICommandHomeView:
				HomeView();
				break;
			case eUICommandSendGameOptions:
				SendGameOptions(fCommands[index].arg1, NULL);
				break;
			case eUICommandConnectToWWChat:
				gUIMgr->ConnectToWWChat();
				break;
			case eUICommandStartGame:
				gUIMgr->StartGame();
				break;
			case eUICommandStartSession:
				gUIMgr->StartSession();
				break;
			case eUICommandJoinSession:
				gUIMgr->JoinSession(this, fCommands[index].arg1);
				break;
			case eUICommandReEnterLobby:
				gUIMgr->ReEnterLobby();
				break;
			case eUICommandBreakFromSession:
				gUIMgr->BreakFromSession();
				break;
			case eUICommandBreakFromLobby:
				gUIMgr->BreakFromLobby();
				break;
			case eUICommandBanUser:
				BanUser();
				break;
			case eUICommandCreateWigNet:
				CreateWigNet();
				break;
			case eUICommandDestroyWigNet:
				DestroyWigNet(false);
				break;
			case eUICommandCloseSession:
				if (gWigNet) gWigNet->CloseSession(1);
				break;
			case eUICommandReturnPageMessage:
				if (gGameState == GameStateMainLoop && gGameType == GameTypeInternet) ReturnPageMessage();
				break;
			case eUICommandLaunchDune2KLadder:
				if (gGameType == GameTypeInternet) LaunchDune2KLadder();
				break;
			case eUICommandLaunchGameBrowse:
				if (gGameType == GameTypeInternet) LaunchGameBrowse();
				break;
			case eUICommandLaunchChatHelp:
				if (gGameType == GameTypeInternet) LaunchChatHelp();
				break;
			case eUICommandCancelDownload:
				if (gGameType == GameTypeInternet) DownloadCancel(fCommands[index].arg1);
				break;
			case eUICommandAbortDownload:
				if (gGameType == GameTypeInternet) DownloadAbort();
				break;
			case eUICommandStartDownload:
				if (gGameType == GameTypeInternet) DownloadStart();
				break;
			case eUICommandDownloadFinished:
				if (gGameType == GameTypeInternet) DownloadFinished();
				break;
			case eUICommandJoinINetChannel:
				JoinINetChannel(fCommands[index].arg1);
				break;
			case eUICommandJoinPrivateGame:
				JoinPrivateGame(fCommands[index].arg1);
				break;
			case eUICommandCreateGameChannel:
				CreateGameChannel(fCommands[index].arg1);
				break;
			case eUICommandCreateChatChannel:
				CreateChatChannel(fCommands[index].arg1);
				break;
			case eUICommandCreateNewChannel:
				CreateNewChannel();
				break;
			case eUICommandLeaveINetChannel:
				LeaveINetChannel(true);
				break;
			case eUICommandRequestChatChannels:
				RequestChatChannels();
				break;
			case eUICommandRequestGameChannels:
				RequestGameChannels();
				break;
			case eUICommandRequestUserKick:
				RequestINetUserKick();
				break;
			case eUICommandRequestGameStart:
				RequestINetGameStart();
				break;
			case eUICommandRequestUserSquelch:
				RequestINetUserSquelch();
				break;
			case eUICommandRequestFindUser:
				RequestINetFindUser();
				break;
			case eUICommandRequestPageUser:
				RequestINetPageUser();
				break;
			case eUICommandRefreshINetLobbyList:
				RefreshINetLobbyList(true, true);
				break;
			case eUICommandPreviousMission:
				PreviousMission();
				break;
			case eUICommandNextMission:
				NextMission();
				break;
			case eUICommandSetValueS1To:
				gUIMgr->SetValueS1To(fCommands[index].arg1, fCommands[index].arg2);
				break;
			case eUICommandSetValueS2To:
				gUIMgr->SetValueS2To(fCommands[index].arg1, fCommands[index].arg2);
				break;
			case eUICommandSetValueS4To:
				gUIMgr->SetValueS4To(fCommands[index].arg1, fCommands[index].arg2);
				break;
			case eUICommandSetValueU1To:
				gUIMgr->SetValueU1To(fCommands[index].arg1, fCommands[index].arg2);
				break;
			case eUICommandSetValueU2To:
				gUIMgr->SetValueU2To(fCommands[index].arg1, fCommands[index].arg2);
				break;
			case eUICommandSetValueU4To:
				gUIMgr->SetValueU4To(fCommands[index].arg1, fCommands[index].arg2);
				break;
			case eUICommandSetValueBFTo:
				gUIMgr->SetValueBFTo(fCommands[index].arg1, fCommands[index].arg2);
				break;
			case eUICommandSetValueECTo:
				gUIMgr->SetValueECTo(fCommands[index].arg1, fCommands[index].arg2);
				break;
			case eUICommandSetStringTo:
				gUIMgr->SetStringTo(fCommands[index].arg1, fCommands[index].arg2);
				break;
			case eUICommandSetFromUIValueS1To:
				gUIMgr->SetFromUIValueS1To(fCommands[index].arg1, this);
				break;
			case eUICommandSetFromUIValueS2To:
				gUIMgr->SetFromUIValueS2To(fCommands[index].arg1, this);
				break;
			case eUICommandSetFromUIValueS4To:
				gUIMgr->SetFromUIValueS4To(fCommands[index].arg1, this);
				break;
			case eUICommandSetFromUIValueU1To:
				gUIMgr->SetFromUIValueU1To(fCommands[index].arg1, this);
				break;
			case eUICommandSetFromUIValueU2To:
				gUIMgr->SetFromUIValueU2To(fCommands[index].arg1, this);
				break;
			case eUICommandSetFromUIValueU4To:
				gUIMgr->SetFromUIValueU4To(fCommands[index].arg1, this);
				break;
			case eUICommandSetFromUIBFValueTo:
				gUIMgr->SetFromUIValueBFTo(fCommands[index].arg1, this);
				break;
			case eUICommandSetFromUIECValueTo:
				gUIMgr->SetFromUIValueECTo(fCommands[index].arg1, this);
				break;
			case eUICommandSetFromUIStringTo:
				gUIMgr->SetFromUIStringTo(fCommands[index].arg1, this);
				break;
			case eUICommandSetIfOn:
				if (fType == CInterface::eUIWidgetToggleButton) gUIMgr->SetIfOn(fCommands[index].arg1, fCommands[index].arg2, static_cast<CToggleButton *>(this)->GetfCurrentState());
				break;
			case eUICommandSetIfOff:
				if (fType == CInterface::eUIWidgetToggleButton) gUIMgr->SetIfOff(fCommands[index].arg1, fCommands[index].arg2, static_cast<CToggleButton *>(this)->GetfCurrentState());
				break;
			case eUICommandResetDDraw:
				gUIMgr->ResetDDraw();
				break;
			case eUICommandSetAnimationState:
				gUIMgr->SetAnimationState(fCommands[index].arg1, fCommands[index].arg2);
				break;
			case eUICommandJumpIfSelected:
				gUIMgr->JumpIfSelected(fCommands[index].arg1, fCommands[index].arg2);
				break;
			case eUICommandCreateProcess:
				CreateControlProcess(fCommands[index].arg1);
				break;
			case eUICommandJoinFindGame:
				JoinFindGame();
				break;
			case eUICommandEditBoxEmpty:
				if (IsEditBoxEmpty(fCommands[index].arg1)) return;
				break;
			case eUICommandForceButtonDown:
				if (fType == CInterface::eUIWidgetEditBox) ForceButtonDown(fCommands[index].arg1);
				break;
			case eUICommandAddPhoneToList:
				gUIMgr->AddPhoneToList(fCommands[index].arg1, fCommands[index].arg2, fCommands[index].arg3);
				break;
			case eUICommandDeleteEntry:
				gUIMgr->DeleteEntry(fCommands[index].arg1);
				break;
			case eUICommandSavePhoneInfo:
				gUIMgr->SavePhoneInfo(fCommands[index].arg1);
				break;
			case eUICommandSavePhoneNumbers:
				gUIMgr->SavePhoneNumbers(fCommands[index].arg1, fCommands[index].arg2, fCommands[index].arg3);
				break;
			case eUICommandSaveUserNames:
				gUIMgr->SaveUserNames();
				break;
			case eUICommandStoreUserNames:
				gUIMgr->StoreUserNames();
				break;
			case eUICommandWigNetError:
				WigNetError();
				break;
			case eUICommandStartRegisterProg:
				StartRegisterProg();
				break;
			case eUICommandParseEndCommands:
				gUIMgr->ParseEndCommands(this);
				break;
			case eUICommandUISaveGame:
				gUIMgr->UISaveGame(fCommands[index].arg1, fCommands[index].arg2, true);
				break;
			case eUICommandUICheckSaveGame:
				gUIMgr->UICheckSaveGame(fCommands[index].arg1, fCommands[index].arg2);
				break;
			case eUICommandLoadMission:
				gUIMgr->LoadMission(fCommands[index].arg1);
				break;
			case eUICommandUILoadGame:
				gUIMgr->UILoadGame(fCommands[index].arg1);
				break;
			case eUICommandParseEditBox:
				gUIMgr->ParseEditBox(fCommands[index].arg1);
				break;
			case eUICommandDeleteGame:
				gUIMgr->DeleteGame(fCommands[index].arg1);
				break;
			case eUICommandLoadSavedGame:
				gUIMgr->LoadSavedGame(fCommands[index].arg1);
				break;
			case eUICommandPlayCDTrack:
				gUIMgr->PlayCDTrack(fCommands[index].arg1);
				break;
			case eUICommandStopCDTrack:
				gUIMgr->StopCDTrack((s4)fCommands[index].arg1);
				break;
			case eUICommandResetToggleButton:
				gUIMgr->ResetToggleButton(fCommands[index].arg1);
				break;
			case eUICommandRestartGame:
				RestartGame();
				break;
			case eUICommandQuitMenu: case eUICommandBackMenuAndJumpTo: case eUICommandBackMenu: case eUICommandGoBackMenu: case eUICommandJumpToMenu: case eUICommandQuitAndJumpToMenu: case eUICommandRemoveMenu: case eUICommandBackTo: case eUICommandBackToAndJumpTo: {
				gUIMgr->Back(fCommands[index].id, fCommands[index].arg1, fCommands[index].arg2);
				break;
			}

			}
		}
	}
}

// 0x00483B80
void CUIObject::ApplyValue(void)
{
	for (u2 i = 0; i < fCommandCount; i++) {
		switch (fCommands[i].id) {
		case eUICommandStaySelectedSpecial:
			if (fType == CInterface::eUIWidgetListBox) {
				StaySelectedSpecial(static_cast<CListBox *>(this));
			}
			break;
		case eUICommandGetMapFromList:
			if (fType == CInterface::eUIWidgetListBox) {
				GetMapFromList(static_cast<CListBox *>(this));
			}
			break;
		case eUICommandCopyToEditBox:
			if (fType == CInterface::eUIWidgetListBox) {
				gUIMgr->CopyToEditBox(fCommands[i].arg1, static_cast<CListBox *>(this), NULL, fCommands[i].arg2);
			}
			break;
		case eUICommandCopyUserToEditBoxes:
			if (fType == CInterface::eUIWidgetListBox) {
				gUIMgr->CopyUserToEditBoxes(static_cast<CListBox *>(this), fCommands[i].arg1, fCommands[i].arg2);
			}
			break;
		case eUICommandCopyToEditBoxAll:
			if (fType == CInterface::eUIWidgetListBox) {
				gUIMgr->CopyToEditBox(fCommands[i].arg1, static_cast<CListBox *>(this), "\254", fCommands[i].arg2);
			}
			break;
		case eUICommandSetValueS1Special:
			if (fType == CInterface::eUIWidgetListBox && static_cast<CListBox *>(this)->GetfSelectedEntry() > 0) {
				gUIMgr->SetValueS1Special(fCommands[i].arg1, static_cast<CListBox *>(this)->GetfSelectedEntry() - 1);
			} else if (fType == CInterface::eUIWidgetValueBar) {
				gUIMgr->SetValueS1Special(fCommands[i].arg1, static_cast<CValueBar *>(this)->GetfValue());
			}
			break;
		case eUICommandSetValueS1SpecialFrom:
			gUIMgr->SetValueS1SpecialFrom(fCommands[i].arg1, fCommands[i].arg2);
			break;
		case eUICommandSetValueS2Special:
			if (fType == CInterface::eUIWidgetListBox && static_cast<CListBox *>(this)->GetfSelectedEntry() > 0) {
				gUIMgr->SetValueS2Special(fCommands[i].arg1, static_cast<CListBox *>(this)->GetfSelectedEntry() - 1);
			} else if (fType == CInterface::eUIWidgetValueBar) {
				gUIMgr->SetValueS2Special(fCommands[i].arg1, static_cast<CValueBar *>(this)->GetfValue());
			}
			break;
		case eUICommandSetValueS2SpecialFrom:
			gUIMgr->SetValueS2SpecialFrom(fCommands[i].arg1, fCommands[i].arg2);
			break;
		case eUICommandSetValueS4Special:
			if (fType == CInterface::eUIWidgetListBox && static_cast<CListBox *>(this)->GetfSelectedEntry() > 0) {
				gUIMgr->SetValueS4Special(fCommands[i].arg1, static_cast<CListBox *>(this)->GetfSelectedEntry() - 1);
			} else if (fType == CInterface::eUIWidgetValueBar) {
				gUIMgr->SetValueS4Special(fCommands[i].arg1, static_cast<CValueBar *>(this)->GetfValue());
			}
			break;
		case eUICommandSetValueS4SpecialFrom:
			gUIMgr->SetValueS4SpecialFrom(fCommands[i].arg1, fCommands[i].arg2);
			break;
		case eUICommandSetValueU1Special:
			if (fType == CInterface::eUIWidgetListBox && static_cast<CListBox *>(this)->GetfSelectedEntry() > 0) {
				gUIMgr->SetValueU1Special(fCommands[i].arg1, static_cast<CListBox *>(this)->GetfSelectedEntry() - 1);
			} else if (fType == CInterface::eUIWidgetValueBar) {
				gUIMgr->SetValueU1Special(fCommands[i].arg1, static_cast<CValueBar *>(this)->GetfValue());
			}
			break;
		case eUICommandSetValueU1SpecialFrom:
			gUIMgr->SetValueU1SpecialFrom(fCommands[i].arg1, fCommands[i].arg2);
			break;
		case eUICommandSetValueU2Special:
			if (fType == CInterface::eUIWidgetListBox && static_cast<CListBox *>(this)->GetfSelectedEntry() > 0) {
				gUIMgr->SetValueU2Special(fCommands[i].arg1, static_cast<CListBox *>(this)->GetfSelectedEntry() - 1);
			} else if (fType == CInterface::eUIWidgetValueBar) {
				gUIMgr->SetValueU2Special(fCommands[i].arg1, static_cast<CValueBar *>(this)->GetfValue());
			}
			break;
		case eUICommandSetValueU2SpecialFrom:
			gUIMgr->SetValueU2SpecialFrom(fCommands[i].arg1, fCommands[i].arg2);
			break;
		case eUICommandSetValueU4Special:
			if (fType == CInterface::eUIWidgetListBox && static_cast<CListBox *>(this)->GetfSelectedEntry() > 0) {
				gUIMgr->SetValueU4Special(fCommands[i].arg1, static_cast<CListBox *>(this)->GetfSelectedEntry() - 1);
			} else if (fType == CInterface::eUIWidgetValueBar) {
				gUIMgr->SetValueU4Special(fCommands[i].arg1, static_cast<CValueBar *>(this)->GetfValue());
			}
			break;
		case eUICommandSetValueU4SpecialFrom:
			gUIMgr->SetValueU4SpecialFrom(fCommands[i].arg1, fCommands[i].arg2);
			break;
		case eUICommandSetValueBFSpecial:
			gUIMgr->SetValueBFSpecial(fCommands[i].arg1, fCommands[i].arg2);
			break;
		case eUICommandSetValueBFSpecialFrom:
			gUIMgr->SetValueBFSpecialFrom(fCommands[i].arg1, fCommands[i].arg2);
			break;
		/// #BUG Both EC special commands look up Boolean globals instead of handling enum values.
		case eUICommandSetValueECSpecial:
			gUIMgr->SetValueBFSpecial(fCommands[i].arg1, fCommands[i].arg2);
			break;
		case eUICommandSetValueECSpecialFrom:
			gUIMgr->SetValueBFSpecialFrom(fCommands[i].arg1, fCommands[i].arg2);
			break;
		case eUICommandSetStringSpecial:
			gUIMgr->SetStringSpecial(fCommands[i].arg1, fCommands[i].arg2);
			break;
		case eUICommandSetStringSpecialFrom:
			gUIMgr->SetStringSpecialFrom(fCommands[i].arg1, fCommands[i].arg2);
			break;
		case eUICommandSetFromUIStringSpecial:
			gUIMgr->SetFromUIStringTo(fCommands[i].arg1, this);
			break;
		}
	}
}

// 0x00484000
void CUIObject::HandleCommand(s4 id, ch *arg1, ch *arg2, ch *arg3, CInterface *menu)
{
	switch (id) {
	case eUICommandLoadGfxIfValueU1Is:
		if (fType == CInterface::eUIWidgetGroupBox) {
			gUIMgr->LoadGfxIfValueU1Is(this, arg1, arg2, arg3);
			return;
		}
		break;
	case eUICommandGetLobbyList:
		if (fType == CInterface::eUIWidgetListBox) {
			gUIMgr->GetLobbyList(static_cast<CListBox *>(this), arg1, menu);
			return;
		}
		break;
	case eUICommandGetMapList:
		if (fType == CInterface::eUIWidgetListBox) {
			gUIMgr->GetMapList(static_cast<CListBox *>(this));
			return;
		}
		break;
	case eUICommandStaySelected:
		if (fType == CInterface::eUIWidgetListBox) {
			StaySelected(static_cast<CListBox *>(this));
			return;
		}
		break;
	case eUICommandRedrawEachTime:
		fRedrawEachTime = true;
		return;
	case eUICommandGrabBgdEachTime:
		fGrabBgdEachTime = true;
		return;
	case eUICommandEnterText:
		gUIMgr->EnterText(this, arg1);
		return;
	case eUICommandSetOnIf:
		if (fType == CInterface::eUIWidgetToggleButton) {
			gUIMgr->SetOnIf(this, arg1, arg2);
			return;
		}
		break;
	case eUICommandSetOffIf:
		if (fType == CInterface::eUIWidgetToggleButton) {
			gUIMgr->SetOffIf(this, arg1, arg2);
			return;
		}
		break;
	case eUICommandGetComPorts:
		if (fType == CInterface::eUIWidgetListBox) {
			GetComPorts(static_cast<CListBox *>(this));
			return;
		}
		break;
	case eUICommandLoadPhoneInfo:
		if (fType == CInterface::eUIWidgetListBox) {
			gUIMgr->LoadPhoneInfo(static_cast<CListBox *>(this));
			return;
		}
		break;
	case eUICommandLoadUserNames:
		if (fType == CInterface::eUIWidgetListBox) {
			gUIMgr->LoadUserNames(static_cast<CListBox *>(this));
			return;
		}
		break;
	case eUICommandCheck:
		if (fType == CInterface::eUIWidgetCheckBox) {
			static_cast<CCheckBox *>(this)->SetfCheckedState(1);
			return;
		}
		break;
	case eUICommandGetValueS1Init:
		if (fType == CInterface::eUIWidgetValueBar) {
			CValueBar *bar = static_cast<CValueBar *>(this);
			s1 *value = GetValueS1Init(arg1);
			s4 maximum = bar->GetfMaximum();
			if (*value > (s1)maximum) *value = maximum;
			s4 minimum = bar->GetfMinimum();
			if (*value < (s1)minimum) *value = minimum;
			bar->UpdateValueBar(*value);
		}
		return;
	case eUICommandGetValueS2Init:
		if (fType == CInterface::eUIWidgetValueBar) {
			CValueBar *bar = static_cast<CValueBar *>(this);
			s2 *value = GetValueS2Init(arg1);
			s4 maximum = bar->GetfMaximum();
			if (*value > (s2)maximum) *value = maximum;
			s4 minimum = bar->GetfMinimum();
			if (*value < (s2)minimum) *value = minimum;
			bar->UpdateValueBar(*value);
		}
		return;
	case eUICommandGetValueS4Init:
		if (fType == CInterface::eUIWidgetValueBar) {
			CValueBar *bar = static_cast<CValueBar *>(this);
			s4 *value = GetValueS4Init(arg1);
			s4 maximum = bar->GetfMaximum();
			if (*value > maximum) *value = maximum;
			s4 minimum = bar->GetfMinimum();
			if (*value < minimum) *value = minimum;
			bar->UpdateValueBar(*value);
		}
		return;
	case eUICommandGetValueU1MaxInit:
		if (fType == CInterface::eUIWidgetValueBar) {
			u1 maximum = gUIMgr->GetValueU1MaxInit(arg1);
			fRedrawPending = 1;
			static_cast<CValueBar *>(this)->fMaximum = maximum;
			return;
		}
		break;
	case eUICommandGetValueU2MaxInit:
		if (fType == CInterface::eUIWidgetValueBar) {
			static_cast<CValueBar *>(this)->fMaximum = gUIMgr->GetValueU2MaxInit(arg1);
			fRedrawPending = 1;
			return;
		}
		break;
	case eUICommandGetValueU4MaxInit:
		if (fType == CInterface::eUIWidgetValueBar) {
			static_cast<CValueBar *>(this)->fMaximum = gUIMgr->GetValueU4MaxInit(arg1);
			fRedrawPending = 1;
			return;
		}
		break;
	case eUICommandGetValueS1MaxInit:
		if (fType == CInterface::eUIWidgetValueBar) {
			static_cast<CValueBar *>(this)->fMaximum = gUIMgr->GetValueS1MaxInit(arg1);
			fRedrawPending = 1;
			return;
		}
		break;
	case eUICommandGetValueS2MaxInit:
		if (fType == CInterface::eUIWidgetValueBar) {
			static_cast<CValueBar *>(this)->fMaximum = gUIMgr->GetValueS2MaxInit(arg1);
			fRedrawPending = 1;
			return;
		}
		break;
	case eUICommandGetValueS4MaxInit:
		if (fType == CInterface::eUIWidgetValueBar) {
			static_cast<CValueBar *>(this)->fMaximum = gUIMgr->GetValueS4MaxInit(arg1);
			fRedrawPending = 1;
			return;
		}
		break;
	case eUICommandGetValueU1Init:
		if (fType == CInterface::eUIWidgetValueBar) {
			CValueBar *bar = static_cast<CValueBar *>(this);
			u1 *value = GetValueU1Init(arg1);
			u4 maximum = bar->GetfMaximum();
			if (*value > maximum) *value = maximum;
			u4 minimum = bar->GetfMinimum();
			if (*value < minimum) *value = minimum;
			bar->UpdateValueBar(*value);
		}
		return;
	case eUICommandGetValueU2Init:
		if (fType == CInterface::eUIWidgetValueBar) {
			CValueBar *bar = static_cast<CValueBar *>(this);
			u2 *value = GetValueU2Init(arg1);
			u4 maximum = bar->GetfMaximum();
			if (*value > maximum) *value = maximum;
			u4 minimum = bar->GetfMinimum();
			if (*value < minimum) *value = minimum;
			bar->UpdateValueBar(*value);
		}
		return;
	case eUICommandGetValueU4Init:
		if (fType == CInterface::eUIWidgetValueBar) {
			CValueBar *bar = static_cast<CValueBar *>(this);
			u4 *value = GetValueU4Init(arg1);
			u4 maximum = bar->GetfMaximum();
			if (*value > maximum) *value = maximum;
			u4 minimum = bar->GetfMinimum();
			if (*value < minimum) *value = minimum;
			bar->UpdateValueBar(*value);
		}
		return;
	case eUICommandGetValueECInit:
		if (fType == CInterface::eUIWidgetAnimation) {
			static_cast<CAnimation *>(this)->SetState(gUIMgr->GetValueECInit(arg1));
			return;
		}
		break;
	case eUICommandGetStringInit:
		if (fType == CInterface::eUIWidgetEditBox) {
			static_cast<CEditBox *>(this)->SetText(gUIMgr->GetStringInit(arg1));
			return;
		}
		if (fType == CInterface::eUIWidgetTextBox) {
			CTextBox *box = static_cast<CTextBox *>(this);
			if (gUIMgr->GetStringInit(arg1)) box->SetfText(gUIMgr->GetStringInit(arg1));
			else if (GetTextID(arg1) == 0 && strcmp(arg1, "NoText") == 0) box->SetfTextID(GetTextID(arg1));
			else box->SetfText(arg1);
			return;
		}
		break;
	case eUICommandCheckIfValueS1Init:
		gUIMgr->CheckIfValueS1(this, arg1, arg2);
		return;
	case eUICommandCheckIfValueS2Init:
		gUIMgr->CheckIfValueS2(this, arg1, arg2);
		return;
	case eUICommandCheckIfValueS4Init:
		gUIMgr->CheckIfValueS4(this, arg1, arg2);
		return;
	case eUICommandCheckIfValueU1Init:
		gUIMgr->CheckIfValueU1(this, arg1, arg2);
		return;
	case eUICommandCheckIfValueU2Init:
		gUIMgr->CheckIfValueU2(this, arg1, arg2);
		return;
	case eUICommandCheckIfValueU4Init:
		gUIMgr->CheckIfValueU4(this, arg1, arg2);
		return;
	case eUICommandCheckIfValueBFInit:
		gUIMgr->CheckIfValueBF(this, arg1, arg2);
		return;
	case eUICommandCheckIfValueECInit:
		gUIMgr->CheckIfValueEC(this, arg1, arg2);
		return;
	case eUICommandGetStringIfValueS1Init:
		gUIMgr->GetStringIfValueS1Init(this, arg1, arg2, arg3);
		return;
	case eUICommandGetStringIfValueS2Init:
		gUIMgr->GetStringIfValueS2Init(this, arg1, arg2, arg3);
		return;
	case eUICommandGetStringIfValueS4Init:
		gUIMgr->GetStringIfValueS4Init(this, arg1, arg2, arg3);
		return;
	case eUICommandGetStringIfValueU1Init:
		gUIMgr->GetStringIfValueU1Init(this, arg1, arg2, arg3);
		return;
	case eUICommandGetStringIfValueU2Init:
		gUIMgr->GetStringIfValueU2Init(this, arg1, arg2, arg3);
		return;
	case eUICommandGetStringIfValueU4Init:
		gUIMgr->GetStringIfValueU4Init(this, arg1, arg2, arg3);
		return;
	case eUICommandGetStringIfValueBFInit:
		gUIMgr->GetStringIfValueBFInit(this, arg1, arg2, arg3);
		return;
	case eUICommandGetStringIfValueECInit:
		gUIMgr->GetStringIfValueECInit(this, arg1, arg2, arg3);
		return;
	case eUICommandNoSpaces:
		if (fType == CInterface::eUIWidgetEditBox) {
			static_cast<CEditBox *>(this)->fExcludedCharacterMask |= EDITBOXEXCLUDEFLAGS_SPACE;
			return;
		}
		break;
	case eUICommandNoLetters:
		if (fType == CInterface::eUIWidgetEditBox) {
			static_cast<CEditBox *>(this)->fExcludedCharacterMask |= EDITBOXEXCLUDEFLAGS_LETTERS;
			return;
		}
		break;
	case eUICommandNoNumbers:
		if (fType == CInterface::eUIWidgetEditBox) {
			static_cast<CEditBox *>(this)->fExcludedCharacterMask |= EDITBOXEXCLUDEFLAGS_DIGITS;
			return;
		}
		break;
	case eUICommandNoOtherChars:
		if (fType == CInterface::eUIWidgetEditBox) {
			static_cast<CEditBox *>(this)->fExcludedCharacterMask |= EDITBOXEXCLUDEFLAGS_PUNCTUATION;
			return;
		}
		break;
	case eUICommandMaxCharacters:
		if (fType == CInterface::eUIWidgetEditBox) {
			static_cast<CEditBox *>(this)->SetfMaxCharacters(atoi(arg1));
			return;
		}
		break;
	case eUICommandNoHighlight:
		if (fType == CInterface::eUIWidgetListBox) {
			static_cast<CListBox *>(this)->SetfNoHighlight(true);
			return;
		}
		break;
	case eUICommandEnterActions:
		if (fType == CInterface::eUIWidgetButton) {
			static_cast<CButton *>(this)->SetfEnterActions(true);
			return;
		}
		break;
	case eUICommandGetGameSaves:
		if (fType == CInterface::eUIWidgetListBox) {
			gUIMgr->GetGameSaves(static_cast<CListBox *>(this));
			return;
		}
		break;
	case eUICommandGetCDTracks:
		if (fType == CInterface::eUIWidgetListBox) {
			gUIMgr->GetCDTracks(static_cast<CListBox *>(this));
			return;
		}
		break;
	case eUICommandGetToggleStatus:
		if (fType == CInterface::eUIWidgetToggleButton) {
			gUIMgr->GetToggleStatus(arg1, arg2, static_cast<CToggleButton *>(this));
			return;
		}
		break;
	case eUICommandEnterLobby:
		gUIMgr->EnterLobby();
		break;
	}
}

// 0x00484CC0
void CUIObject::RefreshValues(void)
{
	for (u2 i = 0; i < fCommandCount; i++) {
		switch (fCommands[i].id) {
		case eUICommandRefreshLobbyList: gUIMgr->RefreshLobbyList(this, fCommands[i].arg1); break;
		case eUICommandRefreshINetUserList: if (fType == CInterface::eUIWidgetListBox) RefreshINetUserList(fUniqueName); break;
		case eUICommandRefreshINetChannelList: RefreshINetChannelList(0, 1); break;
		case eUICommandRefreshChatList: gUIMgr->RefreshChatList(this); break;
		case eUICommandRefreshValueS1: gUIMgr->RefreshValueS1(this, fCommands[i].arg1); break;
		case eUICommandRefreshValueS2: gUIMgr->RefreshValueS2(this, fCommands[i].arg1); break;
		case eUICommandRefreshValueS4: gUIMgr->RefreshValueS4(this, fCommands[i].arg1); break;
		case eUICommandRefreshValueU1: gUIMgr->RefreshValueU1(this, fCommands[i].arg1); break;
		case eUICommandRefreshValueU2: gUIMgr->RefreshValueU2(this, fCommands[i].arg1); break;
		case eUICommandRefreshValueU4: gUIMgr->RefreshValueU4(this, fCommands[i].arg1); break;
		case eUICommandRefreshValueBF: gUIMgr->RefreshValueBF(this, fCommands[i].arg1); break;
		}
	}
}

// 0x00484E50
void CUIObject::ExecuteDoubleClickCommands(void)
{
	for (u2 i = 0; i < fCommandCount; i++) {
		switch (fCommands[i].id) {
		case eUICommandJoinSessionDbl:
			gUIMgr->JoinSessionDbl(NULL, "ClientWantsToJoin", "gameList");
			break;
		case eUICommandJumpToChannelScreen:
			if (fType == CInterface::eUIWidgetListBox) {
				JumpToChannelScreen(fUniqueName);
			}
			break;
		}
	}
}

// 0x00484EC0
void CUIObject::UpdateListboxes(void)
{
	for (u2 i = 0; i < fCommandCount; i++) {
		if (fCommands[i].id == eUICommandAlterHandicap && fType == CInterface::eUIWidgetListBox) {
			AlterHandicap(static_cast<CListBox *>(this));
		}
	}
}

// 0x00484F10
s4 CUIObject::IsMouseOverObject(POINT pt)
{
	RECT bounds;
	bounds.left = fXPos;
	bounds.right = fWidth + bounds.left;
	bounds.top = fYPos;
	bounds.bottom = fHeight + bounds.top;
	u1 over = PtInRect(&bounds, pt);
	if (!over) return 0;
	TImage *image;
	switch (fType) {
	case CInterface::eUIWidgetButton:
		image = static_cast<CButton *>(this)->GetfUpImage();
		if (image && gBitsPerPixel == eImageBitDepthIndexed8 && !image->buffer[(pt.y - fYPos) * image->width + pt.x - fXPos]) return 0;
		break;
	case CInterface::eUIWidgetToggleButton:
		image = static_cast<CToggleButton *>(this)->GetfUpImage();
		if (image && gBitsPerPixel == eImageBitDepthIndexed8 && !image->buffer[(pt.y - fYPos) * image->width + pt.x - fXPos]) return 0;
		break;
	case CInterface::eUIWidgetCheckBox:
		image = static_cast<CCheckBox *>(this)->GetfCheckedImage();
		if (image && gBitsPerPixel == eImageBitDepthIndexed8 && !image->buffer[(pt.y - fYPos) * image->width + pt.x - fXPos]) return 0;
		break;
	case CInterface::eUIWidgetValueBar:
		image = static_cast<CValueBar *>(this)->GetfRegionImage();
		if (image && gBitsPerPixel == eImageBitDepthIndexed8 && !image->buffer[(pt.y - fYPos) * image->width + pt.x - fXPos]) return 0;
		break;
	}
	return over;
}

// 0x00485000
CButton::CButton(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 text, s4 highlightColour, s4 shadowColour,
		s4 upColour, s4 downColour, s4 fontUpColour, s4 fontDownColour, const ch *upImage, const ch *downImage, s4 font)
	: CUIObject(CInterface::eUIWidgetButton, id, x, y, width, height, font)
{
	ch filename[200];
	fTextID = text;
	fHighlightColour = highlightColour;
	fShadowColour = shadowColour;
	fUpColour = upColour;
	fDownColour = downColour;
	fFontUpColour = fontUpColour;
	fFontDownColour = fontDownColour;
	fPressed = 0;
	fHovered = 0;
	fEnterActions = false;
	fUpImageName = (ch *)MemoryAlloc(strlen(upImage) + 1, "CButton() fUpImageName");
	strcpy(fUpImageName, upImage);
	if (strcmpi(fUpImageName, "NONE")) {
		sprintf(filename, "UI_gfx\\%s", fUpImageName);
		fUpImage = CreateImageFromFile(filename, 0);
		fWidth = fUpImage->width;
		fHeight = fUpImage->height;
	} else {
		fUpImage = NULL;
	}
	fDownImageName = (ch *)MemoryAlloc(strlen(downImage) + 1, "CButton() fDownImageName");
	strcpy(fDownImageName, downImage);
	if (strcmpi(fDownImageName, "NONE")) {
		sprintf(filename, "UI_gfx\\%s", fDownImageName);
		fDownImage = CreateImageFromFile(filename, 0);
		fWidth = fDownImage->width;
		fHeight = fDownImage->height;
	} else {
		fDownImage = NULL;
	}
	fForcedDown = false;
	fForcedDownTick = 0;
	fForcedDownDuration = 0;
}

// 0x00485240
CButton::~CButton(void)
{
	MemoryFree(fUpImageName);
	MemoryFree(fDownImageName);
	if (fUpImage) {
		FreeTImage(fUpImage);
		fUpImage = NULL;
	}
	if (fDownImage) {
		FreeTImage(fDownImage);
		fDownImage = NULL;
	}
}

// 0x004852E0
void CButton::ForceDown(void)
{
	fForcedDown = true;
	fForcedDownDuration = 500;
	fForcedDownTick = GetTickCount();
	SetfRedrawPending(1);
}

// 0x00485310
void CButton::ChangefUpImage(const ch *name)
{
	ch filename[200];
	/// #BUG Passing the current up image name frees it before strlen reads it.
	MemoryFree(fUpImageName);
	fUpImageName = NULL;
	if (fUpImage) {
		FreeTImage(fUpImage);
		fUpImage = NULL;
	}
	fUpImageName = (ch *)MemoryAlloc(strlen(name) + 1, "CButton::ChangefUpImage() fUpImageName");
	strcpy(fUpImageName, name);
	if (strcmpi(fUpImageName, "NONE")) {
		sprintf(filename, "UI_gfx\\%s", fUpImageName);
		fUpImage = CreateImageFromFile(filename, 0);
		fWidth = fUpImage->width;
		fHeight = fUpImage->height;
	} else {
		fUpImage = NULL;
	}
	SetfRedrawPending(1);
}

// 0x00485420
void CButton::ChangefDownImage(const ch *name)
{
	ch filename[200];
	/// #BUG Passing the current down image name frees it before strlen reads it.
	MemoryFree(fDownImageName);
	fDownImageName = NULL;
	if (fDownImage) {
		FreeTImage(fDownImage);
		fDownImage = NULL;
	}
	fDownImageName = (ch *)MemoryAlloc(strlen(name) + 1, "CButton::ChangefDownImage() fDownImageName");
	strcpy(fDownImageName, name);
	if (strcmpi(fDownImageName, "NONE")) {
		sprintf(filename, "UI_gfx\\%s", fDownImageName);
		fDownImage = CreateImageFromFile(filename, 0);
		fWidth = fDownImage->width;
		fHeight = fDownImage->height;
	} else {
		fDownImage = NULL;
	}
	SetfRedrawPending(1);
}

// 0x00485530
void CButton::SetFontColours(s4 upColour, s4 downColour)
{
	fFontUpColour = upColour;
	fFontDownColour = downColour;
#if DUNE_PATCH > 102
	SetfRedrawPending(1);
#endif
}

// 0x00485550
void CButton::OnMouseLeftUp(s4 hovered)
{
	SetfPressed(0);
	SetfHovered(hovered);
}

// 0x00485590
void CButton::OnMouseMove(POINT pt)
{
	RECT rect;
	rect.left = GetfXPos();
	rect.right = GetfWidth() + rect.left;
	rect.top = GetfYPos();
	rect.bottom = GetfHeight() + rect.top;
	if (PtInRect(&rect, pt)) {
		SetfHovered(1);
	} else {
		SetfHovered(0);
	}
	SetfRedrawPending(1);
}

// 0x00485610
void CButton::Draw(TImage *image, RECT *rect)
{
	RECT bounds;
	bounds.left = GetfXPos();
	bounds.right = GetfWidth() + bounds.left;
	bounds.top = GetfYPos();
	bounds.bottom = GetfHeight() + bounds.top;
	if (abs(GetTickCount() - fForcedDownTick) > fForcedDownDuration) {
		fForcedDownTick = 0;
		fForcedDownDuration = 0;
		fForcedDown = false;
	}
	if (!fHovered && !fForcedDown) {
		if (fUpImage) {
			BlitClipTImage(image, rect, bounds.left, bounds.top, fUpImage, true, true);
			s4 width = bounds.right - bounds.left - GL_GetStringWidth(GetTextString(fTextID, true), fFont);
			GL_DrawString(image, GetTextString(fTextID, true), width / 2 + bounds.left,
				(bounds.bottom - gFont[fFont].glyphs[0]->height - bounds.top) / 2 + bounds.top, fFont, gColourTable[fFontUpColour]->colour, kFontNativeColorFromRGB);
		} else {
			GL_DrawButtonWithText(image, &bounds, gColourTable[fUpColour]->colour, gColourTable[fHighlightColour]->colour,
				gColourTable[fShadowColour]->colour, GetTextString(fTextID, true), gColourTable[fFontUpColour]->colour, fFont);
		}
	} else if (fDownImage) {
		u1 shift = 1;
		if (!fCommandCount || !strcmpi(fUpImageName, fDownImageName)) shift = 0;
		BlitClipTImage(image, rect, bounds.left, bounds.top, fDownImage, true, true);
		s4 width = bounds.right - bounds.left - GL_GetStringWidth(GetTextString(fTextID, true), fFont);
		GL_DrawString(image, GetTextString(fTextID, true), width / 2 + bounds.left,
			(bounds.bottom - gFont[fFont].glyphs[0]->height - bounds.top) / 2 + bounds.top + shift, fFont, gColourTable[fFontDownColour]->colour, kFontNativeColorFromRGB);
	} else {
		GL_DrawButtonWithText(image, &bounds, gColourTable[fDownColour]->colour, gColourTable[fShadowColour]->colour,
			gColourTable[fHighlightColour]->colour, GetTextString(fTextID, true), gColourTable[fFontDownColour]->colour, fFont);
	}
	if (!fForcedDown) fRedrawPending = NeedsRedrawEachTime();
}

// 0x00485940
CToggleButton::CToggleButton(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 upText, s4 downText,
		s4 highlightColour, s4 shadowColour, s4 upColour, s4 downColour, s4 fontUpColour, s4 fontDownColour,
		const ch *upImage, const ch *downImage, s4 font)
	: CUIObject(CInterface::eUIWidgetToggleButton, id, x, y, width, height, font)
{
	ch filename[200];
	fUpTextID = upText;
	fDownTextID = downText;
	fHighlightColour = highlightColour;
	fShadowColour = shadowColour;
	fUpColour = upColour;
	fCurrentState = 0;
	fDownColour = downColour;
	fFontUpColour = fontUpColour;
	fFontDownColour = fontDownColour;
	fPressed = 0;
	fHovered = 0;
	fUpImageName = (ch *)MemoryAlloc(strlen(upImage) + 1, "CButton() fUpImageName");
	strcpy(fUpImageName, upImage);
	if (strcmpi(fUpImageName, "NONE")) {
		sprintf(filename, "UI_gfx\\%s", fUpImageName);
		fUpImage = CreateImageFromFile(filename, 0);
		fWidth = fUpImage->width;
		fHeight = fUpImage->height;
	} else {
		fUpImage = NULL;
	}
	fDownImageName = (ch *)MemoryAlloc(strlen(downImage) + 1, "CButton() fDownImageName");
	strcpy(fDownImageName, downImage);
	if (strcmpi(fDownImageName, "NONE")) {
		sprintf(filename, "UI_gfx\\%s", fDownImageName);
		fDownImage = CreateImageFromFile(filename, 0);
		fWidth = fDownImage->width;
		fHeight = fDownImage->height;
	} else {
		fDownImage = NULL;
	}
}

// 0x00485B80
CToggleButton::~CToggleButton(void)
{
	MemoryFree(fUpImageName);
	MemoryFree(fDownImageName);
	if (fUpImage) {
		FreeTImage(fUpImage);
		fUpImage = NULL;
	}
	if (fDownImage) {
		FreeTImage(fDownImage);
		fDownImage = NULL;
	}
}

// 0x00485C20
void CToggleButton::OnMouseLeftUp(s4 hovered)
{
	SetfPressed(0);
	SetfHovered(hovered);
}

// 0x00485C60
void CToggleButton::OnMouseMove(POINT pt)
{
	RECT bounds;
	bounds.left = GetfXPos();
	bounds.right = GetfWidth() + bounds.left;
	bounds.top = GetfYPos();
	bounds.bottom = GetfHeight() + bounds.top;
	if (PtInRect(&bounds, pt)) {
		SetfHovered(1);
	} else SetfHovered(0);
	SetfRedrawPending(1);
}

// 0x00485CE0
void CToggleButton::Draw(TImage *image, RECT *rect)
{
	RECT bounds;
	bounds.left = GetfXPos();
	bounds.right = GetfWidth() + bounds.left;
	bounds.top = GetfYPos();
	bounds.bottom = GetfHeight() + bounds.top;
	if (fHovered) {
		if (fDownImage) {
			BlitClipTImage(image, rect, bounds.left, bounds.top, fDownImage, true, true);
			s4 offsetY = bounds.bottom - gFont[fFont].glyphs[0]->height - bounds.top;
			if (fCurrentState) {
				u1 shift = 1;
				if (!fCommandCount || !strcmpi(fUpImageName, fDownImageName)) shift = 0;
				s4 offsetX = bounds.right - bounds.left - GL_GetStringWidth(GetTextString(fDownTextID, true), fFont);
				GL_DrawString(image, GetTextString(fDownTextID, true), offsetX / 2 + bounds.left, shift + offsetY / 2 + bounds.top,
					fFont, gColourTable[fFontDownColour]->colour, kFontNativeColorFromRGB);
			} else {
				s4 offsetX = bounds.right - bounds.left - GL_GetStringWidth(GetTextString(fUpTextID, true), fFont);
				GL_DrawString(image, GetTextString(fUpTextID, true), offsetX / 2 + bounds.left, offsetY / 2 + bounds.top,
					fFont, gColourTable[fFontDownColour]->colour, kFontNativeColorFromRGB);
			}
		} else if (fCurrentState) {
			GL_DrawButtonWithText(image, &bounds, gColourTable[fDownColour]->colour, gColourTable[fShadowColour]->colour,
				gColourTable[fHighlightColour]->colour, GetTextString(fDownTextID, true), gColourTable[fFontDownColour]->colour, fFont);
		} else {
			GL_DrawButtonWithText(image, &bounds, gColourTable[fDownColour]->colour, gColourTable[fShadowColour]->colour,
				gColourTable[fHighlightColour]->colour, GetTextString(fUpTextID, true), gColourTable[fFontDownColour]->colour, fFont);
		}
	} else if (fUpImage) {
		BlitClipTImage(image, rect, bounds.left, bounds.top, fUpImage, true, true);
		s4 offsetY = bounds.bottom - gFont[fFont].glyphs[0]->height - bounds.top;
		if (fCurrentState) {
			s4 offsetX = bounds.right - bounds.left - GL_GetStringWidth(GetTextString(fDownTextID, true), fFont);
			GL_DrawString(image, GetTextString(fDownTextID, true), offsetX / 2 + bounds.left, offsetY / 2 + bounds.top,
				fFont, gColourTable[fFontUpColour]->colour, kFontNativeColorFromRGB);
		} else {
			s4 offsetX = bounds.right - bounds.left - GL_GetStringWidth(GetTextString(fUpTextID, true), fFont);
			GL_DrawString(image, GetTextString(fUpTextID, true), offsetX / 2 + bounds.left, offsetY / 2 + bounds.top,
				fFont, gColourTable[fFontUpColour]->colour, kFontNativeColorFromRGB);
		}
	} else if (fCurrentState) {
		GL_DrawButtonWithText(image, &bounds, gColourTable[fUpColour]->colour, gColourTable[fHighlightColour]->colour,
			gColourTable[fShadowColour]->colour, GetTextString(fDownTextID, true), gColourTable[fFontUpColour]->colour, fFont);
	} else {
		GL_DrawButtonWithText(image, &bounds, gColourTable[fUpColour]->colour, gColourTable[fHighlightColour]->colour,
			gColourTable[fShadowColour]->colour, GetTextString(fUpTextID, true), gColourTable[fFontUpColour]->colour, fFont);
	}
	fRedrawPending = NeedsRedrawEachTime();
}

// 0x004860E0
CGroupBox::CGroupBox(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 backgroundColour, s4 borderColour, const ch *backImage)
	: CUIObject(CInterface::eUIWidgetGroupBox, id, x, y, width, height, 0)
{
	ch filename[200];
	fBackgroundColour = backgroundColour;
	fBorderColour = borderColour;
	fBackImageName = (ch *)MemoryAlloc(strlen(backImage) + 1, "CGroupBox() fBackImageName");
	strcpy(fBackImageName, backImage);
	if (strcmpi(fBackImageName, "NONE")) {
		sprintf(filename, "UI_gfx\\%s", fBackImageName);
		fBackImage = CreateImageFromFile(filename, 0);
		/// #BUG A null image crashes the size lookup here and in SetfBackImageName.
		fWidth = GetfBackImage()->width;
		fHeight = GetfBackImage()->height;
	} else {
		fBackImage = NULL;
	}
}

// 0x00486220
CGroupBox::~CGroupBox(void)
{
	MemoryFree(fBackImageName);
	if (GetfBackImage()) {
		FreeTImage(GetfBackImage());
		SetfBackImage(NULL);
	}
}

// 0x00486290
void CGroupBox::SetfBackImageName(const ch *name)
{
	ch filename[200];
	/// #BUG Passing the current background name frees it before strlen reads it.
	if (fBackImageName) {
		MemoryFree(fBackImageName);
	}
	if (GetfBackImage()) {
		FreeTImage(GetfBackImage());
		SetfBackImage(NULL);
	}
	fBackImageName = (ch *)MemoryAlloc(strlen(name) + 1, "SetfBackImageName() fBackImageName");
	strcpy(fBackImageName, name);
	if (strcmpi(fBackImageName, "NONE")) {
		sprintf(filename, "UI_gfx\\%s", fBackImageName);
		SetfBackImage(CreateImageFromFile(filename, 0));
		fWidth = GetfBackImage()->width;
		fHeight = GetfBackImage()->height;
	} else {
		SetfBackImage(NULL);
	}
	SetfRedrawPending(1);
}

// 0x004863A0
void CGroupBox::Draw(TImage *image, RECT *rect)
{
	RECT bounds;
	bounds.left = GetfXPos();
	bounds.right = GetfWidth() + bounds.left;
	bounds.top = GetfYPos();
	bounds.bottom = GetfHeight() + bounds.top;
	if (GetfBackImage()) {
		BlitClipTImage(image, rect, bounds.left, bounds.top, GetfBackImage(), 1, 1);
	} else {
		GL_DrawButton(image, &bounds, gColourTable[fBackgroundColour]->colour, gColourTable[fBorderColour]->colour, gColourTable[fBorderColour]->colour);
	}
	fRedrawPending = NeedsRedrawEachTime();
}

// 0x00486440
CListBox::CListBox(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 backgroundColour, s4 fontColour,
		s4 frameColour, s4 highlightColour, s4 highlight, s4 shadow, s4 buttonUpColour, s4 buttonDownColour,
		s4 emptySlot, s4 multi, s4 crop, const ch *backImage, const ch *scrollBarImage,
		const ch *topUpImage, const ch *topDownImage, const ch *bottomUpImage, const ch *bottomDownImage, s4 font)
	: CUIObject(CInterface::eUIWidgetListBox, id, x, y, width, height, font)
{
	ch filename[200];
	fBackgroundColour = backgroundColour;
	fColour = fontColour;
	fHighlightColour = highlightColour;
	fBackImage = NULL;
	fEntries = NULL;
	fEntryData = NULL;
	fEntryColour = NULL;
	fVisibleEntries = GetfHeight() / fFontChar0Height;
	fEmptySlot = emptySlot;
	fMultiSelect = multi;
	fEntrySelected = NULL;
	fCrop = crop;
	fNoHighlight = false;
	fEntryArraySize = 0;
	if (fEmptySlot) {
		fEntryCount = 1;
		SetfEntryArraySize(1);
	} else {
		fEntryCount = 0;
	}
	s4 right = GetfWidth() + GetfXPos();
	s4 top = GetfYPos();
	s4 bottom = top + GetfHeight();
	fFirstVisible = 0;
	fScrollBarOn = 0;
	fDragging = 0;
	fSelectedEntry = 0;
	fTopButtonLeft = right - 16;
	fTopButtonTop = top;
	fTopButtonRight = right;
	fScrollTop = top + 16;
	fBottomButtonLeft = right - 16;
	fScrollBottom = bottom - 16;
	fBottomButtonRight = right;
	fBottomButtonBottom = bottom;
	fScrollRect.left = right - 16;
	fScrollRect.top = top + 16;
	fScrollRect.right = right;
	fScrollRect.bottom = bottom - 16;
	fThumbRect.left = right - 16;
	fThumbRect.top = top + 16;
	fThumbRect.right = right;
	fThumbRect.bottom = bottom - 16;

	fFrameColour = frameColour;
	fBackImageName = (ch *)MemoryAlloc(strlen(backImage) + 1, "CListBox() fBackImageName");
	strcpy(fBackImageName, backImage);
	if (strcmpi(fBackImageName, "NONE")) {
		sprintf(filename, "UI_gfx\\%s", fBackImageName);
		fBackImage = CreateImageFromFile(filename, 0);
	} else {
		fBackImage = NULL;
	}
	fScrollBarImageName = (ch *)MemoryAlloc(strlen(scrollBarImage) + 1, "CButton() fScrollBarImageName");
	strcpy(fScrollBarImageName, scrollBarImage);
	if (strcmpi(fScrollBarImageName, "NONE")) {
		sprintf(filename, "UI_gfx\\%s", fScrollBarImageName);
		fScrollBarImage = CreateImageFromFile(filename, 0);
		fThumbRect.left = right - 16;
		fThumbRect.right = right;
		fThumbRect.top = top + 16;
		fThumbRect.bottom = bottom - 16;
	} else {
		fScrollBarImage = NULL;
	}
	s4 buttonX = fTopButtonLeft;
	s4 buttonY = fTopButtonTop;
	s4 buttonWidth = fTopButtonRight - fTopButtonLeft;
	s4 buttonHeight = fScrollTop - fTopButtonTop;
	fTopButton = new CButton("", buttonX, buttonY, buttonWidth, buttonHeight, 0, highlight, shadow,
		buttonUpColour, buttonDownColour, fontColour, fontColour, topUpImage, topDownImage, font);
	buttonX = fBottomButtonLeft;
	buttonY = fScrollBottom;
	buttonWidth = fBottomButtonRight - fBottomButtonLeft;
	buttonHeight = fBottomButtonBottom - fScrollBottom;
	fBottomButton = new CButton("", buttonX, buttonY, buttonWidth, buttonHeight, 0, highlight, shadow,
		buttonUpColour, buttonDownColour, fontColour, fontColour, bottomUpImage, bottomDownImage, font);
}

// 0x004868D0
CListBox::~CListBox(void)
{
	MemoryFree(fBackImageName);
	MemoryFree(fScrollBarImageName);
	if (fBackImage) {
		FreeTImage(fBackImage);
		fBackImage = NULL;
	}
	if (fScrollBarImage) {
		FreeTImage(fScrollBarImage);
		fScrollBarImage = NULL;
	}
	for (u2 i = 0; i < fEntryArraySize; i++) {
		if (fEntries[i]) {
			MemoryFree(fEntries[i]);
		}
	}
	if (fEntries) MemoryFree(fEntries);
	if (fEntryData) MemoryFree(fEntryData);
	if (fEntryColour) MemoryFree(fEntryColour);
	if (fEntrySelected) MemoryFree(fEntrySelected);
	delete fTopButton;
	delete fBottomButton;
	if (fBackImage) {
		FreeTImage(fBackImage);
		fBackImage = NULL;
	}
}

// 0x00486A40
void CListBox::SetfEntryArraySize(u2 size)
{
	if (fEntryArraySize == size) {
		return;
	}
	u4 retained = fEntryArraySize < size ? fEntryArraySize : size;
	ch **oldEntries = fEntries;
	fEntries = (ch **)MemoryAlloc(size * sizeof(ch *), "SetfEntryArraySize() fEntries");
	if (oldEntries) {
		memmove(fEntries, oldEntries, retained * sizeof(ch *));
		MemoryFree(oldEntries);
	}
	for (u4 i = retained; i < size; i++) {
		fEntries[i] = NULL;
	}
	s4 *oldData = fEntryData;
	fEntryData = (s4 *)MemoryAlloc(size * sizeof(s4), "SetfEntryArraySize() fEntryData");
	if (oldData) {
		memmove(fEntryData, oldData, retained * sizeof(s4));
		MemoryFree(oldData);
	}
	s4 *oldColour = fEntryColour;
	fEntryColour = (s4 *)MemoryAlloc(size * sizeof(s4), "SetfEntryArraySize() fEntryColour");
	if (oldColour) {
		memmove(fEntryColour, oldColour, retained * sizeof(s4));
		MemoryFree(oldColour);
	}
	bf *oldSelected = fEntrySelected;
	fEntrySelected = (bf *)MemoryAlloc(size, "SetfEntryArraySize() fEntrySelected");
	if (oldSelected) {
		memmove(fEntrySelected, oldSelected, retained);
		MemoryFree(oldSelected);
	}
	for (i = retained; i < size; i++) {
		fEntrySelected[i] = false;
	}
	/// #BUG A shrink drops pointers without freeing their strings and keeps the entry count; new slots are uninitialized.
	fEntryArraySize = size;
}

// 0x00486BB0
void CListBox::ModifyEntryString(u2 index, const ch *string)
{
	if (index >= fEntryCount) {
		DebugFatal("ModifyEntryString()", "Entry %d does not exist", index);
	}
	if (fEntries[index]) {
		MemoryFree(fEntries[index]);
	}
	fEntries[index] = (ch *)MemoryAlloc(strlen(string) + 1, "ModifyEntryString");
	strcpy(fEntries[index], string);
	SetfRedrawPending(1);
}

// 0x00486C60
void CListBox::ModifyEntryColour(u2 index, s4 colour)
{
	if (index >= fEntryCount) {
		DebugFatal("ModifyEntryColour()", "Entry %d does not exist", index);
	}
	if (colour) {
		fEntryColour[index] = colour;
	} else {
		fEntryColour[index] = fColour;
	}
	SetfRedrawPending(1);
}

// 0x00486CD0
void CListBox::ModifyEntryData(u2 index, s4 entryData)
{
	if (index >= fEntryCount) {
		DebugFatal("ModifyEntryData()", "Entry %d does not exist", index);
	}
	fEntryData[index] = entryData;
	SetfRedrawPending(1);
}

// 0x00486D20
void CListBox::AddEntry(const ch *string, s4 colour, s4 entryData)
{
	if (fCrop) {
		CropEntries();
	}
	if (fEntryArraySize <= fEntryCount) {
		SetfEntryArraySize(fEntryCount + 1);
	}
	if (fEntries[fEntryCount]) {
		MemoryFree(fEntries[fEntryCount]);
	}
	fEntries[fEntryCount] = (ch *)MemoryAlloc(strlen(string) + 1, "AddEntry");
	strcpy(fEntries[fEntryCount], string);
	if (colour) {
		fEntryColour[fEntryCount] = colour;
	} else {
		fEntryColour[fEntryCount] = fColour;
	}
	fEntryData[fEntryCount] = entryData;
	fEntrySelected[fEntryCount++] = false;
	if (fEntryCount > fVisibleEntries) {
		fScrollBarOn = 1;
		fLastVisible = fFirstVisible + fVisibleEntries - 1;
	} else {
		fScrollBarOn = 0;
		fLastVisible = fEntryCount - 1;
	}
	UpdateScrollThumb();
	SetfRedrawPending(1);
}

// 0x00486F10
void CListBox::SetEntry(const ch *string, s4 colour, s4 entryData)
{
	ch word[200];
	ch line[5000];
	if (fCrop) {
		CropEntries();
	}
	u4 width = GetfWidth() - 20;
	if (GL_GetStringWidth(string, fFont) >= width) {
		const ch *cursor = string;
		u4 accepted = 0;
		u4 scan = 0;
		bf done = false;
		while (!done) {
			cursor += accepted;
			bf emit = false;
			if (!strchr(cursor, ' ') && GL_GetStringWidth(cursor, fFont) >= width) {
				u4 length = strlen(cursor);
				emit = false;
				/// #BUG A string of 200 bytes or more without spaces overflows word before wrapping starts.
				strcpy(word, cursor);
				while (!emit) {
					if (GL_GetStringWidth(word, fFont) < width) {
						strcpy(word, cursor);
						word[length] = 0;
						AddEntry(word, colour, entryData);
						emit = true;
						cursor += length;
						scan = 0;
						accepted = 0;
					}
					/// #BUG If no character fits, length can wrap and the cursor stays on the same character.
					word[--length] = 0;
				}
			} else {
				while (!emit) {
					while (cursor[scan] != kUITextLineBreak && cursor[scan] != ' ' && cursor[scan]) {
						scan++;
					}
					if (cursor[scan] == ' ') {
						scan++;
						if (!accepted) {
							strcpy(line, "");
							u4 i;
							for (i = 0; i < scan; i++) line[i] = cursor[i];
							line[i] = 0;
							while (GL_GetStringWidth(line, fFont) > width) {
								line[strlen(line) - 1] = 0;
								scan--;
							}
							strcpy(line, "");
							for (i = 0; i < scan; i++) line[i] = cursor[i];
							line[i] = 0;
						}
					} else if (cursor[scan] == kUITextLineBreak) {
						scan++;
						emit = true;
						strcpy(line, "");
						u4 i;
						for (i = 0; i < scan; i++) line[i] = cursor[i];
						line[i] = 0;
						if (GL_GetStringWidth(line, fFont) < width) {
							accepted = scan;
						} else {
							scan = accepted;
						}
					}
					strcpy(line, "");
					u4 i;
					for (i = 0; i < scan; i++) line[i] = cursor[i];
					line[i] = 0;
					if (!emit && GL_GetStringWidth(line, fFont) < width && accepted != scan) {
						accepted = scan;
					} else {
						if (accepted == scan && !emit) done = true;
						emit = true;
						strcpy(line, "");
						for (i = 0; i < accepted; i++) line[i] = cursor[i];
						line[i] = 0;
						cursor += accepted;
						ch *text = line;
						while (*text == ' ' || *text == kUITextLineBreak) text++;
						/// #BUG An empty fragment can make the trim loop read before the start of line.
						while (text[strlen(text) - 1] == ' ' || text[strlen(text) - 1] == kUITextLineBreak) {
							text[strlen(text) - 1] = 0;
						}
						scan = 0;
						accepted = 0;
						AddEntry(text, colour, entryData);
					}
				}
			}
		}
		return;
	}
	AddEntry(string, colour, entryData);
}

// 0x00487420
void CListBox::DelEntry(void)
{
	if (fSelectedEntry) {
		if (fEntries[fSelectedEntry - 1]) {
			MemoryFree(fEntries[fSelectedEntry - 1]);
			fEntries[fSelectedEntry - 1] = NULL;
		}
		/// #BUG The last copy reads slot fEntryCount, outside the array when the list is full.
		for (u2 i = fSelectedEntry - 1; i < fEntryCount; i++) {
			fEntries[i] = fEntries[i + 1];
			fEntryColour[i] = fEntryColour[i + 1];
			fEntryData[i] = fEntryData[i + 1];
			fEntrySelected[i] = fEntrySelected[i + 1];
		}
		fEntryCount--;
		if (fEntryArraySize > 0) {
			SetfEntryArraySize(fEntryArraySize - 1);
		} else {
			DebugFatal("DelEntry()", "Cannot delete from an empty list box.");
		}
		if (fVisibleEntries + fFirstVisible > fEntryCount) SetFirstVisible(fEntryCount - fVisibleEntries);
		if (fEntryCount > fVisibleEntries) {
			fScrollBarOn = 1;
			fLastVisible = fFirstVisible + fVisibleEntries - 1;
		} else {
			fScrollBarOn = 0;
			fLastVisible = fEntryCount - 1;
		}
		if (fSelectedEntry > fEntryCount) HandleEntrySelection(fEntryCount, false);
		UpdateScrollThumb();
		SetfRedrawPending(1);
	}
}

// 0x004876F0
void CListBox::CropEntries(void)
{
	if (fVisibleEntries > fEntryCount) {
		return;
	}
	do {
		if (fEntries[0]) MemoryFree(fEntries[0]);
		for (u2 i = 1; i < fEntryCount; i++) {
			fEntries[i - 1] = fEntries[i];
			fEntryColour[i - 1] = fEntryColour[i];
			fEntryData[i - 1] = fEntryData[i];
			fEntrySelected[i - 1] = fEntrySelected[i];
		}
		/// #BUG Clears entry visible-1 instead of count-1; with zero visible rows the access is invalid.
		fEntries[fVisibleEntries - 1] = NULL;
		fEntryCount--;
		if (fVisibleEntries + fFirstVisible > fEntryCount) SetFirstVisible(fEntryCount - fVisibleEntries);
		if (fEntryCount > fVisibleEntries) {
			fScrollBarOn = 1;
			fLastVisible = fFirstVisible + fVisibleEntries - 1;
		} else {
			fScrollBarOn = 0;
			fLastVisible = fEntryCount - 1;
		}
	} while (fVisibleEntries <= fEntryCount);
	HandleEntrySelection(0, false);
	UpdateScrollThumb();
	SetfRedrawPending(1);
}

// 0x00487990
void CListBox::Clear(void)
{
	for (u2 i = 0; i < fEntryArraySize; i++) {
		if (fEntries[i]) {
			MemoryFree(fEntries[i]);
			fEntries[i] = NULL;
		}
	}
	fEntryCount = 0;
	fFirstVisible = 0;
	fLastVisible = 0xFFFF;
	SetfRedrawPending(1);
}

// 0x00487A00
void CListBox::HandleEntrySelection(u2 entry, bf activate)
{
	fMouseEntry = entry;
	gUIMgr->UpdateListboxes(this);
	if (activate) {
		fSelectedEntry = entry;
		gUIMgr->OnMouseUp();
		SetfRedrawPending(1);
	} else if (fMultiSelect) {
		if (entry > 0) {
			fEntrySelected[entry - 1] = !fEntrySelected[entry - 1];
		} else {
			for (u2 i = 0; i < fEntryCount; i++) {
				fEntrySelected[i] = false;
			}
		}
		SetfRedrawPending(1);
	} else if (fSelectedEntry != entry) {
		fSelectedEntry = entry;
		ApplyValue();
		gUIMgr->RefreshObjects(0);
		if (!gCurrentCDTrack) {
			gCurrentCDTrack = 1;
		}
		SetfRedrawPending(1);
	}
}

// 0x00487AF0
void CListBox::HandleMouseClick(POINT pt, bf activate)
{
	if (fCrop) return;
	if (fScrollBarOn) {
		if (fTopButton && fTopButton->IsMouseOverObject(pt)) {
			SetfRedrawPending(1);
			fTopButton->SetfPressed(1);
		}
		if (fBottomButton && fBottomButton->IsMouseOverObject(pt)) {
			SetfRedrawPending(1);
			fBottomButton->SetfPressed(1);
		}
		if (PtInRect(&fScrollRect, pt)) {
			if (PtInRect(&fThumbRect, pt)) {
				fDragging = 1;
				fDragOffset = gMousePos.y - fThumbRect.top;
			} else if (pt.y < fThumbRect.top) {
				SetFirstVisible(GetfFirstVisible() - fVisibleEntries);
			} else if (pt.y > fThumbRect.bottom) {
				SetFirstVisible(GetfFirstVisible() + fVisibleEntries);
			}
		}
	}
	RECT bounds;
	bounds.left = GetfXPos();
	bounds.right = bounds.left - 16 + GetfWidth();
	bounds.top = GetfYPos();
	bounds.bottom = bounds.top + fFontChar0Height;
	s2 row = 0;
	u2 entry;
	if ((IsCurrentlyShown("HOSTINETGAME") || IsCurrentlyShown("HOSTHEADTOHEAD") || IsCurrentlyShown("HOST_MP2")) &&
		!strcmp("playerList", fUniqueName)) {
		if (GetfXPos() + 20 >= gMousePos.x) {
			u2 selected = 0;
			for (entry = fFirstVisible; entry < fEntryCount; entry++) {
				if (PtInRect(&bounds, pt)) {
					if (fEmptySlot && !row) selected = 0;
					else selected = entry + 1;
					break;
				}
				bounds.top += fFontChar0Height;
				bounds.bottom += fFontChar0Height;
				row++;
				if (row == (s2)fVisibleEntries) break;
			}
			fMouseEntry = selected;
			gUIMgr->UpdateListboxes(this);
			SetfRedrawPending(1);
			return;
		}
	} else if (IsCurrentlyShown("CLIENTINETGAME") || IsCurrentlyShown("CLIENTMULTIPLAYER") || IsCurrentlyShown("JOIN_MP2")) {
		if (!strcmp("playerList", fUniqueName) && GetfXPos() + 20 >= gMousePos.x) {
			row = 0;
			bf hit = false;
			for (entry = fFirstVisible; entry < fEntryCount; entry++) {
				if (PtInRect(&bounds, pt)) hit = true;
				bounds.top += fFontChar0Height;
				bounds.bottom += fFontChar0Height;
				row++;
				if (row == (s2)fVisibleEntries) break;
			}
			ch message[200];
			if (hit && IsCurrentlyShown("CLIENTINETGAME")) {
				sprintf(message, GetTextString(GetTextID("NoChangeOptions"), true));
				DisplayInternetMessage(message, false);
			} else if (hit) {
				sprintf(message, GetTextString(GetTextID("NoChangeOptions"), true));
				DisplayNetMessage(message);
			}
			return;
		}
	}
	bounds.left = GetfXPos();
	bounds.right = bounds.left - 16 + GetfWidth();
	bounds.top = GetfYPos();
	bounds.bottom = bounds.top + fFontChar0Height;
	row = 0;
	for (entry = fFirstVisible; entry < fEntryCount; entry++) {
		if (PtInRect(&bounds, pt)) {
			if (fEmptySlot && !row) {
				HandleEntrySelection(0, false);
				return;
			}
			HandleEntrySelection(entry + 1, activate);
			return;
		}
		bounds.top += fFontChar0Height;
		bounds.bottom += fFontChar0Height;
		row++;
		if (row == (s2)fVisibleEntries) return;
	}
}

// 0x004880F0
void CListBox::OnMouseMove(POINT pt)
{
	s4 top, thumbHeight, travel, scrollTop, scrollBottom;
	scrollTop = fScrollRect.top;
	travel = fScrollRect.bottom - scrollTop;
	scrollBottom = travel + scrollTop;
	thumbHeight = fThumbRect.bottom - fThumbRect.top;
	top = pt.y - fDragOffset;
	if (top <= scrollTop) {
		SetFirstVisible(0);
	} else if (top >= scrollBottom - thumbHeight) {
		SetFirstVisible(fEntryCount - fVisibleEntries);
	} else {
		fThumbRect.bottom = top + thumbHeight;
		fThumbRect.top = top;
		s4 first = (top - scrollTop) * (fEntryCount - fVisibleEntries) / (travel - thumbHeight);
		if (first < 0) {
			first = 0;
		}
		SetFirstVisible(first, false);
	}
}

// 0x00488360
void CListBox::UpdateMouseHighlight(POINT pt)
{
	/// #BUG Neither arrow pointer is checked for null.
	if (fTopButton->GetfPressed()) {
		SetfRedrawPending(1);
		fTopButton->OnMouseMove(pt);
	}
	if (fBottomButton->GetfPressed()) {
		SetfRedrawPending(1);
		fBottomButton->OnMouseMove(pt);
	}
}

// 0x004883B0
void CListBox::OnMouseLeftUp(POINT pt)
{
	if (fTopButton->GetfPressed()) {
		if (fTopButton->IsMouseOverObject(pt)) {
			fTopButton->ParseCommands(0);
			SetFirstVisible(GetfFirstVisible() - 1);
		}
		fTopButton->OnMouseLeftUp(0);
		SetfRedrawPending(1);
	}
	if (fBottomButton->GetfPressed()) {
		if (fBottomButton->IsMouseOverObject(pt)) {
			fBottomButton->ParseCommands(0);
			SetFirstVisible(GetfFirstVisible() + 1);
		}
		fBottomButton->OnMouseLeftUp(0);
		SetfRedrawPending(1);
	}
}

// 0x004885F0
void CListBox::Draw(TImage *image, RECT *clip)
{
	if (strcmp(fUniqueName, "WOLlist") == 0) fRedrawPending = NeedsRedrawEachTime();
	if (IsCurrentlyShown("HOSTHEADTOHEAD") || IsCurrentlyShown("CLIENTMULTIPLAYER") || IsCurrentlyShown("HOST_MP2") || IsCurrentlyShown("JOIN_MP2")) {
		if (GetPlayerGroupID(gWigNet->GetMemberName()) == 0 && strcmp(fUniqueName, "playerList") == 0) {
			fRedrawPending = NeedsRedrawEachTime();
			return;
		}
	} else if (IsCurrentlyShown("IPXLOBBY") && GetPlayerGroupID(gWigNet->GetMemberName()) != 0 && strcmp(fUniqueName, "playerList") == 0) {
		fRedrawPending = NeedsRedrawEachTime();
		return;
	}
	RECT bounds;
	bounds.left = GetfXPos();
	bounds.right = bounds.left + GetfWidth();
	bounds.top = GetfYPos();
	bounds.bottom = bounds.top + GetfHeight();
	if (fBackgroundColour == 0 && fBackImage == NULL) {
		fBackImage = CreateTImage(GetfWidth(), GetfHeight(), gBitsPerPixel, "CEditBox::Draw() fBackImage");
		BlitTImage(fBackImage, 0, 0, image, &bounds, 0, 0);
	}
	if (fBackImage != NULL) {
		BlitTImage(image, GetfXPos(), GetfYPos(), fBackImage, NULL, 0, 0);
	} else {
		GL_DrawButton(image, &bounds, gColourTable[fBackgroundColour]->colour, gColourTable[fHighlightColour]->colour, gColourTable[fHighlightColour]->colour);
	}
	bf showScroll = true;
	if (GetfHeight() < 36 || fCrop != false) showScroll = false;

	u2 visible = 0;
	bounds.bottom = bounds.top + fFontChar0Height;
	if (showScroll != false) bounds.right -= 16;
	u2 first = fFirstVisible;
	if (fEmptySlot != 0) {
		first++;
		if (fBackImage == NULL) {
			if (fSelectedEntry == 0) {
				GL_DrawButton(image, &bounds, gColourTable[fHighlightColour]->colour, gColourTable[fBackgroundColour]->colour, gColourTable[fBackgroundColour]->colour);
			} else if (fNoHighlight == false) {
				GL_DrawButton(image, &bounds, gColourTable[fBackgroundColour]->colour, gColourTable[fBackgroundColour]->colour, gColourTable[fBackgroundColour]->colour);
			}
		}

		GL_DrawString(image, GetTextString(GetTextID("EmptySlot"), true), bounds.left + 5, bounds.top, fFont, gColourTable[fColour]->colour, kFontNativeColorFromRGB);
		bounds.top += fFontChar0Height;
		bounds.bottom += fFontChar0Height;
		visible = 1;
	}
	for (u2 entry = first; entry < fEntryCount; entry++) {
		if (fMultiSelect != false) {
			if (fEntrySelected[entry] != false && fNoHighlight == false) {
				GL_DrawButton(image, &bounds, gColourTable[fHighlightColour]->colour, gColourTable[fBackgroundColour]->colour, gColourTable[fBackgroundColour]->colour);
			}
		} else if (fSelectedEntry == entry + 1 && fNoHighlight == false) {
			GL_DrawButton(image, &bounds, gColourTable[fHighlightColour]->colour, gColourTable[fBackgroundColour]->colour, gColourTable[fBackgroundColour]->colour);
		} else if (fBackImage == NULL) {
			GL_DrawButton(image, &bounds, gColourTable[fBackgroundColour]->colour, gColourTable[fBackgroundColour]->colour, gColourTable[fBackgroundColour]->colour);
		}
		if (fEntries[entry] != NULL) {
			u1 textOffset = 2;
			if (gINetScreenUpdateEnabled != false) {
				if (strcmp(fUniqueName, "userWOLlist") != 0 && strcmp(fUniqueName, "playerList") != 0) {
					if (strcmp(fUniqueName, "WOLlist") == 0) {
						switch (gViewingType) {
						case eViewingTop:
							if (entry > 0 && gUIIconWW != NULL) {
								s4 x = bounds.left + textOffset;
								s4 y = bounds.top;
								RECT ww;
								ww.left = x;
								ww.top = y;
								ww.right = bounds.left + textOffset + gUIIconWW->width;
								ww.bottom = y + gUIIconWW->height;
								BlitClipTImage(image, &ww, x, y, gUIIconWW, 1, 1);
								textOffset += (u1)(gUIIconWW->width + 2);
							}
							break;
						case eViewingLobbies:
							if (entry > 0 && gUIIconLI != NULL) {
								s4 x = bounds.left + textOffset;
								s4 y = bounds.top;
								RECT lobby;
								lobby.left = x;
								lobby.top = y;
								lobby.right = bounds.left + textOffset + gUIIconLI->width;
								lobby.bottom = y + gUIIconLI->height;
								BlitClipTImage(image, &lobby, x, y, gUIIconLI, 1, 1);
								textOffset += (u1)(gUIIconLI->width + 2);
							}
							break;
						case eViewingOfficialChatChannels:
							if (entry > 0 && gUIIconOC != NULL) {
								u4 channel = entry - 1;
								RECT official;
								official.left = bounds.left + textOffset;
								official.top = bounds.top;
								official.right = bounds.left + textOffset + gUIIconOC->width;
								official.bottom = bounds.top + gUIIconOC->height;
								if (gOfficialChatChannels == NULL) break;
								if (gOfficialChatChannelCount <= channel) break;
								if (gOfficialChatChannels[channel]->official == 0) break;
								BlitClipTImage(image, &official, bounds.left + textOffset, bounds.top, gUIIconOC, 1, 1);
								textOffset += (u1)(gUIIconOC->width + 2);
							}
							break;
						case eViewingUserChatChannels:
							if (entry > 0 && gUIIconUC != NULL) {
								u4 channel = entry - 1;
								RECT userChat;
								userChat.left = bounds.left + textOffset;
								userChat.top = bounds.top;
								userChat.right = bounds.left + textOffset + gUIIconUC->width;
								userChat.bottom = bounds.top + gUIIconUC->height;
								if (gChatChannels == NULL) break;
								if (gUserChatChannelCount <= channel) break;
								BlitClipTImage(image, &userChat, bounds.left + textOffset, bounds.top, gUIIconUC, 1, 1);
								textOffset += (u1)(gUIIconUC->width + 2);
							}
							break;
						case eViewingOtherGameChannels:
							if (entry > 0) {
								s4 x = bounds.left + textOffset;
								s4 y = bounds.top;
								RECT selectedType;
								selectedType.left = x;
								selectedType.top = y;
								selectedType.right = bounds.left + textOffset + gUIChannelTypeIcons[gSelectedChannelType]->width;
								selectedType.bottom = y + gUIChannelTypeIcons[gSelectedChannelType]->height;
								BlitClipTImage(image, &selectedType, x, y, gUIChannelTypeIcons[gSelectedChannelType], 1, 1);
								textOffset += (u1)(gUIChannelTypeIcons[gSelectedChannelType]->width + 2);
							}
							break;
						case eViewingDuneGameChannels:
						case eViewingChannel:
							if (entry > 0 && gUIWOLIcon != NULL) {
								u4 channel = entry - 1;
								s4 x = bounds.left + textOffset;
								s4 y = bounds.top;
								RECT gameChannel;
								gameChannel.left = x;
								gameChannel.top = y;
								gameChannel.right = bounds.left + textOffset + gUIWOLIcon->width;
								gameChannel.bottom = y + gUIWOLIcon->height;
								BlitClipTImage(image, &gameChannel, x, y, gUIWOLIcon, 1, 1);
								textOffset += (u1)(gUIWOLIcon->width + 2);
								if (gGameChannels != NULL && channel < gGameChannelCount && (gGameChannels[channel]->flags & CHAN_MODE_KEY) != 0) {
									s4 x = bounds.left + textOffset;
									s4 y = bounds.top;
									RECT privateChannel;
									privateChannel.left = x;
									privateChannel.top = y;
									privateChannel.right = bounds.left + textOffset + gUIIconPRV->width;
									privateChannel.bottom = y + gUIIconPRV->height;
									BlitClipTImage(image, &privateChannel, x, y, gUIIconPRV, 1, 1);
									textOffset += (u1)(gUIIconPRV->width + 2);
								}
							}
							break;
						case eViewingGameTypes:
							if (entry > 0 && gUIWOLIcon != NULL) {
								if (entry == 1) {
									s4 x = bounds.left + textOffset;
									s4 y = bounds.top;
									RECT gameType;
									gameType.left = x;
									gameType.top = y;
									gameType.right = bounds.left + textOffset + gUIWOLIcon->width;
									gameType.bottom = y + gUIWOLIcon->height;
									BlitClipTImage(image, &gameType, x, y, gUIWOLIcon, 1, 1);
									textOffset += (u1)(gUIWOLIcon->width + 2);
								} else {
									s4 type = entry - 2;
									s4 x = bounds.left + textOffset;
									s4 y = bounds.top;
									RECT gameTypeOther;
									gameTypeOther.left = x;
									gameTypeOther.top = y;
									gameTypeOther.right = bounds.left + textOffset + gUIChannelTypeIcons[type]->width;
									gameTypeOther.bottom = y + gUIChannelTypeIcons[type]->height;
									BlitClipTImage(image, &gameTypeOther, x, y, gUIChannelTypeIcons[type], 1, 1);
									textOffset += (u1)(gUIChannelTypeIcons[type]->width + 2);
								}
							}
							break;
						}
					}
				} else if (gViewingType == eViewingChannel) {
					if (gINetChannelViewLevel != eINetChannelViewHostGame && gINetChannelViewLevel != eINetChannelViewClientGame && gUIIconUI != NULL) {
						bf userIcon = true;
						if (IsINetUserActionView() && gMyChannelUsers != NULL && gMyChannelUserCount > entry &&
							(gMyChannelUsers[entry]->flags & CHAT_USER_CHANNELOWNER) != 0) userIcon = false;
						if (userIcon != false) {
							s4 x = bounds.left + textOffset;
							s4 y = bounds.top;
							RECT user;
							user.left = x;
							user.top = y;
							user.right = bounds.left + textOffset + gUIIconUI->width;
							user.bottom = y + gUIIconUI->height;
							BlitClipTImage(image, &user, x, y, gUIIconUI, 1, 1);
							textOffset += (u1)(gUIIconUI->width + 2);
						}
					}
					if ((IsLastMenu("HOSTINETGAME") || IsLastMenu("CLIENTINETGAME")) && strcmp(fUniqueName, "playerList") == 0) {
						u1 handicap = gINetPlayerState[entry].handicap;
						s4 x = bounds.left + textOffset;
						s4 y = bounds.top;
						RECT inetHandicap;
						inetHandicap.left = x;
						inetHandicap.top = y;
						inetHandicap.right = bounds.left + textOffset + gUIHandicapIcons[handicap]->width;
						inetHandicap.bottom = y + gUIHandicapIcons[handicap]->height;
						BlitClipTImage(image, &inetHandicap, x, y, gUIHandicapIcons[handicap], 1, 1);
						textOffset += (u1)(gUIHandicapIcons[handicap]->width + 2);
					}
					if (gMyChannelUsers != NULL && gMyChannelUserCount > entry && gpChat->GetSquelch(gMyChannelUsers[entry]) == 0 && gUIIconSQ != NULL) {
						s4 x = bounds.left + textOffset;
						s4 y = bounds.top;
						RECT squelched;
						squelched.left = x;
						squelched.top = y;
						squelched.right = bounds.left + textOffset + gUIIconSQ->width;
						squelched.bottom = y + gUIIconSQ->height;
						BlitClipTImage(image, &squelched, x, y, gUIIconSQ, 1, 1);
						textOffset += (u1)(gUIIconSQ->width + 2);
					}
					if (!IsLastMenu("HOSTINETGAME") && !IsLastMenu("CLIENTINETGAME") && gMyChannelUsers != NULL && gMyChannelUserCount > entry) {
						if (gUIIconCOP != NULL && (gMyChannelUsers[entry]->flags & CHAT_USER_CHANNELOWNER) != 0) {
							s4 x = bounds.left + textOffset;
							s4 y = bounds.top;
							RECT cop;
							cop.left = x;
							cop.top = y;
							cop.right = bounds.left + textOffset + gUIIconCOP->width;
							cop.bottom = y + gUIIconCOP->height;
							BlitClipTImage(image, &cop, x, y, gUIIconCOP, 1, 1);
							textOffset += (u1)(gUIIconCOP->width + 2);
						} else if (gUIIconMOP != NULL && (gMyChannelUsers[entry]->flags & CHAT_USER_VOICE) != 0) {
							s4 x = bounds.left + textOffset;
							s4 y = bounds.top;
							RECT mop;
							mop.left = x;
							mop.top = y;
							mop.right = bounds.left + textOffset + gUIIconMOP->width;
							mop.bottom = y + gUIIconMOP->height;
							BlitClipTImage(image, &mop, x, y, gUIIconMOP, 1, 1);
							textOffset += (u1)(gUIIconMOP->width + 2);
						}
					}
				}
			} else if (gGameType == GameTypeNetwork || gGameType == GameTypeModem || gGameType == GameTypeSerial) {
				if (IsLastMenu("HOSTHEADTOHEAD") || IsLastMenu("CLIENTMULTIPLAYER") || IsLastMenu("HOST_MP2") || IsLastMenu("JOIN_MP2")) {
					if (strcmp(fUniqueName, "playerList") == 0) {
						u1 handicap = ePlayerHandicapEasy;
						u1 count = (u1)(entry + 1);
						s4 groupID = GetPlayerGroupID(gWigNet->GetMemberName());
						gWigNet->DestroyMemberList();
						for (TWignetMember *member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
							if (GetPlayerGroupID(member->fName) == groupID) count--;
							if (count == 0) {
								handicap = GetPlayerHandicap(member->fName);
								break;
							}
						}
						s4 x = bounds.left + textOffset;
						s4 y = bounds.top;
						RECT localHandicap;
						localHandicap.left = x;
						localHandicap.top = y;
						localHandicap.right = bounds.left + textOffset + gUIHandicapIcons[handicap]->width;
						localHandicap.bottom = y + gUIHandicapIcons[handicap]->height;
						BlitClipTImage(image, &localHandicap, x, y, gUIHandicapIcons[handicap], 1, 1);
						textOffset += (u1)(gUIHandicapIcons[handicap]->width + 2);
					}
				} else if (IsLastMenu("IPXLOBBY") && gUIIconUC != NULL) {
					if (entry > 0 && strcmp(fUniqueName, "gameList") == 0) {
						s4 x = bounds.left + textOffset;
						s4 y = bounds.top;
						RECT networkGame;
						networkGame.left = x;
						networkGame.top = y;
						networkGame.right = bounds.left + textOffset + gUIWOLIcon->width;
						networkGame.bottom = y + gUIWOLIcon->height;
						BlitClipTImage(image, &networkGame, x, y, gUIWOLIcon, 1, 1);
						textOffset += (u1)(gUIWOLIcon->width + 2);
					} else if (strcmp(fUniqueName, "playerList") == 0) {
						s4 x = bounds.left + textOffset;
						s4 y = bounds.top;
						RECT networkUser;
						networkUser.left = x;
						networkUser.top = y;
						networkUser.right = bounds.left + textOffset + gUIIconUI->width;
						networkUser.bottom = y + gUIIconUI->height;
						BlitClipTImage(image, &networkUser, x, y, gUIIconUI, 1, 1);
						textOffset += (u1)(gUIIconUI->width + 2);
					}
				}
			}
			GL_DrawString(image, fEntries[entry], bounds.left + textOffset, bounds.top, fFont, gColourTable[fEntryColour[entry]]->colour, kFontNativeColorFromRGB);
			textOffset += GL_GetStringWidth(fEntries[entry], 0);
			if (gINetScreenUpdateEnabled != false) {
				if (strcmp(fUniqueName, "userWOLlist") != 0 && strcmp(fUniqueName, "playerList") != 0) {
					if (strcmp(fUniqueName, "WOLlist") == 0) {
						switch (gViewingType) {
						case eViewingTop:
							break;
						case eViewingOfficialChatChannels:
							if (entry > 0) {
								us4 channel = entry - 1;
								if (gOfficialChatChannelCount > channel) {
									ch officialCount[12];
									sprintf(officialCount, " -%d-", gOfficialChatChannels[channel]->currentUsers);
									GL_DrawString(image, officialCount, bounds.left + textOffset, bounds.top, fFont, gColourTable[fEntryColour[entry]]->colour, kFontNativeColorFromRGB);
									textOffset += GL_GetStringWidth(officialCount, 0);
								}
							}
							break;
						case eViewingUserChatChannels:
							if (entry > 0) {
								us4 channel = entry - 1;
								if ((us4)gUserChatChannelCount > channel) {
									ch userCount[12];
									sprintf(userCount, " -%d-", gChatChannels[channel]->currentUsers);
									GL_DrawString(image, userCount, bounds.left + textOffset, bounds.top, fFont, gColourTable[fEntryColour[entry]]->colour, kFontNativeColorFromRGB);
									textOffset += GL_GetStringWidth(userCount, 0);
								}
							}
							break;
						case eViewingOtherGameChannels:
							if (entry > 0) {
								us4 channel = entry - 1;
								if ((us4)gGameChannelCount > channel) {
									RECT typeLatency;
									typeLatency.left = bounds.right - gUILatencyImage->width - 2;
									typeLatency.top = bounds.top + 1;
									typeLatency.right = bounds.right - 2;
									typeLatency.bottom = bounds.top + 1 + gUILatencyImage->height * gGameChannels[channel]->latency / 1000;
									BlitClipTImage(image, &typeLatency, typeLatency.left, typeLatency.top, gUILatencyImage, 1, 1);
									ch typeCount[12];
									sprintf(typeCount, " (%d)", gGameChannels[channel]->currentUsers);
									GL_DrawString(image, typeCount, bounds.left + textOffset, bounds.top, fFont, gColourTable[fEntryColour[entry]]->colour, kFontNativeColorFromRGB);
									textOffset += GL_GetStringWidth(typeCount, 0);
								}
							}
							break;
						case eViewingDuneGameChannels:
						case eViewingChannel:
							if (entry > 0) {
								us4 channel = entry - 1;
								if ((us4)gGameChannelCount > channel) {
									RECT latency;
									latency.left = bounds.right - gUILatencyImage->width - 2;
									latency.top = bounds.top + 1;
									latency.right = bounds.right - 2;
									latency.bottom = bounds.top + 1 + gUILatencyImage->height * gGameChannels[channel]->latency / 1000;
									BlitClipTImage(image, &latency, latency.left, latency.top, gUILatencyImage, 1, 1);
									ch gameCount[12];
									sprintf(gameCount, " %d/%d", gGameChannels[channel]->currentUsers, gGameChannels[channel]->maxUsers);
									GL_DrawString(image, gameCount, bounds.left + textOffset, bounds.top, fFont, gColourTable[fEntryColour[entry]]->colour, kFontNativeColorFromRGB);
									textOffset += GL_GetStringWidth(gameCount, 0);
								}
							}
							break;
						case eViewingLobbies:
							if (entry > 0) {
								us4 channel = entry - 1;
								if ((us4)gLobbyChannelCount > channel) {
									ch lobbyCount[12];
									sprintf(lobbyCount, " -%d-", gLobbyChannels[channel]->currentUsers - 1);
									GL_DrawString(image, lobbyCount, bounds.left + textOffset, bounds.top, fFont, gColourTable[fEntryColour[entry]]->colour, kFontNativeColorFromRGB);
									textOffset += GL_GetStringWidth(lobbyCount, 0);
								}
							}
							break;
						default:
							/// #DECOMP The original has a statement here that changes nothing. Which one is not known.
							textOffset += 0;
							break;
						}
					}
				} else if (gViewingType == eViewingChannel) {
					if (gINetChannelViewLevel != eINetChannelViewHostGame && gINetChannelViewLevel != eINetChannelViewClientGame) {
#if DUNE_PATCH <= 102
						if (gMyChannelRanks != NULL && gMyChannelRanks[entry] != -1) {
#else
						if (gMyChannelRanks != NULL && gMyChannelRanks[entry] >= 1) {
#endif
							ch channelRank[52];
							sprintf(channelRank, " (%s %ld) ", GetTextString(GetTextID("Rank"), true), gMyChannelRanks[entry]);
							GL_DrawString(image, channelRank, bounds.left + textOffset, bounds.top, fFont, gColourTable[fEntryColour[entry]]->colour, kFontNativeColorFromRGB);
							textOffset += GL_GetStringWidth(channelRank, 0);
#if DUNE_PATCH > 102
						} else if (strcmp((const ch *)gMyChannelUsers[entry]->name, gLoginName) == 0 && gINetLocalPlayerRank >= 1) {
							ch ownRank[52];
							sprintf(ownRank, " (%s %ld) ", GetTextString(GetTextID("Rank"), true), gINetLocalPlayerRank);
							GL_DrawString(image, ownRank, bounds.left + textOffset, bounds.top, fFont, gColourTable[fEntryColour[entry]]->colour, kFontNativeColorFromRGB);
							textOffset += GL_GetStringWidth(ownRank, 0);
#endif
						}
					} else {
						ch house[32];
						strcpy(house, " (ERROR)");
						switch (fEntryData[entry]) {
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
						GL_DrawString(image, house, bounds.left + textOffset, bounds.top, fFont, gColourTable[fEntryColour[entry]]->colour, kFontNativeColorFromRGB);
						textOffset += GL_GetStringWidth(house, 0);
#if DUNE_PATCH <= 102
						if (gINetPlayerState[entry].rank != -1) {
#else
						if (gINetPlayerState[entry].rank >= 1) {
#endif
							ch playerRank[52];
							sprintf(playerRank, " (%s %ld) ", GetTextString(GetTextID("Rank"), true), gINetPlayerState[entry].rank);
							GL_DrawString(image, playerRank, bounds.left + textOffset, bounds.top, fFont, gColourTable[fEntryColour[entry]]->colour, kFontNativeColorFromRGB);
							textOffset += GL_GetStringWidth(playerRank, 0);
						}
					}
					if (gINetChannelViewLevel == eINetChannelViewHostGame || gINetChannelViewLevel == eINetChannelViewClientGame) {
						if (gMyChannelUserCount > entry && (gMyChannelUsers[entry]->flags & CHAT_USER_CHANNELOWNER) != 0) {
							s4 x = bounds.left + textOffset;
							s4 y = bounds.top;
							RECT inetHost;
							inetHost.left = x;
							inetHost.top = y;
							inetHost.right = bounds.left + textOffset + gUIIconHO->width;
							inetHost.bottom = y + gUIIconHO->height;
							BlitClipTImage(image, &inetHost, x, y, gUIIconHO, 1, 1);
						} else if (gMyChannelUserCount > entry && gINetAcceptedStatus.users[entry]) {
							s4 x = bounds.left + textOffset;
							s4 y = bounds.top;
							RECT inetAccepted;
							inetAccepted.left = x;
							inetAccepted.top = y;
							inetAccepted.right = bounds.left + textOffset + gUIIconAC->width;
							inetAccepted.bottom = y + gUIIconAC->height;
							BlitClipTImage(image, &inetAccepted, x, y, gUIIconAC, 1, 1);
						}
					}
				}
			} else if (gGameType == GameTypeNetwork || gGameType == GameTypeModem || gGameType == GameTypeSerial) {
				if (IsLastMenu("HOSTHEADTOHEAD") || IsLastMenu("CLIENTMULTIPLAYER") || IsLastMenu("HOST_MP2") || IsLastMenu("JOIN_MP2")) {
					if (strcmp(fUniqueName, "playerList") == 0) {
						ch house[32];
						house[0] = 0;
						u1 count = (u1)(entry + 1);
						s4 groupID = GetPlayerGroupID(gWigNet->GetMemberName());
						gWigNet->DestroyMemberList();
						TWignetMember *member = gWigNet->GetMemberList(NULL);
						bf host = false;
						while (member != NULL) {
							if (GetPlayerGroupID(member->fName) == groupID) count--;
							if (count == 0) {
								sprintf(house, " (%s)", GetPlayerHouse(member->fName));
								host = IsPlayerHost(member->fName);
								break;
							}
							member = member->fNext;
						}
						GL_DrawString(image, house, bounds.left + textOffset, bounds.top, fFont, gColourTable[fEntryColour[entry]]->colour, kFontNativeColorFromRGB);
						textOffset += GL_GetStringWidth(house, 0);
						if (host != false) {
							s4 x = bounds.left + textOffset;
							s4 y = bounds.top;
							RECT localHost;
							localHost.left = x;
							localHost.top = y;
							localHost.right = bounds.left + textOffset + gUIIconHO->width;
							localHost.bottom = y + gUIIconHO->height;
							BlitClipTImage(image, &localHost, x, y, gUIIconHO, 1, 1);
						} else if (gINetAcceptedStatus.users[entry] != 0) {
							s4 x = bounds.left + textOffset;
							s4 y = bounds.top;
							RECT localAccepted;
							localAccepted.left = x;
							localAccepted.top = y;
							localAccepted.right = bounds.left + textOffset + gUIIconAC->width;
							localAccepted.bottom = y + gUIIconAC->height;
							BlitClipTImage(image, &localAccepted, x, y, gUIIconAC, 1, 1);
						}
					}
				} else if (IsLastMenu("IPXLOBBY")) {
					if (strcmp(fUniqueName, "gameList") == 0) {
						u1 capacity = 8;
						if (gGameType == GameTypeNetwork) capacity = kMaxGamePlayers;
						else if (gGameType == GameTypeModem || gGameType == GameTypeSerial) capacity = kDirectLinkPlayers;
						else if (gGameType == GameTypeInternet) capacity = kINetPlayerSlots;
						u2 remaining = entry;
						if (entry != 0) {
							s4 groupID = 0;
							gWigNet->DestroyMemberList();
							for (TWignetMember *member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
								if (IsPlayerHost(member->fName)) remaining--;
								if (remaining == 0) {
									groupID = GetPlayerGroupID(member->fName);
									break;
								}
							}
							u1 players = 0;
							if (groupID != 0) {
								gWigNet->DestroyMemberList();
								for (TWignetMember *member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
									if (GetPlayerGroupID(member->fName) == groupID) players++;
								}
							}
							ch networkCount[12];
							sprintf(networkCount, " %d/%d", players, capacity);
							GL_DrawString(image, networkCount, bounds.left + textOffset, bounds.top, fFont, gColourTable[fEntryColour[entry]]->colour, kFontNativeColorFromRGB);
							GL_GetStringWidth(networkCount, 0);
						}
					} else if (strcmp(fUniqueName, "playerList") == 0) {
						CListBox *games = gUIMgr->FindListBox("gameList", NULL);
						if (games != NULL) {
							u2 selection = games->GetfSelectedEntry();
							if (selection > 1) {
								selection--;
								s4 groupID = games->GetEntryData(selection);
								if (groupID != 0) {
									ch house[32];
									house[0] = 0;
									u1 count = (u1)(entry + 1);
									gWigNet->DestroyMemberList();
									for (TWignetMember *member = gWigNet->GetMemberList(NULL); member != NULL; member = member->fNext) {
										if (GetPlayerGroupID(member->fName) == groupID) count--;
										if (count == 0) {
											sprintf(house, " (%s)", GetPlayerHouse(member->fName));
											break;
										}
									}
									GL_DrawString(image, house, bounds.left + textOffset, bounds.top, fFont, gColourTable[fEntryColour[entry]]->colour, kFontNativeColorFromRGB);
									GL_GetStringWidth(house, 0);
								}
							}
						}
					}
				}
			}
		}
		bounds.top += fFontChar0Height;
		bounds.bottom += fFontChar0Height;
		if (++visible == fVisibleEntries) break;
	}
	if (IsCurrentlyShown("HOSTHEADTOHEAD") && strcmp(fUniqueName, "playerList") == 0) {
		u4 available = 6u - fEntryCount;
		if (gNetAIPlayers > available) gNetAIPlayers = (u1)available;
		CInterface *menu = gUIMgr->FindMenu("HOSTHEADTOHEAD");
		CValueBar *bar = gUIMgr->FindValueBar("aiBar", menu);
		if (bar != NULL) {
			u4 oldValue = bar->GetfValue();
			bar->SetfUpperLimit(available);
			if (oldValue > available) bar->UpdateValueBar(available);
			bar->UpdateValueBar(gNetAIPlayers);
		}
	} else if (IsCurrentlyShown("CLIENTMULTIPLAYER") && strcmp(fUniqueName, "playerList") == 0) {
		u4 available = 6u - fEntryCount;
		if (gNetAIPlayers > available) gNetAIPlayers = (u1)available;
		CInterface *menu = gUIMgr->FindMenu("CLIENTMULTIPLAYER");
		CValueBar *bar = gUIMgr->FindValueBar("aiBar", menu);
		if (bar != NULL) bar->UpdateValueBar(gNetAIPlayers);
	}
	gINetListUpdate = false;
	if (showScroll != false) {
		if (fScrollBarOn != 0) {
			GL_DrawRect(image, &fScrollRect, gColourTable[fFrameColour]->colour);
			if (fScrollBarImage != NULL) {
				BlitClipTImage(image, &fThumbRect, fThumbRect.left, fThumbRect.top, fScrollBarImage, 1, 1);
			} else {
				GL_DrawButtonWithText(image, &fThumbRect, gColourTable[fColour]->colour, gColourTable[fHighlightColour]->colour, gColourTable[fHighlightColour]->colour, "", gColourTable[fHighlightColour]->colour, 0);
			}
			fBottomButton->Draw(image, clip);
			fTopButton->Draw(image, clip);
		} else if (fCrop == false) {
			GL_DrawRect(image, &fScrollRect, gColourTable[fFrameColour]->colour);
			if (fScrollBarImage != NULL) {
				BlitClipTImage(image, &fScrollRect, fScrollRect.left, fScrollRect.top, fScrollBarImage, 1, 1);
			} else {
				GL_DrawButtonWithText(image, &fScrollRect, gColourTable[fColour]->colour, gColourTable[fHighlightColour]->colour, gColourTable[fHighlightColour]->colour, "", gColourTable[fHighlightColour]->colour, 0);
			}
			fBottomButton->Draw(image, clip);
			fTopButton->Draw(image, clip);
		}
	}
	bounds.left = GetfXPos();
	bounds.right = bounds.left + GetfWidth();
	bounds.top = GetfYPos();
	bounds.bottom = bounds.top + GetfHeight();
	GL_DrawRect(image, &bounds, gColourTable[fFrameColour]->colour);
	fRedrawPending = NeedsRedrawEachTime();
}

// 0x0048AB10
CCheckBox::CCheckBox(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 borderAndUncheckedTextColour, s4 checkedFillAndTextColour, s4 uncheckedFillColour,
		const ch *checkedImage, const ch *uncheckedImage)
	: CUIObject(CInterface::eUIWidgetCheckBox, id, x, y, width, height, 0)
{
	ch filename[200];
	fBorderAndUncheckedTextColour = borderAndUncheckedTextColour;
	fCheckedFillAndTextColour = checkedFillAndTextColour;
	fUncheckedFillColour = uncheckedFillColour;
	fTextID = GetTextID("NoText");
	fUnCheckedImageName = (ch *)MemoryAlloc(strlen(uncheckedImage) + 1, "CCheckBox() fUnCheckedImageName");
	fCheckedImageName = (ch *)MemoryAlloc(strlen(checkedImage) + 1, "CCheckBox() fCheckedImageName");
	strcpy(fUnCheckedImageName, uncheckedImage);
	strcpy(fCheckedImageName, checkedImage);
	if (strcmpi(fCheckedImageName, "NONE")) {
		sprintf(filename, "UI_gfx\\%s", fCheckedImageName);
		fCheckedImage = CreateImageFromFile(filename, 0);
		fWidth = fCheckedImage->width;
		fHeight = fCheckedImage->height;
	} else {
		fCheckedImage = NULL;
	}
	if (strcmpi(fUnCheckedImageName, "NONE")) {
		sprintf(filename, "UI_gfx\\%s", fUnCheckedImageName);
		fUnCheckedImage = CreateImageFromFile(filename, 0);
		fWidth = fUnCheckedImage->width;
		fHeight = fUnCheckedImage->height;
	} else {
		fUnCheckedImage = NULL;
	}
	fCheckedState = 0;
}

// 0x0048AD20
CCheckBox::~CCheckBox(void)
{
	MemoryFree(fUnCheckedImageName);
	MemoryFree(fCheckedImageName);
	if (fCheckedImage) {
		FreeTImage(fCheckedImage);
		fCheckedImage = NULL;
	}
	if (fUnCheckedImage) {
		FreeTImage(fUnCheckedImage);
		fUnCheckedImage = NULL;
	}
}

// 0x0048ADC0
void CCheckBox::Draw(TImage *image, RECT *rect)
{
	RECT bounds;
	bounds.left = GetfXPos();
	bounds.right = GetfWidth() + bounds.left;
	bounds.top = GetfYPos();
	bounds.bottom = GetfHeight() + bounds.top;
	if (fCheckedState) {
		if (fCheckedImage) {
			BlitClipTImage(image, rect, bounds.left, bounds.top, fCheckedImage, false, false);
		} else {
			GL_DrawButton(image, &bounds, gColourTable[fCheckedFillAndTextColour]->colour, gColourTable[fBorderAndUncheckedTextColour]->colour,
				gColourTable[fBorderAndUncheckedTextColour]->colour);
		}
	} else if (fUnCheckedImage) {
		BlitClipTImage(image, rect, bounds.left, bounds.top, fUnCheckedImage, false, false);
	} else {
		GL_DrawButton(image, &bounds, gColourTable[fUncheckedFillColour]->colour, gColourTable[fUncheckedFillColour]->colour,
			gColourTable[fUncheckedFillColour]->colour);
	}
	s4 x = bounds.right - bounds.left - GL_GetStringWidth(GetTextString(fTextID, true), 0);
	s4 y = bounds.bottom - gFont[0].glyphs[0]->height - bounds.top;
	if (fCheckedState) {
		GL_DrawString(image, GetTextString(fTextID, true), x / 2 + bounds.left, y / 2 + bounds.top, 0, gColourTable[fCheckedFillAndTextColour]->colour, kFontNativeColorFromRGB);
	} else {
		GL_DrawString(image, GetTextString(fTextID, true), x / 2 + bounds.left, y / 2 + bounds.top, 0, gColourTable[fBorderAndUncheckedTextColour]->colour, kFontNativeColorFromRGB);
	}
	fRedrawPending = NeedsRedrawEachTime();

}

// 0x0048AF30
CMultiStateBox::CMultiStateBox(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 borderColour, ch stateCount, s4 *colours, const ch *const *images)
	: CUIObject(CInterface::eUIWidgetMultiStateBox, id, x, y, width, height, 0)
{
	ch filename[200];
	fBorderColour = borderColour;
	fStateCount = stateCount;
	fCurrentState = 0;
	for (s4 i = 0; i < ARRAY_SIZE(fImages); i++) {
		GetfColours()[i] = colours[i];
		if (strcmpi(images[i], "NONE")) {
			sprintf(filename, "UI_gfx\\%s", images[i]);
			GetfImages()[i] = CreateImageFromFile(filename, 0);
			fWidth = GetfImages()[i]->width;
			height = GetfImages()[i]->height;
			fHeight = height;
		} else {
			GetfImages()[i] = NULL;
		}
	}
}

// 0x0048B060
CMultiStateBox::~CMultiStateBox(void)
{
	for (s4 i = 0; i < ARRAY_SIZE(fImages); i++) {
		if (GetfImages()[i]) {
			FreeTImage(GetfImages()[i]);
			GetfImages()[i] = NULL;
		}
	}
}

// 0x0048B0D0
void CMultiStateBox::OnMouseLeftDown(void)
{
	fRedrawPending = 1;
	ParseCommands(0);
}

// 0x0048B0D0
void CCheckBox::OnMouseLeftDown(void)
{
	fRedrawPending = 1;
	ParseCommands(0);
}

// 0x0048B0E0
void CMultiStateBox::Draw(TImage *image, RECT *rect)
{
	RECT bounds;
	bounds.left = GetfXPos();
	bounds.right = GetfWidth() + bounds.left;
	bounds.top = GetfYPos();
	bounds.bottom = GetfHeight() + bounds.top;
	if (GetfImages()[GetfCurrentState()]) {
		BlitClipTImage(image, rect, bounds.left, bounds.top, GetfImages()[GetfCurrentState()], 0, 0);
	} else {
		GL_DrawButton(image, &bounds, gColourTable[GetfColours()[GetfCurrentState()]]->colour, gColourTable[fBorderColour]->colour,
			gColourTable[fBorderColour]->colour);
	}
	fRedrawPending = NeedsRedrawEachTime();
}

// 0x0048B190
CEditBox::CEditBox(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 backgroundColour, s4 borderColour, s4 textColour, s4 focused, s4 font)
	: CUIObject(CInterface::eUIWidgetEditBox, id, x, y, width, height, font)
{
	fBorderColour = borderColour;
	fBackgroundColour = backgroundColour;
	fTextColour = textColour;
	strcpy(fText, "");
	fCursorPosition = 0;
	fBackImage = NULL;
	fExcludedCharacterMask = 0;
	fMaxCharacters = 0;
	fFocused = focused;
}

// 0x0048B230
CEditBox::~CEditBox(void)
{
	if (fBackImage) {
		FreeTImage(fBackImage);
		fBackImage = NULL;
	}
}

// 0x0048B2A0
void CEditBox::MoveCursorLeft(void)
{
	if (fCursorPosition > 0) {
		SetfCursorPosition(fCursorPosition - 1);
		fRedrawPending = 1;
	}
}

// 0x0048B2D0
void CEditBox::MoveCursorRight(void)
{
	if (fCursorPosition < strlen(fText)) {
		SetfCursorPosition(fCursorPosition + 1);
		fRedrawPending = 1;
	}
}

// 0x0048B310
void CEditBox::DeleteCharacter(void)
{
	for (u4 i = fCursorPosition; i < strlen(fText); i++) {
		fText[i] = fText[i + 1];
	}
	while (fText[0] == ' ') {
		for (u4 i = 0; i < strlen(fText); i++) {
			fText[i] = fText[i + 1];
		}
	}
	if (fCursorPosition > strlen(fText)) {
		SetfCursorPosition(strlen(fText));
	}
	fRedrawPending = 1;
}

// 0x0048B3C0
void CEditBox::Backspace(void)
{
	if (fCursorPosition > 0) {
		SetfCursorPosition(fCursorPosition - 1);
		for (u4 i = fCursorPosition; i < strlen(fText); i++) {
			fText[i] = fText[i + 1];
		}
		while (fText[0] == ' ') {
			for (u4 i = 0; i < strlen(fText); i++) {
				fText[i] = fText[i + 1];
			}
		}
		if (fCursorPosition > strlen(fText)) {
			SetfCursorPosition(strlen(fText));
		}
		fRedrawPending = 1;
	}
}

// 0x0048B4A0
void CEditBox::InsertCharacter(ch character)
{
	if (!fCursorPosition && character == ' ') return;
	if (fMaxCharacters > 0 && strlen(fText) >= fMaxCharacters) return;
	/// #BUG With no character limit, inserting into a 799-character string writes the terminator past fText before the width check.
	for (u4 i = strlen(fText) + 1; i > fCursorPosition; i--) {
		fText[i] = fText[i - 1];
	}
	fText[fCursorPosition] = character;
	SetfCursorPosition(fCursorPosition + 1);
	if (GL_GetStringWidth(fText, 0) > (u4)(GetfWidth() - 10)) {
		Backspace();
	}
	fRedrawPending = 1;
}

// 0x0048B560
void CEditBox::Draw(TImage *image, RECT *rect)
{
	RECT bounds;
	bounds.left = GetfXPos();
	bounds.right = bounds.left + GetfWidth();
	bounds.top = GetfYPos();
	bounds.bottom = bounds.top + GetfHeight();
	ch source[800];
	ch prefix[800];
	u2 passwordOffset = 0;
	strcpy(source, fText);
	if (IsCurrentlyShown("INETLOGON") && !strcmp("idPassword", fUniqueName)) {
		source[0] = 0;
		u2 length = strlen(fText);
		for (u2 i = 0; i < length; i++) strcat(source, "*");
		passwordOffset = gFont[fFont].glyphs[0]->height / 3;
	}
	if (!fBackgroundColour && !fBackImage) {
		fBackImage = CreateTImage(GetfWidth(), GetfHeight(), gBitsPerPixel, "CEditBox::Draw() fBackImage");
		BlitTImage(fBackImage, 0, 0, image, &bounds, 0, 0);
	} else if (fBackImage && fGrabBgdEachTime) {
		BlitTImage(fBackImage, 0, 0, image, &bounds, 0, 0);
	}
	if (GetfFocused()) {
		if (fBackImage) {
			GL_DrawButton(image, &bounds, gColourTable[fBackgroundColour]->colour, gColourTable[fBorderColour]->colour,
				gColourTable[fBorderColour]->colour);
			BlitTImage(image, GetfXPos(), GetfYPos(), fBackImage, NULL, 0, 0);
			if (fBorderColour) GL_DrawRect(image, &bounds, gColourTable[fBorderColour]->colour);
		} else {
			GL_DrawButton(image, &bounds, gColourTable[fBackgroundColour]->colour, gColourTable[fBorderColour]->colour,
				gColourTable[fBorderColour]->colour);
		}
		memset(prefix, 0, sizeof(prefix));
		strncpy(prefix, source, fCursorPosition);
		u2 cursorWidth = gFont[0].spaceWidth;
		ch next = source[fCursorPosition];
		if (next && next != ' ') {
			cursorWidth = gFont[0].letterSpacing + gFont[0].glyphs[next - 33]->width;
		}
		s4 cursorX = GL_GetStringWidth(prefix, 0) + bounds.left + 5;
		s4 cursorY = gFont[0].glyphs[0]->height + (bounds.bottom - gFont[fFont].glyphs[0]->height - bounds.top) / 2 + bounds.top - 3;
		GL_DrawHorizontalLine(image, cursorX, cursorY, cursorWidth, gColourTable[fTextColour]->colour);
		GL_DrawHorizontalLine(image, cursorX, cursorY - 1, cursorWidth, gColourTable[fTextColour]->colour);
	} else {
		if (fBackImage) {
			GL_DrawButton(image, &bounds, gColourTable[fBackgroundColour]->colour, gColourTable[fBorderColour]->colour,
				gColourTable[fBorderColour]->colour);
			BlitTImage(image, GetfXPos(), GetfYPos(), fBackImage, NULL, 0, 0);
			if (fBorderColour) GL_DrawRect(image, &bounds, gColourTable[fBorderColour]->colour);
		} else {
			GL_DrawButton(image, &bounds, gColourTable[fBackgroundColour]->colour, gColourTable[fBorderColour]->colour,
				gColourTable[fBorderColour]->colour);
		}
	}
	GL_DrawString(image, source, bounds.left + 5,
		passwordOffset + bounds.top + (bounds.bottom - gFont[fFont].glyphs[0]->height - bounds.top) / 2,
		fFont, gColourTable[fTextColour]->colour, kFontNativeColorFromRGB);
	fRedrawPending = NeedsRedrawEachTime();
}

// 0x0048B9C0
CTextBox::CTextBox(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 backgroundColour, s4 lowerEdgeColour,
	s4 upperEdgeColour, s4 textColour, s4 textID, s4 alignment, bf underline, u1 font)
	: CUIObject(CInterface::eUIWidgetTextBox, id, x, y, width, height, font)
{
	fBackgroundColour = backgroundColour;
	fTextColour = textColour;
	fLowerEdgeColour = lowerEdgeColour;
	fUpperEdgeColour = upperEdgeColour;
	fAlignment = alignment;
	fUnderline = underline;
	fTextID = textID;
	fBackImage = NULL;
	fUseCustomText = false;
	strcpy(fText, "");
}

// 0x0048BA70
CTextBox::~CTextBox(void)
{
	if (fBackImage) {
		FreeTImage(fBackImage);
		fBackImage = NULL;
	}
}

// 0x0048BAE0
void CTextBox::FreeBackImage(void)
{
	if (fBackImage) {
		FreeTImage(fBackImage);
		fBackImage = NULL;
	}
}

// 0x0048BB10
void CTextBox::Draw(TImage *image, RECT *rect)
{
	s4 offsetX;
	s4 offsetY;
	s4 rightOffsetY;
	RECT bounds;
	bounds.left = GetfXPos();
	bounds.right = bounds.left + GetfWidth();
	bounds.top = GetfYPos();
	bounds.bottom = bounds.top + GetfHeight();
	if (!fBackgroundColour && !fBackImage) {
		fBackImage = CreateTImage(GetfWidth(), GetfHeight(), gBitsPerPixel, "CTextBox::Draw() fBackImage");
		BlitTImage(fBackImage, 0, 0, image, &bounds, 0, 0);
	} else if (fBackImage && fGrabBgdEachTime) {
		BlitTImage(fBackImage, 0, 0, image, &bounds, 0, 0);
	}
	const ch *text = !fUseCustomText ? GetTextString(fTextID, true) : fText;

	if (fAlignment == eTextBoxAlignLeft) {
		if (fBackImage) {
			BlitTImage(image, GetfXPos(), GetfYPos(), fBackImage, NULL, 0, 0);
		} else {
			GL_DrawButtonWithText(image, &bounds, gColourTable[fBackgroundColour]->colour, gColourTable[fUpperEdgeColour]->colour,
				gColourTable[fLowerEdgeColour]->colour, "", gColourTable[fTextColour]->colour, 0);
		}
		offsetY = (bounds.bottom - gFont[fFont].glyphs[0]->height - bounds.top) / 2;
		GL_DrawString(image, text, bounds.left + 5, bounds.top + offsetY, fFont, gColourTable[fTextColour]->colour, kFontNativeColorFromRGB);
		if (fUnderline && fBackImage) {
			s4 underlineY = bounds.top + offsetY + gFont[fFont].glyphs[0]->height;
			GL_DrawHorizontalLine(image, bounds.left + 5, underlineY, GL_GetStringWidth(text, fFont), gColourTable[fLowerEdgeColour]->colour);
		}
	} else if (fAlignment == eTextBoxAlignRight) {
		if (fBackImage) {
			BlitTImage(image, GetfXPos(), GetfYPos(), fBackImage, NULL, 0, 0);
		} else {
			GL_DrawButtonWithText(image, &bounds, gColourTable[fBackgroundColour]->colour, gColourTable[fUpperEdgeColour]->colour,
				gColourTable[fLowerEdgeColour]->colour, "", gColourTable[fTextColour]->colour, 0);
		}
		u1 font = fFont;
		rightOffsetY = (bounds.bottom - gFont[fFont].glyphs[0]->height - bounds.top) / 2;
		GL_DrawString(image, text, bounds.right - GL_GetStringWidth(text, fFont) - 5, bounds.top + rightOffsetY,
			font, gColourTable[fTextColour]->colour, kFontNativeColorFromRGB);
		if (fUnderline && fBackImage) {
			font = fFont;
			s4 underlineY = bounds.top + rightOffsetY + gFont[fFont].glyphs[0]->height;
			u1 widthFont = fFont;
			GL_DrawHorizontalLine(image, bounds.right - GL_GetStringWidth(text, widthFont) - 5, underlineY, GL_GetStringWidth(text, font),
				gColourTable[fLowerEdgeColour]->colour);
		}
	} else if (fBackImage) {
		BlitTImage(image, GetfXPos(), GetfYPos(), fBackImage, NULL, 0, 0);
		offsetX = bounds.right - bounds.left - GL_GetStringWidth(text, fFont);
		offsetY = bounds.bottom - gFont[fFont].glyphs[0]->height - bounds.top;
		GL_DrawString(image, text, bounds.left + offsetX / 2, bounds.top + offsetY / 2, fFont, gColourTable[fTextColour]->colour, kFontNativeColorFromRGB);
		if (fUnderline) {
			s4 underlineY = bounds.top + offsetY / 2 + gFont[fFont].glyphs[0]->height;
			GL_DrawHorizontalLine(image, bounds.left + offsetX / 2, underlineY, GL_GetStringWidth(text, fFont), gColourTable[fLowerEdgeColour]->colour);
		}
	} else {
		GL_DrawButtonWithText(image, &bounds, gColourTable[fBackgroundColour]->colour, gColourTable[fUpperEdgeColour]->colour,
			gColourTable[fLowerEdgeColour]->colour, text, gColourTable[fTextColour]->colour, fFont);
	}
	fRedrawPending = NeedsRedrawEachTime();
}

// 0x0048C030
CValueBar::CValueBar(const ch *id, s4 x, s4 y, s4 width, s4 height, s4 regionColour, s4 thumbColour, s4 highlightColour,
		s4 shadowColour, s4 valueTextColour, s4 valueBackgroundColour, u4 minimum, u4 maximum, s4 step,
		u4 value, bf showValue, const ch *regionImage, const ch *barImage, s4 font)
	: CUIObject(CInterface::eUIWidgetValueBar, id, x, y, width, height, font)
{
	ch filename[200];
	fValueTextColour = valueTextColour;
	fValueBackgroundColour = valueBackgroundColour;
	fRegionColour = regionColour;
	fThumbColour = thumbColour;
	fHighlightColour = highlightColour;
	fShadowColour = shadowColour;
	fBackImage = NULL;
	fRegionImageName = (ch *)MemoryAlloc(strlen(regionImage) + 1, "CValueBar() fRegionImageName");
	strcpy(fRegionImageName, regionImage);
	if (strcmpi(fRegionImageName, "NONE")) {
		sprintf(filename, "UI_gfx\\%s", fRegionImageName);
		fRegionImage = CreateImageFromFile(filename, 0);
		fWidth = fRegionImage->width;
		fHeight = fRegionImage->height;
	} else {
		fRegionImage = NULL;
	}
	fBarImageName = (ch *)MemoryAlloc(strlen(barImage) + 1, "CValueBar() fBarImageName");
	strcpy(fBarImageName, barImage);
	if (strcmpi(fBarImageName, "NONE")) {
		sprintf(filename, "UI_gfx\\%s", fBarImageName);
		fBarImage = CreateImageFromFile(filename, 0);
	} else {
		fBarImage = NULL;
	}
	fMinimum = minimum;
	fMaximum = maximum;
	fLowerLimit = minimum;
	fUpperLimit = maximum;
	fStep = step;
	fValue = value + 1;
	UpdateValueBar(value);

	fDragOffset = 0;
	fRegionRect.left = fXPos;
	fRegionRect.right = fRegionRect.left + fWidth;
	fRegionRect.top = fYPos;
	fRegionRect.bottom = fRegionRect.top + fHeight;
	fDragging = 0;
	fRepeatActive = false;
	/// #BUG Equal limits divide by zero when positioning the thumb, also in UpdateValueBar.
	fThumbRect.left = fRegionRect.left + (GetfWidth() - GetfWidth() / kValueBarThumbWidthDivisor) * (fValue - minimum) / (maximum - minimum);
	fThumbRect.right = fThumbRect.left + GetfWidth() / kValueBarThumbWidthDivisor;
	fThumbRect.top = fRegionRect.top;
	fThumbRect.bottom = fRegionRect.bottom;
	fShowValue = showValue;
}

// 0x0048C3A0
CValueBar::~CValueBar(void)
{
	MemoryFree(fRegionImageName);
	MemoryFree(fBarImageName);
	if (fRegionImage) {
		FreeTImage(fRegionImage);
		fRegionImage = NULL;
	}
	if (fBarImage) {
		FreeTImage(fBarImage);
		fBarImage = NULL;
	}
	if (fBackImage) {
		FreeTImage(fBackImage);
		fBackImage = NULL;
	}
}

// 0x0048C450
void CValueBar::UpdateRepeat(void)
{
	if (abs(GetfRepeatTick() - GetTickCount()) >= 200) {
		fRepeatTick = GetTickCount();
		if (PtInRect(&GetfRegionRect(), gMousePos)) {
			if (gMousePos.x < GetfThumbRect().left) UpdateValueBar(GetfValue() - fStep);
			else if (gMousePos.x > GetfThumbRect().right) UpdateValueBar(GetfValue() + fStep);
		}
	}
}

// 0x0048C640
void CValueBar::OnMouseLeftDown(POINT pt)
{
	ch message[200];
	if (gIsNetworkGame && strcmp(gUIMgr->fMenus[gUIMgr->fCurrentMenu]->fMenuName, "IPXLOBBY") &&
		gUIMgr->fMenus[gUIMgr->fCurrentMenu]->fIsMultiplayerMenu && !IsPlayerHost(gWigNet->GetMemberName())) {
		sprintf(message, GetTextString(GetTextID("NoChangeOptions"), true));
		DisplayNetMessage(message);
		return;
	}
	if (gINetScreenUpdateEnabled && !strcmp(gUIMgr->fMenus[gUIMgr->fCurrentMenu]->fMenuName, "CLIENTINETGAME")) {
		sprintf(message, GetTextString(GetTextID("NoChangeOptions"), true));
		DisplayInternetMessage(message, false);
		return;
	}
	if (!PtInRect(&GetfRegionRect(), pt)) return;
	if (PtInRect(&GetfThumbRect(), pt)) {
		fDragOffset = gMousePos.x - fThumbRect.left;
		fDragging = 1;
		fRedrawPending = 1;
		return;
	}
	if (pt.x < GetfThumbRect().left) UpdateValueBar(GetfValue() - fStep);
	else if (pt.x > GetfThumbRect().right) UpdateValueBar(GetfValue() + fStep);
	else return;
	fRepeatTick = GetTickCount();
	fRepeatActive = true;
	fRedrawPending = 1;
}

// 0x0048C9C0
void CValueBar::OnMouseMove(POINT pt)
{
	s4 thumbWidth = fThumbRect.right - fThumbRect.left;
	s4 left = fXPos;
	s4 right = left + fWidth;
	s4 thumbLeft = pt.x - fDragOffset;
	if (thumbLeft <= left) {
		UpdateValueBar(GetfMinimum());
	} else if (thumbLeft >= right - thumbWidth) {
		UpdateValueBar(GetfMaximum());
	} else {
		fThumbRect.left = thumbLeft;
		fThumbRect.right = thumbLeft + fWidth / kValueBarThumbWidthDivisor;
		float position = (thumbLeft - (float)fRegionRect.left) /
			(fRegionRect.right - (float)fRegionRect.left - thumbWidth) * 100.0f;
		u4 step = fStep;
		u4 steps = (GetfMaximum() - GetfMinimum()) / step;
		u4 value = GetfMinimum() + position * steps * step * 0.01f;
		if (value % step) value = value / step * step;

		u4 clamped = value;
		if (clamped < GetfMinimum()) clamped = GetfMinimum();
		if (clamped > GetfMaximum()) clamped = GetfMaximum();
		if (clamped < GetfLowerLimit()) clamped = GetfLowerLimit();
		if (clamped > GetfUpperLimit()) clamped = GetfUpperLimit();
		if (fValue != clamped) fValue = clamped;
		SetfRedrawPending(1);
	}
}

// 0x0048CBF0
void CValueBar::Draw(TImage *image, RECT *rect)
{
	RECT bounds;
	ch buffer[80];
	bounds.left = GetfXPos();
	bounds.right = bounds.left + GetfWidth();
	bounds.top = GetfYPos();
	bounds.bottom = bounds.top + GetfHeight();
	if (!fValueBackgroundColour && !fBackImage) {
		fBackImage = CreateTImage(kValueBarTextWidth, GetfHeight(), gBitsPerPixel, "CTextBox::Draw() fBackImage");
		if (gGameState != GameStateMainLoop) {
			bounds.left = bounds.right + 1;
			bounds.right = bounds.left + kValueBarTextWidth;
			BlitTImage(fBackImage, 0, 0, image, &bounds, 0, 0);
			bounds.left = GetfXPos();
			bounds.right = bounds.left + GetfWidth();
			bounds.top = GetfYPos();
			bounds.bottom = bounds.top + GetfHeight();
		}
	}
	bf noMaximum = GetfMaximum() == 0;
	if (fRegionImage) {
		BlitClipTImage(image, &bounds, bounds.left, bounds.top, fRegionImage, true, true);
	} else {
		GL_DrawButtonWithText(image, &bounds, gColourTable[GetfRegionColour()]->colour, gColourTable[GetfHighlightColour()]->colour,
			gColourTable[fShadowColour]->colour, "", gColourTable[fShadowColour]->colour, 0);
	}
	if (!noMaximum) {
		if (fBarImage) {
			BlitClipTImage(image, &fThumbRect, fThumbRect.left, fThumbRect.top, fBarImage, true, true);
		} else if (GetfDragging()) {
			GL_DrawButtonWithText(image, &fThumbRect, gColourTable[GetfThumbColour()]->colour, gColourTable[fShadowColour]->colour,
				gColourTable[GetfHighlightColour()]->colour, "", gColourTable[fShadowColour]->colour, 0);
		} else {
			GL_DrawButtonWithText(image, &fThumbRect, gColourTable[GetfThumbColour()]->colour, gColourTable[GetfHighlightColour()]->colour,
				gColourTable[fShadowColour]->colour, "", gColourTable[fShadowColour]->colour, 0);
		}
		if (fShowValue) {
			bounds.left = bounds.right + 1;
			bounds.right = bounds.left + kValueBarTextWidth;
			if (fBackImage) {
				BlitTImage(image, bounds.left, bounds.top, fBackImage, NULL, 0, 0);
			} else {
				GL_DrawButton(image, &bounds, gColourTable[fValueBackgroundColour]->colour, gColourTable[fValueBackgroundColour]->colour,
					gColourTable[fValueBackgroundColour]->colour);
			}
			GL_DrawString(image, itoa(fValue, buffer, 10), bounds.left + 3, bounds.top, fFont, gColourTable[fValueTextColour]->colour, kFontNativeColorFromRGB);
		}
	}
	SetfRedrawPending(NeedsRedrawEachTime());
}

// 0x0048CEC0
CAnimation::CAnimation(const ch *id, s4 x, s4 y, s4 width, s4 height, const ch *resource, u4 fps, bf hideWhenFinished)
	: CUIObject(CInterface::eUIWidgetAnimation, id, x, y, width, height, 0)
{
	ch filename[200];
	RECT from;
	fBackImage = NULL;
	bf bits16 = false;
	if (!strcmpi(id, "dunelogo") || !strcmpi(id, "l_eye") || !strcmpi(id, "r_eye")) {
		bits16 = true;
	}
	TImage *sheet;
	if (bits16) {
		sprintf(filename, "ui_gfx\\%s.tga", resource);
		sheet = CreateTImageWithTGA(filename, gPixelFormat, 0, 0, 0, 0);
	} else {
		sprintf(filename, "ui_gfx\\%s.bmp", resource);
		sheet = CreateSurfaceWithBMP(filename, 8, gPixelFormat, 0, 0, 0, 0, true, true, true);
	}
	fFrameCount = sheet->width / width;
	fAnimFrames = (TImage **)MemoryAlloc(sizeof(*fAnimFrames) * GetfFrameCount(), "CAnimation() fAnimFrames");
	for (s4 i = 0; i < GetfFrameCount(); i++) {
		from.left = i * GetfWidth();
		from.right = i * GetfWidth() + GetfWidth();

		from.top = 0;
		from.bottom = GetfHeight();
		if (bits16) {
			fAnimFrames[i] = CreateTImage(GetfWidth(), GetfHeight(), 16, "CAnimation() fAnimFrames[f]");
		} else {
			fAnimFrames[i] = CreateTImage(GetfWidth(), GetfHeight(), 8, "CAnimation() fAnimFrames[f]");
		}
		BlitTImage(fAnimFrames[i], 0, 0, sheet, &from, 0, 0);
		if (sheet->palette && !bits16) {
			fAnimFrames[i]->palette = SharePalette(sheet->palette);
		}
	}
	FreeTImage(sheet);
	SetfAnimFPS(fps);
	fLastTick = GetTickCount();
	fCurrentFrame = 0;
	fHideWhenFinished = hideWhenFinished;
	fForward = true;
	fCurrentState = AnimStopped;
	fFrameHidden = false;
}

// 0x0048D160
CAnimation::~CAnimation(void)
{
	FreeTImage(fBackImage);
	for (s4 i = 0; i < GetfFrameCount(); i++) {
		FreeTImage(fAnimFrames[i]);
	}
	MemoryFree(fAnimFrames);
}

// 0x0048D1F0
void CAnimation::SetState(s4 state)
{
	if (state != GetfCurrentState()) {
		SetfCurrentState(state);
		InitializeState(state);
		SetfRedrawPending(1);
	}
}

// 0x0048D220
void CAnimation::SetfCurrentFrame(s4 frame)
{
	if (frame != GetfCurrentFrame()) {
		fCurrentFrame = frame;
		SetfRedrawPending(1);
	}
}

// 0x0048D240
void CAnimation::InitializeState(s4 state)
{
	switch (state) {
	case AnimLoopForwardCycle:
	case AnimLoopToggleCycle:
	case AnimLoopForwardOnce:
	case AnimLoopToggleOnce:
		SetfCurrentFrame(0);
		SetfForward(true);
		break;
	case AnimLoopBackwardCycle:
	case AnimLoopBackwardOnce:
		SetfCurrentFrame(GetfFrameCount() - 1);
		SetfForward(false);
		break;
	case AnimStopped:
		break;
	}
	SetfFrameHidden(false);
}

// 0x0048D2B0
bf CAnimation::DoAnimation(TImage *image, RECT *rect)
{
	if (abs(GetTickCount() - GetfLastTick()) < GetfFramePeriod()) return false;
	SetfLastTick(GetTickCount());
	switch (GetfCurrentState()) {
	case AnimStopped:
		return false;
	case AnimLoopForwardCycle:
		SetfCurrentFrame(GetfCurrentFrame() + 1);
		if (GetfCurrentFrame() >= GetfFrameCount()) SetfCurrentFrame(0);
		Draw(image, rect);
		return true;
	case AnimLoopBackwardCycle:
		SetfCurrentFrame(GetfCurrentFrame() - 1);
		if (GetfCurrentFrame() < 0) SetfCurrentFrame(GetfFrameCount() - 1);
		Draw(image, rect);
		return true;
	case AnimLoopToggleCycle:
		if (GetfForward()) {
			SetfCurrentFrame(GetfCurrentFrame() + 1);
			if (GetfCurrentFrame() >= GetfFrameCount()) {
				SetfCurrentFrame(GetfFrameCount() - 1);
				SetfForward(false);
			}
		} else {
			SetfCurrentFrame(GetfCurrentFrame() - 1);
			if (GetfCurrentFrame() < 0) {
				SetfCurrentFrame(0);
				SetfForward(true);
			}
		}
		Draw(image, rect);
		return true;
	case AnimLoopForwardOnce:
		if (GetfCurrentFrame() + 1 < GetfFrameCount()) {
			SetfCurrentFrame(GetfCurrentFrame() + 1);
			Draw(image, rect);
			return true;
		}
		SetState(AnimStopped);
		if (GetfHideWhenFinished()) SetfFrameHidden(true);
		else SetfCurrentFrame(0);
		SetfRedrawPending(1);
		Draw(image, rect);
		return false;
	case AnimLoopBackwardOnce:
		if (GetfCurrentFrame() - 1 >= 0) {
			SetfCurrentFrame(GetfCurrentFrame() - 1);
			Draw(image, rect);
			return true;
		}
		SetState(AnimStopped);
		if (GetfHideWhenFinished()) SetfFrameHidden(true);
		else SetfCurrentFrame(GetfFrameCount() - 1);
		SetfRedrawPending(1);
		Draw(image, rect);
		return false;
	case AnimLoopToggleOnce:
		return false;
	case AnimStepForwardCycle:
		if (GetfCurrentFrame() + 1 < GetfFrameCount()) {
			SetfCurrentFrame(GetfCurrentFrame() + 1);
			SetState(AnimStopped);
			Draw(image, rect);
			return true;
		}
		SetfCurrentFrame(0);
		SetState(AnimStopped);
		Draw(image, rect);
		return true;
	case AnimStepBackwardCycle:
		if (GetfCurrentFrame() - 1 >= 0) {
			SetfCurrentFrame(GetfCurrentFrame() - 1);
			SetState(AnimStopped);
			Draw(image, rect);
			return true;
		}
		SetfCurrentFrame(GetfFrameCount() - 1);
		SetState(AnimStopped);
		Draw(image, rect);
		return true;
	case AnimStepToggleCycle:
		if (GetfForward()) {
			SetfCurrentFrame(GetfCurrentFrame() + 1);
			if (GetfCurrentFrame() >= GetfFrameCount()) {
				SetfCurrentFrame(GetfFrameCount() - 2);
				SetfForward(false);
			}
		} else {
			SetfCurrentFrame(GetfCurrentFrame() - 1);
			if (GetfCurrentFrame() < 0) {
				SetfCurrentFrame(1);
				SetfForward(true);
			}
		}
		SetState(AnimStopped);
		Draw(image, rect);
		return true;
	case AnimStepForwardToEnd:
		if (GetfCurrentFrame() + 1 >= GetfFrameCount()) return false;
		SetfCurrentFrame(GetfCurrentFrame() + 1);
		SetState(AnimStopped);
		Draw(image, rect);
		return true;
	case AnimStepBackwardToStart:
		if (GetfCurrentFrame() - 1 < 0) return false;
		SetfCurrentFrame(GetfCurrentFrame() - 1);
		SetState(AnimStopped);
		Draw(image, rect);
		return true;
	default:
		DebugFatal("CAnimation::DoAnimation()", "Illegal value %d for mode in switch", GetfCurrentState());
	}
	return false;
}

// 0x0048D650
void CAnimation::Draw(TImage *image, RECT *rect)
{
	RECT bounds;
	bounds.left = GetfXPos();
	bounds.top = GetfYPos();
	bounds.right = GetfXPos() + GetfWidth();
	bounds.bottom = GetfYPos() + GetfHeight();
	if (!fBackImage) {
		fBackImage = CreateTImage(GetfWidth(), GetfHeight(), gBitsPerPixel, "CAnimation::Draw() fBackImage");
		BlitTImage(fBackImage, 0, 0, image, &bounds, 0, 0);
	}
	BlitTImage(image, GetfXPos(), GetfYPos(), fBackImage, NULL, 0, 0);
	SetfRedrawPending(1);
	if (!GetfFrameHidden()) {
		SetfFrameHidden(false);
		BlitClipTImage(image, rect, GetfXPos(), GetfYPos(), fAnimFrames[GetfCurrentFrame()], 1, 1);
	}
	SetfRedrawPending(NeedsRedrawEachTime());
}

// 0x0048D730
CMovie::CMovie(const ch *id, s4 x, s4 y, s4 width, s4 height) : CUIObject(CInterface::eUIWidgetMovie, id, x, y, width, height, 0)
{
	PrimarySurfaceResetPending = 0;
	if (gSampleMgr) {
		gSampleMgr->CloseStream();
		gSampleMgr->EndSamples();
		SoundDeinit();
	}
	if (!strcmpi(id, "a_mntg_e") || !strcmpi(id, "h_mntg_e") || strcmpi(id, "o_mntg_e") == 0) {
		PrimarySurfaceResetPending = 2;
	} else {
		PrimarySurfaceResetPending = 0;
	}
	sprintf(fFilename, "%s%s.VQA", gMOVIES_RES_PATH, id);
	fCDReady = true;
	if (gSpawnedGame || (!CheckCD(false) && !CheckForCD(this, false))) fCDReady = false;
	Audio_Handler_Dummy();
	SoundInitialized = Audio_Init(MainWindow);
	Initialize_Options();
	fUnknown0848 = 0;
	fUnknown084C = 0;
	fUnknown0850 = 250;
}

// 0x0045B830
void Uninitialize_Options(void)
{
}

// 0x0048D880
CMovie::~CMovie(void)
{
	Audio_Uninit();
	Uninitialize_Options();
	Print_Assert_Totals();
	gMissionCurrentMusicName[0] = 0;
	if (gSoundOn) SoundInit();
}

// 0x0048D8F0
void CMovie::Draw(TImage *image, RECT *rect)
{
	if (!gUIMgr->fInputBlocked) {
		if (gFullscreen && gMoviesOn && fCDReady) {
			gKeyPressPending[VK_ESCAPE] = false;
			gUIMoviePlaying = true;
			Play_VQA(fFilename);
			gUIMoviePlaying = false;
		}
		SetMouseState(true);
		ParseCommands(0);
		SetfRedrawPending(NeedsRedrawEachTime());
		if (gFullscreen) gUIMovieFullscreenRedraw = true;
	}
}

// 0x0048D980
void ParseLineToBuffer(ch *buffer, s4 length, FILE *file)
{
	FileGetString(buffer, length, file);
	TerminateLineWithNull(buffer);
}

// 0x0048D9B0
void TerminateLineWithNull(ch *line)
{
	while (*line != '\n' && *line) {
		line++;
	}
	*line = 0;
}

// 0x0048D9D0
s4 GetIntFromLine(const ch *line, u2 index)
{
	while (*line == ' ' || *line == '\t') {
		line++;
	}
	while (index) {
		if (*line != ' ' && *line != '\t') {
			line++;
		} else {
			while (*line == ' ' || *line == '\t') {
				line++;
			}
			index--;
		}
	}
	/// #BUG A missing delimiter can carry the scan beyond the end of the string.
	return atol(line);
}

// 0x0048DA20
void GetStringFromLine(ch *line, u2 index, ch *string)
{
	ch *start = line;
	ch original[5600];
	/// #BUG A long line can overrun the saved copy. A missing field can send the skip loop past the end of the string.
	strcpy(original, line);
	while (index) {
		if (*line == ' ' || *line == '\t') {
			while (*line == ' ' || *line == '\t') {
				line++;
			}
			index--;
		} else {
			line++;
		}
	}
	u2 length = 0;
	while (line[length] != ' ' && line[length] != '\t' && line[length]) {
		length++;
	}
	if (line[length] == ' ' || line[length] == '\t') {
		line[length] = 0;
	}
	strcpy(string, line);
	strcpy(start, original);
}

// 0x0048DB10
u4 GetLineArgCount(const ch *line)
{
	ch copy[5600];
	u4 count = 0;
	/// #BUG A line of 5600 characters or more overruns the local copy.
	bf finished = false;
	strcpy(copy, line);
	ch *cursor = copy;
	while (!finished) {
		if (*cursor == ' ' || *cursor == '\t') {
			while (*cursor == ' ' || *cursor == '\t') {
				cursor++;
			}
			count++;
			if (!*cursor) {
				finished = true;
			}
		} else if (!*cursor) {
			finished = true;
			count++;
		} else {
			cursor++;
		}
	}
	return count;
}

// 0x0048DB90
s4 GetColourID(const ch *string)
{
	for(u2 i = 0; i < gColourTableCount; i++) {
		if (strcmp(string, gColourTable[i]->id) == 0) {
			return i;
		}
	}
	return 0;
}

// 0x0048DC10
s4 GetTextID(const ch *string)
{
	for(u2 i = 0; i < gTextTableCount; i++) {
		if (strcmpi(string, gTextTable[i]->id) == 0) {
			return i;
		}
	}
	return 0;
}

// 0x0048DC70
bf IsText(const ch *string)
{
	for(u2 i = 0; i < gTextTableCount; i++) {
		if (strcmpi(string, gTextTable[i]->id) == 0) {
			return true;
		}
	}
	return false;
}

// 0x0048DCC0
const ch *GetTextString(u4 id, bf check)
{
	if (id >= gTextTableCount) {
		if (check) {
			DebugFatal("GetTextString()", "String ID %d does not exist (valid range 0-%d)", id, gTextTableCount - 1);
		} else {
			return NULL;
		}
	}

	return gTextTable[id]->text;
}

// 0x0048DD10
s4 GetMenuID(const ch *string)
{
	for(u2 i = 0; i < gMenuTableCount; i++) {
		if (strcmp(string, gMenuTable[i]->id) == 0) {
			return i;
		}
	}
	return 0;
}

// 0x0048DD90
s4 GetSampleID(const ch *string)
{
	for(u2 i = 0; i < gSampleTableCount; i++) {
		if (strcmp(string, gSampleTable[i]->id) == 0) {
			return i;
		}
	}
	return 0;
}

// 0x0048DE10
const ch *GetSampleFile(u4 id)
{
	if (id >= gSampleTableCount) {
		DebugFatal("GetSampleFile()", "String ID %d does not exist (valid range 0-%d)", id, gSampleTableCount - 1);
	}

	return gSampleTable[id]->file;
}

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

// 0x004D5658
static const TUIValueDescriptor gS1GlobalsInit[] = {
	{ "gBitsPerPixel", &gBitsPerPixel, NULL },
};

// 0x004D56A0
static const TUIValueDescriptor gS2GlobalsInit[] = {
	{ "gBitsPerPixel", &gBitsPerPixel, NULL },
	{ "gGameBitsPerPixel", &gGameBitsPerPixel, (void *)SetGameBitsPerPixel },
	{ "gScrollSize", &gScrollSize, NULL },
	{ "gNetNetworkType", &gNetNetworkType, NULL },
};

// 0x004D57B0
static const TUIValueDescriptor gS4GlobalsInit[] = {
	{ "gSideId", &gSideId, NULL },
	{ "gSFXVolume", &gSFXVolume, NULL },
	{ "gCDVolume", &gCDVolume, NULL },
};

// 0x004D5880
static const TUIValueDescriptor gU1GlobalsInit[] = {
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

// 0x004D5B70
static const TUIValueDescriptor gU2GlobalsInit[] = {
	{ "gNetStartingCredits", &gNetStartingCredits, (void *)SetNetStartingCredits },
	{ "gMyCurrentFrameRate", &gMyCurrentFrameRate, (void *)SetMyCurrentFrameRate },
	{ "gLimitedModelRate", &gLimitedModelRate, (void *)SetLimitedModelRate },
	{ "gLimitedModelPct", &gLimitedModelPct, (void *)SetLimitedModelPct },
	{ "gDifficultyLevel", &gDifficultyLevel, NULL },
};

// 0x004D5CC8
static const TUIValueDescriptor gU4GlobalsInit[] = {
	{ "gGameState", &gGameState, NULL },
	{ "gLoadFileID", &gLoadFileID, NULL },
	{ "gCurrentCDTrack", &gCurrentCDTrack, NULL },
	{ "gGameType", &gGameType, NULL },
};

// 0x004D5DD8
static const TUIStringDescriptor gSGlobalsInit[] = {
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

// 0x004D63F8
static const TUIValueDescriptor gBFGlobalsInit[] = {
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

// 0x004D6A18
static const TUIEnumDescriptor gECInit[] = {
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

// 0x004E8BDC
bf gReadBinaryUIData = true;

// 0x004E8BE0
u1 gUIGamePlayerCount = 2;

// 0x004E8BE4
bf gSpawnCheckEnabled = true;

// 0x004E8BE8
s4 gMultiplayerConnectState = eMultiplayerConnectWaiting;
// 0x004E8BEC
u1 gMaxPlayers = kINetPlayerSlots;

// 0x004E8BF0
u2 gDifficultyLevel = 1;

// 0x004E8BF4
u1 gNetSerialComPort = 1;

// 0x0048DE40
bf TryGetValueS1Init(const ch * name, s1 *value)
{
	for (u2 i = 0; i < ARRAY_SIZE(gS1GlobalsInit); i++) {
		if (strcmp(name, gS1GlobalsInit[i].name) == 0) {
			*value = *(s1 *)gS1GlobalsInit[i].global;
			return true;
		}
	}
	return false;
}

// 0x0048DED0
bf TryGetValueS2Init(const ch * name, s2 *value)
{
	for (u2 i = 0; i < ARRAY_SIZE(gS2GlobalsInit); i++) {
		if (strcmp(name, gS2GlobalsInit[i].name) == 0) {
			*value = *(s2 *)gS2GlobalsInit[i].global;
			return true;
		}
	}
	return false;
}

// 0x0048DF60
bf TryGetValueS4Init(const ch * name, s4 *value)
{
	for (u2 i = 0; i < ARRAY_SIZE(gS4GlobalsInit); i++) {
		if (strcmp(name, gS4GlobalsInit[i].name) == 0) {
			*value = *(s4 *)gS4GlobalsInit[i].global;
			return true;
		}
	}
	return false;
}

// 0x0048DFF0
bf TryGetValueU1Init(const ch * name, u1 *value)
{
	for (u2 i = 0; i < ARRAY_SIZE(gU1GlobalsInit); i++) {
		if (strcmp(name, gU1GlobalsInit[i].name) == 0) {
			*value = *(u1 *)gU1GlobalsInit[i].global;
			return true;
		}
	}
	return false;
}

// 0x0048E080
bf TryGetValueU2Init(const ch * name, u2 *value)
{
	for (u2 i = 0; i < ARRAY_SIZE(gU2GlobalsInit); i++) {
		if (strcmp(name, gU2GlobalsInit[i].name) == 0) {
			*value = *(u2 *)gU2GlobalsInit[i].global;
			return true;
		}
	}
	return false;
}

// 0x0048E110
bf TryGetValueU4Init(const ch * name, u4 *value)
{
	for (u2 i = 0; i < ARRAY_SIZE(gU4GlobalsInit); i++) {
		if (strcmp(name, gU4GlobalsInit[i].name) == 0) {
			*value = *(u4 *)gU4GlobalsInit[i].global;
			return true;
		}
	}
	return false;
}

// 0x0048E1A0
bf TryGetValueBFInit(const ch * name, bf *value)
{
	for (u2 i = 0; i < ARRAY_SIZE(gBFGlobalsInit); i++) {
		if (strcmp(name, gBFGlobalsInit[i].name) == 0) {
			*value = *(bf *)gBFGlobalsInit[i].global;
			return true;
		}
	}
	return false;
}

// 0x0048E230
bf TryGetValueECInit(const ch * name, s4 *value)
{
	for (u2 i = 0; i < ARRAY_SIZE(gECInit); i++) {
		if (strcmp(name, gECInit[i].name) == 0) {
			*value = gECInit[i].value;
			return true;
		}
	}
	return false;
}

// 0x0048E2B0
s1 *GetValueS1Init(const ch * name)
{
	for (u2 i = 0; i < ARRAY_SIZE(gS1GlobalsInit); i++) {
		if (strcmp(name, gS1GlobalsInit[i].name) == 0) {
			return (s1 *)gS1GlobalsInit[i].global;
		}
	}
	return NULL;
}

// 0x0048E330
s2 *GetValueS2Init(const ch * name)
{
	for (u2 i = 0; i < ARRAY_SIZE(gS2GlobalsInit); i++) {
		if (strcmp(name, gS2GlobalsInit[i].name) == 0) {
			return (s2 *)gS2GlobalsInit[i].global;
		}
	}
	return NULL;
}

// 0x0048E3B0
s4 *GetValueS4Init(const ch * name)
{
	for (u2 i = 0; i < ARRAY_SIZE(gS4GlobalsInit); i++) {
		if (strcmp(name, gS4GlobalsInit[i].name) == 0) {
			return (s4 *)gS4GlobalsInit[i].global;
		}
	}
	return NULL;
}

// 0x0048E430
u1 *GetValueU1Init(const ch * name)
{
	for (u2 i = 0; i < ARRAY_SIZE(gU1GlobalsInit); i++) {
		if (strcmp(name, gU1GlobalsInit[i].name) == 0) {
			return (u1 *)gU1GlobalsInit[i].global;
		}
	}
	return NULL;
}

// 0x0048E4B0
u2 *GetValueU2Init(const ch * name)
{
	for (u2 i = 0; i < ARRAY_SIZE(gU2GlobalsInit); i++) {
		if (strcmp(name, gU2GlobalsInit[i].name) == 0) {
			return (u2 *)gU2GlobalsInit[i].global;
		}
	}
	return NULL;
}

// 0x0048E530
u4 *GetValueU4Init(const ch * name)
{
	for (u2 i = 0; i < ARRAY_SIZE(gU4GlobalsInit); i++) {
		if (strcmp(name, gU4GlobalsInit[i].name) == 0) {
			return (u4 *)gU4GlobalsInit[i].global;
		}
	}
	return NULL;
}

// 0x0048E5B0
ch *GetStringInit(const ch * name)
{
	for (u2 i = 0; i < ARRAY_SIZE(gSGlobalsInit); i++) {
		if (strcmp(name, gSGlobalsInit[i].name) == 0) {
			return gSGlobalsInit[i].global;
		}
	}
	return NULL;
}

// 0x0048E630
s4 SendUINetControlMessage(TUINetControlMessage *message, u4 destination)
{
	message->packetType = kUINetControlPacketType;
	/// #BUG Sending the whole record includes uninitialised fields and padding even in a simple yes or no reply.
	return gWigNet->SendNetMessage((void *)destination, message, sizeof(TUINetControlMessage), 0);
}

// 0x0048E660
void ProcessUINetMessages(bf disabled)
{
	if (disabled || !gWigNet || !gIsNetworkGame) return;
	bf empty = false;
	while (!empty) {
		if (!gWigNet) return;
		TWignetNetMessage *message = gWigNet->GetNetMessage();
		if (message) {
			TUINetControlMessage *data = (TUINetControlMessage *)message->data;
			if (data->packetType == kUINetControlPacketType) HandleUINetControlMessage(data, message);
			else {
				switch (data->packetType) {
				case WIGNET_SESSION_LOST:
				case WIGNET_MEMBER_REMOVED:
				case 30:
				case WIGNET_TEMP_BUFFER_READY:
				case WIGNET_TEMP_PACKET:
				case WIGNET_HOST_CHANGED:
				case WIGNET_MEMBER_ADDED:
				case WIGNET_MEMBER_RENAMED:
				case WIGNET_SESSION_RENAMED:
					gUIMgr->fMenus[gUIMgr->fCurrentMenu]->fRefreshObjectsPending = 1;
					break;
				}
			}
			HeapFree(GetProcessHeap(), 0, message->data);
			HeapFree(GetProcessHeap(), 0, message);
		} else empty = true;
	}
	if (gDoLeaveCheck && abs(GetTickCount() - gLeaveCheckStartTick) > kINetLeaveAnswerTimeoutMs) {
		gDoLeaveCheck = false;
		gLeaveCheckStartTick = 0;
		if (!IsPlayerHost(gWigNet->GetMemberName())) {
			gUIMgr->BreakFromSession();
			DestroyWigNet(false);
			CreateWigNet();
			gUIMgr->QueueMenu(eUICommandBackMenu, "", NULL);
		}
	}
}

// 0x0048E820
void HandleUINetControlMessage(TUINetControlMessage *controlMessage, TWignetNetMessage *received)
{
	bf refresh = false;
	ch map[20];
	TUINetControlMessage reply;
	TUINetControlMessage mapReply;
	TUINetControlMessage aiReply;
	switch (controlMessage->command) {
	case eUINetControlClientWantsToJoin:
		if (IsPlayerHost(gWigNet->GetMemberName())) {
			if (!gGameRequest && controlMessage->wordValue == kUINetControlVersion) {
				reply.command = eUINetControlJoinReply;
				DisableMultiplayerStart();
				reply.flag = true;
				SendUINetControlMessage(&reply, received->senderID);
				break;
			}
			if (controlMessage->wordValue == kUINetControlVersion) break;
			reply.command = eUINetControlJoinReply;
			reply.flag = false;
			SendUINetControlMessage(&reply, received->senderID);
		}
		break;
	case eUINetControlClientWantsToQuit:
		if (IsPlayerHost(gWigNet->GetMemberName())) {
			reply.command = eUINetControlLeaveReply;
			if (!gGameRequest) {
				reply.flag = true;
				DisableMultiplayerStart();
			} else reply.flag = false;
			SendUINetControlMessage(&reply, received->senderID);
		}
		break;
	case eUINetControlJoinReply:
		if (controlMessage->flag) gUIMgr->JoinSession(NULL, "gameList");
		else DisplayNetMessage(GetTextString(GetTextID("WrongNetworkVersion"), true));
		break;
	case eUINetControlLeaveReply:
		if (controlMessage->flag) {
			gUIMgr->BreakFromSession();
			DestroyWigNet(false);
			CreateWigNet();
			gUIMgr->QueueMenu(eUICommandBackMenu, "", NULL);
		}
		gDoLeaveCheck = false;
		break;
	case eUINetControlJoining:
		if (GetPlayerGroupID(gWigNet->GetMemberName())) {
			s4 group = GetPlayerGroupID(gWigNet->GetMemberName());
			u4 count = 0;
			gWigNet->DestroyMemberList();
			for (TWignetMember *counted = gWigNet->GetMemberList(NULL); counted; counted = counted->fNext) {
				if (GetPlayerGroupID(counted->fName) == group) count++;
			}
			gWigNet->DestroyMemberList();
			for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
				if (GetPlayerGroupID(member->fName) == group && IsPlayerHost(member->fName) &&
					!strcmpi(member->fName, gWigNet->GetMemberName())) {
					gTotalPlayers++;
					CValueBar *bar = gUIMgr->FindValueBar("aiBar", NULL);
					if (bar) {
						if (bar->GetfValue() > (kMaxGamePlayers - gTotalPlayers)) bar->UpdateValueBar(kMaxGamePlayers - gTotalPlayers);
						bar->SetUpperLimit(kMaxGamePlayers - gTotalPlayers);
						if (gNetAIPlayers > (u4)(kMaxGamePlayers - gTotalPlayers)) {
							aiReply.command = eUINetControlAIPlayers;
							gNetAIPlayers = kMaxGamePlayers - gTotalPlayers;
							aiReply.byteValue = gNetAIPlayers;
							s4 currentGroup = GetPlayerGroupID(gWigNet->GetMemberName());
							gWigNet->DestroyMemberList();
							for (TWignetMember *other = gWigNet->GetMemberList(NULL); other; other = other->fNext) {
								if (GetPlayerGroupID(other->fName) == currentGroup) SendUINetControlMessage(&aiReply, other->fID);
							}
						}
					}
					if (gNetNetworkType == WIGNET_MODEM || gNetNetworkType == WIGNET_SERIAL) {
						DisplayNetMessage(GetTextString(GetTextID("PlayerCalled"), true));
					}
					reply.command = eUINetControlSettingsReply;
					reply.flag = false;
					sprintf(reply.text, "%d %d %d %d %d %d %d %s", kUINetControlVersion, gNetStartingCredits, gNetAIPlayers,
						gNetWorms, gNetCrates, gNetUnitCount, gNetTechLevel, gNetMap);
					SendUINetControlMessage(&reply, received->senderID);
					mapReply.command = eUINetControlMapName;
					strcpy(mapReply.text, gNetMap);
					SendUINetControlMessage(&mapReply, received->senderID);
					DisableMultiplayerStart();
				} else if (GetPlayerGroupID(member->fName) == group && !IsPlayerHost(member->fName) &&
					!strcmpi(member->fName, gWigNet->GetMemberName())) {
					CValueBar *bar = gUIMgr->FindValueBar("aiBar", NULL);
					if (bar && gNetAIPlayers > kMaxGamePlayers - count) {
						gNetAIPlayers = kMaxGamePlayers - count;
						bar->UpdateValueBar(gNetAIPlayers);
					}
					EnableMultiplayerAccept();
				}
			}
		}
		refresh = true;
		break;
	case eUINetControlLeave:
		if (IsPlayerHost(gWigNet->GetMemberName())) {
			gTotalPlayers--;
			if (gGameType == GameTypeModem) {
				DestroyWigNet(false);
				CreateWigNet();
				sprintf(gNetSessionName, "%s's Game", gNetPlayerName);
				gWigNet->SetMode(true, 2, false, true);
				gUIMgr->SetNetworkType();
				gWigNet->SetSessionName(GetMemberName(true, 1), gNetSessionName, NULL);
			}
			CValueBar *bar = gUIMgr->FindValueBar("aiBar", NULL);
			if (bar) {
				if (bar->GetfValue() > (kMaxGamePlayers - gTotalPlayers)) bar->UpdateValueBar(kMaxGamePlayers - gTotalPlayers);
				bar->SetUpperLimit(kMaxGamePlayers - gTotalPlayers);
			}
		} else if (controlMessage->flag) {
			gUIMgr->BreakFromSession();
			gUIMgr->QueueMenu(eUICommandBackMenu, "", NULL);
		}
		refresh = true;
		break;
	case eUINetControlReject:
		if (!strcmp(controlMessage->text, gNetPlayerName)) {
			gUIMgr->BreakFromSession();
			gUIMgr->QueueMenu(eUICommandBackMenu, "", NULL);
		} else EnableMultiplayerAccept();
		refresh = true;
		break;
	case eUINetControlStartGame:
		switch (gNetNetworkType) {
		case WIGNET_INET:
			break;
		case WIGNET_PIX: {
			CListBox *list = gUIMgr->FindListBox("playerList", NULL);
			if (list) {
				gUIGamePlayerCount = list->GetfEntryCount();
			}
			gTotalPlayers = controlMessage->byteValue;
			gWigNet->CloseSession(1);
			gWigNet->SetMode(false, 0, false, false);
			gUIMgr->SetNetworkType();
			bf found = false;
			gWigNet->DestroySessionList();
			do {
				TWignetSession *session = gWigNet->GetSessionList(NULL);
				while (session) {
					if (!strcmp(session->fName, controlMessage->text)) {
						found = true;
						session = NULL;
					} else session = session->fNext;
				}
			} while (!found);
			gWigNet->SetSessionName(gNetPlayerName, controlMessage->text, NULL);
			break;
		}
		}
		gIsNetworkGame = true;
		gUIMgr->LoadMission(controlMessage->mapName);
		break;
	case eUINetControlMapName: {
		SetNetworkMap(controlMessage->text);
		EnableMultiplayerAccept();
		if (gNetMap[0] && !DoesMapExist(gNetMap)) {
			switch (gNetNetworkType) {
			case WIGNET_PIX: {
				mapReply.command = eUINetControlMapName;
				strcpy(mapReply.text, "");
				SetNetworkMap("");
				s4 group = GetPlayerGroupID(gWigNet->GetMemberName());
				gWigNet->DestroyMemberList();
				for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
					if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&mapReply, member->fID);
				}
				break;
			}
			case WIGNET_MODEM: case WIGNET_SERIAL:
				mapReply.command = eUINetControlMapName;
				strcpy(mapReply.text, "");
				SetNetworkMap("");
				SendUINetControlMessage(&mapReply, 0);
				break;
			case WIGNET_INET:
				SetNetworkMap("");
				SendGameOptions("HOST_INFO", NULL);
				break;
			}
		}
		CTextBox *text = gUIMgr->FindTextBox("chosenMap", NULL);
		if (text) text->SetfText(gNetMapDesc);
		refresh = true;
		break;
	}
	case eUINetControlPlayerSide:
		refresh = true;
		if (!IsPlayerHost(gWigNet->GetMemberName())) EnableMultiplayerAccept();
		else DisableMultiplayerStart();
		break;
	case eUINetControlPlayerHandicap:
		refresh = true;
		if (!IsPlayerHost(gWigNet->GetMemberName())) EnableMultiplayerAccept();
		break;
	case eUINetControlCyclePlayerHandicap:
		CycleNetPlayerHandicap();
		refresh = true;
		EnableMultiplayerAccept();
		break;
	case eUINetControlAcceptSettings:
		if (GetPlayerGroupID(gWigNet->GetMemberName()) && IsPlayerHost(gWigNet->GetMemberName())) {
			/// #BUG Repeated and disagreeing replies count towards the number needed to start.
			gUISettingsAcceptCount++;
			s4 groupMemberCount = 0;
			s4 group = GetPlayerGroupID(gWigNet->GetMemberName());
			gWigNet->DestroyMemberList();
			s4 senderIndex = 0;
			for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
				if (GetPlayerGroupID(member->fName) == group) {
					if (received->senderID == member->fID) senderIndex = groupMemberCount;
					groupMemberCount++;
				}
			}
			bf agrees = true;
			if (GetIntFromLine(controlMessage->text, 0) == gNetStartingCredits &&
				GetIntFromLine(controlMessage->text, 1) == gNetAIPlayers &&
				GetIntFromLine(controlMessage->text, 2) == gNetWorms &&
				GetIntFromLine(controlMessage->text, 3) == gNetCrates &&
				GetIntFromLine(controlMessage->text, 4) == gNetUnitCount &&
				GetIntFromLine(controlMessage->text, 5) == gNetTechLevel) {
				/// #BUG A map name of 20 bytes or more overruns the local copy.
				GetStringFromLine(controlMessage->text, 6, map);
				if (strcmpi(map, gNetMap)) agrees = false;
			} else agrees = false;
			if (agrees) {
				// FORCED: if (gUISettingsAcceptCount == groupMemberCount - 1)
				if ((*(u4 *)&gUISettingsAcceptCount & 0xFF) == groupMemberCount - 1) EnableMultiplayerStart();
				reply.command = eUINetControlSettingsReply;
				reply.flag = true;
				/// #BUG If the sender is missing from the group, the first member is marked ready.
				gINetAcceptedStatus.users[senderIndex] = 1;
				SendUINetControlMessage(&reply, received->senderID);
			} else {
				reply.command = eUINetControlSettingsReply;
				reply.flag = false;
				sprintf(reply.text, "%d %d %d %d %d %d %d %s", kUINetControlVersion, gNetStartingCredits, gNetAIPlayers,
					gNetWorms, gNetCrates, gNetUnitCount, gNetTechLevel, gNetMap);
				SendUINetControlMessage(&reply, received->senderID);
			}
			refresh = true;
		}
		break;
	case eUINetControlSettingsReply:
		if (GetPlayerGroupID(gWigNet->GetMemberName()) && !IsPlayerHost(gWigNet->GetMemberName())) {
			if (controlMessage->flag) {
				DisableMultiplayerAccept();
				mapReply.command = eUINetControlDisableStart;
				mapReply.flag = true;
				SendUINetControlMessage(&mapReply, 0);
				s4 ownIndex = -1;
				u4 count = 0;
				s4 group = GetPlayerGroupID(gWigNet->GetMemberName());
				gWigNet->DestroyMemberList();
				for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
					if (GetPlayerGroupID(member->fName) == group) {
						if (!strcmp(gNetPlayerName, GetPlayerNameSuffix(member->fName))) ownIndex = count;
						count++;
					}
				}
				if (ownIndex >= 0) gINetAcceptedStatus.users[ownIndex] = 1;
			} else {
				if (GetIntFromLine(controlMessage->text, 0) != kUINetControlVersion) {
					DisplayNetMessage(GetTextString(GetTextID("WrongNetworkVersion"), true));
					gUIMgr->BreakFromSession();
					DestroyWigNet(false);
					CreateWigNet();
					if (gNetNetworkType == WIGNET_SERIAL) gUIMgr->QueueMenu(eUICommandBackToAndJumpTo, "CONNECTION_TYPE", "WRONG_VERSION");
					else if (gNetNetworkType == WIGNET_MODEM) gUIMgr->QueueMenu(eUICommandBackToAndJumpTo, "MULTIPLAYERTYPE", "WRONG_VERSION");
				}
				/// #BUG A version mismatch disconnects the session but still lets the reply change the game settings.
				gNetStartingCredits = GetIntFromLine(controlMessage->text, 1);
				gNetAIPlayers = GetIntFromLine(controlMessage->text, 2);
				gNetWorms = GetIntFromLine(controlMessage->text, 3);
				HandleWormToggle();
				gNetCrates = GetIntFromLine(controlMessage->text, 4);
				HandleCrateToggle();
				gNetUnitCount = GetIntFromLine(controlMessage->text, 5);
				gNetTechLevel = GetIntFromLine(controlMessage->text, 6);
				GetStringFromLine(controlMessage->text, 7, gNetMap);
				SetNetworkMap(gNetMap);
				EnableMultiplayerAccept();
			}
			refresh = true;
		}
		break;
	case eUINetControlDisableStart: {
		if (IsPlayerHost(gWigNet->GetMemberName())) break;
		s4 group = GetPlayerGroupID(gWigNet->GetMemberName());
		bf found = false;
		gWigNet->DestroyMemberList();
		for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
			if (received->senderID == member->fID && GetPlayerGroupID(member->fName) == group) found = true;
		}
		if (!found) break;
		if (!controlMessage->flag) {
			gUISettingsAcceptCount = 0;
			memset(&gINetAcceptedStatus, 0, sizeof(gINetAcceptedStatus));
			EnableMultiplayerAccept();
		} else {
			s4 senderIndex = -1;
			s4 count = 0;
			s4 currentGroup = GetPlayerGroupID(gWigNet->GetMemberName());
			gWigNet->DestroyMemberList();
			for (TWignetMember *sender = gWigNet->GetMemberList(NULL); sender; sender = sender->fNext) {
				if (GetPlayerGroupID(sender->fName) == currentGroup) {
					if (received->senderID == sender->fID) senderIndex = count;
					count++;
				}
			}
			if (senderIndex >= 0) gINetAcceptedStatus.users[senderIndex] = 1;
		}
	}
	case eUINetControlSearching: case eUINetControlHosting: case eUINetControlPlayerName: case eUINetControlPlayerColour:
		refresh = true;
		break;
	case eUINetControlTechLevel:
		if (GetPlayerGroupID(gWigNet->GetMemberName())) {
			refresh = true;
			gLastDirectPlayPlayerID = received->senderID;
			gNetTechLevel = controlMessage->byteValue;
			EnableMultiplayerAccept();
		}
		break;
	case eUINetControlUnitCount:
		if (GetPlayerGroupID(gWigNet->GetMemberName())) {
			refresh = true;
			gLastDirectPlayPlayerID = received->senderID;
			gNetUnitCount = controlMessage->byteValue;
			EnableMultiplayerAccept();
		}
		break;
	case eUINetControlStartingCredits:
		if (GetPlayerGroupID(gWigNet->GetMemberName())) {
			refresh = true;
			gLastDirectPlayPlayerID = received->senderID;
			gNetStartingCredits = controlMessage->wordValue;
			EnableMultiplayerAccept();
		}
		break;
	case eUINetControlAIPlayers:
		if (GetPlayerGroupID(gWigNet->GetMemberName())) {
			refresh = true;
			gLastDirectPlayPlayerID = received->senderID;
			s4 group = GetPlayerGroupID(gWigNet->GetMemberName());
			u4 count = 0;
			gWigNet->DestroyMemberList();
			for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
				if (GetPlayerGroupID(member->fName) == group) count++;
			}
			if (controlMessage->byteValue + count > kMaxGamePlayers) DebugFatal("euimAIPlayers", "Human+AIplayers greater than 6! Error.");
			gNetAIPlayers = controlMessage->byteValue;
			EnableMultiplayerAccept();
		}
		break;
	case eUINetControlCrates:
		if (GetPlayerGroupID(gWigNet->GetMemberName())) {
			refresh = true;
			gLastDirectPlayPlayerID = received->senderID;
			gNetCrates = controlMessage->flag;
			HandleCrateToggle();
			EnableMultiplayerAccept();
		}
		break;
	case eUINetControlWorms:
		if (GetPlayerGroupID(gWigNet->GetMemberName())) {
			refresh = true;
			gLastDirectPlayPlayerID = received->senderID;
			gNetWorms = controlMessage->byteValue;
			HandleWormToggle();
			EnableMultiplayerAccept();
		}
		break;
	case eUINetControlChatMessage:
		refresh = true;
		strcpy(gNetMessageString, controlMessage->text);
		break;
	}
	if (refresh) gUIMgr->RefreshObjects(1);
}

// 0x0048FE30
void SetRepeatTrack(bf value)
{
	gRepeatTrack = value;
}

// 0x0048FE40
void SetTournamentGame(bf tournamentEnabled)
{
	CValueBar *bar;

	gTournamentGame = tournamentEnabled;
	if (tournamentEnabled) {
		bar = gUIMgr->FindValueBar("players", NULL);
		if (bar) {
			bar->SetUpperLimit(kTournamentPlayers);
		}
		gMaxPlayers = kTournamentPlayers;
	} else {
		bar = gUIMgr->FindValueBar("players", NULL);
		if (bar) {
			bar->SetUpperLimit(kINetPlayerSlots);
		}
	}
	CTextBox *text = gUIMgr->FindTextBox("tn", NULL);
	if (text) {
		if (gTournamentGame) {
			text->SetfText(GetTextString(GetTextID("TournamentGame"), true));
		} else text->SetfText(GetTextString(GetTextID("FriendlyGame"), true));
	}
}

// 0x00490050
void RefreshNetworkUI(void)
{
	gUIMgr->RefreshObjects(1);
}

// 0x00490060
void SetNetSerialComPort(u1 unused)
{
	CListBox *list = gUIMgr->FindListBox("ports", NULL);
	if (list) {
		s4 port = list->GetEntryData(list->GetfSelectedEntry() - 1);
		ch buffer[12];
		sprintf(buffer, "%d", port);
		if (gWigNet->TestPort(buffer)) gNetSerialComPort = port;
	}
}

// 0x004900D0
void SetNetUnitCount(u1 value)
{
	if ((gGameType != GameTypeInternet || gInternetSettingsWritable) && gNetUnitCount != value) {
		gNetUnitCount = value;
	}
}

// 0x00490100
void SetNetTechLevel(u1 value)
{
	if ((gGameType != GameTypeInternet || gInternetSettingsWritable) && gNetTechLevel != value) {
		gNetTechLevel = value;
	}
}

// 0x00490130
void SetNetAIPlayers(u1 value)
{
	if (gGameType == GameTypeInternet && gTournamentGame) {
		DisplayInternetMessage(GetTextString(GetTextID("CantChangeAI"), true), false);
		return;
	}
	if ((gGameType != GameTypeInternet || gInternetSettingsWritable) && gNetAIPlayers != value) gNetAIPlayers = value;
}

// 0x00490190
void SetNetWorms(u1 value)
{
	if ((gGameType != GameTypeInternet || gInternetSettingsWritable) && gNetWorms != value) {
		gNetWorms = value;
		HandleWormToggle();
	}
}

// 0x004901C0
void SetNetStartingCredits(u2 value)
{
	if ((gGameType != GameTypeInternet || gInternetSettingsWritable) && gNetStartingCredits != value) {
		gNetStartingCredits = value;
	}
}

// 0x004901F0
void SetNetMap(const ch *value)
{
	if (gGameType != GameTypeInternet || gInternetSettingsWritable) {
		if (strcmpi(gNetMap, value)) strcpy(gNetMap, value);
	}
}

// 0x00490240
void SetNetCrates(bf value)
{
	if ((gGameType != GameTypeInternet || gInternetSettingsWritable) && gNetCrates != value) {
		gNetCrates = value;
		HandleCrateToggle();
	}
}

// 0x00490270
void SetNetPlayerName(const ch *value)
{
	strcpy(gNetPlayerName, value);
	if (gIsNetworkGame) {
		ch name[100];
		strcpy(name, gWigNet->GetMemberName());
		name[kMemberPrefixLength] = 0;
		strcat(name, gNetPlayerName);
		gWigNet->ChangeMemberName(name, true);
	}
}

// 0x00490320
void SetNetPlayerSide(u1 value)
{
	if (gNetPlayerSide == value) return;
	gNetPlayerSideCopy = gNetPlayerSide;
	gNetPlayerSide = value;
	if (gINetScreenUpdateEnabled) {
		gUIMgr->JoinSessionDbl(NULL, "PlayerSide", NULL);
		if (gINetChannelViewLevel == eINetChannelViewClientGame) gNetPlayerSide = gNetPlayerSideCopy;
	} else if (gIsNetworkGame) {
		ch name[100];
		TUINetControlMessage message;
		strcpy(name, gWigNet->GetMemberName());
		switch (value) {
		case eSideHouseAtreides: name[0] = 'A'; break;
		case eSideHouseHarkonnen: name[0] = 'H'; break;
		case eSideHouseOrdos: name[0] = 'O'; break;
		default: DebugFatal("SetgNetPlayerSide()", "Invalid house %d for side %d", value, gSideId); break;
		}
		gWigNet->ChangeMemberName(name, true);
		if (IsCurrentlyShown("HOST_MP2") || IsCurrentlyShown("JOIN_MP2")) {
			message.command = eUINetControlPlayerSide;
			message.byteValue = gNetPlayerSide;
			s4 group = GetPlayerGroupID(gWigNet->GetMemberName());
			gWigNet->DestroyMemberList();
			for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
				if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
			}
			if (IsPlayerHost(gWigNet->GetMemberName())) DisableMultiplayerStart();
			else {
				EnableMultiplayerAccept();
				CGroupBox *box = gUIMgr->FindGroupBox("sidelogo", gUIMgr->FindMenu("JOIN_MP2"));
				if (box) {
					gUIMgr->LoadGfxIfValueU1Is(box, "atlogo", "gNetPlayerSide", "0");
					gUIMgr->LoadGfxIfValueU1Is(box, "hklogo", "gNetPlayerSide", "1");
					gUIMgr->LoadGfxIfValueU1Is(box, "orlogo", "gNetPlayerSide", "2");
				}
			}
		}
	}
}

// 0x00490560
void SetNetPlayerColour(u1 value)
{
	ch buffer[20];
	ch name[100];
	if (gNetPlayerColour != value) {
		if (gINetScreenUpdateEnabled) {
			if (gINetChannelViewLevel == eINetChannelViewHostGame) {
				s4 colour = GetColourID("NetColour0");
				CListBox *list = gUIMgr->FindListBox("playerList", NULL);
				if (list) {
					bf available = true;
					for (u2 entry = 0; entry < list->GetfEntryCount(); entry++) {
						if (list->GetEntryColour(entry) - colour == value) {
							available = false;
							break;
						}
					}
					if (available) {
						gNetPlayerColour = value;
						gUIMgr->JoinSessionDbl(NULL, "PlayerColour", NULL);
					}
				}
			} else if (gINetChannelViewLevel == eINetChannelViewClientGame) {
				s4 colour = GetColourID("NetColour0");
				CListBox *list = gUIMgr->FindListBox("playerList", NULL);
				if (list) {
					bf available = true;
					for (u2 entry = 0; entry < list->GetfEntryCount(); entry++) {
						if (list->GetEntryColour(entry) - colour == value) {
							available = false;
							break;
						}
					}
					if (available) {
						gNetPlayerColour = value;
						gUIMgr->JoinSessionDbl(NULL, "WantColour", NULL);
					}
				}
			}
		} else if (gIsNetworkGame) {
			if (!IsCurrentlyShown("HOST_MP2")) IsCurrentlyShown("JOIN_MP2");
			if (GetColourSelected(GetPlayerGroupID(gWigNet->GetMemberName()), value) == value || IsCurrentlyShown("IPXLOBBY")) {
				gNetPlayerColour = value;
			}
			UpdateNetPlayerColourCheckboxes();
			strcpy(name, gWigNet->GetMemberName());
			switch (gNetPlayerColour) {
			case 0: name[1] = '0'; break;
			case 1: name[1] = '1'; break;
			case 2: name[1] = '2'; break;
			case 3: name[1] = '3'; break;
			case 4: name[1] = '4'; break;
			case 5: name[1] = '5'; break;
			case 6: name[1] = '6'; break;
			case 7: name[1] = '7'; break;
			}
			gWigNet->ChangeMemberName(name, true);
		} else gNetPlayerColour = value;
	}
	if ((gGameType == GameTypeSkirmish || gGameType == GameTypeSerial || gGameType == GameTypeModem || gGameType == GameTypeNetwork) && gUIMgr->FindEditBox("nameEdit", NULL)) {
		sprintf(buffer, "NetColour%d", gNetPlayerColour);
	}
}

// 0x00490830
void SetNetPlayerHandicap(u1 value)
{
	if (gNetPlayerHandicap != value) {
		gNetPlayerHandicap = value;
		if (gINetScreenUpdateEnabled) {
			gUIMgr->JoinSessionDbl(NULL, "PlayerHandicap", NULL);
		} else if (gIsNetworkGame) {
			ch name[100];
			strcpy(name, gWigNet->GetMemberName());
			switch (value) {
			case 0: name[kMemberHandicapOffset] = '0'; break;
			case 1: name[kMemberHandicapOffset] = '1'; break;
			case 2: name[kMemberHandicapOffset] = '2'; break;
			case 3: name[kMemberHandicapOffset] = '3'; break;
			case 4: name[kMemberHandicapOffset] = '4'; break;
			case 5: name[kMemberHandicapOffset] = '5'; break;
			case 6: name[kMemberHandicapOffset] = '6'; break;
			case 7: name[kMemberHandicapOffset] = '7'; break;
			}
			gWigNet->ChangeMemberName(name, true);
		}
	}
}

// 0x00490930
void SetLoginName(const ch *value)
{
	strcpy(gLoginName, value);
	if (gINetNickRecords[gINetNickIndex - 1].enabled && strcmp(gLoginName, gINetNickRecords[gINetNickIndex - 1].nick)) {
		SetPassword("");
		CEditBox *edit = gUIMgr->FindEditBox("idPassword", NULL);
		if (edit) edit->SetText("");
		gINetNickRecords[gINetNickIndex - 1].enabled = false;
	}
}

// 0x00490A60
void SetPassword(const ch *value)
{
	strcpy(gPassword, value);
	if (gINetNickRecords[gINetNickIndex - 1].enabled && strcmp(gPassword, gINetNickRecords[gINetNickIndex - 1].password)) {
		if (gINetNickRecords[gINetNickIndex - 1].mangled) {
			strcpy(gPassword, "");
			CEditBox *edit = gUIMgr->FindEditBox("idPassword", NULL);
			if (edit) edit->SetText("");
			gPasswordPlaintext = false;
			gINetNickRecords[gINetNickIndex - 1].mangled = false;
		}
	}
}

// 0x00490BB0
void GetMapFromList(CListBox *list)
{
	CTextBox *text = FindTextbox(gInterfaceHead, "chosenMap");
	if (list->GetfSelectedEntry() > 0) {
		for (u4 i = 0; i < gTextTableCount; i++) {
			if (!strcmp(gTextTable[i]->text, list->GetEntryString(list->GetfSelectedEntry() - 1))) {
				strcpy(gNetMap, gTextTable[i]->id + 4);
				strcpy(gNetMapDesc, gTextTable[i]->text);
				if (text) text->SetfText(gNetMapDesc);
				break;
			}
		}
	} else if (list->GetfEntryCount() > 0) {
		list->HandleEntrySelection(1, false);
		list->SetFirstVisible(0);
		for (u4 i = 0; i < gTextTableCount; i++) {
			if (!strcmp(gTextTable[i]->text, list->GetEntryString(list->GetfSelectedEntry() - 1))) {
				strcpy(gNetMap, gTextTable[i]->id + 4);
				strcpy(gNetMapDesc, gTextTable[i]->text);
				if (text) text->SetfText(gNetMapDesc);
				break;
			}
		}
	} else {
		strcpy(gNetMap, "");
		strcpy(gNetMapDesc, GetTextString(GetTextID("NoMapSelected"), true));
		if (text) text->SetfText(gNetMapDesc);
	}
	TUINetControlMessage message;
	switch (gNetNetworkType) {
	case WIGNET_PIX: {
		message.command = eUINetControlMapName;
		strcpy(message.text, gNetMap);
		s4 group = GetPlayerGroupID(gWigNet->GetMemberName());
		gWigNet->DestroyMemberList();
		for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
			if (GetPlayerGroupID(member->fName) == group) SendUINetControlMessage(&message, member->fID);
		}
		break;
	}
	case WIGNET_MODEM: case WIGNET_SERIAL:
		message.command = eUINetControlMapName;
		strcpy(message.text, gNetMap);
		SendUINetControlMessage(&message, 0);
		break;
	case WIGNET_INET:
		ResetINetGameAcceptance();
		SendGameOptions("HOST_INFO", NULL);
		return;
	default:
		return;
	}
	DisableMultiplayerStart();
}

// 0x004910D0
void StaySelected(CListBox *list)
{
	if (list && list->GetfType() == CInterface::eUIWidgetListBox && !list->GetfSelectedEntry() && list->GetfEntryCount() > 0) {
		list->HandleEntrySelection(1, false);
		list->SetFirstVisible(0);
	}
}

// 0x00491200
void StaySelectedSpecial(CListBox *list)
{
	if (list && list->GetfType() == CInterface::eUIWidgetListBox && !list->GetfSelectedEntry() && list->GetfEntryCount() > 0) {
		list->HandleEntrySelection(1, false);
		list->SetFirstVisible(0);
	}
}

// 0x00491330
TImage *CreateImageFromFile(const ch *name, u1 depth)
{
	ch filename[200];
	ch fallback[200];
	if (!depth) {
		depth = (u1)gBitsPerPixel;
	}
	if (depth == 16 && gGameState != GameStateMainLoop) {
		sprintf(filename, "%s.tga", name);
		FILE *file = FileOpen(filename, "r", NULL);
		if (file) {
			FileClose(file);
			return CreateTImageWithTGA(filename, gPixelFormat, 0, 0, 0, 0);
		}
		sprintf(filename, "%s.bmp", name);
		file = FileOpen(filename, "r", NULL);
		if (file) {
			FileClose(file);
			return CreateSurfaceWithBMP(filename, 8, gPixelFormat, 0, 0, 0, 0, true, false, true);
		}
		sprintf(fallback, "UI_gfx\\%s", "error");
		sprintf(filename, "%s.bmp", fallback);
		return CreateSurfaceWithBMP(filename, 8, gPixelFormat, 0, 0, 0, 0, true, false, true);
	}
	sprintf(filename, "%s.bmp", name);
	return CreateSurfaceWithBMP(filename, 8, gPixelFormat, 0, 0, 0, 0, true, false, true);
}

// 0x004914A0
const ch *GetPlayerHouse(const ch *name)
{
	if (gGameState == GameStateMainLoop) return "";
	switch (*name) {
	case 'A': case 'a':
		return GetTextString(GetTextID("Atreides"), true);
	case 'H': case 'h':
		return GetTextString(GetTextID("Harkonnen"), true);
	case 'O': case 'o':
		return GetTextString(GetTextID("Ordos"), true);
	}
	DebugFatal("GetPlayerHouse()", "Unknown house id %c", *name);
	return "Error";
}

// 0x00491560
const ch *GetPlayerColour(const ch *name)
{
	if (gGameState == GameStateMainLoop) return "";
	switch (name[1]) {
	case '0': return "NetColour0";
	case '1': return "NetColour1";
	case '2': return "NetColour2";
	case '3': return "NetColour3";
	case '4': return "NetColour4";
	case '5': return "NetColour5";
	case '6': return "NetColour6";
	case '7': return "NetColour7";
	case '9': return "DarkGrey";
	default:
		DebugFatal("GetPlayerColour()", "Player colour value is out of range");
		return "Error";
	}
}

// 0x00491600
ch GetPlayerColourNumber(const ch *name)
{
	if (gGameState == GameStateMainLoop) return 0;
	ch number[2];
	number[0] = name[1];
	number[1] = 0;
	if (atoi(number) > 7 || atoi(number) < 0) {
		DebugFatal("GetPlayerColourNumber()", "number out of range. should be 0 to 7");
	}
	return (ch)atoi(number);
}

// 0x00491660
bf IsPlayerHost(const ch *name)
{
	if (gGameState == GameStateMainLoop) return false;
	switch (gNetNetworkType) {
		case WIGNET_MODEM:
		case WIGNET_SERIAL:
		case WIGNET_PIX:
			if (name[kMemberHostOffset] == 'H' || name[kMemberHostOffset] == 'h') {
				return true;
			}
			return false;
		case WIGNET_INET:
			return gWigNet->fHostSession;
		default:
			return false;
	}
}

// 0x004916B0
s4 GetPlayerGroupID(const ch *name)
{
	if (gGameState == GameStateMainLoop) return 0;
	ch number[4];
	number[0] = name[kMemberGroupOffset];
	number[1] = name[kMemberGroupOffset + 1];
	number[2] = name[kMemberGroupOffset + 2];
	number[3] = 0;
	return (u1)atoi(number);
}

// 0x004916F0
u1 GetPlayerHandicap(const ch *name)
{
	if (gGameState == GameStateMainLoop) return ePlayerHandicapNormal;
	/// #BUG The handicap digit has no terminator. Adjacent digits on the stack can change the result.
	ch number = name[kMemberHandicapOffset];
	return (u1)atoi(&number);
}

// 0x00491720
const ch *GetPlayerNameSuffix(const ch *name)
{
	return gGameState == GameStateMainLoop ? name : name + kMemberPrefixLength;
}

// 0x00491740
ch *GetMemberName(bf host, u4 groupID)
{
	ch buffer[12];
	switch (gNetPlayerSide) {
	case eSideHouseAtreides: strcpy(gUIMemberNameBuffer, "A"); break;
	case eSideHouseHarkonnen: strcpy(gUIMemberNameBuffer, "H"); break;
	case eSideHouseOrdos: strcpy(gUIMemberNameBuffer, "O"); break;
	}
	itoa(gNetPlayerColour, buffer, 10);
	strcat(gUIMemberNameBuffer, buffer);
	strcat(gUIMemberNameBuffer, host ? "H" : "C");
	itoa(groupID / 100, buffer, 10);
	strcat(gUIMemberNameBuffer, buffer);
	itoa(groupID % 100 / 10, buffer, 10);
	strcat(gUIMemberNameBuffer, buffer);
	itoa(groupID % 100 % 10, buffer, 10);
	strcat(gUIMemberNameBuffer, buffer);
	itoa(gNetPlayerHandicap, buffer, 10);
	strcat(gUIMemberNameBuffer, buffer);
	strcat(gUIMemberNameBuffer, gNetPlayerName);
	return gUIMemberNameBuffer;
}

// 0x00491990
s4 GetUniqueGroupID(void)
{
	bf used[1000];
	memset(used, 0, sizeof(used));
	gWigNet->DestroyMemberList();
	for (TWignetMember *member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
		used[GetPlayerGroupID(member->fName)] = true;
	}
	for (u4 group = 0; group < ARRAY_SIZE(used); group++) {
		if (!used[group]) return (s4)group;
	}
	DebugFatal("GetUniqueGroupID()", "No unique groups left.");
	return 0;
}

// 0x00491A10
u1 GetColourSelected(s4 groupID, u1 requested)
{
	if (!groupID) return requested;
	bf used[ARRAY_SIZE(gUINetColours)];
	memset(used, 0, sizeof(used));
	gWigNet->DestroyMemberList();
	TWignetMember *member = gWigNet->GetMemberList(NULL);
	used[kReservedPlayerColour1] = true;
	used[kReservedPlayerColour2] = true;
	while (member) {
		if (GetPlayerGroupID(member->fName) == groupID) used[(u1)GetPlayerColourNumber(member->fName)] = true;
		member = member->fNext;
	}
	if (!used[requested]) return requested;
	for (u1 colour = 0; colour < ARRAY_SIZE(used); colour++) if (!used[colour]) return colour;
	DebugFatal("GetColourSelected()", "No colour left.");
	return requested;
}

// 0x00491AE0
bf DoesSkirmishMapExist(const ch *name)
{
	ch path[200];
	_finddata_t data;
	sprintf(path, "%s%s.map", gMAPS_RES_PATH, name);
	s4 handle = _findfirst(path, &data);
	if (handle == -1) return false;
	_findclose(handle);
	return true;
}

// 0x00491B40
bf DoesMapExist(const ch *name)
{
	if (gGameType == GameTypeSkirmish) return DoesSkirmishMapExist(name);
	ch path[200];
	_finddata_t data;
	sprintf(path, "%s%s.map", gMAPS_RES_PATH, name);
	s4 handle = _findfirst(path, &data);
	if (handle == -1) return false;
	_findclose(handle);
	return true;
}

// 0x00491BC0
void SetGameBitsPerPixel(s2 value)
{
	if (gGameBitsPerPixel != value) {
		gGameBitsPerPixel = value;
		gBitsPerPixelChanged = !gBitsPerPixelChanged;
	}
}

// 0x00491BF0
u1 *GetNetColourBGR(u1 index)
{
	u2 colour = gColoursBinPalette[index][9];
	if (gPixelFormat == eImagePixelFormatRGB555) {
		gColourMaskBytes[2] = ((colour >> kImageRGB555RedShift) & kImageChannel5Mask) * (1 << kImageRGB8ToChannel5Shift);
		gColourMaskBytes[1] = ((colour >> kImageRGB555GreenShift) & kImageChannel5Mask) * (1 << kImageRGB8ToChannel5Shift);
		gColourMaskBytes[0] = (colour & kImageChannel5Mask) * (1 << kImageRGB8ToChannel5Shift);
	} else {
		gColourMaskBytes[2] = ((colour >> kImageRGB565RedShift) & kImageChannel5Mask) * (1 << kImageRGB8ToChannel5Shift);
		gColourMaskBytes[1] = ((colour >> kImageRGB565GreenUpper5Shift) & kImageChannel5Mask) * (1 << kImageRGB8ToChannel5Shift);
		gColourMaskBytes[0] = (colour & kImageChannel5Mask) * (1 << kImageRGB8ToChannel5Shift);
	}
	return gColourMaskBytes;
}

// 0x00491C60
void AlterHandicap(CListBox *list)
{
	if (list->GetfXPos() + 20 < gMousePos.x) return;
	u2 selected = list->GetfMouseEntry();
	if (!selected || list->GetfEntryCount() < selected) return;
	TUINetControlMessage message;
	bf own;
	if (IsCurrentlyShown("CLIENTMULTIPLAYER") || IsCurrentlyShown("HOSTHEADTOHEAD") ||
		IsCurrentlyShown("HOST_MP2") || IsCurrentlyShown("JOIN_MP2")) {
		message.command = eUINetControlCyclePlayerHandicap;
		s4 group = GetPlayerGroupID(gWigNet->GetMemberName());
		gWigNet->DestroyMemberList();
		TWignetMember *member;
		for (member = gWigNet->GetMemberList(NULL); member; member = member->fNext) {
			if (GetPlayerGroupID(member->fName) == group) selected--;
			if (!selected) break;
		}
		own = false;
		if (!strcmp(GetPlayerNameSuffix(member->fName), gNetPlayerName)) {
			CycleNetPlayerHandicap();
			own = true;
		}
		if (!own) SendUINetControlMessage(&message, member->fID);
	} else if (IsCurrentlyShown("CLIENTINETGAME") || IsCurrentlyShown("HOSTINETGAME")) {
		own = false;
		if (selected > gMyChannelUserCount) DebugFatal("AlterHandicap()", "User does not exist");
#if DUNE_PATCH <= 102
		if (gMyChannelUsers[selected - 1]->flags & CHAT_USER_MYSELF) {
			if (gTournamentGame) {
				DisplayInternetMessage(GetTextString(GetTextID("CantChangeHandicap"), true), false);
				return;
			}
#else
		if (gTournamentGame) {
			DisplayInternetMessage(GetTextString(GetTextID("CantChangeHandicap"), true), false);
			return;
		}
		if (gMyChannelUsers[selected - 1]->flags & CHAT_USER_MYSELF) {
#endif
			CycleNetPlayerHandicap();
			own = true;
			gINetPlayerState[selected - 1].handicap = gNetPlayerHandicap;
			list->SetfRedrawPending(1);
			ResetINetGameAcceptance();
			SendGameOptions("HOST_INFO", NULL);
		}
		if (!own && selected <= gMyChannelUserCount) {
			if (gTournamentGame) {
				DisplayInternetMessage(GetTextString(GetTextID("CantChangeHandicap"), true), true);
				return;
			}
			if (++gINetPlayerState[selected - 1].handicap > ePlayerHandicapHard) gINetPlayerState[selected - 1].handicap = ePlayerHandicapEasy;
			list->SetfRedrawPending(1);
			ResetINetGameAcceptance();
			SendGameOptions("HOST_INFO", NULL);
		}
	}
	DisableMultiplayerStart();
}

// 0x00491EF0
void CycleNetPlayerHandicap(void)
{
	if (++gNetPlayerHandicap > ePlayerHandicapHard) gNetPlayerHandicap = ePlayerHandicapEasy;
	gUIMgr->RefreshObjects(1);
	if (IsCurrentlyShown("CLIENTMULTIPLAYER") || IsCurrentlyShown("HOSTHEADTOHEAD") || IsCurrentlyShown("HOST_MP2") || IsCurrentlyShown("JOIN_MP2")) {
		const ch *name = gWigNet->GetMemberName();
		gWigNet->ChangeMemberName(GetMemberName(IsPlayerHost(name), GetPlayerGroupID(name)), true);
		TUINetControlMessage message;
		message.command = eUINetControlPlayerHandicap;
		message.byteValue = gNetPlayerHandicap;
		SendUINetControlMessage(&message, 0);
	} else if (IsCurrentlyShown("CLIENTINETGAME") || IsCurrentlyShown("HOSTINETGAME")) SendGameOptions("HOST_INFO", NULL);
}

// 0x00492000
bf IsWindowsNTMachine(void)
{
	OSVERSIONINFO version;
	version.dwOSVersionInfoSize = sizeof(version);
	if (!GetVersionEx(&version)) DebugFatal("IsWindowsNTMachine()", "GetVersionEx(..) error");
	if (version.dwPlatformId == VER_PLATFORM_WIN32_NT && version.dwMajorVersion >= 5) return false;
	return version.dwPlatformId == VER_PLATFORM_WIN32_NT;
}

// 0x00492060
void GetComPorts(CListBox *list)
{
	if (list->GetfType() == CInterface::eUIWidgetListBox) {
		ch port[2];
		ch text[100];
		bf found = false;
		for (u1 number = 1; number <= 4; number++) {
			itoa(number, port, 10);
			if (gWigNet->TestPort(port)) {
				if (!found) {
					gNetSerialComPort = number;
					found = true;
				}
				sprintf(text, "%s %d", GetTextString(GetTextID("ComPort"), true), number);
				list->AddEntry(text, list->GetfColour(), number);
			}
		}
	}
}

// 0x00492110
void DisableMultiplayerStart(void)
{
	if (gGameState != GameStateMainLoop && GetPlayerGroupID(gWigNet->GetMemberName()) > 0 && (IsCurrentlyShown("HOSTHEADTOHEAD") || IsCurrentlyShown("HOST_MP2"))) {
		gUISettingsAcceptCount = 0;
		memset(&gINetAcceptedStatus, 0, sizeof(gINetAcceptedStatus));
		TUINetControlMessage message;
		message.command = eUINetControlDisableStart;
		message.flag = false;
		SendUINetControlMessage(&message, 0);
		CListBox *list = gUIMgr->FindListBox("playerList", NULL);
		if (list) list->SetfRedrawPending(1);
		CButton *button = gUIMgr->FindButton("start", NULL);
		if (button) {
			button->ChangefUpImage("rb4_dis");
			button->ChangefDownImage("rb4_dis");
			button->SetFontColours(GetColourID("JRubberTextDn"), GetColourID("JRubberTextDn"));
			button->ClearCommands();
			button->AddCommand(eUICommandDisplayNetMessage, "CannotStartGame", "", "");
		}
	}
}

// 0x00492310
void DisableMultiplayerAccept(void)
{
	if (gGameState != GameStateMainLoop && (u4)GetPlayerGroupID(gWigNet->GetMemberName()) > 0 && (IsCurrentlyShown("CLIENTMULTIPLAYER") || IsCurrentlyShown("JOIN_MP2"))) {
		gUISettingsAcceptCount = 0;
		CButton *button = gUIMgr->FindButton("accept", NULL);
		if (button) {
			button->ChangefUpImage("rb4_dis");
			button->ChangefDownImage("rb4_dis");
			button->SetFontColours(GetColourID("JRubberTextDn"), GetColourID("JRubberTextDn"));
			button->ClearCommands();
		}
	}
}

// 0x00492400
void EnableMultiplayerStart(void)
{
	if (gGameState != GameStateMainLoop && (u4)GetPlayerGroupID(gWigNet->GetMemberName()) > 0 && (IsCurrentlyShown("HOSTHEADTOHEAD") || IsCurrentlyShown("HOST_MP2"))) {
		gUISettingsAcceptCount = 0;
		CButton *button = gUIMgr->FindButton("start", NULL);
		if (button) {
			button->ChangefUpImage("rbut4_up");
			button->ChangefDownImage("rbut4_dn");
			button->SetFontColours(GetColourID("JRubberText"), GetColourID("JRubberTextDn"));
			button->ClearCommands();
			button->AddCommand(eUICommandStartGame, "mapList", "", "");
		}
	}
}

// 0x004925A0
void EnableMultiplayerAccept(void)
{
	if (gGameState != GameStateMainLoop && (u4)GetPlayerGroupID(gWigNet->GetMemberName()) > 0 && (IsCurrentlyShown("CLIENTMULTIPLAYER")
		|| IsCurrentlyShown("JOIN_MP2"))) {
		gUISettingsAcceptCount = 0;
		memset(&gINetAcceptedStatus, 0, sizeof(gINetAcceptedStatus));
		CButton *button = gUIMgr->FindButton("accept", NULL);
		if (button) {
			button->ChangefUpImage("rbut4_up");
			button->ChangefDownImage("rbut4_dn");
			button->SetFontColours(GetColourID("JRubberText"), GetColourID("JRubberTextDn"));

			button->ClearCommands();
			button->AddCommand(eUICommandSendUIMsgToAll, "AcceptSettings", "", "");
		}
	}
}

// 0x00492750
bf DoesSaveSlotZeroExist(void)
{
	ch buffer[200];
	sprintf(buffer, "GameSave\\S%d.SAV", 0);
	if (gGameType == GameTypeSkirmish) sprintf(buffer, "GameSave\\P%d.SAV", 0);
	FILE *file = FileOpen(buffer, "r", "");
	if (file) {
		FileClose(file);
		return true;
	}
	return false;
}

// 0x004927C0
BOOL CreateControlProcess(const ch *name)
{
	PROCESS_INFORMATION process;
	STARTUPINFOA startup;
	ch command[256];
	wsprintfA(command, "control.exe %s", name);
	memset(&startup, 0, sizeof(startup));
	memset(&process, 0, sizeof(process));
	startup.wShowWindow = SW_SHOWNORMAL;
	startup.dwFlags = STARTF_USESHOWWINDOW;
	return CreateProcessA(NULL, command, NULL, NULL, FALSE, CREATE_DEFAULT_ERROR_MODE, NULL, NULL, &startup, &process);
}

// 0x00492840
void RetryCDInDrive(void)
{
	if (CheckCD(false)) gUIMgr->QueueMenu(eUICommandBackMenu, "", NULL);
}

// 0x00492870
void NoCDSoQuit(void)
{
	gGameState = GameStateQuit;
}

// 0x00492880
void DisplayNetMessage(const ch *message)
{
	CListBox *list;
	if (gUIMgr->FindMenu("HOST_MP2")) list = gUIMgr->FindListBox("responseList", gUIMgr->FindMenu("HOST_MP2"));
	else if (gUIMgr->FindMenu("JOIN_MP2")) list = gUIMgr->FindListBox("responseList", gUIMgr->FindMenu("JOIN_MP2"));
	else if (gUIMgr->FindMenu("HOSTHEADTOHEAD")) list = gUIMgr->FindListBox("responseList", gUIMgr->FindMenu("HOSTHEADTOHEAD"));
	else if (gUIMgr->FindMenu("CLIENTMULTIPLAYER")) list = gUIMgr->FindListBox("responseList", gUIMgr->FindMenu("CLIENTMULTIPLAYER"));
	else if (gUIMgr->FindMenu("IPXLOBBY")) list = gUIMgr->FindListBox("responseList", gUIMgr->FindMenu("IPXLOBBY"));
	else return;
	if (!list) return;
	list->SetEntry(message, 0, 0);
	list->SetFirstVisible(list->GetfEntryCount());
}

// 0x00492A70
void CallBack(bf all)
{
	WindowsMessageLoop();
	BlitImageWhereMouseWas(gBackBuf);
	gUIMgr->DoUI(gBackBuf, all);
	if (gSampleMgr) {
		SoundLoop();
		gSampleMgr->StreamLoop();
	}
	if (!gUIMovieFullscreenRedraw) BlitMouse(gBackBuf, GetMouseState());
	if (gFullscreen && gUseBackbuffer) {
		if (!gUIMovieFullscreenRedraw) {
			BlitDirectDrawSurface(gBackBufferSurface, gDrawingOffsetY, gBackBuf, 0);
			if (PrimaryVideoSurface->Flip(NULL, DDFLIP_WAIT)) PrimaryVideoSurface->Restore();
		} else gUIMovieFullscreenRedraw = false;
	} else if (!gUIMovieFullscreenRedraw) {
		BlitDirectDrawSurface(PrimaryVideoSurface, gDrawingOffsetY, gBackBuf, 0);
	} else gUIMovieFullscreenRedraw = false;
}

// 0x00492B60
void UpdateNetPlayerColourCheckboxes(void)
{
	CInterface *menu = NULL;
	switch (gGameType) {
	case GameTypeInternet:
		menu = gUIMgr->FindMenu("HOSTINETGAME");
		if (!menu) menu = gUIMgr->FindMenu("CLIENTINETGAME");
		break;
	case GameTypeSerial:
	case GameTypeModem:
		menu = gUIMgr->FindMenu("HOST_MP2");
		if (!menu) menu = gUIMgr->FindMenu("JOIN_MP2");
		break;
	case GameTypeNetwork:
		menu = gUIMgr->FindMenu("IPXLOBBY");
		break;
	}
	if (menu) {
		u1 colour = 0;
		for (u1 i = 0; i < ARRAY_SIZE(menu->fCheckBoxes); i++) {
			if (menu->fCheckBoxes[i] && !strncmp("colour", menu->fCheckBoxes[i]->GetfUniqueName(), 6)) {
				if (colour == 4) colour = 5;
				menu->fCheckBoxes[i]->SetfCheckedState(gNetPlayerColour == colour);
				colour++;
			}
		}
	}
}

// 0x00492C40
bf CheckForCD(CUIObject *object, bf quit)
{
	if (gForceNoCD || !gUIMgr) {
		if (object && object->GetfType() == CInterface::eUIWidgetMovie) static_cast<CMovie *>(object)->SetfCDReady(false);
		return true;
	}
	u1 pending[0xBC];
	memcpy(pending, &gUIMgr->fPendingCommand, sizeof(pending));
	if (!gBackBuf) gBackBuf = CreateTImage(gScreenClipWidth, gScreenClipHeight, gBitsPerPixel, "CheckForCD::BACKBUF");
	if (CheckCD(false)) return true;
	gCDState = false;
	bf found = false;
	gUIMgr->QueueMenu(eUICommandJumpToMenu, "INSERT_CD", NULL);
	gUIMgr->DoPendingMenu();
	bf sound = gSoundOn;
	gSoundOn = false;
	DWORD tick = GetTickCount();
	while (!found && !gCDState && gGameState != GameStateQuit) {
		if (gGameState == GameStateMainLoop) GameCallback(true);
		else CallBack(true);
		if (!found) {
			if (abs(tick - GetTickCount()) > 2000) {
				tick = GetTickCount();
				if (CheckCD(false)) {
					gUIMgr->QueueMenu(eUICommandBackMenu, "", NULL);
					found = true;
				}
			}
		} else {
			if (!IsCurrentlyShown("INSERT_CD")) {
				found = true;
			}
		}
	}
	gUIMgr->DoPendingMenu();
	gSoundOn = sound;
	memcpy(&gUIMgr->fPendingCommand, pending, sizeof(pending));
	if (gGameState == GameStateQuit) return false;
	if (CheckCD(false) || gCDState) return true;
	if (quit) gGameState = GameStateQuit;
	return false;
}

// 0x00492E20
void LeftGame(void)
{
	if (gIsNetworkGame) {
		strcpy(gNetMessageString, "\254PlayerRetired");
		gUIMgr->SendInGameMsgTo(0);
		GenerateSurrenderOrder(false);
#if DUNE_PATCH <= 102
		if (gGameType == GameTypeInternet && gTournamentGame && gGameEndState != eMainGameEndUnset) {
#else
		if (gGameType == GameTypeInternet && gGameEndState == eMainGameEndUnset) {
#endif
			gGameEndState = eMainGameEndLocalSurrender;
			gGameEndTime = GetTickCount();
		} else if (gGameState == GameStateSave || gGameState == GameStateLoad) {
			gGameStateIsSaveOrLoad = true;
		}
	}
}

// 0x00492EB0
void AbortGame(void)
{
	if (gIsNetworkGame) {
		strcpy(gNetMessageString, "\254PlayerLeft");
		gUIMgr->SendInGameMsgTo(0);
		GenerateSurrenderOrder(true);
#if DUNE_PATCH <= 102
		if (gGameType == GameTypeInternet && gTournamentGame && gGameEndState != eMainGameEndUnset) {
#else
		if (gGameType == GameTypeInternet && gGameEndState == eMainGameEndUnset) {
#endif
			gGameEndState = eMainGameEndLocalSurrender;
			gGameEndTime = GetTickCount();
		}
	}
}

// 0x00492F30
bf IsEditBoxEmpty(const ch *name)
{
	CEditBox *edit = gUIMgr->FindEditBox(name, NULL);
	if (!edit || !strlen(edit->GetfText())) {
		return true;
	}
	return false;
}

// 0x00492F70
void ForceButtonDown(const ch *name)
{
	CButton *button = gUIMgr->FindButton(name, NULL);
	if (button) button->ForceDown();
}

// 0x00492F90
void SetCallerID(bf value)
{
	if (!gCallerIDModem) DebugFatal("SetCallerID", "CallerID Modem does not exist");
	gCallerIDOn = value;
	HKEY key = NULL;
	if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "System\\CurrentControlSet\\Services\\Class\\Modem\\0000\\EnableCallerID", 0, (KEY_QUERY_VALUE | KEY_SET_VALUE), &key)) {
		gCallerIDModem = false;
		gUICallerIDUnknown00797B78 = 0;
		return;
	}
	/// #BUG The enabled command loses its final '>' and neither string includes its terminator.
	if (gCallerIDOn) RegSetValueExA(key, "1", 0, REG_SZ, (const BYTE *)"at#cid=1<cr>", 11);
	else RegSetValueExA(key, "1", 0, REG_SZ, (const BYTE *)"at#cid=<cr>", 11);
	RegCloseKey(key);
}

// 0x00493050
void SetNetworkMap(const ch *name)
{
	ch buffer[60];
	strcpy(gNetMap, name);
	if (!strcmp(gNetMap, "")) {
		strcpy(gNetMapDesc, GetTextString(GetTextID("NoMapSelected"), true));
		return;
	}
	sprintf(buffer, "map_%s", gNetMap);
	if (GetTextID(buffer)) {
		strcpy(gNetMapDesc, GetTextString(GetTextID(buffer), true));
		return;
	}
	strcpy(gNetMap, "");
	strcpy(gNetMapDesc, GetTextString(GetTextID("NoMapSelected"), true));
}

// 0x00493190
void WigNetError(void)
{
	if (gGameState == GameStateMainLoop) gGameState = GameStateBriefing;
	gUIMgr->QueueMenu(eUICommandQuitAndJumpToMenu, "MAINMENU", NULL);
}

// 0x004931C0
void HandleCrateToggle(void)
{
	CInterface *menu;
	if (!(menu = gUIMgr->FindMenu("SKIRMISH")) && !(menu = gUIMgr->FindMenu("HOSTHEADTOHEAD")) &&
		!(menu = gUIMgr->FindMenu("CLIENTMULTIPLAYER")) && !(menu = gUIMgr->FindMenu("HOST_MP2")) &&
		!(menu = gUIMgr->FindMenu("JOIN_MP2")) && !(menu = gUIMgr->FindMenu("HOSTINETGAME"))) {
		menu = gUIMgr->FindMenu("CLIENTINETGAME");
	}
	CTextBox *text = gUIMgr->FindTextBox("crates", menu);
	if (!text) return;
	if (gNetCrates) {
		text->SetfText(GetTextString(GetTextID("CratesOn"), true));
	} else text->SetfText(GetTextString(GetTextID("CratesOff"), true));
}

// 0x00493350
void HandleWormToggle(void)
{
	CInterface *menu;
	if (!(menu = gUIMgr->FindMenu("SKIRMISH")) && !(menu = gUIMgr->FindMenu("HOSTHEADTOHEAD")) &&
		!(menu = gUIMgr->FindMenu("CLIENTMULTIPLAYER")) && !(menu = gUIMgr->FindMenu("HOST_MP2")) &&
		!(menu = gUIMgr->FindMenu("JOIN_MP2")) && !(menu = gUIMgr->FindMenu("HOSTINETGAME"))) {
		menu = gUIMgr->FindMenu("CLIENTINETGAME");
	}
	CTextBox *text = gUIMgr->FindTextBox("worms", menu);
	if (!text) return;
	switch (gNetWorms) {
	case eNetWormOff:
		text->SetfText(GetTextString(GetTextID("WormsOff"), true));
		break;
	case eNetWormLow:
		text->SetfText(GetTextString(GetTextID("WormsLow"), true));
		break;
	case eNetWormMedium:
		text->SetfText(GetTextString(GetTextID("WormsMedium"), true));
		break;
	case eNetWormHigh:
		text->SetfText(GetTextString(GetTextID("WormsHigh"), true));
		break;
	}
}
