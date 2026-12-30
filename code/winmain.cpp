/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "winmain.h"
#include "resource.h"
#include "error.h"
#include "image.h"
#include "main.h"
#include "memory.h"
#include "moviecode/ddstuff.h"
#include "moviecode/gbuffer.h"
#include "networkcode/wchat.h"
#include "uimanager.h"
#include "wignet.h"
#include "surferror.h"
#if DUNE_PATCH > 102
#include "networkcode/connect.h"
#endif
#include "network.h"
#include "file.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define kAlternateScreenHeight 480

// 0x00797E68
DWORD gGreenPixelMask = 0;

// 0x00797E6C
DWORD gPixelBlendMask = 0;

// 0x00797E70
DWORD gRedPixelMask = 0;

// 0x00797E78
bf gKeysHeld[kVirtualKeyCount] = {0};

// 0x00797F78
u4 gLastDirectPlayPlayerID = 0;

// 0x00797F7C
LONG gPrimarySurfaceRowGap = 0;

// 0x00797F80
PALETTEENTRY gPaletteEntries[kImagePaletteEntryCount] = {0};

// 0x00798380
DWORD gBluePixelMask = 0;

// 0x00798384
s4 gPixelFormat = 0;

// 0x00798388
POINT gMouseClickCoords = {0};

// 0x00798390
bf gKeyPressPending[kVirtualKeyCount] = {0};

// 0x00798490
Wignet *gWigNet = NULL;

// 0x00798498
POINT gMouseDownCoords = {0};

// 0x007984A0
s4 PrimarySurfaceResetPending = 0;

// 0x007984A4
bf gGoodResolution = false;

// 0x007984A8
bf gModelDebugChecksum = false;

// 0x007984AC
bf gDebugForceRestart = false;

// 0x007984B0
void (*gCDCheckHandler)(void) = NULL;

// 0x007984B4
bf gForce8Bit = false;

// 0x007984B8
bf gForce16Bit = false;

// 0x007984BC
u1 gConnectedPlayers = 0;

// 0x007984C0
u1 gTotalPlayers = 0;

// 0x007984C4
bf gIsNetworkGame = false;

// 0x007984C8
bf gDebugMemory = false;

// 0x007984CC
bf gWriteBinaries = false;

// 0x007984D0
bf gDebugOn = false;

// 0x007984D4
bf gBitsPerPixelChanged = false;

// 0x007984D8
s4 gDrawingOffsetY = 0;

// 0x007984DC
u1 *gWorkingPalette = NULL;

// 0x007984E0
u1 *gImagePalette = NULL;

// 0x007984E4
bf gForce480 = false;

// 0x007984E8
bf gDoQuicksave = false;

// 0x007984EC
HWND MainWindow = NULL;

// 0x007984F0
HINSTANCE ProgramInstance = NULL;

// 0x007984F4
LPDIRECTDRAW DirectDrawObject = NULL;

// 0x007984F8
LPDIRECTDRAW2 DirectDraw2Interface = NULL;

// 0x007984FC
LPDIRECTDRAWSURFACE PrimaryVideoSurface = NULL;

// 0x00798500
LPDIRECTDRAWSURFACE gBackBufferSurface = NULL;

// 0x00798504
LPDIRECTDRAWCLIPPER gDirectDrawClipper = NULL;

// 0x00798508
LPDIRECTDRAWPALETTE gDirectDrawPalette = NULL;

// 0x0079850C
bf gBackBufferInVideoMemory = false;

// 0x00798510
bool GameInFocus = false;

// 0x0045B830
void Block_Mouse(GraphicBufferClass *buffer)
{
}

// 0x0045B830
void Unblock_Mouse(GraphicBufferClass *buffer)
{
}

// 0x00798514
s4 gTimerFrameCount = 0;

// 0x00798518
s4 gTimerLastFrameCount = 0;

// 0x0079851C
s4 gPlaybackKeySignal = 0;

// 0x00798520
s4 gMouseLeftHeld = 0;

// 0x00798524
s4 gMouseLeftPressPending = 0;

// 0x00798528
s4 gMouseLeftReleasePending = 0;

// 0x0079852C
s4 gMouseRightHeld = 0;

// 0x00798530
s4 gMouseRightPressPending = 0;

// 0x00798534
s4 gMouseRightReleasePending = 0;

// 0x00798538
s4 gViewportX = 0;

// 0x0079853C
s4 gViewportY = 0;

// 0x00798540
s4 gMouseCursorId = 0;

// 0x00798544
u1 gSideId = 0;

// 0x00798548
ch gFailureMessageBuffer[200] = {0};

// 0x00798610 Never referenced.
u4 gWinMainUnknown00798610 = 0;

// 0x00798614
bf gWindowLeftDoubleClick = false;

// 0x00798618
bf gWindowKeyDown = false;

// 0x0079861C
bf gLowerHandleGameWindowFound = false;

// 0x00798620
HWND gLowerHandleGameWindow = NULL;

// 0x004EB000
bf gUseBinaryMapFiles = true;
// 0x004EB004
bf gMoviesOn = true;
// 0x004EB008
bf gFullscreen = true;
// 0x004EB00C
bf gSoundOn = true;
// 0x004EB010
bf gUseBackbuffer = true;
// 0x004EB014
bf gReadBinaries = true;
// 0x004EB018
s4 gBitsPerPixel = eImageBitDepthRGB16;
// 0x004EB01C
s4 gGameBitsPerPixel = eImageBitDepthRGB16;
// 0x004EB020
s4 gScreenWidth = kInterfaceCanvasWidth;
// 0x004EB024
s4 gScreenHeight = kInterfaceCanvasHeight;
// 0x004EB028
s4 gScreenClipWidth = kInterfaceCanvasWidth;
// 0x004EB02C
s4 gScreenClipHeight = kInterfaceCanvasHeight;
// 0x004EB030
s4 gScrollSize = 20;
// 0x004EB038
ch gWindowName[] = "Dune2000";

// 0x004EB048
POINT gMousePos = { 50, 50 };
// 0x004EB050
POINT gLastMousePos = { 50, 50 };
// 0x004A3120
const ch *GetFailureMessage(s4 index)
{
	ch buffer[200];

	bf done = false;
	FILE *file = fopen("failure.txt", "r");

	if (file == NULL) {
		/// #BUG The text and the caption are swapped.
		MessageBox(NULL, "Dune2000", "Could not find failure.txt file!!!!", 0);
		return "ERROR";
	} else {
		while (!done) {
			/// #BUG Ignores fgets failure and EOF; the buffer keeps its last contents.
			fgets(buffer, sizeof(buffer)-1, file);
			if (index == 0) {
				done = true;
			} else {
				index--;
			}
		}
		fclose(file);
		strcpy(gFailureMessageBuffer, buffer);
		return gFailureMessageBuffer;
	}
}

LAYOUT_CHECK(WindowInputLayoutCheck, offsetof(CUIManager, fReplacementMode) == 0x110 && sizeof(((CUIManager *)0)->fReplacementMode) == 4 &&
	offsetof(CUIManager, fInputBlocked) == 0x11D && sizeof(((CUIManager *)0)->fInputBlocked) == 1 &&
	sizeof(POINT) == 8 && sizeof(PAINTSTRUCT) == 0x40);

// 0x004A31D0
LRESULT CALLBACK Main_Window_Procedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	gWindowLeftDoubleClick = false;
	gWindowKeyDown = false;
#if DUNE_PATCH > 102
	if (gWigNet != NULL && gWigNet->UDP != NULL && message == gWigNet->UDP->Protocol_Event_Message()) {
		if (gWigNet->UDP->Message_Handler(window, message, wParam, lParam)) {
			return DefWindowProc(window, message, wParam, lParam);
		}
		return 0;
	}
#endif
	switch (message) {
	case WM_ERASEBKGND:
		if (PrimarySurfaceResetPending) {
			return 1;
		}
		break;
	case WM_ACTIVATEAPP:
		if (wParam != 0) {
			GameInFocus = true;
		} else {
			GameInFocus = false;
		}
		break;
	case WM_SETCURSOR:
		return 1;
	case WM_PAINT:
	case WM_NCPAINT: {
		RECT updateRect;
		PAINTSTRUCT paint;
		if (GetUpdateRect(window, &updateRect, FALSE)) {
			HDC dc = BeginPaint(window, &paint);
			if (!PrimarySurfaceResetPending) {
				FillRect(dc, &updateRect, (HBRUSH)GetStockObject(BLACK_BRUSH));
			}
			EndPaint(window, &paint);
		}
		return 0;
	}
	case WM_KEYDOWN:
		gWindowKeyDown = gUIMgr == NULL || gUIMgr->fMenus[0] == NULL || wParam == VK_ESCAPE || wParam == VK_RETURN;
		if (gWindowKeyDown) {
			gPlaybackKeySignal = 1;
			/// #BUG Accepts key 256, past the end of both 256-element arrays.
			if (wParam > ARRAY_SIZE(gKeysHeld)) {
				ch output[80];
				wsprintf(output, "Key %d pressed - out of range for array\n", wParam);
				OutputDebugString(output);
#if DUNE_PATCH <= 102
			} else {
#else
			} else if (!gKeysHeld[wParam] || wParam == VK_UP || wParam == VK_DOWN) {
#endif
				gKeysHeld[wParam] = true;
				gKeyPressPending[wParam] = true;
			}
		}
		if (gUIMgr != NULL && !gUIMgr->fInputBlocked) {
			gUIMgr->OnKeyDown(wParam);
		}
		return 0;
	case WM_CHAR:
		if (gUIMgr != NULL && !gUIMgr->fInputBlocked) {
			gUIMgr->OnChar(wParam);
		}
		return 0;
	case WM_KEYUP:
		if (wParam > ARRAY_SIZE(gKeysHeld)) {
			ch output[80];
			wsprintf(output, "Key %d released - out of range for array\n", wParam);
			OutputDebugString(output);
			return 0;
		}
		gKeysHeld[wParam] = false;
		return 0;
	case WM_SYSKEYDOWN:
		PostMessage(MainWindow, WM_KEYDOWN, wParam, 0);
		return 0;
	case WM_SYSKEYUP:
		PostMessage(MainWindow, WM_KEYUP, wParam, 0);
		return 0;
	case WM_SYSCOMMAND:
		/// #BUG Compares the full wParam without masking the low four bits.
		switch (wParam) {
#if DUNE_PATCH <= 102
		default:
			OutputDebugString("Other SYSCOMMAND\n");
			break;
		case SC_MAXIMIZE:
			OutputDebugString("MAXIM\n");
			break;
#endif
		case SC_MINIMIZE:
#if DUNE_PATCH <= 102
			OutputDebugString("MINIMISE\n");
#endif
			break;
		case SC_SCREENSAVE:
			return 0;
		}
		break;
	case WM_MOUSEMOVE:
		gMousePos.x = min(LOWORD(lParam), gScreenClipWidth - 1);
		gMousePos.y = min(HIWORD(lParam), gScreenClipHeight - 1);
		if (gUIMgr != NULL) {
			gUIMgr->OnMouseMove(gMousePos);
		}
		return 0;
	case WM_LBUTTONDBLCLK:
		if (gUIMgr != NULL) {
			gUIMgr->OnMouseLeftDoubleClick(gMousePos);
			gWindowLeftDoubleClick = true;
		}
	case WM_LBUTTONDOWN:
		if (gUIMgr != NULL && !gUIMgr->fReplacementMode && !gUIMgr->fInputBlocked) {
			gMouseLeftHeld = 1;
			gMouseLeftPressPending = 1;
			gMouseDownCoords.x = LOWORD(lParam);
			gMouseDownCoords.y = HIWORD(lParam);
		}
		if (gUIMgr != NULL && !gWindowLeftDoubleClick) {
			gUIMgr->OnMouseLeftDown(gMousePos);
		}
		return 0;
	case WM_LBUTTONUP:
		if (gUIMgr != NULL && !gUIMgr->fReplacementMode) {
			gMouseLeftHeld = 0;
			gMouseLeftReleasePending = 1;
			gMouseClickCoords.x = LOWORD(lParam);
			gMouseClickCoords.y = HIWORD(lParam);
		}
		if (gUIMgr != NULL) {
			gUIMgr->OnMouseLeftUp(gMousePos);
		}
		return 0;
	case WM_RBUTTONDBLCLK:
		if (gUIMgr != NULL) {
			gUIMgr->OnMouseRightDoubleClick(gMousePos);
			if (gINetScreenUpdateEnabled) {
				return 0;
			}
		}
	case WM_RBUTTONDOWN:
		if (gUIMgr != NULL && !gUIMgr->fReplacementMode && !gUIMgr->fInputBlocked) {
			gMouseRightHeld = 1;
			gMouseRightPressPending = 1;
		}
		return 0;
	case WM_RBUTTONUP:
		if (gUIMgr != NULL && !gUIMgr->fReplacementMode) {
			gMouseRightHeld = 0;
			gMouseRightReleasePending = 1;
		}
		if (gUIMgr != NULL) {
			gUIMgr->OnMouseRightUp(gMousePos);
		}
		return 0;
	case WM_TIMER:
		switch (wParam) {
		case kWindowStatisticsTimerID:
			if (gModelTimerAccountingEnabled) {
#if DUNE_PATCH > 102
				gModelLastSentBytes = gModelSentBytes;
				gModelTimerAccountingSeconds++;
				gModelSentBytes = 0;
#endif
				if (gModelReconnectTimerActive) {
					gModelReconnectElapsedSeconds++;
				}
				gModelAccumulatedFrameCount += gTimerFrameCount;
#if DUNE_PATCH <= 102
				if ((s4)gModelFrameRateSampleCount >= 0) {
#else
				if ((s4)gModelFrameRateSampleCount >= 8) {
#endif
					if (gIsNetworkGame) {
#if DUNE_PATCH <= 102
						if (!gWigNet->fHostSession) {
							TModelRateReportPacket packet;
							ch buffer[100];
							packet.packetType = eModelPacketRateReport;
							packet.frameRate = (s4)gModelAccumulatedFrameCount / ((s4)gModelFrameRateSampleCount + 1);
							SendNetPacket(gLastDirectPlayPlayerID, &packet, sizeof(packet), true);
							sprintf(buffer, "Sending FR to %d \n", gLastDirectPlayPlayerID);
							DebugLog(buffer, 0);
						} else {
							gOrderQueue[gSideId].reportedFrameRate = (s4)gModelAccumulatedFrameCount / ((s4)gModelFrameRateSampleCount + 1);
							UpdateGameSpeed();
						}
#else
						SendFrameRateReport((s4)gModelAccumulatedFrameCount / ((s4)gModelFrameRateSampleCount + 1));
#endif
					} else {
						UpdateGameSpeed();
					}
					gModelFrameRateSampleCount = 0;
					gModelAccumulatedFrameCount = 0;
				} else {
					gModelFrameRateSampleCount++;
				}
				gTimerLastFrameCount = gTimerFrameCount;
				gTimerFrameCount = 0;
				gModelTicksPerSecond = gModelTicksThisSecond;
				gModelTicksThisSecond = 0;
				SetMyCurrentFrameRate(gModelFramesThisSecond);
				gModelFramesThisSecond = 0;
				gModelPulseReady = true;
			}
			gGotWinTimerMessage = true;
			break;
		}
		return 0;
	}
	return DefWindowProc(window, message, wParam, lParam);
}

// 0x004A3980
void WindowsMessageLoop(void)
{
	MSG message;
	while (PeekMessage(&message, NULL, 0, 0, PM_REMOVE)) {
		TranslateMessage(&message);
		DispatchMessage(&message);
	}
}

// 0x004A39E0
void ParseCommandLine(const ch *buffer)
{
	while (*buffer == '-') {
		buffer++;
		switch (toupper(*buffer++)) {
		case 'M': gMoviesOn = false; break;
		case 'S': gSoundOn = false; break;
		case 'N': gJumpToWOLLogin = true; break;
		case '8': gForce8Bit = true; break;
		case '6': gForce16Bit = true; break;
		case 'F': gUseBackbuffer = false; break;
		case 'G': gForce480 = true; break;
		}
		while (isspace(*buffer)) {
			buffer++;
		}
	}
}

// 0x004A3AC0
BOOL CALLBACK EnumLowerHandleGameWindows(HWND window, LPARAM limit)
{
	ch className[264];
	if (!GetClassName(window, className, sizeof(className) - 4)
		|| strcmpi(className, gWindowName)
		|| (u4)window >= limit) {
		return TRUE;
	}
	gLowerHandleGameWindowFound = true;
	gLowerHandleGameWindow = window;
	return FALSE;
}

// 0x004A3B30
bf FindLowerHandleGameWindow(void)
{
	gLowerHandleGameWindowFound = false;
	EnumWindows((WNDENUMPROC)EnumLowerHandleGameWindows, (LPARAM)MainWindow);
	return gLowerHandleGameWindowFound;
}

// 0x004A3B50
bf CheckMemory(void)
{
	MEMORYSTATUS memory;
	memory.dwLength = sizeof(memory);
	GlobalMemoryStatus(&memory);
	if ((memory.dwAvailPageFile >> 20) + (memory.dwAvailPhys >> 20) < 30) {
		void *block = malloc(20 * 1024 * 1024);
		if (block == NULL) {
			return false;
		}
		free(block);
	}
	return true;
}

LAYOUT_CHECK(WinMainSDKLayoutCheck, sizeof(WNDCLASSA) == 0x28 && offsetof(WNDCLASSA, lpfnWndProc) == 4 &&
	offsetof(WNDCLASSA, hInstance) == 0x10 && offsetof(WNDCLASSA, lpszClassName) == 0x24 && sizeof(RECT) == 0x10);

// NO_OUT_OF_LINE_COUNTERPART
static inline void CheckDisplayMode(void)
{
	gGoodResolution = false;
	HRESULT result = DirectDrawCreate(NULL, &DirectDrawObject, NULL);
	if (result != DD_OK) {
		DebugFatal("WinMain.cpp", "DirectDrawCreate returned %d", result);
	}
	DirectDrawObject->EnumDisplayModes(0, NULL, NULL, DDEnumModesCallback);
	DirectDrawObject->Release();
}

// 0x004A3BB0
s4 WINAPI WinMain(HINSTANCE instance, HINSTANCE previousInstance, LPSTR commandLine, s4 showCommand)
{
	HWND earlierWindow = FindWindow(gWindowName, gWindowName);
	if (earlierWindow != NULL) {
		SetForegroundWindow(earlierWindow);
		ExitProcess(1);
	}
	gForce8Bit = false;
	gForce16Bit = false;
	ParseCommandLine(commandLine);
	ProgramInstance = instance;
	WNDCLASS windowClass;
	windowClass.style = CS_DBLCLKS;
	windowClass.lpfnWndProc = Main_Window_Procedure;
	windowClass.cbClsExtra = 0;
	windowClass.cbWndExtra = 0;
	windowClass.hInstance = instance;
	windowClass.hIcon = LoadIcon(instance, MAKEINTRESOURCE(IDI_MAIN_ICON));
	windowClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	windowClass.hCursor = NULL;
	windowClass.lpszMenuName = NULL;
	windowClass.lpszClassName = gWindowName;
	RegisterClass(&windowClass);
	earlierWindow = FindWindow(gWindowName, gWindowName);
	if (earlierWindow != NULL) {
		SetForegroundWindow(earlierWindow);
		ExitProcess(1);
	}
	RECT desktopRect;
	if (gFullscreen) {
		/// #BUG Reads right and bottom before GetWindowRect initializes the RECT.
		MainWindow = CreateWindowEx(WS_EX_TOPMOST, gWindowName, gWindowName, WS_POPUP | WS_VISIBLE,
			0, 0, desktopRect.right, desktopRect.bottom, NULL, NULL, instance, NULL);
		ShowCursor(FALSE);
		ShowWindow(MainWindow, showCommand);
		InvalidateRect(MainWindow, NULL, TRUE);
		UpdateWindow(MainWindow);
	} else {
		MainWindow = CreateWindowEx(0, gWindowName, gWindowName, WS_OVERLAPPEDWINDOW | WS_VISIBLE,
			0, 0, gScreenWidth, gScreenHeight + 50, NULL, NULL, instance, NULL);
		ShowCursor(FALSE);
	}
	if (!CheckMemory()) {
		MessageBox(NULL, GetFailureMessage(eFailureMessageInsufficientMemory), "Dune 2000", 0);
		ExitProcess(1);
	}
	HWND desktop = GetDesktopWindow();
	GetWindowRect(desktop, &desktopRect);
	HDC desktopDC = GetWindowDC(desktop);
	u4 desktopBitsPerPixel = GetDeviceCaps(desktopDC, BITSPIXEL);
	ReleaseDC(desktop, desktopDC);
	if (desktopBitsPerPixel < eImageBitDepthIndexed8) {
		MessageBox(NULL, GetFailureMessage(eFailureMessageInsufficientDesktopBitDepth), "Dune 2000", 0);
		ExitProcess(1);
	}
	if (FindLowerHandleGameWindow()) {
		SetForegroundWindow(gLowerHandleGameWindow);
		ExitProcess(1);
	}
	if (gForce480) {
		gScreenHeight = kAlternateScreenHeight;
	}
	CheckDisplayMode();
	if (!gGoodResolution) {
		if (gScreenHeight == kInterfaceCanvasHeight) {
			gScreenHeight = kAlternateScreenHeight;
			CheckDisplayMode();
		}
		if (!gGoodResolution) {
			MessageBox(NULL, GetFailureMessage(eFailureMessageUnsupportedDisplayMode), "Dune 2000", 0);
			return 17;
		}
	}
	gDrawingOffsetY = (gScreenHeight - kInterfaceCanvasHeight) / 2;
	PrimarySurfaceInit();
	SetTimer(MainWindow, kWindowStatisticsTimerID, kWindowStatisticsTimerIntervalMs, NULL);
	MemoryInit();
	/// #BUG S_FALSE is treated as failure too.
	HRESULT result = OleInitialize(NULL);
	if (result != S_OK) {
		DebugFatal("Winmain", "Unable to peform CoInitialize");
	}
	LoadResources();
	KillTimer(MainWindow, kWindowStatisticsTimerID);
	PrimarySurfaceDeinit();
	DestroyWigNet(true);
	if (gImagePalette != NULL) {
		MemoryFree(gImagePalette);
		gImagePalette = NULL;
	}
	MemoryDeinit();
	ShowCursor(TRUE);
	CloseWindow(MainWindow);
	OleUninitialize();
	return 0;
}

// 0x004A3F50
void SetPalette(u1 *palette)
{
	for (u4 index = 0; index < ARRAY_SIZE(gPaletteEntries); index++) {
		gPaletteEntries[index].peRed = palette[index * kImagePaletteChannels] << kImagePaletteToRGB8Shift;
		gPaletteEntries[index].peGreen = palette[index * kImagePaletteChannels + 1] << kImagePaletteToRGB8Shift;
		gPaletteEntries[index].peBlue = palette[index * kImagePaletteChannels + 2] << kImagePaletteToRGB8Shift;
		gPaletteEntries[index].peFlags = PC_NOCOLLAPSE;
	}
	if (DirectDraw2Interface->CreatePalette(DDPCAPS_8BIT | DDPCAPS_INITIALIZE | DDPCAPS_ALLOW256,
		gPaletteEntries, &gDirectDrawPalette, NULL) != DD_OK) {
		DebugFatal("Can't create palette", "Winmain.CPP");
	}
	PrimaryVideoSurface->SetPalette(gDirectDrawPalette);
	if (gBitsPerPixel == eImageBitDepthIndexed8) {
		for (u4 cindex = 0; cindex < ARRAY_SIZE(gPaletteEntries); cindex++) {
			PALETTEENTRY *p = &gPaletteEntries[cindex];
			u1 brightness = (p->peRed + p->peGreen + p->peBlue) / 6;
			gClosestPalette[cindex] = RGB24ToPal(brightness / 4 + 3, brightness / 4 + 3, brightness / 4 + 3, palette, false, false, true);
		}
	}
}

#define kRGB555BlendClearLowBits 0xFFFFFBDE
#define kRGB565BlendClearLowBits 0xFFFFF7DE

LAYOUT_CHECK(PrimarySurfaceSDKLayoutCheck, sizeof(DDCAPS) == 0x16C && offsetof(DDCAPS, ddsCaps) == 0x84 &&
	sizeof(DDSURFACEDESC) == 0x6C && offsetof(DDSURFACEDESC, ddpfPixelFormat) == 0x48 && offsetof(DDSURFACEDESC, ddsCaps) == 0x68 &&
	sizeof(DDBLTFX) == 0x64 && offsetof(DDBLTFX, dwFillColor) == 0x50);

// FORCED: stands in for a function the linker dropped
void DestroyMainWindow(void)
{
	DestroyWindow(MainWindow);
	MainWindow = NULL;
}

// 0x004A4030
bf PrimarySurfaceInit(void)
{
	DDSURFACEDESC description;
	HRESULT result;

	while (!GameInFocus) {
		WindowsMessageLoop();
	}
#if DUNE_PATCH <= 102
	OutputDebugString("Set Direct Draw\n");
	if (PrimaryVideoSurface == NULL) OutputDebugString("Will creat primary...\n");
#endif
	if (!(gDirectDrawFlags & PRIMARYSURFACEFLAGS_INITIALIZED)) {
		result = DirectDrawCreate(NULL, &DirectDrawObject, NULL);
		if (result != DD_OK) {
			DebugFatal("WinMain.cpp", "DirectDrawCreate returned %d", result);
		}
		result = DirectDrawObject->QueryInterface(IID_IDirectDraw2, (void **)&DirectDraw2Interface);
		if (result != DD_OK) {
			DebugFatal("WinMain.cpp", "QueryInterface returned %d", result);
		}
		DDCAPS capabilities;
		memset(&capabilities, 0, sizeof(capabilities));
		capabilities.dwSize = sizeof(capabilities);
		/// #BUG Ignores the GetCaps result.
		DirectDraw2Interface->GetCaps(&capabilities, NULL);
		if (!(capabilities.ddsCaps.dwCaps & DDSCAPS_FLIP)) {
#if DUNE_PATCH <= 102
			OutputDebugString("\n***************************************************************\n");
			OutputDebugString("WARNING: Page Flipping Not Found in Driver.\n>>>>>\nWARNING: Page Flipping Disabled.\n");
			OutputDebugString("***************************************************************\n\n");
#endif
			gUseBackbuffer = false;
		}
	}
	if (!gFullscreen) {
		if (!(gDirectDrawFlags & PRIMARYSURFACEFLAGS_INITIALIZED)) {
			result = DirectDraw2Interface->SetCooperativeLevel(MainWindow, DDSCL_NORMAL);
			if (result != DD_OK) {
				DebugFatal("WinMain.cpp", "SetCooperativeLevel (1) returned %08x", result);
			}
		}
	} else {
		if (!(gDirectDrawFlags & PRIMARYSURFACEFLAGS_INITIALIZED)) {
			result = DirectDraw2Interface->SetCooperativeLevel(MainWindow, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN | DDSCL_ALLOWREBOOT);
			if (result != DD_OK) {
				DebugFatal("WinMain.cpp", "SetCooperativeLevel (2) returned %08x", result);
			}
		} else if (PrimaryVideoSurface != NULL) {
			PrimaryVideoSurface->Release();
		}
		result = DirectDraw2Interface->SetDisplayMode(gScreenWidth, gScreenHeight, gBitsPerPixel, 0, 0);
		if (result != DD_OK) {
			DebugFatal("WinMain.cpp", "SetDisplayMode returned %d", result);
		}
	}
	if (!(gDirectDrawFlags & PRIMARYSURFACEFLAGS_INITIALIZED) || gFullscreen) {
		memset(&description, 0, sizeof(description));
		description.dwSize = sizeof(description);
		if (gFullscreen && gUseBackbuffer) {
			description.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
			description.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
			description.dwBackBufferCount = 1;
		} else {
			description.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
		}
		bf created = false;
		while (!created) {
			result = DirectDraw2Interface->CreateSurface(&description, &PrimaryVideoSurface, NULL);
			if (result != DD_OK) {
				result = DirectDraw2Interface->SetCooperativeLevel(MainWindow, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN | DDSCL_ALLOWREBOOT);
				if (result != DD_OK) {
					DebugFatal("WinMain.cpp", "SetCooperativeLevel (3) returned %08x", result);
				}
			} else {
				created = true;
			}
		}
		if (result != DD_OK) {
			DebugFatal("PrimarySurfaceInit", "CreateSurface:%s", DirectDrawErrorString(result));
		}
		if (gFullscreen && gUseBackbuffer) {
			DDSCAPS attachedCaps;
			attachedCaps.dwCaps = DDSCAPS_BACKBUFFER;
			result = PrimaryVideoSurface->GetAttachedSurface(&attachedCaps, &gBackBufferSurface);
			if (result != DD_OK) {
				DebugFatal("PrimarySurfaceInit", "%s", DirectDrawErrorString(result));
			}
			memset(&description, 0, sizeof(description));
			description.dwSize = sizeof(description);
			result = gBackBufferSurface->GetSurfaceDesc(&description);
			if (result != DD_OK) {
				DebugFatal("PrimarySurfaceInit", "%s", DirectDrawErrorString(result));
			}
			if (description.ddsCaps.dwCaps & DDSCAPS_VIDEOMEMORY) {
				gBackBufferInVideoMemory = true;
			} else {
				gUseBackbuffer = false;
			}
		}
	}
	if (!gFullscreen) {
		result = DirectDraw2Interface->CreateClipper(0, &gDirectDrawClipper, NULL);
		if (result == DD_OK) {
			result = gDirectDrawClipper->SetHWnd(0, MainWindow);
			if (result == DD_OK) {
				result = PrimaryVideoSurface->SetClipper(gDirectDrawClipper);
				if (result != DD_OK) {
					DebugFatal("Winmain.cpp", "SetClipper Failed");
				}
			} else {
				DebugFatal("WinMain.CPP", "SetHWnd failed");
			}
		} else {
			DebugFatal("WinMain.CPP", "CreateClipper failed");
		}
	}
	memset(&description, 0, sizeof(description));
	description.dwSize = sizeof(description);
	result = PrimaryVideoSurface->GetSurfaceDesc(&description);
	if (result != DD_OK) {
		DebugFatal("GetSurfaceDesc", "%s", DirectDrawErrorString(result));
	}
	gRedPixelMask = description.ddpfPixelFormat.dwRBitMask;
	gGreenPixelMask = description.ddpfPixelFormat.dwGBitMask;
	gBluePixelMask = description.ddpfPixelFormat.dwBBitMask;
	s4 blend;
	if (gRedPixelMask == kImageRGB555RedMask) {
		gPixelFormat = eImagePixelFormatRGB555;
		blend = kRGB555BlendClearLowBits;
	} else {
		gPixelFormat = eImagePixelFormatRGB565;
		blend = kRGB565BlendClearLowBits;
	}
	gPixelBlendMask = (u2)blend;
	gScreenWidth = description.dwWidth;
	gScreenHeight = description.dwHeight;
	if (gBitsPerPixel == eImageBitDepthRGB16) {
		gPrimarySurfaceRowGap = description.lPitch - gScreenWidth * 2;
	} else {
		gPrimarySurfaceRowGap = description.lPitch - gScreenWidth;
	}
	gDirectDrawFlags |= PRIMARYSURFACEFLAGS_INITIALIZED;
	DDBLTFX blitEffects;
	blitEffects.dwSize = sizeof(blitEffects);
	blitEffects.dwFillColor = 0;
	if (!PrimarySurfaceResetPending) {
		result = PrimaryVideoSurface->Blt(NULL, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &blitEffects);
		if (result != DD_OK) {
			DebugFatal("Blt", "%s", DirectDrawErrorString(result));
		}
	}
	if (gBackBufferSurface != NULL && !PrimarySurfaceResetPending) {
		result = gBackBufferSurface->Blt(NULL, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &blitEffects);
		if (result != DD_OK) {
			DebugFatal("Blt", "%s", DirectDrawErrorString(result));
		}
	}
	return true;
}

// 0x004A4530
void PrimarySurfaceDeinit(void)
{
	gDirectDrawFlags &= ~PRIMARYSURFACEFLAGS_INITIALIZED;
	DirectDraw2Interface->Release();
	DirectDrawObject->Release();
}

// 0x004A4560
HRESULT CALLBACK DDEnumModesCallback(LPDDSURFACEDESC mode, LPVOID context)
{
	ch output[80];
	wsprintf(output, "Width %d, height %d, pixel %d\n",
		mode->dwWidth, mode->dwHeight, mode->ddpfPixelFormat.dwRGBBitCount);
	OutputDebugString(output);
	if (gScreenWidth == mode->dwWidth && gScreenHeight == mode->dwHeight && gBitsPerPixel == mode->ddpfPixelFormat.dwRGBBitCount) {
		gGoodResolution = true;
	}
	return DDENUMRET_OK;
}
