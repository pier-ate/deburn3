// A HUD widget (vtable 0x3AB380, V078; instances 0x3FDC00 and 0x3FED50) whose update runs a
// large state step (0x57040) and then a refresh (0x585B0). src/hud/hud_012.cpp. Placeholder names.
#ifndef HUD_BARWIDGET_H
#define HUD_BARWIDGET_H

#include "hud/hudwidget.h"

class CBarWidget : public CHudWidget
{
public:
    virtual void Update(float dt);              // 0x00058380

    void Refresh(float dt);                     // 0x000585B0 (this=ESI, dt on the stack, ret 4)
};

// 0x00057040: the widget and dt on the stack (ret 8).
void __stdcall StepBarWidget(CBarWidget *widget, float dt);

#endif
