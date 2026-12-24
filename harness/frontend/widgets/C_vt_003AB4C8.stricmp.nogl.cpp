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

// m28w: SetItem 0xEF600's last three undefined names, which all fell on the one unresolved address (score 4 with every
// instruction right).
struct CTextBank;
CTextBank *g_textBank;                                          // 0x004D532C
extern const unsigned short g_feEllipsis[2] = { 0x2026, 0 };    // 0x00398E18
struct CFeSpriteDef;
struct CFeTextCtx;
void Draw2DTextB(CFeSpriteDef *, CFeTextCtx *)                  // 0x001C51A0
{
    g_c8iClob();
}
