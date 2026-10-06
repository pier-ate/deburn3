// Front-end widget C_vt_003AB5A8 (config/tu_split.csv tu 307, 0xCD780-0xD0150, .CRT$XCU segment
// 292: headers H1 H2 H3 H5 H4 H6 H7). 28 functions; only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/C_vt_003AB5A8.h"
#include "frontend/femisc.h"
#include "core/conv.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fedraw.h"
#include "cg1/wstring.h"
#include "cg1/fenode.h"
#include "core/vec2.h"
#include "vehicle/collisionhull.h"      // Vec4Min
#include "net/fesprites.h"
#include "frontend/fecommon.h"          // g_feTextureId
#include "frontend/feheap.h"
#include "core/textbank.h"             // g_textBank
#include "net/netsession_min.h"          // g_netEventSink
#include "audio/musicplayerdata.h"       // g_language
#include "frontend/online/screens_C_vt_003ABF04.h" // g_feTextHeap

// 0x1C4A60 (sprite=ESI, caller-pop, an 8-aligned frame): render2d_005, not declared yet.
void FeSpriteFunc_1C4A60(CFeSpriteDef *spr);

// FUNCTION: 0x000cdcb0
// Per-frame update while the screen is idle: blinks the cursor flag every half second, then
// rebuilds the shown text (masked with '*' when the widget hides its input) and redraws it.
// arg is a float on the stack (virtual slot 0 keeps the int declaration).
void C_vt_003AB5A8::Slot0(int arg)
{
    if (g_feScreenPhase == 5) {
        float dt = *(float *)&arg;
        float t = Raw<float>(0x20) + dt;
        Raw<float>(0x20) = t;
        if (t > 0.5f) {
            Raw<bool>(0x1E) = !Raw<bool>(0x1E);
            t -= 0.5f;
            Raw<float>(0x20) = t;
        }
        int n = (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC)) + 1;
        if (n > 0) {
            WStrNCpy(Raw<UTF16 *>(0x30D8), Raw<UTF16 *>(0x30CC), n);
            if (Raw<bool>(0x1C)) {
                int i = 0;
                while (i < (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC))) {
                    Raw<UTF16 *>(0x30D8)[i] = '*';
                    i++;
                }
                Raw<UTF16 *>(0x30D8)[i] = 0;
            }
        } else {
            *Raw<UTF16 *>(0x30D8) = 0;
        }
        Func_CFF40();
    }
}

// FUNCTION: 0x000cdd80
// Slot 1: free the two sprites and flag the music player (0x411C18).
void C_vt_003AB5A8::Release()
{
    m_active = false;
    if (m_48)
        g_feTexDict.Free(m_48, m_layer);
    if (m_4C)
        g_feTexDict.Free(m_4C, m_layer + 1);
    m_48 = 0;
    m_4C = 0;
    g_fe_411C18 = true;
}

// FUNCTION: 0x000cddd0 ?Func_CDDD0@C_vt_003AB5A8@@QAEX_NH@Z (NONMATCHING only the hide path on screen phase 5: the game tests a|b from eax/ecx (loaded a first) and copies them to esi/ebx only on the taken path, mine loads b,a straight into ebx/esi; tried: a||b||c, (a|b)||c, lazy c reload, c local)
// Shows (show) or hides the music-player panel; hiding re-selects the page and, on screen phase 5,
// puts the prompt widget (g_widgetMgr+0xD80) back to the hint saved at +0x3210.
void C_vt_003AB5A8::Func_CDDD0(bool show, int arg)
{
    g_fe_411C18 = !show;
    if (show) {
        if (m_active)
            Release();
        Func_CDAD0(arg);
        if (g_feCurrentScreen == &g_screenMgr.m_s3810) {
            Raw<void *>(0x35C) = 0;
            Raw<bool>(0x1FA1) = false;
        } else {
            Raw<void *>(0x35C) = (void *)DrawFeIcon;
            Raw<bool>(0x1FA1) = true;
        }
        FeSpriteFunc_1C4A60(m_4C);
        CFeIdPair pg = g_fePageIds[6];
        m_page = pg;
        Func_CF0D0(true, pg.type, pg.index);
        if (g_widgetMgr.m_w0D80.m_active) {
            Raw<int>(0x3210) = g_widgetMgr.m_w0D80.Raw<int>(0x10);
            Raw<int>(0x3214) = g_widgetMgr.m_w0D80.Raw<int>(0x14);
            Raw<int>(0x3218) = g_widgetMgr.m_w0D80.Raw<int>(0x18);
            if (g_widgetMgr.m_w0D80.m_active) {
                CFeWidget *prompt = &g_widgetMgr.m_w0D80;
                prompt->Release();
            }
            g_widgetMgr.m_w0D80.Func_D4700(0x40000104, 0, 0xF);
        } else {
            Raw<int>(0x3210) = 0;
            Raw<int>(0x3214) = 0;
            Raw<int>(0x3218) = 0;
            g_widgetMgr.m_w0D80.Func_D4700(0x40000104, 0, 0xF);
        }
    } else {
        Func_CF0D0(false, m_page.type, m_page.index);
        if (m_active)
            Release();
        if (g_feScreenPhase == 5) {
            int a = Raw<int>(0x3210);
            int b = Raw<int>(0x3214);
            if ((a | b) != 0 || Raw<int>(0x3218) != 0) {
                int c = Raw<int>(0x3218);
                if (g_widgetMgr.m_w0D80.m_active) {
                    CFeWidget *prompt = &g_widgetMgr.m_w0D80;
                    prompt->Release();
                }
                g_widgetMgr.m_w0D80.Func_D4700(a, b, c);
            } else if (g_widgetMgr.m_w0D80.m_active) {
                g_widgetMgr.m_w0D80.Release();
            }
        }
    }
}

// FUNCTION: 0x000cd780
// HAND-ASM: 0xCD7B6 `cmp eax,0` (the compiler emits test), `cmovne eax,[esp+8]` (VC 7.1 never
// emits cmov) and the byte store/reload of the flag at [esp+7].
bool FeVec4Equal(const CVec4 &a, const CVec4 &b)
{
#if defined(_M_IX86)
    CVec4 d;
    d.v = _mm_sub_ps(b.v, a.v);
    const CVec4 *pd = &d;
    int one = 1;
    bool differs;
    __asm {
        mov     esi, pd
        xorps   xmm0, xmm0
        cmpneqps xmm0, [esi]
        movmskps eax, xmm0
        cmp     eax, 0
        cmovne  eax, one
        mov     differs, al
    }
    if (!differs)
        return true;
    return false;
#else
    __m128 d = _mm_sub_ps(b.v, a.v);
    return _mm_movemask_ps(_mm_cmpneq_ps(_mm_setzero_ps(), d)) == 0;
#endif
}

// FUNCTION: 0x000cd7d0
int CFeIdPair::Is(int t, int i) const
{
    CONV_STACK(t);
    CONV_STACK(i);
    if (type == t && index == i)
        return 1;
    return 0;
}

// Keyboard glyph atlas: per language an 8-float table (4 glyph origins), the glyph sizes and the
// atlas sizes (all .data at 0x407960-0x407A3C, never written). The UV rects land at 0x570E80.
struct SFeGlyphUv { CVec2 min, max; };
float g_feGlyphOrigins[6][8] = {
    { 0, 0, 0, 16, 31, 33, 1, 33 },
    { 15, 0, 15, 16, 31, 33, 1, 33 },
    { 30, 0, 30, 16, 31, 33, 1, 33 },
    { 45, 0, 45, 16, 31, 33, 1, 33 },
    { 60, 0, 60, 16, 31, 33, 1, 33 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
};
float g_feGlyphSize[8] = { 13, 15, 13, 15, 28, 28, 28, 28 };
float g_feAtlasSize[8] = { 128, 32, 128, 32, 128, 64, 128, 64 };
SFeGlyphUv g_feGlyphUv[4];

// FUNCTION: 0x000cd7f0 ?Func_CD7F0@C_vt_003AB5A8@@QAE_NXZ (NONMATCHING prologue/switch/heap carve match; the glyph UV block differs: game keeps mn at [ebp-0x10] and mx at [ebp-8] and multiplies a copy of iw by x (movaps xmm2,xmm1; mulss xmm2,xmm4), ours puts mn at -8 and copies x; tried: loop with x/y locals, x*iw vs iw*x, y-first, SFeGlyphUv local + struct copy, mx-before-mn)
// Builds the keyboard glyph UV rects for the current language and carves the widget's text
// buffers (two 64-char strings and 5 x 15 short key labels) out of the front-end text heap.
bool C_vt_003AB5A8::Func_CD7F0()
{
    const float *o;
    switch (g_language) {
    case 4:  o = g_feGlyphOrigins[3]; break;
    case 5:  o = g_feGlyphOrigins[2]; break;
    case 6:  o = g_feGlyphOrigins[4]; break;
    case 11: o = g_feGlyphOrigins[1]; break;
    default: o = g_feGlyphOrigins[0]; break;
    }
    for (int i = 0; i < 4; i++) {
        float iw = 1.0f / g_feAtlasSize[i * 2];
        float ih = 1.0f / g_feAtlasSize[i * 2 + 1];
        float y = o[i * 2 + 1];
        float x = o[i * 2];
        CVec2 mn(iw * x, ih * y);
        CVec2 mx((g_feGlyphSize[i * 2] + x) * iw, (g_feGlyphSize[i * 2 + 1] + y) * ih);
        g_feGlyphUv[i].min = mn;
        g_feGlyphUv[i].max = mx;
    }
    Raw<UTF16 *>(0x30D4) = g_feTextHeap;
    g_feTextHeap += 0x40;
    Raw<UTF16 *>(0x30D8) = g_feTextHeap;
    g_feTextHeap += 0x40;
    UTF16 **label = &Raw<UTF16 *>(0x30DC);
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 15; col++) {
            *label++ = g_feTextHeap;
            g_feTextHeap += 2;
        }
    }
    return true;
}

// FUNCTION: 0x000cdf80
void C_vt_003AB5A8::Func_CDF80()
{
    Func_CF2E0(g_fePageIds[0].type, g_fePageIds[0].index);
    if (m_page.type != 1 || m_page.index != 1)
        Func_CF0D0(false, g_fePageIds[0].type, g_fePageIds[0].index);
}

// FUNCTION: 0x000cdfc0
void C_vt_003AB5A8::SelectPage2()
{
    Func_CF2E0(g_fePageIds[1].type, g_fePageIds[1].index);
    if (m_page.type != 2 || m_page.index != 1)
        Func_CF0D0(false, g_fePageIds[1].type, g_fePageIds[1].index);
}

// FUNCTION: 0x000ce000
void C_vt_003AB5A8::SelectPage3()
{
    Func_CF2E0(g_fePageIds[2].type, g_fePageIds[2].index);
    if (m_page.type != 3 || m_page.index != 1)
        Func_CF0D0(false, g_fePageIds[2].type, g_fePageIds[2].index);
}

// FUNCTION: 0x000ce040
void C_vt_003AB5A8::SelectPage4()
{
    Func_CF2E0(g_fePageIds[3].type, g_fePageIds[3].index);
    if (m_page.type != 4 || m_page.index != 1)
        Func_CF0D0(false, g_fePageIds[3].type, g_fePageIds[3].index);
}

// FUNCTION: 0x000ce080 ?Func_CE080@C_vt_003AB5A8@@QAEXXZ (NONMATCHING same family as Func_CE200: orig caches the type in ECX, keeps the constant 1 in EAX from the top and reloads index from memory after each constant store (no fold); mine folds the stores into the pushes; tried: volatile store, int* store, struct copy of m_page)
// Step the page back one: type 3 / 4 sub-pages jump to their group starts, otherwise the index
// decrements (skipping 0xB on type 2) and wraps to 0xE.
void C_vt_003AB5A8::Func_CE080()
{
    Func_CF0D0(false, m_page.type, m_page.index);
    if (m_page.type == 3 && m_page.index >= 9 && m_page.index < 12) {
        m_page.index = 8;
        Func_CF0D0(true, m_page.type, m_page.index);
        return;
    }
    if (m_page.type == 4 && m_page.index >= 8 && m_page.index < 12) {
        m_page.index = 7;
        Func_CF0D0(true, m_page.type, m_page.index);
        return;
    }
    if (m_page.type == 4 && m_page.index >= 2 && m_page.index < 8) {
        m_page.index = 1;
        Func_CF0D0(true, m_page.type, m_page.index);
        return;
    }
    m_page.index--;
    if (m_page.type == 2 && m_page.index == 0xB)
        m_page.index--;
    if (m_page.index < 1)
        m_page.index = 0xE;
    Func_CF0D0(true, m_page.type, m_page.index);
}

// FUNCTION: 0x000ce140 ?Func_CE140@C_vt_003AB5A8@@QAEXXZ (NONMATCHING same as Func_CE080: orig reloads index after each constant store and caches the type; not retried beyond the CE080 variants)
// Step the page forward one: the counterpart of Func_CE080 (wraps modulo 15 to 1).
void C_vt_003AB5A8::Func_CE140()
{
    Func_CF0D0(false, m_page.type, m_page.index);
    if (m_page.type == 3 && m_page.index >= 9 && m_page.index < 12) {
        m_page.index = 12;
        Func_CF0D0(true, m_page.type, m_page.index);
        return;
    }
    if (m_page.type == 4 && m_page.index >= 8 && m_page.index < 12) {
        m_page.index = 12;
        Func_CF0D0(true, m_page.type, m_page.index);
        return;
    }
    if (m_page.type == 4 && m_page.index >= 2 && m_page.index < 8) {
        m_page.index = 8;
        Func_CF0D0(true, m_page.type, m_page.index);
        return;
    }
    m_page.index = (m_page.index + 1) % 15;
    if (m_page.type == 2 && m_page.index == 0xB)
        m_page.index = (m_page.index + 1) % 15;
    if (m_page.index == 0)
        m_page.index = 1;
    Func_CF0D0(true, m_page.type, m_page.index);
}

// FUNCTION: 0x000ce200 ?Func_CE200@C_vt_003AB5A8@@QAEXXZ (NONMATCHING the game keeps the decremented type in edx and decrements a copy in eax again (no fold to 1) and loads the constant 1 after the store; mine folds t-1 to 1 and hoists it; tried: t local, t--/--t, memory-form decrement, <1 vs <=0)
// Step the page back one (skipping page 2 of type 0xB), wrapping to 4.
void C_vt_003AB5A8::Func_CE200()
{
    Func_CF0D0(false, m_page.type, m_page.index);
    m_page.type--;
    if (m_page.type == 2 && m_page.index == 0xb)
        m_page.type--;
    if (m_page.type < 1)
        m_page.type = 4;
    Func_CF0D0(true, m_page.type, m_page.index);
}

// FUNCTION: 0x000ce250 ?Func_CE250@C_vt_003AB5A8@@QAEXXZ (NONMATCHING the game keeps the first-step type in edx and recomputes (edx+1)%5 with idiv (no fold of the second step to 3); mine folds it to the constant; same as Func_CE200; tried: local t, ++/%= form, Is() inline, pointer to type, braces)
// Step the page forward one (skipping page 2 of type 0xB), wrapping to 1.
void C_vt_003AB5A8::Func_CE250()
{
    Func_CF0D0(false, m_page.type, m_page.index);
    m_page.type = (m_page.type + 1) % 5;
    if (m_page.type == 2 && m_page.index == 0xb)
        m_page.type = (m_page.type + 1) % 5;
    if (m_page.type == 0)
        m_page.type = 1;
    Func_CF0D0(true, m_page.type, m_page.index);
}

// FUNCTION: 0x000d0020
// Convert a UTF-8 string to UTF-16 (64 characters at most) and set it as the text.
void C_vt_003AB5A8::SetTextUtf8(const char *text, bool flag)
{
    UTF16 buf[64];
    Utf8ToUnicode(text, buf, 64);
    SetText(buf, flag);
}

// The body of WStrNCpy (0x1B2E20) as inlined into SetText.
static __forceinline UTF16 *CopyText(UTF16 *dst, const UTF16 *src, int size)
{
    UTF16 *last = dst + size - 1;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return dst;
        *++dst = *++src;
    }
    *last = 0;
    return last;
}

// FUNCTION: 0x000d0060 ?SetText@C_vt_003AB5A8@@QAEXPBG_N@Z (NONMATCHING register choice only: orig keeps this in EBX and the char temp in ESI (mine ESI/EDI), and lays the flag-store block before the limit-exit block; tried: break/return forms, volatile flag, self/buf locals)
// Copies the text into the widget's buffer (63 characters at most), records its end and lays
// it out line by line (Func_CFDE0 adds a line) until it fits or the line limit is reached;
// flag is stored when done.
void C_vt_003AB5A8::SetText(const UTF16 *text, volatile bool flag)
{
    CONV_STACK_THIS();
    CopyText(Raw<UTF16 *>(0x30D4), text, 64);
    Raw<UTF16 *>(0x30D0) = Raw<UTF16 *>(0x30D4) + WStrLen(Raw<UTF16 *>(0x30D4));
    for (;;) {
        if (Raw<int>(0x0C) == WStrLen(Raw<UTF16 *>(0x30D4)))
            break;
        if (Raw<int>(0x0C) >= Raw<int>(0x320C)) {
            Raw<bool>(0x1D) = flag;
            return;
        }
        if (flag)
            break;
        Func_CFDE0();
    }
    Raw<bool>(0x1D) = flag;
}

// FUNCTION: 0x000d0120
void C_vt_003AB5A8::Func_D0120(int value)
{
    m_3208 = value;
    Func_CED80B(m_19 ^ m_18, m_1A, m_1B);
}

// The font the widget's text is measured with (g_graphicsManager+0x18) and the right edge the
// text must stay inside (.data float at 0x570E18). Placeholder names.
extern CFont *g_fontSmall;              // 0x004D6188
extern float g_feTextLimit;             // 0x00570E18

// FUNCTION: 0x000cf640 ?FeDrawScaledText@@YAXPBUSFeScaledText@@PBUCVec2@@1PBUSFeTextStyle@@@Z (NONMATCHING structure right (SetupText, rect copy, in-place offset/scale, Vec4Min, draw callback) but with pos/style on the stack our text arrives in EDX and the CVec2 temporaries are scheduled differently (game: text=EAX, scale=ECX; temps through [esp+0x10..0x18]); tried: natural params, CONV_STACK(pos,style), rect built from products directly vs copied then modified)
// Lays the text out at pos + scale * pivot (SetupText), then calls the sprite's draw callback with
// a rectangle whose position, size and colour have the style's offset/scale/colour applied (the
// colour clamped to 1). The scale is the 2D-library convention: CVec2 products as in 0x1C4510.
void FeDrawScaledText(const SFeScaledText *text, const CVec2 *scale, const CVec2 *pos, const SFeTextStyle *style)
{
    CONV_STACK(pos);
    CONV_STACK(style);
    CVec4 one;
    one.x = 1.0f;
    one.y = 1.0f;
    one.z = 1.0f;
    one.w = 1.0f;
    CVec2 anchor = *pos + *scale * text->pivot;
    CFeSpriteDef sprite;
    sprite.SetupText(&anchor, &text->pivot, &text->size, 1, 0.0f);
    struct { CVec2 pos; CVec2 size; CVec4 colour; } rect;
    rect.pos = sprite.pos;
    rect.size = sprite.size;
    rect.colour = sprite.colour;
    rect.pos = style->offset + style->scale * rect.pos;
    rect.size = style->scale * rect.size;
    rect.colour = Vec4Min(rect.colour * style->colour, one);
    ((void (*)(void *, void *))sprite.draw)(&rect, &sprite.invSize);
}

extern CVec4 g_fe_4A33A0;               // 0x004A33A0 (the "text cell" marker colour)
void Draw2DStrip(const CVec2 *pts, const CVec4 *colour, const CVec2 *origin, int count);  // 0x1C7C90

// FUNCTION: 0x000cf820 (NONMATCHING structure, branch layout, calls and the pointsRight arms match; ours has frame 0x94 against 0x74 (game shares [esp+0x20..] between the clamped colour / pos*scale / size*arrowScale temporaries and [esp+0x40] between the tint and the points) and a different load order of the products; the 0xCF640 callee arrives with text in EDX (its own NONMATCHING); tried: tint in an inner block, pts brace-init, unnamed scaled/base, tint inline in Vec4Min)
// A draw callback (no direct callers): draws the cell, then its small arrow triangle.
void FeDrawArrowCell(const CVec2 *pos, const CVec2 *size, int unused, const CFeIconXform *xf,
                     const CFeArrowCell *cell)
{
    CVec4 one;
    one.x = 1.0f;
    one.y = 1.0f;
    one.z = 1.0f;
    one.w = 1.0f;
    if (!cell->visible)
        return;
    if (FeVec4Equal(g_fe_4A33A0, cell->colour))
        FeDrawScaledText((const SFeScaledText *)cell, size, pos, (const SFeTextStyle *)xf);
    else
        DrawFeIconAnchored((const CFeImageBox *)cell, xf, pos, size);
    CVec2 scaled = *pos * xf->scale;
    SFeIconRect out;
    out.pos = xf->offset + scaled;
    CVec4 tint = cell->tint * xf->tint;
    out.colour = Vec4Min(tint, one);
    CVec2 base = out.pos + cell->size * cell->arrowScale;
    CVec2 pts[3];
    pts[0] = base;
    pts[1] = base;
    pts[2] = base;
    if (cell->pointsRight) {
        pts[0].x -= 4.0f;
        pts[1].x += 4.0f;
        pts[1].y -= 8.0f;
        pts[2].x += 4.0f;
        pts[2].y += 8.0f;
    } else {
        pts[0].x += 4.0f;
        pts[1].x -= 4.0f;
        pts[1].y -= 8.0f;
        pts[2].x -= 4.0f;
        pts[2].y += 8.0f;
    }
    CVec2 zero(0.0f, 0.0f);
    Draw2DStrip(pts, &out.colour, &zero, 3);
}

// FUNCTION: 0x000cfa90 ?Func_CFA90@C_vt_003AB5A8@@QAEXG@Z (NONMATCHING only the load schedule of the two WStrNCat/WStrNCpy tails in cases 8 and default: the game loads text, n, lea ecx, then max and pushes it, and pushes max before loading the dst for the final WStrNCpy; ours loads max first; everything else (prologue, case order, calls, conventions) matches; tried: arguments inline, rest local, room local, text/n/room locals)
// One key press of the text entry (this=ESI): a fresh entry (flag +0x1D) is cleared by any key but
// Enter; Enter (10) reports the event and empties the text, Backspace (8) deletes the character
// before the cursor, a printable key is inserted at the cursor while there is room.
void C_vt_003AB5A8::Func_CFA90(unsigned short key)
{
    UTF16 buf[64];
    if (Raw<bool>(0x1D) && key != 10) {
        Raw<bool>(0x1D) = false;
        memset(Raw<UTF16 *>(0x30D4), 0, 0x40);
        Raw<UTF16 *>(0x30CC) = Raw<UTF16 *>(0x30D4);
        Raw<UTF16 *>(0x30D0) = Raw<UTF16 *>(0x30D4);
        Raw<int>(0x0C) = 0;
    }
    switch (key) {
    case 7:
    case 9:
    case 11:
    case 12:
    case 13:
        return;
    case 10:
        if (g_netEventSink)
            g_netEventSink->OnEvent(5, g_netEventArg, 0x1B, 0);
        *Raw<UTF16 *>(0x30D4) = 0;
        Raw<int>(0x0C) = 0;
        Raw<UTF16 *>(0x30CC) = Raw<UTF16 *>(0x30D4);
        Raw<UTF16 *>(0x30D0) = Raw<UTF16 *>(0x30D4);
        return;
    case 8: {
        if (Raw<int>(0x0C) <= 0)
            return;
        UTF16 *end = WStrNCpy(buf, Raw<UTF16 *>(0x30D4), Raw<int>(0x0C));
        UTF16 *rest = &Raw<UTF16 *>(0x30D4)[Raw<int>(0x0C)];
        WStrNCat(end, rest, Raw<int>(0x320C));
        WStrNCpy(Raw<UTF16 *>(0x30D4), buf, Raw<int>(0x320C));
        Raw<UTF16 *>(0x30D0) = Raw<UTF16 *>(0x30D0) - 1;
        Func_CFCC0();
        Raw<bool>(0x1E) = true;
        Raw<float>(0x20) = 0.0f;
        return;
    }
    default: {
        if (WStrLen(Raw<UTF16 *>(0x30D4)) >= Raw<int>(0x320C) - 1)
            return;
        UTF16 *end = WStrNCpy(buf, Raw<UTF16 *>(0x30D4), Raw<int>(0x0C) + 1);
        while (*end != 0)
            end++;
        *end++ = key;
        *end = 0;
        UTF16 *rest = &Raw<UTF16 *>(0x30D4)[Raw<int>(0x0C)];
        WStrNCat(end, rest, Raw<int>(0x320C));
        WStrNCpy(Raw<UTF16 *>(0x30D4), buf, Raw<int>(0x320C));
        Raw<UTF16 *>(0x30D0) = Raw<UTF16 *>(0x30D0) + 1;
        Func_CFDE0();
        return;
    }
    }
}

// FUNCTION: 0x000cfde0 ?Func_CFDE0@C_vt_003AB5A8@@QAEXXZ (NONMATCHING one load/add order in the loop head: the game loads cursor (EDX) then end (EAX) and does add edx,2; ours loads cursor into EAX and uses lea edx,[eax+2]; everything else identical; tried: ++Raw, Raw()++, cur/end locals, cur+1 local, WStrLen on the raw field vs local start)
// Shows one more character of the text (scrolling the window start on by up to ten when the
// cursor sat at its end), then shortens the start of the window until the line fits the limit.
// this=EBX.
void C_vt_003AB5A8::Func_CFDE0()
{
    UTF16 buf[64];
    UTF16 *start = Raw<UTF16 *>(0x30D4);
    int len = WStrLen(Raw<UTF16 *>(0x30D4));
    int n = Raw<int>(0x0C);
    if (n >= len)
        return;
    int next = n + 1;
    Raw<int>(0x0C) = next;
    if (start + next - 1 == Raw<UTF16 *>(0x30D0)) {
        if (next < WStrLen(Raw<UTF16 *>(0x30D4)) - 11)
            Raw<UTF16 *>(0x30D0) = start + next + 10;
        else
            Raw<UTF16 *>(0x30D0) = start + WStrLen(Raw<UTF16 *>(0x30D4));
    }
    if (*Raw<UTF16 *>(0x30CC) == 0)
        return;
    WStrNCpy(buf, Raw<UTF16 *>(0x30CC), (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC)) + 1);
    float limit = g_feTextLimit - 5.0f;
    float width = HudFontTextWidth(g_fontSmall, buf) * 29.0f;
    while (width > limit) {
        UTF16 *cur = Raw<UTF16 *>(0x30CC);
        Raw<UTF16 *>(0x30CC) = cur + 1;
        if (Raw<UTF16 *>(0x30D0) == cur + 1)
            break;
        CopyText(buf, Raw<UTF16 *>(0x30CC), (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC)) + 1);
        width = HudFontTextWidth(g_fontSmall, buf) * 29.0f;
    }
}

// FUNCTION: 0x000cfcc0
// Takes one character off the shown text (scrolling the window start back by up to ten when the
// cursor sat at the end), then shortens the end of the window until the line fits the limit.
// this=EBX.
void C_vt_003AB5A8::Func_CFCC0()
{
    UTF16 buf[64];
    int n = Raw<int>(0x0C);
    if (n == 0)
        return;
    UTF16 *start = Raw<UTF16 *>(0x30D4);
    n--;
    UTF16 *cursor = Raw<UTF16 *>(0x30CC);
    Raw<int>(0x0C) = n;
    if (start + n + 1 == cursor) {
        if (n > 10)
            Raw<UTF16 *>(0x30CC) = start + n - 10;
        else
            Raw<UTF16 *>(0x30CC) = start;
    }
    if (*Raw<UTF16 *>(0x30CC) == 0)
        return;
    WStrNCpy(buf, Raw<UTF16 *>(0x30CC), (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC)) + 1);
    float limit = g_feTextLimit - 5.0f;
    float width = HudFontTextWidth(g_fontSmall, buf) * 29.0f;
    while (width > limit) {
        Raw<UTF16 *>(0x30D0)--;
        if (Raw<UTF16 *>(0x30D0) == Raw<UTF16 *>(0x30CC))
            break;
        CopyText(buf, Raw<UTF16 *>(0x30CC), (int)(Raw<UTF16 *>(0x30D0) - Raw<UTF16 *>(0x30CC)) + 1);
        width = HudFontTextWidth(g_fontSmall, buf) * 29.0f;
    }
}

// FUNCTION: 0x000cff40 ?Func_CFF40@C_vt_003AB5A8@@QAEXXZ
// Redraws the text: copies the part of the string that is shown into a buffer and sets the
// sprite offset (width of the shown text, -2); (-1, -1) while the widget is not active (this=ESI).
void C_vt_003AB5A8::Func_CFF40()
{
    UTF16 buf[64];
    CopyText(buf, Raw<UTF16 *>(0x30D8), Raw<int>(0x0C) - (int)(Raw<UTF16 *>(0x30CC) - Raw<UTF16 *>(0x30D4)) + 1);
    float width = buf[0] != 0 ? HudFontTextWidth(g_fontSmall, buf) * 29.0f : 0.0f;
    CVec2 pos(width, -2.0f);
    Raw<CVec2>(0x6D8) = pos;
    if (!Raw<bool>(0x1E)) {
        CVec2 none(-1.0f, -1.0f);
        Raw<CVec2>(0x6D8) = none;
    }
}

// TU-local float constants (dynamic initialisers in the game, 0x570DE4-0x570E6C, in this order).
static float kPanelW     = 48.0f;               // 0x570E28
static float kPanelH     = 200.0f;              // 0x570E6C
static float kPanelHAlt  = 192.0f;              // 0x570DE4
static float kPanelX     = 561.0f;              // 0x570DF8
static float kPanelY     = 184.0f;              // 0x570E5C
static float kBarX       = kPanelW + 4.0f;      // 0x570E08
static float kBarY       = kPanelH + 7.0f;      // 0x570DFC
static float kBarYAlt    = kPanelHAlt + 7.0f;   // 0x570E14
static float kBarW       = 512.0f;              // 0x570DEC
static float kBarH       = 150.0f;              // 0x570E58

// FUNCTION: 0x000cdad0 ?Func_CDAD0@C_vt_003AB5A8@@QAE_ND@Z (NONMATCHING only scheduling/slots: frame 0x28, calls, conventions and all stores match; the game places the first block's CVec2 locals ascending (anchor, pivot, size at S+8/+0x10/+0x18) and the second block's as pivot, size, anchor, colour, ours reverses them; `push edi` goes after `inc eax` in the game; `lea edi,[+0x3080]` comes before the two ecx/eax loads of the 0x4B-byte fill; flag xor loads [+0x18] into DL first; tried: scoped blocks, member-wise stores, declaration orders, local array v[3] (worse), xor operand order)
// Builds the music-player panel: a 48-wide side panel and a 512x150 bar (the variant for arg
// is a little shorter / higher), resets the text editing state and the page selection.
bool C_vt_003AB5A8::Func_CDAD0(char arg)
{
    float h = kPanelH;
    m_active = true;
    m_0B = false;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(m_layer, g_feTextureId);
    m_48 = panel;
    if (arg)
        h = kPanelHAlt;
    {
        CVec2 anchor, pivot, size;
        anchor.x = kPanelX;
        anchor.y = kPanelY;
        pivot.x = 0.0f;
        pivot.y = 0.0f;
        size.x = kPanelW;
        size.y = h;
        panel->SetupPanelEx(&anchor, &pivot, &size, 0x11F, 0);
    }
    CFeSpriteDef *bar = g_feTexDict.Alloc(m_layer + 1, g_feTextureId);
    m_4C = bar;
    {
        float y = kBarY;
        if (arg)
            y = kBarYAlt;
        CVec2 pivot, size, anchor;
        CVec4 colour;
        colour.x = 1.0f;
        colour.y = 1.0f;
        colour.z = 1.0f;
        colour.w = 1.0f;
        size.x = kBarW;
        size.y = kBarH;
        pivot.x = 0.0f;
        pivot.y = 0.0f;
        anchor.x = kBarX;
        anchor.y = y;
        bar->SetupAnchoredRect(&size, &pivot, &Raw<char>(0x28), &anchor, &colour);
    }
    UTF16 *text = Raw<UTF16 *>(0x30D4);
    Raw<bool>(0x1E) = true;
    Raw<float>(0x20) = 0.0f;
    m_18 = false;
    m_19 = false;
    m_1A = false;
    m_1B = false;
    Raw<bool>(0x1C) = false;
    Raw<bool>(0x1D) = false;
    Raw<int>(0x320C) = 0x40;
    m_3208 = 0x27E;
    Raw<int>(0x0C) = 0;
    memset(text, 0, 0x40);
    Raw<UTF16 *>(0x30CC) = Raw<UTF16 *>(0x30D4);
    Raw<UTF16 *>(0x30D0) = Raw<UTF16 *>(0x30D4);
    memset(&Raw<char>(0x3080), 1, 0x4B);
    Func_CE2B0();
    Func_CED80B(m_19 ^ m_18, m_1A, m_1B);
    return true;
}

// Is `c` one of the characters of the NUL-terminated `row`?
static __forceinline bool FeRowHasChar(const UTF16 *row, UTF16 c)
{
    for (; *row; row++)
        if (*row == c)
            return true;
    return false;
}

// FUNCTION: 0x000ced80 ?Func_CED80B@C_vt_003AB5A8@@QAEXE_N0@Z (NONMATCHING only the last 10 instructions: the game tests the flag with AL, loads the bank into EAX and its table into ECX before the je and moves the picked string through EDX; ours uses CL for the flag and EAX for table/value; everything before matches (loops, row/idx set-up, both cell loops, special key); tried: per-arm bank loads, hoisted strings local, CTextBank* local, named if/else value)
// Fills the on-screen keyboard's key cells (three rows of letter keys and the special key at
// +0x3200): each cell shows one character of a text-bank row, is lit (1.0, else 0.25) when that
// character also occurs in the row of the current keyboard mode (m_3208), and the two shift keys'
// captions come from three fixed strings.
void C_vt_003AB5A8::Func_CED80B(unsigned char flag, bool a, bool b)
{
    int row = 0x27e;
    if (m_3208 == 0x282)
        row = 0x27f;
    int idx;
    if (a)
        idx = 0x34;
    else if (b)
        idx = (flag ? 0x1a : 0) + 0x4e;
    else
        idx = flag ? 0x1a : 0;
    for (int o = 1; o < 4; o++) {
        int count = (o == 1) ? 0xc : (o == 2) ? 0xb : 9;
        for (int j = 2; j < count; j++, idx++) {
            UTF16 **buf = &Raw<UTF16 *>(0x30E4 + o * 0x3C + (j - 2) * 4);
            **buf = g_textBank->strings[row][idx];
            (*buf)[1] = 0;
            bool *on = &Raw<bool>(0x3080 + o * 0xF + j);
            float *alpha = &Raw<float>(0x71C + o * 0x870 + (j - 2) * 0x90);
            if (FeRowHasChar(g_textBank->strings[m_3208], **buf)) {
                *on = true;
                *alpha = 1.0f;
            } else {
                *on = false;
                *alpha = 0.25f;
            }
        }
    }
    int idx2 = 0x82;
    for (int o = 1; o < 4; o++) {
        for (int j = 12; j < 15; j++, idx2++) {
            UTF16 **buf = &Raw<UTF16 *>(0x30E4 + o * 0x3C + (j - 2) * 4);
            **buf = g_textBank->strings[row][idx2];
            (*buf)[1] = 0;
            bool *on = &Raw<bool>(0x3080 + o * 0xF + j);
            float *alpha = &Raw<float>(0x71C + o * 0x870 + (j - 2) * 0x90);
            if (FeRowHasChar(g_textBank->strings[m_3208], **buf)) {
                *on = true;
                *alpha = 1.0f;
            } else {
                *on = false;
                *alpha = 0.25f;
            }
        }
    }
    *Raw<UTF16 *>(0x3200) = g_textBank->strings[row][idx2];
    Raw<UTF16 *>(0x3200)[1] = 0;
    if (FeRowHasChar(g_textBank->strings[m_3208], *Raw<UTF16 *>(0x3200))) {
        Raw<bool>(0x30C9) = true;
        Raw<float>(0x2F0C) = 1.0f;
    } else {
        Raw<bool>(0x30C9) = false;
        Raw<float>(0x2F0C) = 0.25f;
    }
    const unsigned short **sa = g_textBank->strings;
    const UTF16 *ta;
    if (a)
        ta = sa[0x276];
    else
        ta = sa[0x278];
    Raw<const UTF16 *>(0x1FF8) = ta;
    const unsigned short **sb = g_textBank->strings;
    const UTF16 *tb;
    if (b)
        tb = sb[0x276];
    else
        tb = sb[0x277];
    Raw<const UTF16 *>(0x2868) = tb;
}

// FUNCTION: 0x000cf2e0 ?Func_CF2E0@C_vt_003AB5A8@@QAEXHH@Z (NONMATCHING structure, branch order, calls and conventions match; register allocation differs: the game holds a zero constant in EBX (cmp [mem],bl / cmp al,bl / mov [..],bl) and writes the three saved flag bytes straight to [esp+0xd..0xf]; ours keeps the xor state in BL (spilled) and tests with `test`, type in EDX vs EBX-free; Is() result tested as AL in the game (bool) vs EAX; tried: == 0 forms, volatile saved flags (worse: type moves to EBX))
// A key cell (type = key group, index = key in it) was pressed on the on-screen keyboard.
// Shift/caps cells toggle the modifier flags, the special cells edit the shown text, any other
// cell types its character (CFA90); the modifier/key caption cells are rebuilt when the flags
// changed and the cursor cell is redrawn. this=EAX; `type` and `index` are the two words of a
// CFeIdPair passed by value (the pair's address is taken for Is()).
void C_vt_003AB5A8::Func_CF2E0(int type, int index)
{
    const CFeIdPair *page = (const CFeIdPair *)&type;
    unsigned char shiftState = m_18 ^ m_19;
    bool altState = m_1A;
    bool symState = m_1B;
    if (Raw<bool>(0x3080 + type * 15 + index) == 0)
        return;
    if (type == 1 && index == 1) {
        m_18 = (m_18 == 0);
    } else if (type == 2 && index == 1) {
        m_19 = (m_19 == 0);
    } else if (type == 3 && index == 1) {
        m_1A = (altState == 0);
        m_1B = false;
    } else if (page->Is(g_fePageIds[3].type, g_fePageIds[3].index)) {
        m_1B = (symState == 0);
        m_1A = false;
    } else if (page->Is(g_fePageIds[7].type, g_fePageIds[7].index)) {
        if (Raw<int>(0x0C) > 0) {
            Func_CFCC0();
            Raw<bool>(0x1E) = true;
            Raw<float>(0x20) = 0.0f;
        }
    } else if (page->Is(g_fePageIds[8].type, g_fePageIds[8].index)) {
        if (Raw<int>(0x0C) < WStrLen(Raw<UTF16 *>(0x30D4))) {
            Func_CFDE0();
            Raw<bool>(0x1E) = true;
            Raw<float>(0x20) = 0.0f;
        }
    } else {
        unsigned short key;
        if (type == 3 && index >= 9 && index < 12) {
            key = 8;
        } else if (type == 4 && index >= 2 && index < 8) {
            key = 0x20;
        } else if (type == 4 && index >= 8 && index < 12) {
            key = 0xA;
        } else {
            key = *Raw<UTF16 *>(0x30DC + (type * 15 + index) * 4);
        }
        Func_CFA90(key);
        if (!m_1A && m_18) {
            m_18 = false;
            Func_CF0D0(false, g_fePageIds[0].type, g_fePageIds[0].index);
        }
    }
    if (shiftState != (unsigned char)(m_18 ^ m_19) || altState != m_1A || symState != m_1B)
        Func_CED80B(m_18 ^ m_19, m_1A, m_1B);
    Func_CF0D0(true, type, index);
}
