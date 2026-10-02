// Score combo: award and scoring-event posting (config/tu_split.csv tu 496, 0x199D60-0x199EB0).
// The object is the per-racer score combo at CRacer+0x11F4 (include/score/combo.h).
#include "score/combo.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "core/maths.h"
#include "core/defs.h"

// FUNCTION: 0x00199d60
// Posts award 0xC3 (PostMessage inlined). One caller (0x29E68, game-mode rules).
void CScoreCombo::PostAwardC3()
{
    Post(0xC3, 0, -1, false);
}

// FUNCTION: 0x00199e10
// Shows the message of a scoring event (cycling through its variants) and, when the mode scores
// events, adds its points to the racer. Tail-called from 0x17BF8E.
void CScoreCombo::ScoreEvent(int event)
{
    if (event == SCOREEVENT_NONE)
        return;
    int variants = g_scoreEvents[event].variants;
    int points = g_scoreEvents[event].points;
    int msg = g_scoreEvents[event].message;
    if (variants) {
        msg += m_variant++ % variants;
        if (m_variant > 1000)
            m_variant = 0;
    }
    Post(msg, points, 1, false);
    CRaceProgress *progress = &m_racer->progress;
    if (g_race.current->mode->ScoreFlags() & 1) {
        int n = (int)(float)points;
        ProgressPointsA(progress) += n;
        ProgressPointsB(progress) += n;
    }
}

// The out-of-line copy of the header inline (score.cpp's range, 19 callers). Recorded here
// because this TU's harness builds it (ScoreEvent calls it, PostAwardC3 inlines it).
// FUNCTION: 0x00199350 ?Post@CScoreCombo@@
HEADER_INLINE(bool CScoreCombo::Post(int msg, int value, int mask, bool force))
