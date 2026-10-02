// Widget C_vt_003AB540 (g_widgetMgr+0x4160, size 0x870). Only the fields the decompiled
// functions use are named. MERGE ITEM: include/frontend/widgetmgr.h should include this header
// instead of declaring the class opaquely (the same as C_vt_003AB5D8.h).
#ifndef FRONTEND_C_VT_003AB540_H
#define FRONTEND_C_VT_003AB540_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

class C_vt_003AB540 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xC1E60

    char          m_0C[0x860 - 0x0C];
    CFeSpriteDef *m_860;                // +0x860 on layer m_layer + 1
    CFeSpriteDef *m_864;                // +0x864 on layer m_layer
    CFeSpriteDef *m_root;               // +0x868 root/clip node (layer m_layer + 1's m_0C)
    char          m_86C[4];
};

#endif
