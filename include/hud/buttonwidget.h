// Button-prompt widget (vtable 0x3AB35C), src/hud/buttonprompt.cpp. Static instance at 0x3FF304.
// Shows "IMPACT TIME" with the A button, or in its place the aftertouch arrows (hud/aftertouchicon's 0x4FCA0).
#ifndef HUD_BUTTONWIDGET_H
#define HUD_BUTTONWIDGET_H

#include "hud/hudwidget.h"

// The PS2 prototype has a class of this name and another called CB3HUDLap; that this is the former follows from what it shows.
class CB3HUDImpactTime : public CB3HUDComponent
{
public:
    virtual void Update(float dt);

    bool Init(int player, int anchor, int flags);

    enum { LABEL, ICON, BONUS, NUM_SPRITES };
    CHudSprite *m_sprites[NUM_SPRITES]; // 0x20
    CGtTexture   *m_button;               // 0x2C "A_Button"
    bool        m_beginnerEvent;           // 0x30
};

#endif
