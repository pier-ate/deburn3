// Countdown widget (vtable 0x3AB350), src/hud/hud_002.cpp. Static instances at 0x3FDF70 (set
// up by the HUD manager at 0x53488/0x534BC). Shows the last five seconds of a timer as a large
// pulsing digit and plays a tick per second.
#ifndef HUD_COUNTDOWNWIDGET_H
#define HUD_COUNTDOWNWIDGET_H

#include "core/inobject.h"
#include "hud/hudwidget.h"
#include "vehicle/carentity.h"          // g_playerSlots
#include "audio/sfxplayer.h"            // g_sfx
#include "hud/racestate.h"

class CB3HUDCrashTimer : public CB3HUDComponent
{
public:
    virtual void Update(float dt);      // 0x0004F9E0

    // 0x0004F990: this=ESI, player=EDI, anchor=ECX, flags=EAX, allRacers on the stack (ret 4).
    bool Init(int player, int anchor, int flags, bool allRacers);
    void Refresh();                     // 0x0004FA10 (this=EBX)

    CHudSprite *m_sprite;               // 0x20
    wchar_t     m_text[2];              // 0x24
    int         m_racer;                // 0x28 local player index
    int         m_slot;                 // 0x2C racer slot (-1 until known)
    bool        m_allRacers;            // 0x30 earliest timer of all racers
};

// 0x0064AE18, stride 0x3C: per racer slot timers (the countdown reads the first float).
struct CRacerTimer
{
    float timeLeft;                     // +0x00
    char  pad04[0x3C - 0x04];
};
#define g_racerTimers IN_OBJECT(g_world, 0x3c418, CRacerTimer (*)[])  // 0x0064AE18

// The part of a player's car the countdown reads (CCarEntity+0x210; the car's own header has it
// in padding).
struct CCountdownCar
{
    char pad000[0x210];
    bool m_210;                         // +0x210 the car is racing (timer valid)
};

// The countdown's font text draw callback is DrawFeCaptionTextB 0x001C5500 (frontend/feicons.h); its text style is entry 1 of
// hud/signstyle.h's table (0x0054F530).

#endif
