// Widget C_vt_003AB4C0 (g_widgetMgr+0x0D08, size 0x78). Only the fields the decompiled
// functions use are named. MERGE ITEM: include/frontend/widgetmgr.h should include this header
// instead of declaring the class opaquely (the same as C_vt_003AB5D8.h).
#ifndef FRONTEND_C_VT_003AB4C0_H
#define FRONTEND_C_VT_003AB4C0_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

class C_vt_003AB4C0 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xCA8F0
    void Release();                     // 0xCAD90

    char          m_0C[0x14 - 0x0C];
    CFeSpriteDef *m_sprites[4];         // +0x14 on layer m_layer (freed 0, 1, 3, 2)
    CFeSpriteDef *m_root;               // +0x24 root node (layer m_layer's m_0C)
    char          m_28[0x78 - 0x28];
};

#endif
