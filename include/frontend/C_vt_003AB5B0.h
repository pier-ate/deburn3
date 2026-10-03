// Widget C_vt_003AB5B0 (g_widgetMgr+0x6ED0, size 0x20): a row of up to four icon sprites.
#ifndef FRONTEND_C_VT_003AB5B0_H
#define FRONTEND_C_VT_003AB5B0_H

#include "frontend/feheap.h"

class C_vt_003AB5B0 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xCB560
    // 0xCB470 (p23_fe: added; not decompiled): sets up `count` icons. this on the stack, count=EAX,
    // colours=EDX (stride 0x10), ret 0x1C. The five tables are 8 bytes per icon (static .data).
    bool Setup(const float *colours, int count, const int *ids, const float *a, const float *b,
               const float *c, const float *d, const float *e);

    void *m_sprites[4];                 // +0x0C sprite nodes on layer m_layer
    int   m_count;                      // +0x1C
};

#endif
