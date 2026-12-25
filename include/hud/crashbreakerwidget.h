// Crash Breaker widget (vtable 0x3AB308, V068), src/hud/hud_001.cpp. Static instances at 0x3FDF10
// (player 0) and 0x3FEF88 (player 1), set up by the HUD manager (0x533B8). Shows the number of
// Crash Breakers a racer has left ("HUD_crash_breaker" icon plus a count) and, when the count is
// zero, the B button prompt in its place; the count pulses when it changes. Names are
// placeholders; the evidence is in the code.
#ifndef HUD_CRASHBREAKERWIDGET_H
#define HUD_CRASHBREAKERWIDGET_H

#include "core/inobject.h"
#include "hud/hudwidget.h"
#include "gamemodes/gamemode.h"          // g_racerSlots

// The object at 0x739C60 whose 0x17E030 method says how many Crash Breakers a racer slot may still
// use (src/fx/C_vt_003B122C.cpp). `slot` is in ESI, the object is pushed (ret 4).
struct CBreakerState;
#define g_breakerState IN_OBJECT(g_world, 0x12b260, CBreakerState *)  // 0x00739C60
int __stdcall CrashBreakersLeft(int slot, CBreakerState *state);  // 0x0017E030 (slot first: match_m25 SIB order)

// The racer behind a progress record (CRaceProgress +0xC8; MERGE ITEM: game/racers.h pad0A2).
inline CRacer *ProgressRacer(const CRaceProgress *p) { return *(CRacer *const *)((const char *)p + 0xC8); }

// Two flag bytes of a racer's car (the CRacerSlot::m_object): +0x210 and +0x4AC6.
inline bool CarFlag210(const CRacerSlotObject *car) { return *((const char *)car + 0x210) != 0; }
inline bool CarFlag4AC6(const CRacerSlotObject *car) { return *((const char *)car + 0x4AC6) != 0; }

class CB3HUDCrashStyle : public CB3HUDComponent
{
public:
    virtual void Update(float dt);                      // 0x0004F220

    // 0x0004F020: this on the stack, flags=EAX, anchor=ECX, player=EDX (ret 4).
    bool Init(int player, int anchor, int flags);
    void SetLabel(bool bonus);                          // 0x0004F520 (this=ECX, ret 4)
    void SetCount();                                    // 0x0004F630 (this on the stack, ret 4)
    void SetIcon();                                     // 0x0004F7F0 (this=EAX)
    void SetButton();                                   // 0x0004F880 (this=ESI)

    CHudSprite    *m_label;         // 0x20 text beside the icon
    CHudSprite    *m_counter;       // 0x24 the count (text) or the B button (image)
    CHudSprite    *m_icon;          // 0x28 "HUD_crash_breaker"
    CHudSprite    *m_bar;           // 0x2C backing bar (DrawSplitBar)
    CRaceProgress *m_progress;      // 0x30
    CTexture      *m_buttonTex;     // 0x34 "B_Button"
    CTexture      *m_iconTex;       // 0x38 "HUD_crash_breaker"
    wchar_t        m_text[4];       // 0x3C the count, e.g. L"3"
    int            m_shown;         // 0x44 count last shown
    int            m_localPlayer;   // 0x48 local player index
    float          m_time;          // 0x4C pulse start time / countdown
    CVec2          m_size;          // 0x50 size of the pulsing sprite at rest
    CVec2          m_centre;        // 0x58 its centre
};

#endif
