// Widget C_vt_003AB5D8 (g_widgetMgr+0x6078, size 0x48): a scroll bar. It follows a list's
// {position, count} pair and moves its thumb sprite; the arrows light up at the ends.
// Included by include/frontend/widgetmgr.h (it replaced the opaque declaration there).
#ifndef FRONTEND_C_VT_003AB5D8_H
#define FRONTEND_C_VT_003AB5D8_H

#include "core/vec2.h"
#include "core/vec4.h"
#include "frontend/feheap.h"
#include "frontend/felist.h"           // CFeListPos, the list a scroll bar follows

// A sprite allocated from a widget's heap layer: CFeSprite (frontend/fespritecore.h).
#include "frontend/fespritecore.h"

void Draw2DSprite(CFeSprite *spr, void *ctx);   // 0x1C1930 (plain coloured quad)

// Front-end icon UV rectangles (0x5576B0, 16 bytes each; 15/16 = the scroll arrows).
struct CFeUVRect { CVec2 uv0, uv1; };
extern CFeUVRect       g_feIconUVs[];           // 0x005576B0
extern struct CTexture *g_feArrowTexture;       // 0x00464654


class C_vt_003AB5D8 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xE2B50 (update)
    void Release();                     // 0xE2CE0

    // 0xE2880: this on the stack, list=EAX, pivot=ECX, anchor on the stack, height=XMM0, ret 8.
    // 0xE2880: this and anchor on the stack, list=EAX, pivot=ECX, height=XMM0, ret 8. esc224: declared
    // with the register params after the stack one and list (EAX) last; (pivot, list, anchor, height)
    // gave list=ECX/pivot on the stack (57), (anchor, pivot, list, height) the game's entry (12 -> MATCH).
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
    char              m_1C[0x20 - 0x1C];
    float             m_left;           // +0x20
    float             m_top;            // +0x24
    float             m_width;          // +0x28
    float             m_height;         // +0x2C
    int               m_pos;            // +0x30
    int               m_count;          // +0x34
    float             m_step;           // +0x38
    char              m_3C[0x48 - 0x3C];
};

#endif
