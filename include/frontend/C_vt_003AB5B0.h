// Widget C_vt_003AB5B0 (g_widgetMgr+0x6ED0, size 0x20): a row of up to four icon sprites.
// MERGE ITEM: include/frontend/widgetmgr.h should include this header instead of declaring the
// class opaquely (the same as C_vt_003AB5D8.h).
#ifndef FRONTEND_C_VT_003AB5B0_H
#define FRONTEND_C_VT_003AB5B0_H

#include "frontend/feheap.h"

class C_vt_003AB5B0 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xCB560

    void *m_sprites[4];                 // +0x0C sprite nodes on layer m_layer
    int   m_count;                      // +0x1C
};

#endif
