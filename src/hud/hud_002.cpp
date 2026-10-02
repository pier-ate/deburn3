// Countdown widget (provisional; config/tu_split.csv tu 94, 0x4F990-0x4FCA0, .CRT$XCU seg 88).
// Refresh (0x4FA10) is not decompiled yet.
#include "core/hconst/h1.h"             // seg 88: H1 H2 H3 H4 H5
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include "hud/countdownwidget.h"

// FUNCTION: 0x0004f990
bool CCountdownWidget::Init(int player, int anchor, int flags, bool allRacers)
{
    CHudWidget::Init(1, player, 1, 0, anchor, flags);
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    m_allRacers = allRacers;
    m_racer = player;
    m_slot = -1;
    m_sprite = view->AllocSprite(pool, m_root);
    return true;
}

// FUNCTION: 0x0004f9e0
void CCountdownWidget::Update(float dt)
{
    if (m_slot == -1)
        m_slot = g_raceState.racerPool[m_racer].progress.slot;
    Refresh();
}
