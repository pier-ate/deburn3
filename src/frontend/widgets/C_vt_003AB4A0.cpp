// Widget C_vt_003AB4A0 (g_widgetMgr+0xA7C) (config/tu_split.csv tu 312, 0xD3AF0-0xD3F30,
// .CRT$XCU segment 297: headers H1 H2 H3 H5 H4 H6). Only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "cg1/fenode.h"
#include "net/fesprites.h"
#include "vehicle/netsnapshot.h"
#include "app/feloader.h"

extern float g_fe_5712dc;               // 0x005712dc
extern float g_fe_5712a0;               // 0x005712a0
extern float g_fe_571268;               // 0x00571268
extern float g_fe_571288;               // 0x00571288
extern float g_fe_5712c4;               // 0x005712c4
float g_fe_5712dc = 96.0f;              // 0x005712dc (initialiser 0x2AD120)
float g_fe_5712a0 = 96.0f;              // 0x005712a0 (initialiser 0x2AD100)
float g_fe_571268 = 640.0f;             // 0x00571268 (initialiser 0x2ACD80)
float g_fe_571288 = 512.0f;             // 0x00571288 (initialiser 0x2AD0E0)
float g_fe_5712c4 = 480.0f;             // 0x005712c4 (initialiser 0x2ACDA0)

void FeCopySprite(const CFeSpriteDef *src, CFeSpriteDef *dst);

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

// FUNCTION: 0x000d3af0
// Builds the widget: a root node, a panel on the widget's layer and one on the text layer, and
// (unless the lobby loader owns the session) a copy of the first for the shadow.
bool C_vt_003AB4A0::Refresh()
{
    int panelLayer = m_layer;
    m_active = true;
    m_0B = false;
    CGt2dFrame *rootFrame = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    int textLayer = panelLayer + 1;
    m_18 = (CFeSpriteDef *)FeAddChildInline(rootFrame);
    FeResetRect(m_18);
    if (g_feFade.m_phase == 0)
        FeSetPos(m_18, 0.0f, g_fe_5712dc);
    m_0c = g_feFade.m_texDict.Alloc((int)m_18, panelLayer);
    m_14 = g_feFade.m_texDict.Alloc((int)m_18, textLayer);
    {
        CVec2 panelSize(g_fe_571268, g_fe_5712a0);
        CVec2 panelPivot(0.0f, 1.0f);
        CVec2 panelAnchor(0.0f, g_fe_571288);
        ((CFeSpriteSetup *)m_0c)->SetupPanel(&panelAnchor, &panelPivot, &panelSize);
    }
    {
        CVec2 textSize(g_fe_571268, 64.0f);
        CVec2 textPivot(0.0f, 1.0f);
        CVec2 textAnchor(0.0f, g_fe_5712c4);
        ((CFeSpriteSetup *)m_14)->SetupPanel(&textAnchor, &textPivot, &textSize);
    }
    if ((void *)g_session != (void *)&g_frontEnd) {
        m_10 = g_feFade.m_texDict.Alloc((int)m_18, textLayer);
        FeCopySprite(m_0c, m_10);
    }
    return true;
}

// FUNCTION: 0x000d3cb0
// Copies a sprite definition (dst=EAX, src=ECX, caller-pop; a leaf). A COMDAT in the game (l3x): its callers
// treat it as clobbering every register (0xE5570 reloads 0.0 after it), hence `extern inline`.
extern inline __declspec(noinline) void FeCopySprite(const CFeSpriteDef *src, CFeSpriteDef *dst)
{
    // Dword-wise except the colour (a CVec4 assignment: movaps); the implicit operator= is out of line.
    const int *s = (const int *)src;
    int *d = (int *)dst;
    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
    d[3] = s[3];
    dst->colour = src->colour;
    for (int i = 8; i < 16; i++)
        d[i] = s[i];
}

// FUNCTION: 0x000d3d00 ?Slot0@C_vt_003AB4A0@@
// Slot 0: places the shadow panel (m_0c) against the text panel (m_14) while the screen fades, and
// slides the root node with the fade (the argument is unused). Phases 2-4 raise the copied position
// in place (CVec2::operator-=: x -= 0 round-trips x through XMM1 into the same slot).
void C_vt_003AB4A0::Slot0(int arg)
{
    switch (g_feFade.m_phase) {
    case 2:
    case 3:
    case 4:
        if (g_widgetMgr.m_w0D08.m_active) {
            float off = g_feFade.m_progress * 32.0f;
            CVec2 p = m_14->pos;
            p -= CVec2(0.0f, off);
            m_0c->pos = p;
        }
        break;
    case 5:
        if (g_widgetMgr.m_w0D08.m_active)
            FeSetPos(m_0c, m_0c->pos.x, m_14->pos.y - 32.0f);
        else if (m_0c->pos.y != m_14->pos.y)
            FeSetPos(m_0c, m_0c->pos.x, m_14->pos.y);
        // fall through
    case 0:
    case 1: {
        float off = g_feFade.m_progress * -96.0f;
        FeSetPos(m_18, 0.0f, off + g_fe_5712dc);
        break;
    }
    }
    if (m_10)
        FeCopySprite(m_0c, m_10);
}

// FUNCTION: 0x000d3e40
void C_vt_003AB4A0::Release()
{
    int layer = m_layer;
    int textLayer = layer + 1;
    m_active = false;
    g_feFade.m_texDict.Free(layer, m_0c);
    m_0c = 0;
    g_feFade.m_texDict.Free(textLayer, m_14);
    m_14 = 0;
    if (m_10) {
        g_feFade.m_texDict.Free(textLayer, m_10);
        m_10 = 0;
    }
    FeFreeRootSprite(m_18);
    m_18 = 0;
}

// FUNCTION: 0x000d3ea0
// Registers the prompt-hint widget (CB3PromptsComponent) and clears its slots (this=EAX).
void CB3PromptsComponent::Init()
{
    Register(1);
    int *a = &Raw<int>(0x1C);
    int *b = &Raw<int>(0x48);
    for (unsigned __int64 i = 0; i < 11; i++) {
        a[i] = 0;
        b[i] = 0;
    }
    int *c = &Raw<int>(0x74);
    int *d = &Raw<int>(0x88);
    c[0] = 0;
    d[0] = 0;
    c[1] = 0;
    d[1] = 0;
    c[2] = 0;
    d[2] = 0;
    c[3] = 0;
    d[3] = 0;
    c[4] = 0;
    d[4] = 0;
    Raw<int>(0x9C) = 0;
    Raw<int>(0xA0) = 0;
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
extern float g_fe_57132c;
float g_fe_57132c = 640.0f;                              // 0x0057132c (initialiser 0x2AD360)
extern float g_fe_571394;
float g_fe_571394 = -61.5f;                              // 0x00571394 (initialiser 0x2AD800)
extern float g_fe_571318;
float g_fe_571318 = 386.75f;                             // 0x00571318 (initialiser 0x2AD7C0)
extern float g_fe_571348;
float g_fe_571348 = 45.0f;                               // 0x00571348 (initialiser 0x2AD730)
extern float g_fe_571368;
float g_fe_571368 = 595.0f;                              // 0x00571368 (initialiser 0x2AD760)
// ==== end datadefs ====
