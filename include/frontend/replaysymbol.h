// Widget CB3ReplaySymbolComponent (g_widgetMgr+0x5B3C, size 0x1C): two icon sprites plus two sliding bars
// that are hidden while the special-event link (g_special) is current.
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

    CFeSpriteDef *m_iconA;              // +0x0C on layer m_layer + 1
    CFeSpriteDef *m_iconB;              // +0x10 on layer m_layer + 1
    CFeSpriteDef *m_barA;               // +0x14 on layer m_layer (not in special events)
    CFeSpriteDef *m_barB;               // +0x18 on layer m_layer (not in special events)
};

#endif
