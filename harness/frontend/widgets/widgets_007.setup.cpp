// Stand-ins for src/frontend/widgets/widgets_007.cpp's Setup (0xE9DA0).
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/loadscreen.h"
#include "cg1/fenode.h"
#include "common/conv.h"
#include "common/xmmparam.h"
#include "render/eatrax.h"      // CFont / CFontGlyph for the SetupFontText game body (esc352)

static void (*volatile g_suClob)();
static volatile int g_suSink[16];
static volatile float g_suFSink[4];
static void *volatile g_suEsc[8];

unsigned short *g_feTextHeap;
bool  g_fe_4A1D44;
float g_fe_571AFC;
CFrontEndRequest g_frontEndRequest;
extern const int kPlayText1[4] = { 0x6da, 0x6db, 0x6dc, 0x6dd };
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_571AFC, g_fe_4A1D44
// esc312: re-escaped g_feTextHeap (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// h13w: g_textBank escapes in the whole-program link; without it 0xE9DA0's label loop loads it before the sprite store (6 -> 0)
struct CTextBank;
extern CTextBank *g_textBank;
void *volatile g_suEscape[] = { &g_frontEndRequest, &g_feTextHeap, &g_textBank };

// 0x1C1530 CGt2dFrame::AddChild: this=EDX, returns the child in EAX (0 children: calls out).
// esc359: the real body (src/cg1/render2d/render2d_005.cpp, a leaf) instead of an opaque call (this was EAX).
CGt2dFrame *CGt2dFrame::AddChild()
{
    CFeBlock *block = kids.heap->freeList;
    if (block) {
        kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        kids.used = block;
    }
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->parent = this;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}
// 0x627B0 FindGoalSlot: req and cur on the stack, plain=AL, key=EDI (callee-pop, ret 8).
int __stdcall FindGoalSlot(CFrontEndRequest *req, int cur, bool plain, int key)
{
    // The real body (src/frontend/loadscreen.cpp): a leaf that touches no XMM register, so callers keep
    // constants in XMM across it (0xEA220).
    CONV_STACK(req);
    CONV_STACK(cur);
    if (plain) {
        for (int i = cur + 1; i < 20; i++)
            if (g_goalCarTable[i] == key || key == 4)
                return i;
    } else {
        int n = *(signed char *)((char *)req + 0x35C);
        int i = 0;
        if (i < n) {
            const int *p = (const int *)((char *)req + 0xE4);
            do {
                int v = *p;
                if (v != -1 && v > cur && (g_goalCarTable[v] == key || key == 4))
                    return ((const int *)((char *)req + 0xE4))[i];
                i++; p++;
            } while (i < n);
        }
    }
    return -1;
}
extern const int g_goalCarTable[20] = { 0 };
// 0x1C0F50 stand-in: the width of a string in a font (leaf).
static float SuMeasureFontText(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}
// 0x1C1B20 CFeSpriteDef::SetupFontText: this=ESI, font=EAX, height=XMM2, five stack arguments, ret 0x14.
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour,
                                 const unsigned short *text, PFN_FeSpriteDraw draw, float height)
{
    // esc352: render2d_005's body (widget_standins.h FE_FONTTEXT_GAMEBODY): convention SAME as the game
    // (height XMM2, ret 0x14) and only a leaf call, so callers keep XMM4+ across it. TU 3954 -> 3811
    // (0xE9DA0 601 -> 557, 0xEB5E0 238 -> 142, 0xEBE20 765 -> 762). The old opaque stand-in (height on the
    // stack, ret 0x18) was best in esc127; an XmmBusy2 form with XMM2 but the opaque g_suClob() call scored
    // 4120 (an opaque call clobbers every XMM: callers lose the values the game keeps across 0x1C1B20).
    float w = SuMeasureFontText(font, text);
    *(const unsigned short **)&invSize.y = text;
    *(CFont **)&invSize.x = font;
    float sw = height * w;
    *(float *)&m_28 = 1.0f / w;
    CVec2 off(*pivot * CVec2(sw, height));
    pos = *anchor - off;
    size = CVec2(sw, height);
    this->colour = *colour;
    this->draw = draw;
}
// esc404: the game's Setup 0xE9DA0 reads g_2dTextDraw[1] from memory ([0x3A7AE0]); this /GL const definition folds
// it to `mov edx,0`. Moving the table into widgets_007.rdata.nogl.cpp (stub entries) gave the memory read but
// Setup went 544 -> 574 in its current first-draft form: retry once Setup's body is closer.
// w52b: now defined in widgets_007.rdata.nogl.cpp (stub entries, memory read as in the game).
