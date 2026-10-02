// Race position widget (vtable 0x3AB3B0, V082), src/hud/hud_010.cpp. Static instances at
// 0x3FD4A0 (player 0) and 0x3FE5F0 (player 1). Shows the racer position "N/M" and flashes
// when the racer takes the lead.
#ifndef HUD_POSITIONWIDGET_H
#define HUD_POSITIONWIDGET_H

#include "hud/hudwidget.h"

class CPositionWidget : public CHudWidget
{
public:
    virtual void Update(float dt);      // 0x00054240

    // 0x00053ED0: this=EBX, anchor=ECX, flags=EAX, the rest on the stack (ret 0x10).
    bool Init(int player, int anchor, int flags, bool flashLead, bool useSlot, bool compact);
    void Refresh();                     // 0x000542D0 (this on the stack, ret 4)

    enum { BAR, LABEL, TOTAL, POSITION, NUM_SPRITES };
    CHudSprite    *m_sprites[NUM_SPRITES]; // 0x20 bar, label, "/M", "N"
    CRaceProgress *m_progress;          // 0x30
    int            m_shownPos;          // 0x34
    int            m_shownCount;        // 0x38
    float          m_pulse;             // 0x3C
    wchar_t        m_posText[2];        // 0x40 L"N"
    wchar_t        m_totalText[3];      // 0x44 L"/M"
    char           pad4A[2];
    float          m_leadFlash;         // 0x4C
    bool           m_flashLead;         // 0x50
    bool           m_useSlot;           // 0x51 position from progress+4 instead of the rank
    bool           m_compact;           // 0x52
};

enum { TEXT_POSITION = 0x7D2 };

#endif
