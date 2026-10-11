// Widget C_vt_003AB478 (g_widgetMgr+0x6868, size 0x88). Only the members the decompiled
// functions use are declared. (Included by widgetmgr.h.)
#ifndef FRONTEND_C_VT_003AB478_H
#define FRONTEND_C_VT_003AB478_H

#include "frontend/feheap.h"

class C_vt_003AB478 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xB89E0 (arg is really the float frame time)
    void Release();                     // 0xB8A10
    void Layout();                      // 0xB9180 (this=EDI)
    void Init();                        // 0xB95B0 (this=EAX; p120_fe)
    bool Setup(int mode, int arg);      // 0xB8850 (this=EAX, mode=ECX, arg=EDX)
    void Func_B8BC0();                  // 0xB8BC0 (this=EAX; not decompiled)

    struct CFeSpriteDef *m_sprites[5];  // +0x0C (the prompt sprites; +0x1C, +0x18 are the title text pair)
    char  m_20[0x70 - 0x20];
    float m_time;                       // +0x70
    char  m_74[0x7C - 0x74];
    int   m_mode;                       // +0x7C
    char  m_80[0x88 - 0x80];
};

#endif
