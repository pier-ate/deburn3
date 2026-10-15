// xapilib.lib stand-ins built without /GL (the real library is non-LTCG machine code):
// callers can't see their register use, as in the game.
#include "cg1/savedevice.h"

typedef void (*Hook)();
extern volatile int g_sink;
extern Hook volatile g_hook;
extern const void *volatile g_escape;
#define ESC(p) (g_escape = (const void *)(p))

DWORD WINAPI GetLastError() { g_hook(); return g_sink; }
DWORD WINAPI SetFilePointer(HANDLE h, LONG d, PLONG hi, DWORD m) { g_hook(); return (DWORD)h + d + (int)hi + m; }
BOOL WINAPI GetOverlappedResult(HANDLE h, LPOVERLAPPED o, LPDWORD n, BOOL w)
{ ESC(o); ESC(n); g_hook(); *n = w; return (BOOL)h + (int)o; }
