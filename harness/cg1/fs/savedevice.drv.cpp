// Harness driver for src/cg1/fs/savedevice.cpp.
#include "cg1/savedevice.h"
#include "common/pin.h"

// xapilib.lib / CRT are ordinary machine code: standard conventions, clobber the scratch registers.
typedef void (*Hook)();
volatile int g_sink;
static void Nop() { g_sink++; }
Hook volatile g_hook = Nop;
// Real library calls may keep the pointers they are given; escape them so LTCG can't pack the
// caller's buffers (a stub that visibly drops a pointer lets the caller reuse the stack slot).
const void *volatile g_escape;
#define ESC(p) (g_escape = (const void *)(p))

DWORD WINAPI GetLastError() { g_hook(); return g_sink; }
HANDLE WINAPI XFindFirstSaveGame(LPCSTR root, PXGAME_FIND_DATA d) { ESC(root); ESC(d); g_hook(); d->szSaveGameName[0] = root[0]; d->szSaveGameDirectory[0] = root[1]; return (HANDLE)g_sink; }
BOOL WINAPI XFindNextSaveGame(HANDLE h, PXGAME_FIND_DATA d) { ESC(d); g_hook(); d->szSaveGameName[1] = 2; d->szSaveGameDirectory[1] = 3; return (BOOL)h; }
BOOL WINAPI XFindClose(HANDLE h) { g_hook(); return (BOOL)h + 1; }
extern "C" size_t __cdecl wcslen(const wchar_t *s) { ESC(s); g_hook(); return s[0] + 2; }
int WINAPI WideCharToMultiByte(UINT a, DWORD b, LPCWSTR c, int d, LPSTR e, int f, LPCSTR g, LPBOOL h)
{ ESC(c); ESC(e); g_hook(); e[0] = (char)a; e[1] = (char)c[0]; return b + d + f + (int)g + (int)h; }
int WINAPI MultiByteToWideChar(UINT a, DWORD b, LPCSTR c, int d, LPWSTR e, int f)
{ ESC(c); ESC(e); g_hook(); e[0] = (WCHAR)a; e[1] = c[0]; return b + d + f + 1; }
HANDLE WINAPI FindFirstFileA(LPCSTR p, LPWIN32_FIND_DATAA d) { ESC(p); ESC(d); g_hook(); d->nFileSizeLow = p[1]; return (HANDLE)g_sink; }
BOOL WINAPI CloseHandle(HANDLE h) { g_hook(); return (BOOL)h + 3; }
DWORD WINAPI XCreateSaveGame(LPCSTR a, LPCWSTR b, DWORD c, DWORD d, LPSTR e, UINT f)
{ ESC(a); ESC(b); ESC(e); g_hook(); e[0] = (char)b[0]; return a[0] + c + d + f; }
HANDLE WINAPI CreateFileA(LPCSTR a, DWORD b, DWORD c, LPSECURITY_ATTRIBUTES d, DWORD e, DWORD f, HANDLE g)
{ ESC(a); g_hook(); return (HANDLE)(a[0] + b + c + (int)d + e + f + (int)g); }
DWORD WINAPI SetFilePointer(HANDLE h, LONG d, PLONG hi, DWORD m) { g_hook(); return (DWORD)h + d + (int)hi + m; }
BOOL WINAPI ReadFile(HANDLE h, LPVOID b, DWORD n, LPDWORD r, LPOVERLAPPED o)
{ ESC(b); ESC(r); ESC(o); g_hook(); *r = n; return (BOOL)h + (int)b + (int)o; }
BOOL WINAPI WriteFile(HANDLE h, LPCVOID b, DWORD n, LPDWORD r, LPOVERLAPPED o)
{ ESC(b); ESC(r); ESC(o); g_hook(); *r = n + 1; return (BOOL)h + (int)b + (int)o; }
BOOL WINAPI SetEndOfFile(HANDLE h) { g_hook(); return (BOOL)h + 5; }
DWORD WINAPI XGetDiskSectorSizeA(LPCSTR p) { ESC(p); g_hook(); return p[0] + 512; }
DWORD WINAPI XGetDiskClusterSizeA(LPCSTR p) { ESC(p); g_hook(); return p[1] + 16384; }
BOOL WINAPI GetOverlappedResult(HANDLE h, LPOVERLAPPED o, LPDWORD n, BOOL w)
{ ESC(o); ESC(n); g_hook(); *n = w; return (BOOL)h + (int)o; }
BOOL WINAPI GetDiskFreeSpaceExA(LPCSTR p, PULARGE_INTEGER a, PULARGE_INTEGER b, PULARGE_INTEGER c)
{ ESC(p); ESC(a); g_hook(); a->LowPart = p[0]; return (BOOL)b + (int)c; }
PIN_FUNC(GetLastError);
PIN_FUNC(XFindFirstSaveGame);
PIN_FUNC(XFindNextSaveGame);
PIN_FUNC(XFindClose);
PIN_FUNC(wcslen);
PIN_FUNC(WideCharToMultiByte);
PIN_FUNC(MultiByteToWideChar);
PIN_FUNC(FindFirstFileA);
PIN_FUNC(CloseHandle);
PIN_FUNC(XCreateSaveGame);
PIN_FUNC(CreateFileA);
PIN_FUNC(SetFilePointer);
PIN_FUNC(ReadFile);
PIN_FUNC(WriteFile);
PIN_FUNC(SetEndOfFile);
PIN_FUNC(XGetDiskSectorSizeA);
PIN_FUNC(XGetDiskClusterSizeA);
PIN_FUNC(GetOverlappedResult);
PIN_FUNC(GetDiskFreeSpaceExA);

// The game object holds the device at +0x2A220 (0x4D13C0).
struct CSaveBuffer { int m_00; void *m_data; DWORD m_size; int m_0C; int m_state; };
CSaveDevice  g_saveDevice;
CSaveBuffer *g_saveBuffer;
const char  *g_saveName;
int          g_result;
DWORD        g_size;

extern "C" __declspec(dllexport) void HarnessEntry(int which, char *base)
{
    switch (which) {
    case 0:
        reinterpret_cast<CSaveDevice *>(base + 0x2A220)->Reset();      // 0x15F60
        break;
    case 1:
        g_saveDevice.SelectUnit(8);                                     // 0x7F75B
        break;
    case 2:
        g_result = g_saveDevice.CountSaves(NULL);                       // 0x22E1D
        break;
    case 3:
        if (!g_saveDevice.FindSave(g_saveName))                         // 0x21F25
            g_saveBuffer->m_state = 1;
        break;
    case 4:
        if (g_saveDevice.CreateSave(g_saveName, 2))                     // 0x220C6
            g_saveBuffer->m_state = 2;
        break;
    case 5:
        if (g_saveDevice.Close())                                       // 0x2216F
            g_saveBuffer->m_state = 3;
        break;
    case 6:
        g_result = g_saveDevice.Read(g_saveBuffer->m_data, g_saveBuffer->m_size, 0);   // 0x223F5
        break;
    case 7:
        g_result = g_saveDevice.Write(g_saveBuffer->m_data, g_saveBuffer->m_size, 0);  // 0x22126
        break;
    case 8:
        g_result = g_saveDevice.Poll(0, &g_size);                       // 0x21D80
        break;
    case 9:
        if (g_saveDevice.Poll(1, 0) == SAVESTATE_IDLE)                  // 0x18AAE
            g_saveBuffer->m_state = 4;
        break;
    }
}
