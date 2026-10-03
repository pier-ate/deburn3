// The widget of vtable 0x3AB3C8 (static instance at 0x3FDFF0, code 0x58AD0-0x59837, hud_013).
// Placeholder name; only Init (this=ESI, no arguments) is known from the HUD manager (0x52CE7).
#ifndef HUD_HUD013WIDGET_H
#define HUD_HUD013WIDGET_H

#include "hud/hudwidget.h"

class CHudWidget3AB3C8 : public CHudWidget
{
public:
    virtual void Update(float dt);
    void Init();                        // 0x00058AD0 (this=ESI)
};

#endif
