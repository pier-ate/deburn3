// A racer's scoring combo: the points and the message on the screen for what they just did (drift, near miss, takedown).
// Embedded at CRacer+0x11F4 (CRaceProgress+0x124, just after the boost bar). Updated by 0x19A050 (score_006) on every
// scoring event.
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

struct CScoreCombo
{
    char    m_pad000[0x10];
    bool    m_showAward;                // +0x10 set when an award message is posted
    bool    m_11;                       // +0x11
    char    m_pad012[0xD4 - 0x12];
    int     m_lastEvent;                // +0xD4 the event of the last combo step
    float   m_d8;                       // +0xD8
    float   m_lastTime;                 // +0xDC race time of the last step
    char    m_pad0E0[0xE4 - 0xE0];
    int     m_kind;                     // +0xE4 0 = no combo, 1..4
    int     m_count;                    // +0xE8
    bool    m_eb;                       // +0xEC
    char    m_pad0ED[0xF0 - 0xED];
    int     m_f0;                       // +0xF0
    float   m_f4;                       // +0xF4
    char    m_pad0F8[0x130 - 0xF8];
    int     m_award;                    // +0x130 award message id shown (0xC3..0xC7 rank lowest)
    int     m_awardValue;               // +0x134
    float   m_awardTime;                // +0x138 race time the award was posted
    char    m_pad13C[0x148 - 0x13C];
    CRacer *m_racer;                    // +0x148
    char    m_pad14C[0x150 - 0x14C];
    int     m_variant;                  // +0x150 cycles the variant messages of an event (0..1000)

    int  CurrentEvent() const;          // 0x19A030 (this=EAX)
    // 0x199350 (score.cpp): posts message msg unless one with a higher id is showing (then only
    // the value is merged). mask selects the GetScoreModeFlags() bits that let the value count; force
    // posts even when the racer blocks awards. this=ESI, msg=EDI, three stack arguments (ret 0xC).
    inline bool Post(int msg, int value, int mask, bool force);
    void PostAwardC3();                 // 0x199D60 (score/combo; this=ESI)
    void ScoreEvent(int event);         // 0x199E10 (score/combo; this=ECX, event=EAX)
    void PostAward(int type, int value);    // 0x199EB0 (score_005; this=ESI, type=EAX, value=ECX)
};

// Racer fields only the combo code reads (they belong to CRaceProgress, game/racers.h:
// +0x4C and +0xB4 point totals, +0x82A a flag that blocks awards).
inline int  &ProgressPointsA(CRaceProgress *p) { return *(int *)((char *)p + 0x4C); }
inline int  &ProgressPointsB(CRaceProgress *p) { return *(int *)((char *)p + 0xB4); }
inline bool RacerNoAwards(const CRacer *r) { return *((const char *)r + 0x18FA) != 0; }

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
        m_11 = force;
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
