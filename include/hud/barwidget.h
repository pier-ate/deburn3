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

    // 0x00056DB0 (strikeout.cpp; ps2 name CB3HUDScore::Prepare): the widget's set-up. this=ESI, flags=EAX,
    // anchor=ECX, mask=EDX, player on the stack (ret 4).
    bool Prepare(int anchor, int flags, int player, int mask);

    int          m_20, m_24, m_28, m_2c;    // +0x20
    struct CFeNode *m_node;             // +0x30
    char         m_pad34[0xB4 - 0x34];
    float        m_b4;                  // +0xB4
    char         m_padB8[0xC0 - 0xB8];
    int          m_c0;                  // +0xC0
    short        m_c4;                  // +0xC4 the pool id
    char         m_padC6[2];
    struct CRacer *m_racer;             // +0xC8
    struct CRaceProgress *m_progress;   // +0xCC
    int          m_playerIdx;           // +0xD0 the local player (CHudWidget::m_player is a char at +0x1C)
    int          m_d4, m_d8;            // +0xD4
    int          m_slot[2];             // +0xDC the two shown values (SetBarSlot)
    int          m_total;               // +0xE4 their sum
    char         m_padE8[0x108 - 0xE8];
    int          m_108, m_10c;          // +0x108
    float        m_pos;                 // +0x110 the slide position (SetBarSlot)
    float        m_114;                 // +0x114
    float        m_118;                 // +0x118
    bool         m_11c[5];              // +0x11C
    bool         m_bonus;               // +0x121 (bonus event)
    char         m_pad122[2];
    float        m_124;                 // +0x124
    char         m_pad128[0x130 - 0x128];
    float        m_130;                 // +0x130
    int          m_134;                 // +0x134
    int          m_138;                 // +0x138
    short        m_13c;                 // +0x13C
    bool         m_on;                  // +0x13E
    bool         m_13f;                 // +0x13F
    bool         m_140;                 // +0x140
    bool         m_141;                 // +0x141
    bool         m_142;                 // +0x142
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
