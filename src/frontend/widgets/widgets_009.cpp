// Icon-row size callbacks and CB3TableComponent helpers (config/tu_split.csv tu 325,
// 0xED680-0xED960, .CRT$XCU segment 307: headers H1 H2 H3 H5 H4 H6).
//
// 0xED680 / 0xED6A0 are the "size" halves of the {draw, size, data} records that the 2D text
// layout (0x1C4BF2) calls for inline icons: `CVec2 size(text, data)`, cdecl through a pointer,
// result in a hidden slot. They are installed next to the draw callbacks 0xED530
// (DrawFeIconRow, widgets_008) and 0xED280 (widgets_007) by 0xA2B0D and 0xA2AB7/0xB1E16.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "frontend/fedraw.h"

#include "core/conv.h"
#include "frontend/fetextpos.h"
#include "net/fesprites.h"

// ---- widgets_008.cpp until q2x (tools/filemerge.py) ----
// m25w: a 16-aligned size / position pair, as two of them lie in the game's frame.
struct __declspec(align(16)) SFeIconBounds
{
    CVec2 size;
    CVec2 pos;
};

// FUNCTION: 0x000ed530  (m25w MATCH 4 -> 0, plain C++: the frame holds TWO 16-aligned {size, pos} pairs, the first with
// the anchor offset and the draw position, the second with only pos used (the game's 8-byte hole at [esp+0x20]); fields
// written one by one, no reference to `cur.pos`; `* one` keeps the scale the first factor. One pair alone: 21.)
void DrawFeIconRow(const CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row)
{
    SFeIconBounds cur, work;
    work.pos = *pos;
    float one = 1.0f;
    const CVec2 &scale = row->scale;
    cur.size.x = (scale.x * one) * size->x;
    cur.size.y = scale.y * size->y;
    cur.pos = cur.size;
    CVec2 right(cur.pos.x + work.pos.x, work.pos.y + cur.pos.y);
    work.pos.x = row->scale.x * 18.0f;
    work.pos.y = row->scale.y * 12.0f;
    cur.pos = work.pos;
    work.pos.x = right.x - cur.pos.x;
    work.pos.y = right.y - cur.pos.y;
    cur.pos = work.pos;
    cur.pos.x = cur.pos.x + 18.0f - 1.0f - row->spacing;
    cur.pos.y = cur.pos.y + 1.0f;
    for (int i = 0; i < row->count; i++) {
        DrawFeIcon(&cur.pos, size, a, b, row);
        cur.pos.x = cur.pos.x - row->spacing - 2.0f;
    }
}
// ---- end of it ----

extern int g_feArrowsEnabled;           // 0x004A1D70
extern float g_hudGridRight;            // 0x0054F374
extern float g_hudGridLeft;             // 0x0054F394
struct CHudSprite;
void DrawSplitBar(CHudSprite *spr, void *ctx);        // 0x48430
void FeSpriteFunc_1C4A60(CFeSpriteDef *spr);        // 0x1C4A60 (sprite=ESI)

// FUNCTION: 0x000ed680
// The fixed size of one icon of a row (pairs with DrawFeIconRow 0xED530).
CVec2 SizeFeIconRow(void *text, CFeIconRow *row)
{
    return CVec2(18.0f, 12.0f);
}

// FUNCTION: 0x000ed6a0
// The size stored in the record (pairs with the draw callback 0xED280).
CVec2 SizeFeIconBox(void *text, CFeIconBox *box)
{
    return CVec2(box->size.x, box->size.y);
}

// FUNCTION: 0x000ed6c0 ?Func_ED6C0@CB3TableComponent@@QAEXXZ (i7x 20 -> MATCH: the row index set by an if / else. Older: h13w 56 -> 20: k after white, kx named in front of
// the loop, k * 19 written in the loop, inv named, x stored first (climber, about 1,800 variants; the notes below say these
// forms were worse one at a time). Left: the game's `movzx edi,al` for i with the bound loaded before the shift: 72 forms of
// the index and bound, none gives it. Older: esc627 57 -> 56: invSize->y written
// before ->x (h4l 56 unchanged: invSize through an inlined setter or a (w, h, k) helper, y first 56, x first 57; the row
// index through an inlined helper with its argument read first, a uchar or unsigned local 56) (the game stores +0x20 first; both orders keep k*38/k*19 in the wrong homes: the game XMM6 = k*38 and
// [esp+0xc] = k*19, ours the reverse); `(flags & 0x10) == 0` for i 59, the bound read first 56; esc610 73 -> 58: invSize through a named
// `CVec2 *invSize` (SetRowType 0xE3F20's slot form; with ky/kx/inv locals 77-85); esc400 140 -> 96 -> 73: the CharPos/CharSize
// stand-ins store through an unknown pointer (`*g_wild9 = 0`), so the caller reloads m_18 and m_18[i] after each call as
// the game does (with the real-body leaves LTCG kept &m_18[i] in ESI); k*38 / k*19 written inline in the two products
// (no k19/k38 locals: the game's k19 lands in [esp+0xc] after the white stores, k38 in XMM6). Left: the two invSize
// stores sink below Place's stores in ours (game: right after the products, 1/sz.x in XMM1), and `i` misses the game's
// `movzx edi,al` (ours computes in EAX then copies). Variants esc400: k38 declared first, white before k, `inv` local:
// all worse than the inline products.)
// Before esc400: conventions, frame size (0x44, via CFeSprite::Place with named locals), this=EBX, i=EDI agreed.
// Tried then: real CharPos/CharSize bodies as stand-ins (leaves; clobbering stand-ins spill x/y), ESI-param 1C4A60 stand-in
// via two opaque calls, Place helper, k19/k38 locals, escaping the widget.
// f9d: the game's pre-header computes k*19 first (in k's own register, then spilled to [esp+0xc]) and k*38 in the
// copy (XMM6), while its loop stores +0x20 (the k*38 product) first; ours computes k*38 first. k19/k38 locals before
// or after `white` with either store order 83-87, an `inv` local 77, spr->invSize.x/.y direct 73, a CVec2
// constructor 98, x before y 57. Index forms for the missing `movzx edi,al`: uchar local, bitfield view, forceinline
// helper taking uchar, bound local (all 56: VC narrows them the same), bool `!` 59, unsigned i 60.
// Re-lays out the box's sprites after the text changed: the panel takes the text sprite's rect
// (m_flags 2), or the row sprites (m_flags 8) are placed one per text line under it with their
// text scale refreshed.
void CB3TableComponent::Func_ED6C0()
{
    CONV_STACK_THIS();
    FeSpriteFunc_1C4A60((CFeSpriteDef *)m_0c);
    unsigned flags = m_flags;
    if (flags & 1) {
        if (flags & 2) {
            CFeSpriteDef *text = (CFeSpriteDef *)m_0c;
            CVec2 zero(0.0f, 0.0f);
            ((CFeSpriteSetup *)m_10)->SetupPanelEx(&text->pos, &zero, &text->size, 0x1F, 0);
            return;
        }
        if (flags & 8) {
            int i;                          // i7x: an if / else, as in Func_ED140 (20 -> 0)
            if (flags & 0x10)
                i = 0;
            else
                i = 1;
            if (i < ((int *)m_20)[2]) {
                CVec2 pv(0.0f, 0.0f);
                CVec4 white;
                white.x = 1.0f;
                white.y = 1.0f;
                white.z = 1.0f;
                white.w = 1.0f;
                float k = 1.0f / ((g_hudGridRight - g_hudGridLeft) * 32.0f);
                float kx = k * 38.0f;
                do {
                    float one = 1.0f;
                    float x = m_18[i]->pos.x;
                    CVec2 at;
                    float y = FeTextCharPos((CFeSpriteDef *)m_0c, &at, i)->y;
                    CVec2 sz = m_18[i]->size;
                    CVec2 cs;
                    float h = FeTextCharSize((CFeSpriteDef *)m_0c, &cs, i)->y;
                    CFeSpriteDef *spr = m_18[i];
                    sz.y = h;
                    CVec2 anchor(x, y);
                    float inv = one / sz.x;
                    CVec2 *invSize = &spr->invSize;     // esc610 slot form (0xE3F20): 73 -> 58
                    float ix = inv * kx;                // two statements: the game multiplies by kx before h
                    invSize->x = ix * h;
                    invSize->y = h * inv * (k * 19.0f);
                    ((CFeSprite *)spr)->Place(anchor, pv, sz, white, (PFN_FeSpriteFn)DrawSplitBar);
                    i++;
                } while (i < ((int *)m_20)[2]);
            }
        }
    }
}

// FUNCTION: 0x000ed8a0
void CB3TableComponent::SetArrows(int which)
{
    CVec4 on;
    on.x = 1.0f;
    on.y = 1.0f;
    on.z = 1.0f;
    on.w = 1.0f;
    CVec4 dim;
    dim.x = 1.0f;
    dim.y = 1.0f;
    dim.z = 1.0f;
    dim.w = 0.5f;
    if (g_feArrowsEnabled) {
        switch (which) {
        case 0:
            m_arrow0->colour = on;
            m_arrow1->colour = on;
            break;
        case 1:
            m_arrow0->colour = on;
            m_arrow1->colour = dim;
            break;
        case 2:
            m_arrow0->colour = dim;
            m_arrow1->colour = on;
            break;
        }
    }
}
