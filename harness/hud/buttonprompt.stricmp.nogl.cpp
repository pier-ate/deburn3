// Non-LTCG stand-in of the CRT _stricmp (0x244C51, cdecl, outside LTCG) for hud/buttonprompt (esc690; the esc539 form of
// crashstyle.stricmp.nogl.cpp). Opaque to LTCG, so the callers of CTexDict::Find assume it may write memory.
static void (*volatile g_h6iClob)();
static const void *volatile g_h6iSink;
static volatile int g_h6iRet;
extern "C" int __cdecl _stricmp(const char *a, const char *b)
{
    g_h6iSink = a;
    g_h6iSink = b;
    g_h6iClob();
    return g_h6iRet;
}
