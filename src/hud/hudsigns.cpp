// HUD sign textures and the widget base class CHudWidget (provisional; config/tu_split.csv tu 91,
// 0x4DA90-0x4E3B0, .CRT$XCU seg 85). The base methods (Init, SetFade, Slot2, SetVisible,
// SetPoolLayers) are shared by every widget in vtables 0x3AB2FC-0x3AB3C8.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/hudwidget.h"

#include "core/conv.h"
#include <string.h>
#include <stdio.h>

static float kSlideDistance = 80.0f;    // 0x0054F4E4 (seg 85's TU-local initialiser)

// The sign style table (TU-local bss at 0x0054F510, three 0x20-byte entries) and the sign
// state arrays the reset below clears (.data 0x00460770-0x00460938, owned elsewhere in this TU;
// their members are not identified yet, so they are plain dword arrays).
struct SHudSignStyle
{
    CVec4 colour;       // +0x00
    CVec2 size;         // +0x10 (2.2 / 3.0 / 4.0)
    CVec2 pad;          // +0x18 (1.2)
};
static SHudSignStyle s_signStyle[3];            // 0x0054F510
extern int g_signA[20];                         // 0x00460770
extern int g_signTex[25];                       // 0x004607C8 (the sign textures, 0x4DD00)
extern int g_signTail[7];                       // 0x0046082C
extern int g_signMem[41];                       // 0x00460848
extern int g_signB[17];                         // 0x004608F0

// FUNCTION: 0x0004da90 (NONMATCHING draft: the store schedule of the zeroing of the parallel arrays is interleaved in the original and not reproduced; the array split is a guess from the store addresses; tried: nothing beyond this first draft)
void HudResetSigns()
{
    CVec4 colour;
    colour.x = 0.0f;
    colour.y = 0.0f;
    colour.z = 0.0f;
    colour.w = 0.25f;
    float k = 1.2f;
    s_signStyle[0].pad.x = k;
    s_signStyle[1].pad.x = k;
    s_signStyle[2].pad.x = k;
    for (int i = 0; i < 25; i++)
        g_signTex[i] = 0;
    s_signStyle[0].pad.y = k;
    s_signStyle[1].pad.y = k;
    s_signStyle[2].pad.y = k;
    CVec4 c = colour;
    for (int i = 25; i < 28; i++)
        g_signTail[i - 25] = 0;
    g_signTail[3] = 0;
    memset(g_signMem, 0, sizeof(g_signMem));
    for (int i = 0; i < 11; i++)
        g_signA[i] = 0;
    s_signStyle[0].colour = c;
    s_signStyle[1].colour = c;
    s_signStyle[2].colour = c;
    s_signStyle[0].size.x = 2.2f;
    s_signStyle[0].size.y = 2.2f;
    s_signStyle[1].size.x = 3.0f;
    s_signStyle[1].size.y = 3.0f;
    s_signStyle[2].size.x = 4.0f;
    s_signStyle[2].size.y = 4.0f;
    for (int i = 11; i < 20; i++)
        g_signA[i] = 0;
    for (int i = 0; i < 17; i++)
        g_signB[i] = 0;
}

// The sign textures, one global per lookup (.data 0x00460770-0x00460940, also owned by this TU).
extern CTexture *g_signFlare;                   // 0x00460844 "boostflare"
extern CTexture *g_signHealth;                  // 0x00460840 "health_bar"
extern CTexture *g_signCore;                    // 0x004607C4 "boostearnflame"
extern CTexture *g_signHud;                     // 0x00460934 "hud"
extern CTexture *g_signBits;                    // 0x00460938 "boostbits"
extern CTexture *g_signElement;                 // 0x0046093C "hud_element01" (g_hudBarTexture)
extern CTexture *g_signStars;                   // 0x00460940 "hud_boost_stars"
extern const char *const g_signNames[17];       // 0x00388560 the 17 sign texture names (.rdata)

// The dictionary lookup CTexDict::Find (0x2DDF0) expanded in place (the game inlines it at most sites).
static __forceinline CTexture *FindInline(CTexDict *dict, const char *name)
{
    for (int i = 0; i < dict->count; i++) {
        CTexture *t = dict->entries[i].tex;
        if (_stricmp(t->name, name) == 0)
            return t;
    }
    return 0;
}

// FUNCTION: 0x0004dd00 ?HudLoadSignTextures@@YA_NXZ (NONMATCHING the sprintf/Find loops and name table match; the game's inline lookups keep &dict->count in a register and spill &dict->entries to a stack slot (esi = index*16) where ours keeps the dictionary pointer in ESI, so buf sits 4 bytes lower and every inline loop differs; tried: buf size 16/20, FindInline as forceinline pointer-param helper)
// Looks the HUD's sign and boost-effect textures up by name in the HUD texture dictionary (called
// from 0x6362A, the HUD set-up).
bool HudLoadSignTextures()
{
    char name[20];
    int *tex = g_signTex;                       // 0x004607C8: 30 core frames, then the tail array
    for (int i = 0; i < 30; i++) {
        sprintf(name, "boostfirecore%02d", i + 1);
        tex[i] = (int)g_hudTextures->Find(name);
    }
    int *edge = g_signMem;                      // 0x00460848 ...
    for (int i = 0; i < 41; i++) {
        sprintf(name, "boostfireedge%02d", i + 1);
        edge[i] = (int)g_hudTextures->Find(name);
    }
    for (int i = 0; i < 20; i++) {
        sprintf(name, "boostfireover%02d", i + 1);
        g_signA[i] = (int)FindInline(g_hudTextures, name);
    }
    g_signBits = FindInline(g_hudTextures, "boostbits");
    g_signCore = FindInline(g_hudTextures, "boostearnflame");
    for (int i = 0; i < 17; i++)
        g_signB[i] = (int)g_hudTextures->Find(g_signNames[i]);
    g_signHud = FindInline(g_hudTextures, "hud");
    g_signFlare = FindInline(g_hudTextures, "boostflare");
    g_signHealth = FindInline(g_hudTextures, "health_bar");
    g_boostTexture = FindInline(g_hudTextures, "Aftertouch");
    g_signElement = FindInline(g_hudTextures, "hud_element01");
    g_signStars = FindInline(g_hudTextures, "hud_boost_stars");
    return true;
}

static __forceinline void RegisterWidget(CHudWidget *w, int player, int nPools, int nSprites,
                                         int nTexts)
{
    w->Register(player, w->m_owner, nPools, nSprites, nTexts);
}

// FUNCTION: 0x0004e100
bool CHudWidget::Init(int nPools, int player, int nSprites, int nTexts, int anchor, int flags)
{
    CONV_STACK_THIS();
    m_flags = flags;
    m_anchor = anchor;
    m_nPools = nPools;
    m_player = player;
    RegisterWidget(this, player, nPools, nSprites, nTexts + 1);
    CVec2 pos = m_owner->players[m_player].AnchorPos(m_anchor);
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    CVec2 scale(1.0f, 1.0f);
    CSpriteLayer *layer = m_owner->players[m_player].view.layer;
    m_root = layer->CreateNode(pos, scale, white);
    return true;
}

// FUNCTION: 0x0004e1b0  (NONMATCHING slide-vector temp slots: game offset at esp+0x18 and copy at +0x20, anchor at +0x10, ours swapped; tried: off local + anchor = anchor + off; suspect: operator form, e.g. += or an inline Place-like helper; best score 19)
void CHudWidget::SetFade(float t, bool fadeIn, int a, int b)
{
    if ((t == 1.0f && !fadeIn) || (t == 0.0f && fadeIn))
        SetVisible(fadeIn);
    if (fadeIn)
        t = 1.0f - (1.0f - (1.0f - t) * (1.0f - t));
    else
        t = t * t;
    if (!(m_flags & 0x10)) {
        CVec2 anchor = m_owner->players[m_player].AnchorPos(m_anchor);
        float d = kSlideDistance * t;
        CVec2 off = g_hudSlideDirs[m_anchor] * d;
        anchor = anchor + off;
        m_root->pos = anchor;
    }
    CVec4 colour;
    colour.x = 1.0f;
    colour.y = 1.0f;
    colour.z = 1.0f;
    colour.w = 1.0f - t;
    m_root->colour = colour;
}

// FUNCTION: 0x0004e2f0
void CHudWidget::Slot2(bool on, int state, int prevState)
{
}

// FUNCTION: 0x0004e300
void CHudWidget::SetVisible(bool show)
{
    CHudView *view = &m_owner->players[m_player].view;
    {
        int i = m_poolId;
        if (i < m_nPools + m_poolId) {
            do {
                unsigned int f = (view->pools[i]).flags;
                if (show) {
                    view->pools[i].flags = f = (f & ~1);
                } else {
                    view->pools[i].flags = f = (1 | f);
                }
                ++i;
            } while (i < m_poolId + m_nPools);
        }
    }
}

// FUNCTION: 0x0004e360
void CHudWidget::SetPoolLayers()
{
    CHudView *view = &m_owner->players[m_player].view;
    for (int i = 0; i < m_nPools; i++)
        view->pools[m_poolId + i].layer = m_owner->players[m_player].m_64;
}

#ifdef B3_MVP
// MVP only (mvploop47): DrawBoostGlow 0x4B4D0 (C_vt_003AB368.cpp) reads s_signStyle[0] (0x54F510: the pop-up
// shadow colour, then its offset and spread) by absolute address; the table is TU-local here.
const float *Mvp_SignStyle0()
{
    return &s_signStyle[0].colour.x;
}

#include "cg1/fenode.h"
// MVP only: CSpriteLayer::CreateNode is the 2D library's CFeNode::AddChildAt 0x1C15A0 (render2d_005)
// under a second name. Forwarding keeps each name's own LTCG convention (an alias would not:
// mvp_loop13 rule). MERGE ITEM: CSpriteLayer is CFeNode; use AddChildAt directly.
CHudSprite *CSpriteLayer::CreateNode(const CVec2 &pos, const CVec2 &scale, const CVec4 &colour)
{
    return (CHudSprite *)((CFeNode *)this)->AddChildAt(&pos, &scale, &colour);
}

// MVP only (mvploop16): the HUD's names for 2D-library functions (no VA on their declarations, so they
// trapped). CHudSprite::SetImage is CFeSprite::SetImage 0x1C19A0 (render2d_005), HudFlush is Set2DMode
// 0x1C82E0 (render2d_006). CHudView::Render (CSpriteView::Render 0x1C67D0) is forwarded in
// src/render/eatrax.cpp's MVP block (eatrax.h's CFont clashes with this header's).
// MERGE ITEM: one declaration per function.
#include "frontend/C_vt_003AB5D8.h"
void Set2DMode(int mode);                                          // 0x001C82E0 (cg1/twod.h)
void CHudSprite::SetImage(const CVec2 *pos, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour,
                          struct CTexture *texture, const CVec2 *uv0, const CVec2 *uv1, int flags)
{
    ((CFeSprite *)this)->SetImage(pos, pivot, size, colour, texture, uv0, uv1, flags);
}

void HudFlush(int mode)
{
    Set2DMode(mode);
}

// MVP only: CHudSprite::SetText is CFeSprite::SetText 0xF68E0 (frontend/render/render_004.cpp).
// Without this forwarder it trapped, so HUD text sprites never got a draw callback and Draw2DPool
// called a null pointer (mvploop23 r2). MERGE ITEM: one declaration per function.
void CHudSprite::SetText(const CVec2 *pos, const CVec4 *colour, const CVec4 *colour2, float height,
                         float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                         const wchar_t *text)
{
    ((CFeSprite *)this)->SetText(pos, colour, colour2, height, scale, flags, maxWidth, pivot,
                                 (const unsigned short *)text);
}
#endif
