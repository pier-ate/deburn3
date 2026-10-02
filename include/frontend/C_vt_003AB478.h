// Widget C_vt_003AB478 (g_widgetMgr+0x6868, size 0x88). Only the members the decompiled
// functions use are declared. MERGE ITEM: include/frontend/widgetmgr.h should include this
// header instead of declaring the class opaquely (the same as C_vt_003AB5D8.h).
#ifndef FRONTEND_C_VT_003AB478_H
#define FRONTEND_C_VT_003AB478_H

#include "frontend/feheap.h"

class C_vt_003AB478 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xB89E0 (arg is really the float frame time)
    void Release();                     // 0xB8A10
    void Layout();                      // 0xB9180 (this=EDI)

    char  m_0C[0x70 - 0x0C];
    float m_time;                       // +0x70
    char  m_74[0x7C - 0x74];
    int   m_mode;                       // +0x7C
    char  m_80[0x88 - 0x80];
};

#endif
