// Speedometer widget (vtable 0x3AB3BC), src/hud/speedo.cpp. Static instances at 0x3FDD48
// (player 0) and 0x3FEE98 (player 1).
#ifndef HUD_SPEEDWIDGET_H
#define HUD_SPEEDWIDGET_H

#include "hud/hudwidget.h"

struct CVehicle;                        // vehicle/vehiclesim.h

class CB3HUDSpeedo : public CB3HUDComponent
{
public:
    virtual void Update(float dt);

    bool Init(int player, int anchor, int flags);

    enum { NUMBER, UNIT, BAR, NUM_SPRITES };
    CHudSprite *m_sprites[NUM_SPRITES]; // 0x20
    CVehicle   *m_car;                  // 0x2C
    wchar_t     m_text[8];              // 0x30
    CVec2       m_numberPos;            // 0x40
    float       m_shownSpeed;           // 0x48 the car's speed when the number was written last, metres per second
};

#endif
