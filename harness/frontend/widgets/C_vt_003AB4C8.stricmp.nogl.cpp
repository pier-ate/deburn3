// Non-LTCG stand-in of the CRT _stricmp (0x244C51, cdecl, outside LTCG) for C_vt_003AB4C8 (esc690; the esc539 form
// of harness/hud/hud_001.stricmp.nogl.cpp). Opaque to LTCG, so the callers of CTexDict::Find assume it may write
// memory.
static void (*volatile g_c8iClob)();
static const void *volatile g_c8iSink;
static volatile int g_c8iRet;
extern "C" int __cdecl _stricmp(const char *a, const char *b)
{
    g_c8iSink = a;
    g_c8iSink = b;
    g_c8iClob();
    return g_c8iRet;
}
