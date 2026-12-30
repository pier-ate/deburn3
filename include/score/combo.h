// The racer's scoring combo (CScoreCombo, score/scorestate.h): posting its award messages and the table of scoring events.
// Embedded at CRacer+0x11F4 (CRaceProgress::combo). ScoreComboStep (0x19A050) counts the racer's contacts with rivals in it.
#ifndef SCORE_COMBO_H
#define SCORE_COMBO_H

#include "game/racers.h"

// One entry of the table of scoring events, the stunts of a crashing car (0x003A4B40, 30 entries indexed by event; 0x1F = none).
struct SScoreEventInfo
{
    unsigned char message;              // +0 its award (EAward), the first of `variants`
    unsigned char points;               // +1 Burnout Points
    unsigned char variants;             // +2 consecutive message ids cycled through (0 = one)
    unsigned char pad;
};
enum { SCOREEVENT_NONE = 0x1F };
extern const SScoreEventInfo g_scoreEvents[30];     // 0x003A4B40 (combo.cpp)

// The racer's total of Burnout Points, the part of it from scoring events, the part from fights with rivals, and the flag
// that blocks awards. Kept as functions: some of their callers only match with the inlined call.
inline int  &ProgressTotalPoints(CRaceProgress *p) { return p->points; }
inline int  &ProgressEventPoints(CRaceProgress *p) { return p->eventPoints; }
inline int  &ProgressAttackPoints(CRaceProgress *p) { return p->attackPoints; }
inline bool RacerNoAwards(const CRacer *r) { return r->progress.crashing != 0; }

#include "game/b3game.h"
#include "gamemodes/gamemode.h"
#include "core/maths.h"
#include "core/conv.h"

// Posts award `msg` (EAward) with `value` points for the message in the middle of the screen, which takes it over and clears it
// (hud/primarymessage.cpp). A lower award than the one that waits only leaves its value, the greater of the two is shown. In a crash
// event only its pickups are posted. The value counts if the mode has one of the bits of `mask` (EScoreModeFlags). A crashing
// racer gets only CRASHED, TAKEN OUT and TAKEDOWN AVENGED, which nobody else gets, unless `force` is set. This shows points but does
// not pay them.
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
