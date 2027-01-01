// PC-port shim: XAPI declarations the game uses (Xbox names and values; implemented by port/platform).
#pragma once

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

// memory
LPVOID WINAPI XPhysicalAlloc(SIZE_T dwSize, ULONG_PTR ulPhysicalAddress, ULONG_PTR ulAlignment, DWORD flProtect);
VOID WINAPI XPhysicalFree(LPVOID lpAddress);

// launching
#define MAX_LAUNCH_DATA_SIZE 3072
typedef struct _LAUNCH_DATA { BYTE Data[MAX_LAUNCH_DATA_SIZE]; } LAUNCH_DATA, *PLAUNCH_DATA;
DWORD WINAPI XLaunchNewImageA(LPCSTR lpImagePath, PLAUNCH_DATA pLaunchData);
// the dashboard's pages (the first number of the launch data)
#define XLD_LAUNCH_DASHBOARD_MEMORY 2
#define XLD_LAUNCH_DASHBOARD_NETWORK_CONFIGURATION 6
#define XLD_LAUNCH_DASHBOARD_NEW_ACCOUNT_SIGNUP 7
#define XLD_LAUNCH_DASHBOARD_ONLINE_MENU 9

// disks and save games
DWORD WINAPI XGetDiskSectorSizeA(LPCSTR lpRootPathName);
DWORD WINAPI XGetDiskClusterSizeA(LPCSTR lpRootPathName);
#define XGetDiskSectorSize XGetDiskSectorSizeA
#define XGetDiskClusterSize XGetDiskClusterSizeA

#define MAX_GAMENAME 128
typedef struct _XGAME_FIND_DATA {
    WIN32_FIND_DATAA wfd;
    CHAR szSaveGameDirectory[MAX_PATH];
    WCHAR szSaveGameName[MAX_GAMENAME];
} XGAME_FIND_DATA, *PXGAME_FIND_DATA;
#define XSAVEGAME_NOCOPY 1
HANDLE WINAPI XFindFirstSaveGame(LPCSTR lpRootPathName, PXGAME_FIND_DATA pFindGameData);
BOOL WINAPI XFindNextSaveGame(HANDLE hFindGame, PXGAME_FIND_DATA pFindGameData);
BOOL WINAPI XFindClose(HANDLE hFind);
DWORD WINAPI XCreateSaveGame(LPCSTR lpRootPathName, LPCWSTR lpSaveGameName, DWORD dwCreationDisposition,
                             DWORD dwCreateFlags, LPSTR lpPathBuffer, UINT uSize);

// save signatures
#define XCALCSIG_SIGNATURE_SIZE 20
typedef struct { BYTE Signature[XCALCSIG_SIGNATURE_SIZE]; } XCALCSIG_SIGNATURE, *PXCALCSIG_SIGNATURE;
#define XCALCSIG_FLAG_SAVE_GAME 0x00000000
#define XCALCSIG_FLAG_NON_ROAMABLE 0x00000001
HANDLE WINAPI XCalculateSignatureBegin(DWORD dwFlags);
DWORD WINAPI XCalculateSignatureUpdate(HANDLE hCalcSig, const BYTE *pbData, ULONG cbData);
DWORD WINAPI XCalculateSignatureEnd(HANDLE hCalcSig, PVOID pSignature);

// user soundtracks
#define MAX_SONG_NAME 32
#define MAX_SOUNDTRACK_NAME 32
typedef struct _XSOUNDTRACK_DATA {
    UINT uSoundtrackId;
    UINT uSongCount;
    UINT uSoundtrackLength;
    WCHAR szName[MAX_SOUNDTRACK_NAME];
} XSOUNDTRACK_DATA, *PXSOUNDTRACK_DATA;
HANDLE WINAPI XFindFirstSoundtrack(PXSOUNDTRACK_DATA pSoundtrackData);
BOOL WINAPI XFindNextSoundtrack(HANDLE hFindHandle, PXSOUNDTRACK_DATA pSoundtrackData);
BOOL WINAPI XGetSoundtrackSongInfo(DWORD dwSoundtrackId, UINT uIndex, PDWORD pdwSongId, PDWORD pdwSongLength,
                                   PWSTR szNameBuffer, UINT uBufferSize);
HANDLE WINAPI XOpenSoundtrackSong(DWORD dwSongId, BOOL fAsyncMode);

// console settings
DWORD WINAPI XGetLanguage(VOID);
DWORD WINAPI XGetGameRegion(VOID);
DWORD WINAPI XGetVideoStandard(VOID);
DWORD WINAPI XGetVideoFlags(VOID);
DWORD WINAPI XGetAVPack(VOID);
DWORD WINAPI XGetAudioFlags(VOID);

#define XC_LANGUAGE_ENGLISH 1
#define XC_LANGUAGE_JAPANESE 2
#define XC_LANGUAGE_GERMAN 3
#define XC_LANGUAGE_FRENCH 4
#define XC_LANGUAGE_SPANISH 5
#define XC_LANGUAGE_ITALIAN 6
#define XC_LANGUAGE_KOREAN 7
#define XC_LANGUAGE_TCHINESE 8
#define XC_LANGUAGE_PORTUGUESE 9
#define XC_GAME_REGION_NA 0x00000001
#define XC_GAME_REGION_RESTOFWORLD 0x00000004
#define XC_VIDEO_STANDARD_PAL_I 3
#define XC_VIDEO_FLAGS_WIDESCREEN 0x00000001
#define XC_VIDEO_FLAGS_HDTV_480p 0x00000008
#define XC_VIDEO_FLAGS_PAL_60Hz 0x00000040
#define XC_AV_PACK_HDTV 1
#define XC_AUDIO_FLAGS_STEREO 0x00000000
#define XC_AUDIO_FLAGS_MONO 0x00000001
#define XC_AUDIO_FLAGS_SURROUND 0x00000002

// Path-taking Win32 calls go through the port, which maps the Xbox drives (D: the disc, T: U: title / user data,
// X: Y: Z: caches) onto port folders (port/platform/xapi.cpp). Without this a game path like "d:\data\.." would reach
// the PC's own D: drive. Handle-based calls (ReadFile, SetFilePointer, CloseHandle, ..) stay Win32.
HANDLE WINAPI PortCreateFileA(LPCSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode,
                              LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition,
                              DWORD dwFlagsAndAttributes, HANDLE hTemplateFile);
HANDLE WINAPI PortFindFirstFileA(LPCSTR lpFileName, LPWIN32_FIND_DATAA lpFindFileData);
BOOL WINAPI PortGetDiskFreeSpaceExA(LPCSTR lpDirectoryName, PULARGE_INTEGER lpFreeBytesAvailable,
                                    PULARGE_INTEGER lpTotalNumberOfBytes, PULARGE_INTEGER lpTotalNumberOfFreeBytes);
BOOL WINAPI PortCreateDirectoryA(LPCSTR lpPathName, LPSECURITY_ATTRIBUTES lpSecurityAttributes);
BOOL WINAPI PortDeleteFileA(LPCSTR lpFileName);
// The handle calls of files read from a disc image (port/platform/disc.cpp): a disc file's handle is a virtual one,
// every other handle goes straight to Windows.
BOOL WINAPI PortReadFile(HANDLE hFile, LPVOID lpBuffer, DWORD nNumberOfBytesToRead, LPDWORD lpNumberOfBytesRead,
                         LPOVERLAPPED lpOverlapped);
DWORD WINAPI PortSetFilePointer(HANDLE hFile, LONG lDistanceToMove, PLONG lpDistanceToMoveHigh, DWORD dwMoveMethod);
BOOL WINAPI PortSetFilePointerEx(HANDLE hFile, LARGE_INTEGER liDistanceToMove, PLARGE_INTEGER lpNewFilePointer,
                                 DWORD dwMoveMethod);
DWORD WINAPI PortGetFileSize(HANDLE hFile, LPDWORD lpFileSizeHigh);
BOOL WINAPI PortCloseHandle(HANDLE hObject);
// Map an Xbox path to the PC path (buffer of MAX_PATH); the port's own file code uses it too.
const char *PortMapPath(const char *xboxPath, char *out);
// The game's clock (port/xd3d/device.cpp): the real counter, or a virtual 59.94 Hz one in unpaced runs.
BOOL WINAPI PortQueryPerformanceCounter(LARGE_INTEGER *lpPerformanceCount);
// The date and time (port/xd3d/device.cpp): the system's, or with $B3_FIXEDTIME=1 and the virtual clock a fixed
// date plus the game time, so the audio engine's random seed (CAudioEngine init, from the time in seconds) and the
// save times are the same every scripted run.
void WINAPI PortGetSystemTime(LPSYSTEMTIME lpSystemTime);
// Character conversions that also terminate a counted (non -1) conversion when the buffer has room
// (port/platform/xapi.cpp): CSaveDevice::FindSave 0x1B45E0 / CreateSave 0x1B47F0 convert a counted name into an
// uninitialised stack buffer and then use it as a C string.
int WINAPI PortWideCharToMultiByte(UINT CodePage, DWORD dwFlags, LPCWCH lpWideCharStr, int cchWideChar,
                                   LPSTR lpMultiByteStr, int cbMultiByte, LPCCH lpDefaultChar, LPBOOL lpUsedDefaultChar);
int WINAPI PortMultiByteToWideChar(UINT CodePage, DWORD dwFlags, LPCCH lpMultiByteStr, int cbMultiByte,
                                   LPWSTR lpWideCharStr, int cchWideChar);

#ifdef __cplusplus
}  // extern "C"
#endif

#undef QueryPerformanceCounter
#define QueryPerformanceCounter PortQueryPerformanceCounter
#undef GetSystemTime
#define GetSystemTime PortGetSystemTime

#undef ReadFile
#undef SetFilePointer
#undef GetFileSize
#undef SetFilePointerEx
#define SetFilePointerEx PortSetFilePointerEx
#undef CloseHandle
#define ReadFile PortReadFile
#define SetFilePointer PortSetFilePointer
#define GetFileSize PortGetFileSize
#define CloseHandle PortCloseHandle
#undef CreateFile
#undef FindFirstFile
#undef GetDiskFreeSpaceEx
#undef CreateDirectory
#undef DeleteFile
#define CreateFile PortCreateFileA
#define CreateFileA PortCreateFileA
#define FindFirstFile PortFindFirstFileA
#define FindFirstFileA PortFindFirstFileA
#define GetDiskFreeSpaceEx PortGetDiskFreeSpaceExA
#define GetDiskFreeSpaceExA PortGetDiskFreeSpaceExA
#define CreateDirectory PortCreateDirectoryA
#define CreateDirectoryA PortCreateDirectoryA
#define DeleteFile PortDeleteFileA
#define DeleteFileA PortDeleteFileA
#undef WideCharToMultiByte
#undef MultiByteToWideChar
#define WideCharToMultiByte PortWideCharToMultiByte
#define MultiByteToWideChar PortMultiByteToWideChar
