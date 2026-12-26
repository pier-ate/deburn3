// Harness driver for src/frontend/widgets/widgets_011.cpp (Func_EDDC0, 0xEDDC0).
#define FE_WIDGETMGR
#define FE_ALLOC
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#include "widget_standins.h"
#include "fe_setimage.h"
#include "frontend/C_vt_003AB548.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/randomunlock.h"
#include "core/textbank.h"
#include "track/texdict.h"
#include "common/align.h"
#include "common/litpool.h"             // m31w: the literal pool as the link finds it (0xEDDC0)
#include "frontend/widgets/feheap.standins.h"

extern float g_fe_571E20;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_571E20
// g4: &g_textBank escaped again (46 -> 44; esc567 had dropped it at 825 -> 820): it lies in an object whose address the image takes.
void *volatile g_edEscape[] = { &g_feFade.m_texDict.m_textureId, &g_hudTextures, &g_textBank };

void C_vt_003AB548::Slot0(int arg) {}

void Draw2DSprite(CFeSprite *spr, void *ctx) { g_feSink[0] = (int)spr; }

// 0x2DDF0 CTexDict::Find: this=ESI, name on the stack (ret 4).
CTexture *CTexDict::Find(const char *name)
{
    CONV_STACK(name);
    g_feSink[1] = (int)name;
    g_feClob();
    g_feSink[2] = (int)this;
    g_feClob();
    g_feSink[3] = count;
    return (CTexture *)g_feSink[4];
}

// 0xF68E0 CFeSprite::SetText: this and 7 more on the stack (ret 0x20), text=EAX, pivot=ECX.
// esc691: W11_SETTEXT_REAL = the real body (widgets_011.settext.cpp includes src/frontend/render/render_004.cpp).
#define W11_SETTEXT_REAL
#ifndef W11_SETTEXT_REAL
void CFeSprite::SetText(const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, const CVec4 *colour2, float height, float scale, const unsigned short *text, unsigned char flags, float maxWidth)
{
    ALIGN_NEED();
    CONV_STACK_THIS(); CONV_STACK(pos); CONV_STACK(colour); CONV_STACK(colour2); CONV_STACK(height);
    CONV_STACK(scale); CONV_STACK(flags); CONV_STACK(maxWidth);
    g_feSink[14] = (int)text;
    g_feSink[15] = (int)pivot;
    g_feClob();
    this->pos = *pos;
    this->colour = *colour;
    this->colour.w = colour2->w + height + scale + maxWidth + flags;
}
#endif

static __declspec(noinline) bool CallAligned(C_vt_003AB548 *w, int kind, int textId)
{
    ALIGN_PROVIDER();
    return Func_EDDC0(w, kind, textId);
}
extern "C" __declspec(dllexport) bool HarnessEntry(int kind, int textId)
{
    return CallAligned(&g_widgetMgr.m_w4AA0, kind, textId);
}

// ---- the driver of C_vt_003AB548.cpp until q2x (tools/filemerge.py) ----
C_vt_003AB548 g_w548;

extern "C" __declspec(dllexport) void HarnessEntry_C_vt_003AB548(CFeWidget *w)
{
    w->Release();
}
