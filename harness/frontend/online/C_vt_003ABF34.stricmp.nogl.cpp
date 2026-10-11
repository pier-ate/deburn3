// Non-LTCG stand-in of the CRT _stricmp (0x244C51) for src/frontend/online/C_vt_003ABF34.cpp (cdecl).
#include <string.h>
static void (*volatile g_f34iClob)();
static const void *volatile g_f34iSink;
static volatile int g_f34iRet;
extern "C" int __cdecl _stricmp(const char *a, const char *b)
{
    g_f34iSink = a;
    g_f34iSink = b;
    g_f34iClob();
    return g_f34iRet;
}
