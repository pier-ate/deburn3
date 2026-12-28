// Timer widget (vtable 0x3AB320), src/hud/timer.cpp. Static instance at 0x3FDFA8, used in the World Tour's
// Road Rage and for the blue team of an online one. Shows the time left of the racer's time limit as "M:SS"
// beside "TIME"; hidden when there is no limit.
#ifndef HUD_TIMERWIDGET_H
#define HUD_TIMERWIDGET_H

#include "hud/hudwidget.h"

class CB3HUDTimer : public CB3HUDComponent
{
public:
    virtual void Update(float dt);      // 0x0005A5D0

    bool Init(int player, int anchor, int flags, bool blink);   // 0x0005A3F0
    void Refresh();                     // 0x0005A640 (this on the stack, ret 4)

    enum { TIME, LABEL, BAR, NUM_SPRITES };
    CHudSprite    *m_sprites[NUM_SPRITES]; // 0x20
    CRaceProgress *m_progress;          // 0x2C
    float          m_shown;             // 0x30 time shown, seconds
    bool           m_blink;             // 0x34 hide during the last two seconds
    char           pad35;
    wchar_t        m_text[8];           // 0x36
};

enum { TEXT_TIMER_LABEL = 0x7DD };

// 0x0005A920 (hud/titletext.cpp). Copies `src` into `dst` (at most `size` characters) with codes for
// the letter size: "\4" before the first letter of a word, digits, '!' and '?', and "\3" before the
// rest; with `lastWord` only the last word gets these, the words before it the smaller \2 and \1.
// Text that already holds codes is copied unchanged.
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord);

#endif
