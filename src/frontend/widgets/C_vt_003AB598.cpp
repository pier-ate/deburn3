// Front-end widget C_vt_003AB598 (config/tu_split.csv tu 314, 0xD5DD0-0xD6160, .CRT$XCU segment
// 299: headers H1 H2 H3 H5 H4 H6). Not decompiled yet: 0xD5DD0 (set-up, this=EBX), 0xD5F30
// (slides the bars; this=ECX, the phase fraction in XMM4) and 0xD6070 (slot 0, which calls it).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB598.h"
#include "game/raceobj.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"
#include "core/vec4.h"
#include "core/textbank.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "frontend/feicons.h"
#include "frontend/feheap.h"
#include "frontend/fesprite.h"
#include "frontend/C_vt_003AB5D8.h"

extern CVec4 g_feBackdropColour;        // 0x00557980
extern float g_fe_571474;               // 0x00571474 (bar width)
extern float g_fe_571450;               // 0x00571450 (bottom bar's rest position)
extern float g_fe_571408;               // 0x00571408 (title anchor)
extern float g_fe_571464;               // 0x00571464
extern CTexture *g_feTexture46467C;     // 0x0046467C (g_carSlots+0x664)

// FUNCTION: 0x000d5dd0 ?Func_D5DD0@C_vt_003AB598@@QAE_NXZ (NONMATCHING g_feTextureId is loaded into ESI before the two byte stores (original: after them, with layer in EDI), so the first instructions and the float store order differ; call arguments, frame (0x28) and convention (this=EBX, bool) match; tried: root local early/late, direct g_feTextureId uses (swaps ESI/EDI), layer+1 local first, scoped sprite locals)
// Builds the letterbox bars (not in the 2-player crash set-up), the icon and its caption.
bool C_vt_003AB598::Func_D5DD0()
{
    m_active = true;
    m_0B = false;
    int layer = m_layer;
    int root = g_feTexDict.m_textureId;
    int top = layer + 1;
    if (!(g_session && (void *)g_session == &g_crashSetup2P)) {
        m_barA = g_feTexDict.Alloc(root, layer);
        m_barB = g_feTexDict.Alloc(root, layer);
    }
    m_iconA = g_feTexDict.Alloc(root, top);
    m_iconB = g_feTexDict.Alloc(root, top);
    {
        CVec2 uv0(0.0f, 0.0f);
        CVec2 pos(30.0f, 22.0f);
        CVec2 uv1(1.0f, 1.0f);
        CVec2 size(32.0f, 32.0f);
        CVec2 pivot(0.0f, 0.0f);
        ((CFeSprite *)m_iconA)->SetImage(&pos, &pivot, &size, (const CVec4 *)g_feCameraTarget,
                                         g_feTexture46467C, &uv0, &uv1, 0);
    }
    {
        CVec2 anchor(g_fe_571408, g_fe_571464);
        CVec2 pivot(0.5f, 0.5f);
        m_iconB->SetupFontText(g_font, &anchor, &pivot, (const CVec4 *)g_feCameraTarget,
                               g_textBank->strings[0x1AE], (PFN_FeSpriteDraw)Draw2DTextB, 22.0f);
    }
    SlideBars(0.0f);
    return true;
}

// FUNCTION: 0x000d5f30 ?SlideBars@C_vt_003AB598@@QAEXM@Z (NONMATCHING frame (0x20) and every stack slot now match the game (esc51: the bars are placed with the inline CFeSprite::Place, whose by-reference anchor/pivot/size locals live across the expanded body and so get their own slots); left: the hoisted constants swap XMM registers (w=xmm5, 64.0=xmm3 in the game) and the bottom anchor's g_fe_571450 load is scheduled before the top bar's draw store; tried before esc51: temp*temp forms, hoisted w/h locals in both orders, shared named size/zero, component order; esc51: Place with temporaries (phase moves to xmm5, Slot0 differs), size declared first, one shared size; sv4_08: no w local (69), hoisted `bottom = g_fe_571450` local (26, phase moves to xmm5), size built y-first (22, same); suspect: XMM priority of w vs 64.0 (game gives 64.0 the lower register), and the g_fe_571450 load hoist is scheduling; best score 22)
// Slides the two bars in from the top and bottom; phase 0 = fully in.
void C_vt_003AB598::SlideBars(float phase)
{
    if (g_session && (void *)g_session == &g_crashSetup2P)
        return;
    float w = g_fe_571474;
    {
        CVec2 anchor(0.0f, 0.0f);
        CVec2 pivot(0.0f, 1.0f - phase);
        CVec2 size;
        size.y = 64.0f;
        size.x = w;
        ((CFeSprite *)m_barA)->Place(anchor, pivot, size, g_feBackdropColour, Draw2DSprite);
    }
    {
        CVec2 anchor(0.0f, g_fe_571450);
        CVec2 pivot(0.0f, phase);
        CVec2 size;
        size.y = 64.0f;
        size.x = w;
        ((CFeSprite *)m_barB)->Place(anchor, pivot, size, g_feBackdropColour, Draw2DSprite);
    }
}

// FUNCTION: 0x000d6070
void C_vt_003AB598::Slot0(int arg)
{
    CVec4 colour = *(const CVec4 *)g_feCameraTarget;
    int phase = g_feScreenPhase;
    if (phase >= 2) {
        if (phase > 4) {                // then-arm first: the slide call lands after these tests
            if (phase != 5)
                goto zero;
            goto keep;
        }
        SlideBars(g_fe_557A60);
    }
zero:
    colour.w = 0.0f;
keep:
    m_iconA->colour = colour;
    m_iconB->colour = colour;
}

// FUNCTION: 0x000d60f0
// Slot 1: free the sprites; the bars exist only outside special events.
void C_vt_003AB598::Release()
{
    int layer = m_layer;
    m_active = false;
    g_feTexDict.Free(layer + 1, m_iconA);
    m_iconA = 0;
    g_feTexDict.Free(layer + 1, m_iconB);
    m_iconB = 0;
    if (!(g_race.current && g_race.current == &g_special)) {
        g_feTexDict.Free(layer, m_barA);
        m_barA = 0;
        g_feTexDict.Free(layer, m_barB);
        m_barB = 0;
    }
}
