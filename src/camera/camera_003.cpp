// Out-of-line copies of the split-screen layout helpers (config/tu_split.csv tu 432,
// 0x1587E0-0x158920). The helpers are header inlines (include/camera/screenlayout.h): the caller
// at 0xE1323 inlines GetLayoutBoxPos. So this "TU" is the head of the module whose own code
// starts at 0x158920.
#include "core/defs.h"
#include "camera/screenlayout.h"

// FUNCTION: 0x001587e0 ?GetLayoutPointAt@@
// The plain twin of the header inline GetLayoutPoint (R6e: 0xE0080 keeps XMM1/XMM7 across the
// call, so this is not a COMDAT copy; esc41). The game computes the byte offset once (`shl ecx,2`)
// and loads [ecx+table], [ecx+table+2]: an explicit shifted byte offset added to the x and y
// field bases (indexing the struct array gives [ecx*4+table]).
CVec2 GetLayoutPointAt(int layout, int index)
{
    int off = (LayoutBase(layout) + index) << 2;
    CVec2 r;
    r.x = (float)*(const short *)((const char *)&g_layoutPoints[0].x + off);
    r.y = (float)*(const short *)((const char *)&g_layoutPoints[0].y + off);
    return r;
}

// FUNCTION: 0x00158840 ?GetLayoutBoxPos@@
HEADER_INLINE(CVec2 GetLayoutBoxPos(int layout, int index))

// FUNCTION: 0x001588a0 ?GetLayoutBoxEndAt@@ (NONMATCHING index arrives on the stack not in EDX, so XMM numbers/load order shift; tried: plain twin instead of HEADER_INLINE copy, index-first add, swapped decl, pointer to row, CVec2 ctor return, out-pointer form, caller storing straight to a global; suspect: body shape that makes the allocator keep index in EDX, maybe an out-param or different row read; best score 27)
// The plain twin of the header inline GetLayoutBoxEnd (R6e): 0xE12D0 calls it out of line with
// layout=ECX, index=EDX, return slot=EAX; a COMDAT copy of the inline would keep index on the stack.
CVec2 GetLayoutBoxEndAt(int layout, int index)
{
    int i = LayoutBase(layout) + index;
    float x = (float)g_layoutBoxes[i].x;
    float y = (float)g_layoutBoxes[i].y;
    float w = (float)g_layoutBoxes[i].w;
    float sw = w * 400.0f;
    CVec2 r;
    r.x = sw * (1.0f / 416.0f) + x;
    r.y = w + y;
    return r;
}
