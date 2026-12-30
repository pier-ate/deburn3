// Crash Breaker widget (vtable 0x3AB308), src/hud/crashstyle.cpp. Static instances at 0x3FDF10
// (player 0) and 0x3FEF88 (player 1), set up by the HUD manager (0x533B8). Shows how many more cars
// have to crash before the player gets the crashbreaker ("HUD_crash_breaker" icon, "CRASHBREAKER in"
// and the number) and, at zero, the B button in the number's place; the number swells when it changes.
#ifndef HUD_CRASHBREAKERWIDGET_H
#define HUD_CRASHBREAKERWIDGET_H

#include "core/inobject.h"
#include "hud/hudwidget.h"
#include "gamemodes/gamemode.h"          // g_racerSlots

// The object at 0x739C60 whose 0x17E030 method says how many cars a racer slot still needs for the
// crashbreaker (src/fx/crashcount.cpp). `slot` is in ESI, the object is pushed (ret 4).
class CB3CrashScore;
#define g_crashScore IN_OBJECT(g_world, 0x12b260, CB3CrashScore *)  // 0x00739C60
int __stdcall CrashBreakerVehiclesRemaining(int slot, CB3CrashScore *state);  // 0x0017E030 (must have slot first)

class CB3HUDCrashStyle : public CB3HUDComponent
{
public:
    virtual void Update(float dt);                      // 0x0004F220

    // 0x0004F020: this on the stack, flags=EAX, anchor=ECX, player=EDX (ret 4).
    bool Init(int player, int anchor, int flags);
    void SetLabel(bool ready);                         // 0x0004F520 (this=ECX, ret 4)
    void SetCount();                                    // 0x0004F630 (this on the stack, ret 4)
    void SetIcon();                                     // 0x0004F7F0 (this=EAX)
    void SetButton();                                   // 0x0004F880 (this=ESI)

    CHudSprite    *m_label;         // 0x20 text beside the icon
    CHudSprite    *m_counter;       // 0x24 the count (text) or the B button (image)
    CHudSprite    *m_icon;          // 0x28 "HUD_crash_breaker"
    CHudSprite    *m_bar;           // 0x2C backing bar (DrawSplitBar)
    CRaceProgress *m_progress;      // 0x30
    CGtTexture      *m_buttonTex;     // 0x34 "B_Button"
    CGtTexture      *m_iconTex;       // 0x38 "HUD_crash_breaker"
    wchar_t        m_text[4];       // 0x3C the count, e.g. L"3"
    int            m_shown;         // 0x44 count last shown
    int            m_localPlayer;   // 0x48 local player index
    float          m_time;          // 0x4C seconds left for a new number to shrink; at 0 cars the time at which the pulse began
    CVec2          m_size;          // 0x50 size of the number at rest; at 0 cars the scale of the whole widget (its root's size)
    CVec2          m_centre;        // 0x58 centre of the number; at 0 cars the whole widget's position
};

#endif
