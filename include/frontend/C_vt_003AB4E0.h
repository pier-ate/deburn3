// Widget C_vt_003AB4E0 (g_widgetMgr+0x61C0, size 0x268). Only the members the decompiled
// functions use are declared. MERGE ITEM: include/frontend/widgetmgr.h should include this
// header instead of declaring the class opaquely (the same as C_vt_003AB5D8.h).
#ifndef FRONTEND_C_VT_003AB4E0_H
#define FRONTEND_C_VT_003AB4E0_H

#include "frontend/feheap.h"

class C_vt_003AB4E0 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xBD9A0
    void Release();                     // 0xBDA90
    void Update(int dt);                // 0xBD850 (this=EAX, dt on the stack, ret 4)

    char m_0C[0x268 - 0x0C];
};

#endif
