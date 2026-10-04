// Harness driver for src/frontend/widgets/C_vt_003AB4C0.cpp.
#include "frontend/C_vt_003AB4C0.h"
#include "cg1/fenode.h"
#include "render/eatrax.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"
#include "common/xmmparam.h"
#include "common/align.h"

void C_vt_003AB4C0::Slot0(int arg) { g_feSink[6] = arg; }
C_vt_003AB4C0 g_w4C0;
CFeHelpText g_fe_46889C;
float g_fe_570848, g_fe_570868, g_fe_57087C;
CVec4 g_fe_5578B0;
CFont *g_font;
void *volatile g_escape4C0[] = { &g_fe_46889C, &g_fe_570848, &g_fe_570868, &g_fe_57087C, &g_fe_5578B0, &g_font };
void DrawHelpBox(CFeSpriteDef *spr, void *ctx) { g_feSink[3] = (int)spr; }

// 0xCA090 SetHelp: this=EAX, help=EBX (two longer-lived locals take ESI/EDI), width=XMM0, list and b on the stack.
static volatile int g_sk[16];
static volatile float g_sf[16];
void C_vt_003AB4C0::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, int b)
{
    ALIGN_NEED();
    CONV_STACK(list);
    CONV_STACK(b);
    g_sf[11] = width;
    g_sk[2] = (int)this + m_layer;
    int x = g_sk[12] + 1;
    int y = g_sk[12] + 2;
    g_feClob();
    g_sk[13] = x + (int)list + b;
    g_sk[14] = y + (int)help->text;
    g_feClob();
    g_sk[15] = x + y + (int)help;
}

extern "C" __declspec(dllexport) void HarnessEntry(const unsigned short *text, bool a, bool b, float w)
{
    ALIGN_PROVIDER();
    g_w4C0.SetHelpOne(text, b ? 1 : 0, w);
    g_w4C0.UpdateBounds();
    g_w4C0.SetText(text, a, b, w);
}

// 0x1C0FE0 MeasureFontAdvance: the real body (font=EDI, text=EDX, result XMM0).
float MeasureFontAdvance(const CFont *font, const unsigned short *text)
{
    float w = font->Find(*text)->advance;
    for (text++; *text; text++)
        w = font->Find(*text)->advance + w;
    return font->texSize.x * w;
}
