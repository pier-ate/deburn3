// Widget CB3VListComponent (g_widgetMgr+0xE38, size 0x38): a list of up to 9 sprites. No code is known that
// fills it; menus use CB3VSelectComponent.
#ifndef FRONTEND_VLIST_H
#define FRONTEND_VLIST_H

#include "frontend/feheap.h"

class CB3VListComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xEEFD0

    int   m_count;                      // +0x0C
    int   m_10;                         // +0x10 no reader found
    void *m_items[9];                   // +0x14 blocks on layer m_layer
};

#endif
