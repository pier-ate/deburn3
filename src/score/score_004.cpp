// Score combo: award and scoring-event posting (config/tu_split.csv tu 496, 0x199D60-0x199EB0).
// The object is the per-racer score combo at CRacer+0x11F4 (include/score/combo.h).
#include "score/combo.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "core/maths.h"
#include "core/defs.h"

// The out-of-line copy of the header inline (score.cpp's range, 19 callers). Recorded here
// because this TU's harness builds it (ScoreEvent calls it, PostAwardC3 inlines it).
// FUNCTION: 0x00199350 ?Post@CScoreCombo@@
HEADER_INLINE(bool CScoreCombo::Post(int msg, int value, int mask, bool force))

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
    if (g_game.current->mode->ScoreFlags() & 1) {
        int n = (int)(float)points;
        ProgressPointsA(progress) += n;
        ProgressPointsB(progress) += n;
    }
}

// ---- score_005.cpp before the merge (tools/filemerge.py) ----
// FUNCTION: 0x00199eb0
// Award 0xC5 + type (types 0..2) with a value; CScoreCombo::Post inlined three times and
// tail-merged. One caller (0x25E4B, game-mode rules).
void CScoreCombo::PostAward(int type, int value)
{
    switch (type) {
    case 0:
        Post(0xC5, value, 3, false);
        break;
    case 1:
        Post(0xC6, value, 3, false);
        break;
    case 2:
        Post(0xC7, value, 3, false);
        break;
    }
}

// ---- score_006.cpp before the merge (tools/filemerge.py) ----
// FUNCTION: 0x0019a030
// Two callers (0x18F4F9, 0x18F53F, this = racer+0x11F4).
int CScoreCombo::CurrentEvent() const
{
    if (m_kind > 0)
        return m_lastEvent;
    return 0;
}
