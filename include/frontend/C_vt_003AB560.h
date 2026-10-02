// Widget C_vt_003AB560 (g_widgetMgr+0x4BF0, size 0xE90). Only the fields the decompiled
// functions use are named. MERGE ITEM: include/frontend/widgetmgr.h should include this header
// instead of declaring the class opaquely (the same as C_vt_003AB5D8.h).
#ifndef FRONTEND_C_VT_003AB560_H
#define FRONTEND_C_VT_003AB560_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

class C_vt_003AB560 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xBB320
    void Release();                     // 0xBBB10

    char          m_0C[0xE6C - 0x0C];
    CFeSpriteDef *m_E6C;                // +0xE6C on layer m_layer + 2
    CFeSpriteDef *m_E70;                // +0xE70 on layer m_layer
    CFeSpriteDef *m_root;               // +0xE74 root node
    char          m_E78[4];
    CFeSpriteDef *m_E7C;                // +0xE7C on layer m_layer + 1
    char          m_E80[0xE90 - 0xE80];
};

#endif
