// Stand-ins for the 2D library's text metrics (0x1C3380, 0x1C34A0; render2d_005, not decompiled).
#include "frontend/fetextpos.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"

static void (*volatile g_tpClob)();
static volatile int g_tpSink[8];
static volatile float g_tpF, g_tpF2;

// 0x1C3380: text and out on the stack, index=EDI, ret 8; returns out.
CVec2 * __stdcall FeTextCharPos(CFeSpriteDef *text, CVec2 *out, int index)
{
    CONV_STACK(text);
    CONV_STACK(out);
    g_tpSink[0] = index;
    g_tpClob();
    g_tpSink[1] = index;
    out->x = (float)g_tpSink[2];
    out->y = (float)g_tpSink[3];
    return out;
}

// 0x1C34A0: out=EAX, index=EDX, text on the stack, ret 4; returns out.
CVec2 * __stdcall FeTextCharSize(CFeSpriteDef *text, CVec2 *out, int index)
{
    CONV_STACK(text);
    g_tpSink[6] <<= g_tpSink[7];        // busy ECX: index takes EDX
    g_tpSink[4] = index;
    out->x = (float)index;
    out->y = (float)g_tpSink[5];
    return out;
}

// 0xEDAF0 C_vt_003AB550::Func_EDAF0: this on the stack, mode=AL, text=ECX, a8=XMM6 (XmmBusy6),
// five more on the stack, ret 0x18.
#include "frontend/widgetmgr.h"
bool C_vt_003AB550::Func_EDAF0(bool mode, int text, const CVec2 *textPos, const CVec2 *textPivot,
                               float height, float a8, int a9, int a10)
{
    g_tpF = a8;
    XmmBusy6();                         // a8 = XMM6 (passed through to 0x1C2790; esc3)
    g_tpF2 = a8;
    CONV_STACK_THIS();
    CONV_STACK(textPos);
    CONV_STACK(textPivot);
    CONV_STACK(height);
    CONV_STACK(a9);
    CONV_STACK(a10);
    g_tpSink[0] = mode;
    g_tpSink[1] = text;
    g_tpClob();
    g_tpSink[2] = (int)textPos + (int)textPivot + a9 + a10 + (int)height;
    return g_tpSink[3] != 0;
}
