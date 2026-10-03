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

    char         m_pad20[0xDC - 0x20];
    int          m_slot[2];             // +0xDC the two shown values (SetBarSlot)
    int          m_total;               // +0xE4 their sum
    char         m_padE8[0x110 - 0xE8];
    float        m_pos;                 // +0x110 the slide position (SetBarSlot)
    char         m_pad114[0x13E - 0x114];
    bool         m_on;                  // +0x13E
};

// The sprite holder of a bar gauge (0x583B0 reads its slide time at +0x8C and moves the sprite at +4).
struct CBarGauge
{
    int         m_00;                   // +0x00
    CHudSprite *sprite;                 // +0x04
    char        pad08[0x8C - 0x08];
    float       slide;                  // +0x8C
};

// 0x000584F0: store a value in slot `idx` and restart the slide (value=ECX, idx=EDX, widget on the stack, ret 4).
void __fastcall SetBarSlot(int idx, int value, CBarWidget *w);

// 0x000583B0: move the gauge's sprite to its slide position (gauge=EAX, widget=ECX).
void PlaceBarGauge(CBarGauge *g, CBarWidget *w);

// 0x00057040: the widget and dt on the stack (ret 8).
void __stdcall StepBarWidget(CBarWidget *widget, float dt);

#endif
