// Harness driver for src/frontend/widgets/background.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_ALLOC
#include "widget_standins.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)

CB3BackgroundComponent g_widget;
#include "app/feloader.h"
#include "frontend/femisc.h"
#include "frontend/fesprite.h"
// esc329: re-escaped g_frontEndShared.m_loading (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc312: re-escaped g_movieState (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escape4F0b[] = { &g_frontEnd, &g_movieState, &g_frontEndShared.m_loading };
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { ASM_OPAQUE(); g_feSink[8] = (int)spr; }
void DrawFeBackgroundQuad(CFeQuad *quad, void *ctx) { ASM_OPAQUE(); g_feSink[9] = (int)quad; }
// esc406: 0xBA1C0 stores DrawFeGridQuad (0xF96A0); a distinct body so ICF keeps it apart from 0x90
void DrawFeGridQuad(CFeQuad *quad, void *ctx) { ASM_OPAQUE(); g_feSink[9] = (int)quad + 1; }
// 0x14FB0 OpenMovieSound (this on the stack, ret 4) and 0x151D0 OpenMovieFile (this=ESI).
bool CB3FrontEnd::OpenMovieSound() { CONV_STACK_THIS(); g_feSink[14] = (int)this; g_feClob(); return g_feSink[10] != 0; }
bool CB3FrontEnd::OpenMovieFile() { g_feSink[11] = (int)this; g_feClob(); g_feSink[13] = (int)this; return g_feSink[12] != 0; }
// 0x1C57C0 Setup: this=ESI, out=EAX, size=ECX, pivot=EDI, anchor/colour on the stack (ret 8).
// The real body (render2d/batch2d, MATCH): a sink body gave regs[eax ecx] + 3 stack args (esc209 standinaudit).
void __stdcall SetupMovieSprite(CFeSpriteDef *out, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot,
                             const CVec2 *size, const CXmvMovie *movie)
{
    CONV_STACK(anchor);
    CONV_STACK(colour);
    const CMovieFrame *vp = movie->Picture();
    out->invSize = CVec2((float)vp->m_width, (float)vp->m_height) / CVec2((float)vp->m_width, (float)vp->m_height);
    out->source = movie;
    *((unsigned char *)out + 0x34) = 0;
    out->pos = *anchor - *size * *pivot;
    out->size = *size;
    out->colour = *colour;
    out->draw = DrawMovieSprite;
}
void *volatile g_escape4F0[] = { &g_gridTexture, &g_frontEndShared.m_colourF0, &g_frontEndShared.m_spritePool.m_rootNode, &g_backdropTexture, &g_frontEndShared.m_white };

// 0x1C1930 Draw2DSprite and 0x1C19A0 CFeSprite::SetImage (the real body).
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_feSink[7] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"

// The game's callers hold 8-aligned locals (realign16 frames).
static __declspec(noinline) void AlignedCaller()
{
    FE_ALIGNED_FRAME();
    g_widget.LayPattern();
    g_widget.Start(g_feSink[6]);
}
// FadePatternTo's game callers pass t on the stack (-1.0f from the car-show screens).
static __declspec(noinline) void BA1C0Caller()
{
    FE_ALIGNED_FRAME();
    g_widget.FadePatternTo((float)g_feSink[5]);
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    AlignedCaller();
    BA1C0Caller();
    CFeWidget *volatile vw = &g_widget;  // slot 0 is only called through the vtable
    vw->UpdateFrame(g_feSink[6]);
    g_widget.FadeTo((float)g_feSink[7]);
    g_widget.Open(g_feSink[6]);          // 0xB9620 (p563)
    g_widgetMgr.m_background.Close();         // e.g. 0x787C0: this in EAX
}
