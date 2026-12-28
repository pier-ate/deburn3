// Widget CB3MultiplayerWinsComponent (g_widgetMgr+0x6828, size 0x40): the bar TOTAL WINS of the crash events
// for two players, with the rounds each has won.
#ifndef FRONTEND_TOTALWINS_H
#define FRONTEND_TOTALWINS_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

struct CVec2f;

class CB3MultiplayerWinsComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xCD560
    // 0xCD350 (this=ESI, a=ECX, b=EAX): lays the
    // six sprites out (a = origin, b = extent, CVec2 pairs).
    bool Setup(const CVec2f *a, const CVec2f *b);

    // 0xCD5E0 (this on the stack, ret 4): fills the two columns of tally text (player name above, number below).
    void LayoutTexts();
    CFeSpriteDef *m_sprites[6];         // +0x0C
    char          m_pad24[0x40 - 0x24];
};

#endif
