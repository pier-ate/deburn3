// Boost bar: adding boost (config/tu_split.csv tu 476, 0x17A530-0x17A5B0). See include/score/boostbar.h.
#include "score/boostbar.h"
#include "gamemodes/gamemode.h"
#include "game/raceobj.h"

// FUNCTION: 0x0017a530
// Adds earned boost, scaled by the bar's multiplier and the game mode's earning scale. Not while a
// replay is showing. 13 callers (score handlers 0x1946D9.., game modes 0x29E7E, AI 0x171DEA).
void CBoostBar::Add(float amount)
{
    if (g_game.IsShowingReplay())
        return;
    amount = (m_bonus + m_multiplier) * amount;
    CB3GameMode *mode;
    if (g_game.current && (mode = g_game.current->mode) != 0)
        amount = mode->GetBoostEarnScale() * amount;
    m_earned += amount;
    m_fill += amount;
    if (m_fill > m_size)
        m_fill = m_size;
}
