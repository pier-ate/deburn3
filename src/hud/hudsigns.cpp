// HUD sign textures and the widget base class CB3HUDComponent (provisional; config/tu_split.csv tu 91,
// 0x4DA90-0x4E3B0, .CRT$XCU seg 85). The base methods (Init, UpdateTransition, Slot2, SetVisible,
// AdjustScalingForSplitScreen) are shared by every widget in vtables 0x3AB2FC-0x3AB3C8.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

const float krSignShadowAlpha = 0.25f;

#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"

const float krSignShadowOffset = 1.2f;

#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include "hud/hudwidget.h"
#include "hud/signstyle.h"

#include "core/conv.h"
#include <string.h>
#include <stdio.h>

// The file's own constants, in the game's order (row 98 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const char *const kHudTextureName = "hud";
const char *const kBoostFlareTextureName = "boostflare";
const char *const kHealthBarTextureName = "health_bar";
const char *const kHudElementTextureName = "hud_element01";
const char *const kAftertouchTextureName = "Aftertouch";
const char *const kBoostStarsTextureName = "hud_boost_stars";
const char *const kFireCoreTextureName = "boostfirecore%02d";
const char *const kFireEdgeTextureName = "boostfireedge%02d";
const char *const kFireOverTextureName = "boostfireover%02d";
const char *const kBoostBitsTextureName = "boostbits";
const char *const kBoostEarnTextureName = "boostearnflame";
extern const char *const g_signNames[17] = { "hud_sign_flame", "hud_sign_skull", "hud_award_star", "hud_signs_td", "MedalGold", "MedalSilver", "MedalBronze", "HUD_crash_boost", "HUD_crash_score01", "HUD_crash_score02", "HUD_crash_score03", "HUD_crash_x2", "HUD_crash_x4", "HUD_crash_breaker", "HUD_crash_skull", "HUD_crash_stealer", "Bad" };

// The names above, read once so that they stay in the file (HudLoadSignTextures has them as literals, see there).
inline const char *SignTextureName(int i) { const char *const names[] = { kHudTextureName, kBoostFlareTextureName, kHealthBarTextureName, kHudElementTextureName, kAftertouchTextureName, kBoostStarsTextureName, kFireCoreTextureName, kFireEdgeTextureName, kFireOverTextureName, kBoostBitsTextureName, kBoostEarnTextureName }; return names[i]; }
const int knSlideDistance = 80;
const float krSlideRange = (float)knSlideDistance;                      // 0x0054F4E4 80


// The sign style table (TU-local bss at 0x0054F510, three 0x20-byte entries) and the sign
// state arrays the reset below clears (.data 0x00460770-0x00460938, owned elsewhere in this TU;
// their members are not identified yet, so they are plain dword arrays).
SHudSignStyle g_signStyle[3];                   // 0x0054F510 (b4x: hud/signstyle.h, the countdown points into it too)
extern int g_signA[20];                         // 0x00460770
extern int g_signTex[30];                       // 0x004607C8..0x00460840 (the sign textures, 0x4DD00: 30 slots; the last, [29], is at 0x46083C; g_signHealth / g_signFlare follow it at their own addresses)
extern int g_signMem[41];                     // 0x00460848
extern int g_strikePipLayers[17];               // 0x004608F0 (hud_008, strikeout: the HUD icon textures)
// Also zeroed by HudResetSigns (esc309: the game stores 0 to all of them; declared again below).
extern CTexture *g_signCore;                    // 0x004607C4
extern CTexture *g_signHealth;                  // 0x00460840 (right after g_signTex[29])
extern CTexture *g_signFlare;                   // 0x00460844
extern CTexture *g_signHud;                     // 0x00460934
extern CTexture *g_signBits;                    // 0x00460938

// FUNCTION: 0x0004da90
// f11b 69 -> MATCH: the sign textures are ONE array of 30 (0x4607C8-0x46083C) cleared by one loop: the game's
// lone late EAX store to 0x46083C is that loop's last element, which the scheduler delays (a loop of 29 delays
// [28] the same way: 25). The loop's zero register (EAX) then also serves memset and the five scalar stores; with
// separate tex/tail loops the scalars took B's EDX zero. g_signBits / g_signCore sit before the g_strikePipLayers
// loop and g_signHud / g_signFlare / g_signHealth after it (6 -> 0: the game stores B[16] between core and hud).
// History (esc421 200 -> 69: the pad is a CVec2 local struct-copied (the game's movss [esp+8] / mov eax,[esp+8] dword copies), the style colour+pad in one 3-iteration loop, A as ONE loop of 20 (ECX zero web) and B as one loop of 17 (EDX web): each fully unrolled loop gets its own zero register; left: the five scalar texture stores share B's EDX zero in ours (game: the EAX zero of tex/tail/memset); tried scalars after the tail loop (106), after memset (112), last (98), before the tex loop (229), tail as 7 (106), pad copies after the tex loop (152), separate colour/pad loops (96); the store schedule of the zeroing of the parallel arrays is interleaved in the original; the array split is a guess from the store addresses; esc309 behaviour fix: the game also zeroes g_signTail[4] (0x46083C), g_signBits, g_signCore, g_signHud, g_signFlare and g_signHealth, which the draft missed: 154 -> 200 with the stores added, same with B[16] split out in the game's order)
void HudResetSigns()
{
    CVec4 colour;
    colour.x = 0.0f;
    colour.y = 0.0f;
    colour.z = 0.0f;
    colour.w = krSignShadowAlpha;
    CVec2 pad(krSignShadowOffset, krSignShadowOffset);
    for (int i = 0; i < 3; i++) {
        g_signStyle[i].colour = colour;
        g_signStyle[i].pad = pad;
    }
    g_signStyle[0].size.x = 2.2f;
    g_signStyle[0].size.y = 2.2f;
    g_signStyle[1].size.x = 3.0f;
    g_signStyle[1].size.y = 3.0f;
    g_signStyle[2].size.x = 4.0f;
    g_signStyle[2].size.y = 4.0f;
    for (int i = 0; i < 30; i++)
        g_signTex[i] = 0;
    memset(g_signMem, 0, sizeof(g_signMem));
    for (int i = 0; i < 20; i++)
        g_signA[i] = 0;
    g_signBits = 0;
    g_signCore = 0;
    for (int i = 0; i < 17; i++)
        g_strikePipLayers[i] = 0;
    g_signHud = 0;
    g_signFlare = 0;
    g_signHealth = 0;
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

// The same lookup through an entry pointer (the 'boostfireover' loop's form: its address operands
// come out entries-index, not index-entries, only this way).
static __forceinline CTexture *FindInline2(CTexDict *dict, const char *name)
{
    for (int i = 0; i < dict->count; i++) {
        CTexDict::Entry *e = &dict->entries[i];
        CTexture *t = e->tex;
        if (_stricmp(t->name, name) == 0)
            return t;
    }
    return 0;
}

// FUNCTION: 0x0004dd00 ?HudLoadSignTextures@@YA_NXZ
// Looks the HUD's sign and boost-effect textures up by name in the HUD texture dictionary (called
// from 0x6362A, the HUD set-up).
bool HudLoadSignTextures()
{
    char name[16];
    int *tex = g_signTex;                       // 0x004607C8: 30 core frames, then the tail array
    for (int i = 0; i < 30; i++) {
        sprintf(name, "boostfirecore%02d", i + 1);      // q9x: the texture names stand here as literals: through the constants above, one address operand of the Finds turns round
        tex[i] = (int)g_hudTextures->Find(name);
    }
    int *edge = g_signMem;                      // 0x00460848 ...
    for (int i = 0; i < 41; i++) {
        sprintf(name, "boostfireedge%02d", i + 1);
        edge[i] = (int)g_hudTextures->Find(name);
    }
    for (int i = 0; i < 20; i++) {
        sprintf(name, "boostfireover%02d", i + 1);
        g_signA[i] = (int)FindInline2(g_hudTextures, name);
    }
    g_signBits = FindInline(g_hudTextures, "boostbits");
    g_signCore = FindInline(g_hudTextures, "boostearnflame");
    for (int i = 0; i < 17; i++)
        g_strikePipLayers[i] = (int)g_hudTextures->Find(g_signNames[i]);
    g_signHud = FindInline(g_hudTextures, "hud");
    g_signFlare = FindInline(g_hudTextures, "boostflare");
    g_signHealth = FindInline(g_hudTextures, "health_bar");
    g_boostTexture = FindInline(g_hudTextures, "Aftertouch");
    g_signElement = FindInline(g_hudTextures, "hud_element01");
    g_signStars = FindInline(g_hudTextures, "hud_boost_stars");
    return true;
}

static __forceinline void RegisterWidget(CB3HUDComponent *w, int player, int nPools, int nSprites,
                                         int nTexts)
{
    w->Register(player, w->m_owner, nPools, nSprites, nTexts);
}

// FUNCTION: 0x0004e100
bool CB3HUDComponent::Init(int nPools, int player, int nSprites, int nTexts, int anchor, int flags)
{
    CONV_STACK_THIS();
    m_flags = flags;
    m_anchor = anchor;
    m_nPools = nPools;
    m_player = player;
    RegisterWidget(this, player, nPools, nSprites, nTexts + 1);
    CVec2 pos = m_owner->players[m_player].GetAlignPos(m_anchor);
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

// FUNCTION: 0x0004e1b0
// (history: was NONMATCHING slide-vector temp slots: game offset at esp+0x18 and copy at +0x20, anchor at +0x10, ours swapped; tried: off local + anchor = anchor + off; suspect: operator form, e.g. += or an inline Place-like helper; best score 19)
void CB3HUDComponent::UpdateTransition(float t, bool fadeIn, int a, int b)
{
    if ((t == 1.0f && !fadeIn) || (t == 0.0f && fadeIn))
        SetVisible(fadeIn);
    if (fadeIn)
        t = 1.0f - (1.0f - (1.0f - t) * (1.0f - t));
    else
        t = t * t;
    if (!(m_flags & 0x10)) {
        CVec2 anchorPos = m_owner->players[m_player].GetAlignPos(m_anchor);
        float slideDist = krSlideRange * t;
        CVec2 slideOffset = g_hudSlideDirs[m_anchor] * slideDist;
        anchorPos.x = anchorPos.x + slideOffset.x;
        anchorPos.y = anchorPos.y + slideOffset.y;
        m_root->pos = anchorPos;
    }
    CVec4 colour;
    colour.x = 1.0f;
    colour.y = 1.0f;
    colour.z = 1.0f;
    colour.w = 1.0f - t;
    m_root->colour = colour;
}

// FUNCTION: 0x0004e2f0
void CB3HUDComponent::Slot2(bool on, int state, int prevState)
{
}

// FUNCTION: 0x0004e300
void CB3HUDComponent::SetVisible(bool show)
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
void CB3HUDComponent::AdjustScalingForSplitScreen()
{
    CHudView *view = &m_owner->players[m_player].view;
    for (int i = 0; i < m_nPools; i++)
        view->pools[m_poolId + i].layer = m_owner->players[m_player].m_64;
}

#ifdef B3_MVP
// (esc230) The MVP forwarders that were here (CSpriteLayer::CreateNode, CHudSprite::SetImage/SetText,
// HudFlush) are __forceinline views in hud/hudwidget.h now: the final link called traps for them.
#endif

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
C2DTexture *g_boostGlowTex[20];                          // 0x00460770
CTexture *g_boostTexture;                                // 0x004607C0
C2DTexture *g_boostSpriteTex;                            // 0x004607C4
C2DTexture *g_boostTileTex[30];                          // 0x004607C8
CTexture *g_signHealth;                                  // 0x00460840
CTexture *g_signFlare;                                   // 0x00460844
C2DTexture *g_boostFlameTexTable[41];                    // 0x00460848
int g_strikePipLayers[17];                               // 0x004608F0
CTexture *g_signHud;                                     // 0x00460934
C2DTexture *g_boostFlameTex;                             // 0x00460938
C2DTexture *g_hudBarTexture;                             // 0x0046093C
C2DTexture *g_boostPipTex;                               // 0x00460940
// ==== end of data ====
