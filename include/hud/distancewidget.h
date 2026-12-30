// Distance widget (vtable 0x3AB314), src/hud/escapedistance.cpp. One static instance at 0x3FE410.
// Shows the red team of an online Road Rage how far the blue team's leader still has to go, in miles or kilometres.
#ifndef HUD_DISTANCEWIDGET_H
#define HUD_DISTANCEWIDGET_H

#include "hud/hudwidget.h"

class CB3HUDEscapeDistance : public CB3HUDComponent
{
public:
    virtual void Update(float dt);

    void Init();
    void Refresh();

    enum { NUMBER, LABEL, UNIT, BAR, NUM_SPRITES };
    CHudSprite *m_sprites[NUM_SPRITES]; // 0x20
    wchar_t     m_text[8];              // 0x30 the distance, e.g. L"-12.3"
    bool        m_active;               // 0x40 Init has run (no reader found)
    int         m_initAnchor;           // 0x44 set by the HUD manager before Init
    int         m_initFlags;            // 0x48
};

#endif
