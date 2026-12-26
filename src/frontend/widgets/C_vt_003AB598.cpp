// Front-end widget C_vt_003AB598 (config/tu_split.csv tu 314, 0xD5DD0-0xD6160, .CRT$XCU segment
// 299: headers H1 H2 H3 H5 H4 H6). Not decompiled yet: 0xD5DD0 (set-up, this=EBX), 0xD5F30
// (slides the bars; this=ECX, the phase fraction in XMM4) and 0xD6070 (slot 0, which calls it).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/oldnames.h"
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
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 313 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krTitleTextSize  = 22.0f;
const float krTitleSlideTime = 0.6f;
const float krBarSlideTime   = 0.3f;
const float krTitleIconSize  = 32.0f;
const float krBarHeight      = 64.0f;

const float krBarMoveTime = krTitleSlideTime + krBarSlideTime;          // 0x00571414 0.9
const float krBarTextClearance = krTilePixels;                          // 0x00571448 16
const float krTitleColumnX = krBarTextClearance + krMenuRightMargin;    // 0x00571408 46
const float krHeadingMiddleY = krBarTextClearance + krMenuBottomMargin; // 0x00571464 38
const float krBarExtentX = krMenuTotalWidth;                            // 0x00571474 640


// FUNCTION: 0x000d5dd0 ?Func_D5DD0@C_vt_003AB598@@QAE_NXZ
// Builds the letterbox bars (not in the 2-player crash set-up), the icon and its caption.
bool C_vt_003AB598::Func_D5DD0()
{
    m_active = true;
    m_0B = false;
    int layer = m_layer;
    int root = g_feFade.m_texDict.m_textureId;
    int top = layer + 1;
    if (!(g_session && (void *)g_session == &g_game.crashSetup2P)) {
        m_barA = g_feFade.m_texDict.Alloc(root, layer);
        m_barB = g_feFade.m_texDict.Alloc(root, layer);
    }
    m_iconA = g_feFade.m_texDict.Alloc(root, top);
    m_iconB = g_feFade.m_texDict.Alloc(root, top);
    {
        CVec2 uv1(1.0f, 1.0f);
        CVec2 size(krTitleIconSize, krTitleIconSize);
        CVec2 uv0(0.0f, 0.0f);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 pos(30.0f, krTitleTextSize);
        ((CFeSprite *)m_iconA)->SetImage(&pos, &pivot, &size, &g_feFade.m_white,
                                         g_feTexture46467C, &uv0, &uv1, 0);
    }
    {
        CVec2 pivot(0.5f, 0.5f);
        CVec2 anchor(krTitleColumnX, krHeadingMiddleY);
        m_iconB->SetupFontText(krTitleTextSize, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.m_white, g_textBank->strings[0x1AE], (PFN_FeSpriteDraw)Draw2DTextB);
    }
    SlideBars(0.0f);
    return true;
}

// FUNCTION: 0x000d5f30 ?SlideBars@C_vt_003AB598@@QAEXM@Z
// Matching notes: the bars are placed with the inline CFeSprite::Place, whose by-reference anchor/pivot/size
// locals get their own slots (esc51). esc303: the layout globals are not escaped in the driver (the game
// never takes their addresses: the g_fe_571450 load then moves above the draw store), and the XMM numbers
// follow first use: 64.0 (size.y) first, then phase (pivot.y, the XMM4 param), then w read late.
// Slides the two bars in from the top and bottom; phase 0 = fully in.
void C_vt_003AB598::SlideBars(float phase)
{
    if (g_session && (void *)g_session == &g_game.crashSetup2P)
        return;
    float w;
    {
        CVec2 anchor(0.0f, 0.0f);
        CVec2 pivot;
        CVec2 size;
        size.y = krBarHeight;
        pivot.y = 1.0f - phase;
        pivot.x = 0.0f;
        w = krBarExtentX;
        size.x = w;
        ((CFeSprite *)m_barA)->Place(anchor, pivot, size, g_feFade.m_black, Draw2DSprite);
    }
    {
        CVec2 anchor(0.0f, krLayoutSizeY);
        CVec2 pivot(0.0f, phase);
        CVec2 size;
        size.y = krBarHeight;
        size.x = w;
        ((CFeSprite *)m_barB)->Place(anchor, pivot, size, g_feFade.m_black, Draw2DSprite);
    }
}

// FUNCTION: 0x000d6070
void C_vt_003AB598::Slot0(int arg)
{
    CVec4 colour = g_feFade.m_white;
    int phase = g_feFade.m_phase;
    if (phase >= 2) {
        if (phase > 4) {                // then-arm first: the slide call lands after these tests
            if (phase != 5)
                goto zero;
            goto keep;
        }
        SlideBars(g_feFade.m_progress);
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
    g_feFade.m_texDict.Free(layer + 1, m_iconA);
    m_iconA = 0;
    g_feFade.m_texDict.Free(layer + 1, m_iconB);
    m_iconB = 0;
    if (!(g_game.current && g_game.current == &g_special)) {
        g_feFade.m_texDict.Free(layer, m_barA);
        m_barA = 0;
        g_feFade.m_texDict.Free(layer, m_barB);
        m_barB = 0;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
