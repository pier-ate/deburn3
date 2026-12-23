// Harness driver for src/frontend/widgets/widgets_009.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "frontend/fedraw.h"
#include "frontend/fetextpos.h"
#include "net/fesprites.h"
#include "common/align.h"
#include "common/pin.h"
#include "core/conv.h"

extern "C" int __cdecl _purecall() { return 0; }
void CB3TableComponent::Slot0(int arg) {}
void CB3TableComponent::Release() {}
CB3TableComponent g_w4A8;
int g_feArrowsEnabled;
float g_hudGridRight, g_hudGridLeft;        // 0x54F374, 0x54F394 (written by the HUD set-up)

// The size callbacks are only called through pointers.
typedef CVec2 (*PFN_RowSize)(void *, CFeIconRow *);
typedef CVec2 (*PFN_BoxSize)(void *, CFeIconBox *);
PFN_RowSize volatile g_rowSize = &SizeFeIconRow;
PFN_BoxSize volatile g_boxSize = &SizeFeIconBox;
static volatile float g_sink;

// Stand-ins for the callees of 0xED6C0.
static void (*volatile g_clob9)();
static volatile int g_sink9[8];
static volatile float g_sinkF9[4];
// 0x1C4A60 (sprite=ESI, 8-aligned frame).
// (The real callees use only XMM0/XMM1 and call nothing, so the stand-ins are leaves too.)
void FeSpriteFunc_1C4A60(CFeSpriteDef *spr) { ALIGN_NEED(); g_clob9(); spr->m_28 = 0; g_clob9(); spr->m_2C = 0; }
// 0x1C3380: text and out on the stack, index=EDI, ret 8; returns out (8-aligned frame in the game).
// The real bodies (they are leaves that touch only XMM0/XMM1, so the caller keeps XMM2+ across them).
struct CFeTextMetric { float a, b, c; };
struct CFeTextLayout
{
    char           pad0[8];
    int            lines;               // +0x08
    int            cols;                // +0x0C
    CFeTextMetric *rows;                // +0x10
    CFeTextMetric *colv;                // +0x14
};
// i8x: the sprite is pinned on the stack in both. Without that LTCG proves the caller's widget unchanged and keeps
// &m_18[i] in ESI across the calls (73); the game reloads m_18 and m_18[i] after both. The pin replaces esc400's store
// through an unknown pointer, which hid the same difference in the whole-program link (68 there until render2d_005.cpp
// has the pins as well: 0).
CVec2 * __stdcall FeTextCharPos(CFeSpriteDef *text, CVec2 *out, int index)
{
    CONV_STACK(text);
    CFeTextLayout *lay = *(CFeTextLayout **)&text->textScale;
    if (!lay || index < 0 || index > lay->lines) {
        out->x = 0.0f;
        out->y = 0.0f;
        return out;
    }
    CVec2 r = text->pos;
    float y = r.y;
    for (int i = 0; i < index; i++)
        y = ((CFeTextLayout *)*(CFeTextLayout **)&text->textScale)->rows[i].b + y +
            ((CFeTextLayout *)*(CFeTextLayout **)&text->textScale)->rows[i].a;
    r.x = lay->colv[0].a + r.x;
    r.y = lay->rows[index].a + y;
    *out = r;
    return out;
}
CVec2 * __stdcall FeTextCharSize(CFeSpriteDef *text, CVec2 *out, int index)
{
    CONV_STACK(text);
    CFeTextLayout *lay = *(CFeTextLayout **)&text->textScale;
    if (!lay || index < 0 || index > lay->lines) {
        out->x = 0.0f;
        out->y = 0.0f;
        return out;
    }
    CFeTextMetric *rows = lay->rows;
    CFeTextMetric *cv = lay->colv;
    CVec2 r;
    r.y = rows[index].b;
    r.x = cv[0].b;
    int n = lay->cols;
    for (int i = 1; i < n; i++) {
        r.x += cv[i].a;
        r.x += cv[i].b;
    }
    *out = r;
    return out;
}
// 0xFAD30 CFeSpriteSetup::SetupPanelEx: the real body.
CVec4 g_feWhite;
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_sink9[5] = (int)spr; }
#include "../../../src/net/net_004.cpp"
// 0x48430: the bar draw callback (only its address is used).
struct CHudSprite;
void DrawSplitBar(CHudSprite *spr, void *ctx) { g_sink9[6] = (int)spr; }

// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_hudGridRight, g_hudGridLeft
void *volatile g_w9Escape[] = { &g_w4A8 };

extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    g_w4A8.SetArrows(0);            // 0x81AB8: push 0; mov ecx,0x554900; call
    g_w4A8.SetArrows(which);
    g_w4A8.Func_ED6C0();            // 0x75936: push 0x554900; call
}
