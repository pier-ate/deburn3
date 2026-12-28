// A HUD widget that shows a race time as text (vtable 0x3AB398, src/hud/timewidget.cpp).
#ifndef HUD_TIMEWIDGET_H
#define HUD_TIMEWIDGET_H

#include "hud/hudwidget.h"
#include "cg1/unicode.h"

// A racer record seen through the two fields the time widget reads.
struct CTimeRacer
{
    char  pad000[0x7C];
    int   lapTimeTargets;                         // +0x7C
    char  pad080[0x2C8 - 0x80];
    float time;                         // +0x2C8 (FLT_MAX = none)
};

class CTimeWidget : public CB3HUDComponent
{
public:
    virtual void Update(float dt);                  // 0x00051FE0 (ret 4, dt unused)
    // 0x00051C70 (this=ESI, flags=EAX, anchor=ECX, player=EDX, hasBar/b on the stack, ret 8): called from CB3HUDManager::PrepareNormalComponents
    bool Init(int player, int anchor, int flags, bool hasBar, bool b);

    CHudSprite  *m_timeText;                  // +0x20
    CHudSprite  *m_timeBar;                  // +0x24
    CHudSprite  *m_label;                  // +0x28 (hasBar only)
    CHudSprite  *m_targetText;                  // +0x2C
    CHudSprite  *m_targetBar;                  // +0x30 the bar
    CTimeRacer  *m_racer;               // +0x34
    float        m_shown;               // +0x38 the time currently shown
    char         m_pad3c[4];
    unsigned short m_text[0x40];        // +0x40 the time as text
    int          m_icons[3];            // +0xC0
    bool         m_hasTarget;                  // +0xCC hasBar
    bool         m_inSeries;                  // +0xCD
    char         m_padce[0xD0 - 0xCE];
    float        m_barY;                  // +0xD0 running y of the bars
    int          m_shownTargets;                  // +0xD4
};

// 0x00052620: format a time in seconds as "MM:SS:CC" (time in XMM0, dst on the stack, ret 4).
void __stdcall FormatRaceTime(float time, UTF16 *dst);

#endif
