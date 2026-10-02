// Countdown widget (vtable 0x3AB350), src/hud/hud_002.cpp. Static instances at 0x3FDF70 (set
// up by the HUD manager at 0x53488/0x534BC). Shows the last five seconds of a timer as a large
// pulsing digit and plays a tick per second.
#ifndef HUD_COUNTDOWNWIDGET_H
#define HUD_COUNTDOWNWIDGET_H

#include "hud/hudwidget.h"

class CCountdownWidget : public CHudWidget
{
public:
    virtual void Update(float dt);      // 0x0004F9E0

    // 0x0004F990: this=ESI, player=EDI, anchor=ECX, flags=EAX, allRacers on the stack (ret 4).
    bool Init(int player, int anchor, int flags, bool allRacers);
    void Refresh();                     // 0x0004FA10 (this=EBX; not decompiled yet)

    CHudSprite *m_sprite;               // 0x20
    wchar_t     m_text[2];              // 0x24
    int         m_racer;                // 0x28 local player index
    int         m_slot;                 // 0x2C racer slot (-1 until known)
    bool        m_allRacers;            // 0x30 earliest timer of all racers
};

#endif
