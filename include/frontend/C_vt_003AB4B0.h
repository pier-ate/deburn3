// Widget C_vt_003AB4B0 (g_widgetMgr+0x0A60, size 0x1C): two sprites under a root node that fade
// and scale in while the screen opens or closes. Names are placeholders.
#ifndef FRONTEND_C_VT_003AB4B0_H
#define FRONTEND_C_VT_003AB4B0_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

class C_vt_003AB4B0 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xC43C0 (update; arg = the frame time)
    void Release();                     // 0xC45D0

    void Animate(int dt);               // 0xC4450 (this=EAX, dt on the stack, ret 4)
    bool Func_C4170();                  // 0xC4170 (this=ESI; p32_fe added: set-up)

    CFeSpriteDef *m_spriteA;            // +0x0C
    CFeSpriteDef *m_spriteB;            // +0x10
    CFeSpriteDef *m_root;               // +0x14 root node (freed with FeFreeRootSprite)
    float         m_time;               // +0x18
};

#endif
