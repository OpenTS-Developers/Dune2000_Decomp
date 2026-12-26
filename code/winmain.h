/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_WINMAIN_H
#define DUNE_WINMAIN_H

#include "always.h"

#include <ddraw.h>

class GraphicBufferClass;
class Wignet;

#define kVirtualKeyCount 256
#define kWindowStatisticsTimerIntervalMs 1000
#define kWindowStatisticsTimerID 1

enum eFailureMessageID {
	eFailureMessageInsufficientDesktopBitDepth = 0,
	eFailureMessageUnsupportedDisplayMode = 1,
	eFailureMessageInsufficientMemory = 2,
	eFailureMessageFilePrefix = 3,
	eFailureMessageFileTitle = 4
};

enum ePrimarySurfaceFlag {
	PRIMARYSURFACEFLAGS_INITIALIZED = 0x1
};

extern s4 gPixelFormat;
extern bf gForce16Bit;
extern bf gForce8Bit;
extern bf gForce480;
extern bf gMoviesOn;
extern bf gUseBackbuffer;
extern bf gLowerHandleGameWindowFound;
extern HWND gLowerHandleGameWindow;
extern s4 gScreenWidth;
extern s4 gScreenHeight;
extern s4 gScrollSize;
extern bf gGoodResolution;
extern bf gFullscreen;
extern ch gFailureMessageBuffer[200];
extern PALETTEENTRY gPaletteEntries[256];
extern LPDIRECTDRAWPALETTE gDirectDrawPalette;
extern LPDIRECTDRAWSURFACE gBackBufferSurface;
extern LPDIRECTDRAWCLIPPER gDirectDrawClipper;
extern bf gBackBufferInVideoMemory;
extern DWORD gRedPixelMask;
extern DWORD gGreenPixelMask;
extern DWORD gBluePixelMask;
extern DWORD gPixelBlendMask;
extern LONG gPrimarySurfaceRowGap;
extern HINSTANCE ProgramInstance;
extern s4 gDrawingOffsetY;
extern bf gWindowLeftDoubleClick;
extern bf gWindowKeyDown;
extern s4 gPlaybackKeySignal;
extern POINT gMouseDownCoords;
extern POINT gMouseClickCoords;
extern s4 gTimerFrameCount;
extern s4 gTimerLastFrameCount;
extern bf gUseBinaryMapFiles;
extern bf gSoundOn;
extern bf gReadBinaries;
extern s4 gGameBitsPerPixel;
extern s4 gScreenClipWidth;
extern s4 gScreenClipHeight;
extern tagPOINT gMousePos;
extern tagPOINT gLastMousePos;
extern bf gKeysHeld[kVirtualKeyCount];
extern u4 gLastDirectPlayPlayerID;
extern bf gKeyPressPending[kVirtualKeyCount];
extern Wignet *gWigNet;
extern s4 PrimarySurfaceResetPending;
extern bf gModelDebugChecksum;
extern bf gDebugForceRestart;
extern void (*gCDCheckHandler)(void);
extern u1 gConnectedPlayers;
extern u1 gTotalPlayers;
extern bf gIsNetworkGame;
extern bf gDebugMemory;
extern bf gWriteBinaries;
extern bf gDebugOn;
extern bf gBitsPerPixelChanged;
extern u1 *gWorkingPalette;
extern u1 *gImagePalette;
extern bf gDoQuicksave;
extern HWND MainWindow;
extern LPDIRECTDRAW DirectDrawObject;
extern LPDIRECTDRAW2 DirectDraw2Interface;
extern s4 gMouseLeftHeld;
extern s4 gMouseLeftPressPending;
extern s4 gMouseLeftReleasePending;
extern s4 gMouseRightHeld;
extern s4 gMouseRightPressPending;
extern s4 gMouseRightReleasePending;
extern s4 gViewportX;
extern s4 gViewportY;
extern s4 gMouseCursorId;
extern u1 gSideId;
extern s4 gBitsPerPixel;
extern bool GameInFocus;
extern LPDIRECTDRAWSURFACE PrimaryVideoSurface;

void Block_Mouse(GraphicBufferClass *buffer);
void Unblock_Mouse(GraphicBufferClass *buffer);
const ch *GetFailureMessage(s4 index);
LRESULT CALLBACK Main_Window_Procedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
void WindowsMessageLoop(void);
void ParseCommandLine(const ch *buffer);
BOOL CALLBACK EnumLowerHandleGameWindows(HWND window, LPARAM limit);
bf FindLowerHandleGameWindow(void);
bf CheckMemory(void);
s4 WINAPI WinMain(HINSTANCE instance, HINSTANCE previousInstance, LPSTR commandLine, s4 showCommand);
void SetPalette(u1 *palette);
bf PrimarySurfaceInit(void);
void PrimarySurfaceDeinit(void);
HRESULT CALLBACK DDEnumModesCallback(LPDDSURFACEDESC mode, LPVOID context);

#endif
