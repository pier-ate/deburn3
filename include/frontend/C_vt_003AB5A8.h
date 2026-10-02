// Widget C_vt_003AB5A8 (g_widgetMgr+0x0F40, size 0x3220). Only the fields the decompiled
// functions use are named. MERGE ITEM: include/frontend/widgetmgr.h should include this header
// instead of declaring the class opaquely (the same as C_vt_003AB5D8.h).
#ifndef FRONTEND_C_VT_003AB5A8_H
#define FRONTEND_C_VT_003AB5A8_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

class C_vt_003AB5A8 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xCDCB0
    void Release();                     // 0xCDD80

    char          m_0C[0x48 - 0x0C];
    CFeSpriteDef *m_48;                 // +0x48 on layer m_layer
    CFeSpriteDef *m_4C;                 // +0x4C on layer m_layer + 1
    char          m_50[0x3220 - 0x50];
};

#endif
