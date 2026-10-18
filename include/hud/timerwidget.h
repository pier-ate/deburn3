// Start-timer widget (vtable 0x3AB320, V070), src/hud/hud_016.cpp. Static instance at 0x3FDFA8,
// set up by the HUD manager (0x52D3F, 0x52EFE) when the mode has no distance widget. Shows the
// time left on the racer's start timer as "M:SS" next to a label, and hides itself when the timer
// runs out.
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

// Text with font-switch escapes (0x0005A920, hud_016). Copies `src` into `dst` (at most `size`
// characters), inserting "\4" before capitals, digits, '!' and '?' after a space and "\3" before
// the rest, with \2/\1 instead once `lastWord` reaches the last word. Text that already holds
// escapes is copied unchanged.
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord);

#endif
