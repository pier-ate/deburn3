// Widget C_vt_003AB528 (g_widgetMgr+0xE38, size 0x38): a list of up to 9 heap blocks.
// Included by include/frontend/widgetmgr.h (it replaced the opaque declaration there).
#ifndef FRONTEND_C_VT_003AB528_H
#define FRONTEND_C_VT_003AB528_H

#include "frontend/feheap.h"

class C_vt_003AB528 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xEEFD0

    int   m_count;                      // +0x0C
    int   m_10;
    void *m_items[9];                   // +0x14 blocks on layer m_layer
};

#endif
