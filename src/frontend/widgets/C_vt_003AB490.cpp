// Widget C_vt_003AB490 (g_widgetMgr+0xA98), the title text (config/tu_split.csv tu 298,
// 0xC7C60-0xC9870, .CRT$XCU segment 283: headers H1 H2 H3 H5 H4 H6 H7). Release and SetText so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "cg1/fenode.h"
#include "core/vec2.h"
#include "audio/sfxplayer.h"
#include "frontend/fetitle.h"
#include "frontend/C_vt_003AB5D8.h"
#include "core/conv.h"
#include "frontend/screens_026.h"      // Func_C8A60
#include <float.h>

extern float g_fe_570710;               // 0x00570710
extern float g_fe_5707f4;               // 0x005707f4
extern float g_fe_570774;               // 0x00570774
float g_fe_570710;
float g_fe_5707f4;
float g_fe_570774;
float g_fe_570704;
float g_fe_57072C;
float g_fe_570730;
float g_fe_570744;
float g_fe_570750;
float g_fe_570754;
float g_fe_570758;
float g_fe_570760;
float g_fe_5707C0;

// 0xC8F10 (this and style on the stack, ret 8; an 8-aligned frame): sets the style up and
// activates the widget. Not decompiled yet.
void __stdcall FeTitleSetStyle(C_vt_003AB490 *w, int style);
// 0xC9370 (this=ESI, text on the stack, ret 4; an 8-aligned frame): lays the text out.
void __stdcall FeTitleLayoutText(C_vt_003AB490 *w, const unsigned short *text);

// 0xC8CD0 (style=EAX, this on the stack, ret 4; an 8-aligned frame): applies the title style.
void __stdcall FeTitleApplyStyle(C_vt_003AB490 *w, int style);

// FUNCTION: 0x000c7c60
void CFeTitleSprite::SetupArrow(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                                const CVec4 *colour, struct CTexture *texture, float angle)
{
    CONV_STACK_THIS();
    CONV_STACK(colour);
    invSize.y = angle;
    *(CTexture **)&invSize.x = texture;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    this->colour = *colour;
    draw = FeArrowDraw;
}

// FUNCTION: 0x000c7f10 (NONMATCHING convention now right (this=EAX, pivot=ECX, anchor=EDX, caller-pop; esc19: the driver stand-in caller no longer holds CVec2 locals, R11); left: the game divides 1/570704 first (xmm2/xmm3) and uses temp slots esp+8/+0xc, ours divides x first into esp+0x10/+0x14; tried: member, free function (spr,pivot,anchor), invSize as CVec2 temp)
void CFeTitleSprite::SetupFull(const CVec2 *anchor, const CVec2 *pivot)
{
    invSize = CVec2(1.0f / g_fe_570730, 1.0f / g_fe_570704);
    pos = *anchor - *pivot * CVec2(g_fe_570730, g_fe_570704);
    size = CVec2(g_fe_570730, g_fe_570704);
    colour = *(const CVec4 *)g_feCameraTarget;
    draw = FeTitleBackDraw;
}

// FUNCTION: 0x000c8a60 (NONMATCHING only two independent instructions swapped (movss xmm4,[eax] vs mov edx,[ebp-0xc] in the mid computation); tried: operator chains vs named CVec2 locals assigned (closest), limit first, scaled/ns copy-init, pos-first, re-read of w->m_0c for the pos store (needed to keep ESI = this))
// Called when the title widget's state changes to 10-12 (while it sits in state 13): applies the
// style for it and, if the backdrop sprite now runs past the arrow, shrinks it to fit the width.
void Func_C8A60(int value, C_vt_003AB490 *w)
{
    if (!w->m_active || w->Raw<signed char>(0x26) != 13)
        return;
    int style;
    switch (value) {
    case 10:
        style = 2;
        break;
    case 11:
        style = 0;
        break;
    case 12:
        style = 1;
        break;
    default:
        return;
    }
    FeTitleApplyStyle(w, style);
    w->Raw<signed char>(0x26) = (signed char)value;
    CFeSpriteDef *s = w->m_0c;
    if (!s)
        return;
    CVec2 size = s->size;
    float limit = g_fe_57072C - (w->m_14->size.x + w->m_14->pos.x) - g_fe_570754;
    if (size.x > limit) {
        CVec2 half, mid, t, ns, half2;
        half = CVec2(size.x, size.y * 0.5f);
        mid = s->pos + half;
        t = size * limit;
        ns = t * (1.0f / size.x);
        s->size = ns;
        half2 = CVec2(ns.x, ns.y * 0.5f);
        w->m_0c->pos = mid - half2;
    }
}

// FUNCTION: 0x000c8bf0 (NONMATCHING the game's `dir > 3` exit is its own inline epilogue placed before the 0-2 block (jle over it, je to the store); here the early return jumps to a shared epilogue, so branch offsets differ; tried: else-if order, if (dir > 2) {if (dir != 3) return;} else {...})
// Shows the arrow `dir` (0-2) once the title has reached state 3 and records the new state.
void C_vt_003AB490::SetArrow(int dir, short value)
{
    if (m_active && Raw<signed char>(0x26) == 3) {
        if (dir < 0)
            return;
        if (dir > 2) {
            if (dir != 3)
                return;
        } else {
            Raw<unsigned char>(0x28) = 1;
            m_14 = g_feTexDict.Alloc(m_layer + 2, g_feTextureId);
            CVec2 size(100.0f, 100.0f);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(g_fe_570750, g_fe_5707C0);
            ((CFeTitleSprite *)m_14)->SetupArrow(&anchor, &pivot, &size, (const CVec4 *)g_feCameraTarget,
                                                 g_feTexture46468C[dir], 0.0f);
            g_sfx.PlayMedal(dir, false);
        }
        Raw<signed char>(0x26) = (signed char)dir;
        Raw<short>(0x24) = value;
    }
}

// 0x1C1530 CFeNode::AddChild inlined into the widget.
static __forceinline CFeNode *FeAddChildInline(CFeNode *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (block) {
        parent->kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = parent->kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        parent->kids.used = block;
    }
    CFeNode *n = (CFeNode *)(block + 1);
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

static __forceinline void FeResetRect(CFeSpriteDef *n)
{
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
}
static __forceinline void FeSetPos(CFeSpriteDef *n, float x, float y)
{
    CVec2 p(x, y);
    n->pos = p;
}
static __forceinline void FeSetSize(CFeSpriteDef *n, float x, float y)
{
    CVec2 p(x, y);
    n->size = p;
}

// FUNCTION: 0x000c97f0
void C_vt_003AB490::Release()
{
    m_active = false;
    g_feTexDict.Free(m_10, m_layer);
    m_10 = 0;
    if (m_0c) {
        int textLayer = m_layer + 1;
        g_feHeapLayers[textLayer].m_0C = 0;
        FeFreeRootSprite(m_18);
        m_18 = 0;
        g_feTexDict.Free(m_0c, textLayer);
        m_0c = 0;
    }
    if (m_14) {
        g_feTexDict.Free(m_14, m_layer + 2);
        m_14 = 0;
    }
}

// FUNCTION: 0x000c9240 (NONMATCHING store order inside the two rect-reset groups (original pos stores first, parent store first; mine puts the xmm1 zero stores last) and the game returns bool (mov al,1; decl is void); tried: int-typed m_18 store, m_18-> per-field stores, forceinline helpers per group, parent-first order, reversed source order)
// Sets the title text: style, then a root node under the front end's root with the text layer.
bool C_vt_003AB490::SetText(int style, const unsigned short *text)
{
    FeTitleSetStyle(this, style);
    CFeNode *root = (CFeNode *)g_feTextureId;
    int textLayer = m_layer + 1;
    m_18 = (CFeSpriteDef *)FeAddChildInline(root);
    FeResetRect(m_18);
    FeSetPos(m_18, g_fe_570710, 0.0f);
    FeSetSize(m_18, g_fe_5707f4, g_fe_570774);
    g_feHeapLayers[textLayer].m_0C = (int)m_18;
    m_0c = g_feTexDict.Alloc(textLayer, (int)root);
    FeTitleLayoutText(this, text);
    return true;
}

// FUNCTION: 0x000c9370
// Lays the title text out right-aligned in the room left of the arrow, shrinking it to fit.
void __stdcall FeTitleLayoutText(C_vt_003AB490 *w, const unsigned short *text)
{
    CONV_STACK(text);
    float scale = 42.0f;
    float width = HudFontTextWidth(g_font, text);
    float right = g_fe_57072C;
    float room = right;
    if (w->Raw<signed char>(0x26) < 3) {
        room = right - g_fe_570744;
    } else if (w->m_14) {
        room = right - (w->m_14->size.x + w->m_14->pos.x) - g_fe_570754;
    } else {
        room = right - (g_fe_570710 - g_fe_570760);
    }
    if (width * 42.0f > room)
        scale = room / width;
    CVec2 pivot(1.0f, 0.5f);
    CVec2 pos(right, g_fe_570758);
    ((CFeSprite *)w->m_0c)->SetText(&pos, &g_feTextColour, &g_feTextColour2, scale, 1.0f, 0x12, FLT_MAX,
                                    &pivot, text);
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
extern float g_fe_57087C;
float g_fe_57087C;                                       // 0x0057087c
extern float g_fe_570848;
float g_fe_570848;                                       // 0x00570848
extern float g_fe_570868;
float g_fe_570868;                                       // 0x00570868
// ==== end datadefs ====
