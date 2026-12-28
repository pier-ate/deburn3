// Widget CB3ImageRowComponent (g_widgetMgr+0x6ED0, size 0x20): a row of up to four icon sprites.
#ifndef FRONTEND_PICTURES_H
#define FRONTEND_PICTURES_H

#include "frontend/feheap.h"

class CB3ImageRowComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xCB560
    // 0xCB470: sets up `count` icons. this on the stack, count=EAX,
    // colours=EDX (stride 0x10), ret 0x1C. The five tables are 8 bytes per icon (static .data).
    bool Setup(const float *colours, int count, const int *ids, const float *places, const float *pivots,
               const float *sizes, const float *uvFrom, const float *uvTo);

    void *m_sprites[4];                 // +0x0C sprite nodes on layer m_layer
    int   m_count;                      // +0x1C
};

#endif
