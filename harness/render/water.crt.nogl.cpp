// CRT stand-ins for LoadWaterTextures 0x40820 (native code in the game: _snprintf 0x243816, malloc 0x243872,
// free 0x24386D).
#include <stdio.h>
#include <stdlib.h>

static int (*volatile g_snprintfHook)(char *, size_t, const char *);
static void *(*volatile g_mallocHook)(size_t);
static void (*volatile g_freeHook)(void *);

extern "C" int __cdecl _snprintf(char *buf, size_t n, const char *fmt, ...) { return g_snprintfHook(buf, n, fmt); }
extern "C" void *__cdecl malloc(size_t n) { return g_mallocHook(n); }
extern "C" void __cdecl free(void *p) { g_freeHook(p); }
