// Message widget (vtable 0x3AB338), src/hud/messagewidget.cpp. Static instances at 0x3FE4B8 and
// 0x3FF190. The result of each player in split screen, in large letters half a second after the end of his race: in a race
// the place, in a Road Rage who has won. The colours follow the result.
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
    float         m_timer;              // 0x2C seconds until the text is picked (-1 = the race is not over, 0 = shown)
    wchar_t       m_text[128];          // 0x30 the text with its letter size codes
    int           m_style;              // 0x130 PROMPTSTYLE_
    int           m_sizeIndex;               // 0x134 SetPromptText's sizeIndex: 1 in a race; a Road Rage does not set it
};

#endif
