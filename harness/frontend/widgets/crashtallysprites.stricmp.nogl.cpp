// Non-LTCG stand-in of the CRT _stricmp (0x244C51, cdecl, outside LTCG) for widgets/crashtallysprites (w48k; the form of
// voptionsselect.stricmp.nogl.cpp). Opaque to LTCG, so the callers of the real CTexDict::Find (texdict.cpp,
// this=ESI as the game) see a clobber-all callee.
static void (*volatile g_w2iClob)();
static const void *volatile g_w2iSink;
static volatile int g_w2iRet;
extern "C" int __cdecl _stricmp(const char *a, const char *b)
{
    g_w2iSink = a;
    g_w2iSink = b;
    g_w2iClob();
    return g_w2iRet;
}
