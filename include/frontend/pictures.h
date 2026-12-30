// Widget CB3ImageRowComponent (g_widgetMgr+0x6ED0, size 0x20): up to four pictures (FEICON_), each at a place of its own.
#ifndef FRONTEND_PICTURES_H
#define FRONTEND_PICTURES_H

#include "frontend/feheap.h"

class CB3ImageRowComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xCB560
    // 0xCB470: shows `count` pictures. this on the stack, count=EAX, colours=EDX, ret 0x1C. Per picture `colours` has a CVec4
    // and each of the five tables from `places` on a CVec2.
    bool Setup(const float *colours, int count, const int *ids, const float *places, const float *pivots,
               const float *sizes, const float *uvFrom, const float *uvTo);

    void *m_sprites[4];                 // +0x0C sprite nodes on layer m_layer
    int   m_count;                      // +0x1C
};

#endif
