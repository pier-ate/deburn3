// Widget C_vt_003AB540 (g_widgetMgr+0x4160, size 0x870). Only the fields the decompiled
// functions use are named. (Included by widgetmgr.h.)
#ifndef FRONTEND_C_VT_003AB540_H
#define FRONTEND_C_VT_003AB540_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

class C_vt_003AB540 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xC1E60
    void Func_C1630(int style);         // 0xC1630 (this=EDI, style=EAX; p389_fron: added, placeholder name)
    void Func_C1970(int mode);          // 0xC1970 (this=EAX, mode on the stack, ret 4 via a tail jump; p360_fron: added, placeholder name)
    void Func_C1BD0(int mode);          // 0xC1BD0 (this=EAX, mode on the stack, ret 4; p364_fron: declared, not decompiled)
    void Func_C1ED0(const unsigned short *text, const char *tag);   // 0xC1ED0 (this and tag on the stack, text=EDX, ret 8) (W4C: added; placeholder name)

    void Func_C21F0(int rows);          // 0xC21F0 (rows=EAX, this on the stack, ret 4): wraps the text rows wider than the box

    char          m_0C[0x860 - 0x0C];
    CFeSpriteDef *m_860;                // +0x860 on layer m_layer + 1
    CFeSpriteDef *m_864;                // +0x864 on layer m_layer
    CFeSpriteDef *m_root;               // +0x868 root/clip node (layer m_layer + 1's m_0C)
    char          m_86C[4];
};

#endif
