// Front-end widget C_vt_003AB4B0 (config/tu_split.csv tu 295, .CRT$XCU segment 280: headers H1
// H2 H3 H5 H4 H6). Split correction: the TU ends at 0xC4620; 0xC4620 is CB3EventSummaryComponent::Init
// (called from the widget manager at 0x60A6B; it writes fields up to +0x60) and heads
// C_vt_003AB480.cpp. Not decompiled yet: 0xC4170 (set-up) and 0xC4450 (Animate).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB4B0.h"
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"         // g_feFade.m_phase
#include "frontend/widgetmgr.h"         // g_widgetMgr (the row widget at +0x6620)
#include "frontend/loadscreen.h"        // g_frontEndRequest
#include "frontend/online/screens_C_vt_003ABF04.h"      // g_feFade.m_strings.m_next
#include "hud/hudwidget.h"              // CHudSprite::SetPromptText
#include "hud/timerwidget.h"            // FormatTitleText
#include <float.h>
#include "render/graphicsmgr.h"

// 0x1C1530 CGt2dFrame::AddChild inlined (as in C_vt_003AB4A0.cpp): parent, position, size, colour.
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
    CVec2 *sz = &n->size;                       // esc613: esc612's size pointer keeps the pos zeros first
    sz->x = 1.0f;
    sz->y = 1.0f;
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
    CVec2 *sz = &n->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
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

extern float g_fe_570510;               // 0x00570510 x of the root
extern CVec4 g_fe_4A32C0;               // 0x004A32C0 colour of the root

// FUNCTION: 0x000c4170 ?Func_C4170@C_vt_003AB4B0@@QAE_NXZ
// esc613 MATCH (24 -> 0): the size pair through `CVec2 *sz = &n->size` in both FeAddChildInline and FeResetRect
// (esc612's lever). History: (NONMATCHING only the inlined AddChild's and FeResetRect's 8 node stores come out size/colour first then pos [game: pos first, ascending]; reading g_feRootNode before m_time = 0 fixed the load order; tried: store order in the helpers [no effect at all], m_time after the reset [worse], FeSetPos helper with a named CVec2 [neutral], CVec2 assignment for pos; suspect: scheduler tie on the zero xmm1 shared with m_time, the sibling 0xD3AF0 gets pos first with a fresh xorps; best score 24)
// Set-up (this=ESI): the root node, then the two captions of the pending front-end request laid
// out with SetPromptText on their own sprites.
bool C_vt_003AB4B0::Func_C4170()
{
    m_active = true;
    m_0B = false;
    CGt2dFrame *parent = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    m_time = 0.0f;
    int layer = m_layer;
    m_root = (CFeSpriteDef *)FeAddChildInline(parent);
    FeResetRect(m_root);
    FeSetPos(m_root, g_fe_570510, 120.0f);
    m_root->colour = g_fe_4A32C0;
    const unsigned short *text = g_frontEndRequest.m_heading;
    if (text) {
        int len = 0;
        while (text[len])
            len++;
        unsigned short *dst = g_feFade.m_strings.m_next;
        int n = len * 4;
        g_feFade.m_strings.m_next = dst + n;
        FormatTitleText((wchar_t *)dst, (const wchar_t *)text, n, false);
        m_spriteA = g_feFade.m_texDict.Alloc((int)m_root, layer);
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(0.0f, 0.0f);
        ((CHudSprite *)m_spriteA)->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_feFade.m_white, g_frontEndRequest.m_headingStyle, 1, 0, 42.0f, (const wchar_t *)dst, 0, FLT_MAX);
    }
    text = g_frontEndRequest.m_caption;
    if (text) {
        int len = 0;
        while (text[len])
            len++;
        unsigned short *dst = g_feFade.m_strings.m_next;
        int n = len * 4;
        g_feFade.m_strings.m_next = dst + n;
        FormatTitleText((wchar_t *)dst, (const wchar_t *)text, n, false);
        m_spriteB = g_feFade.m_texDict.Alloc((int)m_root, layer);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 pos(0.0f, 22.0f);
        ((CHudSprite *)m_spriteB)->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, (const CVec4 *)&g_fe_4A32C0, g_frontEndRequest.m_headingStyle, 1, 0, 28.0f, (const wchar_t *)dst, 0, FLT_MAX);
    }
    return true;
}

// FUNCTION: 0x000c43c0
// Slot 0: animate while the screen opens (2) or is idle (5); fade with the screen otherwise.
void C_vt_003AB4B0::Slot0(int arg)
{
    switch (g_feFade.m_phase) {
    case 2:
    case 5:
        Animate(arg);
        break;
    case 3:
    case 4: {
        CVec4 colour = g_feFade.m_white;
        colour.w = g_feFade.m_progress;
        m_root->colour = colour;
        break;
    }
    }
}

extern float g_fe_5704D4;               // 0x005704D4 end of the animation
extern float g_fe_57049C;               // 0x0057049C end of the fade-in
extern float g_fe_5704D8;               // 0x005704D8 fade-in rate
extern float g_fe_570540;               // 0x00570540 end of the shrink
extern float g_fe_5704E4;               // 0x005704E4 shrink rate
extern float g_fe_570524;               // 0x00570524 start of the second sprite's fade
extern float g_fe_5704C0;               // 0x005704C0 end of the second sprite's fade
extern float g_fe_5704B8;               // 0x005704B8 its rate

// FUNCTION: 0x000c4450 ?Animate@C_vt_003AB4B0@@QAEXH@Z (esc38: the XMM homes followed from two lerps: `k * 0.2f + scale` / `* -0.2f + 1.2f` gave VC the `1.2 - x*0.2` fold and an extra live register; LerpF (core/maths.h) with colour.w stored after it and g_fe_5704D4 read directly)
// Per-frame animation (`dt` is a float passed as its bits): the root fades in and pops (scale 1.2 ->
// 1), then the second sprite fades in; jumps to the end while the row widget is skipping.
void C_vt_003AB4B0::Animate(int dt)
{
    if (m_time >= g_fe_5704D4)
        return;
    {
        CVec4 colour = g_feFade.m_white;
        float scale = 1.0f;
        if (g_widgetMgr.m_w6620.m_active && g_widgetMgr.m_w6620.m_1c8[0x3c])
            m_time = g_fe_5704D4;
        else
            m_time = *(float *)&dt + m_time;
        if (m_time < g_fe_57049C) {
            float k = g_fe_5704D8 * m_time;
            scale = LerpF(scale, 1.2f, k);
            colour.w = k;
        } else if (m_time < g_fe_570540) {
            scale = LerpF(1.2f, 1.0f, (m_time - g_fe_57049C) * g_fe_5704E4);
        } else if (!(g_fe_570524 > m_time)) {
            if (m_time < g_fe_5704C0) {
                if (m_spriteB) {
                    CVec4 v = g_feFade.m_white;
                    v.w = (m_time - g_fe_570524) * g_fe_5704B8;
                    m_spriteB->colour.v = v.v;
                }
            } else if (m_spriteB) {
                m_spriteB->colour.v = g_feFade.m_white.v;
            }
        }
        m_root->size = CVec2(scale, scale);
        m_root->colour = colour;
    }
}

// FUNCTION: 0x000c45d0
// Slot 1: free the sprites and the root node.
void C_vt_003AB4B0::Release()
{
    int layer = m_layer;
    m_active = false;
    if (m_spriteA) {
        g_feFade.m_texDict.Free(layer, m_spriteA);
        m_spriteA = 0;
    }
    FeFreeRootSprite(m_root);
    m_root = 0;
    if (m_spriteB) {
        g_feFade.m_texDict.Free(layer, m_spriteB);
        m_spriteB = 0;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
CVec4 g_fe_4A32C0;                                       // 0x004A32C0
float g_fe_570510 = StartValue(320.0f);                  // 0x00570510
float g_fe_5704D8 = StartValue(5.0f);                    // 0x005704D8
float g_fe_5704E4 = StartValue(2.0f);                    // 0x005704E4
float g_fe_5704B8 = StartValue(5.0f);                    // 0x005704B8
float g_fe_57049C = StartValue(0.2f);                    // 0x0057049C
float g_fe_570540 = g_fe_57049C + 0.5f;                  // 0x00570540
float g_fe_570524 = StartValue(0.9f);                    // 0x00570524
float g_fe_5704C0 = StartValue(1.1f);                    // 0x005704C0
float g_fe_5704D4 = g_fe_5704C0;                         // 0x005704D4
// ==== end of data ====
