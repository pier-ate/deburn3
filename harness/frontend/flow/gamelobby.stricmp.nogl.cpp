// Non-LTCG stand-in of the CRT _stricmp (0x244C51) for src/frontend/flow/gamelobby.cpp (cdecl).
#include "cg1/lobbyclient.h"
static void (*volatile g_stricmpClob)();
static const void *volatile g_stricmpSink;
static volatile int g_stricmpRet;
int _stricmp(const char *a, const char *b)
{
    g_stricmpSink = a;
    g_stricmpSink = b;
    g_stricmpClob();
    return g_stricmpRet;
}
