// The lap time of a Burning Lap, and above it the next medal's time or the best time (vtable 0x3AB398, src/hud/timewidget.cpp).
#ifndef HUD_TIMEWIDGET_H
#define HUD_TIMEWIDGET_H

#include "hud/hudwidget.h"
#include "cg1/unicode.h"

struct CRaceProgress;                   // game/racers.h

class CTimeWidget : public CB3HUDComponent
{
public:
    virtual void Update(float dt);                  // 0x00051FE0 (ret 4, dt unused)
    // 0x00051C70 (this=ESI, flags=EAX, anchor=ECX, player=EDX, hasTarget/inSeries on the stack, ret 8): called from CB3HUDManager::PrepareNormalComponents
    bool Init(int player, int anchor, int flags, bool hasTarget, bool inSeries);

    CHudSprite  *m_timeText;                  // +0x20
    CHudSprite  *m_timeBar;                  // +0x24
    CHudSprite  *m_label;                  // +0x28 the upper bar's (with m_hasTarget only): the medal's picture or "BEST"
    CHudSprite  *m_targetText;                  // +0x2C
    CHudSprite  *m_targetBar;                  // +0x30 the bar behind them
    CRaceProgress *m_racer;             // +0x34
    float        m_shown;               // +0x38 the time currently shown
    float        m_target;              // +0x3C the best medal time that can still be reached; when none is left, the last one that could
    unsigned short m_text[0x20];        // +0x40 the time as text
    unsigned short m_upperText[0x20];   // +0x80 the text of the upper bar: m_target or the best time
    int          m_icons[3];            // +0xC0 textures of the medals: bronze, silver, gold
    bool         m_hasTarget;                  // +0xCC there is the upper bar
    bool         m_inSeries;                  // +0xCD the lap is an event of the World Tour (no reader found)
    char         m_padce[0xD0 - 0xCE];
    float        m_barY;                  // +0xD0 running y of the bars
    const float *m_shownTargets;        // +0xD4 the racer's lapTimeTargets when the upper bar was last refreshed
};
typedef char CheckSize_CTimeWidget[sizeof(CTimeWidget) == 0xD8 ? 1 : -1];

// 0x00052620: format a time in seconds as "MM:SS:CC" (time in XMM0, dst on the stack, ret 4).
void __stdcall FormatRaceTime(float time, UTF16 *dst);

#endif
