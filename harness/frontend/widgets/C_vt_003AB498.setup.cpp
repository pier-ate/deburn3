// Stand-ins for src/frontend/widgets/C_vt_003AB498.cpp's 0xD0150 Setup: the font global, g_feFade, the
// text-box set-up (0x1C2790, this=ESI, height=XMM6, ret 0x1C) and the real panel set-up (0xFAD30).
#include "frontend/C_vt_003AB498.h"
#include "frontend/screenmgr.h"
#include "net/fesprites.h"
#include "common/conv.h"
#include "common/xmmparam.h"
#include "common/align.h"

static void (*volatile g_s4Lib)();
static volatile int g_s4Sink[16];
static volatile float g_s4F, g_s4F2;
CFont *g_fontSmall;
CFeFade g_feFade;
// esc567 (tools/escprune.py): &g_fontSmall no longer escaped: 0xD0150 92 -> 90, no MATCH lost.
void *volatile g_s4Esc[] = { &g_feFade };

// 0x1C2790 CFeSpriteDef::SetupTextBox: this=ESI, height=XMM6, seven stack arguments, ret 0x1C; aligned frame.
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFeFade *fade,
                                const unsigned short *text, const void *params, int a, int b)
{
    g_s4F = height;
    XmmBusy6();
    g_s4F2 = height;
    CONV_STACK(pos);
    CONV_STACK(pivot);
    CONV_STACK(fade);
    CONV_STACK(text);
    CONV_STACK(params);
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    char *p = (char *)this;
    g_s4Lib();
    g_s4Sink[10] = p[8];
    g_s4Sink[14] = p[10];
    g_s4Sink[11] = p[9];
    g_s4Sink[0] = (int)pos;
    g_s4Sink[2] = (int)pivot;
    g_s4Sink[3] = (int)fade;
    g_s4Sink[4] = (int)text;
    g_s4Sink[5] = (int)params;
    g_s4Sink[6] = a;
    g_s4Sink[7] = b;
}

#include "common/pin.h"
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_s4Sink[12] = (int)spr + (int)ctx; }
#include "../../../src/net/net_004.cpp"
