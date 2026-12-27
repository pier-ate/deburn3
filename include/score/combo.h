// The racer's scoring combo (CScoreCombo, score/scorestate.h): posting its award messages and the table of scoring events.
// Embedded at CRacer+0x11F4 (CRaceProgress::combo). Updated by ScoreComboStep (0x19A050) on every scoring event.
#ifndef SCORE_COMBO_H
#define SCORE_COMBO_H

#include "game/racers.h"

// One entry of the scoring-event table (0x003A4B40, 30 entries indexed by event; 0x1F = none).
struct SScoreEventInfo
{
    unsigned char message;              // +0 text id of the message
    unsigned char points;               // +1
    unsigned char variants;             // +2 consecutive message ids cycled through (0 = one)
    unsigned char pad;
};
enum { SCOREEVENT_NONE = 0x1F };
extern const SScoreEventInfo g_scoreEvents[30];     // 0x003A4B40 (combo.cpp)

// The two kinds of points a scoring event pays into, and the flag that blocks awards. Kept as functions: some of their
// callers only match with the inlined call.
inline int  &ProgressPointsA(CRaceProgress *p) { return p->points; }
inline int  &ProgressPointsB(CRaceProgress *p) { return p->eventPoints; }
inline int  &ProgressAttackPoints(CRaceProgress *p) { return p->attackPoints; }
inline bool RacerNoAwards(const CRacer *r) { return r->progress.crashing != 0; }

#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "core/maths.h"
#include "core/conv.h"

inline bool CScoreCombo::Post(int msg, int value, int mask, bool force)
{
    CONV_STACK(force);
    if (g_game.IsCrashMode()) {
        if (msg < 0xC8 || msg > 0xD0)
            return false;
    } else if (msg < m_award) {
        if (g_game.current->mode->GetScoreModeFlags() & mask)
            m_awardValue = Max(value, m_awardValue);
        return false;
    }
    if (msg == 0x80 || msg == 0x81 || msg == 0x7F) {
        if (!RacerNoAwards(m_racer))
            return false;
    } else {
        m_forced = force;
        if (RacerNoAwards(m_racer) && !force)
            return false;
    }
    if (!(g_game.current->mode->GetScoreModeFlags() & mask))
        value = 0;
    m_award = msg;
    m_awardValue = Max(value, m_awardValue);
    m_awardTime = m_racer->progress.time;
    m_showAward = true;
    return true;
}

#endif
