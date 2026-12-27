// Non-LTCG stand-in of the CRT _stricmp (0x244C51, cdecl, outside LTCG) for hud/crashstyle (esc539). Opaque to LTCG,
// so the callers of CTexDict::Find assume it may write memory and reload g_hudTextures after each Find, as
// CB3HUDCrashStyle::Init 0x4F020 does (the naked /GL copy in hud_standins.h let ours keep it in ESI).
static void (*volatile g_h1iClob)();
static const void *volatile g_h1iSink;
static volatile int g_h1iRet;
extern "C" int __cdecl _stricmp(const char *a, const char *b)
{
    g_h1iSink = a;
    g_h1iSink = b;
    g_h1iClob();
    return g_h1iRet;
}
