// Widget C_vt_003AB5C0 (g_widgetMgr+0xF08) (config/tu_split.csv tu 303, 0xCB5F0-0xCBDE0,
// .CRT$XCU segment 288: headers H1 H2 H3 H5 H4 H6). The two CFeListPos helpers at the end
// (0xCBDA0, 0xCBDC0) are defined here; of the widget itself only Release is decompiled so far.
#include "core/consts/barrier.h"
#include "core/consts/randomfloat.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/oldnames.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "frontend/febar.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"
#include "core/textbank.h"
#include "game/eventrequest.h"
#include "app/racetask.h"
#include <float.h>

// The file's own constants, in the game's order (row 302 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krBlinkTime     = 0.3f;
const float krShowTime      = 0.4f;
const float krPictureWidth  = 180.0f;
const float krPictureHeight = 90.0f;
const float krIconWidth     = 80.0f;
const float krIconHeight    = 40.0f;
const float krPanelHeight   = 50.0f;
const float krBorderHeight  = 2.0f;
const float krTextSize      = 22.0f;

extern const CVec2 kHalfPivot(0.5f, 0.5f);                              // 0x004075D0
const float krInvBlinkWindow = 1.0f / krShowTime;                       // 0x00570B44 2.5
const float krBarPosY = krLayoutBottomEdge - 20.0f;                     // 0x00570B18 438
const float krPictureBaseX = krPictureHeight;                           // 0x00570AE8 90
const float krTextColumnX = krPictureWidth + krIconHeight;              // 0x00570B10 220
const float krIconMiddleAxisX = (krTextColumnX - krPictureBaseX) * 0.5f; // 0x00570B1C 65
const float krPictureY = krBarPosY - krPanelHeight * 0.5f;              // 0x00570B3C 413

// Layout values this TU's initialisers computed (xcu_snapshot.bin: 0x570AE8 = 90, 0x570B18 = 438,
// 0x570B20 = 640, 0x570B3C = 413). Placeholder names.

// 0x1C1530 CGt2dFrame::AddChild inlined into the widget.
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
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
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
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

// FUNCTION: 0x000cb5f0
// (h6w 31 -> MATCH: the harness links the real SetText 0xF68E0, which takes pos on the stack; the source already
// matched in the whole-program link. Earlier notes: h5w 62 -> 31:c1 / c2 at function scope and c1 reused for the images (48: every stack slot of the frame right), s_textY through one local set in the text block (33), SetText's stand-in without a pin on pos, as in src (31); left: the text block's schedule (the game pushes FLT_MAX first and stores textPos last) and textY kept in a spill slot, where the game re-reads s_textY into XMM1; tried: one pos vector for text and image 54-173, textPos as a temporary 48, textY re-read in the image block 48, s_textY by reference 87-101; w27a 102 -> 68: the text block's vectors declared size, pivot, anchor like the two bar blocks (the game stores them in that order: 84), and `sp = m_20` read AFTER the vectors, before the flag (68). Left: only the frame packing (game: three shared CVec2 slots +0x18/+0x20/+0x28, c1 and col sharing +0x30, c2 +0x40; ours: third CVec2 slot +0x38, c1 +0x20, col sharing c2's +0x40), the SetText schedule that follows from it (the game pushes FLT_MAX right after the Alloc call and stores textPos among the pushes) and the image constants' XMM numbers (game 80/40/iconX/textY = xmm2/3/4/1, ours 1/2/3/4). w27a tried, no change at all: c2 declared before c1, textPos as an argument temporary `&CVec2(320, s_textY)`, s_textY read directly in both image blocks instead of an iconY local (kept: simpler); worse: c1/c2 as by-value temporaries from a WithAlpha helper (struct return copied through memory). esc399 136 -> 102: the arrow images read s_icon_x/s_textY once into float locals and give EACH SetImage call its own scoped size/pos CVec2s (the game re-stores 80/40 into a fresh slot for the second call and keeps 80/40/iconX/textY in xmm2/3/4/1 across the first: SetImage is a leaf for XMM); left: the frame slot packing (game bar/text anchors at +0x28 and c1/col at +0x30, ours anchors +0x38, c1 +0x20) and the SetText block's FLT_MAX push/320/textY schedule; esc399 tried with no effect at all on the slots: declaration order of size/uv/pos in the second image block, textPos declared before c1, col after the floats; worse: one shared CVec4 for c1 and col (110), unscoped second image block (108), textPos first in the text block (111); score 136 from 207; tried: per-part scoping of the bar/text/image locals (202), `int isText` set by an if (177), a plain if-flag before the SetupText call (147), `CFeSpriteDef *sp = m_20` declared at the text block head (136, kept), sp hoisted to after the Alloc calls (168), flag before the bar vectors (197), one bar block sharing size/pivot (269), image vectors hoisted out of their block (171), two SetupText arms (217); suspect: the game loads m_20 into ECX before the flag test and shares the bar vector slots, and the SetText push order/constants differ; best score 136)
// Shows the widget: a root node with two fading bars, a text line, and a mirrored pair of arrow
// images (arg == 1 flags the text). Always returns true (mov al,1).
bool C_vt_003AB5C0::Func_CB5F0(int arg)
{
    int layer = m_layer;
    m_active = true;
    m_0B = false;
    m_28 = 0.0f;
    m_2c = krShowTime;
    m_31 = 3;
    m_30 = 0;
    int textLayer = layer + 1;
    CGt2dFrame *parent = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    m_root = (CFeSpriteDef *)FeAddChildInline(parent);
    m_18 = g_feFade.m_texDict.Alloc((int)m_root, layer);
    m_1c = g_feFade.m_texDict.Alloc((int)m_root, layer);
    m_20 = g_feFade.m_texDict.Alloc((int)m_root, layer);
    {
        CVec2 size(krMenuTotalWidth, krBorderHeight);
        CVec2 pivot(0.0f, 1.0f);
        CVec2 anchor(0.0f, krBarPosY - krPanelHeight);
        ((CFeBarSprite *)m_18)->Setup(&anchor, &pivot, &size, (const CVec4 *)&g_feFade, 0.0f, &g_feFade.m_black);
    }
    {
        CVec2 size(krMenuTotalWidth, krBorderHeight);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, krBarPosY);
        ((CFeBarSprite *)m_1c)->Setup(&anchor, &pivot, &size, (const CVec4 *)&g_feFade, 0.0f, &g_feFade.m_black);
    }
    {
        CVec2 size(krMenuTotalWidth, krPanelHeight);
        CVec2 pivot(0.0f, 1.0f);
        CVec2 anchor(0.0f, krBarPosY);
        CFeSpriteDef *sp = m_20;
        int isText = 0;
        if (arg == 1)
            isText = 1;
        sp->SetupText(&anchor, &pivot, &size, isText, 0.0f);
    }
    m_10 = g_feFade.m_texDict.Alloc((int)m_root, textLayer);
    m_14 = g_feFade.m_texDict.Alloc((int)m_root, textLayer);
    m_0c = g_feFade.m_texDict.Alloc((int)m_root, textLayer);
    // Both colours at function scope: c1 is also the images' colour (the game's two share one stack slot).
    CVec4 c1;
    CVec4 c2;
    float textY;
    {
        c1 = g_feFade.m_text;
        c2 = g_feFade.m_text2;
        c1.w = 0.0f;
        c2.w = 0.0f;
        textY = krPictureY;
        CVec2 textPos(320.0f, textY);
        ((CFeSprite *)m_0c)->SetText(&textPos, &kHalfPivot, &c1, &c2, krTextSize, 1.0f, g_textBank->strings[0xC1], 0, FLT_MAX);
    }
    {
        c1 = g_feFade.m_white;
        c1.w = 0.0f;
        float iconX = krPictureBaseX;
        {
            CVec2 imgSize(krIconWidth, krIconHeight);
            CVec2 imgPos(iconX, textY);
            ((CFeSprite *)m_10)->SetImage(&imgPos, &kHalfPivot, &imgSize, &c1,
                                          *(CTexture **)((char *)&g_carSlots + 0x6A4), &g_feIconUVs[0].uv0,
                                          &g_feIconUVs[0].uv1, 0);
        }
        {
            CVec2 uvA(g_feIconUVs[0].uv0.x, g_feIconUVs[0].uv1.y);
            CVec2 uvB(g_feIconUVs[0].uv1.x, g_feIconUVs[0].uv0.y);
            CVec2 imgSize(krIconWidth, krIconHeight);
            CVec2 imgPos(krMenuTotalWidth - iconX, textY);
            ((CFeSprite *)m_14)->SetImage(&imgPos, &kHalfPivot, &imgSize, &c1,
                                          *(CTexture **)((char *)&g_carSlots + 0x6A4), &uvB, &uvA, 0);
        }
    }
    return true;
}

// FUNCTION: 0x000cb9d0
void C_vt_003AB5C0::Release()
{
    int layer = m_layer;
    int textLayer = layer + 1;
    if (m_0c) {
        g_feFade.m_texDict.Free(textLayer, m_0c);
        m_0c = 0;
    }
    if (m_10) {
        g_feFade.m_texDict.Free(textLayer, m_10);
        m_10 = 0;
    }
    if (m_14) {
        g_feFade.m_texDict.Free(textLayer, m_14);
        m_14 = 0;
    }
    if (m_18) {
        g_feFade.m_texDict.Free(layer, m_18);
        m_18 = 0;
    }
    if (m_1c) {
        g_feFade.m_texDict.Free(layer, m_1c);
        m_1c = 0;
    }
    if (m_20) {
        g_feFade.m_texDict.Free(layer, m_20);
        m_20 = 0;
    }
    if (m_root) {
        FeFreeRootSprite(m_root);
        m_root = 0;
    }
    m_active = false;
}


// FUNCTION: 0x000cba80 ?Slot0@C_vt_003AB5C0@@UAEXH@Z
// esc385 (105 -> MATCH): the step's image swap is written out in BOTH arms (texture, palette 0 through
// CFeImageCtx, size from a CVec2 local): the two copies tail-merge, but each counts its palette zero first,
// which gives the game's EDX zero register in place of our hoisted 3.
// Slot 0 (per frame; `arg` is the float frame time passed as its bits): a four-state fade of the
// text line and the two arrow images (0 fade in, 1 hold, 2 fade out, 3 re-arm and step to the
// next position, m_31 counts the steps).
void C_vt_003AB5C0::Slot0(int arg)
{
    float dt = *(float *)&arg;
    if (g_race2E1EE)
        dt *= 2.0f;
    switch (m_30) {
    case 0: {
        m_2c -= dt;
        if (m_2c < 0.0f) {
            m_30 = 1;
            m_28 = krBlinkTime;
            return;
        }
        float a = 1.0f - m_2c * krInvBlinkWindow;
        CVec4 c;
        c = m_10->colour;
        c.w = a;
        m_10->colour = c;
        if (m_31 == 0)
            c.w = 0.0f;
        m_14->colour = c;
        if (m_31 == 3) {
            c = m_0c->colour;
            c.w = a;
            m_0c->colour.v = c.v;
        }
        break;
    }
    case 1:
        m_28 -= dt;
        if (m_28 < 0.0f) {
            m_30 = 2;
            m_2c = krShowTime;
        }
        break;
    case 2: {
        m_2c -= dt;
        if (m_2c < 0.0f) {
            m_30 = 3;
            return;
        }
        float a = m_2c * krInvBlinkWindow;
        CVec4 c;
        c = m_10->colour;
        c.w = a;
        m_10->colour = c;
        if (m_31 == 0)
            c.w = 0.0f;
        m_14->colour = c;
        if (m_31 == 1) {
            c = m_0c->colour;
            c.w = a;
            m_0c->colour.v = c.v;
        }
        break;
    }
    case 3: {
        m_30 = 0;
        m_2c = krShowTime;
        m_31--;
        if (m_31 == 0) {
            CVec2 sz(krPictureWidth, krPictureHeight);
            CFeImageCtx *img = (CFeImageCtx *)&m_10->invSize;
            img->texture = *(CTexture **)((char *)&g_carSlots + 0x6A8);        // 0x4646C0
            img->palette = 0;
            m_10->size = sz;
        } else if (m_31 < 0) {
            m_31 = 3;
            CVec2 sz(krIconWidth, krIconHeight);
            CFeImageCtx *img = (CFeImageCtx *)&m_10->invSize;
            img->texture = *(CTexture **)((char *)&g_carSlots + 0x6A4);        // 0x4646BC
            img->palette = 0;
            m_10->size = sz;
        }
        float x = (m_31 == 0) ? 320.0f : krTextColumnX - (float)(m_31 - 1) * krIconMiddleAxisX;
        CFeSpriteDef *s10 = m_10;
        CVec2 a10(x, krPictureY);
        s10->pos = a10 - s10->size * kHalfPivot;
        CFeSpriteDef *s14 = m_14;
        CVec2 a14(krMenuTotalWidth - x, krPictureY);
        s14->pos = a14 - s14->size * kHalfPivot;
        break;
    }
    }
}

// FUNCTION: 0x000cbda0
bool CFeListPos::Prev()
{
    if (pos == 0)
        return false;
    pos--;
    return true;
}

// FUNCTION: 0x000cbdc0
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}
