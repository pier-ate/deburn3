// Widget CB3MultiplayerWinsComponent (g_widgetMgr+0x6828, size 0x40): the bar TOTAL WINS on the menu
// for two players, with the events that each has won against the other since MULTIPLAYER was chosen in the main menu
// (flow/mainmenu.cpp sets both to 0). A draw in a race or a crash event counts for both.
#ifndef FRONTEND_TOTALWINS_H
#define FRONTEND_TOTALWINS_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef
#include "frontend/fecommon.h"          // CVec2f

class CB3MultiplayerWinsComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xCD560
    // 0xCD350 (this=ESI, pos=ECX, size=EAX): lays the six sprites out.
    bool Setup(const CVec2f *pos, const CVec2f *size);

    // 0xCD5E0 (this on the stack, ret 4): fills the two columns of tally text (player name above, number below).
    void LayoutTexts();
    CFeSpriteDef *m_sprites[6];         // +0x0C the title, two names, two numbers, the bar
    char          m_pad24[4];
    CVec2f        m_pos;                // +0x28 where the bar stands (its top left corner)
    CVec2f        m_size;               // +0x30
    unsigned short *m_numbers[2];       // +0x38 the number of each player as a text
};

#endif
