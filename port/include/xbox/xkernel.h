// PC-port shim: XAPI declarations the game uses (Xbox names and values; implemented by port/platform).
#pragma once

#include <windows.h>

extern "C" {

// memory
LPVOID WINAPI XPhysicalAlloc(SIZE_T dwSize, ULONG_PTR ulPhysicalAddress, ULONG_PTR ulAlignment, DWORD flProtect);
VOID WINAPI XPhysicalFree(LPVOID lpAddress);

// launching
#define MAX_LAUNCH_DATA_SIZE 3072
typedef struct _LAUNCH_DATA { BYTE Data[MAX_LAUNCH_DATA_SIZE]; } LAUNCH_DATA, *PLAUNCH_DATA;
DWORD WINAPI XLaunchNewImageA(LPCSTR lpImagePath, PLAUNCH_DATA pLaunchData);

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
#define XC_VIDEO_STANDARD_PAL_I 3
#define XC_VIDEO_FLAGS_WIDESCREEN 0x00000001
#define XC_VIDEO_FLAGS_HDTV_480p 0x00000008
#define XC_VIDEO_FLAGS_PAL_60Hz 0x00000040
#define XC_AV_PACK_HDTV 1
#define XC_AUDIO_FLAGS_STEREO 0x00000000
#define XC_AUDIO_FLAGS_MONO 0x00000001
#define XC_AUDIO_FLAGS_SURROUND 0x00000002

}  // extern "C"
