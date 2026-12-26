// HUD view anchors, state changes, widget registration and the race position widget
// (provisional; config/tu_split.csv tu 103, 0x53BE0-0x54610, .CRT$XCU seg 97).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/positionwidget.h"
#include "audio/sfxplayer.h"

#include <float.h>
#include "core/conv.h"
#include "render/graphicsmgr.h"

// FUNCTION: 0x00053be0
CVec2 CB3HUD::GetAlignPos(int anchor)
{
    if (anchor == 8)
        return CVec2(0.0f, 0.0f);
    CVec2 size = rectMax - rectMin;
    CVec2 offset = g_hudAnchors[anchor] * size;
    return rectMin + offset;
}

// FUNCTION: 0x00053c90
CVec2 CB3HUD::PivotPos(const CVec2 &pivot)
{
    CVec2 size = rectMax - rectMin;
    CVec2 offset = pivot * size;
    return rectMin + offset;
}

// FUNCTION: 0x00053d20
void CB3HUD::SetState(int newState)
{
    if (state == newState)
        return;
    if (fade > 0.0f) {
        pending = newState;
        return;
    }
    if (newState != 4) {
        CRacer *racer = &g_raceState.racerPool[player];
        if (racer && g_raceState.racerPool[player].progress.state == 3)
            return;
    }
    prevState = state;
    state = newState;
    pending = 6;
    if (newState != 2 && prevState != 2)
        fade = 0.4f;
    else
        fade = 0.0f;
    int mask = g_hudStateMasks[newState];
    for (CB3HUDComponent *w = widgets; w; w = w->m_next) {
        bool on = (w->m_flags & mask) != 0;
        w->Slot2(on, state, prevState);
        w->UpdateTransition(0.0f, on, state, prevState);
    }
}

// FUNCTION: 0x00053de0
void CB3HUDComponent::Register(int player, CB3HUDManager *owner, int nPools, int nSprites, int nTexts)
{
    CB3HUD *p = &owner->players[player];
    m_poolId = (short)p->nPools;
    p->nPools += nPools;
    p->nSprites += nSprites;
    p->nTexts += nTexts;
    m_next = p->widgets;
    p->widgets = this;
    g_hudMaxTexts = MaxInt(p->nTexts, g_hudMaxTexts);
    g_hudMaxSprites = MaxInt(p->nSprites, g_hudMaxSprites);
    g_hudMaxPools = MaxInt(p->nPools, g_hudMaxPools);
}
