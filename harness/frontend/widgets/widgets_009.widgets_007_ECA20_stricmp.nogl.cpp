// Non-LTCG stand-in of the CRT _stricmp (0x244C51, cdecl, outside LTCG) for 0xEB5E0 (esc359: moved out of
// widgets_007.eb5e0.cpp, where /GL gave it EAX/ECX register params).
static void (*volatile g_w7iClob)();
static const void *volatile g_w7iSink;
static volatile int g_w7iRet;
extern "C" int __cdecl _stricmp(const char *a, const char *b)
{
    g_w7iSink = a;
    g_w7iSink = b;
    g_w7iClob();
    return g_w7iRet;
}
