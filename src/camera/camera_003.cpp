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
// field bases (indexing the struct array gives [ecx*4+table]). `vehicle` is not read here; 0xE0080
// passes its m_isVehicle (the address is stored at 0xE0136 and 0xE01C0).
CVec2 GetLayoutPointAt(int layout, int index, bool vehicle)
{
    int off = (LayoutBase(layout) + index) << 2;
    CVec2 r;
    r.x = (float)*(const short *)((const char *)&g_layoutPoints[0].x + off);
    r.y = (float)*(const short *)((const char *)&g_layoutPoints[0].y + off);
    return r;
}

// FUNCTION: 0x00158840 ?GetLayoutBoxPosAt@@
// The plain twin of the header inline GetLayoutBoxPos (R6e): 0xDB4E0 keeps XMM1 / XMM2 across the calls (i6w). All five
// out-of-line call sites (0xDAED0, 0xDB4E0) use it, so the link holds one copy (i8w).
CVec2 GetLayoutBoxPosAt(int layout, int index)
{
    int i = LayoutBase(layout) + index;
    CVec2 r;
    r.x = (float)g_layoutBoxes[i].x;
    r.y = (float)g_layoutBoxes[i].y;
    return r;
}

// FUNCTION: 0x001588a0 ?GetLayoutBoxEndAt@@
// The plain twin of the header inline GetLayoutBoxEnd (R6e): 0xE12D0 calls it out of line with
// layout=ECX, index=EDX, return slot=EAX (the driver calls it through an esc195 wrapper, R11).
// The schedule (x loaded first, the adds kept in the size registers) needs the position built
// first, the width read twice without a named local, and the size vector added to in place.
CVec2 GetLayoutBoxEndAt(int layout, int index)
{
    int i = LayoutBase(layout) + index;
    CVec2 pos((float)g_layoutBoxes[i].x, (float)g_layoutBoxes[i].y);
    float sw = (float)g_layoutBoxes[i].w * 400.0f;
    CVec2 r(sw * 0.00240384624f, (float)g_layoutBoxes[i].w);
    r += pos;
    return r;
}
