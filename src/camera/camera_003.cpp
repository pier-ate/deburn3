// Out-of-line copies of the split-screen layout helpers (config/tu_split.csv tu 432,
// 0x1587E0-0x158920). The helpers are header inlines (include/camera/screenlayout.h): the caller
// at 0xE1323 inlines GetLayoutBoxPos. So this "TU" is the head of the module whose own code
// starts at 0x158920.
#include "core/defs.h"
#include "camera/screenlayout.h"

// FUNCTION: 0x001587e0 ?GetLayoutPointAt@@ (NONMATCHING: index addressing)
// The plain twin of the header inline GetLayoutPoint (R6e: 0xE0080 keeps XMM1/XMM7 across the
// call, so this is not a COMDAT copy; esc41). The game computes the byte offset once (`shl ecx,2`)
// and loads [ecx+table], [ecx+table+2]; every shape tried (field access, pointer, reference,
// short[][2], byte-offset cast) uses [ecx*4+table].
CVec2 GetLayoutPointAt(int layout, int index)
{
    int i = LayoutBase(layout) + index;
    CVec2 r;
    r.x = (float)g_layoutPoints[i].x;
    r.y = (float)g_layoutPoints[i].y;
    return r;
}

// FUNCTION: 0x00158840 ?GetLayoutBoxPos@@
HEADER_INLINE(CVec2 GetLayoutBoxPos(int layout, int index))

// FUNCTION: 0x001588a0 ?GetLayoutBoxEnd@@ (NONMATCHING: index passed on the stack, not in EDX; p478 tried: call from HarnessEntry directly instead of the DrawBox helper, result consumed through a __forceinline helper taking const CVec2& (no CVec2 local in the caller): index stays on the stack; sibling GetLayoutBoxPos 0x158840 (index on stack in the game too) MATCHes)
// The harness keeps the index on the stack (ret slot EAX, layout ECX as in the game), which shifts
// the register allocation and load order; the multiply split and the arithmetic otherwise agree.
HEADER_INLINE(CVec2 GetLayoutBoxEnd(int layout, int index))
