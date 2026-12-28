// Widget CB3ReplaySymbolComponent (g_widgetMgr+0x5B3C, size 0x1C): shown during a replay. A circle with
// an "R" in the upper left corner, and two black bars that slide in at the top and the bottom (not in crash events for two players).
#ifndef FRONTEND_REPLAYSYMBOL_H
#define FRONTEND_REPLAYSYMBOL_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

class CB3ReplaySymbolComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xD6070 (update)
    void Release();                     // 0xD60F0
    void SlideBars(float phase);        // 0xD5F30 (this=ECX, phase=XMM4)
    bool Prepare();                  // 0xD5DD0 (this=EBX)

    CFeSpriteDef *m_circle;              // +0x0C the circle (layer + 1)
    CFeSpriteDef *m_letter;              // +0x10 the "R" (layer + 1)
    CFeSpriteDef *m_topBar;               // +0x14 the bar at the top (not in the crash events for two players)
    CFeSpriteDef *m_bottomBar;               // +0x18 the bar at the bottom (likewise)
};

#endif
