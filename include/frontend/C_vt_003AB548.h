// Widget C_vt_003AB548 (g_widgetMgr+0x4AA0, size 0x30): seven heap blocks on two layers.
// Included by include/frontend/widgetmgr.h (it replaced the opaque declaration there).
#ifndef FRONTEND_C_VT_003AB548_H
#define FRONTEND_C_VT_003AB548_H

#include "frontend/feheap.h"

struct CFeBlockPair
{
    void *first;
    void *second;
};

class C_vt_003AB548 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xEE490

    void        *m_0C;                  // +0x0C layer + 1
    void        *m_10;                  // +0x10 layer
    void        *m_14;                  // +0x14 layer
    CFeBlockPair m_18;                  // +0x18 layer + 1
    CFeBlockPair m_pairs[2];            // +0x20 layer
};

#endif
