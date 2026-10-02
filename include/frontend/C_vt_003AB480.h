// Widget C_vt_003AB480 (g_widgetMgr+0x5AD0, size 0x6C): three 0x14-byte item records and a few
// sprites; it registers three heap layers, not five. Names are placeholders.
// MERGE ITEM: include/frontend/widgetmgr.h should include this header instead of declaring the
// class opaquely (the same as C_vt_003AB5D8.h).
#ifndef FRONTEND_C_VT_003AB480_H
#define FRONTEND_C_VT_003AB480_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

struct CFePair480 { int a, b; void Clear() { a = 0; b = 0; } };

struct CFeItem480                       // 0x14 bytes
{
    void      *sprite;                  // +0x00
    CFePair480 pair;                    // +0x04 (cleared with its own zero register)
    void      *m_0C;                    // +0x0C
    void      *m_10;                    // +0x10
};

class C_vt_003AB480 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xC5610 (update)
    void Release();                     // 0xC5670
    void Init();                        // 0xC4620 (this=ECX)

    CFeItem480    m_items[3];           // +0x0C
    void         *m_48[6];              // +0x48
    CFeSpriteDef *m_60;                 // +0x60
    char          m_64[0x6C - 0x64];
};

#endif
