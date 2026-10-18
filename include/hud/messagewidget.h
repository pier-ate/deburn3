// Message widget (vtable 0x3AB338, V072), src/hud/hud_005.cpp. Static instances at 0x3FE4B8 and
// 0x3FF190. After a short delay it picks a title line for the racer's situation (by the HUD
// layout: layout 2 from the message kind, layout 8 comparing two racers) and shows it as a
// large prompt; the font style depends on the pick. Names are placeholders.
#ifndef HUD_MESSAGEWIDGET_H
#define HUD_MESSAGEWIDGET_H

#include "hud/hudwidget.h"
#include "hud/timerwidget.h"            // FormatTitleText

// What m_info points at: a message kind (1, 2, 3 select styles) and a value compared with 5.
struct CMessageInfo
{
    short kind;                         // 0x00
    char  pad02[6];
    int   mode;                         // 0x08
};

// CRaceProgress fields these widgets read (MERGE ITEM: game/racers.h, not owned): +0x08 (racer
// +0x10D8, non-zero while the message may show) and +0x608 (racer +0x16D8, compared with 5).
inline int ProgressField08(const CRacer *r) { return *(const int *)((const char *)r + 0x10D8); }
inline int ProgressField608(const CRacer *r) { return *(const int *)((const char *)r + 0x16D8); }

class CMessageWidget : public CB3HUDComponent
{
public:
    virtual void Update(float dt);      // 0x00050790 (this=ECX, ret 4)

    // 0x000508B0: this=EAX, returns whether a message was chosen (and formatted into m_text).
    bool ChooseMessage();

    CHudSprite   *m_sprite;             // 0x20 the shown message
    CMessageInfo *m_info;               // 0x24
    CRacer       *m_racer;              // 0x28 the racer the message is about
    float         m_timer;              // 0x2C delay before the pick (-1 = not started, 0 = shown)
    wchar_t       m_text[128];          // 0x30 the formatted title line
    int           m_style;              // 0x130 font style of the prompt (1..4)
    int           m_flag;               // 0x134 set to 1 by layout 2
};

#endif
