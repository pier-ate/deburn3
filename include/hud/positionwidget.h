// Race position widget (vtable 0x3AB3B0), src/hud/pos.cpp. Static instances at
// 0x3FD4A0 (player 0) and 0x3FE5F0 (player 1). Shows the racer position "N/M", which
// swells when it changes and, in an eliminator, flashes while the racer is last.
#ifndef HUD_POSITIONWIDGET_H
#define HUD_POSITIONWIDGET_H

#include "hud/hudwidget.h"

class CB3HUDPos : public CB3HUDComponent
{
public:
    virtual void Update(float dt);      // 0x00054240

    // 0x00053ED0: this=EBX, anchor=ECX, flags=EAX, the rest on the stack (ret 0x10).
    bool Init(int player, int anchor, int flags, bool flashWhenLast, bool byTakedowns, bool compact);
    void Refresh();                     // 0x000542D0 (this on the stack, ret 4)

    enum { BAR, LABEL, TOTAL, POSITION, NUM_SPRITES };
    CHudSprite    *m_sprites[NUM_SPRITES]; // 0x20 bar, label, "/M", "N"
    CRaceProgress *m_progress;          // 0x30
    int            m_shownPos;          // 0x34
    int            m_shownCount;        // 0x38
    float          m_pulse;             // 0x3C
    wchar_t        m_posText[2];        // 0x40 L"N"
    wchar_t        m_totalText[3];      // 0x44 L"/M"
    char           pad4A[2];
    float          m_flashTime;         // 0x4C counts down from 1 s again and again; the flash is the second half
    bool           m_flashWhenLast;         // 0x50 flash, with a tick, while the player is last (eliminator)
    bool           m_byTakedowns;           // 0x51 show the place by takedowns (progress+4, takedownRank) instead of the rank
    bool           m_compact;           // 0x52
};

#endif
