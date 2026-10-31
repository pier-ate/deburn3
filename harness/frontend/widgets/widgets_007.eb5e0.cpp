// Stand-ins for 0xEB5E0 (dds2, from ddc's harness): the CRT _stricmp (0x244C51, non-LTCG, cdecl), Draw2DTextB
// (0x1C51A0, only its address is taken) and the g_fontSmall escape (the game loads it after stores through pointers).
#include "frontend/fesprite.h"

static void (*volatile g_eb5Clob)();
static const void *volatile g_eb5Sink;
static volatile int g_eb5Ret;

extern "C" int __cdecl _stricmp(const char *a, const char *b)
{
    g_eb5Sink = a;
    g_eb5Sink = b;
    g_eb5Clob();
    return g_eb5Ret;
}

void Draw2DTextB(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    g_eb5Sink = spr;
    g_eb5Sink = ctx;
}

struct CFont;
extern CFont *g_fontSmall;
void *volatile g_fontSmallEscape[] = { &g_fontSmall };
