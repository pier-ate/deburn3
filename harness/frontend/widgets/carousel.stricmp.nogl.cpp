// Non-LTCG stand-in of the CRT _stricmp (0x244C51, cdecl, outside LTCG) for C_vt_003AB4E0 (esc690; the esc539 form
// of harness/hud/crashstyle.stricmp.nogl.cpp). Opaque to LTCG, so the callers of CTexDict::Find assume it may write
// memory.
static void (*volatile g_e0iClob)();
static const void *volatile g_e0iSink;
static volatile int g_e0iRet;
extern "C" int __cdecl _stricmp(const char *a, const char *b)
{
    g_e0iSink = a;
    g_e0iSink = b;
    g_e0iClob();
    return g_e0iRet;
}
