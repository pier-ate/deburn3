// Non-LTCG stand-in of the CRT _stricmp (0x244C51, cdecl, outside LTCG) for hudsigns (esc690; the esc539 form of
// crashstyle.stricmp.nogl.cpp). Opaque to LTCG, so the callers of CTexDict::Find assume it may write memory.
static void (*volatile g_hsiClob)();
static const void *volatile g_hsiSink;
static volatile int g_hsiRet;
extern "C" int __cdecl _stricmp(const char *a, const char *b)
{
    g_hsiSink = a;
    g_hsiSink = b;
    g_hsiClob();
    return g_hsiRet;
}
