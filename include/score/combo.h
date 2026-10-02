// A racer's scoring combo (provisional): embedded at CRacer+0x11F4 (CRaceProgress+0x124, just
// after the boost bar). Updated by 0x19A050 (score_006) on every scoring event. Placeholder names.
#ifndef SCORE_COMBO_H
#define SCORE_COMBO_H

struct CRacer;

struct CScoreCombo
{
    char    m_pad000[0xD4];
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
    char    m_pad0F8[0x148 - 0xF8];
    CRacer *m_racer;                    // +0x148

    int CurrentEvent() const;           // 0x19A030 (this=EAX)
};

#endif
