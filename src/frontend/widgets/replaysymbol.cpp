// Two black bars that slide in at the top and the bottom of the screen, with a circle and an "R" (text 0x1AE) in the
// upper left corner, over a replay (CB3ReplayPage). On the split screen (g_splitScreenStage), in a race or a crash event, there are no bars.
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
#include "frontend/replaysymbol.h"
#include "game/b3game.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"
#include "core/vec4.h"
#include "core/textbank.h"
#include "vehicle/snapshotbuffer.h"
#include "game/eventrequest.h"
#include "frontend/feicons.h"
#include "frontend/feheap.h"
#include "frontend/fesprite.h"
#include "frontend/scrollbar.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
// The circle is 32 pixels large and 30 from the left, 22 from the top; krBarTextClearance is half its size, krTitleColumnX and
// krHeadingMiddleY are its middle, where the "R" stands.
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


// FUNCTION: 0x000d5dd0 ?Prepare@CB3ReplaySymbolComponent@@QAE_NXZ
// Shows the bars, the circle (m_circle) and the "R" in it (m_letter).
bool CB3ReplaySymbolComponent::Prepare()
{
    m_active = true;
    m_0B = false;
    int layer = m_layer;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    int top = layer + 1;
    if (!(g_session && g_session == &g_splitScreenStage)) {
        m_topBar = g_frontEndShared.m_spritePool.Alloc(root, layer);
        m_bottomBar = g_frontEndShared.m_spritePool.Alloc(root, layer);
    }
    m_circle = g_frontEndShared.m_spritePool.Alloc(root, top);
    m_letter = g_frontEndShared.m_spritePool.Alloc(root, top);
    {
        CVec2 uv1(1.0f, 1.0f);
        CVec2 size(krTitleIconSize, krTitleIconSize);
        CVec2 uv0(0.0f, 0.0f);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 pos(30.0f, krTitleTextSize);      // 22, here not a text size
        ((CFeSprite *)m_circle)->SetImage(&pos, &pivot, &size, &g_frontEndShared.m_white,
                                         g_circleTexture, &uv0, &uv1, 0);
    }
    {
        CVec2 pivot(0.5f, 0.5f);
        CVec2 anchor(krTitleColumnX, krHeadingMiddleY);
        m_letter->SetupFontText(krTitleTextSize, g_graphicsManager.m_font, &anchor, &pivot, &g_frontEndShared.m_white, g_textBank->strings[TEXT_REPLAY_R], (PFN_FeSpriteDraw)Draw2DTextB);
    }
    SlideBars(0.0f);
    return true;
}

// FUNCTION: 0x000d5f30 ?SlideBars@CB3ReplaySymbolComponent@@QAEXM@Z
// Places the two bars: `phase` 0 = just outside the screen, 1 = fully in.
void CB3ReplaySymbolComponent::SlideBars(float phase)
{
    if (g_session && g_session == &g_splitScreenStage)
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
        ((CFeSprite *)m_topBar)->Place(anchor, pivot, size, g_frontEndShared.m_black, Draw2DSprite);
    }
    {
        CVec2 anchor(0.0f, krLayoutSizeY);
        CVec2 pivot(0.0f, phase);
        CVec2 size;
        size.y = krBarHeight;
        size.x = w;
        ((CFeSprite *)m_bottomBar)->Place(anchor, pivot, size, g_frontEndShared.m_black, Draw2DSprite);
    }
}

// FUNCTION: 0x000d6070
// Slot 0: slides the bars while the screen opens or closes; the circle and the "R" are only seen once it is open.
void CB3ReplaySymbolComponent::UpdateFrame(int arg)
{
    CVec4 colour = g_frontEndShared.m_white;
    int phase = g_frontEndShared.m_phase;
    if (phase >= CFrontEndShared::PHASE_FADE_IN) {
        if (phase > CFrontEndShared::PHASE_BACK) {      // the order of the tests must stay
            if (phase != CFrontEndShared::PHASE_SHOWN)
                goto zero;
            goto keep;
        }
        SlideBars(g_frontEndShared.m_progress);
    }
zero:
    colour.w = 0.0f;
keep:
    m_circle->colour = colour;
    m_letter->colour = colour;
}

// FUNCTION: 0x000d60f0
// Slot 1: takes everything off the screen.
void CB3ReplaySymbolComponent::Release()
{
    int layer = m_layer;
    m_active = false;
    g_frontEndShared.m_spritePool.Free(layer + 1, m_circle);
    m_circle = 0;
    g_frontEndShared.m_spritePool.Free(layer + 1, m_letter);
    m_letter = 0;
    if (!(g_game.current && g_game.current == &g_splitScreenStage)) {
        g_frontEndShared.m_spritePool.Free(layer, m_topBar);
        m_topBar = 0;
        g_frontEndShared.m_spritePool.Free(layer, m_bottomBar);
        m_bottomBar = 0;
    }
}

#include "core/startvalue.h"
