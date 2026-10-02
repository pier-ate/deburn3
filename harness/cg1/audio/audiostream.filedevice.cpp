// Stand-in TU for audiostream: the real file device (filedevice.cpp) and its XAPI stubs.
#include "../../../src/cg1/fs/filedevice.cpp"
#include "common/pin.h"

// xapilib.lib / CRT / RenderWare: ordinary machine code with standard conventions; escape the
// pointers they get and write out-buffers.
typedef void (*Hook)();
volatile int g_sink;
static void Nop() { g_sink++; }
Hook volatile g_hook = Nop;
const void *volatile g_escape;
#define ESC(p) (g_escape = (const void *)(p))

extern "C" {
HANDLE WINAPI CreateFileA(LPCSTR a, DWORD b, DWORD c, LPSECURITY_ATTRIBUTES d, DWORD e, DWORD f, HANDLE g)
{ ESC(a); g_hook(); return (HANDLE)(b + c + (int)d + e + f + (int)g); }
DWORD WINAPI GetFileSize(HANDLE h, LPDWORD hi) { ESC(hi); g_hook(); return (DWORD)h + 7; }
BOOL WINAPI CloseHandle(HANDLE h) { g_hook(); return (BOOL)h + 3; }
BOOL WINAPI ReadFile(HANDLE h, LPVOID b, DWORD n, LPDWORD r, LPOVERLAPPED o)
{ ESC(b); ESC(r); ESC(o); g_hook(); *r = n; return (BOOL)h; }
BOOL WINAPI SetFilePointerEx(HANDLE h, LARGE_INTEGER d, PLARGE_INTEGER np, DWORD m)
{ ESC(np); g_hook(); np->LowPart = d.LowPart + m; return (BOOL)h; }
BOOL WINAPI SetEvent(HANDLE h) { g_hook(); return (BOOL)h + 1; }
DWORD WINAPI WaitForSingleObject(HANDLE h, DWORD t) { g_hook(); return (DWORD)h + t; }
DWORD WINAPI GetLastError() { g_hook(); return g_sink; }
HANDLE WINAPI CreateEventA(LPSECURITY_ATTRIBUTES a, BOOL b, BOOL c, LPCSTR d) { ESC(a); ESC(d); g_hook(); return (HANDLE)(b + c); }
HANDLE WINAPI CreateThread(LPSECURITY_ATTRIBUTES a, DWORD b, LPTHREAD_START_ROUTINE c, LPVOID d, DWORD e, LPDWORD f)
{ ESC(a); ESC(c); ESC(d); ESC(f); g_hook(); return (HANDLE)(b + e); }
int WINAPI GetThreadPriority(HANDLE h) { g_hook(); return (int)h; }
BOOL WINAPI SetThreadPriority(HANDLE h, int p) { g_hook(); return (BOOL)h + p; }
BOOL WINAPI XGetSoundtrackSongInfo(DWORD a, UINT b, PDWORD c, PDWORD d, PWSTR e, UINT f)
{ ESC(c); ESC(d); ESC(e); g_hook(); *c = a; *d = b; return f; }
HANDLE WINAPI XOpenSoundtrackSong(DWORD a, BOOL b) { g_hook(); return (HANDLE)(a + b); }
char *strncpy(char *d, const char *s, size_t n) { ESC(d); ESC(s); g_hook(); d[0] = s[n]; return d; }
int _strnicmp(const char *a, const char *b, size_t n) { ESC(a); ESC(b); g_hook(); return a[n] - b[0]; }
char *strstr(const char *a, const char *b) { ESC(a); ESC(b); g_hook(); return (char *)a + b[0]; }
RwFileFunctions g_rwFunctions;
RwFileFunctions *RwOsGetFileInterface() { g_hook(); return (RwFileFunctions *)g_escape; }
}
PIN_FUNC(CreateFileA); PIN_FUNC(GetFileSize); PIN_FUNC(CloseHandle); PIN_FUNC(ReadFile);
PIN_FUNC(SetFilePointerEx); PIN_FUNC(SetEvent); PIN_FUNC(WaitForSingleObject); PIN_FUNC(GetLastError);
PIN_FUNC(CreateEventA); PIN_FUNC(CreateThread); PIN_FUNC(GetThreadPriority); PIN_FUNC(SetThreadPriority);
PIN_FUNC(XGetSoundtrackSongInfo); PIN_FUNC(XOpenSoundtrackSong); PIN_FUNC(strncpy); PIN_FUNC(_strnicmp);
PIN_FUNC(strstr); PIN_FUNC(RwOsGetFileInterface);

int CHddFile::Cancel() { g_sink += 5; return 0; }
CFile *CFileDevice::GetFile(int) { g_sink += 9; return 0; }
void *volatile g_fdKeep[] = { (void *)FileUpdate, (void *)FileCancel, (void *)InstallRwFileSystem };
CDvdFile g_dvdFiles[5];
CDvdDevice g_dvdDevice;
