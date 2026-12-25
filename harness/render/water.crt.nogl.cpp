// CRT stand-ins for LoadWaterTextures 0x40820 (native code in the game: _snprintf 0x243816, operator new 0x243872,
// operator delete 0x24386D).
#include <stdio.h>
#include <stdlib.h>

static int (*volatile g_snprintfHook)(char *, size_t, const char *);
static void *(*volatile g_mallocHook)(size_t);
static void (*volatile g_freeHook)(void *);

extern "C" int __cdecl _snprintf(char *buf, size_t n, const char *fmt, ...) { return g_snprintfHook(buf, n, fmt); }
void *__cdecl operator new(size_t n) { return g_mallocHook(n); }
void __cdecl operator delete(void *p) { g_freeHook(p); }
