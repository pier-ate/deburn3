// Widget CB3ScrollBarComponent (g_widgetMgr+0x6078, size 0x48): a scroll bar. It follows a list's
// {position, count} pair and moves its thumb sprite; an arrow goes dim at its end of the list.
#ifndef FRONTEND_SCROLLBAR_H
#define FRONTEND_SCROLLBAR_H

#include "core/vec2.h"
#include "core/vec4.h"
#include "frontend/feheap.h"
#include "frontend/felist.h"           // CFeListPos, the list a scroll bar follows

// A sprite allocated from a widget's heap layer: CFeSprite (frontend/fespritecore.h).
#include "frontend/fespritecore.h"         // also Draw2DSprite 0x1C1930 (plain coloured quad)

#include "frontend/feiconuvs.h"            // CFeUVRect, g_iconRects[] 0x005576B0
#include "frontend/fetextures.h"           // g_feSharedIconTextures[] 0x00464654


class CB3ScrollBarComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xE2B50 (update)
    void Release();                     // 0xE2CE0

    // 0xE2880: this and anchor on the stack, list=EAX, pivot=ECX, height=XMM0, ret 8. The parameters must stay in
    // this order.
    bool Init(const CVec2 *anchor, const CVec2 *pivot, const CFeListPos *list, float height);
    void SetupArrow(int which);         // 0xE2A60 (this ECX, which ESI): 0 = up, 1 = down

    // +0x20 top-left and +0x28 size, as CVec2 views of the float fields below.
    CVec2 &Origin() { return *(CVec2 *)&m_left; }
    CVec2 &Size()   { return *(CVec2 *)&m_width; }

    void PlaceThumb()
    {
        m_thumb->pos = CVec2(m_thumb->pos.x, m_pos * m_step + m_top + 16.0f);
    }

    const CFeListPos *m_list;           // +0x0C
    CFeSprite        *m_thumb;          // +0x10
    CFeSprite        *m_up;             // +0x14
    CFeSprite        *m_down;           // +0x18
    char              m_pad1C[0x20 - 0x1C];
    float             m_left;           // +0x20
    float             m_top;            // +0x24
    float             m_width;          // +0x28
    float             m_height;         // +0x2C
    int               m_pos;            // +0x30 the list's position and count as they are shown
    int               m_count;          // +0x34
    float             m_step;           // +0x38 how far the thumb moves for one entry, in pixels
    char              m_pad3C[0x48 - 0x3C];
};

#endif
