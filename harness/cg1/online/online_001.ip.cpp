// Real IpFromString (0xFBDD0) as the callee of the online_001 link functions, with CRT stubs.
#include <stdio.h>
#include <stdarg.h>
#include "common/pin.h"
#include "../../../src/net/net_009.cpp"

static int CrtSink(const char *s) { return *s; }
static int (*volatile g_crt)(const char *) = CrtSink;
extern "C" int __cdecl sscanf(const char *s, const char *f, ...) { return g_crt(s) + g_crt(f); }
extern "C" int __cdecl _snprintf(char *b, size_t n, const char *f, ...) { return g_crt(b) + g_crt(f) + (int)n; }
PIN_FUNC(sscanf);
PIN_FUNC(_snprintf);
