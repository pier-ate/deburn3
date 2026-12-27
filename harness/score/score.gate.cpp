// Real CrossedGate (0x19A9E0, matching in score/scoregate) and its SegmentHitsSphere stand-in for score.cpp.
#include "../../src/score/scoregate.cpp"
#include "scoregate.sphere.cpp"
// CBoostBar::Add (0x17A530) for ScoreTakedownEvent: the body of src/score/boostbar.cpp as a copy. The whole file as a source
// costs ScoreTakedownEvent its match (q5x: 0x1935F0; the tunables' definitions come with it).
#include "score/boostbar.h"
#include "gamemodes/gamemode.h"
#include "game/raceobj.h"
void CBoostBar::Add(float amount)
{
    if (g_game.IsShowingReplay())
        return;
    amount = (m_bonus + m_multiplier) * amount;
    CB3StageLogic *mode;
    if (g_game.current && (mode = g_game.current->mode) != 0)
        amount = mode->GetBoostEarnScale() * amount;
    m_earned += amount;
    m_fill += amount;
    if (m_fill > m_size)
        m_fill = m_size;
}
