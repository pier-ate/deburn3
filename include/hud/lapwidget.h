// CB3HUDLapTimer, the lap counter of the HUD ("LAP 1/3"; it shows no time): src/hud/laptimer.cpp. Vtable 0x3AB3A4.
#ifndef HUD_LAPWIDGET_H
#define HUD_LAPWIDGET_H

#include "hud/hudwidget.h"

class CB3HUDLapTimer : public CB3HUDComponent
{
public:
    virtual void Update(float dt);

    bool Init(int player, int anchor, int flags, bool compact);
    void Refresh();

    enum { BAR, LABEL, TOTAL, CURRENT, NUM_SPRITES };
    CHudSprite    *m_sprites[NUM_SPRITES]; // 0x20 bar, "LAP", "/<laps>", current lap
    CRaceProgress *m_progress;      // 0x30
    int            m_shownLap;      // 0x34
    int            m_shownLaps;     // 0x38
    float          m_pulse;         // 0x3C seconds left of the "lap changed" pulse
    char           pad40[0x48 - 0x40];
    wchar_t        m_totalText[3];  // 0x48 L"/N"
    wchar_t        m_currentText[2];// 0x4E L"N"
    bool           m_compact;       // 0x52
};

#endif
