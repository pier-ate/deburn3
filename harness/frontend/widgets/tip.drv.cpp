// Harness driver for src/frontend/widgets/tip.cpp (ShowHintPanel, 0xEDDC0).
#define FE_WIDGETMGR
#define FE_ALLOC
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#include "widget_standins.h"
#include "fe_setimage.h"
#include "frontend/tip.h"
#include "frontend/scrollbar.h"
#include "frontend/randomunlock.h"
#include "core/textbank.h"
#include "track/texdict.h"
#include "common/align.h"
#include "common/litpool.h"             // m31w: the literal pool as the link finds it (0xEDDC0)
#include "frontend/widgets/feheap.standins.h"


// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_571E20
// g4: &g_textBank escaped again (46 -> 44; esc567 had dropped it at 825 -> 820): it lies in an object whose address the image takes.
void *volatile g_edEscape[] = { &g_frontEndShared.m_spritePool.m_rootNode, &g_hudTextures, &g_textBank };

void CB3TipComponent::UpdateFrame(int arg) {}

void Draw2DSprite(CFeSprite *spr, void *ctx) { g_feSink[0] = (int)spr; }

// 0x2DDF0 CTexDict::Find: this=ESI, name on the stack (ret 4).
CGtTexture *CTexDict::Find(const char *name)
{
    CONV_STACK(name);
    g_feSink[1] = (int)name;
    g_feClob();
    g_feSink[2] = (int)this;
    g_feClob();
    g_feSink[3] = count;
    return (CGtTexture *)g_feSink[4];
}

// 0xF68E0 CFeSprite::SetText: this and 7 more on the stack (ret 0x20), text=EAX, pivot=ECX.
// esc691: W11_SETTEXT_REAL = the real body (tip.settext.cpp includes src/frontend/render/textsprites.cpp).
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

static __declspec(noinline) bool CallAligned(CB3TipComponent *w, int kind, int textId)
{
    ALIGN_PROVIDER();
    return ShowHintPanel(w, kind, textId);
}
extern "C" __declspec(dllexport) bool HarnessEntry(int kind, int textId)
{
    return CallAligned(&g_widgetMgr.m_tip, kind, textId);
}

// ---- the driver of tip.cpp until q2x (tools/filemerge.py) ----
CB3TipComponent g_w548;

extern "C" __declspec(dllexport) void HarnessEntry_C_vt_003AB548(CFeWidget *w)
{
    w->Release();
}
