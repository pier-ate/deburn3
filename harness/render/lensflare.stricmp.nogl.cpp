// Non-LTCG stand-in of the CRT _stricmp (0x244C51, cdecl, outside LTCG) for render/lensflare (esc690; the esc539 form of
// harness/hud/crashstyle.stricmp.nogl.cpp). Opaque to LTCG, so the callers of CTexDict::Find assume it may write memory.
static void (*volatile g_r6iClob)();
static const void *volatile g_r6iSink;
static volatile int g_r6iRet;
extern "C" int __cdecl _stricmp(const char *a, const char *b)
{
    g_r6iSink = a;
    g_r6iSink = b;
    g_r6iClob();
    return g_r6iRet;
}
