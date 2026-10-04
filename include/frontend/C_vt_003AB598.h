// Widget C_vt_003AB598 (g_widgetMgr+0x5B3C, size 0x1C): two icon sprites plus two sliding bars
// that are hidden while the special-event link (g_special) is current. Names are placeholders.
#ifndef FRONTEND_C_VT_003AB598_H
#define FRONTEND_C_VT_003AB598_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

class C_vt_003AB598 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xD6070 (update)
    void Release();                     // 0xD60F0
    void SlideBars(float phase);        // 0xD5F30 (this=ECX, phase=XMM4; not decompiled)
    void Func_D5DD0();                  // 0xD5DD0 (this=EBX; p23_fe: added, not decompiled)

    CFeSpriteDef *m_iconA;              // +0x0C on layer m_layer + 1
    CFeSpriteDef *m_iconB;              // +0x10 on layer m_layer + 1
    CFeSpriteDef *m_barA;               // +0x14 on layer m_layer (not in special events)
    CFeSpriteDef *m_barB;               // +0x18 on layer m_layer (not in special events)
};

#endif
