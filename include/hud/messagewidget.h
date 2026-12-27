// Message widget (vtable 0x3AB338), src/hud/messagewidget.cpp. Static instances at 0x3FE4B8 and
// 0x3FF190. After a short delay it picks a title line for the racer's result (by the HUD
// layout: layout 2 from the place, layout 8 comparing two racers) and shows it as a
// large prompt; the font style depends on the pick.
#ifndef HUD_MESSAGEWIDGET_H
#define HUD_MESSAGEWIDGET_H

#include "hud/hudwidget.h"
#include "hud/timerwidget.h"            // FormatTitleText

class CMessageWidget : public CB3HUDComponent
{
public:
    virtual void Update(float dt);      // 0x00050790 (this=ECX, ret 4)

    // 0x000508B0: this=EAX, returns whether a message was chosen (and formatted into m_text).
    bool ChooseMessage();

    CHudSprite   *m_sprite;             // 0x20 the shown message
    CB3FinishedScore *m_result;         // 0x24 the racer's score at the end of the race: its place picks the text and style
    CRacer       *m_racer;              // 0x28 the racer the message is about
    float         m_timer;              // 0x2C delay before the pick (-1 = not started, 0 = shown)
    wchar_t       m_text[128];          // 0x30 the formatted title line
    int           m_style;              // 0x130 font style of the prompt (1..4)
    int           m_flag;               // 0x134 set to 1 by layout 2
};

#endif
