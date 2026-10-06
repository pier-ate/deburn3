// Front-end widget C_vt_003AB540 (config/tu_split.csv tu 291, 0xC1630-0xC2360, .CRT$XCU segment
// 276: headers H1 H2 H3 H5 H4 H6). Only Release is decompiled so far; 0xC1630 (a 6-way style
// switch, this=EDI, style=EAX), 0xC1970, 0xC1BD0 (set-up), 0xC1ED0 and 0xC21F0 are not.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB540.h"
#include "frontend/fesprite.h"
#include "core/conv.h"
#include "cg1/fenode.h"
#include <string.h>
extern unsigned short *g_feTextHeap;            // 0x00559278 (frontend/online/screens_C_vt_003ABF04.h)

struct CFont;
extern CFont *g_fontSmall;              // 0x004D6188
// 0x001C1060 (render2d_005; cursor=ECX, text=EDX, font=EDI, scale=XMM3, next and flag on the stack, ret 8)
float __stdcall FeWrapLine(const unsigned short **cursor, const unsigned short *text, CFont *font, float scale,
                          const unsigned short **next, bool flag);

// FUNCTION: 0x000c1970
// Gives the ten text rows their buffers from the screen-text heap (a short one, 0x22 bytes, and a
// long one, 0x80 bytes, each) and goes on to the set-up (0xC1BD0, a tail call).
void C_vt_003AB540::Func_C1970(int mode)
{
    for (int i = 0; i < 10; i++) {
        unsigned short *s = g_feTextHeap;
        g_feTextHeap += 0x11;
        Raw<unsigned short *>(0x7F0 + i * 4) = s;
        *s = 0;
        unsigned short *l = g_feTextHeap;
        g_feTextHeap += 0x40;
        Raw<unsigned short *>(0x818 + i * 4) = l;
        *l = 0;
    }
    Func_C1BD0(mode);
}

// FUNCTION: 0x000c1e60
// Slot 1: free the two sprites and the clip node.
void C_vt_003AB540::Release()
{
    m_active = false;
    g_feTexDict.Free(m_860, m_layer + 1);
    g_feTexDict.Free(m_864, m_layer);
    g_feHeapLayers[m_layer + 1].m_0C = 0;
    m_860 = 0;
    m_864 = 0;
    FeFreeRootSprite(m_root);
    m_root = 0;
}

// FUNCTION: 0x000c21f0 ?Func_C21F0@C_vt_003AB540@@QAEXH@Z (NONMATCHING frame 0x88 vs 0x8c: the game spills the row counter i and keeps `next` in EDX across the memcpy (len in EBX), mine keeps i in EBX and reloads next from the stack after the stores; the rest of the shape and XMM4 limit match; tried: i>=1, i outside for, split condition, end local, cursor assigned before the copy)
// The widget keeps two parallel tables of text rows: short strings (+0x7F0, 0x22 bytes each) and
// long ones (+0x818, 0x80 bytes each, one-based from this side). Every long row wider than the box
// is cut to its first wrapped line; the remainder moves down one row at a time through the rows
// above it, the short rows alongside.
void C_vt_003AB540::Func_C21F0(int rows)
{
    CONV_STACK_THIS();
    if (!m_active)
        return;
    float limit = (Raw<float>(0x858) - (Raw<float>(0xB4) + Raw<float>(0xAC) + Raw<float>(0xA8))) * 0.04347826f;
    for (int i = rows; i > 0; i--) {
        unsigned short **row = &Raw<unsigned short *>(0x818 + i * 4);
        if (**row == 0 || !(HudFontTextWidth(g_fontSmall, *row) > limit))
            continue;
        unsigned short buf[64];
        memcpy(buf, *row, sizeof(buf));
        const unsigned short *cursor = buf;
        const unsigned short *next;
        do {
            FeWrapLine(&cursor, cursor, g_fontSmall, limit, &next, true);
            if (cursor == next)
                break;
            int len = (int)(next - cursor) * 2;
            memcpy(*row, cursor, len);
            *(unsigned short *)((char *)*row + len) = 0;
            cursor = next;
            if (*next == 0)
                break;
            if (i > 0) {
                unsigned short **s = &Raw<unsigned short *>(0x7F0);
                int k = i;
                do {
                    memcpy(s[0], s[1], 0x20);
                    memcpy(s[10], s[11], 0x80);
                    s++;
                    k--;
                } while (k != 0);
            }
            unsigned short *name = Raw<unsigned short *>(0x7F0 + i * 4);
            name[0] = 0x20;
            name[1] = 0;
        } while (*next != 0);
    }
}
