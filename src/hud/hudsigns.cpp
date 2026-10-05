// HUD sign textures and the widget base class CHudWidget (provisional; config/tu_split.csv tu 91,
// 0x4DA90-0x4E3B0, .CRT$XCU seg 85). The base methods (Init, SetFade, Slot2, SetVisible,
// SetPoolLayers) are shared by every widget in vtables 0x3AB2FC-0x3AB3C8.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/hudwidget.h"

#include "core/conv.h"
#include <string.h>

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

// FUNCTION: 0x0004e100  (NONMATCHING: scheduling of the Register/AnchorPos argument set-up (stand-in Register convention))
bool CHudWidget::Init(int nPools, int player, int nSprites, int nTexts, int anchor, int flags)
{
    CONV_STACK_THIS();
    m_flags = flags;
    m_anchor = anchor;
    m_nPools = nPools;
    m_player = player;
    Register(player, m_owner, nPools, nSprites, nTexts + 1);
    CVec2 pos = m_owner->players[m_player].AnchorPos(m_anchor);
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    CVec2 scale(1.0f, 1.0f);
    m_root = m_owner->players[m_player].view.layer->CreateNode(pos, scale, white);
    return true;
}

// FUNCTION: 0x0004e1b0  (NONMATCHING: this in ESI instead of EDI, following SetVisible)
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
        m_root->pos = anchor + g_hudSlideDirs[m_anchor] * d;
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
