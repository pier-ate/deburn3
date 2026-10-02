// Widget C_vt_003AB5D8 (g_widgetMgr+0x6078, size 0x48): a scroll bar. It follows a list's
// {position, count} pair and moves its thumb sprite; the arrows light up at the ends.
// Included by include/frontend/widgetmgr.h (it replaced the opaque declaration there).
#ifndef FRONTEND_C_VT_003AB5D8_H
#define FRONTEND_C_VT_003AB5D8_H

#include "core/vec2.h"
#include "core/vec4.h"
#include "frontend/feheap.h"

// A sprite allocated from a widget's heap layer (only the fields used here).
struct CFeSprite
{
    CVec2 pos;                          // +0x00
    CVec2 size;                         // +0x08
    CVec4 colour;                       // +0x10
};

// The list a scroll bar follows.
struct CFeListPos
{
    unsigned short pos;                 // +0x0
    unsigned short count;               // +0x2
};

class C_vt_003AB5D8 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xE2B50 (update)
    void Release();                     // 0xE2CE0

    void PlaceThumb()
    {
        m_thumb->pos = CVec2(m_thumb->pos.x, m_pos * m_step + m_top + 16.0f);
    }

    const CFeListPos *m_list;           // +0x0C
    CFeSprite        *m_thumb;          // +0x10
    CFeSprite        *m_up;             // +0x14
    CFeSprite        *m_down;           // +0x18
    char              m_1C[0x24 - 0x1C];
    float             m_top;            // +0x24
    float             m_28;
    float             m_height;         // +0x2C
    int               m_pos;            // +0x30
    int               m_count;          // +0x34
    float             m_step;           // +0x38
    char              m_3C[0x48 - 0x3C];
};

#endif
