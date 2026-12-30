#define PSX 1
#define DUNE_PATCH 106
#define LAYOUT_CHECK(name, condition)
#define NDEBUG 1
#define __declspec(x)
#define __stdcall
#define __cdecl
#define __fastcall
#define CALLBACK
#define WINAPI
#define NULL 0
#define TRUE 1
#define FALSE 0
typedef unsigned int size_t, UINT, WPARAM;
typedef long LONG, LPARAM, LRESULT, HRESULT;
typedef int BOOL;
typedef unsigned long DWORD;
typedef char *LPSTR;
typedef DWORD *LPDWORD;
typedef void *HSAMPLE, *HDIGDRIVER, *HSTREAM, *HRGN, *HDC, *LPVOID, *HWND, *HINSTANCE, *LPDDSURFACEDESC, *LPDIRECTDRAW, *LPDIRECTDRAW2;
typedef void *LPDIRECTDRAWCLIPPER, *LPDIRECTDRAWPALETTE;
struct IDirectDrawSurface { HRESULT Flip(IDirectDrawSurface*,DWORD); HRESULT Restore(); };
typedef IDirectDrawSurface *LPDIRECTDRAWSURFACE;
typedef struct _iobuf FILE;
struct PALETTEENTRY { unsigned char peRed, peGreen, peBlue, peFlags; };
typedef struct tagRECT { long left, top, right, bottom; } RECT;
typedef struct tagPOINT { long x,y; } POINT;
extern "C" {
long labs(long);
double sqrt(double), sin(double), cos(double), atan(double), fabs(double);
int rand(void), atoi(const char*), toupper(int);
void *memcpy(void*,const void*,size_t), *memset(void*,int,size_t), *memmove(void*,const void*,size_t);
void *PsxCopyWords(void*,const void*,size_t);
int memcmp(const void*,const void*,size_t), strcmp(const char*,const char*), strcmpi(const char*,const char*);
size_t strlen(const char*);
char *strcpy(char*,const char*), *strcat(char*,const char*);
int sprintf(char*,const char*,...), wsprintfA(char*,const char*,...);
}
#define offsetof(T,f) ((size_t)&(((T*)0)->f))

#define __inline inline
#define __int64 long long
#define _MAX_PATH 260
struct TImage;
void PlaySoundAt(int, unsigned char, unsigned char);

struct BITMAPINFOHEADER;
extern unsigned short gDifficultyLevel;
extern int gGameType;
const char *GetTextString(unsigned int, unsigned char);
int GetSampleID(const char*);
int GetTextID(const char*);
void QueueSound(int, unsigned char, unsigned int, unsigned int);
void QueueHouseSound(int, int, int, unsigned char, unsigned int, unsigned int);

#define min(a,b) (((a)<(b))?(a):(b))
#define max(a,b) (((a)>(b))?(a):(b))
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef DWORD DPID;
typedef struct _GUID { DWORD Data1; WORD Data2, Data3; BYTE Data4[8]; } GUID, IID, *LPGUID;
typedef void *LPDIRECTPLAY, *LPDIRECTPLAY3A, *LPDIRECTPLAYLOBBY, *LPDIRECTPLAYLOBBY2, *HWAVEOUT;
struct WAVEFORMAT;
typedef struct tagRGBQUAD { unsigned char rgbBlue, rgbGreen, rgbRed, rgbReserved; } RGBQUAD;
struct SIZE { long cx, cy; };
struct DPSESSIONDESC2 { DWORD size,flags; GUID instance,application; DWORD maxPlayers,currentPlayers; char *session,*password; DWORD reserved[2],user[4]; };
typedef const DPSESSIONDESC2 *LPCDPSESSIONDESC2;
struct Chat { void RequestGameEnd(); void PumpMessages(); };
extern Chat *gpChat;
extern unsigned char gMissionNumber;
extern unsigned int gGameEndTime, gMainGameStartTime;
extern unsigned char gMainInternetTimeoutPending, gDontDoReconnect, gDontDoDisconnectInMain, gMainLostServer, gMainInternetResultsReady;
extern unsigned char gAllowPageUser, gTournamentGame, gLocalDrawOffered, gRemoteDrawOffered;
extern int gGameEndState;
extern char gPageUser[50], gScoreEmptyString[1];
unsigned char IsCurrentlyShown(const char*);
enum { VK_SHIFT=16,VK_CONTROL=17,VK_MENU=18,VK_ESCAPE=27,VK_SPACE=32,VK_HOME=36,VK_LEFT=37,VK_UP=38,VK_RIGHT=39,VK_DOWN=40,
       VK_F1=112,VK_F5=116,VK_F6=117,VK_F7=118,VK_F8=119,VK_F9=120,VK_F12=123,DD_OK=0,DDFLIP_WAIT=1 };
DWORD GetTickCount();
void Sleep(DWORD);
void OutputDebugStringA(const char*);
POINT AdvancePathLine(int,int,int,int,int,int,int,int,int*);
unsigned char SaveGame(const char*, unsigned char, const char*, int);
unsigned char LoadGame(const char*, unsigned char);
void SetAllowPageUser(unsigned char);
unsigned char IsIngameInternetGame();
void DisconnectFromWestwoodChat();
unsigned char TournamentGameHandler();
unsigned char SendLadderData(const char*);
// After the headers.
static inline int DuneAbs(int value) { if (value >= 0) return value; return -value; }
#define abs DuneAbs
inline TSide *PsxGetSide(u1 side) { return &gSideArray[side]; }
#define GetSide(side) PsxGetSide(side)
inline TUnit *PsxGetUnit(u1 side, u2 index)
{
	TObject *object = &gSideArray[side].objectArray[index];
	TUnit *unit = &object->unit;
	if (object->recordKind != eObjectKindUnit)
		return 0;
	return unit;
}
#define GetUnit(side, index) PsxGetUnit(side, index)
#define Random(file, line) ((u4)rand())
