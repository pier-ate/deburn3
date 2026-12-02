// deburn3 web build: MSVC C runtime names (and a few compiler intrinsics) the game and the port use, mapped onto the
// Emscripten libc or implemented in port/web/platform/crt.cpp. Force-included into every web TU
// (port/web/include/webprelude.h), so src/ compiles unchanged.
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include <alloca.h>
#include <wchar.h>

#ifdef __cplusplus
extern "C" {
#endif

int strcasecmp(const char *a, const char *b);
int strncasecmp(const char *a, const char *b, size_t n);
#define _snprintf_s(b, n, c, ...) snprintf((b), (n), __VA_ARGS__)
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
#define stricmp strcasecmp
#define strnicmp strncasecmp
#define _strdup strdup
#define _alloca alloca
#define _isnan isnan
#define _finite isfinite
#define _hypot hypot
#define _hypotf hypotf
#define _copysign copysign
#define _chgsign(x) (-(x))
#define _fileno fileno
#define _unlink unlink
#define _access access
#define _getcwd getcwd
#define _mkdir(p) mkdir((p), 0777)
#define _strlwr PortStrLwr
#define _strupr PortStrUpr
#define strlwr PortStrLwr
#define strupr PortStrUpr
#define _itoa PortItoa
#define itoa PortItoa
#define _ltoa PortItoa
#define _ultoa PortUltoa
#define _aligned_malloc(n, a) PortAlignedMalloc((n), (a))
#define _aligned_free free
#define _countof(a) (sizeof(a) / sizeof((a)[0]))
#define _MAX_PATH 260
#define _MAX_FNAME 256
#define _MAX_EXT 256
#define _MAX_DIR 256
#define _MAX_DRIVE 3
#define __noop(...) ((void)0)
#define _rotl(v, s) ((unsigned)(((unsigned)(v) << ((s) & 31)) | ((unsigned)(v) >> ((32 - ((s) & 31)) & 31))))
#define _rotr(v, s) ((unsigned)(((unsigned)(v) >> ((s) & 31)) | ((unsigned)(v) << ((32 - ((s) & 31)) & 31))))
#define _byteswap_ulong __builtin_bswap32
#define _byteswap_ushort __builtin_bswap16

int _snprintf(char *buf, unsigned int count, const char *fmt, ...);     // MSVC semantics: no terminator when
int _vsnprintf(char *buf, unsigned int count, const char *fmt, va_list ap);   // full, -1 when truncated
// _exit from a pthread does not end the process under Emscripten 7 (PROXY_TO_PTHREAD: the other workers keep Node
// alive; build/web/probe/exit.cpp); exit() does (crt.cpp: emscripten_force_exit)
_Noreturn void PortWebExit(int status);
#define _exit(status) PortWebExit(status)
void _mm_setcsr(unsigned int csr);          // the SSE control word: ignored (no DAZ / FTZ on wasm); Emscripten's
                                            // xmmintrin.h has _mm_getcsr (round to nearest, no flush)
char *PortStrLwr(char *s);
char *PortStrUpr(char *s);
char *PortItoa(int v, char *buf, int radix);
char *PortUltoa(unsigned long v, char *buf, int radix);
void *PortAlignedMalloc(size_t n, size_t a);
// Wide strings are 16-bit here (wchar_t = unsigned short, as with VC's /Zc:wchar_t-); the Emscripten libc's wide
// functions work on 32-bit units, so the ones the game and the port use are 16-bit versions (crt.cpp).
size_t PortWcslen16(const wchar_t *s);
#define wcslen(s) PortWcslen16(s)
int _wcsicmp(const wchar_t *a, const wchar_t *b);
int _wcsnicmp(const wchar_t *a, const wchar_t *b, size_t n);
int _vsnwprintf(wchar_t *b, size_t n, const wchar_t *fmt, va_list ap);
int _snwprintf(wchar_t *b, size_t n, const wchar_t *fmt, ...);

// The x87 / SSE control words. WebAssembly has one floating-point mode: round to nearest, denormals kept, no
// exceptions, no precision control. _controlfp records what the game asks for and reports it back; DAZ / FTZ
// (_DN_FLUSH, the game sets it) cannot be honoured (docs/research/pc-port-web.md "Floating point").
#define _MCW_DN 0x03000000
#define _DN_SAVE 0x00000000
#define _DN_FLUSH 0x01000000
#define _MCW_EM 0x0008001f
#define _EM_INVALID 0x00000010
#define _EM_DENORMAL 0x00080000
#define _EM_ZERODIVIDE 0x00000008
#define _EM_OVERFLOW 0x00000004
#define _EM_UNDERFLOW 0x00000002
#define _EM_INEXACT 0x00000001
#define _MCW_RC 0x00000300
#define _RC_NEAR 0x00000000
#define _MCW_PC 0x00030000
#define _PC_24 0x00020000
#define _PC_53 0x00010000
#define _PC_64 0x00000000
unsigned int _controlfp(unsigned int newValue, unsigned int mask);
unsigned int _control87(unsigned int newValue, unsigned int mask);
unsigned int _clearfp(void);
unsigned int _statusfp(void);
#define _fpreset() ((void)0)

#ifdef __cplusplus
}
#endif
